#include "Armoire.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ComposantContenant.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Armoire"

namespace
{
	/** Encadrement des portes, dans le repere de l'armoire (cm) : centre et demi-tailles. */
	const FVector CentreEncadrement(35.0f, 0.0f, 105.0f);
	const FVector DemiEncadrement(2.0f, 55.0f, 105.0f);

	/** Delai (s) avant de verifier de nouveau que l'encadrement est libre. */
	constexpr float DelaiEssaiSolidite = 0.25f;
}

AArmoire::AArmoire()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	USceneComponent* Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Encombrement = CreateDefaultSubobject<UBoxComponent>(TEXT("Encombrement"));
	Encombrement->SetupAttachment(Racine);
	Encombrement->InitBoxExtent(FVector(37.0f, 55.0f, 105.0f));
	Encombrement->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
	Encombrement->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Encombrement->SetGenerateOverlapEvents(false);
	Encombrement->SetCanEverAffectNavigation(false);

	// Un panneau = le cube du moteur (100 cm) etire a Taille (cm).
	const auto CreerPanneau = [this](const TCHAR* Nom, USceneComponent* Parent, const FVector& Centre, const FVector& Taille)
	{
		UStaticMeshComponent* Panneau = CreateDefaultSubobject<UStaticMeshComponent>(Nom);
		Panneau->SetupAttachment(Parent);
		Panneau->SetStaticMesh(Cube.Object);
		Panneau->SetRelativeLocation(Centre);
		Panneau->SetRelativeScale3D(Taille / 100.0f);
		Panneau->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Panneau->SetGenerateOverlapEvents(false);
		Panneau->CanCharacterStepUpOn = ECB_No;
		return Panneau;
	};
	MeshFond = CreerPanneau(TEXT("MeshFond"), Racine, FVector(-34.5f, 0.0f, 105.0f), FVector(5.0f, 110.0f, 210.0f));
	MeshCoteGauche = CreerPanneau(TEXT("MeshCoteGauche"), Racine, FVector(0.5f, -52.5f, 105.0f), FVector(65.0f, 5.0f, 210.0f));
	MeshCoteDroit = CreerPanneau(TEXT("MeshCoteDroit"), Racine, FVector(0.5f, 52.5f, 105.0f), FVector(65.0f, 5.0f, 210.0f));
	MeshDessus = CreerPanneau(TEXT("MeshDessus"), Racine, FVector(0.5f, 0.0f, 207.5f), FVector(65.0f, 100.0f, 5.0f));
	MeshDessous = CreerPanneau(TEXT("MeshDessous"), Racine, FVector(0.5f, 0.0f, 2.5f), FVector(65.0f, 100.0f, 5.0f));

	// Portes : 55 x 4 x 210 cm, chacune accrochee a son gond, sur l'arete avant.
	GondGauche = CreateDefaultSubobject<USceneComponent>(TEXT("GondGauche"));
	GondGauche->SetupAttachment(Racine);
	GondGauche->SetRelativeLocation(FVector(35.0f, -55.0f, 105.0f));
	GondDroit = CreateDefaultSubobject<USceneComponent>(TEXT("GondDroit"));
	GondDroit->SetupAttachment(Racine);
	GondDroit->SetRelativeLocation(FVector(35.0f, 55.0f, 105.0f));
	MeshPorteGauche = CreerPanneau(TEXT("MeshPorteGauche"), GondGauche, FVector(0.0f, 27.5f, 0.0f), FVector(4.0f, 54.8f, 210.0f));
	MeshPorteDroite = CreerPanneau(TEXT("MeshPorteDroite"), GondDroit, FVector(0.0f, -27.5f, 0.0f), FVector(4.0f, 54.8f, 210.0f));

	// Interieur : 65 x 100 x 200 cm, jusqu'a l'arriere des portes. Un objet repris avec F
	// est pose devant les portes, donc en dehors.
	ZoneDepot = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneDepot"));
	ZoneDepot->SetupAttachment(Racine);
	ZoneDepot->InitBoxExtent(FVector(32.5f, 50.0f, 100.0f));
	ZoneDepot->SetRelativeLocation(FVector(0.5f, 0.0f, 105.0f));
	ZoneDepot->SetCollisionProfileName(TEXT("Trigger"));
	ZoneDepot->SetGenerateOverlapEvents(true);
	ZoneDepot->SetCanEverAffectNavigation(false);
	ZoneDepot->ShapeColor = FColor(0, 200, 0);
	ZoneDepot->SetHiddenInGame(true);

	Depot = CreateDefaultSubobject<UComposantDepot>(TEXT("Depot"));
	Depot->DefinirVolume(ZoneDepot);

	Contenant = CreateDefaultSubobject<UComposantContenant>(TEXT("Contenant"));
	Contenant->DefinirSupport(Encombrement, Depot);
	Contenant->Sortie = ESortieContenant::Devant;
	Contenant->MasseMax = 40.0f;
	Contenant->NombreMax = 8;
	Contenant->TailleMax = 120.0f;
	Contenant->TexteOuvrir = LOCTEXT("Ouvrir", "E : Ouvrir l'armoire");
	Contenant->TexteFermer = LOCTEXT("Fermer", "E : Fermer l'armoire");
	Contenant->TextePlein = LOCTEXT("Plein", "L'armoire est pleine");
	Contenant->TexteTropGrand = LOCTEXT("TropGrand", "Trop grand pour l'armoire");
	Contenant->TexteTropLourd = LOCTEXT("TropLourd", "Trop lourd pour l'armoire");

	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Utiliser);
}

