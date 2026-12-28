#include "ComposantContenant.h"

#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Nettoyeur/Corps/ComposantSaignement.h"
#include "Nettoyeur/Corps/Corps.h"
#include "Nettoyeur/Corps/PartieCorps.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/InteractionComponent.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "Nettoyeur/Mission/ZoneDehors.h"
#include "Nettoyeur/Outils/Gants.h"
#include "Nettoyeur/Outils/InventaireComponent.h"
#include "Nettoyeur/Outils/Outil.h"
#include "Nettoyeur/Outils/ToolDataAsset.h"
#include "Nettoyeur/PreuveNettoyable.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogContenant);

#define LOCTEXT_NAMESPACE "Contenant"

namespace
{
	/** Espace (cm) laisse entre le contenant et un objet qui en sort. */
	constexpr float MargeSortie = 5.0f;

	/** Recul (cm) du second essai de TrouverPlace : de quoi passer derriere le joueur (capsule de 68 cm). */
	constexpr float ReculSortie = 75.0f;

	/** Hauteur (cm) laissee sous un objet repose a plat : il ne touche pas le sol au depart. */
	constexpr float MargeSolReprise = 2.0f;

	/**
	 * Marge (cm) ajoutee a l'objet quand on cherche s'il touche une zone Dehors. La zone
	 * commence derriere le mur (a 30 cm de la piece dans L_Maison) : la marge
	 * couvre l'epaisseur du mur, donc le rebord de la fenetre et le seuil de la porte.
	 */
	constexpr float MargeDehors = 25.0f;

	/** Distance (cm) dont le joueur, qui avance encore apres le choc, peut pousser l'objet avec la housse. */
	constexpr float MargePoussee = 100.0f;

	/** Delai (s) pendant lequel un objet deja refuse n'affiche pas de nouveau message. */
	constexpr double DelaiEntreRefus = 3.0;

	/**
	 * Q4 (QA T013) : une place dehors, ou dans l'ouverture d'une fenetre ou d'une porte ?
	 * Les murs n'y repondent pas : une ouverture est libre. On demande donc aux zones Dehors :
	 *   - la place elargie de MargeDehors en touche une ;
	 *   - ou la ligne joueur -> place, prolongee de MargePoussee, en traverse une : place
	 *     au-dela de la zone, ou juste devant une porte ouverte (la housse l'y pousserait).
	 */
	bool EstPlaceDehors(const UWorld* Monde, const APawn* Joueur, const FVector& Centre, const FQuat& Rotation,
		const FVector& DemiTaille)
	{
		const FCollisionShape Elargie = FCollisionShape::MakeBox(DemiTaille + FVector(MargeDehors));
		const FVector Depart = Joueur ? Joueur->GetActorLocation() : Centre;
		const FVector Fin = Centre + (Centre - Depart).GetSafeNormal2D() * MargePoussee;
		for (TActorIterator<AZoneDehors> It(Monde); It; ++It)
		{
			UBoxComponent* Boite = It->Boite;
			FHitResult Traversee;
			if (Boite && (Boite->OverlapComponent(Centre, Rotation, Elargie)
				|| Boite->LineTraceComponent(Traversee, Depart, Fin, FCollisionQueryParams::DefaultQueryParam)))
			{
				return true;
			}
		}
		return false;
	}

	/** Demi-dimensions de l'objet (cm) dans son propre repere : ne dependent pas de son inclinaison. */
	FVector GetDemiTaille(const UPrimitiveComponent& Forme)
	{
		return Forme.GetLocalBounds().BoxExtent * Forme.GetComponentScale().GetAbs();
	}

	/** Demi-largeur d'une boite (demi-tailles Demi, orientation Rotation) dans une direction du monde. */
	double GetDemiLargeur(const FVector& Demi, const FQuat& Rotation, const FVector& Direction)
	{
		return FVector::DotProduct(Rotation.UnrotateVector(Direction).GetAbs(), Demi);
	}

