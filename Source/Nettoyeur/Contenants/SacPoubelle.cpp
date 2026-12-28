#include "SacPoubelle.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ComposantContenant.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "SacPoubelle"

ASacPoubelle::ASacPoubelle()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));

	// Sac : 45 x 45 x 50 cm (cube du moteur de 100 cm, centre).
	MeshSac = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshSac"));
	SetRootComponent(MeshSac);
	MeshSac->SetStaticMesh(Cube.Object);
	MeshSac->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.5f));
	MeshSac->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	// D037, D045 : intangible pour le joueur, comme la housse et les petits objets.
	MeshSac->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	MeshSac->SetSimulatePhysics(true);
	MeshSac->SetGenerateOverlapEvents(true);
	MeshSac->CanCharacterStepUpOn = ECB_No;
	MeshSac->SetLinearDamping(0.2f);
	MeshSac->SetAngularDamping(2.0f);

	// Noeud : 15 cm, pose sur le dessus. Echelle absolue : il ne subit pas celle du sac.
	MeshNoeud = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshNoeud"));
	MeshNoeud->SetupAttachment(MeshSac);
	MeshNoeud->SetUsingAbsoluteScale(true);
	MeshNoeud->SetStaticMesh(Cone.Object);
	MeshNoeud->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f)); // en % du sac : 65 x 0,5 = 32,5 cm
	MeshNoeud->SetRelativeScale3D(FVector(0.15f));
	MeshNoeud->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	MeshNoeud->SetGenerateOverlapEvents(false);
	MeshNoeud->SetCanEverAffectNavigation(false);

	// Ouverture : plaque de 36 x 36 x 1 cm, qui depasse le dessus de 0,5 cm.
	MeshOuverture = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshOuverture"));
	MeshOuverture->SetupAttachment(MeshSac);
	MeshOuverture->SetUsingAbsoluteScale(true);
	MeshOuverture->SetStaticMesh(Cube.Object);
	MeshOuverture->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f)); // en % du sac : le dessus
	MeshOuverture->SetRelativeScale3D(FVector(0.36f, 0.36f, 0.01f));
	MeshOuverture->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	MeshOuverture->SetGenerateOverlapEvents(false);
	MeshOuverture->SetCanEverAffectNavigation(false);
	MeshOuverture->SetVisibility(false);

	/*
	 * Volume de depot : 52 x 52 x 70 cm, du bas du sac a 20 cm au-dessus. Il depasse les
	 * cotes de 3,5 cm : un objet qui touche le sac est dedans, mais un objet repris avec F
	 * (pose a 5 cm) est dehors.
	 */
	ZoneDepot = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneDepot"));
	ZoneDepot->SetupAttachment(MeshSac);
	ZoneDepot->SetUsingAbsoluteScale(true);
	ZoneDepot->InitBoxExtent(FVector(26.0f, 26.0f, 35.0f));
	ZoneDepot->SetRelativeLocation(FVector(0.0f, 0.0f, 20.0f)); // 20 x 0,5 = 10 cm
	ZoneDepot->SetCollisionProfileName(TEXT("Trigger"));
	ZoneDepot->SetGenerateOverlapEvents(true);
	ZoneDepot->SetCanEverAffectNavigation(false);
	ZoneDepot->ShapeColor = FColor(0, 200, 0);
	ZoneDepot->SetHiddenInGame(true);

	Depot = CreateDefaultSubobject<UComposantDepot>(TEXT("Depot"));
	Depot->DefinirVolume(ZoneDepot);

	Contenant = CreateDefaultSubobject<UComposantContenant>(TEXT("Contenant"));
	Contenant->DefinirSupport(MeshSac, Depot);
	Contenant->MasseMax = 15.0f;
	Contenant->NombreMax = 4;
	Contenant->TailleMax = 88.0f; // une jambe mesure 85 cm, la chaise (90 cm) ne doit pas entrer
	Contenant->MasseReference = 30.0f; // plein (15 kg) : 1 - 0,6 x 0,5 = 70 % de la vitesse
	Contenant->TexteOuvrir = LOCTEXT("Ouvrir", "E : Ouvrir le sac poubelle");
	Contenant->TexteFermer = LOCTEXT("Fermer", "E : Fermer le sac poubelle");
	Contenant->TextePlein = LOCTEXT("Plein", "Le sac est plein");
	Contenant->TexteTropGrand = LOCTEXT("TropGrand", "Trop grand pour le sac");
	Contenant->TexteTropLourd = LOCTEXT("TropLourd", "Trop lourd pour le sac");
	Contenant->TexteOuvertDehors = LOCTEXT("OuvertDehors", "Ferme le sac d'abord");
	Contenant->TexteVideDehors = LOCTEXT("VideDehors", "Le sac est vide");

	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Grab);
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Launch);
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Utiliser);
	ProfilInteractions->bRedresserEnMain = true; // porte par le haut : l'ouverture reste en haut
}

void ASacPoubelle::BeginPlay()
{
	// Avant Super::BeginPlay (qui lance celui des composants) : voir UComposantDepot::DefinirVolume.
	Depot->DefinirVolume(ZoneDepot);
	Contenant->DefinirSupport(MeshSac, Depot);
	Contenant->OnContenantChange.AddUniqueDynamic(this, &ASacPoubelle::MettreAJourApparence);

	Super::BeginPlay();

	MeshSac->SetMassOverrideInKg(NAME_None, MasseKg, true);
	MettreAJourApparence();
}

void ASacPoubelle::MettreAJourApparence()
{
	MeshNoeud->SetVisibility(!Contenant->EstOuvert());
	MeshOuverture->SetVisibility(Contenant->EstOuvert());
}

#undef LOCTEXT_NAMESPACE
