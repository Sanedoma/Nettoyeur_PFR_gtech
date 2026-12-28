#include "ZoneDehors.h"

#include "ComposantDepot.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "MissionSubsystem.h"
#include "Nettoyeur/Contenants/ComposantContenant.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Evidence/EvidenceTypeDataAsset.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Outils/InventaireComponent.h"
#include "Nettoyeur/Outils/Outil.h"
#include "Nettoyeur/PreuveNettoyable.h"

#define LOCTEXT_NAMESPACE "ZoneDehors"

AZoneDehors::AZoneDehors()
{
	// Pas de Tick : la zone reagit aux depots signales par UComposantDepot (evenement
	// d'entree + minuterie courte, seulement tant qu'un objet TENU est dans la boite).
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

	// T009 : la detection (entree, relache ou lancer dans la boite) est faite par ce
	// composant, partage avec la housse. La zone ne garde que ses regles.
	Depot = CreateDefaultSubobject<UComposantDepot>(TEXT("Depot"));
	Depot->DefinirVolume(Boite);

	TexteRefusHousse = LOCTEXT("RefusHousse", "Il faut un contenant fermé, sinon la police le trouvera");
	TexteHousseOuverte = LOCTEXT("HousseOuverte", "Ferme la housse d'abord");
	TexteHousseVide = LOCTEXT("HousseVide", "La housse est vide");
}

void AZoneDehors::BeginPlay()
{
	// Avant Super::BeginPlay (qui lance le BeginPlay de Depot) : on redonne le volume,
	// par securite pour une instance de Blueprint (voir UComposantDepot::DefinirVolume).
	if (Depot)
	{
		Depot->DefinirVolume(Boite);
	}

	Super::BeginPlay();

	if (!Boite)
	{
		return;
	}

	Boite->SetHiddenInGame(!bDebugAfficherEnJeu);

	// T009 : la detection est dans Depot (meme comportement qu'en T008, code deplace).
	// Il examine aussi, au prochain passage des minuteries, ce qui etait deja dans la boite.
	if (Depot)
	{
		Depot->OnObjetDepose.AddUniqueDynamic(this, &AZoneDehors::GererDepot);
	}
}

void AZoneDehors::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Depot)
	{
		Depot->OnObjetDepose.RemoveDynamic(this, &AZoneDehors::GererDepot);
	}

	Super::EndPlay(EndPlayReason);
}

