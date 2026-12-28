#include "Gants.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "UObject/ConstructorHelpers.h"

AGants::AGants()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshGants = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshGants"));
	SetRootComponent(MeshGants);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		MeshGants->SetStaticMesh(Cube.Object);
	}
	MeshGants->SetRelativeScale3D(FVector(0.2f, 0.12f, 0.03f)); // 20 x 12 x 3 cm

	// Seule la visee (canal Visibility) les touche : ils ne genent ni le joueur ni les objets.
	MeshGants->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshGants->SetCollisionResponseToAllChannels(ECR_Ignore);
	MeshGants->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	MeshGants->SetCanEverAffectNavigation(false);

	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Ramasser);

	TextePrompt = NSLOCTEXT("Gants", "Mettre", "F : Mettre les gants");
}
