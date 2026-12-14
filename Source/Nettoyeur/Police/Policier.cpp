#include "Policier.h"

#include "CheminRonde.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogPolice);

namespace
{
	/** Plus grand pas d'un seul balayage (cm) : a vitesse x10, on decoupe le trajet d'une image. */
	constexpr float PasMaximal = 25.0f;

	/** Distance (cm, au sol) a laquelle un point est considere atteint. */
	constexpr float ToleranceArrivee = 5.0f;

	/** Nombre maximal d'objets deplacables ignores par un seul balayage (securite de la boucle). */
	constexpr int32 MaxObjetsTraverses = 16;

	/**
	 * D033 : balayage de la capsule du policier qui TRAVERSE les objets deplacables.
	 * Un objet qui simule la physique (caisse, corps, housse, outil, preuve portable)
	 * ne l'arrete pas : on l'ajoute aux composants ignores et on recommence le meme
	 * balayage. Seuls les murs et le decor fixe (ou le joueur) l'arretent.
	 * Vrai = bloque par un obstacle (Impact rempli) ; faux = passage libre.
	 */
	bool BalayerSansObjetsDeplacables(const UWorld& Monde, FHitResult& Impact, const FVector& Depart, const FVector& Arrivee,
		const FQuat& Rotation, ECollisionChannel Canal, const FCollisionShape& Forme,
		FCollisionQueryParams Parametres, const FCollisionResponseParams& Reponses)
	{
		for (int32 Essai = 0; Essai <= MaxObjetsTraverses; ++Essai)
		{
			if (!Monde.SweepSingleByChannel(Impact, Depart, Arrivee, Rotation, Canal, Forme, Parametres, Reponses))
			{
				return false;
			}

			UPrimitiveComponent* Touche = Impact.GetComponent();
			if (!Touche || !Touche->IsSimulatingPhysics())
			{
				return true; // mur, sol, decor fixe, joueur
			}
			Parametres.AddIgnoredComponent(Touche); // objet deplacable : on passe au travers
		}
		return true; // trop d'objets empiles : on considere le passage bloque
	}

	/** Nom C++ d'une valeur d'enum de la police (ex. "Marche"). Nom propre au fichier (unity build). */
	template <typename TEnum>
	FString NomEnumPolice(TEnum Valeur)
	{
		const UEnum* Enum = StaticEnum<TEnum>();
		return Enum ? Enum->GetNameStringByValue(static_cast<int64>(Valeur)) : FString(TEXT("?"));
	}

	/** Cree une forme de base decorative, sans collision, attachee a Parent. */
	UStaticMeshComponent* CreerForme(AActor* Proprietaire, USceneComponent* Parent, const TCHAR* Nom,
		UStaticMesh* Mesh, const FVector& Position, const FVector& Echelle)
	{
		UStaticMeshComponent* Forme = Proprietaire->CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		Forme->SetupAttachment(Parent);
		Forme->SetStaticMesh(Mesh);
		Forme->SetRelativeLocation(Position);
		Forme->SetRelativeScale3D(Echelle);
		// Decor seulement : ni la visee du joueur, ni les rayons, ni le balayage ne le voient.
		Forme->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Forme->SetGenerateOverlapEvents(false);
		Forme->SetCanEverAffectNavigation(false);
		return Forme;
	}
}

// ---------------------------------------------------------------------------
// Construction et cycle de vie
// ---------------------------------------------------------------------------

