#include "ZoneDehors.h"

#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "MissionSubsystem.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Evidence/EvidenceTypeDataAsset.h"
#include "Nettoyeur/Outils/InventaireComponent.h"
#include "Nettoyeur/Outils/Outil.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "ZoneDehors"

AZoneDehors::AZoneDehors()
{
	// Pas de Tick : la zone reagit a l'evenement « quelque chose entre » ; seule une
	// minuterie courte tourne, et seulement tant qu'un objet TENU est dans la boite.
	PrimaryActorTick.bCanEverTick = false;

	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);

	// Taille par defaut : 2 m de profondeur, 3 m de large, 3 m de haut (demi-tailles en cm).
	// InitBoxExtent (et non SetBoxExtent) : dans un constructeur, le composant n'est pas
	// encore dans le monde, il n'y a pas de chevauchements a recalculer.
	Boite->InitBoxExtent(FVector(100.0f, 150.0f, 150.0f));

	// Profil « Trigger » du moteur : requetes seulement (pas de physique), type
	// WorldDynamic, Overlap sur tous les canaux SAUF Visibility (Ignore). La boite ne
	// bloque donc ni le joueur ni les objets, et la visee du joueur la traverse.
	Boite->SetCollisionProfileName(TEXT("Trigger"));

	// Generer les evenements de chevauchement : il faut que ce soit vrai des DEUX
	// cotes (la boite ET l'objet qui entre) pour que OnComponentBeginOverlap parte.
	Boite->SetGenerateOverlapEvents(true);

	// Un volume invisible ne doit pas modifier le maillage de navigation (IA, T010).
	Boite->SetCanEverAffectNavigation(false);

	// Contour orange dans l'editeur ; cache en jeu (voir bDebugAfficherEnJeu).
	Boite->ShapeColor = FColor(255, 140, 0);
	Boite->SetHiddenInGame(true);

	TexteRefusHousse = LOCTEXT("RefusHousse", "Il faut le mettre dans la housse");
}

void AZoneDehors::BeginPlay()
{
	Super::BeginPlay();

	if (!Boite)
	{
		return;
	}

	Boite->SetHiddenInGame(!bDebugAfficherEnJeu);

	// L'evenement « un composant commence a chevaucher la boite ».
	Boite->OnComponentBeginOverlap.AddUniqueDynamic(this, &AZoneDehors::GererEntree);

	// Un objet pose DANS la boite au depart n'envoie pas d'evenement d'entree (les
	// chevauchements du debut sont calcules avant notre abonnement). On le traite a
	// l'image suivante : tous les acteurs ont alors fait leur BeginPlay (preuves enregistrees).
	GetWorldTimerManager().SetTimerForNextTick(this, &AZoneDehors::ExaminerObjetsDejaPresents);
}

void AZoneDehors::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Boite)
	{
		Boite->OnComponentBeginOverlap.RemoveDynamic(this, &AZoneDehors::GererEntree);
	}

	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}
	ObjetsTenus.Reset();
	EntreesAExaminer.Reset();

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// Detection
// ---------------------------------------------------------------------------

void AZoneDehors::GererEntree(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
	int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage)
{
	// Tri rapide : le joueur ou une caisse sans preuve n'occupent pas la liste.
	if (!EstCandidat(AutreActeur))
	{
		return;
	}

	/*
	 * On n'evacue PAS pendant l'evenement, mais a l'image suivante. Deux raisons :
	 * - l'evenement part souvent AU MILIEU d'une autre fonction. Ex. : AOutil::Poser
	 *   (touche G) rend la collision a l'outil -> l'evenement part -> puis Poser
	 *   REMET la physique. Evacue tout de suite, l'outil cache retomberait sans fin ;
	 * - il part aussi pendant la mise a jour de la physique (objet lance) : on evite
	 *   d'y couper la physique de l'objet.
	 * Une image plus tard (environ 16 ms), tout est termine.
	 */
	const bool bPremiereEntree = EntreesAExaminer.IsEmpty();
	EntreesAExaminer.AddUnique(TWeakObjectPtr<AActor>(AutreActeur));
	if (bPremiereEntree)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &AZoneDehors::ExaminerEntrees);
	}
}

