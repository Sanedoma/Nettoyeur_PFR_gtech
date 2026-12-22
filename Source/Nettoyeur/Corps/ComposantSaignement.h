#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "ComposantSaignement.generated.h"

class UEvidenceTypeDataAsset;

/**
 * Le sang qui coule (T009, D029) : un corps ou une partie de corps qu'on DEPLACE
 * (traine en Pull, porte en Grab, lance, pousse) hors de la housse laisse une
 * tache de sang au sol tous les DistanceEntreTaches cm parcourus.
 *
 * Ecrit UNE seule fois et ajoute aux deux acteurs (ACorps, APartieCorps) : le
 * comportement est le meme, seule la donnee change.
 *
 * Chaque tache est une vraie preuve, creee par UEvidenceSubsystem::CreerPreuve
 * (T005) avec TypePreuveSang (DA_TypePreuve_Sang), origine Joueur : elle compte
 * dans le score et le total, et se nettoie comme les autres.
 *
 * Pas de Tick : une minuterie qui se repete (IntervalleVerification) mesure le
 * chemin parcouru depuis la derniere verification. Elle s'arrete quand le plafond
 * MaxTachesCreees est atteint (pour de bon) ou quand l'objet est range (Arreter).
 * T013 : Reprendre la relance (partie sortie de la housse) ; la housse portee
 * ouverte utilise aussi ce composant (AHousse::Fuite).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UComposantSaignement : public UActorComponent
{
	GENERATED_BODY()

public:
	UComposantSaignement();

	/** Type de la tache creee (DA_TypePreuve_Sang). Vide = pas de sang (Warning au debut de la partie). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement")
	TObjectPtr<UEvidenceTypeDataAsset> TypePreuveSang;

	/** Chemin (cm) a parcourir entre deux taches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement",
		meta = (ClampMin = "20.0", UIMax = "1000.0", Units = "cm"))
	float DistanceEntreTaches = 150.0f;

	/** Plafond de taches creees par CET objet (evite de saturer la scene). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement",
		meta = (ClampMin = "0", UIMax = "100"))
	int32 MaxTachesCreees = 20;

	/** Delai entre deux mesures du chemin parcouru (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement",
		meta = (ClampMin = "0.02", ClampMax = "1.0", Units = "s"))
	float IntervalleVerification = 0.1f;

	/**
	 * Deplacement minimal entre deux mesures (cm) pour compter : en dessous, c'est
	 * un tremblement de la physique (objet qui se pose), pas un deplacement.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement",
		meta = (ClampMin = "0.0", ClampMax = "20.0", Units = "cm"))
	float DeplacementMinimal = 1.0f;

	/** Profondeur de la recherche du sol sous l'objet (cm). Plus haut (objet lance) : pas de tache, on attend. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement",
		meta = (ClampMin = "10.0", UIMax = "2000.0", Units = "cm"))
	float HauteurRechercheSol = 300.0f;

	/** Debug : ecrit chaque mesure et chaque recherche de sol dans le log (LogCorps). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement|Debug")
	bool bDebugSaignement = false;

	/**
	 * Vrai = saigne des le debut de la partie (corps, parties). Faux = attend Reprendre
	 * (T013 : la housse ne fuit que portee ouverte et non vide).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Saignement")
	bool bActifAuDepart = true;

	/** Coupe le saignement (objet range dans la housse) jusqu'a un eventuel Reprendre. */
	UFUNCTION(BlueprintCallable, Category = "Saignement")
	void Arreter();

	/**
	 * T013 : relance le saignement a partir de la position actuelle (partie sortie de la
	 * housse, housse portee ouverte). Le nombre de taches deja creees et la distance deja
	 * parcourue sont gardes : on ne contourne pas le plafond. Sans effet si le saignement
	 * tourne deja, si le plafond est atteint ou sans TypePreuveSang.
	 */
	UFUNCTION(BlueprintCallable, Category = "Saignement")
	void Reprendre();

	/** Vrai tant que l'objet peut encore saigner (pas range, plafond non atteint). */
	UFUNCTION(BlueprintPure, Category = "Saignement")
	bool EstActif() const { return bActif; }

	/** Nombre de taches deja creees par cet objet. */
	UFUNCTION(BlueprintPure, Category = "Saignement")
	int32 GetNombreTachesCreees() const { return NombreTachesCreees; }

	/** Chemin parcouru depuis la derniere tache (cm). */
	UFUNCTION(BlueprintPure, Category = "Saignement")
	float GetDistanceDepuisDerniereTache() const { return DistanceParcourue; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Minuterie qui se repete : appelle Mesurer. */
	FTimerHandle MinuterieMesure;

	/** Faux apres Arreter ou au plafond. */
	bool bActif = true;

	int32 NombreTachesCreees = 0;

	/** Chemin parcouru depuis la derniere tache (cm). */
	float DistanceParcourue = 0.0f;

	/** Position de l'objet a la mesure precedente. */
	FVector DernierePosition = FVector::ZeroVector;

	/** Minuterie : ajoute le chemin parcouru ; au-dela de DistanceEntreTaches, une tache. */
	void Mesurer();

	/** Cherche le sol sous l'objet et y cree une tache. Faux si pas de sol (objet en l'air). */
	bool CreerTache();
};
