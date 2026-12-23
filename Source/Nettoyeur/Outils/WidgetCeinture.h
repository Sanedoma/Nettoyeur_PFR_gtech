#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TimerHandle.h"
#include "WidgetCeinture.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UInventaireComponent;
class UTextBlock;

/**
 * Classe parente C++ de WBP_Ceinture (T006) : la barre des emplacements d'outils
 * en bas de l'ecran. Ecoute UInventaireComponent::OnInventaireChange et
 * redessine les cases : icone de l'outil (ou son nom s'il n'a pas d'icone),
 * numero de la touche, case de l'outil en main surlignee, poids total.
 *
 * Les cases sont CONSTRUITES PAR LE C++ dans la boite « BoiteCases » du
 * Concepteur (une par emplacement) : dans l'editeur, il suffit de placer la
 * boite et deux textes. Tous les elements sont facultatifs (BindWidgetOptional).
 */
UCLASS()
class NETTOYEUR_API UWidgetCeinture : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetCeinture(const FObjectInitializer& ObjectInitializer);

	/** Cote d'une case (px). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture", meta = (ClampMin = "16.0", ClampMax = "256.0"))
	float TailleCase = 64.0f;

	/** Ecart entre deux cases (px). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture", meta = (ClampMin = "0.0", ClampMax = "64.0"))
	float EcartCases = 6.0f;

	/** Taille du texte dans les cases (nom de l'outil, numero). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture", meta = (ClampMin = "6", ClampMax = "48"))
	int32 TaillePolice = 10;

	/** Fond d'une case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture")
	FLinearColor CouleurCase = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);

	/** Fond de la case de l'outil en main. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture")
	FLinearColor CouleurCaseActive = FLinearColor(1.0f, 0.75f, 0.1f, 0.9f);

	/** Texte du poids ; {Poids} est remplace par le poids total en kg. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture")
	FText FormatPoids;

	/** T015 : texte ajoute apres le poids quand le joueur porte des gants. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture")
	FText TexteGants;

	/** Duree d'affichage d'un message (ceinture pleine), en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ceinture", meta = (ClampMin = "0.5", ClampMax = "10.0", Units = "s"))
	float DureeMessage = 2.5f;

	/**
	 * Ceinture a afficher. Appelee par le personnage avant AddToViewport ; sans
	 * appel, la barre cherche l'inventaire du pawn proprietaire a sa construction.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ceinture")
	void DefinirInventaire(UInventaireComponent* NouvelInventaire);

protected:
	/** Boite horizontale ou le C++ cree une case par emplacement (« BoiteCases » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Ceinture", meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> BoiteCases;

	/** Poids total porte (« TextePoids » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Ceinture", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TextePoids;

	/** Message temporaire, ex. ceinture pleine (« TexteMessage » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Ceinture", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TexteMessage;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UInventaireComponent> Inventaire;

	/** Elements des cases crees par ConstruireCases (fond, icone, nom), un par emplacement. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> FondsCases;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> IconesCases;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> NomsCases;

	/** Minuterie qui efface le message apres DureeMessage. */
	FTimerHandle MinuterieMessage;

	/** Abonne a OnInventaireChange. */
	UFUNCTION()
	void GererChangementInventaire();

	/** Abonne a OnMessageInventaire. */
	UFUNCTION()
	void GererMessage(const FText& Message);

	void Abonner();
	void Desabonner();

	/** Recree les cases dans BoiteCases (Nombre cases). */
	void ConstruireCases(int32 Nombre);

	/** Met les cases, le poids et la surbrillance a jour depuis l'inventaire. */
	void Rafraichir();

	/** Cache le message (fin de la minuterie). */
	void EffacerMessage();
};
