#include "ComposantTracesJoueur.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EvidenceComponent.h"
#include "EvidenceSubsystem.h"
#include "EvidenceTypeDataAsset.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Nettoyeur/Corps/Corps.h"
#include "Nettoyeur/Corps/Housse.h"
#include "Nettoyeur/Corps/PartieCorps.h"
#include "Nettoyeur/InteractionComponent.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "Nettoyeur/Mission/ZoneDehors.h"
#include "Nettoyeur/Outils/InventaireComponent.h"
#include "Nettoyeur/Outils/Outil.h"
#include "Nettoyeur/PreuveNettoyable.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "TimerManager.h"

namespace
{
	/** Un deplacement plus long que cela (cm) entre deux mesures est une teleportation, pas de la marche. */
	constexpr double DeplacementMaxParMesure = 300.0;

	/** Recherche du sang : demi-largeur d'une semelle, et hauteur autour des pieds (cm). */
	constexpr double DemiSemelle = 5.0;
	constexpr double DemiHauteurSemelle = 10.0;

	/** Recherche du sol : de 20 cm au-dessus des pieds a 30 cm dessous. */
	constexpr double HauteurDepartSol = 20.0;
	constexpr double ProfondeurSol = 30.0;

	/** Pente maximale (cosinus) d'un sol ou l'on laisse une trace : 0,7 = 45 degres. */
	constexpr double NormaleSolMini = 0.7;

	/** Espace (cm) sous une trace : evite le scintillement avec le sol, et avec une tache posee a 1 cm. */
	constexpr double MargePas = 1.2;
	constexpr double MargeEmpreinte = 0.1;

