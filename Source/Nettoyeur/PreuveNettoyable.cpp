#include "PreuveNettoyable.h"

#include "Components/StaticMeshComponent.h"
#include "InteractionProfileComponent.h"
#include "InteractionTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

APreuveNettoyable::APreuveNettoyable()
{
    // Le Tick existe mais demarre eteint : il n'est allume que pendant
    // l'animation d'un essuyage (Essuyer), puis eteint a la fin (Tick).
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    MeshPreuve = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("MeshPreuve"));

    SetRootComponent(MeshPreuve);

    ProfilInteractions =
        CreateDefaultSubobject<UInteractionProfileComponent>(
            TEXT("ProfilInteractions"));

    ProfilInteractions->AllowedInteractions.Add(
        EInteractionType::Wipe);
}

void APreuveNettoyable::BeginPlay()
{
    Super::BeginPlay();

    ProgressionAffichee = ProgressionNettoyage;

    UMaterialInterface* MateriauSource =
        MeshPreuve ? MeshPreuve->GetMaterial(0) : nullptr;
    if (!MateriauSource || NomParametreProgression.IsNone())
    {
        return;
    }

    // On ne cree le materiau dynamique que si le materiau declare le parametre :
    // le cube de test (materiau sans "Progression") garde son materiau d'origine.
    TArray<FMaterialParameterInfo> InfosParametres;
    TArray<FGuid> IdsParametres;
    MateriauSource->GetAllScalarParameterInfo(InfosParametres, IdsParametres);

    const bool bParametreTrouve = InfosParametres.ContainsByPredicate(
        [this](const FMaterialParameterInfo& Info)
        {
            return Info.Name == NomParametreProgression;
        });
    if (!bParametreTrouve)
    {
        return;
    }

    MateriauDynamique = MeshPreuve->CreateDynamicMaterialInstance(0, MateriauSource);
    AppliquerApparence();
}

void APreuveNettoyable::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Vitesse constante : l'animation dure exactement DureeAnimationEssuyage.
    ProgressionAffichee = FMath::FInterpConstantTo(
        ProgressionAffichee,
        ProgressionNettoyage,
        DeltaSeconds,
        VitesseAnimation);

    if (!FMath::IsNearlyEqual(ProgressionAffichee, ProgressionNettoyage))
    {
        AppliquerApparence();
        return;
    }

    // Cible atteinte : valeur exacte, Tick eteint, puis masquage si c'etait le dernier essuyage.
    ProgressionAffichee = ProgressionNettoyage;
    AppliquerApparence();
    SetActorTickEnabled(false);
    MettreAJourEtatNettoyage();
}

void APreuveNettoyable::Essuyer()
{
    // Vrai des le 4e essuyage, meme pendant l'animation : un appui de plus ne fait rien.
    if (EstNettoyee())
    {
        return;
    }

    // L'etat change tout de suite, comme avant.
    ProgressionNettoyage = FMath::Clamp(
        ProgressionNettoyage + ProgressionParEssuyage,
        0.0f,
        1.0f);

    // Rien a animer (pas de parametre dans le materiau) ou duree nulle : immediat.
    if (!MateriauDynamique || DureeAnimationEssuyage <= 0.0f)
    {
        ProgressionAffichee = ProgressionNettoyage;
        AppliquerApparence();
        MettreAJourEtatNettoyage();
        return;
    }

    // Vitesse calculee pour combler l'ecart restant en DureeAnimationEssuyage,
    // y compris si on appuie de nouveau pendant une animation.
    VitesseAnimation =
        (ProgressionNettoyage - ProgressionAffichee) / DureeAnimationEssuyage;
    SetActorTickEnabled(true);
}

bool APreuveNettoyable::EstNettoyee() const
{
    return ProgressionNettoyage >= 1.0f;
}

void APreuveNettoyable::AppliquerApparence()
{
    if (MateriauDynamique)
    {
        MateriauDynamique->SetScalarParameterValue(
            NomParametreProgression, ProgressionAffichee);
    }
}

void APreuveNettoyable::MettreAJourEtatNettoyage()
{
    if (EstNettoyee())
    {
        SetActorHiddenInGame(true);
        SetActorEnableCollision(false);
    }
}
