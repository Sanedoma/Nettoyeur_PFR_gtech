#pragma once

#include "CoreMinimal.h"
#include "MissionTypes.generated.h"

/**
 * Phase de la mission (T007, D025). Aucune = pas de mission dans ce niveau
 * (menu principal, niveau de test sans AConfigMission) ou pas encore demarree.
 */
UENUM(BlueprintType)
enum class EPhaseMission : uint8
{
	/** Pas de mission en cours (menu, niveau sans configuration). */
	Aucune    UMETA(DisplayName = "Aucune"),
	/** Le chrono tourne : le joueur nettoie. */
	Nettoyage UMETA(DisplayName = "Nettoyage"),
	/** La police inspecte (simulee et instantanee en T007, vraie ronde en T010). */
	Ronde     UMETA(DisplayName = "Ronde"),
	/** Mission finie : l'ecran de resultat est affiche. */
	Resultat  UMETA(DisplayName = "Résultat")
};

/** Pourquoi la mission s'est terminee (T007, D025). */
UENUM(BlueprintType)
enum class ERaisonFinMission : uint8
{
	/** Pas encore terminee. */
	Aucune        UMETA(DisplayName = "Aucune"),
	/** Fin du chrono, puis la ronde de police est allee au bout. */
	RondeTerminee UMETA(DisplayName = "Ronde terminée"),
	/** Le joueur a appuye sur le bouton « S'echapper ». */
	Echappe       UMETA(DisplayName = "Échappé"),
	/** Le joueur a ete vu par la police (T010 ; commande console en T007). */
	Arrete        UMETA(DisplayName = "Arrêté")
};

/** Une sorte de traces du joueur dans le bilan (T015) : pas, empreintes ou sang repandu. */
USTRUCT(BlueprintType)
struct FBilanTraces
{
	GENERATED_BODY()

	/** Encore actives dans la maison a la fin (vues ou non) : ni nettoyees, ni evacuees, ni emportees. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 Restantes = 0;

	/** Parmi elles, celles que la police a vues. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 Vues = 0;
};

/**
 * Bilan d'une mission (T007), calcule une seule fois a la fin par
 * UMissionSubsystem et affiche par l'ecran de resultat (UWidgetResultat).
 */
USTRUCT(BlueprintType)
struct FResultatMission
{
	GENERATED_BODY()

	/** Pourquoi la mission s'est terminee. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	ERaisonFinMission Raison = ERaisonFinMission::Aucune;

	/** Vrai si Suspicion <= SeuilSuspicion ET joueur non arrete. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	bool bSucces = false;

	/** Suspicion en points : gravite x intensite des preuves VUES par la police, sans division (D043). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	float Suspicion = 0.0f;

	/** Suspicion maximale pour reussir, en points (recopie du Data Asset de la mission). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	float SeuilSuspicion = 0.0f;

	/** Preuves vues par la police. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombrePreuvesVues = 0;

	/**
	 * Preuves LAISSEES DANS LA MAISON, encore actives, que la police n'a pas vues
	 * (ex. « UV seulement »). T008 : ni evacuees, ni emportees par le joueur.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombrePreuvesRestantes = 0;

	/**
	 * T008 : preuves emportees par le joueur quand il s'echappe (outils de la
	 * ceinture, objet en main ou tenu : UMissionSubsystem::EstPorteParJoueur).
	 * Toujours 0 si la mission finit par la ronde ou une arrestation.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombrePreuvesEmportees = 0;

	/** T008 : preuves evacuees dehors (AZoneDehors, emplacement Hors zone). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombrePreuvesEvacuees = 0;

	/** Preuves traitees = neutralisees (nettoyees) + evacuees dehors (NombrePreuvesEvacuees). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombrePreuvesTraitees = 0;

	/** Traces creees par le joueur pendant la mission (ex. outil souille). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	int32 NombreTracesJoueur = 0;

	/** T015 : detail des traces du joueur. Un outil souille n'est dans aucune des trois. */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	FBilanTraces TracesPas;

	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	FBilanTraces TracesEmpreintes;

	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	FBilanTraces TracesSang;

	/** Temps passe dans la phase Nettoyage (s). */
	UPROPERTY(BlueprintReadOnly, Category = "Mission|Resultat")
	float TempsUtilise = 0.0f;
};
