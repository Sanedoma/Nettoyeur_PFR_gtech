#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MissionTypes.h"
#include "WidgetResultat.generated.h"

class UButton;
class UTextBlock;

/**
 * Classe parente C++ de WBP_Resultat (T007) : l'ecran de fin de mission.
 * Affiche par le personnage a OnMissionTerminee (jeu en pause, curseur visible,
 * entrees UI seulement). Montre succes / echec et toutes les lignes du
 * FResultatMission ; le bouton « Retour au menu » ouvre le NiveauMenu du Data
 * Asset de la mission.
 */
UCLASS()
class NETTOYEUR_API UWidgetResultat : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetResultat(const FObjectInitializer& ObjectInitializer);

	/** Titre en cas de succes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteSucces;

	/** Titre en cas d'echec. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteEchec;

	/** Raison : fin de la ronde de police. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteRaisonRonde;

	/** Raison : bouton « S'echapper ». */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteRaisonEchappe;

	/** Raison : arrete par la police. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteRaisonArrete;

	/**
	 * T010 (verdict) : POURQUOI c'est un echec, quand le joueur a ete arrete.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteVerdictArrete;

	/**
	 * T010 (verdict) : echec a cause de la suspicion (joueur NON vu). Arguments : {Score}, {Seuil}
	 * (en points, D043). Sans cette phrase, un joueur reste cache croyait avoir ete vu.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes", meta = (MultiLine = true))
	FText TexteVerdictEchecScore;

	/** T010 (verdict) : reussite. Arguments : {Score}, {Seuil} (en points, D043). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes", meta = (MultiLine = true))
	FText TexteVerdictSucces;

	/**
	 * Detail du bilan. Arguments : {Raison}, {Verdict} (T010 : la phrase de verdict choisie), {Score}, {Seuil} (en points, D043),
	 * {Vues}, {Restantes}, {Emportees}, {Evacuees}, {Traitees}, {Traces}, {Temps} (mm:ss).
	 * T008 : {Emportees} et {Evacuees} ajoutes ; un argument absent du texte est ignore.
	 * T015 : {Traces} est maintenant une phrase (TexteAucuneTrace ou FormatTraces).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes", meta = (MultiLine = true))
	FText FormatDetails;

	/**
	 * T015 : detail des traces du joueur. Arguments : {Total} (toutes, nettoyees comprises),
	 * {Pas}, {PasVus}, {Empreintes}, {EmpreintesVues}, {Sang}, {SangVu}.
	 * Pour l'accord, ajouter « Accord » au nom (ex. {PasVusAccord}|plural(...)) : 0 y compte comme 1.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes", meta = (MultiLine = true))
	FText FormatTraces;

	/** T015 : affiche a la place quand le joueur n'a laisse aucune trace. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resultat|Textes")
	FText TexteAucuneTrace;

	/** Ecrit le bilan dans les textes. Appelee par le personnage juste apres la creation. */
	UFUNCTION(BlueprintCallable, Category = "Resultat")
	void AfficherResultat(const FResultatMission& Resultat);

protected:
	/** Succes / echec (« TexteTitre » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Resultat", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteTitre;

	/** Bouton « Retour au menu » (« BoutonRetourMenu » dans le Concepteur, avec un texte enfant). */
	UPROPERTY(BlueprintReadOnly, Category = "Resultat", meta = (BindWidget))
	TObjectPtr<UButton> BoutonRetourMenu;

	/** Lignes du bilan (« TexteDetails » dans le Concepteur). */
	UPROPERTY(BlueprintReadOnly, Category = "Resultat", meta = (BindWidget))
	TObjectPtr<UTextBlock> TexteDetails;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	/** Abonne au clic de BoutonRetourMenu : ouvre le niveau du menu principal. */
	UFUNCTION()
	void GererClicRetourMenu();
};
