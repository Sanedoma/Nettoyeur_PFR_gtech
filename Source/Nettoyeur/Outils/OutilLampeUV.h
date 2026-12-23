#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Outil.h"
#include "OutilLampeUV.generated.h"

class UEvidenceComponent;
class USpotLightComponent;

/**
 * Lampe UV (T014, D046) : un outil de la ceinture qui eclaire au lieu de nettoyer.
 *
 * Allumee (clic gauche, en main), elle cherche 10 fois par seconde les preuves
 * « UV seulement » dans son faisceau (cone, portee, sans mur entre les deux) :
 * elles deviennent decouvertes, et restent marquees « sous la lampe » tant que le
 * faisceau les touche. L'apparence suit dans l'acteur de la preuve.
 *
 * Elle s'eteint quand elle est rangee ou lachee. Pas de batterie.
 */
UCLASS()
class NETTOYEUR_API AOutilLampeUV : public AOutil
{
	GENERATED_BODY()

public:
	AOutilLampeUV();

	/**
	 * Lumiere visible du faisceau. Couleur, intensite et cone interieur se reglent ici.
	 * Sa portee (Attenuation Radius) et son cone exterieur sont imposes au debut de la
	 * partie par PorteeFaisceau (x 1,5, pour rester visible jusqu'au bout) et DemiAngleFaisceau.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Lampe UV")
	TObjectPtr<USpotLightComponent> LumiereUV;

	/** Distance maximale (cm) ou la lampe trouve une preuve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lampe UV",
		meta = (ClampMin = "50.0", ClampMax = "2000.0", Units = "cm"))
	float PorteeFaisceau = 400.0f;

	/** Demi-angle du faisceau (degres) : 20 = 40 degres d'ouverture en tout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lampe UV",
		meta = (ClampMin = "2.0", ClampMax = "60.0"))
	float DemiAngleFaisceau = 20.0f;

	/** Temps entre deux recherches de preuves quand la lampe est allumee (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lampe UV",
		meta = (ClampMin = "0.03", ClampMax = "1.0", Units = "s"))
	float IntervalleDetection = 0.1f;

	/** Debug : dessine les rayons vers les preuves UV du faisceau (vert libre, rouge bloque). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lampe UV|Debug")
	bool bAfficherDebugFaisceau = false;

	UFUNCTION(BlueprintPure, Category = "Lampe UV")
	bool EstAllumee() const { return bAllumee; }

	/** Allume si la lampe est eteinte et EN MAIN, l'eteint sinon. */
	UFUNCTION(BlueprintCallable, Category = "Lampe UV")
	void Basculer();

	/** Eteint la lampe. Sans effet si elle l'est deja. */
	UFUNCTION(BlueprintCallable, Category = "Lampe UV")
	void Eteindre();

	virtual void Ranger(USceneComponent* Support) override;
	virtual void PrendreEnMain(USceneComponent* Support) override;
	virtual void Poser(const FVector& Position, const FRotator& Rotation) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool bAllumee = false;

	/** Minuterie qui se repete quand la lampe est allumee : appelle ChercherPreuves. */
	FTimerHandle MinuterieDetection;

	/** Preuves actuellement dans le faisceau (pointeurs faibles : une preuve peut etre detruite). */
	TArray<TWeakObjectPtr<UEvidenceComponent>> PreuvesEclairees;

	/** Trouve les preuves UV du faisceau, les marque, et oublie celles qui en sont sorties. */
	void ChercherPreuves();
};
