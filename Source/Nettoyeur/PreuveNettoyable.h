#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PreuveNettoyable.generated.h"

class UStaticMeshComponent;
class UInteractionProfileComponent;
class UMaterialInstanceDynamic;
class UEvidenceComponent;

/**
 * Preuve qu'on essuie avec E (tache de sang, cube de test).
 * Etat : l'intensite de ComposantPreuve (UEvidenceComponent), lue par le score.
 * Apparence : ProgressionAffichee, envoyee au parametre scalaire du materiau,
 * qui rejoint la progression (1 - intensite) en douceur a chaque changement
 * de la preuve (GDD §5.2 : etat et apparence separes, donnee d'abord).
 * T014 : une preuve « UV seulement » reste invisible et impossible a viser tant que
 * la lampe UV ne l'a pas decouverte ; ensuite, marque discrete hors du faisceau.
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

    /**
     * Donnees de la preuve pour le score : type (Sang), gravite (2), intensite, etat.
     * Ses proprietes (Gravite, NomAffiche...) se reglent en selectionnant le
     * composant « ComposantPreuve » dans le panneau Composants.
     */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Preuve")
    TObjectPtr<UEvidenceComponent> ComposantPreuve;

    /** Intensite retiree a chaque essuyage (0,25 = 4 essuyages). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage",
        meta = (ClampMin = "0.01", ClampMax = "1.0"))
    float ProgressionParEssuyage = 0.25f;

    /**
     * Nom du parametre scalaire du materiau (slot 0 de MeshPreuve) qui recoit la
     * progression affichee (0 = sale, 1 = propre). Si le materiau n'a pas ce
     * parametre, rien n'est anime et la preuve se comporte comme avant.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence")
    FName NomParametreProgression = TEXT("Progression");

    /** Duree (s) de l'effacement anime apres chaque changement. 0 = instantane. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence",
        meta = (ClampMin = "0.0", UIMax = "2.0", Units = "s"))
    float DureeAnimationEssuyage = 0.4f;

    /**
     * T014 : nom du parametre scalaire du materiau (slot 0) qui dit combien la preuve
     * se voit : 1 = nettement (dans le faisceau UV, ou preuve visible a l'oeil nu),
     * IntensiteMarqueUV = marque discrete (decouverte, hors du faisceau). Sans ce
     * parametre, une preuve decouverte s'affiche normalement.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence")
    FName NomParametreRevelation = TEXT("Revelation");

    /** T014 : valeur de Revelation pour une preuve UV decouverte, hors du faisceau. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage|Apparence",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float IntensiteMarqueUV = 0.25f;

    /** Valeur actuellement envoyee au materiau ; rejoint GetProgressionNettoyage(). */
    UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Nettoyage|Apparence")
    float ProgressionAffichee = 0.0f;

    /**
     * Retire ProgressionParEssuyage a l'intensite de la preuve.
     * Sans effet si la preuve n'est pas essuyable (voir PeutEtreEssuyee).
     */
    UFUNCTION(BlueprintCallable, Category = "Nettoyage")
    void Essuyer();

    /**
     * Comme Essuyer, mais retire Quantite au lieu de ProgressionParEssuyage
     * (T006 : l'efficacite de l'outil en main). Sans effet si la preuve n'est
     * pas essuyable ou si Quantite <= 0.
     */
    UFUNCTION(BlueprintCallable, Category = "Nettoyage")
    void EssuyerAvecProgression(float Quantite);

    /** Progression du nettoyage, deduite de la preuve : 1 - intensite (0 = sale, 1 = propre). */
    UFUNCTION(BlueprintPure, Category = "Nettoyage")
    float GetProgressionNettoyage() const;

    /** Vrai si la preuve est Neutralisee (nettoyage complet) : elle est alors cachee. */
    UFUNCTION(BlueprintPure, Category = "Nettoyage")
    bool EstNettoyee() const;

    /** Vrai si un essuyage aurait un effet : preuve Active, intensite > 0, et pas une preuve UV encore cachee. */
    UFUNCTION(BlueprintPure, Category = "Nettoyage")
    bool PeutEtreEssuyee() const;

    /** T015 : etiquette des meshes ajoutes par AjouterMarque (LigneDeVue vise aussi chacun d'eux). */
    static const FName EtiquetteMarque;

    /**
     * Ajoute une deuxieme (troisieme...) marque a la MEME preuve : une copie du mesh, au
     * meme materiau. Une seule gravite, et un essuyage efface toutes les marques ensemble.
     * Ex. : les mains laissees sur chaque cote d'un objet porte.
     */
    void AjouterMarque(const FTransform& PositionMonde);

protected:
    virtual void BeginPlay() override;

private:
    /** Copie modifiable du materiau du slot 0, creee seulement s'il a au moins un des deux parametres. */
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MateriauDynamique;

    /** Vrai si le materiau a NomParametreProgression : l'effacement peut etre anime. */
    bool bMateriauAProgression = false;

    /** Vrai tant que les composants sont caches parce que la preuve UV n'est pas decouverte. */
    bool bCacheeNonRevelee = false;

    /** T016 : vrai tant qu'elle est cachee parce que son objet est range dans un contenant. */
    bool bCacheeRangee = false;

    /** T016 : vrai si la preuve est a l'emplacement Contenant. */
    bool EstRangee() const;

    /** Vitesse de l'animation en cours (progression par seconde, toujours positive). */
    float VitesseAnimation = 0.0f;

    /**
     * Abonne a ComposantPreuve->OnEvidenceChanged : l'apparence suit la donnee,
     * quel que soit celui qui l'a changee (Essuyer, commande console, Blueprint).
     */
    UFUNCTION()
    void GererChangementPreuve(UEvidenceComponent* Preuve);

    /** Lance l'animation vers la progression actuelle, ou l'applique tout de suite. */
    void SuivreProgression();

    /** Envoie la progression et la revelation au materiau dynamique (s'il existe). */
    void AppliquerApparence();

    /**
     * SEULE fonction qui decide si la preuve se voit et se vise (T014) :
     * nettoyee ou evacuee dehors (T015) -> acteur cache ; UV non decouverte -> composants caches ; sinon visible.
     */
    void MettreAJourVisibilite();
};
