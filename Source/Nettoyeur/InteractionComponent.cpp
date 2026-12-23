#include "InteractionComponent.h"

#include "Carry/TrajectoireLancerComponent.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "InteractionProfileComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "PreuveNettoyable.h"

namespace
{
    /**
     * Orientation droite (tangage et roulis nuls) la plus proche de Actuelle.
     * On ne peut pas juste garder Actuelle.Yaw : pour un objet couché ou retourné, une même
     * orientation s'écrit de plusieurs façons en FRotator (un tangage de 180° se lit
     * « lacet + 180, roulis 180 ») et l'objet ferait un demi-tour en se redressant.
     */
    FRotator CalculerRotationDroite(const FRotator& Actuelle)
    {
        const FQuat Rotation = Actuelle.Quaternion();
        const FVector Haut = Rotation.GetUpVector();

        // Complètement retourné : tous les axes horizontaux conviennent. On bascule autour
        // de l'avant de l'objet (alors horizontal), qui garde ainsi sa direction.
        if (Haut.Z < -0.99f)
        {
            return FRotator(0.f, Rotation.GetForwardVector().Rotation().Yaw, 0.f);
        }

        // Plus petite rotation qui amène le haut de l'objet vers le haut du monde.
        const FQuat Droite = FQuat::FindBetweenNormals(Haut, FVector::UpVector) * Rotation;
        return FRotator(0.f, Droite.Rotator().Yaw, 0.f);
    }
}

UInteractionComponent::UInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UInteractionComponent::SetPhysicsHandle(UPhysicsHandleComponent* InPhysicsHandle)
{
    PhysicsHandle = InPhysicsHandle;
}

void UInteractionComponent::SetTrajectoireLancer(UTrajectoireLancerComponent* InTrajectoire)
{
    TrajectoireLancer = InTrajectoire;
}

void UInteractionComponent::BeginPlay()
{
    Super::BeginPlay();

    // Secours (dette n° 12) : si personne n'a fourni de Physics Handle (composant ajouté
    // à la main sur un autre acteur), on prend celui de l'acteur propriétaire.
    if (!PhysicsHandle && GetOwner())
    {
        PhysicsHandle = GetOwner()->FindComponentByClass<UPhysicsHandleComponent>();
    }
    if (!PhysicsHandle)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("InteractionComponent : aucun Physics Handle sur %s, Pull / Grab / Launch sont desactives."),
            *GetNameSafe(GetOwner()));
    }

    // Même secours pour l'affichage de la trajectoire (facultatif : sans lui, pas d'arc).
    if (!TrajectoireLancer && GetOwner())
    {
        TrajectoireLancer = GetOwner()->FindComponentByClass<UTrajectoireLancerComponent>();
    }

    UpdateFocus();
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    UpdateFocus();
    UpdateHold(DeltaTime);
}

bool UInteractionComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
    const AActor* OwnerActor = GetOwner();
    OutLocation = OwnerActor ? OwnerActor->GetActorLocation() : FVector::ZeroVector;
    OutRotation = OwnerActor ? OwnerActor->GetActorRotation() : FRotator::ZeroRotator;

    const APawn* OwnerPawn = Cast<APawn>(OwnerActor);
    const APlayerController* PlayerController = OwnerPawn
        ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
    if (!PlayerController)
    {
        return false;
    }

    PlayerController->GetPlayerViewPoint(OutLocation, OutRotation);
    return true;
}

void UInteractionComponent::UpdateFocus()
{
    UWorld* World = GetWorld();
    FVector ViewLocation;
    FRotator ViewRotation;

    // Sans PlayerController (personnage pas encore possédé) on ne vise rien.
    if (!World || !GetViewPoint(ViewLocation, ViewRotation))
    {
        CurrentFocusComponent = nullptr;
        SetCurrentFocus(nullptr);
        return;
    }

    const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * TraceDistance;

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractionFocus), false);
    QueryParams.AddIgnoredActor(GetOwner());

    // L'UNIQUE trace de visée du projet : tous les systèmes lisent son résultat.
    FHitResult Hit;
    const bool bHit = World->SweepSingleByChannel(
        Hit,
        ViewLocation,
        TraceEnd,
        FQuat::Identity,
        ECC_Visibility,
        FCollisionShape::MakeSphere(10.f),
        QueryParams);

    if (bAfficherDebug)
    {
        // Durée 0 = une image : appelé à chaque Tick, le trait suit la visée.
        DrawDebugLine(World, ViewLocation, bHit ? Hit.Location : TraceEnd,
            bHit ? FColor::Green : FColor::Red, false, 0.f, 0, 1.5f);
        if (bHit)
        {
            DrawDebugSphere(World, Hit.Location, 10.f, 8, FColor::Green, false, 0.f);
        }
    }

    // Dette n° 8 : on garde aussi le composant précis touché, pour saisir le bon mesh
    // quand la racine de l'acteur n'est pas l'objet physique.
    CurrentFocusComponent = bHit ? Hit.GetComponent() : nullptr;
    SetCurrentFocus(bHit ? Hit.GetActor() : nullptr);
}