	/**
	 * Une trace ne repond qu'a la visee. Elle ne se « soude » pas non plus a l'objet
	 * physique qui la porte : sa masse et ses contacts ne changent pas.
	 */
	void RendreIntangible(const AActor& Trace)
	{
		if (UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Trace.GetRootComponent()))
		{
			Forme->BodyInstance.bAutoWeld = false;
			Forme->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Forme->SetCollisionResponseToAllChannels(ECR_Ignore);
			Forme->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Forme->SetGenerateOverlapEvents(false);
		}
	}

	/**
	 * Pose Trace a plat, centree sur Point : son axe Z suit Normale, son axe X suit Avant.
	 * On centre ses BORNES et non son pivot : celui du cube provisoire est dans un coin.
	 */
	void PoserAPlat(AActor& Trace, const FVector& Point, const FVector& Normale, const FVector& Avant, double Marge)
	{
		const FQuat Rotation = FRotationMatrix::MakeFromZX(Normale, Avant).ToQuat();
		FVector Position = Point + Normale * Marge;
		if (const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Trace.GetRootComponent()))
		{
			const FBoxSphereBounds Bornes = Forme->GetLocalBounds();
			const FVector Echelle = Forme->GetComponentScale();
			Position += Normale * FMath::Abs(Bornes.BoxExtent.Z * Echelle.Z)
				- Rotation.RotateVector(Bornes.Origin * Echelle);
		}
		Trace.SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	}

	/**
	 * Vrai si le mesh affiche existe bien la ou la collision simple a ete touchee. Faux par
	 * exemple au-dessus d'un seau : sa collision simple ferme l'ouverture comme un couvercle.
	 */
	bool EstSurSurfaceVisible(UPrimitiveComponent& Objet, const FHitResult& Point)
	{
		constexpr double Tolerance = 3.0; // cm, de part et d'autre de la surface
		const FCollisionQueryParams Precis(SCENE_QUERY_STAT(SurfaceVisible), true); // true : triangles du mesh
		const FVector Ecart = Point.ImpactNormal * Tolerance;
		FHitResult Touche;
		return Objet.LineTraceComponent(Touche, Point.ImpactPoint + Ecart, Point.ImpactPoint - Ecart, Precis);
	}

	/**
	 * Vrai si la main ENTIERE repose sur le mesh : le centre, le bout des doigts, le poignet et
	 * les deux cotes. Sinon elle depasserait dans le vide (bord d'un seau).
	 */
	bool EstMainEntiere(UPrimitiveComponent& Objet, const FHitResult& Point, const FVector& Doigts, double DemiEmpreinte)
	{
		const FVector Cote = FVector::CrossProduct(Doigts, Point.ImpactNormal);
		const FVector Ecarts[] = { FVector::ZeroVector, Doigts * 0.9, Doigts * -0.9, Cote * 0.6, Cote * -0.6 };
		for (const FVector& Ecart : Ecarts)
		{
			FHitResult Test = Point;
			Test.ImpactPoint = Point.ImpactPoint + Ecart * DemiEmpreinte;
			if (!EstSurSurfaceVisible(Objet, Test))
			{
				return false;
			}
		}
		return true;
	}

	/**
	 * Cherche, a partir de Point, une place ou la main tient en entier : on glisse par quarts
	 * vers le milieu de l'objet et, a chaque place, on essaie les doigts dans le sens voulu puis
	 * couches a gauche et a droite. Point et Doigts ne changent que si une place est trouvee.
	 */
	bool ChercherPlaceEntiere(UPrimitiveComponent& Objet, double DemiEmpreinte, FHitResult& Point, FVector& Doigts)
	{
		const FCollisionQueryParams Simple(SCENE_QUERY_STAT(PlaceEntiere), false);
		const FVector VersMilieu = FVector::VectorPlaneProject(Objet.Bounds.Origin - Point.ImpactPoint, Point.ImpactNormal);
		constexpr double Recul = 20.0; // cm
		for (int32 Quart = 0; Quart <= 4; ++Quart)
		{
			FHitResult Essai = Point;
			if (Quart > 0)
			{
				const FVector Vise = Point.ImpactPoint + VersMilieu * (Quart / 4.0);
				if (!Objet.LineTraceComponent(Essai, Vise + Point.ImpactNormal * Recul, Vise - Point.ImpactNormal * Recul, Simple))
				{
					continue;
				}
			}
			const FVector Droit = FVector::VectorPlaneProject(Doigts, Essai.ImpactNormal).GetSafeNormal();
			for (const double Angle : { 0.0, 90.0, -90.0 })
			{
				const FVector Sens = Droit.RotateAngleAxis(Angle, Essai.ImpactNormal);
				if (EstMainEntiere(Objet, Essai, Sens, DemiEmpreinte))
				{
					Point = Essai;
					Doigts = Sens;
					return true;
				}
			}
		}
		return false;
	}

	/** Point de l'objet touche en venant de Direction inversee, vers son centre. Faux si le mesh n'y est pas. */
	bool TrouverFace(UPrimitiveComponent& Objet, const FVector& Direction, FHitResult& OutFace)
	{
		const FCollisionQueryParams Simple(SCENE_QUERY_STAT(FaceVisible), false);
		const FVector Centre = Objet.Bounds.Origin;
		return Objet.LineTraceComponent(OutFace, Centre - Direction * (Objet.Bounds.SphereRadius + 10.0), Centre, Simple)
			&& EstSurSurfaceVisible(Objet, OutFace);
	}

	/** Point du flanc de l'objet, a mi-hauteur. Angle 0 : le cote du joueur ; 180 : le cote oppose. */
	bool TrouverFlanc(UPrimitiveComponent& Objet, const FVector& Regard, double Angle, FHitResult& OutFlanc)
	{
		const FVector VersObjet = FVector(Regard.X, Regard.Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		return TrouverFace(Objet, VersObjet.RotateAngleAxis(Angle, FVector::UpVector), OutFlanc);
	}

	/** Vrai si Point est dans une zone Dehors. */
	bool EstDehors(const UWorld& Monde, const FVector& Point)
	{
		for (TActorIterator<AZoneDehors> It(&Monde); It; ++It)
		{
			if (It->Contient(Point))
			{
				return true;
			}
		}
		return false;
	}
}

