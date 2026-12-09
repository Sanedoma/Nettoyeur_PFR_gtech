#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ConfigMission.generated.h"

class UMissionDataAsset;

/**
 * Configuration de la mission d'un niveau (T007). On en pose UN dans le niveau
 * de mission (Lvl_FirstPerson, puis L_Maison en T011) et on lui donne son Data
 * Asset ; a son BeginPlay il demarre la mission (UMissionSubsystem::DemarrerMission).
 * Un niveau sans ConfigMission (le menu principal) n'a pas de mission.
 *
 * Acteur invisible (en jeu comme dans la vue de l'editeur), sans Tick ni
 * collision : on le retrouve et on le selectionne dans l'Outliner.
 */
UCLASS()
class NETTOYEUR_API AConfigMission : public AActor
{
	GENERATED_BODY()

public:
	AConfigMission();

	/** Mission de ce niveau (ex. DA_Mission_Maison). Vide = la mission ne demarre pas (Warning). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	TObjectPtr<UMissionDataAsset> Mission;

protected:
	virtual void BeginPlay() override;
};
