#include "Corps.h"

#include "ComposantSaignement.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EtatCorpsDataAsset.h"
#include "HAL/IConsoleManager.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceTypeDataAsset.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Outils/InventaireComponent.h"
#include "Nettoyeur/Outils/Outil.h"
#include "Nettoyeur/Outils/ToolDataAsset.h"
#include "PartieCorps.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogCorps);

#define LOCTEXT_NAMESPACE "Corps"

namespace
{
	/**
	 * Cree une forme decorative du proxy : attachee a Parent, sans collision (la seule
	 * collision du corps est la boite racine), sans ombre portee inutile a regler ici.
	 */
	UStaticMeshComponent* CreerForme(AActor* Acteur, USceneComponent* Parent, const TCHAR* Nom, UStaticMesh* Mesh,
		const FVector& Position, const FRotator& Rotation, const FVector& Echelle)
	{
		UStaticMeshComponent* Forme = Acteur->CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		Forme->SetupAttachment(Parent);
		if (Mesh)
		{
			Forme->SetStaticMesh(Mesh);
		}
		Forme->SetRelativeLocation(Position);
		Forme->SetRelativeRotation(Rotation);
		Forme->SetRelativeScale3D(Echelle);

		// Decoratif : NoCollision. La visee, la physique, les volumes ne voient que la
		// boite racine. (Un composant sans collision n'est pas « soude » au corps
		// physique : il suit simplement sa position.)
		Forme->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Forme->SetGenerateOverlapEvents(false);
		Forme->SetCanEverAffectNavigation(false);
		return Forme;
	}
}