UComposantTracesJoueur::UComposantTracesJoueur()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UComposantTracesJoueur::BeginPlay()
{
	Super::BeginPlay();

	Personnage = Cast<ACharacter>(GetOwner());
	UWorld* Monde = GetWorld();
	if (!Personnage || !Monde)
	{
		return;
	}

	Interaction = Personnage->FindComponentByClass<UInteractionComponent>();
	Poignee = Personnage->FindComponentByClass<UPhysicsHandleComponent>();
	Inventaire = Personnage->FindComponentByClass<UInventaireComponent>();

	if (!TypePreuveTracePas || !TypePreuveEmpreinte)
	{
		UE_LOG(LogPreuves, Warning, TEXT("ComposantTracesJoueur de %s : Type Preuve Trace Pas ou Type Preuve Empreinte n'est pas renseigne, ces traces ne seront pas creees."),
			*GetNameSafe(Personnage));
	}

	if (TypePreuveTracePas)
	{
		Monde->GetTimerManager().SetTimer(MinuterieMesure, this, &UComposantTracesJoueur::MesurerMarche,
			FMath::Max(IntervalleMesure, 0.02f), true);
	}
	if (Interaction && TypePreuveEmpreinte)
	{
		Interaction->OnHoldChanged.AddUniqueDynamic(this, &UComposantTracesJoueur::GererTenue);
	}
}

void UComposantTracesJoueur::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Interaction)
	{
		Interaction->OnHoldChanged.RemoveDynamic(this, &UComposantTracesJoueur::GererTenue);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieMesure);
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// Pas dans le sang
// ---------------------------------------------------------------------------

void UComposantTracesJoueur::MesurerMarche()
{
	const UCharacterMovementComponent* Mouvement = Personnage ? Personnage->GetCharacterMovement() : nullptr;
	if (!Mouvement)
	{
		return;
	}

	const FVector Depart = PiedsPrecedents;
	const FVector Arrivee = Mouvement->GetActorFeetLocation();
	PiedsPrecedents = Arrivee;

	// En l'air : ni contact avec le sang, ni pas. Pendant la ronde, la maison ne change plus.
	const bool bAuSol = Mouvement->IsMovingOnGround() && UMissionSubsystem::ActionsJoueurPermises(this);
	const double Longueur = FVector::Dist2D(Depart, Arrivee);

	// Le chemin ne compte que s'il a ete fait en marchant : ni saut, ni teleportation.
	const bool bAMarche = bAuSol && bEtaitAuSol && Longueur <= DeplacementMaxParMesure;
	bEtaitAuSol = bAuSol;
	if (!bAuSol)
	{
		return;
	}

	if (MarcheDansSang(bAMarche ? Depart : Arrivee, Arrivee))
	{
		PasRestants = NombrePas;
		DistanceDepuisPas = 0.0;
		return;
	}

	if (PasRestants <= 0 || !bAMarche || Longueur < UE_KINDA_SMALL_NUMBER)
	{
		return;
	}

	/*
	 * On pose chaque pas a sa place exacte sur le segment parcouru, et non a la position
	 * actuelle. Exemple : 60 cm deja faits, segment de 30 cm, un pas tous les 70 cm :
	 * le pas est a 10 cm du depart, et il reste 20 cm deja comptes pour le suivant.
	 */
	const FVector Direction = (Arrivee - Depart).GetSafeNormal2D();
	double Fait = 0.0;
	while (PasRestants > 0 && DistanceDepuisPas + Longueur - Fait >= DistanceEntrePas)
	{
		Fait += DistanceEntrePas - DistanceDepuisPas;
		DistanceDepuisPas = 0.0;
		FairePas(FMath::Lerp(Depart, Arrivee, Fait / Longueur), Direction);
	}
	DistanceDepuisPas += Longueur - Fait;
}

