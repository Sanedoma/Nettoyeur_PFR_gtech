#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InteractionTypes.h"
#include "Mission/MissionTypes.h"
#include "WidgetInteraction.generated.h"

class AActor;
class UEvidenceComponent;
class UInteractionComponent;
class UInventaireComponent;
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
 * T006 : la ligne Wipe dépend aussi de l'outil en main (« E : Nettoyer (Éponge) »
 * ou « Il faut : Éponge ou Serpillière »), la ligne Ramasser montre le nom de
 * l'outil visé ou « ceinture pleine » ; le prompt suit aussi OnInventaireChange.
 * T007 : la ligne Utiliser prend le texte de la cible (« E : S'échapper » du
 * bouton, ABoutonEchapper::TextePrompt) ; elle s'affiche même si la table du
 * Widget Blueprint n'a pas encore de ligne Utiliser.
 * T009 : la housse donne aussi sa ligne Utiliser (« E : Ouvrir / Fermer la housse ») ;
 * sur un corps cloué, ligne Décrocher (« E : Décrocher (Pied-de-biche) » ou
 * « Il faut un pied-de-biche ») et barre de progression du décrochage.
 * T013 : pas de ligne Pull sur un corps encore cloué.
 * T014 : lampe UV en main, une ligne rappelle la touche, même sans rien viser.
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

	/**
	 * Ligne affichée à la place de « E : Nettoyer » quand l'outil en main ne convient
	 * pas à la preuve visée (ou mains vides) ; {Outils} = noms des outils compatibles.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Prompt")
	FText TexteOutilRequis;

	/** T014 : ligne affichée quand la lampe UV est en main et éteinte. Vide = pas de ligne. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Prompt")
	FText TexteAllumerLampe;

	/** T014 : ligne affichée quand la lampe UV est en main et allumée. Vide = pas de ligne. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Prompt")
	FText TexteEteindreLampe;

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

	/** Ceinture du pawn propriétaire (outil en main), trouvée au NativeConstruct. Facultative. */
	UPROPERTY(Transient)
	TObjectPtr<UInventaireComponent> Inventaire;

	/** Abonné à UInventaireComponent::OnInventaireChange : l'outil en main change la ligne Wipe. */
	UFUNCTION()
	void GererChangementInventaire();

	/** Abonné à UInteractionComponent::OnFocusChanged. */
	UFUNCTION()
	void GererChangementCible(AActor* NouvelleCible);

	/** T016 : abonné à UMissionSubsystem::OnPhaseChange. Pendant la ronde, un contenant n'a plus de ligne. */
	UFUNCTION()
	void GererChangementPhase(EPhaseMission NouvellePhase);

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