ACorps::ACorps()
{
	// Pas de Tick : le corps ne change que sur une action (E, R, housse).
	PrimaryActorTick.bCanEverTick = false;

	/*
	 * Le seul corps physique : une boite qui englobe tout le corps couche (162 cm de
	 * long, tete vers +X, dos au sol). Une boite plutot que le tronc lui-meme :
	 * - les formes du proxy ont chacune leur echelle ; si le tronc (mis a l'echelle)
	 *   etait la racine, ses enfants heriteraient de son echelle (bras deformes) ;
	 * - la boite couvre aussi la tete et les jambes : on vise, on traine et on range
	 *   le corps entier, et il ne traverse pas les murs a moitie.
	 */
	CorpsPhysique = CreateDefaultSubobject<UBoxComponent>(TEXT("CorpsPhysique"));
	SetRootComponent(CorpsPhysique);
	CorpsPhysique->InitBoxExtent(FVector(81.0f, 30.0f, 11.0f));
	CorpsPhysique->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	CorpsPhysique->SetSimulatePhysics(true);
	CorpsPhysique->SetGenerateOverlapEvents(true);
	// Le joueur ne monte pas dessus comme sur une marche (il serait projete).
	CorpsPhysique->CanCharacterStepUpOn = ECB_No;
	// Amortissement : un corps traine ne glisse pas comme sur de la glace.
	CorpsPhysique->SetLinearDamping(1.0f);
	CorpsPhysique->SetAngularDamping(2.0f);
	CorpsPhysique->ShapeColor = FColor(200, 30, 30);

	// Formes de base du moteur (la piste art les remplacera).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* MeshCube = Cube.Succeeded() ? Cube.Object : nullptr;
	UStaticMesh* MeshSphere = Sphere.Succeeded() ? Sphere.Object : nullptr;
	UStaticMesh* MeshCylindre = Cylindre.Succeeded() ? Cylindre.Object : nullptr;

	/*
	 * Mesures (cm). Les formes du moteur font 100 cm et sont centrees : echelle 0,55 = 55 cm.
	 * Le cylindre est debout (axe Z) : tangage (Pitch) 90° le couche le long de X.
	 *   Tete   : sphere 22 cm, centre X = +70            (de +59 a +81)
	 *   Tronc  : 55 x 38 x 20 cm, centre X = +31,5        (de +4 a +59)
	 *   Bras   : 60 cm, diametre 10, X = +27, Y = -24 / +24 (de l'epaule +57 a la main -3)
	 *   Jambes : 85 cm, diametre 14, X = -38,5, Y = -10 / +10 (de +4 a -81)
	 *   Clous  : 30 cm, diametre 3, debout dans chaque main (X = -3, Y = -24 / +24)
	 */
	const FRotator Couche(90.0f, 0.0f, 0.0f);
	Tronc = CreerForme(this, CorpsPhysique, TEXT("Tronc"), MeshCube,
		FVector(31.5f, 0.0f, 0.0f), FRotator::ZeroRotator, FVector(0.55f, 0.38f, 0.20f));
	Tete = CreerForme(this, CorpsPhysique, TEXT("Tete"), MeshSphere,
		FVector(70.0f, 0.0f, 0.0f), FRotator::ZeroRotator, FVector(0.22f));
	BrasGauche = CreerForme(this, CorpsPhysique, TEXT("BrasGauche"), MeshCylindre,
		FVector(27.0f, -24.0f, 0.0f), Couche, FVector(0.10f, 0.10f, 0.60f));
	BrasDroit = CreerForme(this, CorpsPhysique, TEXT("BrasDroit"), MeshCylindre,
		FVector(27.0f, 24.0f, 0.0f), Couche, FVector(0.10f, 0.10f, 0.60f));
	JambeGauche = CreerForme(this, CorpsPhysique, TEXT("JambeGauche"), MeshCylindre,
		FVector(-38.5f, -10.0f, 0.0f), Couche, FVector(0.14f, 0.14f, 0.85f));
	JambeDroite = CreerForme(this, CorpsPhysique, TEXT("JambeDroite"), MeshCylindre,
		FVector(-38.5f, 10.0f, 0.0f), Couche, FVector(0.14f, 0.14f, 0.85f));
	ClouGauche = CreerForme(this, CorpsPhysique, TEXT("ClouGauche"), MeshCylindre,
		FVector(-3.0f, -24.0f, 5.0f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.30f));
	ClouDroit = CreerForme(this, CorpsPhysique, TEXT("ClouDroit"), MeshCylindre,
		FVector(-3.0f, 24.0f, 5.0f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.30f));

	// Pull (R) et Decrocher (E) passent par le profil, comme les autres interactions (D002).
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Pull);
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Decrocher);

	ComposantPreuve = CreateDefaultSubobject<UEvidenceComponent>(TEXT("ComposantPreuve"));
	Saignement = CreateDefaultSubobject<UComposantSaignement>(TEXT("Saignement"));

	TexteCloue = LOCTEXT("Cloue", "Il est cloué au sol");
	TexteOutilManquant = LOCTEXT("OutilManquant", "Il faut un pied-de-biche");
}

void ACorps::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Dans l'editeur (placement, changement d'EtatCorps dans les Details) : le level
	// designer voit tout de suite un corps sans tete, sans membres, ou cloue.
	bCloue = EtatCorps && EtatCorps->bCloue;
	AppliquerApparence();
}

void ACorps::BeginPlay()
{
	// AVANT Super::BeginPlay : Super lance le BeginPlay des composants, donc
	// l'enregistrement de la preuve. La gravite de l'etat doit deja y etre.
	AppliquerGraviteEtat();

	Super::BeginPlay();

	// Etat de depart, recopie du Data Asset (jamais modifie ensuite).
	bCloue = EtatCorps && EtatCorps->bCloue;
	ProgressionDecrochage = 0.0f;
	AppliquerApparence();

	if (CorpsPhysique)
	{
		CorpsPhysique->SetMassOverrideInKg(NAME_None, MasseKg, true);

		// Cloue : immobile. Sans physique, le Pull est refuse (InteractionComponent
		// exige un objet qui simule) et le joueur recoit le message TexteCloue.
		if (bCloue)
		{
			CorpsPhysique->SetSimulatePhysics(false);
		}
	}

	if (bCloue && !OutilDecrocher)
	{
		UE_LOG(LogCorps, Warning, TEXT("Corps %s : cloue mais OutilDecrocher est vide (DA_Outil_PiedDeBiche), il ne pourra pas etre decroche."),
			*GetActorNameOrLabel());
	}
}