bool UComposantTracesJoueur::MarcheDansSang(const FVector& Depart, const FVector& Arrivee) const
{
	// Une boite plate qui couvre tout le trajet des deux pieds : a pleine vitesse, le joueur
	// fait 30 cm entre deux mesures, un simple point sauterait par-dessus une petite tache.
	const FVector Trajet = Arrivee - Depart;
	const FVector Direction = Trajet.IsNearlyZero() ? Personnage->GetActorForwardVector() : Trajet;
	const FQuat Rotation = FRotator(0.0, Direction.Rotation().Yaw, 0.0).Quaternion();
	const FCollisionShape Boite = FCollisionShape::MakeBox(
		FVector(Trajet.Size2D() * 0.5 + DemiSemelle, EcartPied + DemiSemelle, DemiHauteurSemelle));

	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(SangSousLesPieds), false, Personnage);
	TArray<FOverlapResult> Touches;
	GetWorld()->OverlapMultiByChannel(Touches, (Depart + Arrivee) * 0.5, Rotation, ECC_Visibility, Boite, Parametres);

	for (const FOverlapResult& Touche : Touches)
	{
		// Une tache seulement : un outil souille est aussi de la famille Sang. Et jamais une
		// trace de pas, meme si son type etait un jour range dans cette famille.
		const APreuveNettoyable* Tache = Cast<APreuveNettoyable>(Touche.GetActor());
		const UEvidenceComponent* Preuve = Tache ? Tache->ComposantPreuve.Get() : nullptr;
		if (Preuve && Preuve->Type == EEvidenceType::Sang && Preuve->TypePreuve != TypePreuveTracePas
			&& Preuve->Etat == EEvidenceState::Active && Preuve->Intensite > 0.0f)
		{
			return true;
		}
	}
	return false;
}

void UComposantTracesJoueur::FairePas(const FVector& Position, const FVector& Direction)
{
	// Le pas use le sang des semelles meme s'il ne laisse rien (dehors, ou sur un objet).
	const bool bGauche = bPiedGauche;
	bPiedGauche = !bPiedGauche;
	const float Intensite = FMath::Clamp(static_cast<float>(PasRestants) / FMath::Max(NombrePas, 1), 0.0f, 1.0f);
	--PasRestants;

	if (NombreTracesPas >= MaxTracesPas)
	{
		return;
	}

	// Haut x avant = droite (produit vectoriel, repere d'Unreal).
	const FVector Droite = FVector::CrossProduct(FVector::UpVector, Direction);
	const FVector Pied = Position + Droite * (bGauche ? -EcartPied : EcartPied);

	FHitResult Sol;
	if (!TrouverSol(Pied, Sol) || EstDehors(*GetWorld(), Sol.ImpactPoint))
	{
		return;
	}

	UEvidenceSubsystem* Registre = GetWorld()->GetSubsystem<UEvidenceSubsystem>();
	if (!Registre)
	{
		return;
	}

	// Un seul dessin, celui du pied DROIT : une echelle negative en Y en fait le pied gauche.
	const FTransform Transform(FQuat::Identity, Sol.ImpactPoint, FVector(1.0, bGauche ? -1.0 : 1.0, 1.0));
	const UEvidenceComponent* Preuve = Registre->CreerPreuve(TypePreuveTracePas, Transform, nullptr, true, Intensite);
	if (!Preuve)
	{
		return;
	}

	++NombreTracesPas;
	RendreIntangible(*Preuve->GetOwner());
	PoserAPlat(*Preuve->GetOwner(), Sol.ImpactPoint, Sol.ImpactNormal, Direction, MargePas);
}

