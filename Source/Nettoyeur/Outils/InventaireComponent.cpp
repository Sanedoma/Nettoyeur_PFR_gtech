#include "InventaireComponent.h"

#include "Engine/StaticMesh.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "Nettoyeur/Contenants/ComposantContenant.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/InteractionComponent.h"
#include "Nettoyeur/Mission/ComposantDepot.h"
#include "Nettoyeur/Mission/MissionDataAsset.h"
#include "Nettoyeur/Mission/MissionSubsystem.h"
#include "Gants.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Outil.h"
#include "OutilLampeUV.h"
#include "ToolDataAsset.h"

DEFINE_LOG_CATEGORY(LogOutils);

#define LOCTEXT_NAMESPACE "InventaireComponent"

UInventaireComponent::UInventaireComponent()
{
	// Pas de Tick : la ceinture ne change que sur une touche ou un evenement.
	PrimaryComponentTick.bCanEverTick = false;

	TexteCeinturePleine = LOCTEXT("CeinturePleine", "Ceinture pleine : G pour lâcher l'outil en main");
}

void UInventaireComponent::BeginPlay()
{
	Super::BeginPlay();

	// Emplacements vides (nullptr), nombre reglable dans les Details.
	Emplacements.Init(nullptr, FMath::Max(NombreEmplacements, 1));
	IndexEnMain = INDEX_NONE;

	AActor* Proprietaire = GetOwner();
	ComposantInteraction = Proprietaire ? Proprietaire->FindComponentByClass<UInteractionComponent>() : nullptr;
	if (ComposantInteraction)
	{
		// Une saisie reussie (Grab ou Pull) diffuse OnHoldChanged(true) : on y range
		// l'outil en main. InteractionComponent n'a pas besoin de connaitre l'inventaire.
		ComposantInteraction->OnHoldChanged.AddUniqueDynamic(this, &UInventaireComponent::GererChangementTenue);
	}
	else
	{
		UE_LOG(LogOutils, Warning, TEXT("InventaireComponent : aucun InteractionComponent sur %s, F (ramasser) est inactif."),
			*GetNameSafe(Proprietaire));
	}

	// Les outils portes voyagent attaches a la camera (en main : visibles devant elle).
	// Sans camera, on prend la racine de l'acteur : l'outil suit le joueur quand meme.
	SupportOutils = Proprietaire ? Proprietaire->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!SupportOutils && Proprietaire)
	{
		SupportOutils = Proprietaire->GetRootComponent();
	}

	// Vitesse sans charge : celle reglee sur le Character Movement (Class Defaults du
	// Blueprint du personnage), pour ne pas la recopier ici.
	const ACharacter* Personnage = Cast<ACharacter>(Proprietaire);
	const UCharacterMovementComponent* Mouvement = Personnage ? Personnage->GetCharacterMovement() : nullptr;
	VitesseBase = Mouvement ? Mouvement->MaxWalkSpeed : 0.0f;

	// T015 : gants des le depart. L'ordre des BeginPlay n'est pas garanti : la mission a
	// peut-etre deja demarre (appel direct), ou demarrera apres nous (abonnement).
	if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		Mission->OnPhaseChange.AddUniqueDynamic(this, &UInventaireComponent::GererPhaseMission);
		GererPhaseMission(Mission->GetPhase());
	}

	// La barre s'est peut-etre construite avant nous : elle se remet a jour ici.
	NotifierChangement();
}

void UInventaireComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ComposantInteraction)
	{
		ComposantInteraction->OnHoldChanged.RemoveDynamic(this, &UInventaireComponent::GererChangementTenue);
	}
	if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		Mission->OnPhaseChange.RemoveDynamic(this, &UInventaireComponent::GererPhaseMission);
	}

	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------
// Ramasser / lacher
// ---------------------------------------------------------------------------

bool UInventaireComponent::RamasserOutilVise()
{
	// La visee unique du projet dit ce qu'on regarde ; le profil dit si on peut le ramasser.
	if (!ComposantInteraction || !ComposantInteraction->CanFocusPerform(EInteractionType::Ramasser))
	{
		return false;
	}

	// T015 : des gants ne vont pas dans la ceinture, on les met. Meme regle que pour un
	// outil : pas pendant qu'on porte un objet (D021).
	if (AGants* Gants = Cast<AGants>(ComposantInteraction->GetCurrentFocus()))
	{
		if (bPorteGants || MainsOccupees())
		{
			return false;
		}
		UComposantDepot::CacherActeur(Gants);
		MettreGants();
		return true;
	}

	return Ramasser(Cast<AOutil>(ComposantInteraction->GetCurrentFocus()));
}

