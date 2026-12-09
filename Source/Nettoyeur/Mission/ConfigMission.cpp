#include "ConfigMission.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "MissionDataAsset.h"
#include "MissionSubsystem.h"

AConfigMission::AConfigMission()
{
	// Pas de Tick : l'acteur ne sert qu'au demarrage.
	PrimaryActorTick.bCanEverTick = false;

	// Une racine simple pour pouvoir poser et deplacer l'acteur dans le niveau.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

void AConfigMission::BeginPlay()
{
	Super::BeginPlay();

	// C'est le niveau qui porte sa mission : au debut de la partie, on la donne
	// au sous-systeme du monde, qui lance le chrono.
	UWorld* Monde = GetWorld();
	if (UMissionSubsystem* SousSysteme = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		SousSysteme->DemarrerMission(Mission);
	}
}
