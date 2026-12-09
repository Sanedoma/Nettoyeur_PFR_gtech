#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EvidenceTypes.h"
#include "EvidenceTypeDataAsset.generated.h"

class AActor;

/**
 * Type de preuve (T005, catalogue des preuves §3) : description d'une famille
 * de preuve, reglee une fois dans l'editeur et partagee par tous les acteurs
 * de ce type (DA_TypePreuve_Sang, DA_TypePreuve_Empreinte...).
 *
 * Donnee seulement : aucun code ici. Un UEvidenceComponent qui pointe vers ce
 * type en recopie la famille, le nom, la gravite et la visibilite au debut de
 * la partie ; UEvidenceSubsystem::CreerPreuve fait apparaitre ClasseAApparaitre.
 * Les outils compatibles arriveront en T006 (avec la classe outil).
 */
UCLASS(BlueprintType)
class NETTOYEUR_API UEvidenceTypeDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Famille large, utilisee par les regles de code (GDD §5.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve")
	EEvidenceType Famille = EEvidenceType::Sang;

	/** Nom montre au joueur (tableau du van, ecran de resultat). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve")
	FText NomAffiche;

	/** Courte description pour le tableau du van (T008). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve", meta = (MultiLine = true))
	FText Description;

	/**
	 * Importance dans le score (GDD §5.4 : sang 2, corps 4...). Une preuve peut
	 * la remplacer par la sienne (bSurchargerGravite sur son UEvidenceComponent).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve",
		meta = (ClampMin = "0.0", UIMax = "10.0"))
	float GraviteParDefaut = 1.0f;

	/** Ce qu'il faut pour voir la preuve (GDD §5.5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve")
	EEvidenceVisibilite Visibilite = EEvidenceVisibilite::Directe;

	/**
	 * Acteur que CreerPreuve fait apparaitre pour ce type (ex. BP_PreuveNettoyable
	 * en attendant les decals de T011). Vide = ce type ne peut pas etre cree en jeu.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve|Creation en jeu")
	TSubclassOf<AActor> ClasseAApparaitre;
};