void UInventaireComponent::MettreGants()
{
	if (bPorteGants)
	{
		return;
	}

	bPorteGants = true;
	UE_LOG(LogOutils, Display, TEXT("Gants mis : le joueur ne laisse plus d'empreintes."));
	OnInventaireChange.Broadcast(); // la barre et le prompt ; ni place ni poids, la vitesse ne change pas
}

void UInventaireComponent::GererPhaseMission(EPhaseMission NouvellePhase)
{
	const UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr;
	const UMissionDataAsset* Donnees = Mission ? Mission->GetMission() : nullptr;
	if (NouvellePhase == EPhaseMission::Nettoyage && Donnees && Donnees->bCommencerAvecGants)
	{
		MettreGants();
	}
}

bool UInventaireComponent::Ramasser(AOutil* Outil)
{
	if (!IsValid(Outil) || Outil->GetEtat() != EEtatOutil::AuSol || Emplacements.Contains(Outil))
	{
		return false;
	}

	// D021 : les mains portent deja un objet, on ne ramasse pas en plus.
	if (MainsOccupees())
	{
		return false;
	}

	OublierOutilsDetruits();

	// Premier emplacement libre (Find rend INDEX_NONE s'il n'y en a pas).
	const int32 Libre = Emplacements.Find(nullptr);
	if (Libre == INDEX_NONE)
	{
		UE_LOG(LogOutils, Display, TEXT("Ramassage refuse : ceinture pleine (%s reste au sol)."), *Outil->GetActorNameOrLabel());
		OnMessageInventaire.Broadcast(TexteCeinturePleine);
		return false;
	}

	Emplacements[Libre] = Outil;
	Outil->Ranger(SupportOutils);

	UE_LOG(LogOutils, Display, TEXT("Outil ramasse : %s dans l'emplacement %d."), *Outil->GetActorNameOrLabel(), Libre + 1);
	NotifierChangement();
	return true;
}

bool UInventaireComponent::LacherDansContenantVise(AOutil& Outil)
{
	const AActor* Cible = ComposantInteraction ? ComposantInteraction->GetCurrentFocus() : nullptr;
	UComposantContenant* Contenant = Cible ? Cible->FindComponentByClass<UComposantContenant>() : nullptr;
	if (!Contenant || !Contenant->EstOuvert() || !Contenant->bAccepteObjets || !UMissionSubsystem::ActionsJoueurPermises(this))
	{
		return false; // G ordinaire : pose devant le joueur
	}

	// Un outil attache au joueur n'est jamais range : on le pose d'abord dans le contenant.
	// Le depot peut l'avaler tout de suite (ou la zone Dehors le sortir du jeu) : dans les
	// deux cas il n'a plus de collision, et il n'est plus au joueur.
	Contenant->OublierRefus(&Outil);
	Outil.Poser(Cible->GetActorLocation(), Outil.GetActorRotation());
	if (Outil.GetActorEnableCollision() && !Contenant->RangerSiPossible(&Outil))
	{
		// Refuse (le contenant a dit pourquoi) : il revient en main, comme si de rien n'etait.
		Outil.PrendreEnMain(SupportOutils);
		return true;
	}

	Emplacements[IndexEnMain] = nullptr;
	IndexEnMain = INDEX_NONE;
	NotifierChangement();
	return true;
}

