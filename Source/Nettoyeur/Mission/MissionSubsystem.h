#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionTypes.h"
#include "MissionSubsystem.generated.h"

class AActor;
class UMissionDataAsset;

/** Categorie de log de la mission (filtre « LogMission » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogMission, Log, All);

/** Diffuse a chaque changement de phase (demarrage, ronde, resultat). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPhaseMissionChange, EPhaseMission, NouvellePhase);

/** Diffuse une fois, quand la mission est terminee, avec son bilan. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMissionTerminee, const FResultatMission&, Resultat);

/** Diffuse une fois par seconde pendant le Nettoyage (et a chaque changement du chrono). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChronoMissionChange, float, TempsRestant);

/**
 * Deroulement de la mission (T007, D025) : phases Nettoyage (chrono) -> Ronde
 * -> Resultat, et calcul du bilan. Un exemplaire par monde de jeu, comme le
 * registre des preuves. Ne fait rien tant que DemarrerMission n'est pas appelee :
 * c'est AConfigMission, pose dans le niveau de mission, qui l'appelle a son
 * BeginPlay. Le menu principal (sans AConfigMission) reste donc en phase Aucune.
 *
 * Chemin de fin :
 *   fin du chrono (TerminerNettoyage) ou Echapper()
 *     -> phase Ronde -> LancerRonde() -> [T007 : SimulerRonde() + TerminerRonde()]
 *     -> phase Resultat + OnMissionTerminee
 *   SignalerArrestation() -> phase Resultat directement (echec).
 */
UCLASS()
class NETTOYEUR_API UMissionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Diffuse a chaque changement de phase. */
	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnPhaseMissionChange OnPhaseChange;

	/** Diffuse une seule fois, a la fin, avec le bilan (l'ecran de resultat l'ecoute). */
	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionTerminee OnMissionTerminee;

	/** Diffuse chaque seconde du chrono (HUD, tableau) : evite un Tick dans les widgets. */
	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnChronoMissionChange OnChronoChange;

	/**
	 * Demarre la mission decrite par Mission : phase Nettoyage, chrono de
	 * Mission->DureeNettoyage. Appelee par AConfigMission::BeginPlay. Refusee
	 * (Warning) sans Data Asset ou si une mission a deja demarre dans ce monde.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void DemarrerMission(UMissionDataAsset* Mission);

	/** Phase actuelle. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	EPhaseMission GetPhase() const { return Phase; }

	/** Data Asset de la mission en cours (nullptr en phase Aucune). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	UMissionDataAsset* GetMission() const { return MissionEnCours; }

	/**
	 * Secondes restantes au chrono. Pendant le Nettoyage : temps restant de la
	 * minuterie. Apres : valeur figee a la fin du Nettoyage. Phase Aucune : 0.
	 */
	UFUNCTION(BlueprintPure, Category = "Mission")
	float GetTempsRestant() const;

	/** Duree totale du Nettoyage de cette mission (s), 0 en phase Aucune. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	float GetDureeNettoyage() const { return DureeNettoyage; }

	/** Bilan de la mission (rempli en phase Resultat seulement). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	FResultatMission GetResultat() const { return Resultat; }

	/**
	 * Fin du chrono : passe a la Ronde (raison RondeTerminee). Appelee par la
	 * minuterie ; aussi par la commande Nettoyeur.Mission.FinChrono.
	 * Sans effet hors phase Nettoyage.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void TerminerNettoyage();

	/**
	 * Bouton « S'echapper » : pendant le Nettoyage, coupe le chrono et passe par
	 * la ronde SANS le joueur (raison Echappe). Pendant la Ronde : la ronde est
	 * terminee sans le joueur. Sans effet en phase Aucune ou Resultat.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void Echapper();

	/**
	 * Fin de la ronde de police : calcule le bilan et passe en Resultat.
	 * Point d'accroche de T010 : la vraie ronde l'appellera quand les policiers
	 * auront fini leur chemin. Sans effet hors phase Ronde.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void TerminerRonde();

	/**
	 * Le joueur est vu par la police : fin immediate, ECHEC quel que soit le score
	 * (raison Arrete). T010 l'appellera ; en T007, commande Nettoyeur.Mission.Arreter.
	 * Sans effet en phase Aucune ou Resultat.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void SignalerArrestation();

	/**
	 * Remplace le temps restant du chrono par Secondes (>= 1), pendant le Nettoyage
	 * seulement. Sert aux tests (commande Nettoyeur.Mission.Duree).
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission|Debug")
	void DefinirTempsRestant(float Secondes);

	/** Ecrit la phase, le chrono, les scores et le bilan dans l'Output Log (commande Nettoyeur.Mission.Etat). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Mission|Debug")
	void LoguerEtat() const;

	/** Temps en « mm:ss » (ex. 07:59), arrondi a la seconde superieure ; jamais negatif. */
	UFUNCTION(BlueprintPure, Category = "Mission")
	static FText FormaterTemps(float Secondes);

	/**
	 * T008 : regle unique « le joueur porte-t-il cet objet ? », lue par la ronde,
	 * le bilan (preuves emportees) et la zone Dehors (un objet porte n'est pas evacue).
	 * Vrai si Objet est ATTACHE a Joueur (outil range ou en main, meme attache a sa
	 * camera) ou TENU par son Physics Handle (Grab / Pull). Faux si l'un est nul.
	 */
	UFUNCTION(BlueprintPure, Category = "Mission")
	static bool EstPorteParJoueur(const AActor* Objet, const AActor* Joueur);

	/**
	 * T009 : regle unique « le joueur peut-il encore changer la maison ? » (evacuer,
	 * ranger dans la housse, saigner...). Vrai en phase Aucune (niveau de test sans
	 * mission) ou Nettoyage ; faux pendant la Ronde et sur l'ecran de Resultat.
	 * ContexteMonde : n'importe quel objet du monde (acteur, composant). Faux sans monde.
	 */
	static bool ActionsJoueurPermises(const UObject* ContexteMonde);

