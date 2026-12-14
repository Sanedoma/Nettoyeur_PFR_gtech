#include "EvidenceSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EvidenceComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"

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

	/** Une ligne lisible par preuve, utilisee par le log et par l'affichage a l'ecran. */
	FString DecrirePreuve(int32 Index, const UEvidenceComponent* Preuve)
	{
		const AActor* Proprietaire = Preuve->GetOwner();
		return FString::Printf(
			TEXT("[%d] %s (%s) Type=%s Gravite=%.2f Intensite=%.2f Etat=%s Contribution=%.2f/%.2f"),
			Index,
			Proprietaire ? *Proprietaire->GetActorNameOrLabel() : TEXT("?"),
			*Preuve->NomAffiche.ToString(),
			*NomValeurEnum(Preuve->Type),
			Preuve->Gravite,
			Preuve->Intensite,
			*NomValeurEnum(Preuve->Etat),
			Preuve->GetContributionScore(),
			Preuve->GetContributionMaximale());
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
		const UEnum* EnumEtat = StaticEnum<EEvidenceState>();
		if (Args.Num() < 2 || !EnumEtat)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Usage : Nettoyeur.TestEtat <numero|nom> <Active|Neutralisee|Masquee|Invalide>"));
			return;
		}

		// NumEnums() compte aussi la valeur cachee _MAX ajoutee par UHT, d'ou le - 1.
		int64 ValeurTrouvee = INDEX_NONE;
		for (int32 Index = 0; Index < EnumEtat->NumEnums() - 1; ++Index)
		{
			if (EnumEtat->GetNameStringByIndex(Index).Equals(Args[1], ESearchCase::IgnoreCase))
			{
				ValeurTrouvee = EnumEtat->GetValueByIndex(Index);
				break;
			}
		}
		if (ValeurTrouvee == INDEX_NONE)
		{
			UE_LOG(LogPreuves, Warning, TEXT("Etat inconnu : %s (Active, Neutralisee, Masquee, Invalide)."), *Args[1]);
			return;
		}

		UEvidenceSubsystem* Registre = TrouverRegistre(Monde);
		UEvidenceComponent* Preuve = Registre ? TrouverPreuve(*Registre, Args[0]) : nullptr;
		if (Preuve)
		{
			Preuve->DefinirEtat(static_cast<EEvidenceState>(ValeurTrouvee));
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
}

#endif // !UE_BUILD_SHIPPING
