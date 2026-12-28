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
#include "Nettoyeur/Contenants/ComposantContenant.h"
#include "Nettoyeur/InteractionComponent.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Housse"

namespace
{
	/** Duree (s) sur laquelle on mesure la vitesse du regard : lisse les a-coups de la souris. */
	constexpr float DureeMesureBalancement = 0.1f;
}

AHousse::AHousse()
{
	// E, depots et zone Dehors sont des evenements. T013 : le Tick existe mais reste eteint ;
	// MettreAJourPort ne l'allume que lorsqu'elle est portee ouverte et non vide.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Racine physique : une boite (meme raison que le corps : les formes visibles ont
	// leur propre echelle, qu'une racine mise a l'echelle transmettrait a ses enfants).
	CorpsPhysique = CreateDefaultSubobject<UBoxComponent>(TEXT("CorpsPhysique"));
	SetRootComponent(CorpsPhysique);
	CorpsPhysique->InitBoxExtent(FVector(95.0f, 35.0f, 8.0f));
	CorpsPhysique->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	// D037 : intangible pour le joueur (redit au BeginPlay, voir la raison la-bas).
	CorpsPhysique->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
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

	// T016 : regles de rangement communes. Ses reglages viennent des proprietes de la housse
	// (ConfigurerContenant) ; ceux-ci sont propres a elle (D029, D048).
	Contenant = CreateDefaultSubobject<UComposantContenant>(TEXT("Contenant"));
	Contenant->DefinirSupport(CorpsPhysique, Depot);
	Contenant->bAccepteCorps = true;
	Contenant->bAccepteObjets = false;    // corps et parties seulement
	Contenant->bDissimuleSiFerme = false; // toujours vue par la police
	Contenant->bRepriseAvecF = false;

	// T013 : le meme composant que le corps, eteint au depart (MettreAJourPort l'allume).
	Fuite = CreateDefaultSubobject<UComposantSaignement>(TEXT("Fuite"));
	Fuite->bActifAuDepart = false;

	// Grab (clic droit maintenu, D019) pour la porter, Utiliser (E) pour l'ouvrir / la fermer (D002, D025).
	// D037 : Grab remplace Pull. Pas de Launch : en main, le mode lancer est refuse
	// (UInteractionComponent::GetObjetLancable lit ce profil) et relacher le clic droit la pose.
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Grab);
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
	if (Contenant)
	{
		ConfigurerContenant();
		Contenant->OnContenantChange.AddUniqueDynamic(this, &AHousse::GererChangementContenant);
	}

	Super::BeginPlay();

	MettreAJourApparence();

	if (CorpsPhysique)
	{
		CorpsPhysique->SetMassOverrideInKg(NAME_None, MasseKg, true);

		/*
		 * D037 : le joueur (canal Pawn) traverse la housse au lieu de la cogner. Avant,
		 * une housse de 5 kg heurtee en courant etait projetee et pouvait traverser un mur.
		 * Redit ici (en plus du constructeur), comme AOutil : une instance placee dans un
		 * niveau avant ce changement peut avoir garde l'ancienne reponse Block en surcharge.
		 * Les autres canaux ne changent pas : murs, sol et objets physiques la bloquent,
		 * la visee et la police (Visibility) la voient.
		 */
		CorpsPhysique->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		CorpsPhysique->CanCharacterStepUpOn = ECB_No;

		// T013 : « Simulation Generates Hit Events », sans quoi OnComponentHit ne part pas
		// pour un objet pilote par la physique.
		CorpsPhysique->SetNotifyRigidBodyCollision(true);
		CorpsPhysique->OnComponentHit.AddUniqueDynamic(this, &AHousse::GererChoc);
	}

	if (ZoneDepot)
	{
		ZoneDepot->OnComponentBeginOverlap.AddUniqueDynamic(this, &AHousse::GererEntreeZone);
		ZoneDepot->OnComponentEndOverlap.AddUniqueDynamic(this, &AHousse::GererSortieZone);
	}

	GetWorldTimerManager().SetTimerForNextTick(this, &AHousse::Demarrer);
}

