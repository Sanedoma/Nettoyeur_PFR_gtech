#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PersonnageNettoyeur.generated.h"

// Déclarations anticipées (dette n° 15) : le .h ne manipule que des pointeurs,
// les #include complets sont dans PersonnageNettoyeur.cpp.
class UInteractionComponent;
class UPhysicsHandleComponent;
class UTrajectoireLancerComponent;

UCLASS()
class NETTOYEUR_API APersonnageNettoyeur : public ACharacter
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	/** Affichage de l'arc du lancer visé (points + marqueur d'impact), piloté par InteractionComponent. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UTrajectoireLancerComponent> TrajectoireLancer;

	APersonnageNettoyeur();

protected:
	/** Refuse le saut tant qu'un objet est tenu. */
	virtual bool CanJumpInternal_Implementation() const override;
};
