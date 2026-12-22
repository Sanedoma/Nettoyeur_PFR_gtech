#include "ComposantSaignement.h"

#include "Components/PrimitiveComponent.h"
#include "Corps.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Evidence/EvidenceTypeDataAsset.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "TimerManager.h"

namespace
{
	/** Hauteur de la tache au-dessus du sol (cm) : evite le scintillement (Z-fighting). */
	constexpr float DecalageTacheAuDessusDuSol = 1.0f;

	/** Nombre maximal d'objets physiques ignores avant de trouver le sol (comme le Pull). */
	constexpr int32 MaxTracesSol = 6;
}

UComposantSaignement::UComposantSaignement()
{
	// Pas de Tick : une minuterie suffit (quelques mesures par seconde).
	PrimaryComponentTick.bCanEverTick = false;
}

void UComposantSaignement::BeginPlay()
{
	Super::BeginPlay();

	const AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	if (!Proprietaire || !Monde)
	{
		bActif = false;
		return;
	}

	// T013 : le proprietaire (la housse) appellera Reprendre, apres avoir donne le type de sang.
	if (!bActifAuDepart)
	{
		bActif = false;
		return;
	}

	if (!TypePreuveSang)
	{
		UE_LOG(LogCorps, Warning, TEXT("Saignement de %s : aucun TypePreuveSang (DA_TypePreuve_Sang), l'objet ne saignera pas."),
			*Proprietaire->GetActorNameOrLabel());
		bActif = false;
		return;
	}

	bActif = false;
	Reprendre();
}

void UComposantSaignement::Reprendre()
{
	const AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	if (bActif || !Proprietaire || !Monde || !TypePreuveSang || NombreTachesCreees >= MaxTachesCreees)
	{
		return;
	}

	bActif = true;
	// Repartir d'ici : le chemin fait pendant l'arret (dans la housse) ne compte pas.
	DernierePosition = Proprietaire->GetActorLocation();
	Monde->GetTimerManager().SetTimer(MinuterieMesure, this, &UComposantSaignement::Mesurer,
		FMath::Max(IntervalleVerification, 0.02f), true);
}

void UComposantSaignement::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UComposantSaignement::Arreter()
{
	bActif = false;
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieMesure);
	}
}

void UComposantSaignement::Mesurer()
{
	const AActor* Proprietaire = GetOwner();
	if (!bActif || !Proprietaire)
	{
		Arreter();
		return;
	}

	const FVector Position = Proprietaire->GetActorLocation();
	const float Deplacement = static_cast<float>(FVector::Dist(Position, DernierePosition));
	DernierePosition = Position;

	// Mission finie (ronde, resultat) : la maison ne change plus. Petit tremblement
	// de la physique : on ne compte pas (sinon un objet au repos saignerait lentement).
	if (!UMissionSubsystem::ActionsJoueurPermises(this) || Deplacement < DeplacementMinimal)
	{
		return;
	}

	// N'importe quel deplacement compte (traine, porte, lance, pousse en marchant
	// dessus) : la regle est « l'objet bouge », pas « le joueur le tient ».
	DistanceParcourue += Deplacement;
	if (bDebugSaignement)
	{
		UE_LOG(LogCorps, Display, TEXT("Saignement de %s : +%.1f cm, %.1f / %.1f cm"),
			*Proprietaire->GetActorNameOrLabel(), Deplacement, DistanceParcourue, DistanceEntreTaches);
	}

	if (DistanceParcourue < DistanceEntreTaches)
	{
		return;
	}

	// Pas de sol sous l'objet (lance tres haut) : on garde la distance, la tache
	// sera posee des qu'il y aura un sol sous lui.
	if (!CreerTache())
	{
		return;
	}

	// Remise a 0 (et non -= DistanceEntreTaches) : un grand saut d'un coup (objet
	// teleporte, lancer tres rapide) ne cree jamais plusieurs taches au meme endroit.
	DistanceParcourue = 0.0f;
	++NombreTachesCreees;

	if (NombreTachesCreees >= MaxTachesCreees)
	{
		UE_LOG(LogCorps, Display, TEXT("Saignement de %s : plafond atteint (%d taches), il ne saigne plus."),
			*Proprietaire->GetActorNameOrLabel(), NombreTachesCreees);
		Arreter();
	}
}

bool UComposantSaignement::CreerTache()
{
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	UEvidenceSubsystem* Registre = Monde ? Monde->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (!Proprietaire || !Registre)
	{
		return false;
	}

	// Rayon vers le bas depuis le centre de l'objet. On ignore l'objet lui-meme et
	// le joueur ; un autre objet physique touche (une caisse, une partie) est ignore
	// a son tour et on relance (meme methode que la recherche du sol du Pull).
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(SaignementSol), false);
	Parametres.AddIgnoredActor(Proprietaire);
	if (const APlayerController* Controleur = Monde->GetFirstPlayerController())
	{
		Parametres.AddIgnoredActor(Controleur->GetPawn());
	}

	const FVector Debut = Proprietaire->GetActorLocation();
	const FVector Fin = Debut - FVector::UpVector * HauteurRechercheSol;

	for (int32 Essai = 0; Essai < MaxTracesSol; ++Essai)
	{
		FHitResult Impact;
		if (!Monde->LineTraceSingleByChannel(Impact, Debut, Fin, ECC_Visibility, Parametres))
		{
			break;
		}

		UPrimitiveComponent* Touche = Impact.GetComponent();
		if (Touche && Touche->IsSimulatingPhysics())
		{
			Parametres.AddIgnoredComponent(Touche);
			continue;
		}

		// La tache est posee a plat, tournee comme l'objet (seul le cap compte).
		const FRotator Cap(0.0f, Proprietaire->GetActorRotation().Yaw, 0.0f);
		const FTransform Transform(Cap, Impact.ImpactPoint + FVector::UpVector * DecalageTacheAuDessusDuSol);

		// CreerPreuve (T005) : fait apparaitre BP_TacheSang, origine Joueur, enregistre
		// la preuve ; elle ecrit elle-meme un Warning si le type n'a pas de classe.
		if (!Registre->CreerPreuve(TypePreuveSang, Transform, nullptr, true))
		{
			// Type mal regle (pas de ClasseAApparaitre) : on arrete, sinon le meme
			// Warning reviendrait a chaque mesure.
			Arreter();
			return false;
		}

		UE_LOG(LogCorps, Display, TEXT("Saignement : %s laisse une tache de sang (%d / %d)."),
			*Proprietaire->GetActorNameOrLabel(), NombreTachesCreees + 1, MaxTachesCreees);
		return true;
	}

	if (bDebugSaignement)
	{
		UE_LOG(LogCorps, Display, TEXT("Saignement de %s : pas de sol sous l'objet, tache reportee."),
			*Proprietaire->GetActorNameOrLabel());
	}
	return false;
}
