#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Gants.generated.h"

class UInteractionProfileComponent;
class UStaticMeshComponent;

/**
 * Paire de gants posee dans le niveau (T015, D047). F la met (interaction Ramasser,
 * comme un outil), mais ce n'est PAS un outil : ni place dans la ceinture, ni poids.
 * L'etat « gants mis » appartient au joueur (UInventaireComponent::PorteGants) ; cet
 * acteur disparait des qu'ils sont mis. Pas de physique : il reste ou on l'a pose.
 */
UCLASS()
class NETTOYEUR_API AGants : public AActor
{
	GENERATED_BODY()

public:
	AGants();

	/** Forme des gants (cube aplati du moteur, en attendant la piste art). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gants")
	TObjectPtr<UStaticMeshComponent> MeshGants;

	/** Interactions autorisees : Ramasser (ajoutee par le constructeur). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gants")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Ligne du prompt quand on les vise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gants")
	FText TextePrompt;
};
