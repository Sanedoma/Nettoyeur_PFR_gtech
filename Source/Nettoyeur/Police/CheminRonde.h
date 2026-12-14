#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CheminRonde.generated.h"

class UBillboardComponent;

/**
 * Un point du chemin de ronde (T010). Position RELATIVE a l'acteur ACheminRonde :
 * deplacer le chemin deplace tous ses points. Le losange de chaque point se deplace
 * a la souris dans le viewport (meta MakeEditWidget), quand le chemin est selectionne.
 */
USTRUCT(BlueprintType)
struct FPointRonde
{
	GENERATED_BODY()

	/** Position du point, relative au chemin. Seuls X et Y comptent : le policier reste au sol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ronde", meta = (MakeEditWidget = true))
	FVector Position = FVector::ZeroVector;

	/** Vrai = le policier s'arrete ici et balaie la piece du regard (DureeArret du policier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ronde")
	bool bArret = false;
};

/**
 * Chemin de ronde d'un policier (T010, D031) : une liste de points places a la main.
 * Le policier (APolicier::Chemin) part de l'endroit ou il est pose (l'entree de la
 * maison), puis va en ligne droite au point 0, au point 1, etc. Pas de NavMesh.
 * Acteur invisible en jeu : seul l'icone de l'editeur le montre.
 */
UCLASS()
class NETTOYEUR_API ACheminRonde : public AActor
{
	GENERATED_BODY()

public:
	ACheminRonde();

	/** Points dans l'ordre de passage. Bouton + pour en ajouter, losanges a deplacer dans le viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ronde")
	TArray<FPointRonde> Points;

	/** Nombre de points. */
	UFUNCTION(BlueprintPure, Category = "Ronde")
	int32 GetNombrePoints() const { return Points.Num(); }

	/** Position du point Index dans le monde (origine du chemin si Index est invalide). */
	UFUNCTION(BlueprintPure, Category = "Ronde")
	FVector GetPositionMonde(int32 Index) const;

	/** Vrai si le point Index est un point d'arret (faux si Index est invalide). */
	UFUNCTION(BlueprintPure, Category = "Ronde")
	bool EstArret(int32 Index) const;

	/** Debug : dessine le chemin (lignes entre les points, spheres aux arrets) pendant Duree secondes. */
	void DessinerDebug(float Duree) const;

private:
#if WITH_EDITORONLY_DATA
	/** Icone visible seulement dans l'editeur, pour cliquer le chemin dans le viewport. */
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Icone;
#endif
};
