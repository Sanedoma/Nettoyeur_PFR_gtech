#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EvidenceTypes.h"
#include "EvidenceTypeDataAsset.generated.h"

class AActor;
class UToolDataAsset;

/**
 * Type de preuve (T005, catalogue des preuves §3) : description d'une famille
 * de preuve, reglee une fois dans l'editeur et partagee par tous les acteurs
 * de ce type (DA_TypePreuve_Sang, DA_TypePreuve_Empreinte...).
 *
 * Donnee seulement : aucun code ici. Un UEvidenceComponent qui pointe vers ce
 * type en recopie la famille, le nom, la gravite et la visibilite au debut de
 * la partie ; UEvidenceSubsystem::CreerPreuve fait apparaitre ClasseAApparaitre.
 * T006 : OutilsCompatibles dit quels outils permettent de nettoyer ce type.
 * T008 : bEvacuableSeul dit si une preuve de ce type peut etre jetee dehors seule.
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

	/**
	 * Outils qui permettent de nettoyer ce type de preuve (T006), ex. Sang :
	 * Eponge, Serpillere. LISTE VIDE = aucun outil requis : on nettoie a mains
	 * nues (comme une preuve sans type). Regle lue par
	 * UComposantNettoyage::EstOutilCompatible.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve|Outils")
	TArray<TObjectPtr<UToolDataAsset>> OutilsCompatibles;

	/**
	 * T008 (D027) : vrai = une preuve de ce type peut etre evacuee SEULE, jetee ou
	 * posee dehors (AZoneDehors). Faux = elle est refusee (message a l'ecran) :
	 * le corps et ses parties ne sortent que dans la housse (T009). Vrai par defaut,
	 * donc les types deja crees (sang, empreinte, outil souille) ne changent pas.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve|Evacuation")
	bool bEvacuableSeul = true;
};