void AZoneDehors::ExaminerEntrees()
{
	// Copie puis vidage : un examen peut provoquer de nouvelles entrees (rare), elles
	// seront traitees a l'image suivante sans modifier la liste qu'on parcourt.
	const TArray<TWeakObjectPtr<AActor>> Entrees = EntreesAExaminer;
	EntreesAExaminer.Reset();

	for (const TWeakObjectPtr<AActor>& Entree : Entrees)
	{
		// On ne reverifie pas que l'objet est encore dans la boite : il y est entre,
		// cela suffit (un objet lance tres vite peut deja l'avoir traversee).
		if (AActor* Acteur = Entree.Get())
		{
			ExaminerObjet(Acteur);
		}
	}
}

void AZoneDehors::ExaminerObjetsDejaPresents()
{
	if (!Boite)
	{
		return;
	}

	TArray<AActor*> Presents;
	Boite->GetOverlappingActors(Presents);
	for (AActor* Acteur : Presents)
	{
		ExaminerObjet(Acteur);
	}
}

void AZoneDehors::ExaminerObjet(AActor* Acteur)
{
	// Le joueur, un objet sans preuve (caisse de test), ou la mission est finie : rien.
	// Pas de log ici : le joueur traverse la zone souvent, le journal resterait lisible.
	if (!EstCandidat(Acteur) || !EvacuationPermise())
	{
		return;
	}

	// Objet tenu (Grab / Pull) ou attache au joueur : pas evacue MAINTENANT. On le
	// surveille : s'il est relache ou lance alors qu'il est encore dans la boite, il
	// sera evacue (l'evenement d'entree ne repartira pas : il est deja dedans).
	if (UMissionSubsystem::EstPorteParJoueur(Acteur, GetJoueur()))
	{
		ObjetsTenus.AddUnique(TWeakObjectPtr<AActor>(Acteur));

		FTimerManager& Minuteries = GetWorldTimerManager();
		if (!Minuteries.IsTimerActive(MinuterieObjetsTenus))
		{
			Minuteries.SetTimer(MinuterieObjetsTenus, this, &AZoneDehors::VerifierObjetsTenus,
				FMath::Max(IntervalleVerification, 0.05f), true);
		}
		return;
	}

	EvacuerSiPossible(Acteur);
}

void AZoneDehors::VerifierObjetsTenus()
{
	const APawn* Joueur = GetJoueur();
	const bool bPermise = EvacuationPermise();

	// A l'envers : RemoveAt ne decale que les elements deja vus.
	for (int32 Index = ObjetsTenus.Num() - 1; Index >= 0; --Index)
	{
		AActor* Acteur = ObjetsTenus[Index].Get();

		// Detruit, sorti de la boite (le joueur est reparti avec), ou mission finie : on oublie.
		if (!bPermise || !IsValid(Acteur) || !Boite || !Boite->IsOverlappingActor(Acteur))
		{
			ObjetsTenus.RemoveAt(Index);
			continue;
		}

		// Toujours tenu : on attend.
		if (UMissionSubsystem::EstPorteParJoueur(Acteur, Joueur))
		{
			continue;
		}

		// Relache ou lance DANS la boite : on applique les regles.
		ObjetsTenus.RemoveAt(Index);
		EvacuerSiPossible(Acteur);
	}

	// Plus rien a surveiller : la minuterie s'arrete (aucun cout quand la zone est vide).
	if (ObjetsTenus.IsEmpty())
	{
		GetWorldTimerManager().ClearTimer(MinuterieObjetsTenus);
	}
}

// ---------------------------------------------------------------------------
// Regles d'evacuation (D027)
// ---------------------------------------------------------------------------

