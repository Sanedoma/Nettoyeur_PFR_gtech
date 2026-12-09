#include "ControleurMenu.h"

#include "Blueprint/UserWidget.h"
#include "MissionSubsystem.h"
#include "WidgetMenuPrincipal.h"

void AControleurMenu::BeginPlay()
{
	Super::BeginPlay();

	// Seul un joueur humain sur cette machine a un ecran.
	if (!IsLocalController())
	{
		return;
	}

	if (!ClasseWidgetMenu)
	{
		UE_LOG(LogMission, Warning, TEXT("ControleurMenu : ClasseWidgetMenu n'est pas reglee (Class Defaults de BP_ControleurMenu), aucun menu."));
		return;
	}

	WidgetMenu = CreateWidget<UWidgetMenuPrincipal>(this, ClasseWidgetMenu);
	if (!WidgetMenu)
	{
		return;
	}
	WidgetMenu->AddToViewport();

	// Mode « UI seulement » : la souris et le clavier vont a l'interface, jamais au
	// jeu. TakeWidget() rend le widget Slate reel, a qui on donne le focus clavier.
	// DoNotLock : la souris peut sortir de la fenetre (c'est un menu).
	FInputModeUIOnly ModeMenu;
	ModeMenu.SetWidgetToFocus(WidgetMenu->TakeWidget());
	ModeMenu.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(ModeMenu);
	SetShowMouseCursor(true);
}

void AControleurMenu::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (WidgetMenu)
	{
		WidgetMenu->RemoveFromParent();
		WidgetMenu = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}