void AArmoire::BeginPlay()
{
	// Avant Super::BeginPlay (qui lance celui des composants) : voir UComposantDepot::DefinirVolume.
	Depot->DefinirVolume(ZoneDepot);
	Contenant->DefinirSupport(Encombrement, Depot);
	Contenant->OnContenantChange.AddUniqueDynamic(this, &AArmoire::GererChangement);

	Super::BeginPlay();

	Ouverture = Contenant->EstOuvert() ? 1.0f : 0.0f;
	PlacerPortes();
	DefinirPortesSolides(false);
	if (!Contenant->EstOuvert())
	{
		EssayerPortesSolides();
	}
}

void AArmoire::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(MinuterieSolidite);
	Super::EndPlay(EndPlayReason);
}

void AArmoire::GererChangement()
{
	// OnContenantChange part aussi quand un objet entre ou sort : les portes sont alors deja a leur place.
	const float Cible = Contenant->EstOuvert() ? 1.0f : 0.0f;
	if (Ouverture != Cible)
	{
		GetWorldTimerManager().ClearTimer(MinuterieSolidite);
		DefinirPortesSolides(false); // AVANT de bouger : elles ne poussent rien
		SetActorTickEnabled(true);
	}
}

void AArmoire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Cible = Contenant->EstOuvert() ? 1.0f : 0.0f;
	Ouverture = FMath::FInterpConstantTo(Ouverture, Cible, DeltaSeconds, 1.0f / FMath::Max(DureeMouvement, 0.05f));
	PlacerPortes();

	if (Ouverture == Cible)
	{
		SetActorTickEnabled(false);
		if (!Contenant->EstOuvert())
		{
			EssayerPortesSolides();
		}
	}
}

void AArmoire::PlacerPortes()
{
	// Les deux portes tournent vers l'avant (+X), en sens inverse l'une de l'autre.
	const float Angle = AngleOuverture * Ouverture;
	GondGauche->SetRelativeRotation(FRotator(0.0f, -Angle, 0.0f));
	GondDroit->SetRelativeRotation(FRotator(0.0f, Angle, 0.0f));
}

void AArmoire::DefinirPortesSolides(bool bSolides)
{
	bPortesSolides = bSolides;
	for (UStaticMeshComponent* Porte : { MeshPorteGauche.Get(), MeshPorteDroite.Get() })
	{
		Porte->SetCollisionResponseToAllChannels(bSolides ? ECR_Block : ECR_Ignore);
		// Toujours : la visee du joueur (touche E) et le regard de la police s'y arretent.
		Porte->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
}

void AArmoire::EssayerPortesSolides()
{
	// Rendre solide une porte imbriquee dans un joueur ou un objet l'ejecterait : on attend.
	FCollisionObjectQueryParams Types;
	Types.AddObjectTypesToQuery(ECC_Pawn);
	Types.AddObjectTypesToQuery(ECC_PhysicsBody);
	const FTransform Repere = GetActorTransform();
	const bool bEncombre = GetWorld()->OverlapAnyTestByObjectType(Repere.TransformPosition(CentreEncadrement),
		Repere.GetRotation(), Types, FCollisionShape::MakeBox(DemiEncadrement * Repere.GetScale3D().GetAbs()));
	if (bEncombre)
	{
		GetWorldTimerManager().SetTimer(MinuterieSolidite, this, &AArmoire::EssayerPortesSolides, DelaiEssaiSolidite, false);
		return;
	}
	DefinirPortesSolides(true);
}

#undef LOCTEXT_NAMESPACE