APolicier::APolicier()
{
	// Tick pour la MARCHE seulement (un mouvement fluide se calcule a chaque image) ;
	// eteint au depart, allume par DemarrerRonde, eteint a la fin. Le regard, lui,
	// passe par une minuterie (5 fois par seconde suffisent).
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Pas de controleur d'IA : un pion pose dans le niveau en recevrait un par defaut.
	AutoPossessAI = EAutoPossessAI::Disabled;

	// Racine : capsule de 180 cm (demi-hauteur 90), pivot au centre.
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	SetRootComponent(Capsule);
	Capsule->InitCapsuleSize(35.0f, 90.0f);
	Capsule->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	// R5 (D033) : requetes seulement, pas de corps physique (voir BeginPlay).
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->CanCharacterStepUpOn = ECB_No;
	Capsule->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// Corps : cylindre de 60 x 145 cm, du sol (-90) a 55 cm au-dessus du centre.
	MeshCorps = CreerForme(this, Capsule, TEXT("MeshCorps"), Cylindre.Succeeded() ? Cylindre.Object : nullptr,
		FVector(0.0f, 0.0f, -17.5f), FVector(0.6f, 0.6f, 1.45f));

	// Yeux : 70 cm au-dessus du centre = 160 cm au-dessus du sol.
	PivotRegard = CreateDefaultSubobject<USceneComponent>(TEXT("PivotRegard"));
	PivotRegard->SetupAttachment(Capsule);
	PivotRegard->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));

	// Tete (sphere de 30 cm) et casquette (40 x 32 x 8 cm, decalee de 8 cm vers l'avant :
	// la visiere depasse du visage et montre ou il regarde). Toutes deux tournent avec le regard.
	MeshTete = CreerForme(this, PivotRegard, TEXT("MeshTete"), Sphere.Succeeded() ? Sphere.Object : nullptr,
		FVector::ZeroVector, FVector(0.3f));
	MeshCasquette = CreerForme(this, PivotRegard, TEXT("MeshCasquette"), Cube.Succeeded() ? Cube.Object : nullptr,
		FVector(8.0f, 0.0f, 13.0f), FVector(0.4f, 0.32f, 0.08f));
}

void APolicier::BeginPlay()
{
	Super::BeginPlay();

	// Cache jusqu'a la ronde : invisible et sans collision (le joueur ne bute pas dessus).
	Etat = EEtatPolicier::Cache;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
	OrienterRegard(0.0f);

	// R5 (D033) : la capsule n'existe que pour les REQUETES (balayages de marche,
	// rayons du joueur, Character Movement du joueur qui bute dessus), pas dans la
	// simulation physique. Sans cela, le moteur physique repousse chaque objet qu'elle
	// traverse (housse, corps, caisse deplaces de plusieurs metres). Les reponses par
	// canal (profil Pawn : Visibility, Pawn...) ne changent pas. Applique ici, au
	// BeginPlay, et pas seulement dans le constructeur : une instance deja posee ou un
	// Blueprint qui aurait surcharge le reglage le recoit quand meme.
	if (Capsule)
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

void APolicier::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// R2 (QA T010) : un policier DETRUIT en pleine ronde (Destroy, pas la fin du jeu ou
	// un changement de niveau) ne finira jamais son chemin : on previent la mission
	// comme s'il l'avait fini, sinon la ronde attendrait pour rien. Hors ronde,
	// SignalerFinChemin ne fait rien.
	const bool bEnRoute = Etat == EEtatPolicier::Marche || Etat == EEtatPolicier::Arret || Etat == EEtatPolicier::Bloque;
	ArreterRonde();
	if (bEnRoute && EndPlayReason == EEndPlayReason::Destroyed)
	{
		if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
		{
			UE_LOG(LogPolice, Display, TEXT("Policier %s detruit pendant la ronde : il ne compte plus."), *GetActorNameOrLabel());
			Mission->SignalerFinChemin(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

bool APolicier::DemarrerRonde()
{
	if (!Chemin || Chemin->GetNombrePoints() == 0)
	{
		UE_LOG(LogPolice, Warning, TEXT("Policier %s : aucun chemin (ou chemin sans point), il ne fait pas la ronde."),
			*GetActorNameOrLabel());
		return false;
	}

	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return false;
	}

	// Apparait la ou le level designer l'a pose (l'entree), pose au sol.
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	PoserAuSol();

	IndexPoint = 0;
	TempsDansEtat = 0.0f;
	TempsBloqueSurPoint = 0.0f;
	HeureDebutJoueurVu = -1.0;
	NombrePreuvesVues = 0;
	Etat = EEtatPolicier::Marche;
	OrienterRegard(0.0f);
	SetActorTickEnabled(true);

	// Regard : tout de suite (delai 0), puis toutes les IntervalleRegard secondes.
	Monde->GetTimerManager().SetTimer(MinuterieRegard, this, &APolicier::Regarder,
		FMath::Max(IntervalleRegard, 0.05f), true, 0.0f);

	UE_LOG(LogPolice, Display, TEXT("Policier %s : debut de la ronde (%d point(s), chemin %s)."),
		*GetActorNameOrLabel(), Chemin->GetNombrePoints(), *Chemin->GetActorNameOrLabel());
	return true;
}

void APolicier::ArreterRonde()
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieRegard);
	}
	SetActorTickEnabled(false);

	// R4 (QA T010) : il ne regarde plus, donc il ne « voit » plus le joueur (Ronde.Etat).
	HeureDebutJoueurVu = -1.0;

	if (Etat != EEtatPolicier::Cache)
	{
		Etat = EEtatPolicier::Fini;
	}
}