	/** Petit objet au sens de D048 : se porte ou se tire, ou outil pose. Ni gants, ni contenant. */
	bool EstPetitObjet(const AActor& Objet)
	{
		if (Objet.IsA<APawn>() || Objet.IsA<AGants>() || Objet.FindComponentByClass<UComposantContenant>())
		{
			return false;
		}
		if (const AOutil* Outil = Cast<AOutil>(&Objet))
		{
			return Outil->GetEtat() == EEtatOutil::AuSol; // jamais un outil de la ceinture
		}
		const UInteractionProfileComponent* Profil = Objet.FindComponentByClass<UInteractionProfileComponent>();
		return Profil && (Profil->CanPerform(EInteractionType::Grab) || Profil->CanPerform(EInteractionType::Pull));
	}

	/**
	 * Masse (kg) d'un objet a ranger. On lit le reglage quand il existe. Sinon la masse
	 * physique, a relever AVANT de ranger : sans physique ni collision, elle n'est plus fiable.
	 */
	float LireMasse(const AActor& Objet)
	{
		if (const ACorps* Corps = Cast<ACorps>(&Objet))
		{
			return Corps->MasseKg;
		}
		if (const APartieCorps* Partie = Cast<APartieCorps>(&Objet))
		{
			return Partie->MasseKg;
		}
		const AOutil* Outil = Cast<AOutil>(&Objet);
		if (Outil && Outil->DonneesOutil)
		{
			return Outil->DonneesOutil->Poids;
		}
		const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Objet.GetRootComponent());
		return Forme ? Forme->GetMass() : 0.0f;
	}

	/** La preuve de l'objet (s'il en est une) et celles des empreintes collees dessus. */
	TArray<UEvidenceComponent*> LirePreuves(const AActor& Objet)
	{
		TArray<UEvidenceComponent*> Preuves;
		if (UEvidenceComponent* Preuve = Objet.FindComponentByClass<UEvidenceComponent>())
		{
			Preuves.Add(Preuve);
		}
		TArray<AActor*> Attaches;
		Objet.GetAttachedActors(Attaches);
		for (const AActor* Attache : Attaches)
		{
			const APreuveNettoyable* Collee = Cast<APreuveNettoyable>(Attache);
			if (Collee && Collee->ComposantPreuve)
			{
				Preuves.Add(Collee->ComposantPreuve);
			}
		}
		return Preuves;
	}

	/** Nom montre dans « F : Reprendre (...) ». */
	FText LireNom(const AActor& Objet)
	{
		const AOutil* Outil = Cast<AOutil>(&Objet);
		if (Outil && Outil->DonneesOutil)
		{
			return Outil->DonneesOutil->GetNomOutil();
		}
		const UEvidenceComponent* Preuve = Objet.FindComponentByClass<UEvidenceComponent>();
		return Preuve && !Preuve->NomAffiche.IsEmpty() ? Preuve->NomAffiche : LOCTEXT("ObjetSansNom", "Objet");
	}
}

UComposantContenant::UComposantContenant()
{
	// Pas de Tick : tout part d'une touche, d'un depot ou de la zone Dehors.
	PrimaryComponentTick.bCanEverTick = false;

	TexteReprendre = LOCTEXT("Reprendre", "F : Reprendre ({0})");
	TextePasDePlace = LOCTEXT("PasDePlace", "Pas de place pour le ressortir ici");
}

void UComposantContenant::DefinirSupport(UPrimitiveComponent* NouveauSupport, UComposantDepot* NouveauDepot)
{
	Support = NouveauSupport;
	Depot = NouveauDepot;
}

void UComposantContenant::BeginPlay()
{
	Super::BeginPlay();

	bOuvert = bOuvertAuDepart;

	if (!Support || !Depot)
	{
		UE_LOG(LogContenant, Warning, TEXT("Contenant de %s : DefinirSupport n'a pas ete appele, rien ne s'y range."),
			*GetNameSafe(GetOwner()));
		return;
	}

	Depot->OnObjetDepose.AddUniqueDynamic(this, &UComposantContenant::GererDepot);
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UComposantContenant::Demarrer);
}

