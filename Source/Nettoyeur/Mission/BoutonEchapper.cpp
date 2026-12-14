#include "BoutonEchapper.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "MissionSubsystem.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "BoutonEchapper"

ABoutonEchapper::ABoutonEchapper()
{
	// Pas de Tick : le bouton ne reagit qu'a l'appui sur E.
	PrimaryActorTick.bCanEverTick = false;

	MeshBouton = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshBouton"));
	SetRootComponent(MeshBouton);

	// Forme par defaut : le cylindre du moteur, pour que le bouton soit visible et
	// visable des sa pose (la piste art le remplacera). Taille reglee dans le Blueprint.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylindre.Succeeded())
	{
		MeshBouton->SetStaticMesh(Cylindre.Object);
	}

	// Objet fixe qui bloque tout, donc aussi le canal Visibility de la visee.
	MeshBouton->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	// Utiliser passe par le profil, comme Wipe, Grab et Ramasser (D002).
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Utiliser);

	TextePrompt = LOCTEXT("Prompt", "E : S'échapper");
}

void ABoutonEchapper::Utiliser(AActor* Utilisateur)
{
	UWorld* Monde = GetWorld();
	UMissionSubsystem* Mission = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr;
	if (!Mission || Mission->GetPhase() == EPhaseMission::Aucune)
	{
		// Niveau sans ConfigMission : le bouton ne fait rien (pas de plantage).
		UE_LOG(LogMission, Display, TEXT("Bouton S'echapper : aucune mission en cours."));
		return;
	}

	UE_LOG(LogMission, Display, TEXT("Bouton S'echapper utilise par %s."), *GetNameSafe(Utilisateur));
	Mission->Echapper();
}

#undef LOCTEXT_NAMESPACE
