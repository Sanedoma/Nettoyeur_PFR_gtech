#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PartieCorps.generated.h"

class UComposantSaignement;
class UEvidenceComponent;
class UInteractionProfileComponent;
class UStaticMeshComponent;

/**
 * Partie du corps (T009, D029) : tete, bras, jambe... eparpillee dans la maison.
 * Placee A LA MAIN par le level design (l'etat du corps ne la cree pas).
 *
 * - Objet physique saisissable et lancable : profil [Grab, Launch], comme le couteau.
 * - Une preuve (DA_TypePreuve_PartieCorps : famille Corps, gravite 4, non evacuable
 *   seule : elle ne sort que dans la housse).
 * - Le sang qui coule quand on la deplace hors de la housse (UComposantSaignement,
 *   le meme composant que le corps).
 * Apparence (mesh, taille, materiau) et masse se reglent dans le Blueprint
 * (BP_PartieCorps_Tete, _Bras, _Jambe).
 */
UCLASS()
class NETTOYEUR_API APartieCorps : public AActor
{
	GENERATED_BODY()

public:
	APartieCorps();

	/** Forme de la partie, composant racine : simule la physique. Sphere du moteur par defaut. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Partie du corps")
	TObjectPtr<UStaticMeshComponent> MeshPartie;

	/** Interactions : Grab et Launch (ajoutees par le constructeur). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Partie du corps")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Preuve : regler Type Preuve = DA_TypePreuve_PartieCorps (composant ComposantPreuve). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Partie du corps")
	TObjectPtr<UEvidenceComponent> ComposantPreuve;

	/** Sang qui coule quand on la deplace hors de la housse (regler Type Preuve Sang). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Partie du corps")
	TObjectPtr<UComposantSaignement> Saignement;

	/** Masse (kg), imposee au debut de la partie : tete ≈ 5, bras ≈ 4, jambe ≈ 10. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Partie du corps",
		meta = (ClampMin = "0.1", UIMax = "30.0", Units = "kg"))
	float MasseKg = 4.0f;

	/** Vrai si la partie est rangee dans un contenant, housse ou autre (sa preuve est a l'emplacement Contenant). */
	UFUNCTION(BlueprintPure, Category = "Partie du corps")
	bool EstDansHousse() const;

	/** Ecrit l'etat de la partie dans l'Output Log (commande Nettoyeur.Corps). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Partie du corps|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
};