bool AZoneDehors::EvacuerSiPossible(AActor* Acteur)
{
	if (!EstCandidat(Acteur) || !EvacuationPermise())
	{
		return false;
	}

	UEvidenceComponent* Preuve = Acteur->FindComponentByClass<UEvidenceComponent>();
	AOutil* Outil = Cast<AOutil>(Acteur);
	APawn* Joueur = GetJoueur();

	// Deja evacuee : rien a refaire (un acteur a plusieurs composants envoie un
	// evenement d'entree par composant).
	if (Preuve && Preuve->EstEvacuee())
	{
		return false;
	}

	// Condition 2 : ni tenu ni attache au joueur. Ex. l'eponge dans la ceinture
	// quand le joueur traverse la porte (elle n'a d'ailleurs pas de collision).
	if (UMissionSubsystem::EstPorteParJoueur(Acteur, Joueur))
	{
		UE_LOG(LogPreuves, Display, TEXT("Evacuation : %s est porte par le joueur, il n'est pas evacue."),
			*Acteur->GetActorNameOrLabel());
		return false;
	}

	// Sans collision = deja sorti du jeu (outil propre deja evacue) ou hors d'atteinte.
	if (!Acteur->GetActorEnableCollision())
	{
		UE_LOG(LogPreuves, Display, TEXT("Evacuation : %s n'a pas de collision (deja evacue ?), rien a faire."),
			*Acteur->GetActorNameOrLabel());
		return false;
	}

	// Condition 3 : la preuve est Active.
	const bool bPreuveActive = Preuve && Preuve->Etat == EEvidenceState::Active;
	if (bPreuveActive)
	{
		// Condition 4 : son type l'autorise (corps et parties : seulement dans la housse, T009).
		if (!Preuve->PeutEtreEvacueeSeule())
		{
			Refuser(Acteur, Preuve);
			return false;
		}
	}
	else if (!Outil)
	{
		// Preuve nettoyee, masquee ou invalide : elle ne compte deja plus, on n'y touche pas.
		UE_LOG(LogPreuves, Display, TEXT("Evacuation : la preuve de %s n'est pas Active, elle n'est pas evacuee."),
			*Acteur->GetActorNameOrLabel());
		return false;
	}

	// L'acteur disparait d'abord (plus de physique, plus de collision, cache)...
	FaireDisparaitre(Acteur);

	// ... puis la preuve change d'emplacement : DefinirEmplacement previent le
	// registre (score recalcule : contribution 0, gravite gardee au total) et les
	// abonnes de la preuve (OnEvidenceChanged).
	if (bPreuveActive)
	{
		Preuve->DefinirEmplacement(EEvidenceEmplacement::HorsZone);
		UE_LOG(LogPreuves, Display,
			TEXT("Preuve evacuee dehors : %s (%s), gravite %.2f : ne compte plus dans le score, reste dans le total."),
			*Acteur->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(), Preuve->Gravite);
	}
	else
	{
		// Question 1 de la fiche : un outil propre jete dehors disparait aussi (le
		// joueur ne comprendrait pas qu'il reste la), mais ce n'est pas une preuve.
		UE_LOG(LogPreuves, Display, TEXT("Outil jete dehors : %s (pas une preuve active, rien n'est compte)."),
			*Acteur->GetActorNameOrLabel());
	}

	// Un outil evacue sort de la ceinture s'il y etait encore reference.
	if (Outil && Joueur)
	{
		if (UInventaireComponent* Inventaire = Joueur->FindComponentByClass<UInventaireComponent>())
		{
			Inventaire->RetirerOutil(Outil);
		}
	}

	return true;
}

bool AZoneDehors::EstCandidat(const AActor* Acteur) const
{
	// Le joueur (et tout pion) ne declenche rien ; un objet sans preuve n'est pas touche,
	// sauf un outil (question 1 : un outil propre jete dehors disparait).
	return IsValid(Acteur)
		&& !Acteur->IsA<APawn>()
		&& (Acteur->FindComponentByClass<UEvidenceComponent>() != nullptr || Acteur->IsA<AOutil>());
}

bool AZoneDehors::EvacuationPermise() const
{
	// Pendant la ronde ou sur l'ecran de resultat, plus rien ne change dans la maison.
	// Sans mission (phase Aucune : niveau de test), la zone fonctionne quand meme.
	const UWorld* Monde = GetWorld();
	const UMissionSubsystem* Mission = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr;
	if (!Mission)
	{
		return Monde != nullptr;
	}

	const EPhaseMission Phase = Mission->GetPhase();
	return Phase == EPhaseMission::Aucune || Phase == EPhaseMission::Nettoyage;
}

APawn* AZoneDehors::GetJoueur() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

void AZoneDehors::FaireDisparaitre(AActor* Acteur) const
{
	if (!Acteur)
	{
		return;
	}

	/*
	 * CACHER plutot que DETRUIRE (choix T008) : l'acteur reste en memoire, donc son
	 * UEvidenceComponent reste dans le registre. La preuve continue d'etre comptee
	 * (« evacuee » dans le bilan, gravite au total) sans aucun compteur de plus.
	 * Detruire l'acteur la ferait sortir du registre (QA T007 : une preuve detruite
	 * n'apparait plus dans « Traitees »).
	 *
	 * Ordre : physique coupee AVANT la collision (un corps qui simule sans collision
	 * tomberait sans fin), puis l'acteur est cache.
	 */
	TInlineComponentArray<UPrimitiveComponent*> Primitives(Acteur);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive && Primitive->IsSimulatingPhysics())
		{
			Primitive->SetSimulatePhysics(false);
		}
	}

	Acteur->SetActorEnableCollision(false);
	Acteur->SetActorHiddenInGame(true);
}

