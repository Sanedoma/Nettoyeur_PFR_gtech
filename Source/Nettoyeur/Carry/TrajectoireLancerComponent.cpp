#include "TrajectoireLancerComponent.h"

#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

UTrajectoireLancerComponent::UTrajectoireLancerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Mesh par défaut : la sphère de 100 cm livrée avec le moteur (toujours présente).
	// Le chemin est vérifié une seule fois, à la construction de l'objet par défaut (CDO).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		SetStaticMesh(SphereMesh.Object);
	}

	// Purement visuel : ne bloque ni le joueur, ni la visée, ni la prédiction elle-même.
	SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
	SetMobility(EComponentMobility::Movable);

	// Position, rotation et échelle ABSOLUES : le composant ne suit pas le personnage.
	// Les instances sont placées en coordonnées monde ; sans cela, l'arc calculé à l'image N
	// serait déplacé avec le personnage avant d'être recalculé (tremblement en marchant).
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
}

void UTrajectoireLancerComponent::AfficherTrajectoire(const TArray<FVector>& PointsChemin, bool bImpact,
	const FVector& PointImpact, const FVector& NormaleImpact)
{
	TransformsInstances.Reset();

	// Les tailles sont réglées en cm : on les convertit en échelle selon la taille réelle du mesh
	// (100 cm pour la sphère du moteur ; juste aussi si un autre mesh est choisi).
	const UStaticMesh* Mesh = GetStaticMesh();
	const float TailleMesh = Mesh
		? FMath::Max(2.f * static_cast<float>(Mesh->GetBounds().BoxExtent.GetMax()), 1.f)
		: 100.f;
	const FVector EchellePoint(TaillePoint / TailleMesh);

	// Rééchantillonnage : la prédiction donne un point par pas de TEMPS (espacés de plus en plus
	// quand l'objet va vite) ; on place les sphères à pas de DISTANCE constant le long de la
	// ligne brisée, pour un pointillé régulier. Le premier point est à un espacement du départ
	// (le départ est au centre de l'objet tenu, donc caché dedans).
	float DistanceAvantProchainPoint = EspacementPoints;
	for (int32 Index = 1; Index < PointsChemin.Num() && TransformsInstances.Num() < NombrePointsMax; ++Index)
	{
		const FVector& Debut = PointsChemin[Index - 1];
		const FVector& Fin = PointsChemin[Index];
		const float LongueurSegment = static_cast<float>(FVector::Dist(Debut, Fin));

		// Tant que le prochain point tombe dans ce segment, on le pose et on avance d'un espacement.
		// (Segment de longueur nulle : la condition est fausse d'emblée, aucune division par 0.)
		while (DistanceAvantProchainPoint <= LongueurSegment && TransformsInstances.Num() < NombrePointsMax)
		{
			const FVector Position = FMath::Lerp(Debut, Fin, static_cast<double>(DistanceAvantProchainPoint / LongueurSegment));
			TransformsInstances.Add(FTransform(FQuat::Identity, Position, EchellePoint));
			DistanceAvantProchainPoint += EspacementPoints;
		}

		// Ce qui reste à parcourir se reporte sur le segment suivant.
		DistanceAvantProchainPoint -= LongueurSegment;
	}

	// Marqueur d'impact : la sphère aplatie en disque, couchée sur la surface touchée
	// (son axe Z aligné sur la normale), décalée d'1 cm pour ne pas scintiller avec le sol.
	if (bImpact)
	{
		const FVector Normale = NormaleImpact.IsNearlyZero() ? FVector::UpVector : NormaleImpact.GetSafeNormal();
		const FQuat Rotation = FRotationMatrix::MakeFromZ(Normale).ToQuat();
		const FVector EchelleMarqueur(TailleMarqueur / TailleMesh, TailleMarqueur / TailleMesh, EpaisseurMarqueur / TailleMesh);
		TransformsInstances.Add(FTransform(Rotation, PointImpact + Normale, EchelleMarqueur));
	}

	if (TransformsInstances.Num() == 0)
	{
		Masquer();
		return;
	}

	// Même nombre d'instances qu'à l'image précédente : on les déplace (cas courant, peu coûteux).
	// Sinon (puissance ou visée changée, impact apparu…) : on les recrée.
	// bWorldSpace = true : positions monde ; bMarkRenderStateDirty = true : le rendu est prévenu ;
	// bTeleport = true : pas de flou de mouvement entre deux positions.
	if (GetInstanceCount() == TransformsInstances.Num())
	{
		BatchUpdateInstancesTransforms(0, TransformsInstances, true, true, true);
	}
	else
	{
		ClearInstances();
		AddInstances(TransformsInstances, false, true, false);
	}
}

void UTrajectoireLancerComponent::Masquer()
{
	if (GetInstanceCount() > 0)
	{
		ClearInstances();
	}
}