void AZoneDehors::GererDepot(AActor* Objet)
{
	// Le joueur, un objet sans preuve (caisse de test), ou la mission est finie : rien.
	// Pas de log ici : beaucoup d'objets traversent la zone, le journal reste lisible.
	if (!EstCandidat(Objet) || !EvacuationPermise())
	{
		return;
	}

	EvacuerSiPossible(Objet);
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

	// T009, T016 : un contenant a ses propres regles (ferme : tout son contenu sort).
	if (UComposantContenant* Contenant = Acteur->FindComponentByClass<UComposantContenant>())
	{
		return EvacuerContenant(Contenant);
	}

	// Condition 3 : la preuve est Active (la sienne, ou une empreinte collee dessus : T015).
	const TArray<UEvidenceComponent*> PreuvesCollees = GetPreuvesCollees(Acteur);
	const bool bPreuveActive = Preuve && Preuve->Etat == EEvidenceState::Active;
	if (bPreuveActive)
	{
		// Condition 4 : son type l'autorise (corps et parties : seulement dans un contenant ferme, T009).
		if (!Preuve->PeutEtreEvacueeSeule())
		{
			Refuser(Acteur, Preuve);
			RetenirDansZone(Acteur);
			return false;
		}
	}
	else if (!Outil && PreuvesCollees.IsEmpty())
	{
		// Preuve nettoyee, masquee ou invalide : elle ne compte deja plus, on n'y touche pas.
		UE_LOG(LogPreuves, Display, TEXT("Evacuation : la preuve de %s n'est pas Active, elle n'est pas evacuee."),
			*Acteur->GetActorNameOrLabel());
		return false;
	}

	// L'acteur disparait d'abord (plus de physique, plus de collision, cache)...
	UComposantDepot::CacherActeur(Acteur);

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
	else if (Outil)
	{
		// Question 1 de la fiche : un outil propre jete dehors disparait aussi (le
		// joueur ne comprendrait pas qu'il reste la), mais ce n'est pas une preuve.
		UE_LOG(LogPreuves, Display, TEXT("Outil jete dehors : %s (pas une preuve active, rien n'est compte)."),
			*Acteur->GetActorNameOrLabel());
	}

	// T015 : les empreintes collees partent avec l'objet. Cacher l'objet ne cache pas les
	// acteurs attaches : chaque empreinte se cache elle-meme en changeant d'emplacement
	// (APreuveNettoyable::MettreAJourVisibilite).
	for (UEvidenceComponent* Collee : PreuvesCollees)
	{
		Collee->DefinirEmplacement(EEvidenceEmplacement::HorsZone);
		UE_LOG(LogPreuves, Display, TEXT("Preuve evacuee dehors (collee a %s) : %s, gravite %.2f."),
			*Acteur->GetActorNameOrLabel(), *Collee->NomAffiche.ToString(), Collee->Gravite);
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

bool AZoneDehors::EvacuerContenant(UComposantContenant* Contenant)
{
	AActor* Acteur = Contenant->GetOwner();

	// Ouvert : refuse, le joueur doit le fermer (sinon le contenu tomberait).
	// Vide : refuse aussi (D030 : la housse est unique, la perdre bloquerait la partie),
	// sauf s'il porte une empreinte : il est alors lui-meme un objet marque (T016).
	const TArray<UEvidenceComponent*> PreuvesCollees = GetPreuvesCollees(Acteur);
	const bool bOuvert = Contenant->EstOuvert();
	if (bOuvert || (Contenant->EstVide() && PreuvesCollees.IsEmpty()))
	{
		UE_LOG(LogPreuves, Display, TEXT("Evacuation refusee : le contenant %s est %s."),
			*Acteur->GetActorNameOrLabel(), bOuvert ? TEXT("ouvert") : TEXT("vide"));
		const APawn* Joueur = GetJoueur();
		if (UInventaireComponent* Inventaire = Joueur ? Joueur->FindComponentByClass<UInventaireComponent>() : nullptr)
		{
			// Le texte du contenant (sac) ; vide = celui de la zone (housse).
			const FText& Propre = bOuvert ? Contenant->TexteOuvertDehors : Contenant->TexteVideDehors;
			Inventaire->AfficherMessage(!Propre.IsEmpty() ? Propre : (bOuvert ? TexteHousseOuverte : TexteHousseVide));
		}
		RetenirDansZone(Acteur);
		return false;
	}

	// Ferme et plein : chaque preuve du contenu passe HorsZone (score recalcule a chaque
	// fois), puis il disparait (cache, pas detruit : son contenu y reste attache).
	const int32 NombreEvacuees = Contenant->EvacuerContenu();
	UComposantDepot::CacherActeur(Acteur);
	for (UEvidenceComponent* Collee : PreuvesCollees)
	{
		Collee->DefinirEmplacement(EEvidenceEmplacement::HorsZone);
	}

	UE_LOG(LogPreuves, Display, TEXT("Contenant evacue dehors : %s, %d preuve(s) evacuee(s) dedans, %d empreinte(s) dessus."),
		*Acteur->GetActorNameOrLabel(), NombreEvacuees, PreuvesCollees.Num());
	return true;
}

void AZoneDehors::RetenirDansZone(AActor* Acteur)
{
	// Lance a pleine puissance, un bras traversait la zone et s'arretait 12 m plus loin : la
	// police ne l'aurait pas trouve, malgre le message. Il garde seulement sa chute.
	UPrimitiveComponent* Racine = Cast<UPrimitiveComponent>(Acteur->GetRootComponent());
	if (Racine && Racine->IsSimulatingPhysics())
	{
		const FVector Vitesse = Racine->GetPhysicsLinearVelocity();
		Racine->SetPhysicsLinearVelocity(FVector(0.0, 0.0, FMath::Min(Vitesse.Z, 0.0)));
	}
}

bool AZoneDehors::EstCandidat(const AActor* Acteur) const
{
	// Le joueur (et tout pion) ne declenche rien ; un outil (question 1 de T008 : un
	// outil propre jete dehors disparait) est toujours examine.
	if (!IsValid(Acteur) || Acteur->IsA<APawn>())
	{
		return false;
	}
	if (Acteur->IsA<AOutil>())
	{
		return true;
	}

	// Une preuve, mais seulement si on peut la PORTER (D027 : « preuve portable ») :
	// profil Grab ou Pull. Une tache de sang creee par le joueur dans la zone (T009 :
	// corps traine a travers) reste au sol et compte toujours (remarque 3, QA T008).
	const UInteractionProfileComponent* Profil = Acteur->FindComponentByClass<UInteractionProfileComponent>();
	const bool bTransportable = Profil
		&& (Profil->CanPerform(EInteractionType::Grab) || Profil->CanPerform(EInteractionType::Pull));
	// T009, T016 : la housse et le sac aussi ; l'armoire, sans Grab, n'est jamais concernee.
	return bTransportable
		&& (Acteur->FindComponentByClass<UEvidenceComponent>()
			|| Acteur->FindComponentByClass<UComposantContenant>()
			|| !GetPreuvesCollees(Acteur).IsEmpty());
}

TArray<UEvidenceComponent*> AZoneDehors::GetPreuvesCollees(const AActor* Acteur)
{
	TArray<UEvidenceComponent*> Preuves;
	TArray<AActor*> Attaches;
	if (Acteur)
	{
		Acteur->GetAttachedActors(Attaches);
	}
	for (const AActor* Attache : Attaches)
	{
		const APreuveNettoyable* Collee = Cast<APreuveNettoyable>(Attache);
		UEvidenceComponent* Preuve = Collee ? Collee->ComposantPreuve.Get() : nullptr;
		if (Preuve && Preuve->Etat == EEvidenceState::Active && !Preuve->EstEvacuee())
		{
			Preuves.Add(Preuve);
		}
	}
	return Preuves;
}

bool AZoneDehors::Contient(const FVector& Point) const
{
	// Dans le repere de la boite, il suffit de comparer chaque axe a la demi-taille.
	return Boite && FBox(-Boite->GetUnscaledBoxExtent(), Boite->GetUnscaledBoxExtent())
		.IsInsideOrOn(Boite->GetComponentTransform().InverseTransformPosition(Point));
}

bool AZoneDehors::ContientActeur(const AActor* Acteur) const
{
	const USceneComponent* Racine = Acteur ? Acteur->GetRootComponent() : nullptr;
	return Racine && Boite && (Boite->IsOverlappingActor(Acteur) || Contient(Racine->Bounds.Origin));
}

bool AZoneDehors::EvacuationPermise() const
{
	// Regle commune (T009) : Aucune ou Nettoyage. Meme resultat qu'en T008.
	return UMissionSubsystem::ActionsJoueurPermises(this);
}

APawn* AZoneDehors::GetJoueur() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

void AZoneDehors::Refuser(const AActor* Acteur, const UEvidenceComponent* Preuve) const
{
	// Display et non Warning : un refus est une regle du jeu, pas une erreur.
	UE_LOG(LogPreuves, Display,
		TEXT("Evacuation refusee : %s (%s, type %s) ne peut pas sortir seul (bEvacuableSeul = faux) : il faut un contenant ferme."),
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