bool UComposantTracesJoueur::TrouverSol(const FVector& Point, FHitResult& OutSol) const
{
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(SolSousLePas), false, Personnage);
	const FVector Debut = Point + FVector::UpVector * HauteurDepartSol;
	const FVector Fin = Point - FVector::UpVector * ProfondeurSol;

	constexpr int32 MaxRayons = 16;
	for (int32 Essai = 0; Essai < MaxRayons; ++Essai)
	{
		if (!GetWorld()->LineTraceSingleByChannel(OutSol, Debut, Fin, ECC_Visibility, Parametres))
		{
			return false;
		}

		// Une autre trace est posee la : on cherche le sol dessous.
		const AActor* Touche = OutSol.GetActor();
		if (Touche && Touche->IsA<APreuveNettoyable>())
		{
			Parametres.AddIgnoredActor(Touche);
			continue;
		}

		// Un objet du jeu (caisse, seau, housse, corps cloue) n'est pas le sol : la trace serait dessous.
		const UPrimitiveComponent* Forme = OutSol.GetComponent();
		return !OutSol.bStartPenetrating
			&& OutSol.ImpactNormal.Z >= NormaleSolMini
			&& !(Forme && Forme->IsSimulatingPhysics())
			&& !(Touche && Touche->FindComponentByClass<UInteractionProfileComponent>());
	}
	return false;
}

// ---------------------------------------------------------------------------
// Empreintes de main
// ---------------------------------------------------------------------------

void UComposantTracesJoueur::GererTenue(bool bTientObjet)
{
	UPrimitiveComponent* Tenu = Poignee ? Poignee->GrabbedComponent.Get() : nullptr;
	AActor* Objet = Tenu ? Tenu->GetOwner() : nullptr;
	if (!bTientObjet || !Objet || (Inventaire && Inventaire->PorteGants())
		|| !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return;
	}

	// D047 : rien sur les outils, la housse, le corps et ses parties.
	if (Objet->IsA<AOutil>() || Objet->IsA<AHousse>() || Objet->IsA<ACorps>() || Objet->IsA<APartieCorps>())
	{
		return;
	}

	// Une seule empreinte ACTIVE par objet. Nettoyee, elle laisse la place a une nouvelle.
	const UEvidenceComponent* Precedente = EmpreintesParObjet.FindRef(Objet).Get();
	if (Precedente && Precedente->Etat == EEvidenceState::Active)
	{
		return;
	}

	LaisserEmpreinte(*Tenu);
}

