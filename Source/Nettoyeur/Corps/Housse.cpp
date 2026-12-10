#include "Housse.h"

#include "ComposantSaignement.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Corps.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "Nettoyeur/Mission/ZoneDehors.h"
#include "PartieCorps.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Housse"

AHousse::AHousse()
{
	// Pas de Tick : E, depots et zone Dehors sont des evenements.
	PrimaryActorTick.bCanEverTick = false;

	// Racine physique : une boite (meme raison que le corps : les formes visibles ont
	// leur propre echelle, qu'une racine mise a l'echelle transmettrait a ses enfants).
	CorpsPhysique = CreateDefaultSubobject<UBoxComponent>(TEXT("CorpsPhysique"));
	SetRootComponent(CorpsPhysique);
	CorpsPhysique->InitBoxExtent(FVector(95.0f, 35.0f, 8.0f));
	CorpsPhysique->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	CorpsPhysique->SetSimulatePhysics(true);
	CorpsPhysique->SetGenerateOverlapEvents(true);
	CorpsPhysique->CanCharacterStepUpOn = ECB_No;
	CorpsPhysique->SetLinearDamping(1.0f);
	CorpsPhysique->SetAngularDamping(2.0f);
	CorpsPhysique->ShapeColor = FColor(30, 30, 200);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* MeshCube = Cube.Succeeded() ? Cube.Object : nullptr;

	// Housse : 190 x 70 x 16 cm (cube du moteur de 100 cm, centre).
	MeshHousse = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshHousse"));
	MeshHousse->SetupAttachment(CorpsPhysique);
	MeshHousse->SetStaticMesh(MeshCube);
	MeshHousse->SetRelativeScale3D(FVector(1.9f, 0.7f, 0.16f));
	MeshHousse->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	MeshHousse->SetGenerateOverlapEvents(false);
	MeshHousse->SetCanEverAffectNavigation(false);

	// Fermeture eclair : bande de 170 x 4 cm, 1 cm, posee 0,5 cm au-dessus du dessus.
	MeshFermeture = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshFermeture"));
	MeshFermeture->SetupAttachment(CorpsPhysique);
	MeshFermeture->SetStaticMesh(MeshCube);
	MeshFermeture->SetRelativeLocation(FVector(0.0f, 0.0f, 9.0f));
	MeshFermeture->SetRelativeScale3D(FVector(1.7f, 0.04f, 0.01f));
	MeshFermeture->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	MeshFermeture->SetGenerateOverlapEvents(false);
	MeshFermeture->SetCanEverAffectNavigation(false);

	/*
	 * Volume de depot : 220 x 110 x 100 cm, de 10 cm sous la housse a 90 cm au-dessus.
	 * Plus grand que la housse (15 a 20 cm de chaque cote) : le corps traine vers elle
	 * y entre AVANT de la toucher (les deux corps physiques se repoussent).
	 * Trigger = requetes seulement : il n'est pas « soude » au corps physique de la
	 * housse (pas de masse, pas de contact), il suit simplement sa position.
	 */
	ZoneDepot = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneDepot"));
	ZoneDepot->SetupAttachment(CorpsPhysique);
	ZoneDepot->InitBoxExtent(FVector(110.0f, 55.0f, 50.0f));
	ZoneDepot->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	ZoneDepot->SetCollisionProfileName(TEXT("Trigger"));
	ZoneDepot->SetGenerateOverlapEvents(true);
	ZoneDepot->SetCanEverAffectNavigation(false);
	ZoneDepot->ShapeColor = FColor(0, 200, 0);
	ZoneDepot->SetHiddenInGame(true);

	Depot = CreateDefaultSubobject<UComposantDepot>(TEXT("Depot"));
	Depot->DefinirVolume(ZoneDepot);

	// Pull (R) pour la trainer, Utiliser (E) pour l'ouvrir / la fermer (D002, D025).
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Pull);
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Utiliser);

	TexteOuvrir = LOCTEXT("Ouvrir", "E : Ouvrir la housse");
	TexteFermer = LOCTEXT("Fermer", "E : Fermer la housse");
}

void AHousse::BeginPlay()
{
	// Avant Super::BeginPlay (qui lance le BeginPlay de Depot) : voir UComposantDepot::DefinirVolume.
	if (Depot)
	{
		Depot->DefinirVolume(ZoneDepot);
	}

	Super::BeginPlay();

	bOuverte = bOuverteAuDepart;
	MettreAJourApparence();

	if (CorpsPhysique)
	{
		CorpsPhysique->SetMassOverrideInKg(NAME_None, MasseKg, true);
	}

	if (Depot)
	{
		Depot->OnObjetDepose.AddUniqueDynamic(this, &AHousse::GererDepot);
	}
}

void AHousse::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Depot)
	{
		Depot->OnObjetDepose.RemoveDynamic(this, &AHousse::GererDepot);
	}

	Super::EndPlay(EndPlayReason);
}

