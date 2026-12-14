#include "MissionSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "MissionDataAsset.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Police/Policier.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogMission);

namespace
{
	/**
	 * Nom C++ d'une valeur d'enum de mission (ex. "Nettoyage"), pour les logs.
	 * Nom different de NomValeurEnum (EvidenceSubsystem.cpp) : en « unity build »,
	 * plusieurs .cpp sont compiles ensemble et deux fonctions de meme nom dans des
	 * namespaces anonymes entreraient en conflit.
	 */
	template <typename TEnum>
	FString NomEnumMission(TEnum Valeur)
	{
		const UEnum* Enum = StaticEnum<TEnum>();
		return Enum ? Enum->GetNameStringByValue(static_cast<int64>(Valeur)) : FString(TEXT("?"));
	}

	/**
	 * Marge (s) avant d'arrondir le chrono a la seconde superieure : la minuterie
	 * de chaque seconde tombe sur des valeurs comme 479,00002 ; sans marge on
	 * afficherait 08:00 au lieu de 07:59.
	 */
	constexpr float MargeArrondiChrono = 0.05f;
}

// ---------------------------------------------------------------------------
// Cycle de vie
// ---------------------------------------------------------------------------

bool UMissionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UMissionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Un nouveau monde (OpenLevel, relance de Play) = un nouveau sous-systeme :
	// la mission repart toujours de zero.
	Phase = EPhaseMission::Aucune;
	MissionEnCours = nullptr;
	DureeNettoyage = 0.0f;
	TempsRestantFige = 0.0f;
	RaisonFin = ERaisonFinMission::Aucune;
	Resultat = FResultatMission();
	PoliciersEnRonde.Reset();
}

void UMissionSubsystem::Deinitialize()
{
	// Le monde se ferme : on n'attend plus aucune minuterie.
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}

	Super::Deinitialize();
}

// ---------------------------------------------------------------------------
// Demarrage et chrono
// ---------------------------------------------------------------------------

void UMissionSubsystem::DemarrerMission(UMissionDataAsset* Mission)
{
	if (!Mission)
	{
		UE_LOG(LogMission, Warning, TEXT("DemarrerMission : aucun Data Asset de mission (ConfigMission sans Mission ?), rien ne demarre."));
		return;
	}

	if (Phase != EPhaseMission::Aucune)
	{
		UE_LOG(LogMission, Warning, TEXT("DemarrerMission : une mission a deja demarre dans ce niveau (deux ConfigMission ?), %s ignoree."),
			*Mission->GetName());
		return;
	}

	MissionEnCours = Mission;
	DureeNettoyage = FMath::Max(Mission->DureeNettoyage, 1.0f);
	TempsRestantFige = DureeNettoyage;
	RaisonFin = ERaisonFinMission::Aucune;
	Resultat = FResultatMission();

	const UWorld* Monde = GetWorld();
	HeureDebutNettoyage = Monde ? Monde->GetTimeSeconds() : 0.0;
	HeureFinNettoyage = HeureDebutNettoyage;

	UE_LOG(LogMission, Display, TEXT("Mission demarree : %s (%s), chrono %.0f s, seuil %.1f %%"),
		*Mission->GetName(), *Mission->NomMission.ToString(), DureeNettoyage, Mission->SeuilReussite);

	// Phase d'abord (les widgets relisent tout sur OnPhaseChange), puis le chrono.
	DefinirPhase(EPhaseMission::Nettoyage);
	LancerChrono(DureeNettoyage);
}

void UMissionSubsystem::LancerChrono(float Secondes)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}

	FTimerManager& Minuteries = Monde->GetTimerManager();

	// Fin du chrono : une seule fois, dans Secondes. Meme poignee = la minuterie
	// precedente est remplacee (commande Nettoyeur.Mission.Duree).
	Minuteries.SetTimer(MinuterieChrono, this, &UMissionSubsystem::TerminerNettoyage, Secondes, false);

	// Battement : toutes les secondes (true = se repete), pour l'affichage.
	Minuteries.SetTimer(MinuterieSeconde, this, &UMissionSubsystem::DiffuserChrono, 1.0f, true);

	DiffuserChrono();
}

