#include "PersonnageNettoyeur.h"

#include "Blueprint/UserWidget.h"
#include "Carry/TrajectoireLancerComponent.h"
#include "Corps/Corps.h"
#include "ComposantNettoyage.h"
#include "Contenants/ComposantContenant.h"
#include "EnhancedInputComponent.h"
#include "Evidence/ComposantTracesJoueur.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Mission/BoutonEchapper.h"
#include "Mission/MissionSubsystem.h"
#include "Mission/WidgetHudMission.h"
#include "Mission/WidgetResultat.h"
#include "WidgetReticule.h"
#include "Outils/InventaireComponent.h"
#include "Outils/Outil.h"
#include "Outils/ToolDataAsset.h"
#include "Outils/WidgetCeinture.h"
#include "PreuveNettoyable.h"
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

    // T015 : traces de pas et empreintes. Trouve lui aussi ses voisins au BeginPlay.
    TracesJoueur = CreateDefaultSubobject<UComposantTracesJoueur>(TEXT("TracesJoueur"));

    // T010 : réticule dessiné par le C++ ; aucun Widget Blueprint à créer.
    ClasseWidgetReticule = UWidgetReticule::StaticClass();
}

bool APersonnageNettoyeur::CanJumpInternal_Implementation() const
{
    return (!InteractionComponent || !InteractionComponent->IsHoldingObject())
        && Super::CanJumpInternal_Implementation();
}

// ---------------------------------------------------------------------------
// Interface du joueur : ceinture (T006), chrono et résultat (T007)
// ---------------------------------------------------------------------------

void APersonnageNettoyeur::BeginPlay()
{
    Super::BeginPlay();

    // Si le joueur contrôle déjà le personnage, l'interface apparaît tout de suite ;
    // sinon NotifyControllerChanged s'en chargera à la prise de contrôle.
    PreparerInterfaceJoueur();

    // T007 : la fin de mission affiche l'écran de résultat. Le sous-système existe
    // déjà (créé avec le monde), même si la mission ne démarre qu'après nous.
    if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
    {
        Mission->OnMissionTerminee.AddUniqueDynamic(this, &APersonnageNettoyeur::GererFinMission);
    }

    // T009 : R sur un corps cloué est refusé par la visée ; on explique pourquoi.
    if (InteractionComponent)
    {
        InteractionComponent->OnPullRefuse.AddUniqueDynamic(this, &APersonnageNettoyeur::GererPullRefuse);
    }
}

void APersonnageNettoyeur::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();

    // Avant BeginPlay, on attend : le BeginPlay ci-dessus créera l'interface.
    if (HasActorBegunPlay())
    {
        PreparerInterfaceJoueur();
    }
}

