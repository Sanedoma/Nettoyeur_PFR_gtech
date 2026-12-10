#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Corps.generated.h"

class UBoxComponent;
class UComposantSaignement;
class UEtatCorpsDataAsset;
class UEvidenceComponent;
class UInteractionProfileComponent;
class UStaticMeshComponent;
class UToolDataAsset;

/** Categorie de log du corps, des parties et de la housse (filtre « LogCorps » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogCorps, Log, All);

/**
 * Le corps (T009, D029) : un PROXY simple, sans squelette ni ragdoll (GDD §8).
 *
 * - Un seul corps physique : CorpsPhysique, une boite invisible (UBoxComponent,
 *   racine) qui simule la physique (≈ 70 kg) et que la visee touche.
 * - Des formes de base decoratives, sans collision, attachees a la boite :
 *   tronc, tete, deux bras, deux jambes, et deux clous (visibles si cloue).
 *   Leur visibilite vient de l'etat (DA_EtatCorps_*) : decapite = pas de tete...
 * - Une preuve (UEvidenceComponent, DA_TypePreuve_Corps : famille Corps, gravite 10,
 *   non evacuable seule) ; l'etat peut ajouter de la gravite.
 * - Le sang qui coule quand on le deplace (UComposantSaignement).
 * - Profil [Pull, Decrocher] : on le traine avec R ; s'il est cloue, R est refuse
 *   (« Il est cloue au sol ») et on le decroche au pied-de-biche (E, 3 appuis).
 *
 * Il entre dans la housse (AHousse) s'il n'est pas cloue ; dehors, il est refuse
 * seul (zone Dehors, T008).
 */
UCLASS()
class NETTOYEUR_API ACorps : public AActor
{
	GENERATED_BODY()

public:
	ACorps();

	/** Le seul corps physique : boite invisible (racine), demi-taille dans Box Extent. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UBoxComponent> CorpsPhysique;

	/** Formes decoratives (sans collision). Taille, position et materiau reglables dans le Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> Tronc;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> Tete;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> BrasGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> BrasDroit;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> JambeGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> JambeDroite;

	/** Clous plantes dans les mains : visibles seulement tant que le corps est cloue. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> ClouGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps|Proxy")
	TObjectPtr<UStaticMeshComponent> ClouDroit;

	/** Interactions : Pull et Decrocher (ajoutees par le constructeur). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Preuve du corps : regler Type Preuve = DA_TypePreuve_Corps (composant ComposantPreuve). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps")
	TObjectPtr<UEvidenceComponent> ComposantPreuve;

	/** Sang qui coule quand on le deplace hors de la housse (regler Type Preuve Sang). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Corps")
	TObjectPtr<UComposantSaignement> Saignement;

	/** Etat du corps (DA_EtatCorps_*) : apparence, cloue, gravite en plus. Vide = entier, libre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps")
	TObjectPtr<UEtatCorpsDataAsset> EtatCorps;

	/** Masse du corps physique (kg), imposee au debut de la partie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps",
		meta = (ClampMin = "1.0", UIMax = "150.0", Units = "kg"))
	float MasseKg = 70.0f;

	/** Outil qui permet de decrocher un corps cloue (DA_Outil_PiedDeBiche). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps|Decrocher")
	TObjectPtr<UToolDataAsset> OutilDecrocher;

	/** Progression ajoutee par appui sur E (0,34 = 3 appuis). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps|Decrocher",
		meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float ProgressionParAppui = 0.34f;

	/** Message quand on essaie de le trainer (R) alors qu'il est cloue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps|Textes")
	FText TexteCloue;

	/** Message et ligne du prompt quand on veut decrocher sans le bon outil en main. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corps|Textes")
	FText TexteOutilManquant;

	/** Vrai tant que le corps est cloue au sol (recopie de l'etat au debut, faux une fois decroche). */
	UFUNCTION(BlueprintPure, Category = "Corps")
	bool EstCloue() const { return bCloue; }

	/** Avancement du decrochage, de 0 a 1 (barre du prompt). */
	UFUNCTION(BlueprintPure, Category = "Corps|Decrocher")
	float GetProgressionDecrochage() const { return ProgressionDecrochage; }

	/** Vrai si Outil (Data Asset de l'outil en main, nullptr = mains vides) permet de decrocher. */
	UFUNCTION(BlueprintPure, Category = "Corps|Decrocher")
	bool EstOutilDecrocher(const UToolDataAsset* Outil) const;

	/**
	 * Touche E sur le corps cloue : un appui de decrochage. Utilisateur = le joueur
	 * (on lit l'outil en main de sa ceinture). Sans le bon outil : message
	 * TexteOutilManquant, rien ne change. A 100 % : le corps est decroche et
	 * redevient physique (traînable). Renvoie vrai si l'appui a compte.
	 */
	UFUNCTION(BlueprintCallable, Category = "Corps|Decrocher")
	bool Decrocher(AActor* Utilisateur);

	/** Decroche tout de suite, sans outil (commande Nettoyeur.TestDecrocher). */
	UFUNCTION(BlueprintCallable, Category = "Corps|Debug")
	void ForcerDecrochage();

	/** Vrai si le corps est range dans une housse (sa preuve est a l'emplacement Contenant). */
	UFUNCTION(BlueprintPure, Category = "Corps")
	bool EstDansHousse() const;

	/** Ecrit l'etat du corps dans l'Output Log (commande Nettoyeur.Corps). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Corps|Debug")
	void LoguerEtat() const;

protected:
	/** Dans l'editeur aussi (placement, changement d'etat) : montre tout de suite l'apparence de l'etat. */
	virtual void OnConstruction(const FTransform& Transform) override;

	virtual void BeginPlay() override;

private:
	/** Copie de EtatCorps->bCloue : le Data Asset partage n'est jamais modifie en jeu. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Corps")
	bool bCloue = false;

	/** 0..1 : avancement du decrochage. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Corps|Decrocher")
	float ProgressionDecrochage = 0.0f;

	/** Visibilite des formes selon l'etat (tete, bras, jambes) et des clous selon bCloue. */
	void AppliquerApparence();

	/** Fin du decrochage : plus cloue, clous caches, physique rallumee. */
	void TerminerDecrochage();

	/** Ajoute GraviteSupplementaire de l'etat a la preuve, AVANT son enregistrement. */
	void AppliquerGraviteEtat();
};