void AHousse::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Contenant)
	{
		Contenant->OnContenantChange.RemoveDynamic(this, &AHousse::GererChangementContenant);
	}
	if (UInteractionComponent* Interaction = InteractionJoueur.Get())
	{
		Interaction->OnHoldChanged.RemoveDynamic(this, &AHousse::GererTenue);
	}
	GetWorldTimerManager().ClearAllTimersForObject(this);

	Super::EndPlay(EndPlayReason);
}

void AHousse::ConfigurerContenant()
{
	/*
	 * T016 : les reglages de la housse RESTENT sur la housse et sont recopies ici. Les
	 * deplacer sur le composant aurait fait perdre, sans avertissement, toute valeur deja
	 * reglee dans BP_Housse ou dans un niveau (Unreal retrouve une valeur enregistree par le
	 * nom de sa propriete et de son objet).
	 */
	Contenant->DefinirSupport(CorpsPhysique, Depot);
	Contenant->bOuvertAuDepart = bOuverteAuDepart;
	Contenant->MasseReference = MasseContenuReference;
	Contenant->FacteurVitesseCharge = FacteurVitesseChargee;
	Contenant->DelaiAvantRerangement = DelaiAvantRerangement;
	Contenant->TexteOuvrir = TexteOuvrir;
	Contenant->TexteFermer = TexteFermer;
}

void AHousse::GererChangementContenant()
{
	MettreAJourApparence();
	MettreAJourPort();           // ouverte, fermee, vide ou non : fuite et secousses
	DemanderMiseAJourPassage();  // le corps range n'est plus dans la zone
}

// Raccourcis vers le composant : gardes pour les commandes de test et les Blueprints.
void AHousse::Utiliser(AActor* Utilisateur) { Contenant->Utiliser(); }
void AHousse::Ouvrir() { Contenant->Ouvrir(); }
void AHousse::Fermer() { Contenant->Fermer(); }
bool AHousse::EstOuverte() const { return Contenant->EstOuvert(); }
bool AHousse::EstVide() const { return Contenant->EstVide(); }
TArray<AActor*> AHousse::GetContenu() const { return Contenant->GetContenu(); }
FText AHousse::GetTextePrompt() const { return Contenant->GetTextePrompt(); }
float AHousse::GetMasseContenu() const { return Contenant->GetMasseContenu(); }
float AHousse::GetFacteurVitesse() const { return Contenant->GetFacteurVitesse(); }
bool AHousse::RangerSiPossible(AActor* Objet) { return Contenant->RangerSiPossible(Objet); }
int32 AHousse::EvacuerContenu() { return Contenant->EvacuerContenu(); }

// ---------------------------------------------------------------------------
// T013 : housse portee ouverte (fuite, secousses)
// ---------------------------------------------------------------------------

void AHousse::Demarrer()
{
	const APlayerController* Controleur = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
	if (UInteractionComponent* Interaction = Joueur ? Joueur->FindComponentByClass<UInteractionComponent>() : nullptr)
	{
		InteractionJoueur = Interaction;
		Interaction->OnHoldChanged.AddUniqueDynamic(this, &AHousse::GererTenue);
	}

	MettreAJourPassageCorps(); // housse ouverte au depart, avec un corps deja dans la zone
}

void AHousse::GererTenue(bool bTientObjet)
{
	MettreAJourPort();
}

void AHousse::MettreAJourPort()
{
	const APlayerController* Controleur = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
	const bool bNouveau = EstOuverte() && !EstVide() && UMissionSubsystem::EstPorteParJoueur(this, Joueur);
	if (bNouveau == bPortMaladroit)
	{
		return;
	}
	bPortMaladroit = bNouveau;

	// Les mesures repartent de zero : rien de ce qui precede ce port ne compte.
	VitesseAvantPhysique = FVector::ZeroVector;
	TempsMesureBalancement = 0.0f;
	DernierRegard = Controleur ? Controleur->GetControlRotation().Vector() : FVector::ForwardVector;
	SetActorTickEnabled(bPortMaladroit);
	if (bPortMaladroit)
	{
		HeureProchaineSortie = FMath::Max(HeureProchaineSortie, GetWorld()->GetTimeSeconds() + DelaiApresSaisie);
	}

	if (!Fuite)
	{
		return;
	}
	if (!bPortMaladroit)
	{
		Fuite->Arreter();
		return;
	}

	// Le sang qui coule est celui du contenu : pas de reglage a faire dans BP_Housse.
	for (const AActor* Objet : GetContenu())
	{
		if (Fuite->TypePreuveSang)
		{
			break;
		}
		if (const UComposantSaignement* Saignement = Objet->FindComponentByClass<UComposantSaignement>())
		{
			Fuite->TypePreuveSang = Saignement->TypePreuveSang;
		}
	}
	Fuite->Reprendre();
}

