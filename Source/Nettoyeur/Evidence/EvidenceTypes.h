#pragma once

#include "CoreMinimal.h"
#include "EvidenceTypes.generated.h"

/**
 * Famille d'une preuve (GDD §5.3). Liste minimale de la Version A :
 * un Data Asset de type de preuve viendra quand un deuxième type concret
 * aura besoin de données propres (GDD §10.2).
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