// ---------------------------------------------------------------------------
// Deplacement (Tick)
// ---------------------------------------------------------------------------

void APolicier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Temps « de la ronde » : la commande Nettoyeur.Ronde.Vitesse l'accelere.
	const float Dt = DeltaSeconds * FMath::Max(MultiplicateurTemps, 0.01f);

	switch (Etat)
	{
	case EEtatPolicier::Marche:
		Marcher(Dt);
		break;

	case EEtatPolicier::Arret:
	{
		TempsDansEtat += Dt;
		const float Duree = FMath::Max(DureeArret, UE_KINDA_SMALL_NUMBER);

		// Balayage : un aller-retour complet pendant l'arret, sur une sinusoide :
		// 0 -> +Angle -> 0 -> -Angle -> 0. Il commence et finit en regardant devant lui.
		const float Phase = FMath::Clamp(TempsDansEtat / Duree, 0.0f, 1.0f);
		OrienterRegard(AngleBalayage * FMath::Sin(2.0f * UE_PI * Phase));

		if (TempsDansEtat >= DureeArret)
		{
			OrienterRegard(0.0f);
			PasserAuPointSuivant();
		}
		break;
	}

	case EEtatPolicier::Bloque:
		TempsDansEtat += Dt;
		TempsBloqueSurPoint += Dt;
		if (TempsBloqueSurPoint >= DureeMaxBloque)
		{
			UE_LOG(LogPolice, Display, TEXT("Policier %s : bloque depuis %.1f s, il renonce au point %d."),
				*GetActorNameOrLabel(), TempsBloqueSurPoint, IndexPoint);
			PasserAuPointSuivant();
		}
		else if (TempsDansEtat >= DureeAttenteBloque)
		{
			// On reessaie ; si c'est toujours bloque, Marcher nous remettra ici.
			Etat = EEtatPolicier::Marche;
			TempsDansEtat = 0.0f;
		}
		break;

	default:
		break;
	}
}

void APolicier::Marcher(float Dt)
{
	if (!Chemin)
	{
		FinirChemin();
		return;
	}

	// Distance au point, AU SOL (X et Y) : la hauteur vient du sol, pas du point.
	FVector VersPoint = Chemin->GetPositionMonde(IndexPoint) - GetActorLocation();
	VersPoint.Z = 0.0f;
	const float Distance = VersPoint.Size();
	if (Distance <= ToleranceArrivee)
	{
		ArriverAuPoint();
		return;
	}

	const FVector Direction = VersPoint / Distance;

	// Se tourner vers la direction de marche, a vitesse constante (pas d'a-coup).
	const FRotator Cap(0.0f, Direction.Rotation().Yaw, 0.0f);
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Cap, Dt, VitesseRotation));

	// Avancer de vitesse x temps, sans depasser le point, par pas de 25 cm au plus.
	float Reste = FMath::Min(VitesseMarche * Dt, Distance);
	while (Reste > UE_KINDA_SMALL_NUMBER)
	{
		const float Pas = FMath::Min(Reste, PasMaximal);
		if (!Avancer(Direction * Pas))
		{
			// Quelque chose bloque : attendre, puis reessayer (Tick, etat Bloque).
			if (TempsBloqueSurPoint <= 0.0f)
			{
				UE_LOG(LogPolice, Display, TEXT("Policier %s : passage bloque vers le point %d, il attend."),
					*GetActorNameOrLabel(), IndexPoint);
			}
			Etat = EEtatPolicier::Bloque;
			TempsDansEtat = 0.0f;
			return;
		}
		Reste -= Pas;
	}
}