void UComposantContenant::Demarrer()
{
	const APawn* Joueur = GetJoueur();
	if (UInteractionComponent* Interaction = Joueur ? Joueur->FindComponentByClass<UInteractionComponent>() : nullptr)
	{
		InteractionJoueur = Interaction;
		Interaction->OnHoldChanged.AddUniqueDynamic(this, &UComposantContenant::GererTenue);
	}
}

void UComposantContenant::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Depot)
	{
		Depot->OnObjetDepose.RemoveDynamic(this, &UComposantContenant::GererDepot);
	}
	if (UInteractionComponent* Interaction = InteractionJoueur.Get())
	{
		Interaction->OnHoldChanged.RemoveDynamic(this, &UComposantContenant::GererTenue);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearAllTimersForObject(this);
	}

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// Ouvrir / fermer
// ---------------------------------------------------------------------------

void UComposantContenant::Utiliser()
{
	if (!UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return;
	}

	if (bOuvert)
	{
		Fermer();
	}
	else
	{
		Ouvrir();
	}
}

void UComposantContenant::Ouvrir()
{
	if (bOuvert)
	{
		return;
	}

	bOuvert = true;
	RefusRecents.Reset();
	UE_LOG(LogContenant, Display, TEXT("%s ouvert (%d objet(s) dedans)."), *GetOwner()->GetActorNameOrLabel(), GetContenu().Num());
	NotifierChangement();

	// Ce qui est DEJA dans le volume (objet pose sur le contenant ferme) n'enverra pas
	// de nouvel evenement d'entree : on l'examine maintenant.
	if (Depot)
	{
		Depot->ExaminerObjetsPresents();
	}
}

void UComposantContenant::Fermer()
{
	if (!bOuvert)
	{
		return;
	}

	bOuvert = false;
	UE_LOG(LogContenant, Display, TEXT("%s ferme (%d objet(s) dedans)."), *GetOwner()->GetActorNameOrLabel(), GetContenu().Num());

	// Correctif R1 (QA T009) : un contenant deja DANS une zone Dehors (refuse car ouvert)
	// n'enverra pas de nouvel evenement d'entree. On redemande a chaque zone qu'il
	// chevauche d'appliquer ses regles, comme a l'entree : plein -> evacue, vide ->
	// refuse, tenu par le joueur -> rien (la zone l'examinera quand il le relachera).
	TArray<AActor*> Zones;
	GetOwner()->GetOverlappingActors(Zones, AZoneDehors::StaticClass());
	for (AActor* Acteur : Zones)
	{
		AZoneDehors* Zone = Cast<AZoneDehors>(Acteur);
		if (Zone && Zone->EvacuerSiPossible(GetOwner()))
		{
			break; // evacue : cache, plus rien a examiner
		}
	}

	NotifierChangement();
}

// ---------------------------------------------------------------------------
// Ranger
// ---------------------------------------------------------------------------

void UComposantContenant::GererDepot(AActor* Objet)
{
	// T013 : il vient de sortir, on ne le ravale pas aussitot.
	if (const double* HeureAutorisee = SortisRecemment.Find(Objet))
	{
		if (GetWorld()->GetTimeSeconds() < *HeureAutorisee)
		{
			return;
		}
		SortisRecemment.Remove(Objet);
	}
	RangerSiPossible(Objet);
}

