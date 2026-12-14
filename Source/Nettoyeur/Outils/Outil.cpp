#include "Outil.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InventaireComponent.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceTypeDataAsset.h"
#include "Nettoyeur/InteractionProfileComponent.h"
#include "Nettoyeur/InteractionTypes.h"
#include "ToolDataAsset.h"

namespace
{
	/**
	 * Reglages physiques d'un outil pose au sol (QA T006, P3) :
	 * - le joueur (canal Pawn) ne le touche plus physiquement : il le traverse au lieu
	 *   de l'ecraser. Un objet de 0,2 a 2 kg coince sous la capsule d'un personnage
	 *   etait projete a plusieurs dizaines de m/s. La visee (canal Visibility) le
	 *   trouve toujours : on peut le viser et le ramasser ;
	 * - amortissement (une sorte de frottement de l'air) : sans lui, un outil qui
	 *   tourne ne s'arrete jamais (valeurs relevees a 0 par la QA).
	 */
	void ReglerPhysiqueAuSol(UStaticMeshComponent* Mesh)
	{
		if (!Mesh)
		{
			return;
		}
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->CanCharacterStepUpOn = ECB_No;
		Mesh->SetLinearDamping(0.5f);
		Mesh->SetAngularDamping(2.0f);
	}
}

AOutil::AOutil()
{
	// Pas de Tick : l'outil ne change que quand l'inventaire ou le nettoyage l'appelle.
	PrimaryActorTick.bCanEverTick = false;

	// Le mesh est la racine : c'est lui qui simule la physique au sol, et c'est
	// lui qu'on attache a la camera en main (voir « changer la racine » dans notions.md).
	MeshOutil = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshOutil"));
	SetRootComponent(MeshOutil);

	// Au sol par defaut : objet physique (PhysicsActor bloque aussi le canal
	// Visibility, donc la visee le trouve). Le Blueprint peut changer ces reglages.
	MeshOutil->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	MeshOutil->SetSimulatePhysics(true);

	// CCD (detection de collision continue) : la physique verifie aussi le trajet
	// ENTRE deux images, pas seulement la position a chaque image. Un petit objet
	// rapide (eponge lachee ou lancee) ne traverse plus un sol fin (QA T006, P2).
	MeshOutil->BodyInstance.bUseCCD = true;

	// Ramasser passe par le profil, comme Wipe, Pull et Grab (D002) : le prompt
	// l'affiche et la touche F le verifie avec CanFocusPerform(Ramasser).
	ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(TEXT("ProfilInteractions"));
	ProfilInteractions->AllowedInteractions.Add(EInteractionType::Ramasser);
}

void AOutil::BeginPlay()
{
	Super::BeginPlay();

	// Les outils poses dans le niveau au depart sont « au sol » sans passer par Poser.
	ReglerPhysiqueAuSol(MeshOutil);

	if (!DonneesOutil)
	{
		UE_LOG(LogOutils, Warning, TEXT("Outil %s : aucun DonneesOutil, il se ramasse mais n'a ni nom, ni poids, ni efficacite."),
			*GetActorNameOrLabel());
		return;
	}

	// Une seule source pour le poids : la masse physique de l'outil pose est
	// celle du Data Asset (une eponge de 0,3 kg ne pese pas comme un cube de 1 m).
	if (MeshOutil && DonneesOutil->Poids > UE_KINDA_SMALL_NUMBER)
	{
		MeshOutil->SetMassOverrideInKg(NAME_None, DonneesOutil->Poids, true);
	}
}

UEvidenceComponent* AOutil::GetPreuveSouillure() const
{
	return PreuveSouillure;
}

