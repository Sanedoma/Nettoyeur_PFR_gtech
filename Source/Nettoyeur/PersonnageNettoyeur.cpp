#include "PersonnageNettoyeur.h"

#include "Blueprint/UserWidget.h"
#include "Carry/TrajectoireLancerComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InteractionComponent.h"
#include "Outils/InventaireComponent.h"
#include "Outils/WidgetCeinture.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"

APersonnageNettoyeur::APersonnageNettoyeur()
{
    PrimaryActorTick.bCanEverTick = false;

    PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));
    InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));
    InteractionComponent->SetPhysicsHandle(PhysicsHandle);

    // Composant de scène (il a besoin d'un parent) ; ses positions sont absolues,
    // l'attache à la capsule ne sert qu'à le ranger dans l'arbre des composants.
    TrajectoireLancer = CreateDefaultSubobject<UTrajectoireLancerComponent>(TEXT("TrajectoireLancer"));
    TrajectoireLancer->SetupAttachment(GetRootComponent());
    InteractionComponent->SetTrajectoireLancer(TrajectoireLancer);

    // T006 : la ceinture. Composant logique (sans position) : il trouve lui-même
    // la visée, la caméra et le Character Movement au BeginPlay.
    Inventaire = CreateDefaultSubobject<UInventaireComponent>(TEXT("Inventaire"));
}

bool APersonnageNettoyeur::CanJumpInternal_Implementation() const
{
    return (!InteractionComponent || !InteractionComponent->IsHoldingObject())
        && Super::CanJumpInternal_Implementation();
}

// ---------------------------------------------------------------------------
// Barre de la ceinture
// ---------------------------------------------------------------------------

void APersonnageNettoyeur::BeginPlay()
{
    Super::BeginPlay();

    // Si le joueur contrôle déjà le personnage, la barre apparaît tout de suite ;
    // sinon NotifyControllerChanged s'en chargera à la prise de contrôle.
    CreerWidgetCeinture();
}

void APersonnageNettoyeur::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();

    // Avant BeginPlay, on attend : le BeginPlay ci-dessus créera la barre.
    if (HasActorBegunPlay())
    {
        CreerWidgetCeinture();
    }
}

void APersonnageNettoyeur::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Le widget appartient au PlayerController, pas au personnage : on le retire
    // de l'écran nous-mêmes quand le personnage disparaît.
    if (WidgetCeinture)
    {
        WidgetCeinture->RemoveFromParent();
        WidgetCeinture = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

void APersonnageNettoyeur::CreerWidgetCeinture()
{
    if (WidgetCeinture || !ClasseWidgetCeinture)
    {
        return; // déjà créée, ou aucune classe choisie dans les Class Defaults
    }

    // Seul un joueur humain sur cette machine a un écran (pas une IA).
    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (!Controleur || !Controleur->IsLocalController())
    {
        return;
    }

    // CreateWidget = nœud « Create Widget » (Owning Player = Controleur).
    WidgetCeinture = CreateWidget<UWidgetCeinture>(Controleur, ClasseWidgetCeinture);
    if (!WidgetCeinture)
    {
        return;
    }

    // On donne la ceinture AVANT l'affichage : la barre n'a pas à la chercher.
    WidgetCeinture->DefinirInventaire(Inventaire);
    WidgetCeinture->AddToViewport();
}

// ---------------------------------------------------------------------------
// Entrées des outils (T006)
// ---------------------------------------------------------------------------

void APersonnageNettoyeur::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    // Le projet utilise Enhanced Input (DefaultInput.ini) : le composant d'entrée
    // est un UEnhancedInputComponent. Les blocs du graphe Blueprint (Grab, Lancer,
    // Pull, Essuyer...) restent branchés à côté, rien ne change pour eux.
    UEnhancedInputComponent* Entrees = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!Entrees)
    {
        UE_LOG(LogOutils, Warning, TEXT("PersonnageNettoyeur : pas d'Enhanced Input Component, touches des outils inactives."));
        return;
    }

    // Started (et non Triggered) : une seule fois par appui, même touche maintenue.
    if (ActionRamasserOutil)
    {
        Entrees->BindAction(ActionRamasserOutil, ETriggerEvent::Started, this, &APersonnageNettoyeur::EntreeRamasserOutil);
    }
    if (ActionLacherOutil)
    {
        Entrees->BindAction(ActionLacherOutil, ETriggerEvent::Started, this, &APersonnageNettoyeur::EntreeLacherOutil);
    }

    // Une action par emplacement ; le numéro de l'emplacement est passé en plus
    // à la fonction (« charge utile » du délégué) : une seule fonction pour 4 touches.
    for (int32 Index = 0; Index < ActionsEmplacements.Num(); ++Index)
    {
        if (ActionsEmplacements[Index])
        {
            Entrees->BindAction(ActionsEmplacements[Index], ETriggerEvent::Started, this,
                &APersonnageNettoyeur::EntreeEmplacement, Index);
        }
    }

    // Molette : Triggered, car c'est un axe (une valeur +1 / -1 à chaque cran,
    // même en tournant vite) et non un appui.
    if (ActionMolette)
    {
        Entrees->BindAction(ActionMolette, ETriggerEvent::Triggered, this, &APersonnageNettoyeur::EntreeMolette);
    }

    if (!ActionRamasserOutil || !ActionLacherOutil || ActionsEmplacements.Num() == 0 || !ActionMolette)
    {
        UE_LOG(LogOutils, Warning,
            TEXT("PersonnageNettoyeur : une ou plusieurs actions d'outils ne sont pas renseignees (Class Defaults > Outils | Entrees)."));
    }
}

void APersonnageNettoyeur::EntreeRamasserOutil()
{
    if (Inventaire)
    {
        Inventaire->RamasserOutilVise();
    }
}

void APersonnageNettoyeur::EntreeLacherOutil()
{
    if (Inventaire)
    {
        Inventaire->LacherOutilEnMain();
    }
}

void APersonnageNettoyeur::EntreeEmplacement(int32 Index)
{
    if (Inventaire)
    {
        Inventaire->SelectionnerEmplacement(Index);
    }
}

void APersonnageNettoyeur::EntreeMolette(const FInputActionValue& Valeur)
{
    UtiliserMolette(Valeur.Get<float>());
}

void APersonnageNettoyeur::UtiliserMolette(float ValeurMolette)
{
    if (FMath::IsNearlyZero(ValeurMolette))
    {
        return;
    }

    // Lancer armé : la molette garde son rôle de T002b (puissance), sans changement.
    if (InteractionComponent && InteractionComponent->IsModeLancer())
    {
        InteractionComponent->AjusterPuissanceLancer(ValeurMolette);
        return;
    }

    // Sinon : changer d'outil. L'inventaire refuse lui-même si un objet est porté.
    if (Inventaire)
    {
        if (ValeurMolette > 0.0f)
        {
            Inventaire->SelectionPrecedente();
        }
        else
        {
            Inventaire->SelectionSuivante();
        }
    }
}
