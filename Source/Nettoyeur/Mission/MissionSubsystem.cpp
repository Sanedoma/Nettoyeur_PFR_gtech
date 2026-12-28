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
#include "Nettoyeur/PersonnageNettoyeur.h"
#include "Nettoyeur/Police/Policier.h"
#include "Nettoyeur/PreuveNettoyable.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "TimerManager.h"
#include "ZoneDehors.h"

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
	bJoueurEchappe = false;
	PreuvesEmportees.Reset();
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

	UE_LOG(LogMission, Display, TEXT("Mission demarree : %s (%s), chrono %.0f s, seuil de suspicion %.2f point(s)"),
		*Mission->GetName(), *Mission->NomMission.ToString(), DureeNettoyage, Mission->SeuilSuspicion);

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
		// D039 : LancerRonde fait quitter la maison au joueur s'il y a des policiers.
		UE_LOG(LogMission, Display, TEXT("Le joueur s'echappe : la ronde se joue sans lui."));
		RaisonFin = ERaisonFinMission::Echappe;
		ArreterChrono();
		LancerRonde();
		return;
	}

	if (Phase == EPhaseMission::Ronde)
	{
		if (bJoueurEchappe)
		{
			UE_LOG(LogMission, Display, TEXT("S'echapper : le joueur est deja parti."));
			return;
		}

		RaisonFin = ERaisonFinMission::Echappe;

		// D039 : ronde en cours. Le joueur part ; les policiers continuent leur chemin
		// sans lui, et la vue passe sur l'un d'eux. Ce qu'ils ont deja vu reste vu.
		if (GetNombrePoliciersEnRonde() > 0)
		{
			UE_LOG(LogMission, Display, TEXT("Le joueur s'echappe pendant la ronde : les policiers continuent sans lui."));
			FaireQuitterMaison();
			return;
		}

		// Filet de securite (plus aucun policier en route, ne devrait pas arriver) :
		// comme avant D039, la ronde est simulee et se termine tout de suite.
		UE_LOG(LogMission, Display, TEXT("Le joueur s'echappe pendant la ronde, aucun policier en route : ronde simulee."));
		SimulerRonde();
		TerminerRonde();
	}
}

bool UMissionSubsystem::EstPreuveEmportee(const UEvidenceComponent* Preuve) const
{
	// Comparaison d'un pointeur faible et d'un pointeur brut : meme objet (et encore vivant).
	return Preuve && bJoueurEchappe && PreuvesEmportees.Contains(Preuve);
}

void UMissionSubsystem::LancerRonde()
{
	DefinirPhase(EPhaseMission::Ronde);

	// T010 : les policiers du niveau partent. D039 : meme si le joueur s'est echappe ;
	// il quitte alors la maison et regarde la ronde derriere un policier.
	PoliciersEnRonde.Reset();
	if (GetWorld())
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
		if (RaisonFin == ERaisonFinMission::Echappe)
		{
			FaireQuitterMaison();
		}
		SignalerRestesDehors(); // apres le depart du joueur : ce qu'il emporte n'est plus la
		return; // le dernier policier arrive appellera SignalerFinChemin -> TerminerRonde
	}

	// Niveau sans policier : ronde SIMULEE et immediate (T007), joueur echappe ou non.
	SignalerRestesDehors();
	SimulerRonde();
	TerminerRonde();
}