void AZoneDehors::Refuser(const AActor* Acteur, const UEvidenceComponent* Preuve) const
{
	// Display et non Warning : un refus est une regle du jeu, pas une erreur.
	UE_LOG(LogPreuves, Display,
		TEXT("Evacuation refusee : %s (%s, type %s) ne peut pas sortir seul (bEvacuableSeul = faux) : il faut la housse."),
		Acteur ? *Acteur->GetActorNameOrLabel() : TEXT("?"),
		Preuve ? *Preuve->NomAffiche.ToString() : TEXT("?"),
		Preuve && Preuve->TypePreuve ? *Preuve->TypePreuve->GetName() : TEXT("aucun"));

	// Message a l'ecran : on reutilise la zone de message de la ceinture (question 2).
	const APawn* Joueur = GetJoueur();
	if (UInventaireComponent* Inventaire = Joueur ? Joueur->FindComponentByClass<UInventaireComponent>() : nullptr)
	{
		Inventaire->AfficherMessage(TexteRefusHousse);
	}
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Commande console (tests en PIE, utilisee par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/** Monde de jeu (PIE ou Game), meme si la commande est tapee depuis le monde de l'editeur. */
	UWorld* TrouverMondeDeJeuZone(UWorld* MondeDonne)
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

		UE_LOG(LogPreuves, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	/**
	 * Acteur designe par le numero d'une preuve (celui de Nettoyeur.Score) ou par
	 * son nom d'acteur / son libelle (ex. BP_Outil_Chiffon, pour un outil propre).
	 */
	AActor* TrouverActeurAEvacuer(UWorld* Monde, const FString& Identifiant)
	{
		if (Identifiant.IsNumeric())
		{
			const UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>();
			const TArray<UEvidenceComponent*> Liste = Registre ? Registre->GetPreuves() : TArray<UEvidenceComponent*>();
			const int32 Index = FCString::Atoi(*Identifiant);
			return Liste.IsValidIndex(Index) && Liste[Index] ? Liste[Index]->GetOwner() : nullptr;
		}

		// TActorIterator : parcourt tous les acteurs du monde (ici, une commande de test).
		for (TActorIterator<AActor> It(Monde); It; ++It)
		{
			if (It->GetName().Equals(Identifiant, ESearchCase::IgnoreCase)
				|| It->GetActorNameOrLabel().Equals(Identifiant, ESearchCase::IgnoreCase))
			{
				return *It;
			}
		}
		return nullptr;
	}

	void ExecuterTestEvacuer(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : Nettoyeur.TestEvacuer <numero de preuve|nom d'acteur>"));
			return;
		}

		UWorld* Monde = TrouverMondeDeJeuZone(MondeDonne);
		if (!Monde)
		{
			return;
		}

		// La premiere zone Dehors du niveau applique ses regles (sans exiger que
		// l'objet soit dans sa boite : c'est un raccourci de test).
		TActorIterator<AZoneDehors> ItZone(Monde);
		AZoneDehors* Zone = ItZone ? *ItZone : nullptr;
		if (!Zone)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Nettoyeur.TestEvacuer : aucune ZoneDehors dans le niveau."));
			return;
		}

		AActor* Acteur = TrouverActeurAEvacuer(Monde, Args[0]);
		if (!Acteur)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Nettoyeur.TestEvacuer : acteur introuvable : %s (voir Nettoyeur.Score)."), *Args[0]);
			return;
		}

		const bool bEvacue = Zone->EvacuerSiPossible(Acteur);
		UE_LOG(LogPreuves, Display, TEXT("Nettoyeur.TestEvacuer : %s -> %s"),
			*Acteur->GetActorNameOrLabel(), bEvacue ? TEXT("evacue") : TEXT("non evacue"));

		if (const UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
		{
			Registre->LoguerEtat();
		}
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeTestEvacuer(
		TEXT("Nettoyeur.TestEvacuer"),
		TEXT("Test : applique les regles de la zone Dehors a un objet, ou qu'il soit. Nettoyeur.TestEvacuer <numero de preuve|nom d'acteur>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestEvacuer));
}

#endif // !UE_BUILD_SHIPPING