void AHousse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bPortMaladroit || !CorpsPhysique)
	{
		return;
	}

	// L'acteur est mis a jour AVANT la physique (groupe TG_PrePhysics) : si un choc arrive
	// pendant ce pas, voici la vitesse que la housse avait juste avant (lue par GererChoc).
	VitesseAvantPhysique = CorpsPhysique->GetPhysicsLinearVelocity();

	/*
	 * Balancement PAR RAPPORT AU PORTEUR : la housse est tenue au bout du regard ; dans le
	 * repere du joueur, seul un regard qui tourne la deplace. On mesure donc l'angle entre
	 * deux directions de regard. Marcher (600 cm/s), demarrer ou s'arreter net ne
	 * change pas cet angle ; la molette tourne la housse, pas le regard.
	 * Exemple : 60 degres en 0,1 s = 600 deg/s -> secousse ; 90 degres en 0,5 s = 180 -> non.
	 */
	TempsMesureBalancement += DeltaSeconds;
	const APlayerController* Controleur = GetWorld()->GetFirstPlayerController();
	if (!Controleur || TempsMesureBalancement < DureeMesureBalancement)
	{
		return;
	}

	const FVector Regard = Controleur->GetControlRotation().Vector();
	const double Cosinus = FMath::Clamp(FVector::DotProduct(Regard, DernierRegard), -1.0, 1.0);
	const float VitesseRegard = static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(Cosinus))) / TempsMesureBalancement;
	DernierRegard = Regard;
	TempsMesureBalancement = 0.0f;

	if (VitesseRegard >= VitesseBalancementSecousse)
	{
		SignalerSecousse(TEXT("balancement (deg/s)"), VitesseRegard);
	}
}

void AHousse::GererChoc(UPrimitiveComponent* Composant, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
	FVector ImpulsionNormale, const FHitResult& Impact)
{
	// Le decor seulement : ni un pion, ni un objet physique (caisse, partie du corps).
	if (!bPortMaladroit || !AutreComposant || AutreComposant->IsSimulatingPhysics() || Cast<APawn>(AutreActeur))
	{
		return;
	}

	/*
	 * Vitesse d'APPROCHE = part de la vitesse perpendiculaire a la surface (produit
	 * scalaire avec la normale). Frotter le long d'un mur donne presque 0. On n'utilise pas
	 * ImpulsionNormale : elle contient aussi la poussee du Physics Handle, donc une housse
	 * simplement appuyee contre un mur semblerait se cogner a chaque image.
	 */
	FVector VersObstacle = Impact.ImpactNormal;
	if (FVector::DotProduct(VersObstacle, Impact.ImpactPoint - GetActorLocation()) < 0.0)
	{
		VersObstacle = -VersObstacle; // toujours de la housse vers l'obstacle : s'en eloigner donne < 0
	}
	const float VitesseApproche = static_cast<float>(FVector::DotProduct(VitesseAvantPhysique, VersObstacle));
	if (VitesseApproche >= VitesseChocSecousse)
	{
		SignalerSecousse(TEXT("choc (cm/s)"), VitesseApproche);
	}
}

void AHousse::SignalerSecousse(const TCHAR* Cause, float Mesure)
{
	if (bSortieDemandee || GetWorld()->GetTimeSeconds() < HeureProchaineSortie)
	{
		return;
	}

	UE_LOG(LogCorps, Display, TEXT("Housse %s : secousse, %s = %.0f."), *GetActorNameOrLabel(), Cause, Mesure);

	// Differe : un choc est signale au milieu de la mise a jour de la physique, ce n'est
	// pas le moment de rallumer un corps physique (meme raison que UComposantDepot).
	bSortieDemandee = true;
	GetWorldTimerManager().SetTimerForNextTick(this, &AHousse::SortirElement);
}

