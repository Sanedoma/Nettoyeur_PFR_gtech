#include "PreuveNettoyable.h"

#include "Components/StaticMeshComponent.h"
#include "Evidence/EvidenceComponent.h"
#include "InteractionProfileComponent.h"
#include "InteractionTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

const FName APreuveNettoyable::EtiquetteMarque(TEXT("MarquePreuve"));

APreuveNettoyable::APreuveNettoyable()
{
    // Le Tick existe mais demarre eteint : il n'est allume que pendant
    // l'animation qui suit un changement de la preuve, puis eteint a la fin (Tick).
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

    // Valeurs par defaut d'une tache de sang (GDD §5.4 : sang = gravite 2).
    // Reglables dans le Blueprint enfant ou sur chaque instance du niveau.
    ComposantPreuve = CreateDefaultSubobject<UEvidenceComponent>(
        TEXT("ComposantPreuve"));
    ComposantPreuve->Type = EEvidenceType::Sang;
    ComposantPreuve->Gravite = 2.0f;
    ComposantPreuve->NomAffiche = NSLOCTEXT("PreuveNettoyable", "NomParDefaut", "Tache de sang");
}

void APreuveNettoyable::BeginPlay()
{
    // Super::BeginPlay lance aussi le BeginPlay des composants : ComposantPreuve
    // a donc deja borne son intensite et s'est inscrit au registre ici.
    Super::BeginPlay();

    if (ComposantPreuve)
    {
        // Ce que l'acteur branche, il le garde jusqu'a sa destruction : le composant
        // meurt avec lui, pas besoin de RemoveDynamic dans un EndPlay.
        ComposantPreuve->OnEvidenceChanged.AddDynamic(
            this, &APreuveNettoyable::GererChangementPreuve);
    }

    ProgressionAffichee = GetProgressionNettoyage();

    // Commencent cachees : une preuve reglee Neutralisee dans l'editeur, et une preuve
    // UV pas encore decouverte (T014). Les autres gardent leurs reglages d'origine.
    if (EstNettoyee() || (ComposantPreuve && ComposantPreuve->EstNonRevelee()))
    {
        MettreAJourVisibilite();
    }

    UMaterialInterface* MateriauSource =
        MeshPreuve ? MeshPreuve->GetMaterial(0) : nullptr;
    if (!MateriauSource)
    {
        return;
    }

    // On ne cree le materiau dynamique que si le materiau declare l'un des parametres :
    // le cube de test (materiau sans parametre) garde son materiau d'origine.
    TArray<FMaterialParameterInfo> InfosParametres;
    TArray<FGuid> IdsParametres;
    MateriauSource->GetAllScalarParameterInfo(InfosParametres, IdsParametres);

    const auto AParametre = [&InfosParametres](const FName& Nom)
    {
        return !Nom.IsNone() && InfosParametres.ContainsByPredicate(
            [&Nom](const FMaterialParameterInfo& Info)
            {
                return Info.Name == Nom;
            });
    };
    bMateriauAProgression = AParametre(NomParametreProgression);
    if (!bMateriauAProgression && !AParametre(NomParametreRevelation))
    {
        return;
    }

    MateriauDynamique = MeshPreuve->CreateDynamicMaterialInstance(0, MateriauSource);
    AppliquerApparence();
}

void APreuveNettoyable::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float Cible = GetProgressionNettoyage();

    // Vitesse constante : l'animation dure exactement DureeAnimationEssuyage.
    ProgressionAffichee = FMath::FInterpConstantTo(
        ProgressionAffichee,
        Cible,
        DeltaSeconds,
        VitesseAnimation);

    if (!FMath::IsNearlyEqual(ProgressionAffichee, Cible))
    {
        AppliquerApparence();
        return;
    }

    // Cible atteinte : valeur exacte, Tick eteint, puis masquage si la preuve est neutralisee.
    ProgressionAffichee = Cible;
    AppliquerApparence();
    SetActorTickEnabled(false);
    MettreAJourVisibilite();
}

