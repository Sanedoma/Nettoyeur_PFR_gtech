#include "ComposantDepot.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "MissionSubsystem.h"
#include "Nettoyeur/InteractionComponent.h"
#include "TimerManager.h"

UComposantDepot::UComposantDepot()
{
	// Pas de Tick : evenement d'entree + minuteries courtes, seulement si besoin.
	PrimaryComponentTick.bCanEverTick = false;
}

void UComposantDepot::DefinirVolume(UPrimitiveComponent* NouveauVolume)
{
	Volume = NouveauVolume;
}

void UComposantDepot::BeginPlay()
{
	Super::BeginPlay();

	if (!Volume)
	{
		UE_LOG(LogMission, Warning, TEXT("ComposantDepot de %s : aucun volume a surveiller (DefinirVolume oublie)."),
			*GetNameSafe(GetOwner()));
		return;
	}

	// L'evenement « un composant commence a chevaucher le volume ».
	Volume->OnComponentBeginOverlap.AddUniqueDynamic(this, &UComposantDepot::GererEntree);

	// Un objet pose DANS le volume au depart n'envoie pas d'evenement d'entree (les
	// chevauchements du debut sont calcules avant l'abonnement). On le traite au
	// prochain passage des minuteries : tous les acteurs ont alors fait leur BeginPlay.
	// (Et le personnage du joueur existe : on peut s'abonner a lui, T013.)
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().SetTimerForNextTick(this, &UComposantDepot::Demarrer);
	}
}

void UComposantDepot::Demarrer()
{
	EcouterJoueur();
	if (bExaminerAuDepart)
	{
		ExaminerObjetsPresents();
	}
}

void UComposantDepot::EcouterJoueur()
{
	if (InteractionJoueur.IsValid())
	{
		return;
	}

	const APawn* Joueur = GetJoueur();
	if (UInteractionComponent* Interaction = Joueur ? Joueur->FindComponentByClass<UInteractionComponent>() : nullptr)
	{
		InteractionJoueur = Interaction;
		Interaction->OnHoldChanged.AddUniqueDynamic(this, &UComposantDepot::GererTenue);
	}
}

void UComposantDepot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Volume)
	{
		Volume->OnComponentBeginOverlap.RemoveDynamic(this, &UComposantDepot::GererEntree);
	}

	if (UInteractionComponent* Interaction = InteractionJoueur.Get())
	{
		Interaction->OnHoldChanged.RemoveDynamic(this, &UComposantDepot::GererTenue);
	}

	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}
	ObjetsTenus.Reset();
	EntreesAExaminer.Reset();

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// Detection (code deplace de AZoneDehors, T008, sans changement de comportement)
// ---------------------------------------------------------------------------

void UComposantDepot::GererEntree(UPrimitiveComponent* ComposantVolume, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
	int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage)
{
	if (!EstCandidat(AutreActeur))
	{
		return;
	}

	/*
	 * On n'agit PAS pendant l'evenement, mais au prochain passage des minuteries
	 * (souvent dans la meme image, juste apres la fonction en cours : QA T008). Raisons :
	 * - l'evenement part souvent AU MILIEU d'une autre fonction. Ex. : AOutil::Poser
	 *   (touche G) rend la collision a l'outil -> l'evenement part -> puis Poser
	 *   REMET la physique. Cache tout de suite, l'outil retomberait sans fin ;
	 * - il part aussi pendant la mise a jour de la physique (objet lance).
	 */
	EcouterJoueur(); // secours, si le joueur n'existait pas encore au debut
	DiffererExamen(AutreActeur);
}

void UComposantDepot::GererTenue(bool bTientObjet)
{
	if (!Volume)
	{
		return;
	}

	if (bTientObjet)
	{
		// N2 et N3 (QA T011) : un objet DEJA dans le volume et repris par le joueur n'enverra
		// pas de nouvel evenement d'entree. ExaminerObjet le met dans ObjetsTenus ; sans cela,
		// le relacher ou le lancer sur place passait inapercu.
		const APawn* Joueur = GetJoueur();
		TArray<AActor*> Presents;
		Volume->GetOverlappingActors(Presents);
		for (AActor* Acteur : Presents)
		{
			if (UMissionSubsystem::EstPorteParJoueur(Acteur, Joueur))
			{
				ExaminerObjet(Acteur);
			}
		}
		return;
	}

	/*
	 * Lache ou lance : on retient MAINTENANT ce qui est dans le volume. La minuterie
	 * (0,2 s) seule pourrait arriver trop tard : a 1500 cm/s, un objet fait 300 cm en
	 * 0,2 s, il peut etre deja ressorti du volume et serait oublie.
	 * L'examen lui-meme est differe : OnHoldChanged part AVANT que ReleaseGrab donne sa
	 * vitesse a l'objet lance, il ne faut pas couper sa physique au milieu.
	 */
	const APawn* Joueur = GetJoueur();
	for (int32 Index = ObjetsTenus.Num() - 1; Index >= 0; --Index)
	{
		AActor* Acteur = ObjetsTenus[Index].Get();
		if (IsValid(Acteur) && Volume->IsOverlappingActor(Acteur) && !UMissionSubsystem::EstPorteParJoueur(Acteur, Joueur))
		{
			ObjetsTenus.RemoveAt(Index);
			DiffererExamen(Acteur);
		}
	}
}

void UComposantDepot::DiffererExamen(AActor* Acteur)
{
	const bool bPremiereEntree = EntreesAExaminer.IsEmpty();
	EntreesAExaminer.AddUnique(TWeakObjectPtr<AActor>(Acteur));
	if (bPremiereEntree)
	{
		if (UWorld* Monde = GetWorld())
		{
			Monde->GetTimerManager().SetTimerForNextTick(this, &UComposantDepot::ExaminerEntrees);
		}
	}
}