bool UComposantContenant::RangerSiPossible(AActor* Objet)
{
	if (!IsValid(Objet) || !Support || !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return false;
	}

	const ACorps* Corps = Cast<ACorps>(Objet);
	const bool bCorpsOuPartie = Corps || Objet->IsA<APartieCorps>();
	if (!bCorpsOuPartie && (!bAccepteObjets || !EstPetitObjet(*Objet)))
	{
		return false;
	}

	// Deja range (ici ou ailleurs), colle a autre chose, ou deja sorti du jeu (evacue).
	if (Objet->GetAttachParentActor() || !Objet->GetActorEnableCollision())
	{
		return false;
	}

	const FString Nom = GetOwner()->GetActorNameOrLabel();
	if (!bOuvert)
	{
		if (bCorpsOuPartie) // pas de log pour chaque objet frole par un sac ferme
		{
			UE_LOG(LogContenant, Display, TEXT("%s ferme : %s n'est pas range."), *Nom, *Objet->GetActorNameOrLabel());
		}
		return false;
	}

	if (Corps && Corps->EstCloue())
	{
		UE_LOG(LogContenant, Display, TEXT("%s : %s est cloue au sol, il n'est pas range."), *Nom, *Objet->GetActorNameOrLabel());
		return false;
	}

	if (UMissionSubsystem::EstPorteParJoueur(Objet, GetJoueur()))
	{
		UE_LOG(LogContenant, Display, TEXT("%s : %s est porte par le joueur, il n'est pas range."), *Nom, *Objet->GetActorNameOrLabel());
		return false;
	}

	// Limites. La taille est celle de l'objet dans SON repere : un bras de 60 cm fait 60 cm,
	// qu'il soit debout, couche ou en diagonale.
	const UPrimitiveComponent* Forme = Cast<UPrimitiveComponent>(Objet->GetRootComponent());
	const double Taille = Forme ? 2.0 * GetDemiTaille(*Forme).GetMax() : 0.0;
	const float Masse = LireMasse(*Objet);
	if ((Corps && !bAccepteCorps) || (TailleMax > 0.0f && Taille > TailleMax))
	{
		Refuser(Objet, TexteTropGrand);
		return false;
	}
	if (MasseMax > 0.0f && Masse > MasseMax)
	{
		Refuser(Objet, TexteTropLourd);
		return false;
	}
	if ((NombreMax > 0 && GetContenu().Num() >= NombreMax)
		|| (MasseMax > 0.0f && GetMasseContenu() + Masse > MasseMax + UE_KINDA_SMALL_NUMBER))
	{
		Refuser(Objet, TextePlein);
		return false;
	}

	// 1. Sortir l'objet du jeu (physique, collision, cache), comme un objet evacue (T008)...
	UComposantDepot::CacherActeur(Objet);

	// 2. ... l'attacher au contenant : il voyage avec lui (porte, emporte, evacue).
	//    KeepWorldTransform : il reste la ou il est, invisible, sans « soudure » physique.
	Objet->AttachToComponent(Support, FAttachmentTransformRules::KeepWorldTransform);

	// 3. Il ne saigne plus.
	if (UComposantSaignement* Saignement = Objet->FindComponentByClass<UComposantSaignement>())
	{
		Saignement->Arreter();
	}

	// 4. Sa preuve et ses empreintes changent d'emplacement. Cacher l'objet ne cache pas
	//    les acteurs colles dessus : chaque empreinte se cache elle-meme en apprenant son
	//    nouvel emplacement (APreuveNettoyable::MettreAJourVisibilite).
	for (UEvidenceComponent* Preuve : LirePreuves(*Objet))
	{
		Preuve->DefinirEmplacement(EEvidenceEmplacement::Contenant);
	}

	FElementContenu& Element = Contenu.AddDefaulted_GetRef();
	Element.Objet = Objet;
	Element.Masse = Masse;
	UE_LOG(LogContenant, Display, TEXT("%s : %s range (%.1f kg, %.0f cm ; %d objet(s) dedans)."),
		*Nom, *Objet->GetActorNameOrLabel(), Masse, Taille, GetContenu().Num());

	NotifierChangement();
	return true;
}