void UInventaireComponent::LacherOutilEnMain()
{
	AOutil* Outil = GetOutilEnMain();
	if (!Outil)
	{
		return;
	}

	AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}

	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}

	// T016 : un contenant ouvert est vise, l'outil va dedans.
	if (LacherDansContenantVise(*Outil))
	{
		return;
	}

	FVector PositionYeux;
	FRotator RotationYeux;
	Proprietaire->GetActorEyesViewPoint(PositionYeux, RotationYeux);

	// On ne garde que le cap (Yaw) : on pose DEVANT le joueur, a plat, que l'on
	// regarde ses pieds ou le plafond. Avec le regard vers le bas, l'ancien point de
	// depot tombait contre la capsule du joueur, et la physique ejectait l'outil (QA T006, P2-bis).
	const FVector Devant = FRotator(0.0f, RotationYeux.Yaw, 0.0f).Vector();
	FRotator RotationDepot(0.0f, RotationYeux.Yaw, 0.0f);

	// Demi-dimensions de l'outil (mesh x echelle) dans SON repere : X = devant, Y = cote, Z = haut.
	FVector Demi(5.0f);
	if (Outil->MeshOutil && Outil->MeshOutil->GetStaticMesh())
	{
		Demi = Outil->MeshOutil->GetStaticMesh()->GetBounds().BoxExtent * Outil->GetActorScale3D();
	}

	// Taille vue depuis le monde une fois pose : demi-hauteur et demi-longueur vers l'avant.
	float DemiHauteur = Demi.Z;
	float DemiDevant = FMath::Max(Demi.X, Demi.Y);
	if (Demi.Z > FMath::Max(Demi.X, Demi.Y))
	{
		// Outil plus haut que large (serpillere) : couche (Pitch 90) et EN TRAVERS
		// (Yaw + 90), pour que son grand cote ne parte pas vers le joueur.
		RotationDepot.Pitch = 90.0f;
		RotationDepot.Yaw += 90.0f;
		DemiHauteur = Demi.X;
		DemiDevant = Demi.Y;
	}

	// Distance minimale entre le centre du joueur et le centre de l'outil :
	// rayon de la capsule + demi-longueur de l'outil + marge.
	constexpr float Marge = 10.0f;
	const float RayonJoueur = Proprietaire->GetSimpleCollisionRadius();
	const float DistanceMini = RayonJoueur + DemiDevant + Marge;
	const FVector Centre = Proprietaire->GetActorLocation();
	FVector Depot = Centre + Devant * FMath::Max(DistanceLacher, DistanceMini);
	Depot.Z = PositionYeux.Z;

	FCollisionQueryParams Parametres(SCENE_QUERY_STAT(LacherOutil), false);
	Parametres.AddIgnoredActor(Proprietaire);
	Parametres.AddIgnoredActor(Outil);

	// Mur plus pres que le point de depot : on recule l'outil devant le mur.
	FHitResult Impact;
	const FVector DepartMur(Centre.X, Centre.Y, PositionYeux.Z);
	if (Monde->LineTraceSingleByChannel(Impact, DepartMur, Depot + Devant * DemiDevant, ECC_Visibility, Parametres))
	{
		Depot = Impact.Location - Devant * (DemiDevant + Marge);
		Depot.Z = PositionYeux.Z;
	}

	// Poser l'outil SUR le sol plutot que le laisser tomber (QA T006, P2).
	FHitResult Sol;
	if (Monde->LineTraceSingleByChannel(Sol, Depot, Depot - FVector(0.0f, 0.0f, 500.0f), ECC_Visibility, Parametres))
	{
		Depot.Z = Sol.Location.Z + DemiHauteur + 1.0f; // 1 cm de marge
	}

	// Derniere verification : la boite de l'outil, a sa place finale, ne doit rien
	// toucher (mur, meuble, joueur). Le joueur n'est PAS ignore ici. Si la place est
	// prise, l'outil reste en main et le joueur est prevenu.
	FCollisionQueryParams ParametresPlace(SCENE_QUERY_STAT(LacherOutilPlace), false);
	ParametresPlace.AddIgnoredActor(Outil);
	const FCollisionShape Boite = FCollisionShape::MakeBox((Demi - FVector(1.0f)).ComponentMax(FVector(0.5f)));
	const bool bPlacePrise = (FVector::Dist2D(Depot, Centre) < RayonJoueur + DemiDevant)
		|| Monde->OverlapBlockingTestByProfile(Depot, RotationDepot.Quaternion(),
			UCollisionProfile::PhysicsActor_ProfileName, Boite, ParametresPlace);
	if (bPlacePrise)
	{
		UE_LOG(LogOutils, Display, TEXT("Lacher refuse : pas de place pour poser %s ici (il reste en main)."),
			*Outil->GetActorNameOrLabel());
		OnMessageInventaire.Broadcast(LOCTEXT("PasDePlace", "Pas de place pour poser l'outil ici"));
		return;
	}

	Emplacements[IndexEnMain] = nullptr;
	IndexEnMain = INDEX_NONE;

	Outil->Poser(Depot, RotationDepot);

	UE_LOG(LogOutils, Display, TEXT("Outil lache : %s."), *Outil->GetActorNameOrLabel());
	NotifierChangement();
}

