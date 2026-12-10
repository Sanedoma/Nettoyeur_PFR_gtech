#include "PartieCorps.h"

#include "ComposantSaignement.h"
#include "Components/StaticMeshComponent.h"
#include "Corps.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "UObject/ConstructorHelpers.h"

APartieCorps::APartieCorps()
{
	// Pas de Tick : le saignement utilise une minuterie, le reste reagit aux actions.
	PrimaryActorTick.bCanEverTick = false;

	MeshPartie = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshPartie"));
	SetRootComponent(MeshPartie);

	// Forme par defaut : la sphere du moteur (taille et forme reglees dans le Blueprint).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sphere.Succeeded())
	{
		MeshPartie->SetStaticMesh(Sphere.Object);
	}

	// Objet physique (PhysicsActor bloque aussi la visee, canal Visibility).
	MeshPartie->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	MeshPartie->SetSimulatePhysics(true);
	MeshPartie->SetGenerateOverlapEvents(true);

	// Memes reglages qu'un outil pose (QA T006, P2 et P3) : CCD pour un objet lance
	// (il ne traverse pas un sol fin), le joueur le traverse au lieu de l'ecraser
	// (un objet coince sous la capsule part a grande vitesse), amortissement.
	MeshPartie->BodyInstance.bUseCCD = true;
	MeshPartie->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	MeshPartie->CanCharacterStepUpOn = ECB_No;
	MeshPartie->SetLinearDamping(0.5f);
	MeshPartie->SetAngularDamping(2.0f);

	// Grab (clic droit maintenu) et Launch (lancer vise) passent par le profil (D002, D019).
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Grab);
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Launch);

	ComposantPreuve = CreateDefaultSubobject<UEvidenceComponent>(TEXT("ComposantPreuve"));
	Saignement = CreateDefaultSubobject<UComposantSaignement>(TEXT("Saignement"));
}

void APartieCorps::BeginPlay()
{
	Super::BeginPlay();

	// Une seule source pour la masse : la valeur reglee dans le Blueprint (une tete
	// de 22 cm ne pese pas ce que donnerait le volume de la sphere du moteur).
	if (MeshPartie && MasseKg > UE_KINDA_SMALL_NUMBER)
	{
		MeshPartie->SetMassOverrideInKg(NAME_None, MasseKg, true);
	}
}

bool APartieCorps::EstDansHousse() const
{
	return ComposantPreuve && ComposantPreuve->Emplacement == EEvidenceEmplacement::Contenant;
}

void APartieCorps::LoguerEtat() const
{
	UE_LOG(LogCorps, Display,
		TEXT("Partie %s | %s | Dans la housse = %s | Gravite = %.2f | Emplacement = %s | Taches creees = %d / %d (%.0f cm depuis la derniere)%s"),
		*GetActorNameOrLabel(),
		ComposantPreuve ? *ComposantPreuve->NomAffiche.ToString() : TEXT("?"),
		EstDansHousse() ? TEXT("oui") : TEXT("non"),
		ComposantPreuve ? ComposantPreuve->Gravite : 0.0f,
		ComposantPreuve ? *StaticEnum<EEvidenceEmplacement>()->GetNameStringByValue(static_cast<int64>(ComposantPreuve->Emplacement)) : TEXT("?"),
		Saignement ? Saignement->GetNombreTachesCreees() : 0,
		Saignement ? Saignement->MaxTachesCreees : 0,
		Saignement ? Saignement->GetDistanceDepuisDerniereTache() : 0.0f,
		Saignement && !Saignement->EstActif() ? TEXT(" | ne saigne plus") : TEXT(""));
}
