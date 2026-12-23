#include "EvidenceSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EvidenceComponent.h"
#include "EvidenceTypeDataAsset.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"

DEFINE_LOG_CATEGORY(LogPreuves);

namespace
{
	/** Duree (s) du message a l'ecran : tres longue, il est remplace a chaque changement. */
	constexpr float DureeAffichageDebug = 100000.0f;

	/** Nom C++ d'une valeur d'enum (ex. "Neutralisee"), sans accent, pour les logs. */
	template <typename TEnum>
	FString NomValeurEnum(TEnum Valeur)
	{
		const UEnum* Enum = StaticEnum<TEnum>();
		return Enum ? Enum->GetNameStringByValue(static_cast<int64>(Valeur)) : FString(TEXT("?"));
	}

	/** Origine lisible d'une preuve (T005) : trace du crime ou du joueur. */
	const TCHAR* NomOrigine(const UEvidenceComponent* Preuve)
	{
		return Preuve->bCreeParJoueur ? TEXT("Joueur") : TEXT("Crime");
	}

	/** Une ligne lisible par preuve, utilisee par le log et par l'affichage a l'ecran. */
	FString DecrirePreuve(int32 Index, const UEvidenceComponent* Preuve)
	{
		// Debut de ligne identique a T003/T004 ; T005 ajoute visibilite, origine et decouverte a la fin.
		const AActor* Proprietaire = Preuve->GetOwner();
		return FString::Printf(
			TEXT("[%d] %s (%s) Type=%s Gravite=%.2f Intensite=%.2f Etat=%s Contribution=%.2f/%.2f Visibilite=%s Origine=%s Decouverte=%s VuePolice=%s"),
			Index,
			Proprietaire ? *Proprietaire->GetActorNameOrLabel() : TEXT("?"),
			*Preuve->NomAffiche.ToString(),
			*NomValeurEnum(Preuve->Type),
			Preuve->Gravite,
			Preuve->Intensite,
			*NomValeurEnum(Preuve->Etat),
			Preuve->GetContributionScore(),
			Preuve->GetContributionMaximale(),
			*NomValeurEnum(Preuve->Visibilite),
			NomOrigine(Preuve),
			Preuve->bDecouverte ? TEXT("oui") : TEXT("non"),
			Preuve->bVueParPolice ? TEXT("oui") : TEXT("non"));
	}

	/** Tous les champs d'une preuve, pour Nettoyeur.ListePreuves (une seule ligne par preuve). */
	FString DecrirePreuveComplete(int32 Index, const UEvidenceComponent* Preuve)
	{
		const AActor* Proprietaire = Preuve->GetOwner();
		const UEvidenceTypeDataAsset* TypePreuve = Preuve->TypePreuve;

		// La gravite n'est « surchargee » que si un type est la pour fournir l'autre valeur.
		const bool bGraviteSurchargee = TypePreuve && Preuve->bSurchargerGravite;

		return FString::Printf(
			TEXT("[%d] %s (%s) TypePreuve=%s Famille=%s Gravite=%.2f%s Intensite=%.2f Etat=%s Visibilite=%s Origine=%s Decouverte=%s Emplacement=%s Contribution=%.2f/%.2f VuePolice=%s Evacuee=%s"),
			Index,
			Proprietaire ? *Proprietaire->GetActorNameOrLabel() : TEXT("?"),
			*Preuve->NomAffiche.ToString(),
			TypePreuve ? *TypePreuve->GetName() : TEXT("aucun"),
			*NomValeurEnum(Preuve->Type),
			Preuve->Gravite,
			bGraviteSurchargee ? TEXT(" (surchargee)") : TEXT(""),
			Preuve->Intensite,
			*NomValeurEnum(Preuve->Etat),
			*NomValeurEnum(Preuve->Visibilite),
			NomOrigine(Preuve),
			Preuve->bDecouverte ? TEXT("oui") : TEXT("non"),
			*NomValeurEnum(Preuve->Emplacement),
			Preuve->GetContributionScore(),
			Preuve->GetContributionMaximale(),
			// T007 : vue par la police, avec l'intensite figee au moment ou elle a ete vue.
			Preuve->bVueParPolice ? *FString::Printf(TEXT("oui (%.2f)"), Preuve->IntensiteVueParPolice) : TEXT("non"),
			// T008 : evacuee dehors (emplacement HorsZone) : contribue 0, garde sa gravite au total.
			Preuve->EstEvacuee() ? TEXT("oui") : TEXT("non"));
	}
}

// ---------------------------------------------------------------------------
// Cycle de vie
// ---------------------------------------------------------------------------

bool UEvidenceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Pas de registre dans le monde de l'editeur (hors Play) ni dans les apercus.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UEvidenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Preuves.Reset();
	ScoreDetection = 0.0f;
	GraviteRetiree = 0.0f;
	NombrePreuvesDetruites = 0;
	TotalMaximal = 0.0f;
}