protected:
	/** Seulement en jeu (Game) et en Play In Editor (PIE), comme le registre des preuves. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Phase actuelle. */
	EPhaseMission Phase = EPhaseMission::Aucune;

	/** Mission en cours (donnee de AConfigMission). */
	UPROPERTY(Transient)
	TObjectPtr<UMissionDataAsset> MissionEnCours;

	/** Duree du Nettoyage lue au demarrage (s). */
	float DureeNettoyage = 0.0f;

	/** Temps restant fige a la fin du Nettoyage (lu par GetTempsRestant apres). */
	float TempsRestantFige = 0.0f;

	/**
	 * Heures de jeu (UWorld::GetTimeSeconds, qui s'arrete pendant la pause) du debut
	 * et de la fin du Nettoyage : TempsUtilise = Fin - Debut, juste meme si la
	 * commande Nettoyeur.Mission.Duree a change le chrono en cours de route.
	 */
	double HeureDebutNettoyage = 0.0;
	double HeureFinNettoyage = 0.0;

	/** Raison retenue pour la fin, choisie avant la ronde (RondeTerminee ou Echappe). */
	ERaisonFinMission RaisonFin = ERaisonFinMission::Aucune;

	/** Bilan, rempli par Terminer. */
	FResultatMission Resultat;

	/** Minuterie de fin du chrono (appelle TerminerNettoyage). */
	FTimerHandle MinuterieChrono;

	/** Minuterie qui se repete chaque seconde : diffuse OnChronoChange. */
	FTimerHandle MinuterieSeconde;

	/** Change la phase et diffuse OnPhaseChange (rien si c'est deja la meme). */
	void DefinirPhase(EPhaseMission NouvellePhase);

	/** (Re)lance les deux minuteries pour Secondes restantes. */
	void LancerChrono(float Secondes);

	/** Fige le temps restant et coupe les deux minuteries. */
	void ArreterChrono();

	/** Appelee chaque seconde par MinuterieSeconde. */
	void DiffuserChrono();

	/**
	 * Passe en phase Ronde puis joue la ronde. T007 : ronde simulee et immediate
	 * (SimulerRonde puis TerminerRonde). T010 remplacera le contenu de cette
	 * fonction par le depart des policiers, qui appelleront TerminerRonde.
	 */
	void LancerRonde();

	/**
	 * Ronde simulee (D025) : toute preuve que la police PEUT voir
	 * (UEvidenceComponent::PeutEtreVueParPolice : Active, visibilite Directe, pas
	 * evacuee) est marquee vue. Sert aussi quand le joueur s'echappe : la ronde se
	 * joue sans lui, et sans ce qu'il porte (EstPorteParJoueur, D026).
	 */
	void SimulerRonde();

	/** Calcule le bilan, passe en Resultat et diffuse OnMissionTerminee. */
	void Terminer(ERaisonFinMission Raison);

	/** Remplit Resultat a partir du registre des preuves. */
	void CalculerResultat(ERaisonFinMission Raison);
};
