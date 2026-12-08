#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "TrajectoireLancerComponent.generated.h"

/**
 * Affichage de la trajectoire du lancer visé : une suite de petites sphères le long de l'arc
 * et un marqueur aplati au point d'impact, toutes dessinées comme INSTANCES d'un même mesh
 * (un seul composant, un seul appel de dessin).
 * Ce composant ne calcule rien : UInteractionComponent prédit la trajectoire et lui passe
 * les points (AfficherTrajectoire), ou lui demande de tout effacer (Masquer).
 * Mesh (Static Mesh) et matériau (Materials) se règlent dans les Détails du composant ;
 * mesh par défaut : /Engine/BasicShapes/Sphere. Pas de collision, pas d'ombre.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UTrajectoireLancerComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UTrajectoireLancerComponent(const FObjectInitializer& ObjectInitializer);

	/** Distance entre deux points de l'arc, mesurée le long de la courbe (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trajectoire", meta = (ClampMin = "5.0", ClampMax = "200.0", Units = "cm"))
	float EspacementPoints = 25.f;

	/** Diamètre d'un point de l'arc (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trajectoire", meta = (ClampMin = "0.5", ClampMax = "50.0", Units = "cm"))
	float TaillePoint = 4.f;

	/** Diamètre du marqueur d'impact (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trajectoire", meta = (ClampMin = "1.0", ClampMax = "200.0", Units = "cm"))
	float TailleMarqueur = 30.f;

	/** Épaisseur du marqueur d'impact, perpendiculaire à la surface touchée (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trajectoire", meta = (ClampMin = "0.1", ClampMax = "50.0", Units = "cm"))
	float EpaisseurMarqueur = 1.f;

	/** Nombre maximal de points sur l'arc (le marqueur d'impact n'est pas compté). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trajectoire", meta = (ClampMin = "2", ClampMax = "256"))
	int32 NombrePointsMax = 64;

	/**
	 * Affiche l'arc passant par PointsChemin (positions monde, dans l'ordre du vol), et le
	 * marqueur à PointImpact, orienté selon NormaleImpact, si bImpact est vrai.
	 */
	void AfficherTrajectoire(const TArray<FVector>& PointsChemin, bool bImpact,
		const FVector& PointImpact, const FVector& NormaleImpact);

	/** Efface l'arc et le marqueur. */
	void Masquer();

private:
	/** Transformations des instances, gardées d'une image à l'autre pour éviter une allocation par image. */
	TArray<FTransform> TransformsInstances;
};
