#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "ComposantTracesJoueur.generated.h"

class ACharacter;
class UEvidenceComponent;
class UEvidenceTypeDataAsset;
class UInteractionComponent;
class UInventaireComponent;
class UPhysicsHandleComponent;
class UPrimitiveComponent;
struct FHitResult;

/**
 * Ce que le joueur laisse derriere lui (T015, D047) :
 *
 * - PAS : marcher au sol sur une tache de sang active charge les semelles ; les
 *   NombrePas pas suivants, hors du sang, laissent une trace, chacune plus pale.
 *   Pas de Tick : une minuterie mesure le chemin parcouru (comme UComposantSaignement).
 * - EMPREINTES : porter ou tirer un objet sans gants y colle une empreinte UV, a
 *   l'endroit vise, une seule active par objet. Declenche par OnHoldChanged.
 *
 * Chaque trace est une vraie preuve (UEvidenceSubsystem::CreerPreuve, origine Joueur).
 * L'etat « gants mis » est dans UInventaireComponent.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UComposantTracesJoueur : public UActorComponent
{
	GENERATED_BODY()

public:
	UComposantTracesJoueur();

	/** Type des traces de pas (DA_TypePreuve_TracePas). Vide = pas de traces (Warning au debut). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas")
	TObjectPtr<UEvidenceTypeDataAsset> TypePreuveTracePas;

	/** Chemin (cm) entre deux pas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas",
		meta = (ClampMin = "20.0", ClampMax = "200.0", Units = "cm"))
	float DistanceEntrePas = 70.0f;

	/** Nombre de pas laisses apres avoir quitte le sang. Intensites avec 6 : 1 ; 0,83 ; 0,67 ; 0,5 ; 0,33 ; 0,17. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas", meta = (ClampMin = "0", ClampMax = "30"))
	int32 NombrePas = 6;

	/** Ecart (cm) entre l'axe de la marche et chaque pied. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas",
		meta = (ClampMin = "0.0", ClampMax = "30.0", Units = "cm"))
	float EcartPied = 9.0f;

	/** Plafond de traces de pas creees pendant toute la partie (meme nettoyees ensuite). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas", meta = (ClampMin = "0", UIMax = "200"))
	int32 MaxTracesPas = 40;

	/** Delai (s) entre deux mesures du chemin parcouru. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Pas",
		meta = (ClampMin = "0.02", ClampMax = "0.2", Units = "s"))
	float IntervalleMesure = 0.05f;

	/** Type des empreintes de main (DA_TypePreuve_Empreinte). Vide = pas d'empreintes (Warning au debut). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traces|Empreintes")
	TObjectPtr<UEvidenceTypeDataAsset> TypePreuveEmpreinte;

	/** Pas encore a laisser : 0 = semelles propres. */
	UFUNCTION(BlueprintPure, Category = "Traces")
	int32 GetPasRestants() const { return PasRestants; }

	/** Traces de pas creees depuis le debut de la partie. */
	UFUNCTION(BlueprintPure, Category = "Traces")
	int32 GetNombreTracesPas() const { return NombreTracesPas; }

	/** Etat des semelles et des gants, puis chaque trace du joueur, dans l'Output Log (commande Nettoyeur.Traces). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Traces|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Personnage;

	UPROPERTY(Transient)
	TObjectPtr<UInteractionComponent> Interaction;

	UPROPERTY(Transient)
	TObjectPtr<UPhysicsHandleComponent> Poignee;

	UPROPERTY(Transient)
	TObjectPtr<UInventaireComponent> Inventaire;

	FTimerHandle MinuterieMesure;

	/** Position des pieds a la mesure precedente, et s'ils touchaient le sol. */
	FVector PiedsPrecedents = FVector::ZeroVector;
	bool bEtaitAuSol = false;

	int32 PasRestants = 0;
	int32 NombreTracesPas = 0;

	/** Chemin (cm) parcouru depuis le dernier pas, ou depuis le dernier contact avec le sang. */
	double DistanceDepuisPas = 0.0;

	/** Pied du prochain pas. */
	bool bPiedGauche = true;

	/** Derniere empreinte laissee sur chaque objet. */
	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<UEvidenceComponent>> EmpreintesParObjet;

	/** Minuterie : sang sous les pieds ? sinon, pose les pas du chemin parcouru. */
	void MesurerMarche();

	/** Vrai si une tache de sang active touche le chemin Depart -> Arrivee des pieds. */
	bool MarcheDansSang(const FVector& Depart, const FVector& Arrivee) const;

	/** Use un pas de sang ; laisse une trace si le sol le permet. */
	void FairePas(const FVector& Position, const FVector& Direction);

	/** Sol sous Point. Faux s'il n'y en a pas, ou si un objet est pose la. */
	bool TrouverSol(const FVector& Point, FHitResult& OutSol) const;

	/** Abonnee a OnHoldChanged : objet saisi sans gants -> empreinte. */
	UFUNCTION()
	void GererTenue(bool bTientObjet);

	void LaisserEmpreinte(UPrimitiveComponent& Tenu);

	/** Point de Tenu que le joueur regarde (ou le plus proche de son regard). */
	bool TrouverPointVise(UPrimitiveComponent& Tenu, FHitResult& OutPoint, FVector& OutRegard) const;

	/** Abonnee a OnDestroyed d'un objet marque : ses empreintes disparaissent avec lui. */
	UFUNCTION()
	void GererObjetDetruit(AActor* Objet);
};
