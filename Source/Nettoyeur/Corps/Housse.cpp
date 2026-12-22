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
#include "Nettoyeur/InteractionComponent.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "Nettoyeur/Mission/ZoneDehors.h"
#include "PartieCorps.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Housse"

namespace
{
	/** Duree (s) sur laquelle on mesure la vitesse du regard : lisse les a-coups de la souris. */
	constexpr float DureeMesureBalancement = 0.1f;

	/** Espace (cm) laisse entre la housse et un element qui en sort. */
	constexpr float MargeSortie = 5.0f;

	/** Recul (cm) du second essai de TrouverPlace : de quoi passer derriere le joueur (capsule de 68 cm). */
	constexpr float ReculSortie = 75.0f;

	/**
	 * Marge (cm) ajoutee a l'element quand on cherche s'il touche une zone Dehors. La zone
	 * commence derriere le mur (a 30 cm de la piece dans L_Maison) : la marge
	 * couvre l'epaisseur du mur, donc le rebord de la fenetre et le seuil de la porte.
	 */
	constexpr float MargeDehors = 25.0f;

	/** Distance (cm) dont le joueur, qui avance encore apres le choc, peut pousser l'element avec la housse. */
	constexpr float MargePoussee = 100.0f;

	/**
	 * Q4 (QA T013) : une place dehors, ou dans l'ouverture d'une fenetre ou d'une porte ?
	 * Les murs n'y repondent pas : une ouverture est libre. On demande donc aux zones Dehors :
	 *   - la place elargie de MargeDehors en touche une ;
	 *   - ou la ligne joueur -> place, prolongee de MargePoussee, en traverse une : place
	 *     au-dela de la zone, ou juste devant une porte ouverte (la housse l'y pousserait).
	 */
	bool EstPlaceDehors(const UWorld* Monde, const APawn* Joueur, const FVector& Centre, const FQuat& Rotation,
		const FVector& DemiTaille)
	{
		const FCollisionShape Elargie = FCollisionShape::MakeBox(DemiTaille + FVector(MargeDehors));
		const FVector Depart = Joueur ? Joueur->GetActorLocation() : Centre;
		const FVector Fin = Centre + (Centre - Depart).GetSafeNormal2D() * MargePoussee;
		for (TActorIterator<AZoneDehors> It(Monde); It; ++It)
		{
			UBoxComponent* Boite = It->Boite;
			FHitResult Traversee;
			if (Boite && (Boite->OverlapComponent(Centre, Rotation, Elargie)
				|| Boite->LineTraceComponent(Traversee, Depart, Fin, FCollisionQueryParams::DefaultQueryParam)))
			{
				return true;
			}
		}
		return false;
	}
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

	Super::BeginPlay();

	bOuverte = bOuverteAuDepart;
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

	if (Depot)
	{
		Depot->OnObjetDepose.AddUniqueDynamic(this, &AHousse::GererDepot);
	}

	GetWorldTimerManager().SetTimerForNextTick(this, &AHousse::Demarrer);
}