void UMissionSubsystem::ArreterChrono()
{
	// A appeler AVANT de quitter la phase Nettoyage : GetTempsRestant lit encore la minuterie.
	if (Phase == EPhaseMission::Nettoyage)
	{
		TempsRestantFige = GetTempsRestant();
		if (const UWorld* Monde = GetWorld())
		{
			HeureFinNettoyage = Monde->GetTimeSeconds();
		}
	}

	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieChrono);
		Monde->GetTimerManager().ClearTimer(MinuterieSeconde);
	}
}

void UMissionSubsystem::DiffuserChrono()
{
	OnChronoChange.Broadcast(GetTempsRestant());
}

float UMissionSubsystem::GetTempsRestant() const
{
	if (Phase == EPhaseMission::Nettoyage)
	{
		// GetTimerRemaining rend -1 pour une minuterie inconnue, 0 pendant son appel.
		const UWorld* Monde = GetWorld();
		return Monde ? FMath::Max(Monde->GetTimerManager().GetTimerRemaining(MinuterieChrono), 0.0f) : 0.0f;
	}

	return Phase == EPhaseMission::Aucune ? 0.0f : TempsRestantFige;
}

void UMissionSubsystem::DefinirTempsRestant(float Secondes)
{
	if (Phase != EPhaseMission::Nettoyage)
	{
		UE_LOG(LogMission, Warning, TEXT("DefinirTempsRestant : seulement pendant le Nettoyage (phase actuelle : %s)."),
			*NomEnumMission(Phase));
		return;
	}

	LancerChrono(FMath::Max(Secondes, 1.0f));
	UE_LOG(LogMission, Display, TEXT("Chrono regle a %.0f s."), FMath::Max(Secondes, 1.0f));
}

FText UMissionSubsystem::FormaterTemps(float Secondes)
{
	// 479,4 s -> 480 s -> « 08:00 » : on arrondit au-dessus, comme un compte a rebours
	// qui n'affiche 00:00 qu'a la toute fin. Format fixe, le meme dans toutes les langues.
	const int32 Total = FMath::Max(FMath::CeilToInt(Secondes - MargeArrondiChrono), 0);
	return FText::AsCultureInvariant(FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60));
}

bool UMissionSubsystem::EstPorteParJoueur(const AActor* Objet, const AActor* Joueur)
{
	if (!Objet || !Joueur)
	{
		return false;
	}

	// 1. Attache au joueur : outil range dans la ceinture ou en main. Les outils sont
	//    attaches a la CAMERA du joueur ; IsAttachedTo remonte toute la chaine des
	//    parents (camera -> capsule -> joueur), la ou GetAttachParentActor ne regarde
	//    que le parent direct. Pour les outils, les deux donnent le meme resultat.
	if (Objet->IsAttachedTo(Joueur))
	{
		return true;
	}

	// 2. Tenu par le Physics Handle du joueur (Grab ou Pull) : l'objet n'est PAS
	//    attache (il simule la physique, un ressort le tire), il faut donc demander
	//    a la poignee quel composant elle tient (remarque 1 de la QA T007).
	const UPhysicsHandleComponent* Poignee = Joueur->FindComponentByClass<UPhysicsHandleComponent>();
	const UPrimitiveComponent* Tenu = Poignee ? Poignee->GrabbedComponent.Get() : nullptr;
	const AActor* ActeurTenu = Tenu ? Tenu->GetOwner() : nullptr;
	if (!ActeurTenu)
	{
		return false;
	}

	// 3. T009 : l'objet tenu, ou un objet ATTACHE a l'objet tenu. Ex. : le corps range
	//    dans la housse est attache a la housse ; si le joueur traine la housse, il
	//    porte aussi son contenu (emporte s'il s'echappe, D028). On remonte la chaine
	//    des parents de l'objet (GetAttachParentActor = parent direct, puis le sien...).
	for (const AActor* Courant = Objet; Courant; Courant = Courant->GetAttachParentActor())
	{
		if (Courant == ActeurTenu)
		{
			return true;
		}
	}
	return false;
}

