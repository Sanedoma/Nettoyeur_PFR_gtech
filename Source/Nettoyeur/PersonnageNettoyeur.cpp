#include "PersonnageNettoyeur.h"

#include "Carry/TrajectoireLancerComponent.h"
#include "InteractionComponent.h"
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
}

bool APersonnageNettoyeur::CanJumpInternal_Implementation() const
{
    return (!InteractionComponent || !InteractionComponent->IsHoldingObject())
        && Super::CanJumpInternal_Implementation();
}