void AHousse::Utiliser(AActor* Utilisateur)
{
	if (!UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return;
	}

	if (bOuverte)
	{
		Fermer();
	}
	else
	{
		Ouvrir();
	}
}

void AHousse::Ouvrir()
{
	if (bOuverte)
	{
		return;
	}

	bOuverte = true;
	MettreAJourApparence();
	UE_LOG(LogCorps, Display, TEXT("Housse %s ouverte (%d objet(s) dedans)."), *GetActorNameOrLabel(), Contenu.Num());

	// Ce qui est DEJA dans le volume (partie posee sur la housse fermee) n'enverra pas
	// de nouvel evenement d'entree : on l'examine maintenant.
	if (Depot)
	{
		Depot->ExaminerObjetsPresents();
	}
}

void AHousse::Fermer()
{
	if (!bOuverte)
	{
		return;
	}

	bOuverte = false;
	MettreAJourApparence();
	UE_LOG(LogCorps, Display, TEXT("Housse %s fermee (%d objet(s) dedans)."), *GetActorNameOrLabel(), Contenu.Num());

	// Correctif R1 (QA T009) : une housse deja DANS une zone Dehors (refusee car ouverte)
	// n'enverra pas de nouvel evenement d'entree. On redemande a chaque zone qu'elle
	// chevauche d'appliquer ses regles, comme a l'entree : pleine -> evacuee, vide ->
	// refusee, tenue par le joueur -> rien (la zone l'examinera quand il la relachera).
	TArray<AActor*> Zones;
	GetOverlappingActors(Zones, AZoneDehors::StaticClass());
	for (AActor* Acteur : Zones)
	{
		AZoneDehors* Zone = Cast<AZoneDehors>(Acteur);
		if (Zone && Zone->EvacuerSiPossible(this))
		{
			break; // evacuee : cachee, plus rien a examiner
		}
	}
}

bool AHousse::EstVide() const
{
	return GetContenu().IsEmpty();
}

TArray<AActor*> AHousse::GetContenu() const
{
	TArray<AActor*> Resultat;
	for (const TObjectPtr<AActor>& Objet : Contenu)
	{
		if (IsValid(Objet))
		{
			Resultat.Add(Objet);
		}
	}
	return Resultat;
}

float AHousse::GetFacteurVitesse() const
{
	return (!bOuverte && !EstVide()) ? FMath::Clamp(FacteurVitessePleine, 0.1f, 1.0f) : 1.0f;
}

void AHousse::GererDepot(AActor* Objet)
{
	// Pas de log pour un objet quelconque (caisse, outil) : seulement pour un corps ou une partie.
	if (Objet && (Objet->IsA<ACorps>() || Objet->IsA<APartieCorps>()))
	{
		RangerSiPossible(Objet);
	}
}

bool AHousse::RangerSiPossible(AActor* Objet)
{
	if (!IsValid(Objet) || !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return false;
	}

	ACorps* Corps = Cast<ACorps>(Objet);
	APartieCorps* Partie = Cast<APartieCorps>(Objet);
	if (!Corps && !Partie)
	{
		return false;
	}

	if (Contenu.Contains(Objet))
	{
		return false;
	}

	if (!bOuverte)
	{
		UE_LOG(LogCorps, Display, TEXT("Housse %s fermee : %s n'est pas range."), *GetActorNameOrLabel(), *Objet->GetActorNameOrLabel());
		return false;
	}

	if (Corps && Corps->EstCloue())
	{
		UE_LOG(LogCorps, Display, TEXT("Housse : %s est cloue au sol, il n'est pas range."), *Objet->GetActorNameOrLabel());
		return false;
	}

	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (UMissionSubsystem::EstPorteParJoueur(Objet, Controleur ? Controleur->GetPawn() : nullptr))
	{
		UE_LOG(LogCorps, Display, TEXT("Housse : %s est porte par le joueur, il n'est pas range."), *Objet->GetActorNameOrLabel());
		return false;
	}

	// 1. Sortir l'objet du jeu (physique, collision, cache), comme un objet evacue (T008)...
	UComposantDepot::CacherActeur(Objet);

	// 2. ... l'attacher a la housse : il voyage avec elle (porte avec elle, emporte,
	//    evacue). KeepWorldTransform : il reste la ou il est, invisible. Pas de
	//    « soudure » physique (bWeldSimulatedBodies = faux dans cette regle).
	Objet->AttachToComponent(CorpsPhysique, FAttachmentTransformRules::KeepWorldTransform);

	// 3. Il ne saigne plus.
	if (UComposantSaignement* Saignement = Objet->FindComponentByClass<UComposantSaignement>())
	{
		Saignement->Arreter();
	}

	// 4. Sa preuve change d'emplacement (le registre est prevenu ; le score ne change
	//    pas : un objet dans la housse, dans la maison, est toujours vu par la police).
	if (UEvidenceComponent* Preuve = Objet->FindComponentByClass<UEvidenceComponent>())
	{
		Preuve->DefinirEmplacement(EEvidenceEmplacement::Contenant);
	}

	Contenu.Add(Objet);
	UE_LOG(LogCorps, Display, TEXT("Housse %s : %s range (%d objet(s) dedans)."),
		*GetActorNameOrLabel(), *Objet->GetActorNameOrLabel(), Contenu.Num());
	return true;
}