void UInteractionComponent::SetCurrentFocus(AActor* NewFocus)
{
    if (NewFocus == CurrentFocus)
    {
        return;
    }

    // On ne prévient les abonnés que lorsque la cible change vraiment,
    // pas à chaque image.
    CurrentFocus = NewFocus;
    OnFocusChanged.Broadcast(NewFocus);
}

AActor* UInteractionComponent::GetCurrentFocus() const
{
    return CurrentFocus;
}

void UInteractionComponent::SignalerChangementCible()
{
    // SetCurrentFocus ne diffuse qu'au changement de cible : ici la cible est la même,
    // c'est son état qui a changé. On diffuse donc directement.
    if (CurrentFocus)
    {
        OnFocusChanged.Broadcast(CurrentFocus);
    }
}

bool UInteractionComponent::ActorAllows(const AActor* Actor, EInteractionType Interaction)
{
    if (!Actor)
    {
        return false;
    }

    const UInteractionProfileComponent* Profile =
        Actor->FindComponentByClass<UInteractionProfileComponent>();
    return Profile && Profile->CanPerform(Interaction);
}

bool UInteractionComponent::CanFocusPerform(EInteractionType Interaction) const
{
    const bool bSaisie = Interaction == EInteractionType::Grab || Interaction == EInteractionType::Pull;
    return ActorAllows(bSaisie ? GetCibleSaisie() : CurrentFocus.Get(), Interaction);
}

AActor* UInteractionComponent::GetCibleSaisie() const
{
    // Une preuve nettoyable ne se porte jamais elle-même : si elle est collée à un objet,
    // c'est lui qu'on saisit. Sans cela, une empreinte découverte rendrait l'objet
    // impossible à prendre à cet endroit.
    AActor* Porteur = Cast<APreuveNettoyable>(CurrentFocus) ? CurrentFocus->GetAttachParentActor() : nullptr;
    return Porteur ? Porteur : CurrentFocus.Get();
}

UPrimitiveComponent* UInteractionComponent::GetFocusPrimitive() const
{
    const AActor* Cible = GetCibleSaisie();
    if (!Cible)
    {
        return nullptr;
    }

    // 1. Le composant réellement touché, s'il appartient bien à la cible et simule la physique.
    //    T015 : preuve collée touchée -> le composant auquel elle est attachée.
    UPrimitiveComponent* Touche = IsValid(CurrentFocusComponent) ? CurrentFocusComponent.Get() : nullptr;
    if (Touche && Cible != CurrentFocus)
    {
        Touche = Cast<UPrimitiveComponent>(Touche->GetAttachParent());
    }
    if (Touche && Touche->GetOwner() == Cible && Touche->IsSimulatingPhysics())
    {
        return Touche;
    }

    // 2. Sinon la racine, comme avant T002 (Pull / Grab vérifient ensuite qu'elle simule).
    return Cast<UPrimitiveComponent>(Cible->GetRootComponent());
}

