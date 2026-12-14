#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WidgetMenuPrincipal.generated.h"

class UButton;
class UWorld;

/**
 * Classe parente C++ de WBP_MenuPrincipal (T007) : boutons « Jouer » (ouvre le
 * niveau de mission) et « Quitter » (ferme le jeu). Affiche par AControleurMenu,
 * le PlayerController du niveau L_MenuPrincipal.
 */
UCLASS()
class NETTOYEUR_API UWidgetMenuPrincipal : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetMenuPrincipal(const FObjectInitializer& ObjectInitializer);

	/** Niveau ouvert par « Jouer » (Lvl_FirstPerson jusqu'a T011, puis L_Maison). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSoftObjectPtr<UWorld> NiveauMission;

protected:
	/** « BoutonJouer » dans le Concepteur (avec un texte enfant « Jouer »). */
	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UButton> BoutonJouer;

	/** « BoutonQuitter » dans le Concepteur (avec un texte enfant « Quitter »). */
	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UButton> BoutonQuitter;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void GererClicJouer();

	UFUNCTION()
	void GererClicQuitter();
};