void UComposantContenant::Refuser(AActor* Objet, const FText& Message)
{
	const double Maintenant = GetWorld()->GetTimeSeconds();
	const double* Precedent = RefusRecents.Find(Objet);
	if (Precedent && Maintenant - *Precedent < DelaiEntreRefus)
	{
		return; // meme depot : il a rebondi, ou un autre de ses composants est entre
	}
	RefusRecents.Add(Objet, Maintenant);

	UE_LOG(LogContenant, Display, TEXT("%s refuse %s : %s"),
		*GetOwner()->GetActorNameOrLabel(), *Objet->GetActorNameOrLabel(), *Message.ToString());
	const APawn* Joueur = GetJoueur();
	if (UInventaireComponent* Inventaire = Joueur ? Joueur->FindComponentByClass<UInventaireComponent>() : nullptr)
	{
		Inventaire->AfficherMessage(Message);
	}
}

void UComposantContenant::GererTenue(bool bTientObjet)
{
	// L'objet refuse est repris en main : le relacher sera un nouveau depot.
	if (bTientObjet && !RefusRecents.IsEmpty())
	{
		const APawn* Joueur = GetJoueur();
		for (auto It = RefusRecents.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || UMissionSubsystem::EstPorteParJoueur(It.Key().Get(), Joueur))
			{
				It.RemoveCurrent();
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Ressortir
// ---------------------------------------------------------------------------

UComposantContenant* UComposantContenant::TrouverVise(const UInteractionComponent* Interaction)
{
	const AActor* Cible = Interaction ? Interaction->GetCibleSaisie() : nullptr;
	return Cible ? Cible->FindComponentByClass<UComposantContenant>() : nullptr;
}

FText UComposantContenant::GetTextePrompt() const
{
	if (!UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return FText::GetEmpty();
	}
	return bOuvert ? TexteFermer : TexteOuvrir;
}

FText UComposantContenant::GetTexteReprendre() const
{
	return PeutReprendre() && UMissionSubsystem::ActionsJoueurPermises(this) ? FText::Format(TexteReprendre, LireNom(*GetContenu().Last())) : FText::GetEmpty();
}

bool UComposantContenant::ReprendreDernier()
{
	if (!PeutReprendre() || !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return false;
	}

	if (SortirObjet(GetContenu().Last(), true))
	{
		return true;
	}

	const APawn* Joueur = GetJoueur();
	if (UInventaireComponent* Inventaire = Joueur ? Joueur->FindComponentByClass<UInventaireComponent>() : nullptr)
	{
		Inventaire->AfficherMessage(TextePasDePlace);
	}
	return false;
}

bool UComposantContenant::SortirObjet(AActor* Objet, bool bPoserAPlat)
{
	const int32 Index = Contenu.IndexOfByPredicate([Objet](const FElementContenu& Element)
	{
		return Element.Objet == Objet;
	});
	FVector Position;
	FQuat Rotation;
	if (!IsValid(Objet) || Index == INDEX_NONE || !TrouverPlace(Objet, bPoserAPlat, Position, Rotation))
	{
		UE_LOG(LogContenant, Display, TEXT("%s : pas de place autour pour %s, il reste dedans."),
			*GetOwner()->GetActorNameOrLabel(), Objet ? *Objet->GetActorNameOrLabel() : TEXT("?"));
		return false;
	}

	// Note AVANT de rendre la collision : l'objet apparait dans le volume, le depot
	// le proposerait tout de suite (voir GererDepot).
	SortisRecemment.Add(Objet, GetWorld()->GetTimeSeconds() + DelaiAvantRerangement);
	Contenu.RemoveAt(Index);

	// L'inverse de RangerSiPossible, dans l'ordre inverse.
	Objet->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Objet->SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	UComposantDepot::MontrerActeur(Objet);

	for (UEvidenceComponent* Preuve : LirePreuves(*Objet))
	{
		Preuve->DefinirEmplacement(EEvidenceEmplacement::Scene);
	}
	if (UComposantSaignement* Saignement = Objet->FindComponentByClass<UComposantSaignement>())
	{
		Saignement->Reprendre();
	}

	UE_LOG(LogContenant, Display, TEXT("%s : %s est sorti (%d objet(s) dedans)."),
		*GetOwner()->GetActorNameOrLabel(), *Objet->GetActorNameOrLabel(), GetContenu().Num());
	NotifierChangement();
	return true;
}

bool UComposantContenant::TrouverPlace(const AActor* Objet, bool bPoserAPlat, FVector& OutPosition, FQuat& OutRotation) const
{
	const UPrimitiveComponent* Forme = Objet ? Cast<UPrimitiveComponent>(Objet->GetRootComponent()) : nullptr;
	if (!Forme || !Support)
	{
		return false;
	}

	const FQuat Cap = FRotator(0.0f, Support->GetComponentRotation().Yaw, 0.0f).Quaternion();
	const FVector DemiObjet = GetDemiTaille(*Forme);
	const FVector DemiSupport = GetDemiTaille(*Support);
	const FVector Depart = Support->Bounds.Origin;
	const double Bas = Depart.Z - Support->Bounds.BoxExtent.Z;

	// Le contenant, son contenu (sans collision) et l'objet lui-meme ne genent pas.
	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(ContenantSortie), false);
	Parametres.AddIgnoredActor(GetOwner());
	Parametres.AddIgnoredActor(Objet);

	/*
	 * Q1 (QA T013) : plus on marche vite, plus la housse est en retard sur la main ; contre
	 * un mur, son centre finit DANS la capsule du joueur. Un rayon parti de la touchait
	 * toujours le joueur, et les quatre cotes etaient refuses. On l'ignore donc pour le
	 * TRAJET seulement : la PLACE, elle, doit rester hors de lui (sinon il serait ejecte).
	 */
	FCollisionQueryParams ParametresTrajet = Parametres;
	const APawn* Joueur = GetJoueur();
	ParametresTrajet.AddIgnoredActor(Joueur);

	// Direction dans le repere du contenant, et decalage lateral (cm).
	struct FEssai { FVector Cote; double Lateral; };
	TArray<FEssai, TInlineAllocator<4>> Essais;
	if (Sortie == ESortieContenant::Devant)
	{
		// Au milieu, puis decale a gauche et a droite (le joueur est souvent devant).
		Essais = { { FVector::ForwardVector, 0.0 }, { FVector::ForwardVector, -DemiSupport.Y }, { FVector::ForwardVector, DemiSupport.Y } };
	}
	else
	{
		// Les deux grands cotes d'abord, puis les deux bouts.
		Essais = { { FVector::RightVector, 0.0 }, { FVector::LeftVector, 0.0 }, { FVector::ForwardVector, 0.0 }, { FVector::BackwardVector, 0.0 } };
	}

	// Si tout est pris (un corps dans un angle), les memes directions un peu plus loin.
	for (const float Recul : { 0.0f, ReculSortie })
	{
		for (const FEssai& Essai : Essais)
		{
			const FVector Direction = Cap.RotateVector(Essai.Cote);
			const FVector Travers = FVector::CrossProduct(FVector::UpVector, Direction);

			if (bPoserAPlat)
			{
				// Couche, sa plus grande dimension en travers : il prend le moins de place
				// possible vers le joueur. Un objet deja large (seau, caisse) reste debout.
				const FVector GrandAxe = DemiObjet.X >= DemiObjet.GetMax() ? FVector::ForwardVector
					: (DemiObjet.Y >= DemiObjet.GetMax() ? FVector::RightVector : FVector::UpVector);
				OutRotation = FQuat::FindBetweenNormals(GrandAxe, Travers);
			}
			else
			{
				// Un corps (162 cm) sort parallele a la housse ; une partie garde son orientation.
				OutRotation = Objet->IsA<ACorps>() ? Cap : Objet->GetActorQuat();
			}

			// Place prise dans cette direction : demi-largeurs projetees (tous deux peuvent
			// etre tournes de travers).
			const double DemiVers = bPoserAPlat
				? GetDemiLargeur(DemiSupport, Support->GetComponentQuat(), Direction)
				: FVector::DotProduct(Essai.Cote.GetAbs(), DemiSupport);
			const double Distance = DemiVers + GetDemiLargeur(DemiObjet, OutRotation, Direction) + MargeSortie + Recul;
			FVector Centre = Depart + Direction * Distance + Travers * Essai.Lateral;
			if (bPoserAPlat)
			{
				Centre.Z = Bas + GetDemiLargeur(DemiObjet, OutRotation, FVector::UpVector) + MargeSolReprise;
			}

			// Rien entre le contenant et la place (sinon l'objet passerait a travers un mur), et
			// la place elle-meme est libre. Canal PhysicsBody : ce qui bloquerait l'objet.
			// Et jamais dehors : ce n'est pas une facon d'evacuer une preuve (Q4).
			if (GetWorld()->LineTraceTestByChannel(Depart, Centre, ECC_PhysicsBody, ParametresTrajet)
				|| GetWorld()->OverlapBlockingTestByChannel(Centre, OutRotation, ECC_PhysicsBody,
					FCollisionShape::MakeBox(DemiObjet), Parametres)
				|| EstPlaceDehors(GetWorld(), Joueur, Centre, OutRotation, DemiObjet))
			{
				continue;
			}

			// Le centre des bornes n'est pas forcement le point de pivot du mesh.
			OutPosition = Centre - OutRotation.RotateVector(Forme->GetLocalBounds().Origin * Forme->GetComponentScale());
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Evacuer, peser
// ---------------------------------------------------------------------------

int32 UComposantContenant::EvacuerContenu()
{
	int32 Nombre = 0;
	for (const AActor* Objet : GetContenu())
	{
		for (UEvidenceComponent* Preuve : LirePreuves(*Objet))
		{
			if (Preuve->Etat != EEvidenceState::Active || Preuve->EstEvacuee())
			{
				continue;
			}
			Preuve->DefinirEmplacement(EEvidenceEmplacement::HorsZone);
			++Nombre;
			UE_LOG(LogContenant, Display, TEXT("Preuve evacuee dehors (dans %s) : %s sur %s, gravite %.2f."),
				*GetOwner()->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(), *Objet->GetActorNameOrLabel(), Preuve->Gravite);
		}
	}
	return Nombre;
}

TArray<AActor*> UComposantContenant::GetContenu() const
{
	TArray<AActor*> Resultat;
	for (const FElementContenu& Element : Contenu)
	{
		if (IsValid(Element.Objet))
		{
			Resultat.Add(Element.Objet);
		}
	}
	return Resultat;
}

float UComposantContenant::GetMasseContenu() const
{
	float Masse = 0.0f;
	for (const FElementContenu& Element : Contenu)
	{
		Masse += IsValid(Element.Objet) ? Element.Masse : 0.0f;
	}
	return Masse;
}

float UComposantContenant::GetFacteurVitesse() const
{
	/*
	 * D037 : Facteur = 1 - (1 - FacteurVitesseCharge) x Min(MasseContenu / MasseReference, 1)
	 *
	 * Exemple de la housse (reference 100 kg, facteur charge 0,4) :
	 *   vide           -> 1                           (aucun effet)
	 *   une tete 5 kg  -> 1 - 0,6 x 0,05 = 0,97
	 *   corps 70 kg    -> 1 - 0,6 x 0,70 = 0,58       (proche de l'ancien 0,6 fixe)
	 *   100 kg ou plus -> 1 - 0,6 x 1    = 0,4        (jamais moins)
	 * Ouvert ou ferme : ce qui est dedans pese pareil.
	 */
	const float Charge = FMath::Min(GetMasseContenu() / FMath::Max(MasseReference, 1.0f), 1.0f);
	const float FacteurMin = FMath::Clamp(FacteurVitesseCharge, 0.1f, 1.0f);
	return 1.0f - (1.0f - FacteurMin) * Charge;
}

void UComposantContenant::NotifierChangement()
{
	OnContenantChange.Broadcast();

	const APawn* Joueur = GetJoueur();
	if (!Joueur)
	{
		return;
	}

	// Regle 8 (T016) : porte, il pese tout de suite son nouveau poids.
	UInventaireComponent* Inventaire = Joueur->FindComponentByClass<UInventaireComponent>();
	if (Inventaire && UMissionSubsystem::EstPorteParJoueur(GetOwner(), Joueur))
	{
		Inventaire->MettreAJourVitesse();
	}

	// Vise : le prompt relit ses lignes (« Ouvrir » devient « Fermer », nom du dernier objet).
	UInteractionComponent* Interaction = Joueur->FindComponentByClass<UInteractionComponent>();
	if (Interaction && TrouverVise(Interaction) == this)
	{
		Interaction->SignalerChangementCible();
	}
}

APawn* UComposantContenant::GetJoueur() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Controleur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

void UComposantContenant::LoguerEtat() const
{
	FString Liste;
	for (const FElementContenu& Element : Contenu)
	{
		if (IsValid(Element.Objet))
		{
			Liste += FString::Printf(TEXT("%s%s (%.1f kg)"), Liste.IsEmpty() ? TEXT("") : TEXT(", "),
				*Element.Objet->GetActorNameOrLabel(), Element.Masse);
		}
	}

	// « 4/- » : pas de limite.
	const auto Limite = [](double Valeur) { return Valeur > 0.0 ? FString::SanitizeFloat(Valeur, 0) : FString(TEXT("-")); };
	UE_LOG(LogContenant, Display,
		TEXT("Contenant %s | %s | %d/%s objet(s) : %s | Masse = %.1f/%s kg | Taille max = %s cm | Facteur de vitesse = %.2f | Contenu cache a la police = %s | Sorti du jeu = %s"),
		*GetOwner()->GetActorNameOrLabel(),
		bOuvert ? TEXT("ouvert") : TEXT("ferme"),
		GetContenu().Num(), *Limite(NombreMax),
		Liste.IsEmpty() ? TEXT("(vide)") : *Liste,
		GetMasseContenu(), *Limite(MasseMax), *Limite(TailleMax),
		GetFacteurVitesse(),
		DissimuleContenu() ? TEXT("oui") : TEXT("non"),
		GetOwner()->IsHidden() ? TEXT("oui") : TEXT("non"));
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Commande console (tests en PIE, utilisee par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	void ExecuterContenant(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		// Commande tapee depuis le monde de l'editeur : on cherche le monde de jeu (PIE).
		UWorld* Monde = MondeDonne && MondeDonne->IsGameWorld() ? MondeDonne : nullptr;
		if (!Monde && GEngine)
		{
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				if (Contexte.World() && Contexte.World()->IsGameWorld())
				{
					Monde = Contexte.World();
					break;
				}
			}
		}
		if (!Monde)
		{
			UE_LOG(LogContenant, Warning, TEXT("Aucun monde de jeu : lancer Play (PIE) avant la commande."));
			return;
		}

		int32 Nombre = 0;
		for (TActorIterator<AActor> It(Monde); It; ++It)
		{
			if (const UComposantContenant* Contenant = It->FindComponentByClass<UComposantContenant>())
			{
				Contenant->LoguerEtat();
				++Nombre;
			}
		}
		UE_LOG(LogContenant, Display, TEXT("Nettoyeur.Contenant : %d contenant(s) dans le niveau."), Nombre);
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeContenant(
		TEXT("Nettoyeur.Contenant"),
		TEXT("Ecrit l'etat de tous les contenants : housse, sacs, armoires (LogContenant)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterContenant));
}

#endif // !UE_BUILD_SHIPPING