void AHousse::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Depot)
	{
		Depot->OnObjetDepose.RemoveDynamic(this, &AHousse::GererDepot);
	}
	if (UInteractionComponent* Interaction = InteractionJoueur.Get())
	{
		Interaction->OnHoldChanged.RemoveDynamic(this, &AHousse::GererTenue);
	}
	GetWorldTimerManager().ClearAllTimersForObject(this);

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

	MettreAJourPort();
	DemanderMiseAJourPassage();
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

	MettreAJourPort();
	DemanderMiseAJourPassage();
}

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
	const bool bNouveau = bOuverte && !EstVide() && UMissionSubsystem::EstPorteParJoueur(this, Joueur);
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
		AActor* Element = Elements[Index];
		FVector Position;
		FQuat Rotation;
		if (!TrouverPlace(Element, Position, Rotation))
		{
			continue;
		}

		// Note AVANT de rendre la collision : l'element apparait dans ZoneDepot, le depot
		// le proposerait tout de suite (voir GererDepot).
		SortisRecemment.Add(Element, Maintenant + DelaiAvantRerangement);
		Contenu.Remove(Element);

		// L'inverse de RangerSiPossible, dans l'ordre inverse.
		Element->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Element->SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
		UComposantDepot::MontrerActeur(Element);

		if (UEvidenceComponent* Preuve = Element->FindComponentByClass<UEvidenceComponent>())
		{
			Preuve->DefinirEmplacement(EEvidenceEmplacement::Scene);
		}
		if (UComposantSaignement* Saignement = Element->FindComponentByClass<UComposantSaignement>())
		{
			Saignement->Reprendre();
		}

		UE_LOG(LogCorps, Display, TEXT("Housse %s : %s est sorti (%d objet(s) dedans)."),
			*GetActorNameOrLabel(), *Element->GetActorNameOrLabel(), Contenu.Num());
		MettreAJourPort(); // vide : plus de fuite
		return;
	}

	UE_LOG(LogCorps, Display, TEXT("Housse %s : pas de place autour, rien ne sort."), *GetActorNameOrLabel());
}