void UComposantTracesJoueur::LaisserEmpreinte(UPrimitiveComponent& Tenu)
{
	UEvidenceSubsystem* Registre = GetWorld()->GetSubsystem<UEvidenceSubsystem>();
	FHitResult Point;
	FVector Regard;
	if (!Registre || !TrouverPointVise(Tenu, Point, Regard))
	{
		return;
	}

	UEvidenceComponent* Preuve = Registre->CreerPreuve(TypePreuveEmpreinte, FTransform(Point.ImpactPoint), nullptr, true);
	if (!Preuve)
	{
		return;
	}

	AActor& Empreinte = *Preuve->GetOwner();
	AActor& Objet = *Tenu.GetOwner();
	RendreIntangible(Empreinte);

	// Dimensions de l'objet dans son propre repere.
	const FTransform Repere = Tenu.GetComponentTransform();
	const FBoxSphereBounds Bornes = Tenu.GetLocalBounds();
	const FVector Centre = Bornes.Origin * Repere.GetScale3D();
	const FVector Demi = (Bornes.BoxExtent * Repere.GetScale3D()).GetAbs();

	// 1. Petit objet : l'empreinte ne depasse pas la largeur de sa plus grande face, c'est-a-dire
	//    sa dimension du milieu. Exemple : couteau de 30 x 6 x 3 cm -> empreinte de 6 cm.
	double DemiEmpreinte = 0.0;
	if (const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Empreinte.GetRootComponent()))
	{
		const FVector DemiForme = (Forme->GetLocalBounds().BoxExtent * Forme->GetComponentScale()).GetAbs();
		DemiEmpreinte = FMath::Max(DemiForme.X, DemiForme.Y);
		const double DemiMilieu = Demi.X + Demi.Y + Demi.Z - Demi.GetMax() - Demi.GetMin();
		if (DemiEmpreinte > DemiMilieu && DemiMilieu > UE_KINDA_SMALL_NUMBER)
		{
			Empreinte.SetActorScale3D(Empreinte.GetActorScale3D() * (DemiMilieu / DemiEmpreinte));
			DemiEmpreinte = DemiMilieu;
		}
	}

	// 2. Pres d'une arete : on la ramene sur la face. Seulement sur une face plate du repere
	//    de l'objet ; sur une forme courbe, la deplacer l'enfoncerait dedans.
	auto RamenerSurFace = [&](FHitResult& Impact)
	{
		const FVector NormaleLocale = Repere.InverseTransformVectorNoScale(Impact.ImpactNormal);
		if (NormaleLocale.GetAbsMax() <= 0.99)
		{
			return;
		}
		FVector Position = Repere.InverseTransformPositionNoScale(Impact.ImpactPoint);
		for (int32 Axe = 0; Axe < 3; ++Axe)
		{
			if (FMath::Abs(NormaleLocale[Axe]) < 0.5)
			{
				const double Marge = FMath::Max(Demi[Axe] - DemiEmpreinte, 0.0);
				Position[Axe] = FMath::Clamp(Position[Axe], Centre[Axe] - Marge, Centre[Axe] + Marge);
			}
		}
		Impact.ImpactPoint = Repere.TransformPositionNoScale(Position);
	};

	// 3. Les doigts vers le haut sur une face verticale, vers l'avant du joueur sur une face horizontale.
	auto SensDesDoigts = [&Regard](const FHitResult& Impact)
	{
		const FVector Voulu = FMath::Abs(Impact.ImpactNormal.Z) > 0.7 ? Regard : FVector::UpVector;
		return FVector::VectorPlaneProject(Voulu, Impact.ImpactNormal).GetSafeNormal();
	};

	const bool bViseVisible = EstSurSurfaceVisible(Tenu, Point);
	RamenerSurFace(Point);
	FVector Doigts = SensDesDoigts(Point);

	// La main doit tenir en entier sur l'objet. Sinon (ouverture ou bord d'un seau), on essaie
	// ses quatre flancs. Aucune place entiere : on garde le point vise, ou un flanc s'il est en l'air.
	if (!bViseVisible || !ChercherPlaceEntiere(Tenu, DemiEmpreinte, Point, Doigts))
	{
		bool bFlancDeSecours = bViseVisible;
		for (const double Angle : { 0.0, 90.0, -90.0, 180.0 })
		{
			FHitResult Flanc;
			if (!TrouverFlanc(Tenu, Regard, Angle, Flanc))
			{
				continue;
			}
			RamenerSurFace(Flanc);
			FVector DoigtsFlanc = SensDesDoigts(Flanc);
			const bool bEntiere = ChercherPlaceEntiere(Tenu, DemiEmpreinte, Flanc, DoigtsFlanc);
			if (bEntiere || !bFlancDeSecours)
			{
				Point = Flanc;
				Doigts = DoigtsFlanc;
				bFlancDeSecours = true;
			}
			if (bEntiere)
			{
				break;
			}
		}
	}

	// Le dessin de la main pointe vers +Y, alors que PoserAPlat oriente +X : on lui donne la
	// direction perpendiculaire aux doigts, dans le plan de la surface.
	PoserAPlat(Empreinte, Point.ImpactPoint, Point.ImpactNormal,
		FVector::CrossProduct(Doigts, Point.ImpactNormal), MargeEmpreinte);

	// 4. Une main sur chaque autre cote ou elle tient en entier : lache, l'objet roule, et une
	//    main seule finissait souvent dessous, introuvable. C'est toujours UNE preuve.
	if (APreuveNettoyable* PreuveMain = Cast<APreuveNettoyable>(&Empreinte))
	{
		const FTransform Premiere = Empreinte.GetActorTransform();
		TArray<FTransform> Autres;
		TArray<FVector> Faces = { Point.ImpactNormal };
		for (const FVector& Axe : { FVector::ForwardVector, FVector::RightVector, FVector::UpVector,
			FVector::BackwardVector, FVector::LeftVector, FVector::DownVector })
		{
			FHitResult Face;
			if (!TrouverFace(Tenu, Repere.TransformVectorNoScale(Axe), Face))
			{
				continue;
			}
			RamenerSurFace(Face);
			FVector DoigtsFace = SensDesDoigts(Face);
			const bool bDejaMarquee = Faces.ContainsByPredicate([&Face](const FVector& Normale)
			{
				return FVector::DotProduct(Normale, Face.ImpactNormal) > 0.9;
			});
			if (bDejaMarquee || !ChercherPlaceEntiere(Tenu, DemiEmpreinte, Face, DoigtsFace))
			{
				continue;
			}
			// PoserAPlat calcule la position pour un acteur : on y pose l'empreinte un instant, et on note.
			PoserAPlat(Empreinte, Face.ImpactPoint, Face.ImpactNormal,
				FVector::CrossProduct(DoigtsFace, Face.ImpactNormal), MargeEmpreinte);
			Autres.Add(Empreinte.GetActorTransform());
			Faces.Add(Face.ImpactNormal);
		}
		Empreinte.SetActorTransform(Premiere, false, nullptr, ETeleportType::TeleportPhysics);
		for (const FTransform& Autre : Autres)
		{
			PreuveMain->AjouterMarque(Autre);
		}
	}

	// 5. Collee au composant TENU (celui que la physique deplace), pas seulement a l'acteur.
	Empreinte.AttachToComponent(&Tenu, FAttachmentTransformRules::KeepWorldTransform);

	EmpreintesParObjet.Add(&Objet, Preuve);
	Objet.OnDestroyed.AddUniqueDynamic(this, &UComposantTracesJoueur::GererObjetDetruit);
	UE_LOG(LogPreuves, Display, TEXT("Empreinte laissee sur %s (sans gants)."), *Objet.GetActorNameOrLabel());
	if (Inventaire)
	{
		Inventaire->AfficherMessage(NSLOCTEXT("TracesJoueur", "EmpreinteLaissee", "Sans gants : tu laisses tes empreintes"));
	}
}