void AHousse::SortirElement()
{
	bSortieDemandee = false;
	if (!bPortMaladroit || !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return;
	}

	const double Maintenant = GetWorld()->GetTimeSeconds();
	HeureProchaineSortie = Maintenant + DelaiEntreSorties;

	// Le dernier range est au-dessus : il sort en premier. S'il n'y a pas la place pour lui
	// (un corps dans un couloir), on essaie le precedent.
	const TArray<AActor*> Elements = GetContenu();
	for (int32 Index = Elements.Num() - 1; Index >= 0; --Index)
	{
		// Le composant previent GererChangementContenant : vide, elle ne fuit plus.
		if (Contenant->SortirObjet(Elements[Index], false))
		{
			return;
		}
	}

	UE_LOG(LogCorps, Display, TEXT("Housse %s : pas de place autour, rien ne sort."), *GetActorNameOrLabel());
}

// ---------------------------------------------------------------------------
// T013 (N4) : laisser passer un corps tire au-dessus de la housse ouverte
// ---------------------------------------------------------------------------

void AHousse::GererEntreeZone(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
	int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage)
{
	if (Cast<ACorps>(AutreActeur))
	{
		DemanderMiseAJourPassage();
	}
}

void AHousse::GererSortieZone(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
	int32 IndexCorps)
{
	if (Cast<ACorps>(AutreActeur))
	{
		DemanderMiseAJourPassage();
	}
}

void AHousse::DemanderMiseAJourPassage()
{
	// Differe : changer une reponse de collision relance le calcul des chevauchements,
	// qu'on est justement en train de recevoir.
	if (!bPassageDemande)
	{
		bPassageDemande = true;
		GetWorldTimerManager().SetTimerForNextTick(this, &AHousse::MettreAJourPassageCorps);
	}
}

void AHousse::MettreAJourPassageCorps()
{
	bPassageDemande = false;
	if (!ZoneDepot || !CorpsPhysique)
	{
		return;
	}

	bool bCorpsPresent = false;
	TArray<AActor*> Presents;
	ZoneDepot->GetOverlappingActors(Presents, ACorps::StaticClass());
	for (const AActor* Acteur : Presents)
	{
		// Un corps cloue n'est jamais range : il continue de bloquer la housse.
		const ACorps* Corps = Cast<ACorps>(Acteur);
		if (Corps && !Corps->EstCloue() && !Corps->IsAttachedTo(this))
		{
			bCorpsPresent = true;
			break;
		}
	}

	/*
	 * N4 (QA T011) : la housse (5 kg) et le corps (70 kg) sont deux objets physiques qui se
	 * bloquent ; tant qu'on tient R le corps n'est pas range, il la poussait donc devant lui.
	 * Ouverte, elle ignore le canal PhysicsBody le temps du passage ; le sol et les murs
	 * (WorldStatic) la portent toujours.
	 * Fermee avec un corps encore dessus : on attend qu'il sorte, sinon la physique
	 * separerait brutalement deux objets imbriques.
	 */
	if (!bCorpsPresent)
	{
		CorpsPhysique->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
	}
	else if (EstOuverte())
	{
		CorpsPhysique->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
	}
}

void AHousse::MettreAJourApparence()
{
	if (MeshFermeture)
	{
		MeshFermeture->SetVisibility(!EstOuverte());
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

	UE_LOG(LogCorps, Display, TEXT("Housse %s | %s | %d objet(s) : %s | Masse contenu = %.1f kg | Facteur de vitesse = %.2f | Portee ouverte et pleine = %s | Taches de fuite = %d / %d | Laisse passer les corps = %s | Cachee (evacuee) = %s"),
		*GetActorNameOrLabel(),
		EstOuverte() ? TEXT("ouverte") : TEXT("fermee"),
		GetContenu().Num(),
		Liste.IsEmpty() ? TEXT("(vide)") : *Liste,
		GetMasseContenu(),
		GetFacteurVitesse(),
		bPortMaladroit ? TEXT("oui") : TEXT("non"),
		Fuite ? Fuite->GetNombreTachesCreees() : 0,
		Fuite ? Fuite->MaxTachesCreees : 0,
		CorpsPhysique && CorpsPhysique->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Ignore ? TEXT("oui") : TEXT("non"),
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