int32 AHousse::EvacuerContenu()
{
	int32 Nombre = 0;
	for (AActor* Objet : GetContenu())
	{
		UEvidenceComponent* Preuve = Objet->FindComponentByClass<UEvidenceComponent>();
		if (Preuve && Preuve->Etat == EEvidenceState::Active && !Preuve->EstEvacuee())
		{
			Preuve->DefinirEmplacement(EEvidenceEmplacement::HorsZone);
			++Nombre;
			UE_LOG(LogPreuves, Display, TEXT("Preuve evacuee dehors (dans la housse) : %s (%s), gravite %.2f."),
				*Objet->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(), Preuve->Gravite);
		}
	}
	return Nombre;
}

void AHousse::MettreAJourApparence()
{
	if (MeshFermeture)
	{
		MeshFermeture->SetVisibility(!bOuverte);
	}
}

void AHousse::LoguerEtat() const
{
	FString Liste;
	for (const AActor* Objet : GetContenu())
	{
		Liste += Liste.IsEmpty() ? TEXT("") : TEXT(", ");
		Liste += Objet->GetActorNameOrLabel();
	}

	UE_LOG(LogCorps, Display, TEXT("Housse %s | %s | %d objet(s) : %s | Facteur de vitesse = %.2f | Cachee (evacuee) = %s"),
		*GetActorNameOrLabel(),
		bOuverte ? TEXT("ouverte") : TEXT("fermee"),
		Contenu.Num(),
		Liste.IsEmpty() ? TEXT("(vide)") : *Liste,
		GetFacteurVitesse(),
		IsHidden() ? TEXT("oui") : TEXT("non"));
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/** Monde de jeu (PIE ou Game). Nom propre a ce fichier (unity build : pas de conflit). */
	UWorld* TrouverMondeDeJeuHousse(UWorld* MondeDonne)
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

	AHousse* TrouverHousse(UWorld* Monde)
	{
		TActorIterator<AHousse> It(Monde);
		if (!It)
		{
			UE_LOG(LogCorps, Warning, TEXT("Aucune housse (AHousse) dans le niveau."));
			return nullptr;
		}
		return *It;
	}

	void ExecuterHousse(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		UWorld* Monde = TrouverMondeDeJeuHousse(MondeDonne);
		AHousse* Housse = Monde ? TrouverHousse(Monde) : nullptr;
		if (!Housse)
		{
			return;
		}

		if (Args.Num() > 0)
		{
			if (Args[0].Equals(TEXT("ouvrir"), ESearchCase::IgnoreCase))
			{
				Housse->Ouvrir();
			}
			else if (Args[0].Equals(TEXT("fermer"), ESearchCase::IgnoreCase))
			{
				Housse->Fermer();
			}
			else
			{
				UE_LOG(LogCorps, Warning, TEXT("Usage : Nettoyeur.Housse [ouvrir|fermer]"));
			}
		}
		Housse->LoguerEtat();
	}

	void ExecuterTestRanger(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogCorps, Warning, TEXT("Usage : Nettoyeur.TestRanger <nom d'acteur du corps ou de la partie>"));
			return;
		}

		UWorld* Monde = TrouverMondeDeJeuHousse(MondeDonne);
		AHousse* Housse = Monde ? TrouverHousse(Monde) : nullptr;
		if (!Housse)
		{
			return;
		}

		for (TActorIterator<AActor> It(Monde); It; ++It)
		{
			if (It->GetName().Equals(Args[0], ESearchCase::IgnoreCase)
				|| It->GetActorNameOrLabel().Equals(Args[0], ESearchCase::IgnoreCase))
			{
				const bool bRange = Housse->RangerSiPossible(*It);
				UE_LOG(LogCorps, Display, TEXT("Nettoyeur.TestRanger : %s -> %s"),
					*It->GetActorNameOrLabel(), bRange ? TEXT("range") : TEXT("non range"));
				Housse->LoguerEtat();
				return;
			}
		}
		UE_LOG(LogCorps, Warning, TEXT("Nettoyeur.TestRanger : acteur introuvable : %s."), *Args[0]);
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeHousse(
		TEXT("Nettoyeur.Housse"),
		TEXT("Ecrit l'etat de la housse (ouverte, contenu, facteur de vitesse) ; avec ouvrir|fermer, la change d'abord."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterHousse));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestRanger(
		TEXT("Nettoyeur.TestRanger"),
		TEXT("Test : applique les regles de rangement de la housse a un corps ou une partie, ou qu'il soit. Nettoyeur.TestRanger <nom>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestRanger));
}

#endif // !UE_BUILD_SHIPPING
