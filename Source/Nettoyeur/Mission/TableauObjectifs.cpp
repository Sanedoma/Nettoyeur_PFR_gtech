#include "TableauObjectifs.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/**
	 * Reglages par defaut du tableau (modifiables dans le Blueprint) :
	 * ecran de 1000 x 700 pixels a l'echelle 0,2 -> 200 x 140 cm dans le monde
	 * (1 pixel du widget = 1 cm avant l'echelle) ; planche de 210 x 150 cm et
	 * 5 cm d'epaisseur (cube du moteur de 100 cm mis a l'echelle).
	 */
	const FVector2D TailleEcranTableau(1000.0, 700.0);
	constexpr float EchelleEcranTableau = 0.2f;
	const FVector EchellePanneauTableau(0.05f, 2.1f, 1.5f);

	/** Ecran 1 cm devant la face avant de la planche (demi-epaisseur 2,5 cm). */
	constexpr float AvanceEcranTableau = 3.5f;
}

ATableauObjectifs::ATableauObjectifs()
{
	// Pas de Tick d'acteur : le widget se met a jour sur les evenements de la mission.
	PrimaryActorTick.bCanEverTick = false;

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);

	Panneau = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panneau"));
	Panneau->SetupAttachment(Racine);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Panneau->SetStaticMesh(Cube.Object);
	}
	Panneau->SetRelativeScale3D(EchellePanneauTableau);
	Panneau->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	// UWidgetComponent : dessine un widget UMG sur un rectangle place dans le monde.
	// Space = World : il a une position, une taille, il est cache par les murs.
	Ecran = CreateDefaultSubobject<UWidgetComponent>(TEXT("Ecran"));
	Ecran->SetupAttachment(Racine);
	Ecran->SetWidgetSpace(EWidgetSpace::World);
	Ecran->SetDrawSize(TailleEcranTableau);
	Ecran->SetRelativeLocation(FVector(AvanceEcranTableau, 0.0f, 0.0f));
	Ecran->SetRelativeScale3D(FVector(EchelleEcranTableau));

	// L'ecran n'a pas besoin de collision : la planche bloque deja joueur et visee.
	Ecran->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
