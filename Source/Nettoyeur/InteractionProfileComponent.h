#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionTypes.h"
#include "InteractionProfileComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UInteractionProfileComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInteractionProfileComponent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interactions")
    TArray<EInteractionType> AllowedInteractions;

    /**
     * T014 : vrai = pris en Grab, l'objet se remet droit en main (inclinaison nulle), dans
     * le sens le plus court. Pour un seau renversé, par exemple. Sans effet en Pull.
     * Faux = l'objet garde l'inclinaison qu'il avait au moment de la prise.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interactions")
    bool bRedresserEnMain = false;

    UFUNCTION(BlueprintPure, Category = "Interactions")
    bool CanPerform(EInteractionType Interaction) const;
};
