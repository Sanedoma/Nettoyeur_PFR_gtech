#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MissionTypes.h"
#include "WidgetTableauObjectifs.generated.h"

class UMissionSubsystem;
class UTextBlock;

/**
 * Classe parente C++ de WBP_Tableau (T007) : le contenu du tableau des objectifs,
 * affiche dans le monde par le UWidgetComponent d'ATableauObjectifs.
 * Montre le nom de la mission, le briefing, la liste des objectifs (Data Asset de
 * la mission en cours) et le chrono. Ecoute UMissionSubsystem : OnPhaseChange
 * (la mission peut demarrer APRES la construction du widget) et OnChronoChange
 * (une fois par seconde). Pas de Tick.
 */
UCLASS()
class NETTOYEUR_API UWidgetTableauObjectifs : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetTableauObjectifs(const FObjectInitializer& ObjectInitializer);

	/** Une ligne d'objectif ; {0} = le texte de l'objectif. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tableau")
	FText FormatObjectif;

	/**
	 * T013 (D043) : ligne ajoutee apres les objectifs, pour annoncer la regle de reussite.
	 * {Seuil} = SeuilSuspicion de la mission, en points. Vide = pas de ligne.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tableau")
	FText FormatSeuil;

	/** Ligne du chrono ; {Temps} = temps restant (mm:ss). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tableau")
	FText FormatChrono;

	/** Texte du tableau quand le niveau n'a pas de mission (pas d'AConfigMission). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tableau")
	FText TexteSansMission;

protected:
	/** Nom de la mission (« TexteNomMission » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Tableau", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteNomMission;

	/** Briefing (« TexteBriefing » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Tableau", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteBriefing;

	/** Liste des objectifs, une ligne chacun (« TexteObjectifs » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Tableau", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteObjectifs;

	/** Chrono (« TexteChrono » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Tableau", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteChrono;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	/** Sous-systeme de mission du monde, trouve au NativeConstruct. */
	UPROPERTY(Transient)
	TObjectPtr<UMissionSubsystem> Mission;

	/** Abonne a UMissionSubsystem::OnPhaseChange : tout est relu. */
	UFUNCTION()
	void GererChangementPhase(EPhaseMission NouvellePhase);

	/** Abonne a UMissionSubsystem::OnChronoChange : seule la ligne du chrono change. */
	UFUNCTION()
	void GererChangementChrono(float TempsRestant);

	/** Ecrit nom, briefing et objectifs depuis le Data Asset de la mission en cours. */
	void RafraichirTextes();

	/** Ecrit la ligne du chrono. */
	void RafraichirChrono(float TempsRestant);
};
