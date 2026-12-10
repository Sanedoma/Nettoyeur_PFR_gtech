#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EtatCorpsDataAsset.generated.h"

/**
 * Etat d'un corps (T009, D029) : poignarde, decapite, demembre, cloue...
 * Regle une fois dans l'editeur (DA_EtatCorps_*) et reference par ACorps.
 *
 * Donnee seulement (comme UEvidenceTypeDataAsset) : ACorps le lit au debut de
 * la partie (et dans l'editeur, pour montrer l'apparence tout de suite). Le
 * corps ne modifie JAMAIS ce Data Asset en jeu : il recopie bCloue dans sa
 * propre variable (un Data Asset est partage par tous les corps de cet etat).
 *
 * Les parties du corps (tete, bras...) ne sont PAS creees par l'etat : le level
 * design les place a la main (D029). Un corps decapite et sa tete posee ailleurs
 * sont donc deux acteurs que le level designer accorde lui-meme.
 */
UCLASS(BlueprintType)
class NETTOYEUR_API UEtatCorpsDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Nom montre au joueur et dans les logs (ex. « Décapité »). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps")
	FText NomAffiche;

	/** Courte description (tableau, plus tard). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps", meta = (MultiLine = true))
	FText Description;

	/**
	 * Vrai = cloue au sol (la « crucifixion » du developpeur) : le corps ne bouge
	 * pas (physique coupee), refuse d'etre traine et d'entrer dans la housse tant
	 * qu'on ne l'a pas decroche au pied-de-biche (ACorps::Decrocher).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps")
	bool bCloue = false;

	/**
	 * Gravite ajoutee a celle du type de preuve du corps (DA_TypePreuve_Corps, 10).
	 * Ex. 2 pour un corps demembre : 10 + 2 = 12. 0 = pas de changement.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps",
		meta = (ClampMin = "0.0", UIMax = "10.0"))
	float GraviteSupplementaire = 0.0f;

	/** Apparence du proxy : la tete est-elle la ? (faux = decapite) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps|Apparence")
	bool bTeteVisible = true;

	/** Apparence du proxy : les deux bras sont-ils la ? (faux = demembre) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps|Apparence")
	bool bBrasVisibles = true;

	/** Apparence du proxy : les deux jambes sont-elles la ? (faux = demembre) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Etat du corps|Apparence")
	bool bJambesVisibles = true;
};
