#include "WidgetHudMission.h"

#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "MissionSubsystem.h"

#define LOCTEXT_NAMESPACE "WidgetHudMission"

UWidgetHudMission::UWidgetHudMission(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	FormatChrono = LOCTEXT("FormatChrono", "{Temps}");
}

void UWidgetHudMission::NativeConstruct()
{
	Super::NativeConstruct();

	UWorld* Monde = GetWorld();
	Mission = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr;
	if (Mission)
	{
		Mission->OnPhaseChange.AddUniqueDynamic(this, &UWidgetHudMission::GererChangementPhase);
		Mission->OnChronoChange.AddUniqueDynamic(this, &UWidgetHudMission::GererChangementChrono);
	}

	// Le personnage cree le HUD a son BeginPlay ; la mission demarre peut-etre
	// juste apres (BeginPlay de ConfigMission) : OnPhaseChange nous previendra.
	Rafraichir();
}

void UWidgetHudMission::NativeDestruct()
{
	if (Mission)
	{
		Mission->OnPhaseChange.RemoveDynamic(this, &UWidgetHudMission::GererChangementPhase);
		Mission->OnChronoChange.RemoveDynamic(this, &UWidgetHudMission::GererChangementChrono);
	}
	Mission = nullptr;

	Super::NativeDestruct();
}

void UWidgetHudMission::GererChangementPhase(EPhaseMission NouvellePhase)
{
	Rafraichir();
}

void UWidgetHudMission::GererChangementChrono(float TempsRestant)
{
	EcrireChrono(TempsRestant);
}

void UWidgetHudMission::Rafraichir()
{
	const bool bNettoyage = Mission && Mission->GetPhase() == EPhaseMission::Nettoyage;

	// HitTestInvisible : visible mais ne capte jamais la souris. Collapsed : cache.
	SetVisibility(bNettoyage ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	if (bNettoyage)
	{
		EcrireChrono(Mission->GetTempsRestant());
	}
}

void UWidgetHudMission::EcrireChrono(float TempsRestant)
{
	if (!TexteChrono)
	{
		return;
	}

	TexteChrono->SetText(FText::FormatNamed(FormatChrono, TEXT("Temps"), UMissionSubsystem::FormaterTemps(TempsRestant)));
}

#undef LOCTEXT_NAMESPACE