void APreuveNettoyable::Essuyer()
{
    // Essuyage a mains nues (T004) : la valeur propre de la preuve.
    EssuyerAvecProgression(ProgressionParEssuyage);
}

void APreuveNettoyable::EssuyerAvecProgression(float Quantite)
{
    // Preuve deja neutralisee (des le dernier essuyage, meme pendant l'animation),
    // masquee, invalide ou a intensite 0 : un appui de plus ne fait rien.
    // (Quantite <= 0 est aussi ignoree par ReduireIntensite.)
    if (!PeutEtreEssuyee())
    {
        return;
    }

    // 1. La DONNEE change tout de suite : intensite - Quantite,
    //    Neutralisee a 0 (regle portee par UEvidenceComponent), registre prevenu.
    // 2. L'APPARENCE suit : ReduireIntensite diffuse OnEvidenceChanged,
    //    recu par GererChangementPreuve, qui lance l'animation.
    ComposantPreuve->ReduireIntensite(Quantite);
}

float APreuveNettoyable::GetProgressionNettoyage() const
{
    if (!ComposantPreuve)
    {
        return 0.0f;
    }

    return 1.0f - FMath::Clamp(ComposantPreuve->Intensite, 0.0f, 1.0f);
}

bool APreuveNettoyable::EstNettoyee() const
{
    return ComposantPreuve && ComposantPreuve->Etat == EEvidenceState::Neutralisee;
}

bool APreuveNettoyable::EstRangee() const
{
    return ComposantPreuve && ComposantPreuve->Emplacement == EEvidenceEmplacement::Contenant;
}

bool APreuveNettoyable::PeutEtreEssuyee() const
{
    // Exiger Intensite > 0 : une preuve remise Active a intensite 0 (commande de
    // test) n'a plus rien a essuyer ; elle ne propose donc pas « Nettoyer ».
    // T014 : une preuve UV non decouverte ne se nettoie pas « a l'aveugle ».
    return ComposantPreuve
        && !ComposantPreuve->EstNonRevelee()
        && ComposantPreuve->Etat == EEvidenceState::Active
        && ComposantPreuve->Intensite > 0.0f;
}

void APreuveNettoyable::GererChangementPreuve(UEvidenceComponent* Preuve)
{
    // T014 : decouverte, ou changement de type : tout de suite, meme si un essuyage est
    // en cours d'animation. (Une preuve nettoyee, elle, attend la fin de son effacement.)
    // T016 : de meme quand l'objet sur lequel elle est collee entre dans un contenant.
    if (!EstNettoyee() && ComposantPreuve
        && (ComposantPreuve->EstNonRevelee() != bCacheeNonRevelee || EstRangee() != bCacheeRangee))
    {
        MettreAJourVisibilite();
    }
    AppliquerApparence();

    SuivreProgression();
}

void APreuveNettoyable::SuivreProgression()
{
    const float Cible = GetProgressionNettoyage();

    // Rien a animer : pas de parametre dans le materiau, duree nulle, ou seul
    // l'etat a change (ex. Neutralisee par une commande). Application immediate.
    if (!bMateriauAProgression
        || DureeAnimationEssuyage <= 0.0f
        || FMath::IsNearlyEqual(ProgressionAffichee, Cible))
    {
        SetActorTickEnabled(false);
        ProgressionAffichee = Cible;
        AppliquerApparence();
        MettreAJourVisibilite();
        return;
    }

    // Vitesse calculee pour combler l'ecart restant en DureeAnimationEssuyage,
    // y compris si on appuie de nouveau pendant une animation. Abs : l'ecart est
    // negatif si une commande de test rend de l'intensite (la tache reapparait).
    VitesseAnimation =
        FMath::Abs(Cible - ProgressionAffichee) / DureeAnimationEssuyage;
    SetActorTickEnabled(true);
}

