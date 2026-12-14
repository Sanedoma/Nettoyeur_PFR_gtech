#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractionTypes.h"
#include "WidgetInteraction.generated.h"

class AActor;
class UEvidenceComponent;
class UInteractionComponent;
class UProgressBar;
class UTextBlock;

/**
 * Classe parente C++ de WBP_Interaction : le prompt d'interaction.
 * Écoute l'UInteractionComponent du pawn propriétaire et affiche une ligne par
 * interaction que la cible visée autorise (Wipe, Pull, Grab…), d'après la table
 * TextesInteractions réglable dans les Class Defaults du Widget Blueprint.
 * La ligne Wipe et la barre de progression ne s'affichent que si la cible peut
 * vraiment être essuyée (UComposantNettoyage::TrouverPreuveEssuyable).
 * Le prompt est recalculé au changement de visée, au changement de tenue ET à chaque
 * changement de la preuve visée (OnEvidenceChanged de son UEvidenceComponent) :
 * ligne Wipe, visibilité et remplissage de la barre restent à jour même si la visée
 * ne bouge pas. La fonction Blueprint MettreAJourProgression (appelée par le
 * personnage sur OnProgressionNettoyageChanged) écrit ensuite la même valeur.
 */
UCLASS()
class NETTOYEUR_API UWidgetInteraction : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetInteraction(const FObjectInitializer& ObjectInitializer);

	/**
	 * Texte affiché pour chaque interaction autorisée par la cible, dans l'ordre de la table.
	 * Une interaction absente de la table n'affiche rien.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Prompt")
	TMap<EInteractionType, FText> TextesInteractions;

protected:
	/** Texte du prompt (élément « TexteInteraction » du Concepteur, obligatoire). */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|Prompt", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteInteraction;

	/** Barre de nettoyage (élément « BarProgression » du Concepteur, obligatoire). */
	UPROPERTY(BlueprintReadOnly, Category = "Interaction|Prompt", meta = (BindWidget))
	TObjectPtr<UProgressBar> BarProgression;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	/** Composant de visée du pawn propriétaire, trouvé au NativeConstruct. */
	UPROPERTY(Transient)
	TObjectPtr<UInteractionComponent> ComposantInteraction;

	/** Abonné à UInteractionComponent::OnFocusChanged. */
	UFUNCTION()
	void GererChangementCible(AActor* NouvelleCible);

	/** Abonné à UInteractionComponent::OnHoldChanged. */
	UFUNCTION()
	void GererChangementTenue(bool bTientObjet);

	/**
	 * Preuve de la cible visée, dont on écoute OnEvidenceChanged.
	 * Pointeur faible : la preuve peut être détruite pendant qu'on la vise.
	 */
	TWeakObjectPtr<UEvidenceComponent> PreuveEcoutee;

	/** Abonné à UEvidenceComponent::OnEvidenceChanged de la preuve visée. */
	UFUNCTION()
	void GererChangementPreuve(UEvidenceComponent* Preuve);

	/** Se désabonne de l'ancienne preuve et s'abonne à celle de Cible (s'il y en a une). */
	void EcouterPreuveDe(AActor* Cible);

	/** Recalcule le texte et la visibilité du prompt à partir de l'état actuel de la visée. */
	void RafraichirPrompt();
};