void AOutil::AttacherA(USceneComponent* Support)
{
	if (!MeshOutil)
	{
		return;
	}

	// Ordre important : on coupe la physique AVANT d'attacher. Un composant qui
	// simule n'obeit pas a son parent (la physique le deplace) ; ici il doit suivre la camera.
	MeshOutil->SetSimulatePhysics(false);

	// Plus aucune collision : l'outil en main ne pousse pas le joueur, ne bloque
	// pas la visee et ne gene pas les objets portes.
	SetActorEnableCollision(false);

	if (Support && MeshOutil->GetAttachParent() != Support)
	{
		// SnapToTargetNotIncludingScale : position et rotation prises sur la camera,
		// echelle du monde gardee (l'outil ne change pas de taille).
		AttachToComponent(Support, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}

	// La racine attachee : sa position RELATIVE est exprimee dans le repere de la camera.
	MeshOutil->SetRelativeLocationAndRotation(DecalageEnMain, RotationEnMain);
}

void AOutil::Ranger(USceneComponent* Support)
{
	AttacherA(Support);
	SetActorHiddenInGame(true);
	Etat = EEtatOutil::Range;
}

void AOutil::PrendreEnMain(USceneComponent* Support)
{
	AttacherA(Support);
	SetActorHiddenInGame(false);
	Etat = EEtatOutil::EnMain;
}

void AOutil::Poser(const FVector& Position, const FRotator& Rotation)
{
	// KeepWorldTransform : l'outil reste ou il est au moment du detachement,
	// puis on le teleporte au point de depot.
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocationAndRotation(Position, Rotation, false, nullptr, ETeleportType::TeleportPhysics);

	SetActorHiddenInGame(false);

	// Collision d'abord, physique ensuite : un corps simule a besoin de sa collision.
	SetActorEnableCollision(true);
	if (MeshOutil)
	{
		ReglerPhysiqueAuSol(MeshOutil);
		MeshOutil->SetSimulatePhysics(true);
		// Repart immobile : il tombe seulement avec la gravite.
		MeshOutil->SetPhysicsLinearVelocity(FVector::ZeroVector);
		MeshOutil->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}

	Etat = EEtatOutil::AuSol;
}

void AOutil::Souiller()
{
	if (!DonneesOutil || !DonneesOutil->bDevientSouille)
	{
		return; // ex. le chiffon : il ne se salit pas
	}

	UEvidenceTypeDataAsset* TypeSouillure = DonneesOutil->TypePreuveSouillure;
	if (!TypeSouillure)
	{
		UE_LOG(LogOutils, Warning, TEXT("Outil %s : bDevientSouille est coche mais TypePreuveSouillure est vide dans %s."),
			*GetActorNameOrLabel(), *DonneesOutil->GetName());
		return;
	}

	const float Ajout = DonneesOutil->IntensiteSouillureParEssuyage;

	// Essuyages suivants : la preuve existe deja, elle se salit davantage (plafond 1).
	// DefinirIntensite previent le registre : le score suit tout de suite.
	if (PreuveSouillure)
	{
		PreuveSouillure->DefinirIntensite(PreuveSouillure->Intensite + Ajout);
		MettreAJourTeinte();
		UE_LOG(LogOutils, Display, TEXT("Outil souille : %s (intensite %.2f)"),
			*GetActorNameOrLabel(), PreuveSouillure->Intensite);
		return;
	}

	// Premier essuyage de sang : l'OUTIL LUI-MEME devient la preuve. On lui ajoute
	// un UEvidenceComponent a l'execution (meme methode que l'etape 4b de
	// UEvidenceSubsystem::CreerPreuve) plutot que de faire apparaitre un autre acteur :
	// la preuve suit l'outil partout (ceinture, sol, plus tard contenant ou van) et la
	// liste des preuves affiche le nom de l'outil.
	// 1. NewObject cree le composant, avec l'outil comme proprietaire (Outer).
	UEvidenceComponent* Preuve = NewObject<UEvidenceComponent>(this, TEXT("PreuveSouillure"));
	if (!Preuve)
	{
		return;
	}

	// 2. Reglages AVANT l'enregistrement (son BeginPlay recopie le type puis s'inscrit
	//    au registre une seule fois, deja avec les bonnes valeurs).
	Preuve->bCreeParJoueur = true;
	Preuve->Intensite = FMath::Clamp(Ajout, 0.0f, 1.0f);
	Preuve->DefinirTypePreuve(TypeSouillure);

	// 3. AddInstanceComponent le declare a l'acteur ; RegisterComponent le met en
	//    service et, l'outil etant deja en jeu, lance son BeginPlay -> enregistrement.
	AddInstanceComponent(Preuve);
	Preuve->RegisterComponent();
	PreuveSouillure = Preuve;
	MettreAJourTeinte();

	UE_LOG(LogOutils, Display, TEXT("Outil souille : %s devient une preuve (type %s, origine Joueur, intensite %.2f)"),
		*GetActorNameOrLabel(), *TypeSouillure->GetName(), Preuve->Intensite);
}

void AOutil::MettreAJourTeinte()
{
	// Apparence seulement (GDD 5.2) : la donnee est l'intensite de la preuve,
	// la couleur ne fait que la montrer au joueur.
	if (!MeshOutil || !PreuveSouillure)
	{
		return;
	}

	// Premiere fois : on remplace le materiau partage par une copie propre a cet
	// outil (Material Instance Dynamic). Sinon, teinter l'eponge teinterait tous
	// les objets qui utilisent le meme materiau.
	if (!MateriauTeinte)
	{
		MateriauTeinte = MeshOutil->CreateAndSetMaterialInstanceDynamic(0);
		if (!MateriauTeinte)
		{
			return;
		}

		// Couleur de depart = celle du materiau. Si le parametre n'existe pas,
		// la teinte ne pourra pas s'appliquer : on le signale une fois.
		if (!MateriauTeinte->GetVectorParameterValue(FHashedMaterialParameterInfo(NomParametreCouleur), CouleurOrigine))
		{
			UE_LOG(LogOutils, Warning, TEXT("Outil %s : le materiau n'a pas de parametre de couleur « %s », pas de teinte de souillure."),
				*GetActorNameOrLabel(), *NomParametreCouleur.ToString());
		}
	}

	// Lerp = melange lineaire : 0 -> couleur d'origine, 1 -> CouleurSouillure.
	const float Alpha = FMath::Clamp(PreuveSouillure->Intensite, 0.0f, 1.0f);
	MateriauTeinte->SetVectorParameterValue(NomParametreCouleur, FMath::Lerp(CouleurOrigine, CouleurSouillure, Alpha));
}
