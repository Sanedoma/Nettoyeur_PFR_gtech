#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PreuveNettoyable.generated.h"

class UStaticMeshComponent;
class UInteractionProfileComponent;
class UMaterialInstanceDynamic;

/**
 * Preuve qu'on essuie avec E.
 * Etat : ProgressionNettoyage (change tout de suite, lu par le gameplay).
 * Apparence : ProgressionAffichee, envoyee au parametre scalaire du materiau,
 * qui rejoint l'etat en douceur (GDD §5.2 : etat et apparence separes).
 */
UCLASS()
class NETTOYEUR_API APreuveNettoyable : public AActor
{
    GENERATED_BODY()

public:
    APreuveNettoyable();

    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Preuve")
    TObjectPtr<UStaticMeshComponent> MeshPreuve;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Preuve")
    TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage",
        meta = (ClampMin = "0.01", ClampMax = "1.0"))
    float ProgressionParEssuyage = 0.25f;

    /** Etat du nettoyage : 0 = sale, 1 = propre. Modifie seulement par Essuyer(). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Nettoyage")
    float ProgressionNettoyage = 0.0f;

    /**
     * Nom du parametre scalaire du materiau (slot 0 de MeshPreuve) qui recoit la
     * progression affichee (0 = sale, 1 = propre). Si le materiau n'a pas ce
     * parametre, rien n'est anime et la preuve se comporte comme avant.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence")
    FName NomParametreProgression = TEXT("Progression");

    /** Duree (s) de l'effacement anime apres chaque essuyage. 0 = instantane. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence",
        meta = (ClampMin = "0.0", UIMax = "2.0", Units = "s"))
    float DureeAnimationEssuyage = 0.4f;

    /** Valeur actuellement envoyee au materiau ; rejoint ProgressionNettoyage. */
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Nettoyage|Apparence")
    float ProgressionAffichee = 0.0f;

    UFUNCTION(BlueprintCallable, Category = "Nettoyage")
    void Essuyer();

    UFUNCTION(BlueprintPure, Category = "Nettoyage")
    bool EstNettoyee() const;

protected:
    virtual void BeginPlay() override;

private:
    /** Copie modifiable du materiau du slot 0, creee seulement s'il a le parametre. */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MateriauDynamique;

    /** Vitesse de l'animation en cours (progression par seconde). */
    float VitesseAnimation = 0.0f;

    /** Envoie ProgressionAffichee au materiau dynamique (s'il existe). */
    void AppliquerApparence();

    /** Masque la preuve et coupe sa collision si elle est nettoyee. */
    void MettreAJourEtatNettoyage();
};