void UMissionSubsystem::FaireQuitterMaison()
{
	UWorld* Monde = GetWorld();
	APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	APawn* Joueur = Controleur ? Controleur->GetPawn() : nullptr;

	bJoueurEchappe = true;
	PreuvesEmportees.Reset();

	// La vue passe derriere le premier policier en route, avec un fondu (pas de
	// changement de policier ensuite). Meme sans personnage, le controleur suit la ronde.
	for (const TWeakObjectPtr<APolicier>& Policier : PoliciersEnRonde)
	{
		if (APolicier* Suivi = Policier.Get())
		{
			Suivi->SuivreAvecCamera(Controleur);
			break;
		}
	}

	if (!Joueur)
	{
		UE_LOG(LogMission, Display, TEXT("Le joueur quitte la maison : aucun personnage controle."));
		return;
	}

	// 1. Ce que le joueur porte (D026, D028), AVANT de lacher l'objet tenu :
	//    - les acteurs attaches a lui (outils de la ceinture et en main, attaches a sa
	//      camera), et ceux attaches a eux ;
	//    - l'objet tenu par le Physics Handle (Grab / Pull) et ce qui lui est attache
	//      (contenu de la housse).
	//    Meme regle que EstPorteParJoueur, mais sous forme de liste.
	TArray<AActor*> ActeursEmportes;
	Joueur->GetAttachedActors(ActeursEmportes, true, true);

	const UPhysicsHandleComponent* Poignee = Joueur->FindComponentByClass<UPhysicsHandleComponent>();
	const UPrimitiveComponent* Tenu = Poignee ? Poignee->GrabbedComponent.Get() : nullptr;
	if (AActor* ActeurTenu = Tenu ? Tenu->GetOwner() : nullptr)
	{
		ActeursEmportes.AddUnique(ActeurTenu);
		TArray<AActor*> AttachesAuTenu;
		ActeurTenu->GetAttachedActors(AttachesAuTenu, true, true);
		for (AActor* Attache : AttachesAuTenu)
		{
			ActeursEmportes.AddUnique(Attache);
		}
	}

	// 2. Les preuves de ces acteurs : liste figee (le bilan et la police la liront).
	for (const AActor* Acteur : ActeursEmportes)
	{
		if (!Acteur)
		{
			continue;
		}
		TInlineComponentArray<UEvidenceComponent*> Preuves(Acteur);
		for (const UEvidenceComponent* Preuve : Preuves)
		{
			PreuvesEmportees.AddUnique(Preuve);
		}
	}

	// 3. Le personnage quitte la maison : il lache l'objet tenu, devient invisible,
	//    sans collision, immobile, et ses touches ne font plus rien.
	if (APersonnageNettoyeur* Personnage = Cast<APersonnageNettoyeur>(Joueur))
	{
		Personnage->QuitterMaison();
	}
	else
	{
		// Autre pion (niveau de test) : le minimum.
		Joueur->DisableInput(Controleur);
		Joueur->SetActorEnableCollision(false);
		Joueur->SetActorHiddenInGame(true);
	}

	// 4. Ce qu'il emporte disparait de la maison avec lui : cache, sans collision (ni
	//    rayon, ni zone Dehors, ni housse ne le touchent) et sans physique (sinon, sans
	//    collision, il tomberait sous le sol jusqu'a etre detruit et sortirait du bilan).
	for (AActor* Acteur : ActeursEmportes)
	{
		if (!IsValid(Acteur))
		{
			continue;
		}
		if (UPrimitiveComponent* Racine = Cast<UPrimitiveComponent>(Acteur->GetRootComponent()))
		{
			Racine->SetSimulatePhysics(false);
		}
		Acteur->SetActorEnableCollision(false);
		Acteur->SetActorHiddenInGame(true);
	}

	UE_LOG(LogMission, Display, TEXT("Le joueur quitte la maison : %d objet(s) emporte(s), dont %d preuve(s)."),
		ActeursEmportes.Num(), PreuvesEmportees.Num());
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

void UMissionSubsystem::SignalerRestesDehors()
{
	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (!Registre)
	{
		return;
	}

	const APlayerController* Controleur = GetWorld()->GetFirstPlayerController();
	const AActor* Joueur = Controleur ? Controleur->GetPawn() : nullptr;
	for (UEvidenceComponent* Preuve : Registre->GetPreuves())
	{
		// Acteur a regarder : la preuve, ou le contenant ouvert ou elle est rangee.
		const AActor* Cible = Preuve && Preuve->PeutEtreVueParPolice() ? Preuve->GetActeurVisible() : nullptr;
		if (!Cible || EstPreuveEmportee(Preuve) || EstPorteParJoueur(Preuve->GetOwner(), Joueur))
		{
			continue;
		}

		for (TActorIterator<AZoneDehors> It(GetWorld()); It; ++It)
		{
			if (It->ContientActeur(Cible) && Preuve->MarquerVueParPolice())
			{
				UE_LOG(LogMission, Display, TEXT("Restes dehors : la police trouve %s (%s) dans %s, gravite %.2f."),
					*Preuve->GetOwner()->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(),
					*It->GetActorNameOrLabel(), Preuve->Gravite);
				break;
			}
		}
	}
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

	// D039 : le joueur n'est plus dans la maison, personne ne peut l'arreter.
	if (bJoueurEchappe)
	{
		UE_LOG(LogMission, Display, TEXT("Arrestation ignoree : le joueur s'est echappe."));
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

namespace
{
	/**
	 * T015 : ligne du bilan ou compter cette trace du joueur, nullptr si aucune (outil
	 * souille). Pas et empreintes sont de la meme famille (Empreinte) ; ce qui les
	 * distingue est leur visibilite : un pas se voit a l'oeil nu, une empreinte sous UV.
	 */
	FBilanTraces* TrouverBilanTraces(FResultatMission& Resultat, const UEvidenceComponent& Preuve)
	{
		if (!Cast<APreuveNettoyable>(Preuve.GetOwner()))
		{
			return nullptr;
		}
		if (Preuve.Type == EEvidenceType::Sang)
		{
			return &Resultat.TracesSang;
		}
		if (Preuve.Type == EEvidenceType::Empreinte)
		{
			return Preuve.Visibilite == EEvidenceVisibilite::UVSeulement ? &Resultat.TracesEmpreintes : &Resultat.TracesPas;
		}
		return nullptr;
	}
}

void UMissionSubsystem::CalculerResultat(ERaisonFinMission Raison)
{
	Resultat = FResultatMission();
	Resultat.Raison = Raison;
	Resultat.SeuilSuspicion = MissionEnCours ? MissionEnCours->SeuilSuspicion : 0.0f;
	Resultat.TempsUtilise = static_cast<float>(FMath::Max(HeureFinNettoyage - HeureDebutNettoyage, 0.0));

	const UEvidenceSubsystem* Registre = GetWorld() ? GetWorld()->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (Registre)
	{
		Resultat.Suspicion = Registre->GetSuspicion();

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
			// D039 : ou dans la liste figee quand il a quitte la maison (l'objet tenu a
			// ete lache a ce moment : EstPorteParJoueur ne le dirait plus).
			const bool bEmportee = bJoueurParti && bActive && !bEvacuee && !Preuve->bVueParPolice
				&& (EstPorteParJoueur(Preuve->GetOwner(), Joueur) || EstPreuveEmportee(Preuve));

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

				// T015 : detail de ce qui est encore dans la maison.
				FBilanTraces* Bilan = TrouverBilanTraces(Resultat, *Preuve);
				if (Bilan && bActive && !bEvacuee && !bEmportee)
				{
					++Bilan->Restantes;
					Bilan->Vues += Preuve->bVueParPolice ? 1 : 0;
				}
			}
		}
	}

	// D043 : succes = suspicion (points des preuves vues) <= seuil ET pas d'arrestation.
	// La petite marge evite qu'un 13,000001 (calcul en float) rate un seuil de 13.
	Resultat.bSucces = Raison != ERaisonFinMission::Arrete
		&& Resultat.Suspicion <= Resultat.SeuilSuspicion + UE_KINDA_SMALL_NUMBER;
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

	UE_LOG(LogMission, Display, TEXT("Mission : %s | Phase = %s | Chrono = %s (%.1f s restantes sur %.0f) | Seuil de suspicion = %.2f point(s)"),
		MissionEnCours ? *MissionEnCours->GetName() : TEXT("aucune"),
		*NomEnumMission(Phase),
		*FormaterTemps(GetTempsRestant()).ToString(),
		GetTempsRestant(),
		DureeNettoyage,
		MissionEnCours ? MissionEnCours->SeuilSuspicion : 0.0f);

	if (Registre)
	{
		UE_LOG(LogMission, Display, TEXT("  Score de detection (risque, toutes les preuves actives) = %.1f %% | Gravite totale = %.2f | Suspicion de la police = %.2f point(s)"),
			Registre->GetScoreDetection(), Registre->GetTotalMaximal(), Registre->GetSuspicion());
	}

	if (bJoueurEchappe)
	{
		UE_LOG(LogMission, Display, TEXT("  Joueur echappe (D039) : oui | Preuves emportees en partant = %d"), PreuvesEmportees.Num());
	}

	if (Phase == EPhaseMission::Resultat)
	{
		UE_LOG(LogMission, Display,
			TEXT("  Resultat : %s | Raison = %s | Suspicion = %.2f point(s) (seuil %.2f) | Vues = %d | Restantes = %d | Emportees = %d | Evacuees = %d | Traitees = %d | Traces du joueur = %d | Temps utilise = %.1f s"),
			Resultat.bSucces ? TEXT("SUCCES") : TEXT("ECHEC"),
			*NomEnumMission(Resultat.Raison),
			Resultat.Suspicion,
			Resultat.SeuilSuspicion,
			Resultat.NombrePreuvesVues,
			Resultat.NombrePreuvesRestantes,
			Resultat.NombrePreuvesEmportees,
			Resultat.NombrePreuvesEvacuees,
			Resultat.NombrePreuvesTraitees,
			Resultat.NombreTracesJoueur,
			Resultat.TempsUtilise);
		UE_LOG(LogMission, Display, TEXT("  Traces du joueur restantes (vues) : pas %d (%d) | empreintes %d (%d) | sang repandu %d (%d)"),
			Resultat.TracesPas.Restantes, Resultat.TracesPas.Vues,
			Resultat.TracesEmpreintes.Restantes, Resultat.TracesEmpreintes.Vues,
			Resultat.TracesSang.Restantes, Resultat.TracesSang.Vues);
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
		TEXT("Ecrit la phase, le chrono, le score de detection (%), la suspicion de la police (points) et le bilan dans l'Output Log (LogMission)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionEtat));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionFinChrono(
		TEXT("Nettoyeur.Mission.FinChrono"),
		TEXT("Test : termine tout de suite le chrono (ronde simulee puis resultat)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterMissionFinChrono));

	FAutoConsoleCommandWithWorldAndArgs CommandeMissionEchapper(
		TEXT("Nettoyeur.Mission.Echapper"),
		TEXT("Test : comme le bouton S'echapper (pendant le nettoyage ou la ronde). Avec des policiers : vraie ronde vue en 3e personne ; sans : ronde simulee."),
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
