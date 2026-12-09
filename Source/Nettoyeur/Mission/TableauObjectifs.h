#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TableauObjectifs.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UWidgetComponent;

/**
 * Tableau des objectifs pose au point de depart (T007, D024) : un panneau (mesh)
 * et un ecran (UWidgetComponent) qui affiche un widget UMG DANS le monde, comme
 * une affiche. Le contenu (nom, briefing, objectifs, chrono) est gere par
 * UWidgetTableauObjectifs ; dans le Blueprint, on choisit WBP_Tableau comme
 * Widget Class du composant Ecran.
 *
 * Racine vide : le panneau et l'ecran ont chacun leur echelle, sans se deformer
 * l'un l'autre. Face avant du tableau = axe X de l'acteur (fleche rouge).
 */
UCLASS()
class NETTOYEUR_API ATableauObjectifs : public AActor
{
	GENERATED_BODY()

public:
	ATableauObjectifs();

	/** Point de pivot de l'acteur (au centre du tableau). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tableau")
	TObjectPtr<USceneComponent> Racine;

	/** Planche du tableau (cube du moteur aplati par defaut). Bloque le joueur et la visee. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tableau")
	TObjectPtr<UStaticMeshComponent> Panneau;

	/** Ecran : affiche le widget du tableau (Widget Class = WBP_Tableau, Space = World). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tableau")
	TObjectPtr<UWidgetComponent> Ecran;
};
