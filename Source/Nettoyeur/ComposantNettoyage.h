#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ComposantNettoyage.generated.h"

class AActor;
class APreuveNettoyable;
class UInteractionComponent;
class UInventaireComponent;
class UToolDataAsset;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnProgressionNettoyageChanged,
	float,
	Progression
);

/**
 * Nettoyage des preuves visées. Ne vise pas lui-même : il lit la cible de
 * l'UInteractionComponent du même acteur au moment de l'appui.
 * Une cible est nettoyable si son profil d'interactions autorise Wipe ET si un
 * essuyage a un effet (voir TrouverPreuveEssuyable, règle partagée avec le prompt).
 * T006 : il faut en plus l'outil en main compatible avec le type de la preuve
 * (EstOutilCompatible, même règle pour l'appui sur E et pour le prompt).
 * Le prompt n'est plus piloté ici : UWidgetInteraction écoute directement la visée.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NETTOYEUR_API UComposantNettoyage : public UActorComponent
{
	GENERATED_BODY()

public:
	UComposantNettoyage();

	/**
	 * Widget du prompt, donné par le Blueprint via DefinirWidgetInteraction.
	 * Simple référence conservée : le C++ ne l'utilise plus (voir UWidgetInteraction).
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Interface")
	TObjectPtr<UUserWidget> WidgetInteraction;

	UPROPERTY(BlueprintAssignable, Category = "Nettoyage")
	FOnProgressionNettoyageChanged OnProgressionNettoyageChanged;

	/** Écrit la progression dans le journal (Output Log) à chaque essuyage. Faux par défaut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Debug")
	bool bAfficherDebug = false;

	/**
	 * Touche E : essuie la cible visée si son profil autorise Wipe ET si l'outil en
	 * main est compatible (EstOutilCompatible). Avec un outil, l'essuyage retire la
	 * ProgressionParEssuyage de l'outil ; à mains nues, celle de la preuve. Un outil
	 * qui essuie une preuve de la famille Sang est sali (AOutil::Souiller).
	 * Mauvais outil ou mains vides alors qu'un outil est requis : rien.
	 */
	UFUNCTION(BlueprintCallable, Category = "Nettoyage")
	void TenterNettoyage();

	/**
	 * Mémorise le widget du prompt. Gardée pour ne pas casser le nœud du Blueprint
	 * du personnage ; le widget se met désormais à jour tout seul.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interface")
	void DefinirWidgetInteraction(UUserWidget* Widget);

	/**
	 * Règle unique « E : Nettoyer a-t-il un effet sur cette cible ? », utilisée par
	 * TenterNettoyage ET par le prompt (UWidgetInteraction) : le prompt ne propose
	 * Nettoyer que si l'appui fera quelque chose.
	 * Renvoie la preuve si Cible autorise Wipe dans son profil, est une
	 * APreuveNettoyable et PeutEtreEssuyee() ; sinon nullptr (Cible nulle comprise).
	 */
	static APreuveNettoyable* TrouverPreuveEssuyable(AActor* Cible);

	/**
	 * Règle unique « cet outil permet-il d'essuyer cette preuve ? » (T006), utilisée
	 * par TenterNettoyage ET par le prompt. Vrai si :
	 * - la preuve n'a pas de type (TypePreuve vide) : mains nues, comme avant T006 ;
	 * - ou son type n'a aucun outil dans OutilsCompatibles : aucun outil requis ;
	 * - ou Outil (le Data Asset de l'outil en main) est dans cette liste.
	 * Outil = nullptr signifie « mains vides ». Preuve nulle : faux.
	 */
	UFUNCTION(BlueprintPure, Category = "Nettoyage|Outils")
	static bool EstOutilCompatible(const APreuveNettoyable* Preuve, const UToolDataAsset* Outil);

	/**
	 * Noms des outils compatibles avec la preuve, joints par « ou »
	 * (ex. « Éponge ou Serpillière »). Vide si aucun outil n'est requis.
	 */
	UFUNCTION(BlueprintPure, Category = "Nettoyage|Outils")
	static FText DecrireOutilsRequis(const APreuveNettoyable* Preuve);

protected:
	virtual void BeginPlay() override;

private:
	/** Composant de visée du même acteur, trouvé une seule fois au BeginPlay. */
	UPROPERTY(Transient)
	TObjectPtr<UInteractionComponent> ComposantInteraction;

	/** Ceinture du même acteur (outil en main), trouvée une seule fois au BeginPlay. Sans elle : mains vides. */
	UPROPERTY(Transient)
	TObjectPtr<UInventaireComponent> Inventaire;
};
