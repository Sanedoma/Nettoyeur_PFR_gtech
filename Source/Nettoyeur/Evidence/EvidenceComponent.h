#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EvidenceTypes.h"
#include "EvidenceComponent.generated.h"

class UEvidenceComponent;

/** Diffuse a chaque changement d'intensite ou d'etat (APreuveNettoyable y abonne son apparence). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEvidenceChanged, UEvidenceComponent*, Preuve);

/**
 * Donnees d'une preuve, attachees a l'acteur qui la porte (GDD §5.1, §10.2).
 * Etat seulement : l'apparence (materiau, masquage) reste dans l'acteur
 * (GDD §5.2). S'enregistre aupres de UEvidenceSubsystem au BeginPlay, s'en
 * retire a l'EndPlay, et le previent a chaque changement (pas de Tick).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UEvidenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEvidenceComponent();

	/** Famille de la preuve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve")
	EEvidenceType Type = EEvidenceType::Sang;

	/** Nom montre au joueur (ecran de resultat, T005). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve")
	FText NomAffiche;

	/** Importance de la preuve dans le score (GDD §5.4 : sang 2, corps 4...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (ClampMin = "0.0", UIMax = "10.0"))
	float Gravite = 1.0f;

	/**
	 * Quantite restante : 1 = intacte, 0 = effacee.
	 * Valeur de depart reglable ; en jeu, modifiee seulement par
	 * ReduireIntensite / DefinirIntensite (qui previennent le registre).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Intensite = 1.0f;

	/** Etat de depart reglable ; en jeu, modifie seulement par DefinirEtat / ReduireIntensite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve")
	EEvidenceState Etat = EEvidenceState::Active;

	/** Diffuse apres chaque changement d'intensite ou d'etat. */
	UPROPERTY(BlueprintAssignable, Category = "Preuve")
	FOnEvidenceChanged OnEvidenceChanged;

	/**
	 * Action de nettoyage : retire Quantite a l'intensite (bornee a 0).
	 * Sans effet si la preuve n'est pas Active ou si Quantite <= 0.
	 * A 0, la preuve passe Neutralisee (nettoyage complet, GDD §5.2).
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void ReduireIntensite(float Quantite);

	/**
	 * Reglage direct de l'intensite (bornee 0..1), sans changer l'etat.
	 * Sert aux tests et a l'initialisation ; le nettoyage passe par ReduireIntensite.
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void DefinirIntensite(float NouvelleIntensite);

	/** Change l'etat (ex. Masquee quand on cache l'objet). */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void DefinirEtat(EEvidenceState NouvelEtat);

	/** Gravite x Intensite si Active, sinon 0 (Neutralisee, Masquee v1, Invalide). */
	UFUNCTION(BlueprintPure, Category = "Preuve")
	float GetContributionScore() const;

	/** Gravite comptee dans le total maximal : Gravite, sauf Invalide (0). */
	UFUNCTION(BlueprintPure, Category = "Preuve")
	float GetContributionMaximale() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Previent les abonnes et le registre du monde. */
	void NotifierChangement();
};