void UComposantDepot::ExaminerEntrees()
{
	// Copie puis vidage : un examen peut provoquer de nouvelles entrees (rare), elles
	// seront traitees au passage suivant sans modifier la liste qu'on parcourt.
	const TArray<TWeakObjectPtr<AActor>> Entrees = EntreesAExaminer;
	EntreesAExaminer.Reset();

	for (const TWeakObjectPtr<AActor>& Entree : Entrees)
	{
		// On ne reverifie pas que l'objet est encore dedans : il y est entre, cela
		// suffit (un objet lance tres vite peut deja avoir traverse le volume).
		if (AActor* Acteur = Entree.Get())
		{
			ExaminerObjet(Acteur);
		}
	}
}

void UComposantDepot::ExaminerObjetsPresents()
{
	if (!Volume)
	{
		return;
	}

	TArray<AActor*> Presents;
	Volume->GetOverlappingActors(Presents);
	for (AActor* Acteur : Presents)
	{
		ExaminerObjet(Acteur);
	}
}

void UComposantDepot::ExaminerObjet(AActor* Acteur)
{
	if (!EstCandidat(Acteur))
	{
		return;
	}

	// Objet tenu (Grab / Pull) ou attache au joueur : pas depose MAINTENANT. On le
	// surveille : s'il est relache ou lance alors qu'il est encore dans le volume,
	// il sera depose (l'evenement d'entree ne repartira pas : il est deja dedans).
	if (UMissionSubsystem::EstPorteParJoueur(Acteur, GetJoueur()))
	{
		ObjetsTenus.AddUnique(TWeakObjectPtr<AActor>(Acteur));

		UWorld* Monde = GetWorld();
		if (Monde && !Monde->GetTimerManager().IsTimerActive(MinuterieObjetsTenus))
		{
			Monde->GetTimerManager().SetTimer(MinuterieObjetsTenus, this, &UComposantDepot::VerifierObjetsTenus,
				FMath::Max(IntervalleVerification, 0.05f), true);
		}
		return;
	}

	// Le proprietaire applique ses regles (evacuer, ranger, refuser...).
	OnObjetDepose.Broadcast(Acteur);
}

void UComposantDepot::VerifierObjetsTenus()
{
	const APawn* Joueur = GetJoueur();

	// A l'envers : RemoveAt ne decale que les elements deja vus.
	for (int32 Index = ObjetsTenus.Num() - 1; Index >= 0; --Index)
	{
		AActor* Acteur = ObjetsTenus[Index].Get();

		// Detruit, ou sorti du volume (le joueur est reparti avec) : on oublie.
		if (!IsValid(Acteur) || !Volume || !Volume->IsOverlappingActor(Acteur))
		{
			ObjetsTenus.RemoveAt(Index);
			continue;
		}

		// Toujours porte : on attend.
		if (UMissionSubsystem::EstPorteParJoueur(Acteur, Joueur))
		{
			continue;
		}

		// Relache ou lance DANS le volume : depose.
		ObjetsTenus.RemoveAt(Index);
		OnObjetDepose.Broadcast(Acteur);
	}

	// Plus rien a surveiller : la minuterie s'arrete (aucun cout quand le volume est vide).
	if (ObjetsTenus.IsEmpty())
	{
		if (UWorld* Monde = GetWorld())
		{
			Monde->GetTimerManager().ClearTimer(MinuterieObjetsTenus);
		}
	}
}

bool UComposantDepot::EstCandidat(const AActor* Acteur) const
{
	// Le joueur (et tout pion) ne depose rien ; le proprietaire ne se depose pas
	// dans lui-meme ; un objet deja attache au proprietaire (contenu de la housse)
	// est deja range. Le tri fin (preuve ? outil ?) est fait par le proprietaire.
	const AActor* Proprietaire = GetOwner();
	return IsValid(Acteur)
		&& !Acteur->IsA<APawn>()
		&& Acteur != Proprietaire
		&& !(Proprietaire && Acteur->IsAttachedTo(Proprietaire));
}

APawn* UComposantDepot::GetJoueur() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

void UComposantDepot::CacherActeur(AActor* Acteur)
{
	if (!Acteur)
	{
		return;
	}

	/*
	 * CACHER plutot que DETRUIRE (choix T008) : l'acteur reste en memoire, donc son
	 * UEvidenceComponent reste dans le registre et la preuve continue d'etre comptee.
	 * Ordre : physique coupee AVANT la collision (un corps qui simule sans collision
	 * tomberait sans fin), puis l'acteur est cache.
	 */
	TInlineComponentArray<UPrimitiveComponent*> Primitives(Acteur);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive && Primitive->IsSimulatingPhysics())
		{
			Primitive->SetSimulatePhysics(false);
		}
	}

	Acteur->SetActorEnableCollision(false);
	Acteur->SetActorHiddenInGame(true);
}

void UComposantDepot::MontrerActeur(AActor* Acteur)
{
	UPrimitiveComponent* Racine = Acteur ? Cast<UPrimitiveComponent>(Acteur->GetRootComponent()) : nullptr;
	if (!Racine)
	{
		return;
	}

	// Ordre inverse de CacherActeur : la collision revient AVANT la physique, sinon
	// l'objet commencerait a tomber a travers le sol.
	Acteur->SetActorHiddenInGame(false);
	Acteur->SetActorEnableCollision(true);
	Racine->SetSimulatePhysics(true);
	Racine->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Racine->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	Racine->WakeRigidBody();
}