void ACorps::AppliquerGraviteEtat()
{
	if (!EtatCorps || !ComposantPreuve || EtatCorps->GraviteSupplementaire <= 0.0f)
	{
		return;
	}

	// Base : la gravite que la preuve aurait eue (type, ou surcharge de l'instance).
	// On passe en surcharge pour que la recopie du type (BeginPlay de la preuve, D020)
	// garde notre total au lieu de remettre la gravite du type.
	const float Base = (ComposantPreuve->bSurchargerGravite || !ComposantPreuve->TypePreuve)
		? ComposantPreuve->Gravite
		: ComposantPreuve->TypePreuve->GraviteParDefaut;
	ComposantPreuve->bSurchargerGravite = true;
	ComposantPreuve->Gravite = Base + EtatCorps->GraviteSupplementaire;
}

void ACorps::AppliquerApparence()
{
	const bool bTete = !EtatCorps || EtatCorps->bTeteVisible;
	const bool bBras = !EtatCorps || EtatCorps->bBrasVisibles;
	const bool bJambes = !EtatCorps || EtatCorps->bJambesVisibles;

	// SetVisibility (et non SetHiddenInGame) : la forme disparait aussi dans l'editeur.
	if (Tete) { Tete->SetVisibility(bTete); }
	if (BrasGauche) { BrasGauche->SetVisibility(bBras); }
	if (BrasDroit) { BrasDroit->SetVisibility(bBras); }
	if (JambeGauche) { JambeGauche->SetVisibility(bJambes); }
	if (JambeDroite) { JambeDroite->SetVisibility(bJambes); }
	if (ClouGauche) { ClouGauche->SetVisibility(bCloue); }
	if (ClouDroit) { ClouDroit->SetVisibility(bCloue); }
}

bool ACorps::EstOutilDecrocher(const UToolDataAsset* Outil) const
{
	return Outil && OutilDecrocher && Outil == OutilDecrocher;
}

bool ACorps::Decrocher(AActor* Utilisateur)
{
	if (!bCloue)
	{
		return false;
	}

	UInventaireComponent* Inventaire = Utilisateur ? Utilisateur->FindComponentByClass<UInventaireComponent>() : nullptr;
	const AOutil* OutilEnMain = Inventaire ? Inventaire->GetOutilEnMain() : nullptr;
	if (!EstOutilDecrocher(OutilEnMain ? OutilEnMain->DonneesOutil.Get() : nullptr))
	{
		// Mains vides ou mauvais outil : on le dit, rien ne change (le prompt le dit aussi).
		UE_LOG(LogCorps, Display, TEXT("Decrocher %s : il faut le pied-de-biche en main."), *GetActorNameOrLabel());
		if (Inventaire)
		{
			Inventaire->AfficherMessage(TexteOutilManquant);
		}
		return false;
	}

	ProgressionDecrochage = FMath::Min(ProgressionDecrochage + ProgressionParAppui, 1.0f);
	UE_LOG(LogCorps, Display, TEXT("Decrocher %s : %.0f %%"), *GetActorNameOrLabel(), 100.0f * ProgressionDecrochage);

	// Tolerance : 3 x 0,34 = 1,02 (borne a 1) ; avec d'autres pas, un reste minuscule
	// du calcul en float ne doit pas demander un appui de plus.
	if (ProgressionDecrochage >= 1.0f - UE_KINDA_SMALL_NUMBER)
	{
		TerminerDecrochage();
	}
	return true;
}

void ACorps::ForcerDecrochage()
{
	if (bCloue)
	{
		TerminerDecrochage();
	}
}

void ACorps::TerminerDecrochage()
{
	bCloue = false;
	ProgressionDecrochage = 1.0f;
	AppliquerApparence();

	// La physique revient : le corps tombe a plat et peut etre traine tout de suite.
	if (CorpsPhysique)
	{
		CorpsPhysique->SetSimulatePhysics(true);
		CorpsPhysique->WakeRigidBody();
	}

	UE_LOG(LogCorps, Display, TEXT("Corps %s decroche : il peut etre traine."), *GetActorNameOrLabel());
}