void UInteractionComponent::Pull()
{
    if (IsHoldingObject() || !PhysicsHandle || !CanFocusPerform(EInteractionType::Pull))
    {
        return;
    }

    UPrimitiveComponent* Primitive = GetFocusPrimitive();
    if (!Primitive || !Primitive->IsSimulatingPhysics())
    {
        // T009 : le profil autorise Pull mais l'objet est immobile (corps cloué) :
        // on le signale, pour que le joueur sache pourquoi rien ne bouge.
        OnPullRefuse.Broadcast(GetCibleSaisie());
        return;
    }

    PhysicsHandle->GrabComponentAtLocationWithRotation(
        Primitive,
        NAME_None,
        Primitive->GetComponentLocation(),
        Primitive->GetComponentRotation());

    bIsGrabbing = false;

    // Pull part de la position et de l'orientation actuelles de l'objet : contrairement
    // à Grab, l'objet ne suit jamais le Pitch de la caméra (son tangage et son roulis restent).
    HeldTargetLocation = Primitive->GetComponentLocation();
    HeldTargetRotation = Primitive->GetComponentRotation();

    // D036 (QA T011, R5) : en revanche il tourne AVEC le joueur autour de la verticale.
    // On mémorise l'écart de lacet objet / vue ; UpdateHold le réapplique à chaque image,
    // et la molette le modifie (TournerObjetTenu).
    // NormalizeAxis ramène l'écart entre -180 et 180 (ex. 350° devient -10°).
    FVector ViewLocation;
    FRotator ViewRotation;
    GetViewPoint(ViewLocation, ViewRotation);
    PullYawOffset = FRotator::NormalizeAxis(HeldTargetRotation.Yaw - ViewRotation.Yaw);

    if (IsHoldingObject())
    {
        OnHoldChanged.Broadcast(true);
    }
}

void UInteractionComponent::Grab()
{
    if (IsHoldingObject() || !PhysicsHandle || !CanFocusPerform(EInteractionType::Grab))
    {
        return;
    }

    UPrimitiveComponent* Primitive = GetFocusPrimitive();
    if (!Primitive || !Primitive->IsSimulatingPhysics())
    {
        return;
    }

    const FRotator RotationPrise = Primitive->GetComponentRotation();
    HeldTargetRotation = RotationPrise;

    // T015 (QA, O1) : la cible part de la position RÉELLE de l'objet, comme pour Pull, et
    // UpdateHold l'amène devant la caméra. Avant, elle sautait d'un coup à HoldDistance :
    // relâché pendant ce saut (clic très bref), l'objet était projeté à plus de 10 m.
    HeldTargetLocation = Primitive->GetComponentLocation();
    bIsGrabbing = true;

    // T014 : l'objet vise une position droite (seau renversé). La PRISE se fait avec son
    // orientation réelle ; seule la cible change, et le ressort angulaire du Physics
    // Handle le redresse progressivement (UpdateHold lui donne la cible à chaque image).
    const UInteractionProfileComponent* Profil = GetCibleSaisie()->FindComponentByClass<UInteractionProfileComponent>();
    if (Profil && Profil->bRedresserEnMain)
    {
        HeldTargetRotation = CalculerRotationDroite(RotationPrise);
    }

    PhysicsHandle->GrabComponentAtLocationWithRotation(
        Primitive,
        NAME_None,
        Primitive->GetComponentLocation(),
        RotationPrise);

    if (IsHoldingObject())
    {
        OnHoldChanged.Broadcast(true);
    }
}

