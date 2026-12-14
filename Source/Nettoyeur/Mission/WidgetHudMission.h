#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MissionTypes.h"
#include "WidgetHudMission.generated.h"

class UMissionSubsystem;
class UTextBlock;

/**
 * Classe parente C++ de WBP_HudMission (T007) : le chrono en haut de l'ecran.
 * Cree par le personnage (APersonnageNettoyeur), comme la barre de la ceinture.
 * Visible pendant le Nettoyage (chrono, mis a jour une fois par seconde par
 * UMissionSubsystem::OnChronoChange, pas de Tick) et, depuis T010, pendant la Ronde :
 * le meme texte affiche alors TexteRonde (« La police inspecte… ») a la place du chrono.
 */
UCLASS()
class NETTOYEUR_API UWidgetHudMission : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetHudMission(const FObjectInitializer& ObjectInitializer);

	/** Texte du chrono ; {Temps} = temps restant (mm:ss). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD Mission")
	FText FormatChrono;

	/** T010 : texte affiche a la place du chrono pendant la ronde de police. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD Mission")
	FText TexteRonde;

protected:
	/** Chrono (« TexteChrono » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "HUD Mission", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteChrono;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMissionSubsystem> Mission;

	UFUNCTION()
	void GererChangementPhase(EPhaseMission NouvellePhase);

	UFUNCTION()
	void GererChangementChrono(float TempsRestant);

	/** Montre le HUD pendant le Nettoyage (chrono) et la Ronde (TexteRonde), le cache sinon. */
	void Rafraichir();

	/** Ecrit le chrono. */
	void EcrireChrono(float TempsRestant);
};