bool UMissionSubsystem::ActionsJoueurPermises(const UObject* ContexteMonde)
{
	const UWorld* Monde = ContexteMonde ? ContexteMonde->GetWorld() : nullptr;
	if (!Monde)
	{
		return false;
	}

	// Sans sous-systeme de mission (monde de l'editeur) : rien ne l'interdit.
	const UMissionSubsystem* Mission = Monde->GetSubsystem<UMissionSubsystem>();
	if (!Mission)
	{
		return true;
	}

	// Pendant la ronde ou sur l'ecran de resultat, plus rien ne change dans la maison.
	// Sans mission (phase Aucune : niveau de test), tout fonctionne.
	const EPhaseMission Phase = Mission->GetPhase();
	return Phase == EPhaseMission::Aucune || Phase == EPhaseMission::Nettoyage;
}

// ---------------------------------------------------------------------------
// Fin de mission
// ---------------------------------------------------------------------------

void UMissionSubsystem::TerminerNettoyage()
{
	if (Phase != EPhaseMission::Nettoyage)
	{
		return;
	}

	UE_LOG(LogMission, Display, TEXT("Fin du chrono : la police arrive."));
	RaisonFin = ERaisonFinMission::RondeTerminee;
	ArreterChrono();
	LancerRonde();
}

void UMissionSubsystem::Echapper()
{
	if (Phase == EPhaseMission::Nettoyage)
	{
		// S'echapper avant la fin : la ronde a lieu quand meme, sans le joueur (D024).
		UE_LOG(LogMission, Display, TEXT("Le joueur s'echappe : la ronde se joue sans lui."));
		RaisonFin = ERaisonFinMission::Echappe;
		ArreterChrono();
		LancerRonde();
		return;
	}

	if (Phase == EPhaseMission::Ronde)
	{
		// T010 : ronde en cours. Le joueur part : le reste de la ronde est simule
		// (ce que les policiers ont deja vu reste vu ; le reste visible est vu).
		// Terminer arretera les policiers.
		UE_LOG(LogMission, Display, TEXT("Le joueur s'echappe pendant la ronde : le reste de la ronde est simule."));
		RaisonFin = ERaisonFinMission::Echappe;
		SimulerRonde();
		TerminerRonde();
	}
}

void UMissionSubsystem::LancerRonde()
{
	DefinirPhase(EPhaseMission::Ronde);

	// T010 : le joueur reste dans la maison (fin du chrono) -> les policiers du niveau
	// partent. S'il s'est deja echappe, personne ne le voit plus : ronde simulee (T007).
	PoliciersEnRonde.Reset();
	if (RaisonFin != ERaisonFinMission::Echappe && GetWorld())
	{
		for (TActorIterator<APolicier> It(GetWorld()); It; ++It)
		{
			if (It->DemarrerRonde())
			{
				PoliciersEnRonde.Emplace(*It);
			}
		}
	}

	if (PoliciersEnRonde.Num() > 0)
	{
		UE_LOG(LogMission, Display, TEXT("Ronde de police : %d policier(s) en route."), PoliciersEnRonde.Num());
		return; // le dernier policier arrive appellera SignalerFinChemin -> TerminerRonde
	}

	// Niveau sans policier (ou joueur echappe) : ronde SIMULEE et immediate (T007).
	SimulerRonde();
	TerminerRonde();
}

void UMissionSubsystem::SignalerFinChemin(APolicier* Policier)
{
	if (Phase != EPhaseMission::Ronde)
	{
		return;
	}

	// On retire ce policier, et ceux qui n'existent plus.
	PoliciersEnRonde.RemoveAll([Policier](const TWeakObjectPtr<APolicier>& Element)
	{
		return !Element.IsValid() || Element.Get() == Policier;
	});

	if (PoliciersEnRonde.Num() == 0)
	{
		UE_LOG(LogMission, Display, TEXT("Tous les policiers ont fini leur chemin."));
		TerminerRonde();
	}
}

