#include "WidgetMenuPrincipal.h"

#include "Components/Button.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "MissionSubsystem.h"

UWidgetMenuPrincipal::UWidgetMenuPrincipal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Le menu recoit le focus clavier en mode « UI seulement » (AControleurMenu).
	SetIsFocusable(true);
}

void UWidgetMenuPrincipal::NativeConstruct()
{
	Super::NativeConstruct();

	if (BoutonJouer)
	{
		BoutonJouer->OnClicked.AddUniqueDynamic(this, &UWidgetMenuPrincipal::GererClicJouer);
	}
	if (BoutonQuitter)
	{
		BoutonQuitter->OnClicked.AddUniqueDynamic(this, &UWidgetMenuPrincipal::GererClicQuitter);
	}
}

void UWidgetMenuPrincipal::NativeDestruct()
{
	if (BoutonJouer)
	{
		BoutonJouer->OnClicked.RemoveDynamic(this, &UWidgetMenuPrincipal::GererClicJouer);
	}
	if (BoutonQuitter)
	{
		BoutonQuitter->OnClicked.RemoveDynamic(this, &UWidgetMenuPrincipal::GererClicQuitter);
	}

	Super::NativeDestruct();
}

void UWidgetMenuPrincipal::GererClicJouer()
{
	if (NiveauMission.IsNull())
	{
		UE_LOG(LogMission, Warning, TEXT("Menu : NiveauMission n'est pas regle (Class Defaults de WBP_MenuPrincipal), Jouer ne fait rien."));
		return;
	}

	// Un seul clic compte : le chargement a lieu a l'image suivante.
	if (BoutonJouer)
	{
		BoutonJouer->SetIsEnabled(false);
	}

	// Nouveau monde = nouvelle mission, chrono, preuves et ceinture a zero.
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, NiveauMission);
}

void UWidgetMenuPrincipal::GererClicQuitter()
{
	// Quit = fermer le jeu (en Play In Editor : arrete la partie). Le dernier
	// parametre (false) respecte les regles des plateformes qui interdisent de quitter.
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
