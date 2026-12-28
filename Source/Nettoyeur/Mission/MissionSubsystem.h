#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "MissionTypes.h"
#include "MissionSubsystem.generated.h"

class AActor;
class APolicier;
class UEvidenceComponent;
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
 *     -> phase Ronde -> LancerRonde()
 *          T010 : policiers dans le niveau -> ils marchent ; le dernier qui finit son
 *                 chemin appelle SignalerFinChemin -> TerminerRonde()
 *          D039 : joueur echappe + policiers -> le joueur quitte la maison
 *                 (FaireQuitterMaison), la vraie ronde se joue, vue en 3e personne
 *          sans policier : SimulerRonde() + TerminerRonde() (T007)
 *     -> phase Resultat + OnMissionTerminee
 *   SignalerArrestation() (un policier voit le joueur) -> phase Resultat directement (echec).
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
	 * Bouton « S'echapper » (raison Echappe). D039 : s'il y a des policiers, le joueur
	 * quitte la maison (cache, sans collision, sans entrees, ce qu'il porte est emporte)
	 * et la vraie ronde se joue jusqu'au bout, vue en troisieme personne derriere le
	 * premier policier. Pendant le Nettoyage : coupe le chrono et lance la ronde. Pendant
	 * la Ronde : les policiers continuent. Sans policier : ronde simulee (T007).
	 * Sans effet en phase Aucune ou Resultat, ou si le joueur est deja parti.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void Echapper();

	/** D039 : vrai quand le joueur s'est echappe pendant une vraie ronde (il n'est plus dans la maison). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	bool EstJoueurEchappe() const { return bJoueurEchappe; }

	/**
	 * D039 : vrai si Preuve faisait partie de ce que le joueur portait quand il a quitte
	 * la maison (liste figee a ce moment). La police l'ignore, le bilan la compte
	 * « emportee ». Faux si Preuve est nulle ou si le joueur n'est pas parti.
	 */
	bool EstPreuveEmportee(const UEvidenceComponent* Preuve) const;

	/**
	 * Fin de la ronde de police : calcule le bilan et passe en Resultat.
	 * T010 : appelee quand le dernier policier a fini son chemin (SignalerFinChemin).
	 * Sans effet hors phase Ronde.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void TerminerRonde();

	/**
	 * T010 : un policier a fini son chemin. Quand plus aucun policier n'est en route,
	 * la ronde se termine (TerminerRonde). Sans effet hors phase Ronde.
	 */
	void SignalerFinChemin(APolicier* Policier);

	/** T010 : nombre de policiers encore en route (0 hors ronde, ou ronde simulee). */
	UFUNCTION(BlueprintPure, Category = "Mission")
	int32 GetNombrePoliciersEnRonde() const;

	/**
	 * Le joueur est vu par la police : fin immediate, ECHEC quel que soit le score
	 * (raison Arrete). T010 l'appellera ; en T007, commande Nettoyeur.Mission.Arreter.
	 * Sans effet en phase Aucune ou Resultat, ni si le joueur s'est echappe (D039).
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

	/**
	 * T010 : policiers partis en ronde et pas encore au bout de leur chemin.
	 * Pointeurs faibles : un policier detruit ne bloque pas la fin de la ronde.
	 */
	TArray<TWeakObjectPtr<APolicier>> PoliciersEnRonde;

	/** D039 : le joueur a quitte la maison pendant une vraie ronde (voir FaireQuitterMaison). */
	bool bJoueurEchappe = false;

	/**
	 * D039 : preuves que le joueur portait quand il a quitte la maison, figees a ce
	 * moment-la (l'objet tenu est lache juste apres : EstPorteParJoueur ne le dirait plus).
	 */
	TArray<TWeakObjectPtr<const UEvidenceComponent>> PreuvesEmportees;

	/**
	 * D039 : le joueur quitte la maison. Retient ce qu'il porte (PreuvesEmportees), fait
	 * disparaitre son personnage (APersonnageNettoyeur::QuitterMaison) et ce qu'il porte
	 * (cache, sans collision ni physique : ni vu, ni evacue), puis la vue passe sur la
	 * camera du premier policier en route. A appeler pendant une vraie ronde seulement.
	 */
	void FaireQuitterMaison();

	/** T010 : immobilise tous les policiers partis (fin de mission, quelle qu'en soit la raison). */
	void ArreterPoliciers();

	/** Change la phase et diffuse OnPhaseChange (rien si c'est deja la meme). */
	void DefinirPhase(EPhaseMission NouvellePhase);

	/** (Re)lance les deux minuteries pour Secondes restantes. */
	void LancerChrono(float Secondes);

	/** Fige le temps restant et coupe les deux minuteries. */
	void ArreterChrono();

	/** Appelee chaque seconde par MinuterieSeconde. */
	void DiffuserChrono();

	/**
	 * Passe en phase Ronde puis joue la ronde. T010 : les policiers du niveau
	 * (APolicier) partent ; ils termineront la ronde par SignalerFinChemin. D039 : si
	 * le joueur s'est echappe, il quitte la maison et la vue suit un policier. Sans
	 * policier pret : ronde simulee et immediate (SimulerRonde puis TerminerRonde), comme en T007.
	 */
	void LancerRonde();

	/**
	 * T016 (D048) : au debut de la ronde, vraie ou simulee, toute preuve visible a l'oeil nu
	 * qui se trouve dans une zone Dehors est vue d'office. Une preuve dans un contenant ouvert
	 * laisse dehors aussi. Pas ce que le joueur porte ou emporte.
	 */
	void SignalerRestesDehors();

	/**
	 * Ronde simulee (D025) : toute preuve que la police PEUT voir
	 * (UEvidenceComponent::PeutEtreVueParPolice : Active, visibilite Directe, pas
	 * evacuee) est marquee vue. Sert aussi quand le joueur s'echappe : la ronde se
	 * joue sans lui, et sans ce qu'il porte (EstPorteParJoueur, D026). D039 : ne sert
	 * plus que dans un niveau SANS policier pret.
	 */
	void SimulerRonde();

	/** Calcule le bilan, passe en Resultat et diffuse OnMissionTerminee. */
	void Terminer(ERaisonFinMission Raison);

	/** Remplit Resultat a partir du registre des preuves. */
	void CalculerResultat(ERaisonFinMission Raison);
};