void APersonnageNettoyeur::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
    {
        Mission->OnMissionTerminee.RemoveDynamic(this, &APersonnageNettoyeur::GererFinMission);
    }
    if (InteractionComponent)
    {
        InteractionComponent->OnPullRefuse.RemoveDynamic(this, &APersonnageNettoyeur::GererPullRefuse);
    }

    // Les widgets appartiennent au PlayerController, pas au personnage : on les
    // retire de l'écran nous-mêmes quand le personnage disparaît.
    if (WidgetCeinture)
    {
        WidgetCeinture->RemoveFromParent();
        WidgetCeinture = nullptr;
    }
    if (WidgetHudMission)
    {
        WidgetHudMission->RemoveFromParent();
        WidgetHudMission = nullptr;
    }
    if (WidgetReticule)
    {
        WidgetReticule->RemoveFromParent();
        WidgetReticule = nullptr;
    }
    if (WidgetResultat)
    {
        WidgetResultat->RemoveFromParent();
        WidgetResultat = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

void APersonnageNettoyeur::PreparerInterfaceJoueur()
{
    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (!Controleur || !Controleur->IsLocalController())
    {
        return; // pas encore contrôlé, ou contrôlé par une IA : pas d'écran
    }

    CreerWidgetCeinture();
    CreerWidgetHudMission();
    CreerWidgetReticule();

    // T007 : en venant du menu principal, la fenêtre est restée en mode « UI
    // seulement » avec le curseur (ces réglages vivent dans le viewport, qui survit
    // au changement de niveau). On remet le mode « jeu seulement » : souris captée,
    // curseur caché, touches envoyées au jeu. Sauf si l'écran de résultat est affiché.
    if (!WidgetResultat)
    {
        Controleur->SetInputMode(FInputModeGameOnly());
        Controleur->SetShowMouseCursor(false);
    }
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

void APersonnageNettoyeur::CreerWidgetHudMission()
{
    if (WidgetHudMission || !ClasseWidgetHudMission)
    {
        return; // déjà créé, ou aucune classe choisie dans les Class Defaults
    }

    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (!Controleur || !Controleur->IsLocalController())
    {
        return;
    }

    // Le HUD se cache lui-même hors de la phase Nettoyage (niveau sans mission compris).
    WidgetHudMission = CreateWidget<UWidgetHudMission>(Controleur, ClasseWidgetHudMission);
    if (WidgetHudMission)
    {
        WidgetHudMission->AddToViewport();
    }
}

void APersonnageNettoyeur::CreerWidgetReticule()
{
    if (WidgetReticule || !ClasseWidgetReticule || WidgetResultat)
    {
        return; // déjà créé, aucune classe, ou mission déjà finie
    }

    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (!Controleur || !Controleur->IsLocalController())
    {
        return;
    }

    // Classe C++ sans Widget Blueprint : CreateWidget fonctionne aussi, le dessin est dans NativePaint.
    WidgetReticule = CreateWidget<UWidgetReticule>(Controleur, ClasseWidgetReticule);
    if (WidgetReticule)
    {
        WidgetReticule->AddToViewport();
    }
}

void APersonnageNettoyeur::GererFinMission(const FResultatMission& Resultat)
{
    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (!Controleur || !Controleur->IsLocalController() || WidgetResultat)
    {
        return;
    }

    // Fin du chrono pendant qu'on porte un objet : on le lâche simplement. Le mode
    // lancer est coupé AVANT, sinon ReleaseGrab lancerait l'objet (D019).
    if (InteractionComponent)
    {
        InteractionComponent->QuitterModeLancer();
        InteractionComponent->ReleaseGrab();
    }

    if (!ClasseWidgetResultat)
    {
        UE_LOG(LogMission, Warning,
            TEXT("PersonnageNettoyeur : ClasseWidgetResultat n'est pas reglee (Class Defaults > Mission | Interface), pas d'ecran de resultat."));
        return;
    }

    WidgetResultat = CreateWidget<UWidgetResultat>(Controleur, ClasseWidgetResultat);
    if (!WidgetResultat)
    {
        return;
    }

    // Le bilan d'abord, puis l'affichage, au-dessus de tout le reste (ZOrder élevé).
    WidgetResultat->AfficherResultat(Resultat);
    WidgetResultat->AddToViewport(100);

    // T010 : plus de visée sur l'écran de résultat.
    if (WidgetReticule)
    {
        WidgetReticule->SetVisibility(ESlateVisibility::Collapsed);
    }

    // Le chrono n'a plus de sens (il se cache déjà hors Nettoyage) : on le retire.
    if (WidgetHudMission)
    {
        WidgetHudMission->RemoveFromParent();
        WidgetHudMission = nullptr;
    }

    // Entrées « UI seulement » : la souris clique le bouton, les touches de jeu
    // (E, clic droit, ZQSD...) ne font plus rien. Curseur visible, non bloqué.
    FInputModeUIOnly ModeResultat;
    ModeResultat.SetWidgetToFocus(WidgetResultat->TakeWidget());
    ModeResultat.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Controleur->SetInputMode(ModeResultat);
    Controleur->SetShowMouseCursor(true);

    // Pause : le monde s'arrête (physique, minuteries, Tick). L'interface, elle,
    // continue de réagir à la souris.
    UGameplayStatics::SetGamePaused(this, true);
}

void APersonnageNettoyeur::QuitterMaison()
{
    // 1. Plus d'objet tenu, plus de visée ni de prompt.
    if (InteractionComponent)
    {
        InteractionComponent->DesactiverVisee();
    }

    // T014 : l'outil en main retourne dans la ceinture : la lampe UV s'éteint et son aide
    // disparaît. Il reste attaché au joueur, donc emporté.
    if (Inventaire)
    {
        Inventaire->RangerOutilEnMain();
    }

    // 2. Immobile : DisableMovement passe le Character Movement en mode « None » (ni
    //    marche ni chute). Indispensable : sans collision, la gravité le ferait tomber
    //    sous le sol jusqu'à la limite basse du monde (Kill Z), qui DÉTRUIT le personnage.
    if (UCharacterMovementComponent* Mouvement = GetCharacterMovement())
    {
        Mouvement->StopMovementImmediately();
        Mouvement->DisableMovement();
    }

    // 3. Ses touches ne font plus rien (déplacement, souris, E, clics, R...) : le composant
    //    d'entrée du personnage est retiré de la pile d'entrées du contrôleur.
    APlayerController* Controleur = Cast<APlayerController>(GetController());
    if (Controleur)
    {
        DisableInput(Controleur);
    }

    // 4. Il n'est plus dans la maison : ni vu, ni touché, ni obstacle.
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);

    // 5. Vue en troisième personne : pas de réticule ni de ceinture à l'écran.
    if (WidgetReticule)
    {
        WidgetReticule->SetVisibility(ESlateVisibility::Collapsed);
    }
    if (WidgetCeinture)
    {
        WidgetCeinture->SetVisibility(ESlateVisibility::Collapsed);
    }

    UE_LOG(LogMission, Display, TEXT("Le personnage %s quitte la maison (cache, sans collision ni entrees)."), *GetName());
}

// ---------------------------------------------------------------------------
// Entrées des outils (T006) et de la mission (T007)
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

    // T014 : clic gauche pour la lampe UV. Même action que le bloc Lancer du graphe
    // (IA_Lancer) : l'inventaire ne fait rien tant qu'un objet est porté.
    if (ActionAllumerOutil)
    {
        Entrees->BindAction(ActionAllumerOutil, ETriggerEvent::Started, this, &APersonnageNettoyeur::EntreeAllumerOutil);
    }

    // T007 : E pour Utiliser. Même action que le bloc Essuyer du graphe (IA_Essuyer) :
    // les deux liaisons se déclenchent, et c'est la cible visée qui décide laquelle
    // a un effet (voir ActionUtiliser).
    if (ActionUtiliser)
    {
        Entrees->BindAction(ActionUtiliser, ETriggerEvent::Started, this, &APersonnageNettoyeur::EntreeUtiliser);
    }
    else
    {
        UE_LOG(LogMission, Warning,
            TEXT("PersonnageNettoyeur : ActionUtiliser n'est pas renseignee (Class Defaults > Mission | Entrees), E n'active pas le bouton S'echapper."));
    }

    if (!ActionRamasserOutil || !ActionLacherOutil || ActionsEmplacements.Num() == 0 || !ActionMolette || !ActionAllumerOutil)
    {
        UE_LOG(LogOutils, Warning,
            TEXT("PersonnageNettoyeur : une ou plusieurs actions d'outils ne sont pas renseignees (Class Defaults > Outils | Entrees)."));
    }
}