bool UComposantTracesJoueur::TrouverPointVise(UPrimitiveComponent& Tenu, FHitResult& OutPoint, FVector& OutRegard) const
{
	const APlayerController* Controleur = Cast<APlayerController>(Personnage->GetController());
	if (!Controleur)
	{
		return false;
	}

	FVector Yeux;
	FRotator Rotation;
	Controleur->GetPlayerViewPoint(Yeux, Rotation);
	OutRegard = Rotation.Vector();

	const FCollisionQueryParams Parametres(SCENE_QUERY_STAT(PointVise), false);
	const double Distance = FVector::DotProduct(Tenu.Bounds.Origin - Yeux, OutRegard);
	if (Tenu.LineTraceComponent(OutPoint, Yeux, Yeux + OutRegard * (Distance + Tenu.Bounds.SphereRadius), Parametres))
	{
		return true;
	}

	// La visee du joueur est une sphere de 10 cm : on peut saisir un objet que le centre de
	// l'ecran frole. On prend alors le point de l'objet le plus proche du regard, et un
	// rayon vers lui, prolonge de quelques centimetres, donne la normale de la surface.
	FVector Proche;
	if (Tenu.GetClosestPointOnCollision(Yeux + OutRegard * Distance, Proche) < 0.0f)
	{
		return false;
	}
	const FVector VersProche = (Proche - Yeux).GetSafeNormal();
	return Tenu.LineTraceComponent(OutPoint, Yeux, Proche + VersProche * 5.0, Parametres);
}

