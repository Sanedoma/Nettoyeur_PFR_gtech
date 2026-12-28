#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SacPoubelle.generated.h"

class UBoxComponent;
class UComposantContenant;
class UComposantDepot;
class UInteractionProfileComponent;
class UStaticMeshComponent;

/**
 * Le sac poubelle (T016, D048) : un petit contenant qu'on porte (clic droit) et qu'on
 * lance. Ferme, il cache son contenu a la police ; jete ferme et plein dans une zone
 * Dehors, il disparait avec tout son contenu (AZoneDehors::EvacuerContenant).
 * Contrairement a la housse, il ne fuit pas et ne perd rien quand on le secoue.
 * Porte sans gants, il recoit une empreinte comme tout objet (T015).
 */
UCLASS()
class NETTOYEUR_API ASacPoubelle : public AActor
{
	GENERATED_BODY()

public:
	ASacPoubelle();

	/** Le sac (racine, physique). C'est un mesh et non une boite : l'empreinte de main se pose dessus. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UStaticMeshComponent> MeshSac;

	/** Le noeud : visible seulement quand le sac est ferme. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UStaticMeshComponent> MeshNoeud;

	/** L'ouverture : plaque sombre sur le dessus, visible seulement quand le sac est ouvert. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UStaticMeshComponent> MeshOuverture;

	/** Volume de depot (Trigger), en cm reels : il ignore l'echelle du mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UBoxComponent> ZoneDepot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UComposantDepot> Depot;

	/** Regles, limites et textes du sac. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UComposantContenant> Contenant;

	/** Interactions : Grab, Launch, Utiliser. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sac")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Masse physique du sac (kg). Le contenu ne compte que pour la vitesse du porteur (D037). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sac",
		meta = (ClampMin = "0.5", UIMax = "30.0", Units = "kg"))
	float MasseKg = 2.0f;

protected:
	virtual void BeginPlay() override;

private:
	/** Abonnee a Contenant->OnContenantChange : montre le noeud (ferme) ou l'ouverture (ouvert). */
	UFUNCTION()
	void MettreAJourApparence();
};