bool APolicier::Avancer(const FVector& DeplacementHorizontal)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Capsule)
	{
		return false;
	}

	const FVector Haut(0.0f, 0.0f, 1.0f);
	const FVector Position = GetActorLocation();
	const FCollisionShape Forme = Capsule->GetCollisionShape();
	const FQuat Rotation = Capsule->GetComponentQuat();

	// On ignore le policier lui-meme ; la capsule repond comme dans le jeu (profil Pawn :
	// murs, decor, joueur la bloquent ; les volumes Trigger non ; D033 : les objets qui
	// simulent la physique sont traverses, voir BalayerSansObjetsDeplacables).
	FCollisionQueryParams Parametres(FName(TEXT("MarchePolicier")), false, this);
	const FCollisionResponseParams Reponses(Capsule->GetCollisionResponseToChannels());
	const ECollisionChannel Canal = Capsule->GetCollisionObjectType();

	// 1. Soulever de HauteurMarche puis balayer a l'horizontale : le sol, une marche ou
	//    une rampe plus basses que HauteurMarche ne bloquent pas ; un mur, si. D033 : les
	//    objets deplacables (qui simulent la physique) sont traverses, jamais bloquants.
	const FVector Depart = Position + Haut * HauteurMarche;
	const FVector Arrivee = Depart + FVector(DeplacementHorizontal.X, DeplacementHorizontal.Y, 0.0f);
	FHitResult Impact;
	if (BalayerSansObjetsDeplacables(*Monde, Impact, Depart, Arrivee, Rotation, Canal, Forme, Parametres, Reponses))
	{
		return false; // obstacle (ou capsule deja dans un objet au depart)
	}

	// 2. Redescendre jusqu'au sol (au plus HauteurMarche + 100 cm sous la position de depart).
	FVector NouvellePosition = Arrivee - Haut * HauteurMarche;
	FHitResult Sol;
	if (BalayerSansObjetsDeplacables(*Monde, Sol, Arrivee, Arrivee - Haut * (HauteurMarche + 100.0f), Rotation, Canal, Forme, Parametres, Reponses)
		&& !Sol.bStartPenetrating)
	{
		// Pour un balayage, Location = centre de la forme au moment du contact.
		NouvellePosition = Sol.Location;
	}

	SetActorLocation(NouvellePosition);
	return true;
}

void APolicier::PoserAuSol()
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Capsule)
	{
		return;
	}

	// Depuis 100 cm au-dessus jusqu'a 300 cm en dessous : la capsule descend jusqu'au sol.
	const FVector Position = GetActorLocation();
	FCollisionQueryParams Parametres(FName(TEXT("SolPolicier")), false, this);
	FHitResult Sol;
	if (BalayerSansObjetsDeplacables(*Monde, Sol, Position + FVector(0.0f, 0.0f, 100.0f), Position - FVector(0.0f, 0.0f, 300.0f),
		Capsule->GetComponentQuat(), Capsule->GetCollisionObjectType(), Capsule->GetCollisionShape(), Parametres,
		FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()))
		&& !Sol.bStartPenetrating)
	{
		SetActorLocation(Sol.Location);
	}
}

void APolicier::ArriverAuPoint()
{
	TempsBloqueSurPoint = 0.0f;

	if (Chemin && Chemin->EstArret(IndexPoint) && DureeArret > 0.0f)
	{
		UE_LOG(LogPolice, Display, TEXT("Policier %s : arret au point %d (%.1f s)."),
			*GetActorNameOrLabel(), IndexPoint, DureeArret / FMath::Max(MultiplicateurTemps, 0.01f));
		Etat = EEtatPolicier::Arret;
		TempsDansEtat = 0.0f;
		return;
	}

	PasserAuPointSuivant();
}

void APolicier::PasserAuPointSuivant()
{
	TempsDansEtat = 0.0f;
	TempsBloqueSurPoint = 0.0f;

	if (!Chemin || IndexPoint + 1 >= Chemin->GetNombrePoints())
	{
		FinirChemin();
		return;
	}

	++IndexPoint;
	Etat = EEtatPolicier::Marche;
}

void APolicier::FinirChemin()
{
	ArreterRonde();
	Etat = EEtatPolicier::Fini;
	UE_LOG(LogPolice, Display, TEXT("Policier %s : fin du chemin (%d preuve(s) vue(s))."),
		*GetActorNameOrLabel(), NombrePreuvesVues);

	// En dernier : si c'etait le dernier policier, la mission se termine ici.
	if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		Mission->SignalerFinChemin(this);
	}
}