void APreuveNettoyable::AppliquerApparence()
{
    if (!MateriauDynamique)
    {
        return;
    }

    if (bMateriauAProgression)
    {
        MateriauDynamique->SetScalarParameterValue(
            NomParametreProgression, ProgressionAffichee);
    }

    // T014 : une preuve UV hors du faisceau n'est qu'une marque discrete. Un materiau
    // sans ce parametre ignore la valeur.
    const bool bMarqueDiscrete = ComposantPreuve
        && ComposantPreuve->Visibilite == EEvidenceVisibilite::UVSeulement
        && !ComposantPreuve->bSousLampeUV;
    MateriauDynamique->SetScalarParameterValue(
        NomParametreRevelation, bMarqueDiscrete ? IntensiteMarqueUV : 1.0f);
}

void APreuveNettoyable::AjouterMarque(const FTransform& PositionMonde)
{
    if (!MeshPreuve)
    {
        return;
    }

    // NewObject + RegisterComponent : creer un composant pendant le jeu. (CreateDefaultSubobject
    // ne marche que dans un constructeur.)
    UStaticMeshComponent* Marque = NewObject<UStaticMeshComponent>(this);
    Marque->ComponentTags.Add(EtiquetteMarque);
    Marque->SetStaticMesh(MeshPreuve->GetStaticMesh());
    // Meme materiau (dynamique s'il existe) : toutes les marques palissent ensemble.
    Marque->SetMaterial(0, MeshPreuve->GetMaterial(0));
    // Meme reglage que le mesh du Blueprint : Nanite n'accepte pas ce materiau (avertissement).
    Marque->bDisallowNanite = MeshPreuve->bDisallowNanite;
    Marque->SetCastShadow(MeshPreuve->CastShadow);
    Marque->BodyInstance.bAutoWeld = false; // ne pas fondre sa forme dans la physique de l'objet
    Marque->SetGenerateOverlapEvents(false);
    Marque->SetCollisionEnabled(MeshPreuve->GetCollisionEnabled());
    Marque->SetCollisionObjectType(MeshPreuve->GetCollisionObjectType());
    Marque->SetCollisionResponseToChannels(MeshPreuve->GetCollisionResponseToChannels());
    // Preuve UV pas encore decouverte : la marque est cachee aussi. Ensuite,
    // MettreAJourVisibilite s'applique a la racine ET a ses enfants.
    Marque->SetHiddenInGame(MeshPreuve->bHiddenInGame);
    Marque->SetupAttachment(MeshPreuve);
    Marque->RegisterComponent();
    Marque->SetWorldTransform(PositionMonde);
}

void APreuveNettoyable::MettreAJourVisibilite()
{
    // L'apparence suit l'etat dans les deux sens : neutralisee -> cachee et
    // traversable ; redevenue non neutralisee (commande de test) -> visible.
    const bool bNettoyee = EstNettoyee();
    const bool bNonRevelee = ComposantPreuve && ComposantPreuve->EstNonRevelee();

    // T015 : une empreinte collee a un objet jete dehors est partie avec lui.
    const bool bEvacuee = ComposantPreuve && ComposantPreuve->EstEvacuee();

    // T016 : ou rangee avec lui dans un contenant. Elle reviendra a l'identique : rien
    // d'autre que ces deux reglages ne change, qu'elle soit decouverte ou non.
    bCacheeRangee = EstRangee();

    SetActorHiddenInGame(bNettoyee || bEvacuee || bCacheeRangee);

    // Sans collision, ni la visee du joueur ni ses pas ne trahissent une preuve UV cachee.
    SetActorEnableCollision(!bNettoyee && !bEvacuee && !bCacheeRangee && !bNonRevelee);

    // Preuve UV non decouverte : on cache ses COMPOSANTS, pas l'acteur. Un acteur cache
    // veut dire « plus la » pour la police (UEvidenceComponent::GetActeurVisible), alors
    // que cette preuve est bien la et que sa lampe UV doit la trouver.
    if (bNonRevelee != bCacheeNonRevelee)
    {
        bCacheeNonRevelee = bNonRevelee;
        if (USceneComponent* Racine = GetRootComponent())
        {
            Racine->SetHiddenInGame(bNonRevelee, true);
        }
    }
}