void UComposantTracesJoueur::GererObjetDetruit(AActor* Objet)
{
	EmpreintesParObjet.Remove(Objet);
	if (!Objet)
	{
		return;
	}

	// Sans cela, l'empreinte resterait seule en l'air. Comme toute preuve detruite,
	// sa gravite reste dans le total du score (D014).
	TArray<AActor*> Attaches;
	Objet->GetAttachedActors(Attaches);
	for (AActor* Attache : Attaches)
	{
		if (Attache && Attache->IsA<APreuveNettoyable>())
		{
			Attache->Destroy();
		}
	}
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

void UComposantTracesJoueur::LoguerEtat() const
{
	UE_LOG(LogPreuves, Display, TEXT("Traces du joueur : Semelles=%s (%d pas restants sur %d) | Traces de pas creees = %d / %d | Gants=%s"),
		PasRestants > 0 ? TEXT("sang") : TEXT("propres"), PasRestants, NombrePas, NombreTracesPas, MaxTracesPas,
		Inventaire && Inventaire->PorteGants() ? TEXT("mis") : TEXT("non"));

	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (!Registre)
	{
		return;
	}
	for (const UEvidenceComponent* Preuve : Registre->GetPreuvesCreeesParJoueur())
	{
		const AActor* Trace = Preuve->GetOwner();
		if (!Trace)
		{
			continue;
		}
		const AActor* Support = Trace->GetAttachParentActor();
		const bool bPas = Preuve->TypePreuve && Preuve->TypePreuve == TypePreuveTracePas;
		UE_LOG(LogPreuves, Display, TEXT("  %s (%s%s) Position=(%s) Cap=%.0f Intensite=%.2f Active=%s Decouverte=%s Visable=%s Cachee=%s Evacuee=%s VuePolice=%s Sur=%s"),
			*Trace->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(),
			!bPas ? TEXT("") : (Trace->GetActorScale3D().Y < 0.0 ? TEXT(", gauche") : TEXT(", droit")),
			*Trace->GetActorLocation().ToCompactString(), Trace->GetActorRotation().Yaw, Preuve->Intensite,
			Preuve->Etat == EEvidenceState::Active ? TEXT("oui") : TEXT("non"),
			Preuve->bDecouverte ? TEXT("oui") : TEXT("non"),
			Trace->GetActorEnableCollision() ? TEXT("oui") : TEXT("non"),
			Trace->IsHidden() ? TEXT("oui") : TEXT("non"),
			Preuve->EstEvacuee() ? TEXT("oui") : TEXT("non"),
			Preuve->bVueParPolice ? TEXT("oui") : TEXT("non"),
			Support ? *Support->GetActorNameOrLabel() : TEXT("le decor"));
	}
}

#if !UE_BUILD_SHIPPING

namespace
{
	/** Nettoyeur.Traces [gants] : met les gants si demande, puis ecrit l'etat des traces du joueur. */
	void ExecuterTraces(const TArray<FString>& Args, UWorld* Monde)
	{
		const APlayerController* Controleur = Monde && Monde->IsGameWorld() ? Monde->GetFirstPlayerController() : nullptr;
		const APawn* Pion = Controleur ? Controleur->GetPawn() : nullptr;
		const UComposantTracesJoueur* Traces = Pion ? Pion->FindComponentByClass<UComposantTracesJoueur>() : nullptr;
		if (!Traces)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Nettoyeur.Traces : a taper dans la console du jeu (Play)."));
			return;
		}

		UInventaireComponent* Inventaire = Pion->FindComponentByClass<UInventaireComponent>();
		if (Args.Num() > 0 && Args[0].Equals(TEXT("gants"), ESearchCase::IgnoreCase) && Inventaire)
		{
			Inventaire->MettreGants();
		}
		Traces->LoguerEtat();
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeTraces(
		TEXT("Nettoyeur.Traces"),
		TEXT("Ecrit l'etat des semelles, des gants et de chaque trace du joueur (LogPreuves). Nettoyeur.Traces gants : met d'abord les gants."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTraces));
}

#endif // !UE_BUILD_SHIPPING
