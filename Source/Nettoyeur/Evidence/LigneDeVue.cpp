#include "LigneDeVue.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Nettoyeur/PreuveNettoyable.h"

namespace
{
	/**
	 * La tolerance de surface ne joue que sur les derniers centimetres du rayon. Sans
	 * cette limite, un rayon presque parallele a un mur pourrait y entrer loin avant le point.
	 */
	constexpr float LongueurMaxDansSurface = 15.0f;
}

TArray<FVector> LigneDeVue::CalculerPointsVises(const AActor& Cible, float MargeAuDessus)
{
	FVector Centre;
	FVector DemiTaille;
	if (const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Cible.GetRootComponent()))
	{
		Centre = Forme->Bounds.Origin;
		DemiTaille = Forme->Bounds.BoxExtent;
	}
	else
	{
		Cible.GetActorBounds(true, Centre, DemiTaille);
	}

	TArray<FVector> Points = { Centre, Centre + FVector(0.0f, 0.0f, DemiTaille.Z + MargeAuDessus) };

	// T015 : les autres marques de la meme preuve (mains sur chaque cote d'un objet). Un point
	// juste DEVANT chacune (axe Z = normale de la surface) : vue de dos, elle ne compte pas.
	Cible.ForEachComponent<UPrimitiveComponent>(false, [&Points, MargeAuDessus](const UPrimitiveComponent* Marque)
	{
		if (Marque->ComponentHasTag(APreuveNettoyable::EtiquetteMarque))
		{
			Points.Add(Marque->Bounds.Origin + Marque->GetUpVector() * MargeAuDessus);
		}
	});
	return Points;
}

bool LigneDeVue::VoitActeur(const UWorld& Monde, const FConeDeVue& Cone, const AActor& Cible,
	const TArray<FVector>& Points, const FCollisionQueryParams& Parametres,
	float ToleranceSurface, float DureeDebug)
{
	const float CosLimite = FMath::Cos(FMath::DegreesToRadians(Cone.DemiAngle));

	for (const FVector& Point : Points)
	{
		const FVector VersPoint = Point - Cone.Origine;
		const float Distance = VersPoint.Size();
		if (Distance > Cone.Portee || Distance < UE_KINDA_SMALL_NUMBER)
		{
			continue;
		}

		// Cone : produit scalaire de deux directions de longueur 1 = cosinus de leur angle.
		// Dans le cone si cet angle <= DemiAngle, donc si le cosinus >= cos(DemiAngle).
		if (FVector::DotProduct(VersPoint / Distance, Cone.Direction) < CosLimite)
		{
			continue;
		}

		// Rayon jusqu'au point, canal Visibility : le premier objet bloquant l'arrete.
		FHitResult Impact;
		const bool bTouche = Monde.LineTraceSingleByChannel(Impact, Cone.Origine, Point, ECC_Visibility, Parametres);
		const AActor* Touche = Impact.GetActor();
		bool bLibre = !bTouche || Touche == &Cible || (Touche && Touche->IsAttachedTo(&Cible));

		if (!bLibre && ToleranceSurface > 0.0f && !Impact.bStartPenetrating)
		{
			// Profondeur du point sous la surface touchee, mesuree perpendiculairement.
			const FVector DansSurface = Point - Impact.ImpactPoint;
			const float Profondeur = FMath::Abs(FVector::DotProduct(DansSurface, Impact.ImpactNormal));
			bLibre = Profondeur <= ToleranceSurface && DansSurface.Size() <= LongueurMaxDansSurface;
		}

		if (DureeDebug >= 0.0f)
		{
			DrawDebugLine(&Monde, Cone.Origine, bTouche && !bLibre ? Impact.ImpactPoint : Point,
				bLibre ? FColor::Green : FColor::Red, false, DureeDebug, 0, 1.5f);
		}

		if (bLibre)
		{
			return true; // un rayon libre suffit
		}
	}
	return false;
}