// ---------------------------------------------------------------------------
// Choix de l'outil en main
// ---------------------------------------------------------------------------

void UInventaireComponent::SelectionnerEmplacement(int32 Index)
{
	if (!Emplacements.IsValidIndex(Index) || MainsOccupees())
	{
		return;
	}

	OublierOutilsDetruits();

	// Meme touche une deuxieme fois, ou emplacement vide : mains vides.
	const bool bRanger = Index == IndexEnMain || !Emplacements[Index];
	ChangerOutilEnMain(bRanger ? INDEX_NONE : Index);
}

void UInventaireComponent::SelectionSuivante()
{
	if (MainsOccupees())
	{
		return;
	}

	OublierOutilsDetruits();
	const int32 Index = TrouverEmplacementOccupe(+1);
	if (Index != INDEX_NONE)
	{
		ChangerOutilEnMain(Index);
	}
}

void UInventaireComponent::SelectionPrecedente()
{
	if (MainsOccupees())
	{
		return;
	}

	OublierOutilsDetruits();
	const int32 Index = TrouverEmplacementOccupe(-1);
	if (Index != INDEX_NONE)
	{
		ChangerOutilEnMain(Index);
	}
}

void UInventaireComponent::RangerOutilEnMain()
{
	if (IndexEnMain != INDEX_NONE)
	{
		ChangerOutilEnMain(INDEX_NONE);
	}
}

bool UInventaireComponent::BasculerOutilEnMain()
{
	if (MainsOccupees())
	{
		return false;
	}

	// Un seul outil a un interrupteur aujourd'hui : un Cast suffit.
	AOutilLampeUV* Lampe = Cast<AOutilLampeUV>(GetOutilEnMain());
	if (!Lampe)
	{
		return false;
	}

	Lampe->Basculer();
	OnInventaireChange.Broadcast(); // le prompt passe de « Allumer » a « Eteindre »
	return true;
}

bool UInventaireComponent::RetirerOutil(AOutil* Outil)
{
	if (!Outil)
	{
		return false;
	}

	// Find compare les pointeurs : marche meme si l'outil est cache ou sans collision.
	const int32 Index = Emplacements.Find(Outil);
	if (Index == INDEX_NONE)
	{
		return false;
	}

	Emplacements[Index] = nullptr;
	if (Index == IndexEnMain)
	{
		IndexEnMain = INDEX_NONE;
	}

	UE_LOG(LogOutils, Display, TEXT("Outil retire de la ceinture : %s (emplacement %d)."), *Outil->GetActorNameOrLabel(), Index + 1);
	NotifierChangement();
	return true;
}

void UInventaireComponent::AfficherMessage(const FText& Message)
{
	// Un seul canal de message pour le joueur aujourd'hui : celui de la ceinture.
	// Un message vide n'afficherait qu'une zone vide : on l'ignore.
	if (!Message.IsEmpty())
	{
		OnMessageInventaire.Broadcast(Message);
	}
}

void UInventaireComponent::ChangerOutilEnMain(int32 NouvelIndex)
{
	if (NouvelIndex == IndexEnMain)
	{
		return;
	}

	// L'ancien outil retourne dans sa case (cache) ; le nouveau apparait devant la camera.
	if (AOutil* Ancien = GetOutilEnMain())
	{
		Ancien->Ranger(SupportOutils);
	}

	IndexEnMain = Emplacements.IsValidIndex(NouvelIndex) && Emplacements[NouvelIndex] ? NouvelIndex : INDEX_NONE;

	if (AOutil* Nouveau = GetOutilEnMain())
	{
		Nouveau->PrendreEnMain(SupportOutils);
	}

	NotifierChangement();
}