void UInteractionComponent::UpdateHold(float DeltaTime)
{
    if (!PhysicsHandle || !PhysicsHandle->GrabbedComponent)
    {
        // Objet perdu sans passer par ReleaseGrab (ex. détruit) : le mode lancer n'a plus de sens.
        DefinirModeLancer(false);
        return;
    }

    AActor* OwnerActor = GetOwner();
    UPrimitiveComponent* HeldComponent = PhysicsHandle->GrabbedComponent;
    if (!OwnerActor || !HeldComponent)
    {
        ReleaseGrab();
        return;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    GetViewPoint(ViewLocation, ViewRotation);

    // Grab suit la position complète de la caméra, mais conserve la rotation
    // choisie au moment de la saisie (celle de l'objet, ou redressée : bRedresserEnMain).
    if (bIsGrabbing)
    {
        FVector DesiredLocation = ViewLocation + ViewRotation.Vector() * HoldDistance;

        // Mode lancer : l'objet se place en bas à droite de la vue pour dégager l'arc (réserve
        // QA R1). RotateVector exprime le décalage (repère caméra) dans le repère du monde ;
        // le VInterpTo ci-dessous lisse l'aller ET le retour (annulation) : aucun saut.
        if (bModeLancer)
        {
            DesiredLocation += ViewRotation.RotateVector(DecalageModeLancer);
        }

        HeldTargetLocation = FMath::VInterpTo(
            HeldTargetLocation, DesiredLocation, DeltaTime, HoldInterpSpeed);

        PhysicsHandle->SetTargetLocationAndRotation(HeldTargetLocation, HeldTargetRotation);

        // Lancer visé : la prédiction profite de ce Tick déjà existant (pas de Tick en plus),
        // et ne coûte rien hors mode lancer.
        if (bModeLancer)
        {
            MettreAJourTrajectoire(ViewRotation);
        }
        return;
    }

    // Pull ne suit que le Yaw : le Pitch de la caméra ne soulève jamais l'objet.
    const FVector HorizontalForward = FRotator(0.f, ViewRotation.Yaw, 0.f).Vector();
    const FVector OwnerLocation = OwnerActor->GetActorLocation();
    FVector DesiredLocation = OwnerLocation + HorizontalForward * HoldDistance;

    // Cherche le sol SOUS la position voulue à chaque frame : la hauteur peut
    // donc changer quand l'objet monte une marche (PullStepHeight) ou descend une plateforme.
    UWorld* World = GetWorld();
    if (!World)
    {
        ReleaseGrab();
        return;
    }

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PullGround), false);
    QueryParams.AddIgnoredActor(OwnerActor);
    QueryParams.AddIgnoredActor(HeldComponent->GetOwner());

    // Distance entre le point tenu (l'origine du composant) et le bas de l'objet
    // (dette n° 11) : juste si l'origine du mesh n'est pas au centre (pivot à la base…).
    const FBoxSphereBounds& HeldBounds = HeldComponent->Bounds;
    const double HeldBottomZ = HeldBounds.Origin.Z - HeldBounds.BoxExtent.Z;
    const double OriginToBottom = HeldComponent->GetComponentLocation().Z - HeldBottomZ;

    // Hauteur de « marche » que l'objet tiré peut franchir (proche de la marche max du
    // personnage, 45 cm). Le rayon part du BAS de l'objet + cette hauteur (QA T011, R1) :
    // assez haut pour trouver le dessus d'une marche ou d'une rampe devant l'objet, mais
    // sous un plafond (z 320) ou un plateau de table (~75 cm), qu'il ne doit pas toucher.
    // Avant : départ à +500 cm au-dessus du joueur, le rayon touchait le dessus du plafond.
    constexpr double PullStepHeight = 50.0;

    // Départ en X/Y de la position voulue, en Z au-dessus du bas actuel de l'objet ;
    // arrivée 1500 cm sous la position voulue : une descente reste trouvée.
    const FVector TraceStart(DesiredLocation.X, DesiredLocation.Y, HeldBottomZ + PullStepHeight);
    const FVector TraceEnd = DesiredLocation - FVector(0.f, 0.f, 1500.f);

    // Dette n° 9 : un Line Trace s'arrête au premier objet bloquant. Si c'est un objet
    // physique (une autre caisse), on l'ignore et on relance, jusqu'à trouver le sol
    // (bloquant et non simulé) ou ne plus rien toucher.
    constexpr int32 MaxGroundTraces = 8;
    bool bFoundGround = false;
    for (int32 TraceIndex = 0; TraceIndex < MaxGroundTraces; ++TraceIndex)
    {
        FHitResult GroundHit;
        if (!World->LineTraceSingleByChannel(
            GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
        {
            break;
        }

        // T015 : une empreinte collée à un objet n'est pas le sol non plus. Sans ce test,
        // l'objet tiré monterait sur sa propre empreinte.
        UPrimitiveComponent* HitPrimitive = GroundHit.GetComponent();
        const AActor* HitActor = GroundHit.GetActor();
        const bool bPreuveCollee = HitActor && HitActor->IsA<APreuveNettoyable>() && HitActor->GetAttachParentActor();
        if (HitPrimitive && (HitPrimitive->IsSimulatingPhysics() || bPreuveCollee))
        {
            QueryParams.AddIgnoredComponent(HitPrimitive);
            continue;
        }

        DesiredLocation.Z = GroundHit.ImpactPoint.Z + OriginToBottom + 2.f;
        bFoundGround = true;
        break;
    }

    // Au bord d'un vide, on lâche l'objet : il tombe avec la gravité au lieu
    // de rester suspendu à une hauteur mémorisée.
    if (!bFoundGround)
    {
        ReleaseGrab();
        return;
    }

    // Un seul lissage pour X, Y et Z (dette n° 10 : Z était lissé une deuxième fois).
    HeldTargetLocation = FMath::VInterpTo(
        HeldTargetLocation, DesiredLocation, DeltaTime, HoldInterpSpeed);

    // D036 : lacet = lacet de la vue + écart (mémorisé à la saisie, ajusté par la molette) ;
    // tangage et roulis de la saisie conservés. En tournant (ou à la molette), le joueur
    // aligne l'objet long (housse, corps) sur une porte.
    // Pas de lissage ici : le Physics Handle tourne déjà l'objet progressivement (ressort angulaire).
    HeldTargetRotation.Yaw = FRotator::NormalizeAxis(ViewRotation.Yaw + PullYawOffset);
    PhysicsHandle->SetTargetLocationAndRotation(HeldTargetLocation, HeldTargetRotation);
}

void UInteractionComponent::ReleaseGrab()
{
    // Mode lancer : ReleaseGrab LANCE l'objet, à la vitesse que montre la trajectoire
    // (au relâcher du clic droit quand le mode est armé, D019).
    if (bModeLancer)
    {
        if (UPrimitiveComponent* HeldComponent = GetObjetLancable())
        {
            FVector ViewLocation;
            FRotator ViewRotation;
            GetViewPoint(ViewLocation, ViewRotation);

            // Mêmes direction et vitesse que MettreAJourTrajectoire : ce qui est montré est ce qui part.
            const FVector LaunchVelocity = ViewRotation.Vector() * CalculerVitesseLancerVise(HeldComponent);

            // Relâcher d'abord (sinon le Physics Handle retiendrait l'objet), mode lancer coupé.
            RelacherObjet();

            HeldComponent->SetUseCCD(true);

            // On REMPLACE la vitesse (au lieu d'ajouter une impulsion comme Launch) : la petite
            // vitesse héritée du maintien devant la caméra ne vient pas fausser la prédiction.
            HeldComponent->SetPhysicsLinearVelocity(LaunchVelocity);
            return;
        }
    }

    RelacherObjet();
}

void UInteractionComponent::RelacherObjet()
{
    // Le mode lancer n'existe que pendant la tenue : il se coupe à chaque relâchement.
    DefinirModeLancer(false);

    // ReleaseGrab est aussi appelé quand on relâche la touche sans rien tenir :
    // on ne prévient les abonnés que si un objet était vraiment tenu.
    const bool bWasHolding = IsHoldingObject();
    if (bWasHolding)
    {
        PhysicsHandle->ReleaseComponent();
    }

    bIsGrabbing = false;

    if (bWasHolding)
    {
        OnHoldChanged.Broadcast(false);
    }
}

UPrimitiveComponent* UInteractionComponent::GetObjetLancable() const
{
    // Rien n'est tenu, ou l'objet est tiré en Pull : pas de lancer.
    if (!IsHoldingObject() || !bIsGrabbing)
    {
        return nullptr;
    }

    // Le profil lu est celui de l'objet TENU (pas de la cible visée, qui peut différer).
    UPrimitiveComponent* HeldComponent = PhysicsHandle->GrabbedComponent;
    if (!IsValid(HeldComponent) || !ActorAllows(HeldComponent->GetOwner(), EInteractionType::Launch))
    {
        return nullptr;
    }
    return HeldComponent;
}

float UInteractionComponent::CalculerVitesseMaxLancer(const UPrimitiveComponent* Objet) const
{
    // Vitesse de départ = impulsion / masse, plafonnée : un objet lourd part moins vite,
    // un objet très léger ne dépasse jamais MaxLaunchSpeed (formule T002, inchangée).
    const float Mass = Objet ? Objet->GetMass() : 0.f;
    return Mass > KINDA_SMALL_NUMBER
        ? FMath::Min(LaunchImpulse / Mass, MaxLaunchSpeed)
        : MaxLaunchSpeed;
}

float UInteractionComponent::CalculerVitesseLancerVise(const UPrimitiveComponent* Objet) const
{
    // La puissance (0..1) choisit une vitesse entre un minimum et le maximum PROPRE à l'objet :
    // la masse compte toujours (un objet lourd va moins loin), et puissance 1 = lancer direct T002.
    const float VitesseMax = CalculerVitesseMaxLancer(Objet);
    const float VitesseMin = VitesseMax * PuissanceMinimale;
    return FMath::Lerp(VitesseMin, VitesseMax, FMath::Clamp(PuissanceLancer, 0.f, 1.f));
}

void UInteractionComponent::Launch()
{
    // Rien n'est tenu, objet en Pull ou profil sans Launch : l'objet reste tenu (choix T002).
    UPrimitiveComponent* HeldComponent = GetObjetLancable();
    if (!HeldComponent)
    {
        return;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    GetViewPoint(ViewLocation, ViewRotation);
    const FVector LaunchDirection = ViewRotation.Vector();
    const float LaunchSpeed = CalculerVitesseMaxLancer(HeldComponent);

    // Relâcher par le chemin normal : OnHoldChanged(false) part, le prompt réapparaît.
    RelacherObjet();

    // Détection de collision continue : à grande vitesse, l'objet ne peut pas « sauter »
    // par-dessus un mur fin entre deux pas de simulation.
    HeldComponent->SetUseCCD(true);

    // bVelChange = true : la valeur passée est directement un changement de vitesse (cm/s),
    // la masse a déjà été prise en compte au-dessus.
    HeldComponent->AddImpulse(LaunchDirection * LaunchSpeed, NAME_None, true);
}

void UInteractionComponent::BasculerModeLancer()
{
    if (bModeLancer)
    {
        DefinirModeLancer(false);
        return;
    }

    // On n'entre que si l'objet tenu peut vraiment être lancé.
    if (GetObjetLancable())
    {
        DefinirModeLancer(true);
    }
}

void UInteractionComponent::ActionPrincipale()
{
    // Rien n'est tenu : on tente de saisir la cible (Grab vérifie lui-même la cible,
    // le profil et la physique ; viser le vide ne fait donc rien).
    if (!IsHoldingObject())
    {
        Grab();
        return;
    }

    // Objet tiré en Pull : il appartient à la touche R (relâcher R le lâche). Le clic
    // gauche l'ignore, pour ne pas interrompre un Pull en cours.
    if (!bIsGrabbing)
    {
        return;
    }

    // Objet tenu en Grab : ReleaseGrab lance en mode lancer, lâche simplement sinon.
    ReleaseGrab();
}

void UInteractionComponent::EntrerModeLancer()
{
    // GetObjetLancable() rend nullptr si rien n'est tenu, si l'objet est en Pull, s'il a
    // été perdu ou si son profil n'autorise pas Launch. DefinirModeLancer ignore un
    // mode déjà actif.
    if (GetObjetLancable())
    {
        DefinirModeLancer(true);
    }
}

void UInteractionComponent::DesactiverVisee()
{
    // Mode lancer coupé AVANT le relâchement : sinon ReleaseGrab lancerait l'objet (D019).
    DefinirModeLancer(false);
    RelacherObjet();

    // Plus de cible : OnFocusChanged(nullptr) cache le prompt (UWidgetInteraction).
    CurrentFocusComponent = nullptr;
    SetCurrentFocus(nullptr);

    // Plus de Tick : UpdateFocus partirait du point de vue du joueur, qui est désormais
    // la caméra du policier (GetPlayerViewPoint suit la cible de vue).
    SetComponentTickEnabled(false);
}

void UInteractionComponent::QuitterModeLancer()
{
    // DefinirModeLancer ne fait rien (ni diffusion ni masquage) si le mode est déjà coupé.
    DefinirModeLancer(false);
}

void UInteractionComponent::RelacherPull()
{
    // bIsGrabbing vaut vrai pour un objet porté en Grab : relâcher R ne doit pas le lâcher.
    if (IsHoldingObject() && !bIsGrabbing)
    {
        ReleaseGrab();
    }
}

void UInteractionComponent::AjusterPuissanceLancer(float ValeurMolette)
{
    if (!bModeLancer || FMath::IsNearlyZero(ValeurMolette))
    {
        return;
    }

    // Seul le SENS du cran compte (+1 / -1) : un cran = un pas, quelle que soit la souris.
    const float NouvellePuissance = FMath::Clamp(
        PuissanceLancer + FMath::Sign(ValeurMolette) * PasMolette, 0.f, 1.f);
    if (FMath::IsNearlyEqual(NouvellePuissance, PuissanceLancer))
    {
        return; // déjà en butée : pas de diffusion inutile
    }

    PuissanceLancer = NouvellePuissance;
    OnPuissanceLancerChanged.Broadcast(PuissanceLancer);
}

void UInteractionComponent::TournerObjetTenu(float ValeurMolette)
{
    // En mode lancer, la molette appartient à la puissance (AjusterPuissanceLancer).
    if (!IsHoldingObject() || bModeLancer || FMath::IsNearlyZero(ValeurMolette))
    {
        return;
    }

    // D036 (QA T011, R5) : un cran = un pas, quelle que soit la souris. Seul le lacet change,
    // donc l'objet pivote autour de la verticale du MONDE (un FRotator applique le lacet en
    // dernier, autour de l'axe Z du monde) sans changer d'inclinaison.
    // NormalizeAxis garde l'angle entre -180 et 180 (sinon il grossirait à chaque tour).
    // Pas de lissage ici : UpdateHold redonne la cible au Physics Handle à chaque image,
    // et son ressort angulaire tourne l'objet progressivement.
    const double Pas = FMath::Sign(ValeurMolette) * PasRotationMolette;

    if (bIsGrabbing)
    {
        // Grab : le lacet ne suit pas le joueur ; on tourne directement l'orientation tenue.
        HeldTargetRotation.Yaw = FRotator::NormalizeAxis(HeldTargetRotation.Yaw + Pas);
    }
    else
    {
        // Pull : UpdateHold recalcule le lacet à partir de la vue + PullYawOffset à chaque
        // image ; c'est donc l'écart qu'il faut changer (changer le lacet serait écrasé).
        PullYawOffset = FRotator::NormalizeAxis(PullYawOffset + Pas);
    }
}

bool UInteractionComponent::IsModeLancer() const
{
    return bModeLancer;
}

void UInteractionComponent::DefinirModeLancer(bool bActif)
{
    if (bModeLancer == bActif)
    {
        return;
    }

    bModeLancer = bActif;

    // En entrant, l'arc apparaîtra au prochain UpdateHold ; en sortant, on l'efface tout de suite.
    if (!bModeLancer && TrajectoireLancer)
    {
        TrajectoireLancer->Masquer();
    }

    OnModeLancerChanged.Broadcast(bModeLancer);
}

void UInteractionComponent::MettreAJourTrajectoire(const FRotator& ViewRotation)
{
    UPrimitiveComponent* HeldComponent = GetObjetLancable();
    if (!HeldComponent)
    {
        DefinirModeLancer(false);
        return;
    }
    if (!TrajectoireLancer)
    {
        return; // pas d'affichage disponible : le lancer visé marche quand même
    }

    // 30 calculs de position par seconde de vol : assez fin pour un arc lisse et un impact
    // précis, très en dessous du coût d'une image (une trentaine de sweeps au plus par seconde simulée).
    constexpr float FrequencePrediction = 30.f;

    // La prédiction part du CENTRE de l'objet (centre de sa boîte englobante, proche de son
    // centre de masse) avec EXACTEMENT la vitesse que ReleaseGrab lui donnera. C'est la position
    // RÉELLE de l'objet (décalage du mode lancer compris, même pendant la transition) : l'objet
    // part bien de là où l'arc commence. La direction reste celle de la caméra (voir journal R1).
    const FBoxSphereBounds& HeldBounds = HeldComponent->Bounds;
    FPredictProjectilePathParams Params(
        FMath::Min(static_cast<float>(HeldBounds.BoxExtent.GetMin()), RayonPredictionMax),
        HeldBounds.Origin,
        ViewRotation.Vector() * CalculerVitesseLancerVise(HeldComponent),
        TempsMaxPrediction,
        // On teste les collisions avec le canal de l'objet lui-même (PhysicsBody pour le
        // préréglage PhysicsActor) : la trajectoire s'arrête sur ce que l'objet heurterait vraiment.
        HeldComponent->GetCollisionObjectType(),
        GetOwner());
    Params.SimFrequency = FrequencePrediction;
    if (AActor* HeldActor = HeldComponent->GetOwner())
    {
        Params.ActorsToIgnore.Add(HeldActor);
    }
    // OverrideGravityZ reste à 0 : la gravité du monde (World Settings) est utilisée.

    FPredictProjectilePathResult Result;
    const bool bImpact = UGameplayStatics::PredictProjectilePath(this, Params, Result);

    PointsTrajectoire.Reset(Result.PathData.Num());
    for (const FPredictProjectilePathPointData& Point : Result.PathData)
    {
        PointsTrajectoire.Add(Point.Location);
    }

    TrajectoireLancer->AfficherTrajectoire(
        PointsTrajectoire, bImpact, Result.HitResult.ImpactPoint, Result.HitResult.ImpactNormal);
}

bool UInteractionComponent::IsHoldingObject() const
{
    return PhysicsHandle && PhysicsHandle->GrabbedComponent != nullptr;
}