void APolicier::OrienterRegard(float AngleLacet)
{
	if (PivotRegard)
	{
		// Tangage negatif = regarder vers le bas. Lacet = gauche / droite.
		PivotRegard->SetRelativeRotation(FRotator(-InclinaisonRegard, AngleLacet, 0.0f));
	}
}

// ---------------------------------------------------------------------------
// Regard (minuterie)
// ---------------------------------------------------------------------------

void APolicier::Regarder()
{
	UWorld* Monde = GetWorld();
	UMissionSubsystem* Mission = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr;
	if (!Mission || Mission->GetPhase() != EPhaseMission::Ronde || !PivotRegard)
	{
		return;
	}

	if (bAfficherDebugVision)
	{
		const float AngleRad = FMath::DegreesToRadians(DemiAngleVision);
		DrawDebugCone(Monde, PivotRegard->GetComponentLocation(), PivotRegard->GetForwardVector(), PorteeVision,
			AngleRad, AngleRad, 16, FColor::Yellow, false, IntervalleRegard);
		if (Chemin)
		{
			Chemin->DessinerDebug(IntervalleRegard);
		}
	}

	const APlayerController* Controleur = Monde->GetFirstPlayerController();
	const APawn* Joueur = Controleur ? Controleur->GetPawn() : nullptr;

	// 1. Les preuves. La regle « visible par la police » est celle de la preuve
	//    (PeutEtreVueParPolice : Active, Directe, pas evacuee, pas deja vue) ;
	//    « portee par le joueur » est celle de la mission (EstPorteParJoueur) : ce que
	//    le joueur porte n'est pas vu a part, c'est le joueur qu'on voit.
	if (const UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
	{
		for (UEvidenceComponent* Preuve : Registre->GetPreuves())
		{
			if (!Preuve || !Preuve->PeutEtreVueParPolice()
				|| UMissionSubsystem::EstPorteParJoueur(Preuve->GetOwner(), Joueur))
			{
				continue;
			}

			// Acteur a regarder : la preuve, ou la housse qui la contient (D029).
			const AActor* Cible = Preuve->GetActeurVisible();
			if (!Cible)
			{
				continue;
			}

			// Deux points : le centre de la forme principale, et juste au-dessus d'elle
			// (une tache plate : le rayon vers le centre touche la tache elle-meme,
			// celui du dessus passe au-dessus du sol).
			const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Cible->GetRootComponent());
			FVector Centre;
			FVector DemiTaille;
			if (Forme)
			{
				Centre = Forme->Bounds.Origin;
				DemiTaille = Forme->Bounds.BoxExtent;
			}
			else
			{
				Cible->GetActorBounds(true, Centre, DemiTaille);
			}
			const TArray<FVector> PointsVises = {
				Centre,
				Centre + FVector(0.0f, 0.0f, DemiTaille.Z + MargeAuDessusPreuve)
			};

			if (VoitActeur(Cible, PointsVises) && Preuve->MarquerVueParPolice())
			{
				++NombrePreuvesVues;
				const FString Contenant = (Cible != Preuve->GetOwner())
					? FString::Printf(TEXT(", dans %s"), *Cible->GetActorNameOrLabel()) : FString();
				UE_LOG(LogPolice, Display, TEXT("Policier %s voit la preuve %s (%s) : gravite %.2f, intensite %.2f%s."),
					*GetActorNameOrLabel(), *Preuve->GetOwner()->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(),
					Preuve->Gravite, Preuve->IntensiteVueParPolice, *Contenant);
			}
		}
	}

	// 2. Le joueur : la tete (point de vue) et le centre.
	if (!Joueur)
	{
		return;
	}

	const TArray<FVector> PointsJoueur = { Joueur->GetPawnViewLocation(), Joueur->GetActorLocation() };
	if (!VoitActeur(Joueur, PointsJoueur))
	{
		if (HeureDebutJoueurVu >= 0.0)
		{
			UE_LOG(LogPolice, Display, TEXT("Policier %s : le joueur est sorti de sa vue."), *GetActorNameOrLabel());
		}
		HeureDebutJoueurVu = -1.0;
		return;
	}

	const double Maintenant = Monde->GetTimeSeconds();
	if (HeureDebutJoueurVu < 0.0)
	{
		HeureDebutJoueurVu = Maintenant;
		UE_LOG(LogPolice, Display, TEXT("Policier %s voit le joueur."), *GetActorNameOrLabel());
	}

	// Tolerance : vu sans interruption depuis TempsAvantArrestation secondes (0 = tout de suite).
	if (Maintenant - HeureDebutJoueurVu >= TempsAvantArrestation)
	{
		UE_LOG(LogPolice, Display, TEXT("Policier %s : joueur vu depuis %.2f s, arrestation."),
			*GetActorNameOrLabel(), Maintenant - HeureDebutJoueurVu);
		Mission->SignalerArrestation(); // termine la mission et arrete tous les policiers
	}
}