void UEvidenceSubsystem::Deinitialize()
{
	if (GEngine)
	{
		GEngine->RemoveOnScreenDebugMessage(GetCleAffichage());
	}

	Preuves.Reset();

	Super::Deinitialize();
}

// ---------------------------------------------------------------------------
// Registre
// ---------------------------------------------------------------------------

void UEvidenceSubsystem::EnregistrerPreuve(UEvidenceComponent* Preuve)
{
	if (!IsValid(Preuve))
	{
		return;
	}

	// AddUnique : un double enregistrement ne compterait pas deux fois la preuve.
	Preuves.AddUnique(TWeakObjectPtr<UEvidenceComponent>(Preuve));
	RecalculerScore();
}

void UEvidenceSubsystem::DesenregistrerPreuve(UEvidenceComponent* Preuve, bool bPreuveDetruite)
{
	// Remove compare les pointeurs : fonctionne aussi pendant la destruction.
	const int32 NombreRetire = Preuves.Remove(TWeakObjectPtr<UEvidenceComponent>(Preuve));

	const UWorld* Monde = GetWorld();
	const bool bMondeSeFerme = !Monde || Monde->bIsTearingDown;

	// Fin de partie : toutes les preuves partent, inutile de recalculer a chaque fois.
	if (NombreRetire == 0 || bMondeSeFerme)
	{
		return;
	}

	// D014 : une preuve detruite en cours de partie faisait partie de la scene ;
	// sa gravite reste dans le total, sinon la detruire ferait MONTER le score.
	// GetContributionMaximale vaut 0 pour une preuve Invalide : elle sort du total.
	// Le composant est encore lisible ici (EndPlay est appele avant sa destruction).
	if (bPreuveDetruite && Preuve)
	{
		GraviteRetiree += Preuve->GetContributionMaximale();
		++NombrePreuvesDetruites;
	}

	RecalculerScore();
}

void UEvidenceSubsystem::NotifierChangementPreuve(UEvidenceComponent* Preuve)
{
	// Une preuve pas (encore) enregistree, ex. modifiee avant son BeginPlay, est ignoree :
	// elle sera comptee a son enregistrement.
	if (Preuve && Preuves.Contains(TWeakObjectPtr<UEvidenceComponent>(Preuve)))
	{
		RecalculerScore();
	}
}

void UEvidenceSubsystem::NotifierPreuveDecouverte(UEvidenceComponent* Preuve)
{
	// Meme regle que NotifierChangementPreuve : seule une preuve enregistree est annoncee.
	// UEvidenceComponent::MarquerDecouverte garantit deja une seule annonce par preuve.
	if (!Preuve || !Preuves.Contains(TWeakObjectPtr<UEvidenceComponent>(Preuve)))
	{
		return;
	}

	const AActor* Proprietaire = Preuve->GetOwner();
	UE_LOG(LogPreuves, Display, TEXT("Preuve decouverte : %s (%s)"),
		Proprietaire ? *Proprietaire->GetActorNameOrLabel() : TEXT("?"),
		*Preuve->NomAffiche.ToString());

	OnPreuveDecouverte.Broadcast(Preuve);
}

TArray<UEvidenceComponent*> UEvidenceSubsystem::GetPreuves() const
{
	TArray<UEvidenceComponent*> Resultat;
	Resultat.Reserve(Preuves.Num());

	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : Preuves)
	{
		// Get() rend nullptr si le composant a ete detruit entre-temps.
		if (UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			Resultat.Add(Preuve);
		}
	}

	return Resultat;
}

TArray<UEvidenceComponent*> UEvidenceSubsystem::GetPreuvesDecouvertes() const
{
	// FilterByPredicate : copie des seuls elements pour lesquels la lambda rend vrai.
	return GetPreuves().FilterByPredicate([](const UEvidenceComponent* Preuve)
	{
		return Preuve->bDecouverte;
	});
}

TArray<UEvidenceComponent*> UEvidenceSubsystem::GetPreuvesCreeesParJoueur() const
{
	return GetPreuves().FilterByPredicate([](const UEvidenceComponent* Preuve)
	{
		return Preuve->bCreeParJoueur;
	});
}

TArray<UEvidenceComponent*> UEvidenceSubsystem::GetPreuvesParEmplacement(EEvidenceEmplacement EmplacementCherche) const
{
	// [EmplacementCherche] : la lambda garde une copie du parametre pour le comparer.
	return GetPreuves().FilterByPredicate([EmplacementCherche](const UEvidenceComponent* Preuve)
	{
		return Preuve->Emplacement == EmplacementCherche;
	});
}

// ---------------------------------------------------------------------------
// Creation de preuves en jeu (T005)
// ---------------------------------------------------------------------------