int32 UMissionSubsystem::GetNombrePoliciersEnRonde() const
{
	int32 Nombre = 0;
	for (const TWeakObjectPtr<APolicier>& Policier : PoliciersEnRonde)
	{
		Nombre += Policier.IsValid() ? 1 : 0;
	}
	return Nombre;
}

void UMissionSubsystem::ArreterPoliciers()
{
	for (const TWeakObjectPtr<APolicier>& Policier : PoliciersEnRonde)
	{
		if (APolicier* Actif = Policier.Get())
		{
			Actif->ArreterRonde();
		}
	}
	PoliciersEnRonde.Reset();
}

void UMissionSubsystem::SimulerRonde()
{
	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (!Registre)
	{
		return;
	}

	// Le joueur qui s'echappe EMPORTE ce qu'il porte sur lui (outils de la ceinture,
	// objet en main) : ces preuves ne sont pas dans la maison pendant la ronde (D026).
	const APlayerController* Controleur = GetWorld()->GetFirstPlayerController();
	const AActor* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
	const bool bJoueurParti = (RaisonFin == ERaisonFinMission::Echappe);

	int32 NombreVues = 0;
	for (UEvidenceComponent* Preuve : Registre->GetPreuves())
	{
		if (!Preuve)
		{
			continue;
		}

		// Preuve portee par le joueur (outil range ou en main, T008 : objet tenu en
		// Grab / Pull aussi) : partie avec lui. Regle unique : EstPorteParJoueur.
		if (bJoueurParti && EstPorteParJoueur(Preuve->GetOwner(), Joueur))
		{
			continue;
		}

		// La regle « visible par la police » est dans la preuve (une seule source,
		// reutilisee par T010) : Active, visibilite Directe, pas deja vue.
		if (Preuve->MarquerVueParPolice())
		{
			++NombreVues;
		}
	}

	UE_LOG(LogMission, Display, TEXT("Ronde simulee : %d preuve(s) vue(s) par la police."), NombreVues);
}

void UMissionSubsystem::TerminerRonde()
{
	if (Phase != EPhaseMission::Ronde)
	{
		return;
	}

	// Raison choisie avant la ronde (Echappe) ; sinon la ronde est allee au bout.
	Terminer(RaisonFin == ERaisonFinMission::Aucune ? ERaisonFinMission::RondeTerminee : RaisonFin);
}

void UMissionSubsystem::SignalerArrestation()
{
	if (Phase != EPhaseMission::Nettoyage && Phase != EPhaseMission::Ronde)
	{
		return;
	}

	UE_LOG(LogMission, Display, TEXT("Le joueur est arrete par la police."));
	Terminer(ERaisonFinMission::Arrete);
}

void UMissionSubsystem::Terminer(ERaisonFinMission Raison)
{
	if (Phase == EPhaseMission::Aucune || Phase == EPhaseMission::Resultat)
	{
		return;
	}

	// Arrestation pendant le Nettoyage : le chrono tourne encore.
	ArreterChrono();

	// T010 : plus personne ne marche ni ne regarde (fin du chemin, arrestation, fuite).
	ArreterPoliciers();

	CalculerResultat(Raison);
	DefinirPhase(EPhaseMission::Resultat);
	LoguerEtat();

	// Diffuse en dernier : les abonnes (ecran de resultat) lisent un bilan complet.
	OnMissionTerminee.Broadcast(Resultat);
}

