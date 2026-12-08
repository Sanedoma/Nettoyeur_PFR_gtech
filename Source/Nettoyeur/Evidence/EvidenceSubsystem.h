#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EvidenceSubsystem.generated.h"

class UEvidenceComponent;

/** Categorie de log des preuves et du score (filtre « LogPreuves » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogPreuves, Log, All);

/** Diffuse quand le score de detection change (nouvelle valeur, 0..100). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreDetectionChanged, float, NouveauScore);

/**
 * Registre des preuves de la mission et calcul du score de detection
 * (GDD §5.5, §10.2, §10.5). Un exemplaire par monde de jeu, cree et detruit
 * par le moteur. Source unique du score : l'interface et l'inspection le lisent,
 * elles ne le recalculent pas.
 */
UCLASS()
class NETTOYEUR_API UEvidenceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Diffuse a chaque changement du score. */
	UPROPERTY(BlueprintAssignable, Category = "Preuves")
	FOnScoreDetectionChanged OnScoreChanged;

	/** Score de detection en %, toujours entre 0 et 100 (0 sans preuve). */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetScoreDetection() const { return ScoreDetection; }

	/** Preuves enregistrees encore valides, dans l'ordre d'enregistrement. */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	TArray<UEvidenceComponent*> GetPreuves() const;

	/** Affiche (ou retire) le score et la liste des preuves en haut de l'ecran. */
	UFUNCTION(BlueprintCallable, Category = "Preuves|Debug")
	void DefinirAffichageDebug(bool bAfficher);

	UFUNCTION(BlueprintPure, Category = "Preuves|Debug")
	bool EstAffichageDebugActif() const { return bAfficherDebug; }

	// BlueprintPure = false : une fonction const serait sinon un noeud pur (sans broche d'execution).
	/** Ecrit le score et la liste des preuves dans l'Output Log (commande Nettoyeur.Score). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Preuves|Debug")
	void LoguerEtat() const;

	/** Appele par UEvidenceComponent::BeginPlay. */
	void EnregistrerPreuve(UEvidenceComponent* Preuve);

	/**
	 * Appele par UEvidenceComponent::EndPlay. bPreuveDetruite = vraie destruction
	 * en cours de partie : la gravite de la preuve reste alors dans le total (D014).
	 */
	void DesenregistrerPreuve(UEvidenceComponent* Preuve, bool bPreuveDetruite = false);

	/** Gravite des preuves detruites, gardee dans le total du score (D014). */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetGraviteRetiree() const { return GraviteRetiree; }

	/** Appele par UEvidenceComponent apres un changement d'intensite ou d'etat. */
	void NotifierChangementPreuve(UEvidenceComponent* Preuve);

protected:
	/** Seulement en jeu (Game) et en Play In Editor (PIE), pas dans le monde de l'editeur. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/**
	 * Registre. Pointeurs faibles : le registre ne garde pas une preuve en vie,
	 * et un composant detruit sans EndPlay devient simplement invalide.
	 */
	TArray<TWeakObjectPtr<UEvidenceComponent>> Preuves;

	/** Dernier score calcule (0..100). */
	float ScoreDetection = 0.0f;

	/**
	 * D014 : somme des gravites (GetContributionMaximale) des preuves detruites
	 * pendant la partie. Elles ont quitte le registre mais restent au denominateur ;
	 * elles comptent 0 au numerateur (plus rien de visible).
	 */
	float GraviteRetiree = 0.0f;

	/** Nombre de preuves detruites pendant la partie (pour le debug). */
	int32 NombrePreuvesDetruites = 0;

	/** Dernier total maximal (denominateur du score), garde pour le debug. */
	float TotalMaximal = 0.0f;

	/** Vrai = score et preuves affiches a l'ecran (commande Nettoyeur.AfficherScore). */
	bool bAfficherDebug = false;

	/** Recalcule le score, le diffuse s'il a change, met a jour l'affichage. */
	void RecalculerScore();

	/** Ecrit (ou efface) le message de debug a l'ecran. */
	void MettreAJourAffichage() const;

	/** Premiere ligne du debug : score, nombre de preuves, total, gravite retiree. */
	FString DecrireScore(int32 NombrePreuves) const;

	/** Cle du message a l'ecran : un meme message est remplace, pas empile. */
	uint64 GetCleAffichage() const;
};
