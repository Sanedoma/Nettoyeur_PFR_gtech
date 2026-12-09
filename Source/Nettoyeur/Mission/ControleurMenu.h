#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ControleurMenu.generated.h"

class UWidgetMenuPrincipal;

/**
 * PlayerController du menu principal (T007) : au debut de la partie, il affiche
 * le menu, montre le curseur et passe les entrees en « UI seulement » (la souris
 * clique les boutons, aucune touche de jeu n'agit).
 *
 * Utilise par le Game Mode du niveau L_MenuPrincipal (BP_GameModeMenu, reglage
 * Player Controller Class = BP_ControleurMenu, Default Pawn Class = None).
 */
UCLASS()
class NETTOYEUR_API AControleurMenu : public APlayerController
{
	GENERATED_BODY()

public:
	/** Widget du menu (WBP_MenuPrincipal). Vide = rien n'est affiche (Warning). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSubclassOf<UWidgetMenuPrincipal> ClasseWidgetMenu;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWidgetMenuPrincipal> WidgetMenu;
};