void UMissionSubsystem::CalculerResultat(ERaisonFinMission Raison)
{
	Resultat = FResultatMission();
	Resultat.Raison = Raison;
	Resultat.SeuilReussite = MissionEnCours ? MissionEnCours->SeuilReussite : 0.0f;
	Resultat.TempsUtilise = static_cast<float>(FMath::Max(HeureFinNettoyage - HeureDebutNettoyage, 0.0));

	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (Registre)
	{
		Resultat.ScoreFinal = Registre->GetScoreVuParPolice();

		// T008 : meme regle que SimulerRonde pour savoir ce que le joueur emporte
		// (seulement s'il s'est echappe ; s'il reste ou est arrete, rien n'est emporte).
		const APlayerController* Controleur = GetWorld()->GetFirstPlayerController();
		const AActor* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
		const bool bJoueurParti = (Raison == ERaisonFinMission::Echappe);

		/*
		 * Chaque preuve tombe dans UNE seule de ces cases (T008) :
		 *   Vue        : vue par la police (Active, Directe, laissee dans la maison) ;
		 *   Evacuee    : jetee ou posee dehors (emplacement HorsZone) ;
		 *   Emportee   : Active, sur le joueur quand il s'echappe ;
		 *   Restante   : Active, laissee dans la maison, pas vue (ex. « UV seulement ») ;
		 *   Neutralisee: nettoyee.
		 * (Masquee / Invalide : aucune case, comme en T007.)
		 * Traitees = Neutralisees + Evacuees.
		 */
		for (const UEvidenceComponent* Preuve : Registre->GetPreuves())
		{
			if (!Preuve)
			{
				continue;
			}

			// Evacuee (T008) : sortie de la maison, traitee meme si elle est encore Active.
			const bool bEvacuee = Preuve->EstEvacuee();
			const bool bActive = Preuve->Etat == EEvidenceState::Active;
			const bool bEmportee = bJoueurParti && bActive && !bEvacuee && !Preuve->bVueParPolice
				&& EstPorteParJoueur(Preuve->GetOwner(), Joueur);

			if (Preuve->bVueParPolice)
			{
				++Resultat.NombrePreuvesVues;
			}
			else if (bEvacuee)
			{
				++Resultat.NombrePreuvesEvacuees;
			}
			else if (bEmportee)
			{
				++Resultat.NombrePreuvesEmportees;
			}
			else if (bActive)
			{
				// Active, dans la maison, pas vue : « UV seulement », ou ronde interrompue (arrestation).
				++Resultat.NombrePreuvesRestantes;
			}

			if (Preuve->Etat == EEvidenceState::Neutralisee || bEvacuee)
			{
				++Resultat.NombrePreuvesTraitees;
			}

			if (Preuve->bCreeParJoueur)
			{
				++Resultat.NombreTracesJoueur;
			}
		}
	}

	// D025 : succes = score des preuves vues <= seuil ET pas d'arrestation.
	// La petite marge evite qu'un 25,000001 % (calcul en float) rate un seuil de 25 %.
	Resultat.bSucces = Raison != ERaisonFinMission::Arrete
		&& Resultat.ScoreFinal <= Resultat.SeuilReussite + UE_KINDA_SMALL_NUMBER;
}