UEvidenceComponent* UEvidenceSubsystem::CreerPreuve(UEvidenceTypeDataAsset* Type, const FTransform& Transform,
	AActor* Support, bool bCreeParJoueur, float Intensite)
{
	// 1. Verifications : chaque echec ecrit pourquoi et rend nullptr, sans rien creer.
	if (!Type)
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : aucun type de preuve fourni, rien n'est cree."));
		return nullptr;
	}

	UClass* Classe = Type->ClasseAApparaitre.Get();
	if (!Classe)
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : le type %s n'a pas de ClasseAApparaitre, rien n'est cree."),
			*Type->GetName());
		return nullptr;
	}

	// Une classe abstraite ne peut pas avoir d'exemplaire : SpawnActor echouerait avec une erreur du moteur.
	if (Classe->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : la classe %s du type %s est abstraite, rien n'est cree."),
			*Classe->GetName(), *Type->GetName());
		return nullptr;
	}

	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : pas de monde, rien n'est cree."));
		return nullptr;
	}

	// 2. Apparition DIFFEREE : l'acteur et ses composants C++ existent, mais son
	//    BeginPlay (donc l'enregistrement de la preuve) n'a pas encore eu lieu.
	//    AlwaysSpawn : une trace au sol doit apparaitre meme si elle touche un objet.
	AActor* Acteur = Monde->SpawnActorDeferred<AActor>(Classe, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Acteur)
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : l'apparition de %s a echoue."), *Classe->GetName());
		return nullptr;
	}

	// 3. Composant cree en C++ (ex. ComposantPreuve d'APreuveNettoyable) : on le
	//    regle AVANT son BeginPlay, qui recopie le type puis enregistre la preuve
	//    une seule fois, deja avec les bonnes valeurs.
	UEvidenceComponent* Preuve = Acteur->FindComponentByClass<UEvidenceComponent>();
	if (Preuve)
	{
		Preuve->bCreeParJoueur = bCreeParJoueur;
		Preuve->Intensite = Intensite; // bornee a 0..1 par son BeginPlay
		Preuve->DefinirTypePreuve(Type);
	}

	// MultiplyWithRoot : garde l'echelle du composant racine reglee dans le Blueprint
	// (sinon la valeur par defaut de FinishSpawning la remplacerait par celle de Transform).
	Acteur->FinishSpawning(Transform, false, nullptr, ESpawnActorScaleMethod::MultiplyWithRoot);
	if (!IsValid(Acteur))
	{
		UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : %s a ete detruit pendant son apparition."), *Classe->GetName());
		return nullptr;
	}

	if (!Preuve)
	{
		// 4a. Composant ajoute dans le Blueprint : il n'existe qu'apres FinishSpawning
		//     et s'est deja enregistre avec ses propres valeurs. DefinirTypePreuve
		//     previent le registre ; le dernier appel couvre le cas « meme type ».
		Preuve = Acteur->FindComponentByClass<UEvidenceComponent>();
		if (Preuve)
		{
			Preuve->bCreeParJoueur = bCreeParJoueur;
			Preuve->DefinirIntensite(Intensite);
			Preuve->DefinirTypePreuve(Type);
			NotifierChangementPreuve(Preuve);
		}
		else
		{
			// 4b. Aucun composant de preuve : on en ajoute un a l'execution.
			//     NewObject le cree, AddInstanceComponent le declare a l'acteur,
			//     RegisterComponent le met en service ; l'acteur etant deja en jeu,
			//     RegisterComponent lance aussi son BeginPlay -> enregistrement.
			Preuve = NewObject<UEvidenceComponent>(Acteur);
			Preuve->bCreeParJoueur = bCreeParJoueur;
			Preuve->Intensite = Intensite;
			Preuve->DefinirTypePreuve(Type);
			Acteur->AddInstanceComponent(Preuve);
			Preuve->RegisterComponent();
		}
	}

	// 5. Support (ex. un meuble) : la preuve le suit s'il bouge. KeepWorldTransform :
	//    elle reste la ou elle vient d'apparaitre au moment de l'attache.
	if (IsValid(Support) && Support != Acteur)
	{
		if (!Acteur->AttachToActor(Support, FAttachmentTransformRules::KeepWorldTransform))
		{
			UE_LOG(LogPreuves, Warning, TEXT("CreerPreuve : impossible d'attacher %s a %s."),
				*Acteur->GetActorNameOrLabel(), *Support->GetActorNameOrLabel());
		}
	}

	UE_LOG(LogPreuves, Display, TEXT("Preuve creee : %s (type %s, origine %s)"),
		*Acteur->GetActorNameOrLabel(), *Type->GetName(), NomOrigine(Preuve));

	return Preuve;
}

// ---------------------------------------------------------------------------
// Score
// ---------------------------------------------------------------------------