bool ACorps::EstDansHousse() const
{
	return ComposantPreuve && ComposantPreuve->Emplacement == EEvidenceEmplacement::Contenant;
}

void ACorps::LoguerEtat() const
{
	UE_LOG(LogCorps, Display,
		TEXT("Corps %s | Etat = %s | Cloue = %s (decrochage %.0f %%) | Dans la housse = %s | Gravite = %.2f | Emplacement = %s | Taches creees = %d / %d (%.0f cm depuis la derniere)%s"),
		*GetActorNameOrLabel(),
		EtatCorps ? *EtatCorps->GetName() : TEXT("aucun"),
		bCloue ? TEXT("oui") : TEXT("non"),
		100.0f * ProgressionDecrochage,
		EstDansHousse() ? TEXT("oui") : TEXT("non"),
		ComposantPreuve ? ComposantPreuve->Gravite : 0.0f,
		ComposantPreuve ? *StaticEnum<EEvidenceEmplacement>()->GetNameStringByValue(static_cast<int64>(ComposantPreuve->Emplacement)) : TEXT("?"),
		Saignement ? Saignement->GetNombreTachesCreees() : 0,
		Saignement ? Saignement->MaxTachesCreees : 0,
		Saignement ? Saignement->GetDistanceDepuisDerniereTache() : 0.0f,
		Saignement && !Saignement->EstActif() ? TEXT(" | ne saigne plus") : TEXT(""));
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/** Monde de jeu (PIE ou Game), meme si la commande est tapee depuis le monde de l'editeur. */
	UWorld* TrouverMondeDeJeuCorps(UWorld* MondeDonne)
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

		UE_LOG(LogCorps, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	/** Vrai si l'acteur porte ce nom (nom interne ou libelle de l'Organiseur), sans tenir compte des majuscules. */
	bool PorteLeNom(const AActor* Acteur, const FString& Nom)
	{
		return Acteur && (Acteur->GetName().Equals(Nom, ESearchCase::IgnoreCase)
			|| Acteur->GetActorNameOrLabel().Equals(Nom, ESearchCase::IgnoreCase));
	}

	void ExecuterCorps(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		UWorld* Monde = TrouverMondeDeJeuCorps(MondeDonne);
		if (!Monde)
		{
			return;
		}

		int32 Nombre = 0;
		for (TActorIterator<ACorps> It(Monde); It; ++It)
		{
			It->LoguerEtat();
			++Nombre;
		}
		for (TActorIterator<APartieCorps> It(Monde); It; ++It)
		{
			It->LoguerEtat();
			++Nombre;
		}
		UE_LOG(LogCorps, Display, TEXT("Nettoyeur.Corps : %d corps / partie(s)."), Nombre);
	}

	void ExecuterTestDecrocher(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		UWorld* Monde = TrouverMondeDeJeuCorps(MondeDonne);
		if (!Monde)
		{
			return;
		}

		// Sans argument : le premier corps cloue. Avec un nom : ce corps-la.
		for (TActorIterator<ACorps> It(Monde); It; ++It)
		{
			const bool bCible = Args.Num() > 0 ? PorteLeNom(*It, Args[0]) : It->EstCloue();
			if (bCible)
			{
				It->ForcerDecrochage();
				It->LoguerEtat();
				return;
			}
		}
		UE_LOG(LogCorps, Warning, TEXT("Nettoyeur.TestDecrocher : aucun corps %s."),
			Args.Num() > 0 ? *FString::Printf(TEXT("nomme %s"), *Args[0]) : TEXT("cloue"));
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeCorps(
		TEXT("Nettoyeur.Corps"),
		TEXT("Ecrit l'etat de chaque corps et partie de corps : etat, cloue, dans la housse, gravite, taches creees (LogCorps)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterCorps));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestDecrocher(
		TEXT("Nettoyeur.TestDecrocher"),
		TEXT("Test : decroche tout de suite un corps cloue, sans outil. Nettoyeur.TestDecrocher [nom du corps]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestDecrocher));
}

#endif // !UE_BUILD_SHIPPING