bool APolicier::VoitActeur(const AActor* Cible, const TArray<FVector>& PointsVises) const
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Cible || !PivotRegard)
	{
		return false;
	}

	const FVector Yeux = PivotRegard->GetComponentLocation();
	const FVector Regard = PivotRegard->GetForwardVector(); // longueur 1
	const float CosLimite = FMath::Cos(FMath::DegreesToRadians(DemiAngleVision));

	FCollisionQueryParams Parametres(FName(TEXT("VisionPolicier")), false, this);

	for (const FVector& Point : PointsVises)
	{
		const FVector VersPoint = Point - Yeux;
		const float Distance = VersPoint.Size();
		if (Distance > PorteeVision || Distance < UE_KINDA_SMALL_NUMBER)
		{
			continue;
		}

		// Cone : produit scalaire de deux directions de longueur 1 = cosinus de leur angle.
		// Dans le cone si cet angle <= DemiAngleVision, donc si le cosinus >= cos(DemiAngle).
		if (FVector::DotProduct(VersPoint / Distance, Regard) < CosLimite)
		{
			continue;
		}

		// Rayon des yeux au point, canal Visibility : le premier objet bloquant l'arrete.
		FHitResult Impact;
		const bool bTouche = Monde->LineTraceSingleByChannel(Impact, Yeux, Point, ECC_Visibility, Parametres);
		const AActor* Touche = Impact.GetActor();
		const bool bLibre = !bTouche || Touche == Cible || (Touche && Touche->IsAttachedTo(Cible));

		if (bAfficherDebugVision)
		{
			DrawDebugLine(Monde, Yeux, bTouche && !bLibre ? Impact.ImpactPoint : Point,
				bLibre ? FColor::Green : FColor::Red, false, IntervalleRegard, 0, 1.5f);
		}

		if (bLibre)
		{
			return true; // un rayon libre suffit
		}
	}
	return false;
}

