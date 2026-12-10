#pragma once

#include "CoreMinimal.h"
#include "EvidenceTypes.generated.h"

/**
 * Famille d'une preuve (GDD §5.3) : categorie large pour les regles de code.
 * Le detail d'une famille (nom, gravite, visibilite, classe a faire apparaitre)
 * est decrit par un UEvidenceTypeDataAsset (T005) ; plusieurs types peuvent
 * partager une famille (ex. empreinte digitale et trace de pas = Empreinte).
 */
UENUM(BlueprintType)
enum class EEvidenceType : uint8
{
	Sang         UMETA(DisplayName = "Sang"),
	Empreinte    UMETA(DisplayName = "Empreinte"),
	ObjetDeplace UMETA(DisplayName = "Objet déplacé"),
	Corps        UMETA(DisplayName = "Corps"),
	Ouverture    UMETA(DisplayName = "Ouverture")
};

/**
 * Etat d'une preuve (GDD §5.2). C'est l'etat de gameplay, pas l'apparence :
 * une preuve dont l'effet visuel a disparu n'est pas forcement Neutralisee.
 */
UENUM(BlueprintType)
enum class EEvidenceState : uint8
{
	/** Compte dans le score selon son intensite. */
	Active      UMETA(DisplayName = "Active"),
	/** Ne compte plus (ex. nettoyage complet). */
	Neutralisee UMETA(DisplayName = "Neutralisée"),
	/** Cachee a l'inspection standard. Regle v1 (provisoire) : contribue 0. */
	Masquee     UMETA(DisplayName = "Masquée"),
	/** Debug : donnee incoherente. Ignoree, meme dans le total maximal. */
	Invalide    UMETA(DisplayName = "Invalide")
};

/**
 * Ce qu'il faut pour voir une preuve (GDD §5.5). Lue plus tard par l'inspection
 * (T014) et la lampe UV (T013) ; aucune regle de score ne l'utilise en T005.
 */
UENUM(BlueprintType)
enum class EEvidenceVisibilite : uint8
{
	/** Visible a l'oeil nu. */
	Directe     UMETA(DisplayName = "Directe"),
	/** Visible seulement sous lumiere UV (empreintes, sang nettoye). */
	UVSeulement UMETA(DisplayName = "UV seulement"),
	/** Invisible a l'inspection standard (analyses poussees plus tard). */
	Invisible   UMETA(DisplayName = "Invisible")
};

/**
 * Ou se trouve la preuve (contenants T009, van et fosse T015).
 * T008 (D027) : HorsZone = evacuee dehors ; c'est la seule valeur lue par une
 * regle de score (UEvidenceComponent::EstEvacuee). Les autres restent des donnees.
 */
UENUM(BlueprintType)
enum class EEvidenceEmplacement : uint8
{
	/** Sur la scene du crime, la ou elle a ete laissee. */
	Scene     UMETA(DisplayName = "Scène"),
	/** Rangee dans un contenant (sac, caisse, placard). */
	Contenant UMETA(DisplayName = "Contenant"),
	/** Chargee dans le van. */
	Van       UMETA(DisplayName = "Van"),
	/** Enterree (fosse). */
	Enterree  UMETA(DisplayName = "Enterrée"),
	/** Sortie de la zone de mission (T008 : evacuee dehors, ne compte plus dans le score). */
	HorsZone  UMETA(DisplayName = "Hors zone")
};