void UEvidenceSubsystem::RecalculerScore()
{
	// Nettoyage du registre : on oublie les composants detruits sans EndPlay.
	Preuves.RemoveAll([](const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible)
	{
		return !PreuveFaible.IsValid();
	});

	/*
	 * Formule simple du GDD §5.5 :
	 *
	 *   score = 100 x Somme(gravite x intensite, preuves Actives)
	 *               / Somme(gravite, toutes les preuves sauf Invalides)
	 *
	 * Numerateur  : GetContributionScore()  (0 si Neutralisee ou Masquee — v1).
	 * Denominateur: GetContributionMaximale() (chaque preuve comptee intacte).
	 *
	 * Exemple : sang (gravite 2, intensite 0,5, Active) + corps (gravite 4,
	 * intensite 1, Active) -> 100 x (2x0,5 + 4x1) / (2 + 4) = 100 x 5/6 = 83,3 %.
	 * Si le corps passe Neutralise -> 100 x 1/6 = 16,7 %.
	 *
	 * D014 : les preuves detruites ne sont plus dans le registre, mais leur gravite
	 * (GraviteRetiree) reste au denominateur. Exemple : sang (2) neutralise +
	 * empreinte (7) a 0,5 -> 100 x 3,5 / 9 = 38,9 % ; on detruit le sang ->
	 * 100 x 3,5 / (7 + 2 retires) = 38,9 % (inchange).
	 *
	 * T008 (D027) : une preuve evacuee dehors reste dans le registre (son acteur est
	 * cache, pas detruit) : GetContributionScore vaut 0, GetContributionMaximale
	 * garde sa gravite. Exemple : 2 taches (2) + empreinte (7) + couteau (6), tout
	 * actif -> 100 % ; couteau evacue -> 100 x 11 / 17 = 64,7 % (total inchange : 17).
	 */
	float SommeContributions = 0.0f;
	float SommeMaximale = GraviteRetiree;

	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : Preuves)
	{
		if (const UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			SommeContributions += Preuve->GetContributionScore();
			SommeMaximale += Preuve->GetContributionMaximale();
		}
	}

	// Aucune preuve (ou gravites toutes nulles) : 0 %, sans division par zero.
	const float NouveauScore = SommeMaximale > UE_KINDA_SMALL_NUMBER
		? FMath::Clamp(100.0f * SommeContributions / SommeMaximale, 0.0f, 100.0f)
		: 0.0f;

	const bool bScoreChange = !FMath::IsNearlyEqual(NouveauScore, ScoreDetection);
	ScoreDetection = NouveauScore;
	TotalMaximal = SommeMaximale;

	MettreAJourAffichage();

	if (bScoreChange)
	{
		OnScoreChanged.Broadcast(ScoreDetection);
	}
}

float UEvidenceSubsystem::GetTotalMaximal() const
{
	// Meme somme que dans RecalculerScore, refaite ici pour ne jamais lire une valeur
	// en retard (une fonction const ne peut pas mettre TotalMaximal a jour).
	float SommeMaximale = GraviteRetiree;
	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : Preuves)
	{
		if (const UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			SommeMaximale += Preuve->GetContributionMaximale();
		}
	}
	return SommeMaximale;
}

float UEvidenceSubsystem::GetSuspicion() const
{
	/*
	 * Suspicion (T013, D043) : seules les preuves VUES comptent, avec l'intensite
	 * qu'elles avaient quand la police les a vues. C'est une somme de points, sans
	 * division par le total : creer des traces que la police ne voit pas ne change rien.
	 *
	 * Exemple : 2 taches de sang intactes vues (2 x 1 chacune) + une chaise vue (3 x 1)
	 * + empreinte (7, UV seulement, pas vue) -> 2 + 2 + 3 = 7 points.
	 */
	float Suspicion = 0.0f;
	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : Preuves)
	{
		if (const UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			Suspicion += Preuve->GetContributionVueParPolice();
		}
	}
	return Suspicion;
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

uint64 UEvidenceSubsystem::GetCleAffichage() const
{
	// Identifiant unique de cet objet : un registre par monde, donc une ligne par monde.
	return static_cast<uint64>(GetUniqueID());
}

void UEvidenceSubsystem::DefinirAffichageDebug(bool bAfficher)
{
	bAfficherDebug = bAfficher;
	MettreAJourAffichage();
}

void UEvidenceSubsystem::MettreAJourAffichage() const
{
	if (!GEngine)
	{
		return;
	}

	if (!bAfficherDebug)
	{
		GEngine->RemoveOnScreenDebugMessage(GetCleAffichage());
		return;
	}

	const TArray<UEvidenceComponent*> Liste = GetPreuves();

	FString Message = DecrireScore(Liste.Num());
	for (int32 Index = 0; Index < Liste.Num(); ++Index)
	{
		Message += TEXT("\n") + DecrirePreuve(Index, Liste[Index]);
	}

	// Meme cle : le message precedent est remplace au lieu de s'empiler.
	GEngine->AddOnScreenDebugMessage(GetCleAffichage(), DureeAffichageDebug, FColor::Yellow, Message);
}