int32 UInventaireComponent::TrouverEmplacementOccupe(int32 Pas) const
{
	const int32 Nombre = Emplacements.Num();
	if (Nombre == 0)
	{
		return INDEX_NONE;
	}

	// Mains vides : on part « avant » le premier (ou « apres » le dernier) emplacement,
	// pour que Suivante donne le premier outil et Precedente le dernier.
	const int32 Depart = IndexEnMain != INDEX_NONE ? IndexEnMain : (Pas > 0 ? Nombre - 1 : 0);

	// On fait le tour de la ceinture une fois. Le modulo (%) ramene l'index dans
	// 0..Nombre-1 ; « + Nombre » evite un reste negatif quand Pas vaut -1.
	for (int32 Decalage = 1; Decalage <= Nombre; ++Decalage)
	{
		const int32 Index = ((Depart + Pas * Decalage) % Nombre + Nombre) % Nombre;
		if (Emplacements[Index] && Index != IndexEnMain)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

// ---------------------------------------------------------------------------
// Lecture
// ---------------------------------------------------------------------------

AOutil* UInventaireComponent::GetOutilEnMain() const
{
	return GetOutilDansEmplacement(IndexEnMain);
}

AOutil* UInventaireComponent::GetOutilDansEmplacement(int32 Index) const
{
	if (!Emplacements.IsValidIndex(Index))
	{
		return nullptr;
	}

	AOutil* Outil = Emplacements[Index];
	return IsValid(Outil) ? Outil : nullptr;
}

bool UInventaireComponent::EstPleine() const
{
	for (const TObjectPtr<AOutil>& Outil : Emplacements)
	{
		if (!IsValid(Outil))
		{
			return false;
		}
	}
	return Emplacements.Num() > 0;
}

float UInventaireComponent::GetPoidsTotal() const
{
	float Total = 0.0f;
	for (const TObjectPtr<AOutil>& Outil : Emplacements)
	{
		if (IsValid(Outil) && Outil->DonneesOutil)
		{
			Total += FMath::Max(Outil->DonneesOutil->Poids, 0.0f);
		}
	}
	return Total;
}

// ---------------------------------------------------------------------------
// Interne
// ---------------------------------------------------------------------------

void UInventaireComponent::GererChangementTenue(bool bTientObjet)
{
	// D021 : saisir (Grab) ou tirer (Pull) libere les mains. On reprend l'outil
	// avec sa touche apres avoir lache l'objet (rien n'est remis en main tout seul).
	if (bTientObjet)
	{
		RangerOutilEnMain();
	}

	// T009 / D037 : porter une housse chargee ralentit (debut et fin de la tenue).
	MettreAJourVitesse();
}

bool UInventaireComponent::MainsOccupees() const
{
	return ComposantInteraction && ComposantInteraction->IsHoldingObject();
}

void UInventaireComponent::OublierOutilsDetruits()
{
	for (int32 Index = 0; Index < Emplacements.Num(); ++Index)
	{
		if (Emplacements[Index] && !IsValid(Emplacements[Index]))
		{
			Emplacements[Index] = nullptr;
			if (Index == IndexEnMain)
			{
				IndexEnMain = INDEX_NONE;
			}
		}
	}
}

void UInventaireComponent::MettreAJourVitesse()
{
	ACharacter* Personnage = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* Mouvement = Personnage ? Personnage->GetCharacterMovement() : nullptr;
	if (!Mouvement || VitesseBase <= 0.0f)
	{
		return;
	}

	/*
	 * Vitesse = VitesseBase x (1 - ReductionVitesseMax x Min(PoidsTotal / PoidsDeReference, 1))
	 *
	 * Exemple (reglages par defaut, base 600 cm/s, reference 5 kg, -30 % max) :
	 *   eponge 0,3 kg + serpillere 2 kg = 2,3 kg -> charge 2,3/5 = 0,46
	 *   -> 600 x (1 - 0,3 x 0,46) = 600 x 0,862 = 517,2 cm/s.
	 *   10 kg -> charge plafonnee a 1 -> 600 x 0,7 = 420 cm/s (jamais moins).
	 */
	const float Charge = FMath::Min(GetPoidsTotal() / FMath::Max(PoidsDeReference, 0.1f), 1.0f);

	// T009 / D037 : objet tenu qui ralentit le joueur. Seul un contenant (housse, sac : T016)
	// le fait, selon la masse de son contenu (UComposantContenant::GetFacteurVitesse : un
	// corps de 70 kg dans la housse -> 0,58 -> 600 x 0,58 = 348 cm/s sans outil).
	// Les autres objets tenus ne changent rien (comportement T006 inchange).
	float FacteurObjetTenu = 1.0f;
	const UPhysicsHandleComponent* Poignee = GetOwner() ? GetOwner()->FindComponentByClass<UPhysicsHandleComponent>() : nullptr;
	const UPrimitiveComponent* Tenu = Poignee ? Poignee->GrabbedComponent.Get() : nullptr;
	const AActor* ActeurTenu = Tenu ? Tenu->GetOwner() : nullptr;
	if (const UComposantContenant* Contenant = ActeurTenu ? ActeurTenu->FindComponentByClass<UComposantContenant>() : nullptr)
	{
		FacteurObjetTenu = Contenant->GetFacteurVitesse();
	}

	Mouvement->MaxWalkSpeed = VitesseBase * (1.0f - ReductionVitesseMax * Charge) * FacteurObjetTenu;
}

void UInventaireComponent::NotifierChangement()
{
	MettreAJourVitesse();
	OnInventaireChange.Broadcast();
}

void UInventaireComponent::LoguerEtat() const
{
	const ACharacter* Personnage = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Mouvement = Personnage ? Personnage->GetCharacterMovement() : nullptr;
	const float Vitesse = Mouvement ? Mouvement->MaxWalkSpeed : 0.0f;

	int32 NombreOccupes = 0;
	for (const TObjectPtr<AOutil>& Outil : Emplacements)
	{
		NombreOccupes += IsValid(Outil) ? 1 : 0;
	}

	const AOutil* EnMain = GetOutilEnMain();
	UE_LOG(LogOutils, Display,
		TEXT("Inventaire : %d/%d emplacement(s) | En main = %s | Poids = %.2f kg (reference %.2f kg) | Vitesse = %.1f cm/s (base %.1f, reduction %.1f %%) | Gants = %s"),
		NombreOccupes,
		Emplacements.Num(),
		EnMain ? *FString::Printf(TEXT("[%d] %s"), IndexEnMain + 1, *EnMain->GetActorNameOrLabel()) : TEXT("rien"),
		GetPoidsTotal(),
		PoidsDeReference,
		Vitesse,
		VitesseBase,
		VitesseBase > 0.0f ? 100.0f * (1.0f - Vitesse / VitesseBase) : 0.0f,
		bPorteGants ? TEXT("mis") : TEXT("non"));

	for (int32 Index = 0; Index < Emplacements.Num(); ++Index)
	{
		const AOutil* Outil = GetOutilDansEmplacement(Index);
		if (!Outil)
		{
			UE_LOG(LogOutils, Display, TEXT("  [%d] (vide)"), Index + 1);
			continue;
		}

		const UToolDataAsset* Donnees = Outil->DonneesOutil;
		const UEvidenceComponent* Souillure = Outil->GetPreuveSouillure();
		UE_LOG(LogOutils, Display, TEXT("  [%d] %s (%s) %.2f kg Souillure=%s%s"),
			Index + 1,
			*Outil->GetActorNameOrLabel(),
			Donnees ? *Donnees->GetNomOutil().ToString() : TEXT("sans donnees"),
			Donnees ? Donnees->Poids : 0.0f,
			Souillure ? *FString::Printf(TEXT("%.2f"), Souillure->Intensite) : TEXT("non"),
			Index == IndexEnMain ? TEXT("  <- en main") : TEXT(""));
	}
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Commandes console (tests en PIE, utilisees par QA via MCP)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/**
	 * Inventaire du joueur dans le monde de jeu. Comme pour les commandes des preuves :
	 * si la commande est tapee depuis le monde de l'editeur, on cherche le monde PIE / Game.
	 */
	UInventaireComponent* TrouverInventaireJoueur(UWorld* MondeDonne)
	{
		TArray<UWorld*> Mondes;
		if (MondeDonne && MondeDonne->IsGameWorld())
		{
			Mondes.Add(MondeDonne);
		}
		if (GEngine)
		{
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* Monde = Contexte.World();
				if (Monde && Monde->IsGameWorld())
				{
					Mondes.AddUnique(Monde);
				}
			}
		}

		for (UWorld* Monde : Mondes)
		{
			const APlayerController* Controleur = Monde->GetFirstPlayerController();
			const APawn* Pion = Controleur ? Controleur->GetPawn() : nullptr;
			if (UInventaireComponent* Inventaire = Pion ? Pion->FindComponentByClass<UInventaireComponent>() : nullptr)
			{
				return Inventaire;
			}
		}

		UE_LOG(LogOutils, Warning, TEXT("Aucun joueur avec un inventaire : lancer Play (PIE) avant la commande."));
		return nullptr;
	}

	void ExecuterInventaire(const TArray<FString>& Args, UWorld* Monde)
	{
		if (const UInventaireComponent* Inventaire = TrouverInventaireJoueur(Monde))
		{
			Inventaire->LoguerEtat();
		}
	}

	void ExecuterTestDonnerOutil(const TArray<FString>& Args, UWorld* Monde)
	{
		if (Args.Num() < 1)
		{
			UE_LOG(LogOutils, Warning,
				TEXT("Usage : Nettoyeur.TestDonnerOutil <chemin du BP outil> (ex. /Game/Nettoyeur/Outils/BP_Outil_Eponge)"));
			return;
		}

		UInventaireComponent* Inventaire = TrouverInventaireJoueur(Monde);
		AActor* Joueur = Inventaire ? Inventaire->GetOwner() : nullptr;
		UWorld* MondeJoueur = Joueur ? Joueur->GetWorld() : nullptr;
		if (!MondeJoueur)
		{
			return;
		}

		// Chemin d'un Blueprint -> chemin de sa CLASSE generee (suffixe _C) :
		// /Game/.../BP_Outil_Eponge -> /Game/.../BP_Outil_Eponge.BP_Outil_Eponge_C.
		// Accepte aussi le texte de « Copier la reference » (/Script/Engine.Blueprint'/Game/...').
		FString Chemin = FPackageName::ExportTextPathToObjectPath(Args[0]);
		if (!Chemin.Contains(TEXT(".")))
		{
			Chemin = Chemin + TEXT(".") + FPackageName::GetShortName(*Chemin);
		}
		if (!Chemin.EndsWith(TEXT("_C")))
		{
			Chemin += TEXT("_C");
		}

		// LoadClass<AOutil> rend nullptr si la classe n'existe pas OU n'herite pas d'AOutil.
		UClass* Classe = LoadClass<AOutil>(nullptr, Chemin, {}, LOAD_NoWarn);
		if (!Classe)
		{
			UE_LOG(LogOutils, Warning, TEXT("Classe d'outil introuvable : %s (Blueprint enfant d'Outil ?)."), *Chemin);
			return;
		}

		// Apparition un metre devant les yeux du joueur, puis ramassage immediat.
		FVector PositionYeux;
		FRotator RotationYeux;
		Joueur->GetActorEyesViewPoint(PositionYeux, RotationYeux);
		const FTransform Transform(FRotator(0.0f, RotationYeux.Yaw, 0.0f), PositionYeux + RotationYeux.Vector() * 100.0f);

		FActorSpawnParameters Parametres;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AOutil* Outil = MondeJoueur->SpawnActor<AOutil>(Classe, Transform, Parametres);
		if (!Outil)
		{
			UE_LOG(LogOutils, Warning, TEXT("Nettoyeur.TestDonnerOutil : l'apparition de %s a echoue."), *Classe->GetName());
			return;
		}

		// Ceinture pleine ou objet porte : Ramasser refuse et l'outil reste au sol devant le joueur.
		Inventaire->Ramasser(Outil);
		Inventaire->LoguerEtat();
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeInventaire(
		TEXT("Nettoyeur.Inventaire"),
		TEXT("Ecrit la ceinture, l'outil en main, le poids porte et la vitesse de marche dans l'Output Log (LogOutils)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterInventaire));

	FAutoConsoleCommandWithWorldAndArgs CommandeTestDonnerOutil(
		TEXT("Nettoyeur.TestDonnerOutil"),
		TEXT("Test : fait apparaitre un outil devant le joueur et le ramasse. Nettoyeur.TestDonnerOutil <chemin du BP outil>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterTestDonnerOutil));
}

#endif // !UE_BUILD_SHIPPING
