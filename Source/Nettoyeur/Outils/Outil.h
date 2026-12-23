#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Outil.generated.h"

class UEvidenceComponent;
class UInteractionProfileComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;
class UToolDataAsset;

/** Ou se trouve l'outil (T006). */
UENUM(BlueprintType)
enum class EEtatOutil : uint8
{
	/** Pose dans le monde : physique active, visible, ramassable (F). */
	AuSol  UMETA(DisplayName = "Au sol"),
	/** Dans un emplacement de la ceinture, pas en main : cache, sans collision. */
	Range  UMETA(DisplayName = "Rangé"),
	/** Tenu devant la camera : visible, sans collision ni physique. */
	EnMain UMETA(DisplayName = "En main")
};

/**
 * Outil de nettoyage physique (eponge, serpillere, chiffon...) : un mesh qui
 * simule la physique quand il est pose, et une reference vers son Data Asset
 * (DonneesOutil) qui porte nom, icone, poids, efficacite et souillure.
 *
 * Ramassage : par le systeme d'interaction existant. Le profil de l'outil
 * autorise l'interaction Ramasser ; le prompt l'affiche comme les autres, et
 * la touche F appelle UInventaireComponent::RamasserOutilVise, qui lit la
 * cible de la visee unique (UInteractionComponent).
 *
 * L'acteur ne decide rien seul : c'est UInventaireComponent qui l'appelle
 * (Ranger, PrendreEnMain, Poser). Seule exception : Souiller, appele par le
 * nettoyage quand l'outil essuie du sang.
 *
 * T014 : Ranger, PrendreEnMain et Poser sont virtuelles ; AOutilLampeUV y regle sa lumiere.
 */
UCLASS()
class NETTOYEUR_API AOutil : public AActor
{
	GENERATED_BODY()

public:
	AOutil();

	/** Mesh de l'outil, composant racine. Simule la physique quand l'outil est au sol. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outil")
	TObjectPtr<UStaticMeshComponent> MeshOutil;

	/** Interactions autorisees : Ramasser (ajoute par le constructeur). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outil")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Donnees de l'outil (DA_Outil_*). Sans elles, l'outil se ramasse mais ne nettoie rien de plus que les mains. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil")
	TObjectPtr<UToolDataAsset> DonneesOutil;

	/**
	 * Position de l'outil en main, dans le repere de la camera (cm) :
	 * X = vers l'avant, Y = vers la droite, Z = vers le haut.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|En main")
	FVector DecalageEnMain = FVector(45.f, 25.f, -25.f);

	/** Orientation de l'outil en main, par rapport a la camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|En main")
	FRotator RotationEnMain = FRotator::ZeroRotator;

	/**
	 * Couleur de l'outil quand il est completement souille (intensite 1).
	 * Entre 0 et 1, la teinte passe progressivement de la couleur d'origine a celle-ci.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Souillure")
	FLinearColor CouleurSouillure = FLinearColor(0.35f, 0.0f, 0.0f);

	/**
	 * Nom du parametre de couleur (Vector) du materiau de l'outil. « Color » pour
	 * BasicShapeMaterial ; a changer si l'art livre un materiau avec un autre nom.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outil|Souillure")
	FName NomParametreCouleur = TEXT("Color");

	/** Au sol, rangé ou en main. */
	UFUNCTION(BlueprintPure, Category = "Outil")
	EEtatOutil GetEtat() const { return Etat; }

	/** Preuve « outil souille » portee par l'outil (nullptr tant qu'il n'a pas essuye de sang). */
	UFUNCTION(BlueprintPure, Category = "Outil|Souillure")
	UEvidenceComponent* GetPreuveSouillure() const;

	/**
	 * Range l'outil dans la ceinture : physique et collision coupees, attache a
	 * Support (la camera du joueur) pour voyager avec lui, cache.
	 */
	virtual void Ranger(USceneComponent* Support);

	/** Met l'outil en main : attache a Support (camera) au DecalageEnMain, visible, sans collision. */
	virtual void PrendreEnMain(USceneComponent* Support);

	/** Detache l'outil et le pose a Position : visible, collision et physique retrouvees. */
	virtual void Poser(const FVector& Position, const FRotator& Rotation);

	/**
	 * Appele par le nettoyage apres un essuyage de sang avec cet outil.
	 * Si DonneesOutil->bDevientSouille : au premier appel, ajoute a l'outil une
	 * preuve (type TypePreuveSouillure, creee par le joueur) ; ensuite, augmente
	 * son intensite de IntensiteSouillureParEssuyage, jusqu'a 1. Sinon, rien.
	 */
	void Souiller();

protected:
	virtual void BeginPlay() override;

private:
	EEtatOutil Etat = EEtatOutil::AuSol;

	/** Preuve ajoutee a l'execution au premier essuyage de sang (voir Souiller). */
	UPROPERTY(Transient)
	TObjectPtr<UEvidenceComponent> PreuveSouillure;

	/** Copie modifiable du materiau (creee au premier essuyage de sang) pour teinter l'outil. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MateriauTeinte;

	/** Couleur d'origine lue sur le materiau, point de depart de la teinte. */
	FLinearColor CouleurOrigine = FLinearColor::White;

	/** Applique la teinte de souillure selon l'intensite de PreuveSouillure (apparence seulement). */
	void MettreAJourTeinte();

	/** Coupe physique et collision, puis attache l'outil a Support au decalage « en main ». */
	void AttacherA(USceneComponent* Support);
};
