#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PersonnageNettoyeur.generated.h"

// Déclarations anticipées (dette n° 15) : le .h ne manipule que des pointeurs,
// les #include complets sont dans PersonnageNettoyeur.cpp.
class UInputAction;
class UInputComponent;
class UInteractionComponent;
class UInventaireComponent;
class UPhysicsHandleComponent;
class UTrajectoireLancerComponent;
class UWidgetCeinture;
struct FInputActionValue;

UCLASS()
class NETTOYEUR_API APersonnageNettoyeur : public ACharacter
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	/** Affichage de l'arc du lancer visé (points + marqueur d'impact), piloté par InteractionComponent. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UTrajectoireLancerComponent> TrajectoireLancer;

	/** Ceinture d'outils (T006) : emplacements, outil en main, poids. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outils")
	TObjectPtr<UInventaireComponent> Inventaire;

	/**
	 * Barre de la ceinture (WBP_Ceinture, enfant de UWidgetCeinture), créée et mise à
	 * l'écran par le C++ quand le joueur prend le contrôle. Vide = pas de barre.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Interface")
	TSubclassOf<UWidgetCeinture> ClasseWidgetCeinture;

	/** Touche F : ramasser l'outil visé (IA_RamasserOutil). Liée en C++, sortie Started. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionRamasserOutil;

	/** Touche G : lâcher l'outil en main (IA_LacherOutil). Liée en C++, sortie Started. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionLacherOutil;

	/**
	 * Touches 1 à 4 : une action par emplacement, dans l'ordre (case 0 = emplacement 1 :
	 * IA_Emplacement1, IA_Emplacement2...). Liées en C++, sortie Started.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TArray<TObjectPtr<UInputAction>> ActionsEmplacements;

	/**
	 * Molette (IA_PuissanceLancer, Axis1D) : liée en C++ à UtiliserMolette, sortie
	 * Triggered (une valeur par cran). Remplace le bloc molette du graphe Blueprint.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionMolette;

	APersonnageNettoyeur();

	/**
	 * Aiguillage de la molette (T006, une seule fonction) : en mode lancer armé, règle
	 * la puissance (UInteractionComponent::AjusterPuissanceLancer, inchangée) ; sinon
	 * change d'outil en main (cran vers le haut = emplacement précédent, vers le bas =
	 * suivant). ValeurMolette : +1 / -1 par cran.
	 */
	UFUNCTION(BlueprintCallable, Category = "Outils")
	void UtiliserMolette(float ValeurMolette);

protected:
	/** Refuse le saut tant qu'un objet est tenu. */
	virtual bool CanJumpInternal_Implementation() const override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Appelée quand un contrôleur prend (ou quitte) le personnage : crée la barre si besoin. */
	virtual void NotifyControllerChanged() override;

	/** Branche les touches des outils (F, G, 1 à 4, molette) sur les fonctions C++. */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	/** Barre de la ceinture affichée à l'écran (nullptr tant qu'elle n'est pas créée). */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetCeinture> WidgetCeinture;

	/** Crée WidgetCeinture et l'ajoute à l'écran, une seule fois, pour un joueur local. */
	void CreerWidgetCeinture();

	// Fonctions appelées par les touches (voir SetupPlayerInputComponent).
	void EntreeRamasserOutil();
	void EntreeLacherOutil();
	void EntreeEmplacement(int32 Index);
	void EntreeMolette(const FInputActionValue& Valeur);
};