void UMissionSubsystem::DefinirPhase(EPhaseMission NouvellePhase)
{
	if (NouvellePhase == Phase)
	{
		return;
	}

	Phase = NouvellePhase;
	UE_LOG(LogMission, Display, TEXT("Phase de mission : %s"), *NomEnumMission(Phase));
	OnPhaseChange.Broadcast(Phase);
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

void UMissionSubsystem::LoguerEtat() const
{
	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;

	UE_LOG(LogMission, Display, TEXT("Mission : %s | Phase = %s | Chrono = %s (%.1f s restantes sur %.0f) | Seuil = %.1f %%"),
		MissionEnCours ? *MissionEnCours->GetName() : TEXT("aucune"),
		*NomEnumMission(Phase),
		*FormaterTemps(GetTempsRestant()).ToString(),
		GetTempsRestant(),
		DureeNettoyage,
		MissionEnCours ? MissionEnCours->SeuilReussite : 0.0f);

	if (Registre)
	{
		UE_LOG(LogMission, Display, TEXT("  Score de detection (risque, toutes les preuves actives) = %.1f %% | Score vu par la police = %.1f %% | Total = %.2f"),
			Registre->GetScoreDetection(), Registre->GetScoreVuParPolice(), Registre->GetTotalMaximal());
	}

	if (Phase == EPhaseMission::Resultat)
	{
		UE_LOG(LogMission, Display,
			TEXT("  Resultat : %s | Raison = %s | Score final = %.1f %% (seuil %.1f %%) | Vues = %d | Restantes = %d | Emportees = %d | Evacuees = %d | Traitees = %d | Traces du joueur = %d | Temps utilise = %.1f s"),
			Resultat.bSucces ? TEXT("SUCCES") : TEXT("ECHEC"),
			*NomEnumMission(Resultat.Raison),
			Resultat.ScoreFinal,
			Resultat.SeuilReussite,
			Resultat.NombrePreuvesVues,
			Resultat.NombrePreuvesRestantes,
			Resultat.NombrePreuvesEmportees,
			Resultat.NombrePreuvesEvacuees,
			Resultat.NombrePreuvesTraitees,
			Resultat.NombreTracesJoueur,
			Resultat.TempsUtilise);
	}
}

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/**
	 * Sous-systeme de mission du monde de jeu (meme recherche que les commandes des
	 * preuves : si la commande vient du monde de l'editeur, on prend le monde PIE / Game).
	 */
	UMissionSubsystem* TrouverMissionDuJeu(UWorld* MondeDonne)
	{
		if (MondeDonne && MondeDonne->IsGameWorld())
		{
			if (UMissionSubsystem* Mission = MondeDonne->GetSubsystem<UMissionSubsystem>())
			{
				return Mission;
			}
		}

		if (GEngine)
		{
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* Monde = Contexte.World();
				if (Monde && Monde->IsGameWorld())
				{
					if (UMissionSubsystem* Mission = Monde->GetSubsystem<UMissionSubsystem>())
					{
						return Mission;
					}
				}
			}
		}

		UE_LOG(LogMission, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	void ExecuterMissionEtat(const TArray<FString>& Args, UWorld* Monde)
	{
		if (const UMissionSubsystem* Mission = TrouverMissionDuJeu(Monde))
		{
			Mission->LoguerEtat();
		}
	}

	void ExecuterMissionFinChrono(const TArray<FString>& Args, UWorld* Monde)
	{
		if (UMissionSubsystem* Mission = TrouverMissionDuJeu(Monde))
		{
			if (Mission->GetPhase() != EPhaseMission::Nettoyage)
			{
				UE_LOG(LogMission, Warning, TEXT("Nettoyeur.Mission.FinChrono : pas de Nettoyage en cours."));
				return;
			}
			Mission->TerminerNettoyage();
		}
	}

	void ExecuterMissionEchapper(const TArray<FString>& Args, UWorld* Monde)
	{
		if (UMissionSubsystem* Mission = TrouverMissionDuJeu(Monde))
		{
			Mission->Echapper();
		}
	}

	void ExecuterMissionArreter(const TArray<FString>& Args, UWorld* Monde)
	{
		if (UMissionSubsystem* Mission = TrouverMissionDuJeu(Monde))
		{
			Mission->SignalerArrestation();
		}
	}

	void ExecuterMissionDuree(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 1 || !Args[0].IsNumeric())
		{
			UE_LOG(LogMission, Warning, TEXT("Usage : Nettoyeur.Mission.Duree <secondes>"));
			return;
		}

		if (UMissionSubsystem* Mission = TrouverMissionDuJeu(Monde))
		{
			Mission->DefinirTempsRestant(FCString::Atof(*Args[0]));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionEtat(
		TEXT("Nettoyeur.Mission.Etat"),
		TEXT("Ecrit la phase, le chrono, les scores (risque et vu par la police) et le bilan dans l'Output Log (LogMission)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionEtat));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionFinChrono(
		TEXT("Nettoyeur.Mission.FinChrono"),
		TEXT("Test : termine tout de suite le chrono (ronde simulee puis resultat)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionFinChrono));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionEchapper(
		TEXT("Nettoyeur.Mission.Echapper"),
		TEXT("Test : comme le bouton S'echapper (ronde sans le joueur puis resultat)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionEchapper));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionArreter(
		TEXT("Nettoyeur.Mission.Arreter"),
		TEXT("Test : le joueur est arrete (echec, quel que soit le score)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionArreter));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionDuree(
		TEXT("Nettoyeur.Mission.Duree"),
		TEXT("Test : regle le temps restant du chrono. Nettoyeur.Mission.Duree <secondes>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionDuree));
}

#endif // !UE_BUILD_SHIPPING