FString UEvidenceSubsystem::DecrireScore(int32 NombrePreuves) const
{
	// Ex. : "Score de detection : 38.9 % (1 preuve(s)) | Total maximal = 9.00 dont gravite
	// retiree = 2.00 (1 preuve(s) detruite(s))"
	return FString::Printf(
		TEXT("Score de detection : %.1f %% (%d preuve(s)) | Total maximal = %.2f dont gravite retiree = %.2f (%d preuve(s) detruite(s))"),
		ScoreDetection,
		NombrePreuves,
		TotalMaximal,
		GraviteRetiree,
		NombrePreuvesDetruites);
}

void UEvidenceSubsystem::LoguerEtat() const
{
	const TArray<UEvidenceComponent*> Liste = GetPreuves();

	UE_LOG(LogPreuves, Display, TEXT("%s"), *DecrireScore(Liste.Num()));
	for (int32 Index = 0; Index < Liste.Num(); ++Index)
	{
		UE_LOG(LogPreuves, Display, TEXT("  %s"), *DecrirePreuve(Index, Liste[Index]));
	}
}

void UEvidenceSubsystem::LoguerListeComplete(const TArray<UEvidenceComponent*>& Liste, const FString& Titre) const
{
	// Le numero affiche est celui du registre (le meme que Nettoyeur.Score), meme
	// dans une liste filtree : on peut le reutiliser tel quel dans les commandes.
	const TArray<UEvidenceComponent*> Toutes = GetPreuves();

	UE_LOG(LogPreuves, Display, TEXT("%s"), *DecrireScore(Toutes.Num()));
	UE_LOG(LogPreuves, Display, TEXT("Liste des preuves (%s) : %d"), *Titre, Liste.Num());
	for (const UEvidenceComponent* Preuve : Liste)
	{
		if (Preuve)
		{
			UE_LOG(LogPreuves, Display, TEXT("  %s"), *DecrirePreuveComplete(Toutes.IndexOfByKey(Preuve), Preuve));
		}
	}
}

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/**
	 * Registre du monde de jeu. La commande recoit le monde depuis lequel elle est
	 * tapee ; si c'est le monde de l'editeur (Output Log hors fenetre de jeu),
	 * on cherche le monde PIE ou Game ouvert.
	 */
	UEvidenceSubsystem* TrouverRegistre(UWorld* MondeDonne)
	{
		if (MondeDonne && MondeDonne->IsGameWorld())
		{
			if (UEvidenceSubsystem* Registre = MondeDonne->GetSubsystem<UEvidenceSubsystem>())
			{
				return Registre;
			}
		}

		if (GEngine)
		{
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* Monde = Contexte.World();
				if (Monde && Monde->IsGameWorld())
				{
					if (UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
					{
						return Registre;
					}
				}
			}
		}

		UE_LOG(LogPreuves, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	/** Preuve designee par son numero dans Nettoyeur.Score, ou par nom d'acteur / NomAffiche. */
	UEvidenceComponent* TrouverPreuve(const UEvidenceSubsystem& Registre, const FString& Identifiant)
	{
		const TArray<UEvidenceComponent*> Liste = Registre.GetPreuves();

		if (Identifiant.IsNumeric())
		{
			const int32 Index = FCString::Atoi(*Identifiant);
			if (Liste.IsValidIndex(Index))
			{
				return Liste[Index];
			}
		}

		for (UEvidenceComponent* Preuve : Liste)
		{
			const AActor* Proprietaire = Preuve->GetOwner();
			if (Proprietaire
				&& (Proprietaire->GetName().Equals(Identifiant, ESearchCase::IgnoreCase)
					|| Proprietaire->GetActorNameOrLabel().Equals(Identifiant, ESearchCase::IgnoreCase)))
			{
				return Preuve;
			}
			if (Preuve->NomAffiche.ToString().Equals(Identifiant, ESearchCase::IgnoreCase))
			{
				return Preuve;
			}
		}

		UE_LOG(LogPreuves, Warning, TEXT("Preuve introuvable : %s (voir Nettoyeur.Score)."), *Identifiant);
		return nullptr;
	}

	/**
	 * Valeur d'enum d'apres son nom C++ (ex. "Neutralisee", "Contenant"), sans tenir
	 * compte des majuscules. NumEnums() compte aussi la valeur cachee _MAX ajoutee
	 * par UHT, d'ou le - 1. Renvoie false si le nom n'existe pas.
	 */
	template <typename TEnum>
	bool LireValeurEnum(const FString& Texte, TEnum& OutValeur)
	{
		const UEnum* Enum = StaticEnum<TEnum>();
		if (!Enum)
		{
			return false;
		}

		for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
		{
			if (Enum->GetNameStringByIndex(Index).Equals(Texte, ESearchCase::IgnoreCase))
			{
				OutValeur = static_cast<TEnum>(Enum->GetValueByIndex(Index));
				return true;
			}
		}
		return false;
	}

	/** Lit "<preuve> <nombre>" ; renvoie false (et explique) si les arguments manquent. */
	bool LirePreuveEtNombre(const TArray<FString>& Args, UWorld* Monde, const TCHAR* Usage,
		UEvidenceSubsystem*& OutRegistre, UEvidenceComponent*& OutPreuve, float& OutNombre)
	{
		if (Args.Num() < 2 || !Args[1].IsNumeric())
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : %s"), Usage);
			return false;
		}

		OutRegistre = TrouverRegistre(Monde);
		OutPreuve = OutRegistre ? TrouverPreuve(*OutRegistre, Args[0]) : nullptr;
		OutNombre = FCString::Atof(*Args[1]);
		return OutPreuve != nullptr;
	}

	void ExecuterScore(const TArray<FString>& Args, UWorld* Monde)
	{
		if (const UEvidenceSubsystem* Registre = TrouverRegistre(Monde))
		{
			Registre->LoguerEtat();
		}
	}

	void ExecuterAfficherScore(const TArray<FString>& Args, UWorld* Monde)
	{
		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		if (!Registre)
		{
			return;
		}

		// Sans argument : bascule. Avec 0 / 1 : force.
		const bool bAfficher = Args.Num() > 0
			? FCString::Atoi(*Args[0]) != 0
			: !Registre->EstAffichageDebugActif();
		Registre->DefinirAffichageDebug(bAfficher);
		UE_LOG(LogPreuves, Display, TEXT("Affichage du score : %s"), bAfficher ? TEXT("oui") : TEXT("non"));
	}

	void ExecuterTestIntensite(const TArray<FString>& Args, UWorld* Monde)
	{
		UEvidenceSubsystem* Registre = nullptr;
		UEvidenceComponent* Preuve = nullptr;
		float Valeur = 0.0f;
		if (LirePreuveEtNombre(Args, Monde, TEXT("Nettoyeur.TestIntensite <numero|nom> <0..1>"), Registre, Preuve, Valeur))
		{
			Preuve->DefinirIntensite(Valeur);
			Registre->LoguerEtat();
		}
	}

	void ExecuterTestReduire(const TArray<FString>& Args, UWorld* Monde)
	{
		UEvidenceSubsystem* Registre = nullptr;
		UEvidenceComponent* Preuve = nullptr;
		float Quantite = 0.0f;
		if (LirePreuveEtNombre(Args, Monde, TEXT("Nettoyeur.TestReduire <numero|nom> <quantite>"), Registre, Preuve, Quantite))
		{
			Preuve->ReduireIntensite(Quantite);
			Registre->LoguerEtat();
		}
	}

	void ExecuterTestEtat(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 2)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : Nettoyeur.TestEtat <numero|nom> <Active|Neutralisee|Masquee|Invalide>"));
			return;
		}

		EEvidenceState EtatLu = EEvidenceState::Active;
		if (!LireValeurEnum(Args[1], EtatLu))
		{
			UE_LOG(LogPreuves, Warning, TEXT("Etat inconnu : %s (Active, Neutralisee, Masquee, Invalide)."), *Args[1]);
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		UEvidenceComponent* Preuve = Registre ? TrouverPreuve(*Registre, Args[0]) : nullptr;
		if (Preuve)
		{
			Preuve->DefinirEtat(EtatLu);
			Registre->LoguerEtat();
		}
	}

	void ExecuterTestDetruire(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : Nettoyeur.TestDetruire <numero|nom>"));
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		UEvidenceComponent* Preuve = Registre ? TrouverPreuve(*Registre, Args[0]) : nullptr;
		AActor* Proprietaire = Preuve ? Preuve->GetOwner() : nullptr;
		if (Proprietaire)
		{
			UE_LOG(LogPreuves, Display, TEXT("Destruction de %s"), *Proprietaire->GetActorNameOrLabel());
			// Destroy -> EndPlay (Destroyed) du composant -> retrait du registre,
			// gravite gardee dans le total (D014) -> score recalcule.
			Proprietaire->Destroy();
			Registre->LoguerEtat();
		}
	}

	// --- T005 -----------------------------------------------------------------

	/** Distance (cm) devant le joueur ou Nettoyeur.TestCreerPreuve fait apparaitre la preuve. */
	constexpr float DistanceCreationTest = 150.0f;

	/** Hauteur (cm) sous ce point ou l'on cherche le sol. */
	constexpr float HauteurRechercheSol = 500.0f;

	/** Petit decalage (cm) au-dessus du sol, pour ne pas apparaitre dedans. */
	constexpr float DecalageAuDessusDuSol = 1.0f;

	/**
	 * Transformation « devant le joueur, posee au sol » : point a DistanceCreationTest
	 * dans la direction du regard (a l'horizontale), puis rayon vers le bas pour
	 * trouver le sol. Sans sol trouve, le point reste a hauteur des yeux.
	 */
	bool CalculerTransformDevantJoueur(UWorld* Monde, FTransform& OutTransform)
	{
		APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
		if (!Controleur)
		{
			return false;
		}

		FVector PositionVue;
		FRotator RotationVue;
		Controleur->GetPlayerViewPoint(PositionVue, RotationVue);

		// Seul le cap (Yaw) compte : la preuve reste a plat meme si l'on regarde en bas.
		const FRotator Cap(0.0f, RotationVue.Yaw, 0.0f);
		FVector Position = PositionVue + Cap.Vector() * DistanceCreationTest;

		FCollisionQueryParams Parametres;
		if (APawn* Pion = Controleur->GetPawn())
		{
			Parametres.AddIgnoredActor(Pion);
		}

		FHitResult Impact;
		if (Monde->LineTraceSingleByChannel(Impact, Position, Position - FVector::UpVector * HauteurRechercheSol,
			ECC_Visibility, Parametres))
		{
			Position = Impact.ImpactPoint + FVector::UpVector * DecalageAuDessusDuSol;
		}

		OutTransform = FTransform(Cap, Position);
		return true;
	}

	void ExecuterListePreuves(const TArray<FString>& Args, UWorld* Monde)
	{
		const UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		if (!Registre)
		{
			return;
		}

		// Sans argument : toutes. Sinon le filtre appelle la requete correspondante
		// du registre (c'est aussi le test de ces requetes).
		if (Args.Num() == 0)
		{
			Registre->LoguerListeComplete(Registre->GetPreuves(), TEXT("toutes"));
			return;
		}

		EEvidenceEmplacement EmplacementLu = EEvidenceEmplacement::Scene;
		if (Args[0].Equals(TEXT("decouvertes"), ESearchCase::IgnoreCase))
		{
			Registre->LoguerListeComplete(Registre->GetPreuvesDecouvertes(), TEXT("decouvertes"));
		}
		else if (Args[0].Equals(TEXT("joueur"), ESearchCase::IgnoreCase))
		{
			Registre->LoguerListeComplete(Registre->GetPreuvesCreeesParJoueur(), TEXT("creees par le joueur"));
		}
		else if (LireValeurEnum(Args[0], EmplacementLu))
		{
			Registre->LoguerListeComplete(Registre->GetPreuvesParEmplacement(EmplacementLu),
				FString::Printf(TEXT("emplacement %s"), *NomValeurEnum(EmplacementLu)));
		}
		else
		{
			UE_LOG(LogPreuves, Warning,
				TEXT("Usage : Nettoyeur.ListePreuves [decouvertes|joueur|Scene|Contenant|Van|Enterree|HorsZone]"));
		}
	}

	void ExecuterTestCreerPreuve(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogPreuves, Warning,
				TEXT("Usage : Nettoyeur.TestCreerPreuve <chemin du DA> (ex. /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas)"));
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		if (!Registre)
		{
			return;
		}

		// Accepte aussi le texte de « Copier la reference » du Content Browser
		// (/Script/Nettoyeur.EvidenceTypeDataAsset'/Game/.../DA_X.DA_X') : on n'en garde
		// que le chemin. Sans ".Nom" a la fin, on l'ajoute : /Game/.../DA_X.DA_X.
		FString Chemin = FPackageName::ExportTextPathToObjectPath(Args[0]);
		if (!Chemin.Contains(TEXT(".")))
		{
			const FString NomAsset = FPackageName::GetShortName(*Chemin);
			Chemin = Chemin + TEXT(".") + NomAsset;
		}

		// LOAD_NoWarn : en cas de faute de frappe, notre message suffit.
		UEvidenceTypeDataAsset* Type = LoadObject<UEvidenceTypeDataAsset>(nullptr, Chemin, {}, LOAD_NoWarn);
		if (!Type)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Type de preuve introuvable : %s (verifier le chemin du Data Asset)."), *Chemin);
			return;
		}

		FTransform Transform;
		if (!CalculerTransformDevantJoueur(Registre->GetWorld(), Transform))
		{
			UE_LOG(LogPreuves, Warning, TEXT("Nettoyeur.TestCreerPreuve : aucun joueur dans le monde de jeu."));
			return;
		}

		// CreerPreuve ecrit elle-meme la raison d'un echec (type sans classe...).
		if (Registre->CreerPreuve(Type, Transform, nullptr, true))
		{
			Registre->LoguerListeComplete(Registre->GetPreuves(), TEXT("toutes"));
		}
	}

	void ExecuterTestDecouvrir(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : Nettoyeur.TestDecouvrir <numero|nom|all>"));
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		if (!Registre)
		{
			return;
		}

		TArray<UEvidenceComponent*> Cibles;
		if (Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase))
		{
			Cibles = Registre->GetPreuves();
		}
		else if (UEvidenceComponent* Preuve = TrouverPreuve(*Registre, Args[0]))
		{
			Cibles.Add(Preuve);
		}
		else
		{
			return;
		}

		// MarquerDecouverte ignore une preuve deja decouverte : on compte les nouvelles.
		int32 NombreNouvelles = 0;
		for (UEvidenceComponent* Preuve : Cibles)
		{
			if (!Preuve->bDecouverte)
			{
				++NombreNouvelles;
			}
			Preuve->MarquerDecouverte();
		}

		UE_LOG(LogPreuves, Display, TEXT("Nettoyeur.TestDecouvrir : %d nouvelle(s) preuve(s) decouverte(s)."), NombreNouvelles);
		Registre->LoguerListeComplete(Registre->GetPreuves(), TEXT("toutes"));
	}

	void ExecuterTestEmplacement(const TArray<FString>& Args, UWorld* Monde)
	{
		EEvidenceEmplacement EmplacementLu = EEvidenceEmplacement::Scene;
		if (Args.Num() < 2 || !LireValeurEnum(Args[1], EmplacementLu))
		{
			UE_LOG(LogPreuves, Warning,
				TEXT("Usage : Nettoyeur.TestEmplacement <numero|nom> <Scene|Contenant|Van|Enterree|HorsZone>"));
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		UEvidenceComponent* Preuve = Registre ? TrouverPreuve(*Registre, Args[0]) : nullptr;
		if (Preuve)
		{
			Preuve->DefinirEmplacement(EmplacementLu);
			Registre->LoguerListeComplete(Registre->GetPreuves(), TEXT("toutes"));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeScore(
		TEXT("Nettoyeur.Score"),
		TEXT("Ecrit le score de detection et la liste numerotee des preuves dans l'Output Log (LogPreuves)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterScore));

	FAutoConsoleCommandWithWorldAndArgs CommandeAfficherScore(
		TEXT("Nettoyeur.AfficherScore"),
		TEXT("Affiche le score et les preuves en haut de l'ecran. Nettoyeur.AfficherScore 1 | 0 (sans argument : bascule)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterAfficherScore));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestIntensite(
		TEXT("Nettoyeur.TestIntensite"),
		TEXT("Test : regle l'intensite d'une preuve sans changer son etat. Nettoyeur.TestIntensite <numero|nom> <0..1>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestIntensite));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestReduire(
		TEXT("Nettoyeur.TestReduire"),
		TEXT("Test : nettoie une preuve de <quantite> (Neutralisee a 0). Nettoyeur.TestReduire <numero|nom> <quantite>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestReduire));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestEtat(
		TEXT("Nettoyeur.TestEtat"),
		TEXT("Test : change l'etat d'une preuve. Nettoyeur.TestEtat <numero|nom> <Active|Neutralisee|Masquee|Invalide>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestEtat));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestDetruire(
		TEXT("Nettoyeur.TestDetruire"),
		TEXT("Test : detruit l'acteur qui porte une preuve. Nettoyeur.TestDetruire <numero|nom>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestDetruire));

	FAutoConsoleCommandWithWorldAndArgs CommandeListePreuves(
		TEXT("Nettoyeur.ListePreuves"),
		TEXT("Ecrit toutes les preuves avec tous leurs champs (LogPreuves). Filtre facultatif : Nettoyeur.ListePreuves [decouvertes|joueur|Scene|Contenant|Van|Enterree|HorsZone]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterListePreuves));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestCreerPreuve(
		TEXT("Nettoyeur.TestCreerPreuve"),
		TEXT("Test : fait apparaitre une preuve du type donne devant le joueur (creee par le joueur). Nettoyeur.TestCreerPreuve <chemin du DA>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestCreerPreuve));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestDecouvrir(
		TEXT("Nettoyeur.TestDecouvrir"),
		TEXT("Test : marque une preuve (ou toutes) comme decouverte. Nettoyeur.TestDecouvrir <numero|nom|all>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestDecouvrir));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestEmplacement(
		TEXT("Nettoyeur.TestEmplacement"),
		TEXT("Test : change l'emplacement d'une preuve. Nettoyeur.TestEmplacement <numero|nom> <Scene|Contenant|Van|Enterree|HorsZone>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestEmplacement));
}

#endif // !UE_BUILD_SHIPPING