void APersonnageNettoyeur::EntreeRamasserOutil()
{
    // T016 : contenant ouvert et non vide visé : F ressort son dernier objet. Même règle que
    // pour un outil : rien en main (D021).
    UComposantContenant* Contenant = InteractionComponent && !InteractionComponent->IsHoldingObject()
        ? UComposantContenant::TrouverVise(InteractionComponent) : nullptr;
    if (Contenant && Contenant->PeutReprendre())
    {
        Contenant->ReprendreDernier();
        return;
    }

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

void APersonnageNettoyeur::EntreeAllumerOutil()
{
    if (Inventaire)
    {
        Inventaire->BasculerOutilEnMain();
    }
}

void APersonnageNettoyeur::EntreeEmplacement(int32 Index)
{
    if (Inventaire)
    {
        Inventaire->SelectionnerEmplacement(Index);
    }
}

void APersonnageNettoyeur::EntreeUtiliser()
{
    // Même règle que le prompt : rien de tenu. La cible visée décide (son profil dit
    // quelle interaction E déclenche ; une preuve à essuyer est gérée par le bloc
    // Essuyer du graphe, qui écoute la même touche).
    if (!InteractionComponent || InteractionComponent->IsHoldingObject())
    {
        return;
    }

    AActor* Cible = InteractionComponent->GetCurrentFocus();

    // T009 : Décrocher (corps cloué). Interaction à part (pas « Utiliser ») : le prompt
    // a sa propre ligne et sa barre, et le bouton / la housse ne sont pas concernés.
    if (InteractionComponent->CanFocusPerform(EInteractionType::Decrocher))
    {
        if (ACorps* Corps = Cast<ACorps>(Cible))
        {
            if (Corps->EstCloue())
            {
                Corps->Decrocher(this);
                // La visée ne bouge pas : on demande au prompt de relire la barre.
                InteractionComponent->SignalerChangementCible();
            }
        }
        return;
    }

    // Une empreinte collée au contenant ne doit pas empêcher de l'ouvrir, sauf si l'outil en
    // main peut la nettoyer : E nettoie alors, et ne fait que cela (même règle dans le prompt).
    if (const APreuveNettoyable* Empreinte = Cast<APreuveNettoyable>(Cible))
    {
        const AOutil* Outil = Inventaire ? Inventaire->GetOutilEnMain() : nullptr;
        UComposantContenant* Dessous = UComposantContenant::TrouverVise(InteractionComponent);
        if (Dessous && !UComposantNettoyage::EstOutilCompatible(Empreinte, Outil ? Outil->DonneesOutil.Get() : nullptr))
        {
            Dessous->Utiliser();
        }
        return;
    }

    if (!InteractionComponent->CanFocusPerform(EInteractionType::Utiliser))
    {
        return;
    }

    // Deux sortes d'objets utilisables : le bouton (T007) et les contenants (housse, sac,
    // armoire : T016). Le contenant prévient lui-même le prompt (« Ouvrir » -> « Fermer »).
    if (ABoutonEchapper* Bouton = Cast<ABoutonEchapper>(Cible))
    {
        Bouton->Utiliser(this);
    }
    else if (UComposantContenant* Contenant = Cible ? Cible->FindComponentByClass<UComposantContenant>() : nullptr)
    {
        Contenant->Utiliser();
    }
}

void APersonnageNettoyeur::GererPullRefuse(AActor* Cible)
{
    const ACorps* Corps = Cast<ACorps>(Cible);
    if (Corps && Corps->EstCloue() && Inventaire)
    {
        Inventaire->AfficherMessage(Corps->TexteCloue);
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

    // D036 : objet tenu (Grab hors mode lancer, ou Pull) : la molette le fait tourner
    // autour de la verticale, pour l'aligner sur une porte par exemple.
    if (InteractionComponent && InteractionComponent->IsHoldingObject())
    {
        InteractionComponent->TournerObjetTenu(ValeurMolette);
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
