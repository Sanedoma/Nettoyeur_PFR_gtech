#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ToolDataAsset.generated.h"

class UEvidenceTypeDataAsset;
class UTexture2D;

/**
 * Type d'outil (T006) : description d'un outil de nettoyage, reglee une fois
 * dans l'editeur et partagee par tous les exemplaires de cet outil
 * (DA_Outil_Eponge, DA_Outil_Serpillere, DA_Outil_Chiffon...).
 *
 * Donnee seulement (comme UEvidenceTypeDataAsset) : l'acteur AOutil pointe
 * vers ce Data Asset ; l'inventaire, le nettoyage et la ceinture le lisent.
 * La compatibilite outil / preuve est rangee dans le TYPE DE PREUVE
 * (UEvidenceTypeDataAsset::OutilsCompatibles), pas ici.
 */
UCLASS(BlueprintType)
class NETTOYEUR_API UToolDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Nom montre au joueur (prompt « E : Nettoyer (Eponge) », ceinture). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil")
	FText NomAffiche;

	/** Image de la case de la ceinture. Vide = la case affiche le nom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil")
	TObjectPtr<UTexture2D> Icone;

	/**
	 * Poids de l'outil (kg). Additionne pour ralentir la marche (UInventaireComponent)
	 * et impose comme masse physique de l'outil pose au sol (AOutil::BeginPlay).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil",
		meta = (ClampMin = "0.0", UIMax = "20.0", Units = "kg"))
	float Poids = 0.5f;

	/**
	 * Intensite retiree a la preuve par un essuyage fait avec cet outil
	 * (0,25 = 4 essuyages). Remplace, pour cet outil, la valeur
	 * APreuveNettoyable::ProgressionParEssuyage utilisee a mains nues.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Nettoyage",
		meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float ProgressionParEssuyage = 0.25f;

	/** Vrai = essuyer une preuve de la famille Sang salit l'outil, qui devient lui-meme une preuve. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Souillure")
	bool bDevientSouille = false;

	/** Type de la preuve ajoutee a l'outil quand il se salit (ex. DA_TypePreuve_OutilSouille). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Souillure",
		meta = (EditCondition = "bDevientSouille"))
	TObjectPtr<UEvidenceTypeDataAsset> TypePreuveSouillure;

	/**
	 * Intensite ajoutee a la souillure de l'outil a chaque essuyage de sang
	 * (0,25 = l'outil est « plein » apres 4 essuyages). Plafonnee a 1.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Souillure",
		meta = (ClampMin = "0.01", ClampMax = "1.0", EditCondition = "bDevientSouille"))
	float IntensiteSouillureParEssuyage = 0.25f;

	/** NomAffiche, ou le nom de l'asset si NomAffiche est vide (oubli de reglage). */
	UFUNCTION(BlueprintPure, Category = "Outil")
	FText GetNomOutil() const
	{
		return NomAffiche.IsEmpty() ? FText::FromString(GetName()) : NomAffiche;
	}
};