bool AHousse::TrouverPlace(const AActor* Element, FVector& OutPosition, FQuat& OutRotation) const
{
	const UPrimitiveComponent* Racine = Element ? Cast<UPrimitiveComponent>(Element->GetRootComponent()) : nullptr;
	if (!Racine || !CorpsPhysique)
	{
		return false;
	}

	// Un corps (162 cm) sort parallele a la housse ; une partie garde son orientation.
	const FQuat CapHousse = FRotator(0.0f, GetActorRotation().Yaw, 0.0f).Quaternion();
	OutRotation = Element->IsA<ACorps>() ? CapHousse : Element->GetActorQuat();

	const FBoxSphereBounds BornesLocales = Racine->GetLocalBounds();
	const FVector Echelle = Racine->GetComponentScale();
	const FVector DemiTaille = BornesLocales.BoxExtent * Echelle.GetAbs();
	const FVector DemiHousse = CorpsPhysique->GetScaledBoxExtent();
	const FVector Depart = GetActorLocation();

	// La housse, son contenu (sans collision) et l'element lui-meme ne genent pas.
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(HousseSortie), false);
	Parametres.AddIgnoredActor(this);
	Parametres.AddIgnoredActor(Element);

	/*
	 * Q1 (QA T013) : plus on marche vite, plus la housse est en retard sur la main ; contre
	 * un mur, son centre finit DANS la capsule du joueur. Un rayon parti de la touchait
	 * toujours le joueur, et les quatre cotes etaient refuses. On l'ignore donc pour le
	 * TRAJET seulement : la PLACE, elle, doit rester hors de lui (sinon il serait ejecte).
	 */
	FCollisionQueryParams ParametresTrajet = Parametres;
	const APlayerController* Controleur = GetWorld()->GetFirstPlayerController();
	const APawn* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
	ParametresTrajet.AddIgnoredActor(Joueur);

	// Les deux grands cotes d'abord, puis les deux bouts ; si tout est pris (un corps dans
	// un angle), les memes directions un peu plus loin.
	const FVector Cotes[] = { FVector::RightVector, FVector::LeftVector, FVector::ForwardVector, FVector::BackwardVector };
	for (const float Recul : { 0.0f, ReculSortie })
	{
		for (const FVector& Cote : Cotes)
		{
			const FVector Direction = CapHousse.RotateVector(Cote);

			// Place prise par l'element dans cette direction : somme de ses demi-tailles
			// projetees (il peut etre tourne de travers).
			const FVector DirectionElement = OutRotation.UnrotateVector(Direction).GetAbs();
			const double Distance = FVector::DotProduct(Cote.GetAbs(), DemiHousse)
				+ FVector::DotProduct(DirectionElement, DemiTaille) + MargeSortie + Recul;
			const FVector Centre = Depart + Direction * Distance;

			// Rien entre la housse et la place (sinon l'element passerait a travers un mur), et
			// la place elle-meme est libre. Canal PhysicsBody : ce qui bloquerait l'element.
			// Et jamais dehors : une secousse n'est pas une facon d'evacuer un corps (Q4).
			if (GetWorld()->LineTraceTestByChannel(Depart, Centre, ECC_PhysicsBody, ParametresTrajet)
				|| GetWorld()->OverlapBlockingTestByChannel(Centre, OutRotation, ECC_PhysicsBody,
					FCollisionShape::MakeBox(DemiTaille), Parametres)
				|| EstPlaceDehors(GetWorld(), Joueur, Centre, OutRotation, DemiTaille))
			{
				continue;
			}

			// Le centre des bornes n'est pas forcement le point de pivot du mesh.
			OutPosition = Centre - OutRotation.RotateVector(BornesLocales.Origin * Echelle);
			return true;
		}
	}
	return false;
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
		if (Corps && !Corps->EstCloue() && !Contenu.Contains(Corps))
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
	else if (bOuverte)
	{
		CorpsPhysique->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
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

float AHousse::GetMasseContenu() const
{
	// On lit le reglage MasseKg de chaque objet range, et non sa masse physique : range,
	// il ne simule plus et n'a plus de collision, sa masse physique n'est plus fiable.
	float Masse = 0.0f;
	for (const AActor* Objet : GetContenu())
	{
		if (const ACorps* Corps = Cast<ACorps>(Objet))
		{
			Masse += Corps->MasseKg;
		}
		else if (const APartieCorps* Partie = Cast<APartieCorps>(Objet))
		{
			Masse += Partie->MasseKg;
		}
	}
	return Masse;
}

float AHousse::GetFacteurVitesse() const
{
	/*
	 * D037 : Facteur = 1 - (1 - FacteurVitesseChargee) x Min(MasseContenu / Reference, 1)
	 *
	 * Exemple (reglages par defaut : reference 100 kg, facteur charge 0,4) :
	 *   vide           -> 1                           (aucun effet)
	 *   une tete 5 kg  -> 1 - 0,6 x 0,05 = 0,97
	 *   corps 70 kg    -> 1 - 0,6 x 0,70 = 0,58       (proche de l'ancien 0,6 fixe)
	 *   100 kg ou plus -> 1 - 0,6 x 1    = 0,4        (jamais moins)
	 * Ouverte ou fermee : ce qui est dedans pese pareil.
	 */
	const float Charge = FMath::Min(GetMasseContenu() / FMath::Max(MasseContenuReference, 1.0f), 1.0f);
	const float FacteurMin = FMath::Clamp(FacteurVitesseChargee, 0.1f, 1.0f);
	return 1.0f - (1.0f - FacteurMin) * Charge;
}

void AHousse::GererDepot(AActor* Objet)
{
	// Pas de log pour un objet quelconque (caisse, outil) : seulement pour un corps ou une partie.
	if (Objet && (Objet->IsA<ACorps>() || Objet->IsA<APartieCorps>()))
	{
		// T013 : il vient de sortir a cause d'une secousse, on ne le ravale pas aussitot.
		if (const double* HeureAutorisee = SortisRecemment.Find(Objet))
		{
			if (GetWorld()->GetTimeSeconds() < *HeureAutorisee)
			{
				return;
			}
			SortisRecemment.Remove(Objet);
		}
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

	MettreAJourPort();           // housse deja portee, qui recouvre une partie
	DemanderMiseAJourPassage();  // le corps range n'est plus dans la zone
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

	UE_LOG(LogCorps, Display, TEXT("Housse %s | %s | %d objet(s) : %s | Masse contenu = %.1f kg | Facteur de vitesse = %.2f | Portee ouverte et pleine = %s | Taches de fuite = %d / %d | Laisse passer les corps = %s | Cachee (evacuee) = %s"),
		*GetActorNameOrLabel(),
		bOuverte ? TEXT("ouverte") : TEXT("fermee"),
		Contenu.Num(),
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
