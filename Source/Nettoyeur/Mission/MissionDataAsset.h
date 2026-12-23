#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MissionDataAsset.generated.h"

class UWorld;

/**
 * Description d'une mission (T007) : textes du tableau des objectifs, duree
 * du chrono, seuil de reussite et niveau du menu ou revenir. Donnee seulement,
 * comme les types de preuve et d'outil ; un AConfigMission pose dans le niveau
 * de mission pointe vers ce Data Asset (DA_Mission_Maison).
 */
UCLASS(BlueprintType)
class NETTOYEUR_API UMissionDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Nom affiche en haut du tableau des objectifs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	FText NomMission;

	/** Quelques phrases de contexte, affichees sous le nom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission", meta = (MultiLine = true))
	FText Briefing;

	/** Objectifs affiches en liste sur le tableau (texte seulement, rien n'est coche en T007). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission")
	TArray<FText> Objectifs;

	/** Duree de la phase Nettoyage (chrono), en secondes. 480 = 8 min. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Regles",
		meta = (ClampMin = "10.0", UIMax = "1800.0", Units = "s"))
	float DureeNettoyage = 480.0f;

	/**
	 * T013 (D043) : suspicion maximale, en POINTS, pour reussir : succes si la somme
	 * gravite x intensite des preuves vues par la police est <= ce seuil et que le
	 * joueur n'est pas arrete. 13 = environ 25 % des 53 points de L_Maison.
	 * Nouveau nom (avant : SeuilReussite, en %) : une ancienne valeur enregistree
	 * dans un Data Asset est ignoree au lieu d'etre relue comme des points.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Regles",
		meta = (ClampMin = "0.0", UIMax = "100.0"))
	float SeuilSuspicion = 13.0f;

	/**
	 * T015 (D047) : le joueur porte des gants des le debut, il ne laisse donc aucune
	 * empreinte. Utile tant que le niveau n'a ni gants ni lampe UV (L_Maison, jusqu'a T019).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Regles",
		meta = (DisplayName = "Le joueur commence avec des gants"))
	bool bCommencerAvecGants = false;

	/** Niveau du menu principal, ouvert par « Retour au menu » (ex. L_MenuPrincipal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Niveaux")
	TSoftObjectPtr<UWorld> NiveauMenu;
};