void APolicier::LoguerEtat() const
{
	const int32 NombrePoints = Chemin ? Chemin->GetNombrePoints() : 0;
	const FVector Position = GetActorLocation();
	UE_LOG(LogPolice, Display, TEXT("  %s | Etat = %s | Point %d/%d%s | Position = (%.0f ; %.0f ; %.0f) | Preuves vues = %d | Joueur vu = %s | Vitesse x%.1f | Debug = %s"),
		*GetActorNameOrLabel(),
		*NomEnumPolice(Etat),
		FMath::Min(IndexPoint + 1, NombrePoints), NombrePoints,
		Chemin && Chemin->EstArret(IndexPoint) ? TEXT(" (arret)") : TEXT(""),
		Position.X, Position.Y, Position.Z,
		NombrePreuvesVues,
		HeureDebutJoueurVu >= 0.0 ? TEXT("oui") : TEXT("non"),
		MultiplicateurTemps,
		bAfficherDebugVision ? TEXT("oui") : TEXT("non"));
}

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/** Monde de jeu (PIE ou Game). Nom propre a ce fichier (unity build). */
	UWorld* TrouverMondeDeJeuPolice(UWorld* MondeDonne)
	{
		if (MondeDonne && MondeDonne->IsGameWorld())
		{
			return MondeDonne;
		}

		if (GEngine)
		{
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* Monde = Contexte.World();
				if (Monde && Monde->IsGameWorld())
				{
					return Monde;
				}
			}
		}

		UE_LOG(LogPolice, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	void ExecuterRondeEtat(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		UWorld* Monde = TrouverMondeDeJeuPolice(MondeDonne);
		if (!Monde)
		{
			return;
		}

		const UMissionSubsystem* Mission = Monde->GetSubsystem<UMissionSubsystem>();
		int32 NombrePoliciers = 0;
		for (TActorIterator<APolicier> It(Monde); It; ++It)
		{
			++NombrePoliciers;
		}

		UE_LOG(LogPolice, Display, TEXT("Ronde : phase = %s | %d policier(s) dans le niveau%s"),
			Mission ? *NomEnumPolice(Mission->GetPhase()) : TEXT("?"),
			NombrePoliciers,
			NombrePoliciers == 0 ? TEXT(" (ronde simulee, T007)") : TEXT(""));

		for (TActorIterator<APolicier> It(Monde); It; ++It)
		{
			It->LoguerEtat();
		}

		// Preuves vues par la police (toutes, quel que soit le policier).
		if (const UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
		{
			int32 NombreVues = 0;
			for (const UEvidenceComponent* Preuve : Registre->GetPreuves())
			{
				if (Preuve && Preuve->bVueParPolice)
				{
					++NombreVues;
					UE_LOG(LogPolice, Display, TEXT("  Vue : %s (%s) gravite %.2f x intensite %.2f"),
						*Preuve->GetOwner()->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(),
						Preuve->Gravite, Preuve->IntensiteVueParPolice);
				}
			}
			UE_LOG(LogPolice, Display, TEXT("  %d preuve(s) vue(s) | Score vu par la police = %.1f %% (total %.2f)"),
				NombreVues, Registre->GetScoreVuParPolice(), Registre->GetTotalMaximal());
		}
	}

	void ExecuterRondeDebug(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		UWorld* Monde = TrouverMondeDeJeuPolice(MondeDonne);
		if (!Monde)
		{
			return;
		}

		// Sans argument : bascule. Avec 0 / 1 : force.
		bool bValeur = true;
		bool bForce = false;
		if (Args.Num() > 0)
		{
			bForce = true;
			bValeur = Args[0] != TEXT("0");
		}

		int32 Nombre = 0;
		for (TActorIterator<APolicier> It(Monde); It; ++It)
		{
			It->bAfficherDebugVision = bForce ? bValeur : !It->bAfficherDebugVision;
			++Nombre;
			UE_LOG(LogPolice, Display, TEXT("Policier %s : debug de la vision %s."),
				*It->GetActorNameOrLabel(), It->bAfficherDebugVision ? TEXT("affiche") : TEXT("cache"));
		}
		if (Nombre == 0)
		{
			UE_LOG(LogPolice, Display, TEXT("Nettoyeur.Ronde.Debug : aucun policier dans le niveau."));
		}
	}

	void ExecuterRondeVitesse(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		if (Args.Num() < 1 || !Args[0].IsNumeric() || FCString::Atof(*Args[0]) <= 0.0f)
		{
			UE_LOG(LogPolice, Warning, TEXT("Usage : Nettoyeur.Ronde.Vitesse <multiplicateur > 0> (1 = normal)"));
			return;
		}

		UWorld* Monde = TrouverMondeDeJeuPolice(MondeDonne);
		if (!Monde)
		{
			return;
		}

		const float Multiplicateur = FMath::Clamp(FCString::Atof(*Args[0]), 0.1f, 20.0f);
		for (TActorIterator<APolicier> It(Monde); It; ++It)
		{
			It->MultiplicateurTemps = Multiplicateur;
		}
		UE_LOG(LogPolice, Display, TEXT("Ronde : vitesse x%.1f (marche plus rapide, arrets plus courts)."), Multiplicateur);
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeRondeEtat(
		TEXT("Nettoyeur.Ronde.Etat"),
		TEXT("Ecrit l'etat de la ronde : phase, chaque policier (etat, point courant, preuves vues) et les preuves vues par la police (LogPolice)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterRondeEtat));

	FAutoConsoleCommandWithWorldAndArgs CommandeRondeDebug(
		TEXT("Nettoyeur.Ronde.Debug"),
		TEXT("Dessine (1) ou cache (0) le cone de vision, les rayons (vert libre, rouge bloque) et le chemin des policiers. Sans argument : bascule."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterRondeDebug));

	FAutoConsoleCommandWithWorldAndArgs CommandeRondeVitesse(
		TEXT("Nettoyeur.Ronde.Vitesse"),
		TEXT("Test : multiplie la vitesse des policiers et raccourcit leurs arrets. Nettoyeur.Ronde.Vitesse <x> (1 = normal, max 20)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterRondeVitesse));
}

#endif // !UE_BUILD_SHIPPING
