#pragma once

#include "CoreMinimal.h"
#include "InteractionTypes.generated.h"

UENUM(BlueprintType)
enum class EInteractionType : uint8
{
    Interact UMETA(DisplayName = "Interagir"),
    Wipe     UMETA(DisplayName = "Essuyer"),
    Grab     UMETA(DisplayName = "Saisir"),
    Push     UMETA(DisplayName = "Pousser"),
    Pull     UMETA(DisplayName = "Tirer"),
    Drag     UMETA(DisplayName = "Traîner"),
    Launch   UMETA(DisplayName = "Lancer"),
    Open     UMETA(DisplayName = "Ouvrir"),
    Close    UMETA(DisplayName = "Fermer"),
    Hide     UMETA(DisplayName = "Cacher"),
    /** T006 : ramasser un outil dans la ceinture (touche F). */
    Ramasser UMETA(DisplayName = "Ramasser"),
    /** T007 : utiliser un objet du decor (bouton « S'echapper », housse T009), touche E. */
    Utiliser UMETA(DisplayName = "Utiliser"),
    /** T009 : decrocher un corps cloue au pied-de-biche, touche E (ajoute A LA FIN de la liste). */
    Decrocher UMETA(DisplayName = "Décrocher")
};