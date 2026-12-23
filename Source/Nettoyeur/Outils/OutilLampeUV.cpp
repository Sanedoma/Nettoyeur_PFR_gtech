#include "OutilLampeUV.h"

#include "CollisionQueryParams.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InventaireComponent.h"
#include "Nettoyeur/Evidence/EvidenceComponent.h"
#include "Nettoyeur/Evidence/EvidenceSubsystem.h"
#include "Nettoyeur/Evidence/LigneDeVue.h"
#include "TimerManager.h"

namespace
{
	/**
	 * Avance (cm) de la lumiere devant la camera. Assez pour sortir de la tete du
	 * personnage (qui ferait de l'ombre), pas assez pour sortir de sa capsule
	 * (rayon 34) : la lumiere ne passe donc pas de l'autre cote d'un mur.
	 */
	constexpr float AvanceFaisceau = 20.0f;

	/** Point vise au-dessus d'une preuve (cm), comme APolicier::MargeAuDessusPreuve. */
	constexpr float MargeAuDessusPreuveUV = 3.0f;

	/**
	 * La lumiere porte plus loin que la detection. Unreal l'affaiblit jusqu'a zero a son
	 * Attenuation Radius : sans cette marge, elle serait invisible avant la limite de detection.
	 */
	constexpr float FacteurPorteeLumiere = 1.5f;
}

AOutilLampeUV::AOutilLampeUV()
{
	LumiereUV = CreateDefaultSubobject<USpotLightComponent>(TEXT("LumiereUV"));
	LumiereUV->SetupAttachment(MeshOutil);
	// Movable : elle bouge avec le joueur, son eclairage est calcule a chaque image.
	LumiereUV->SetMobility(EComponentMobility::Movable);
	LumiereUV->SetIntensityUnits(ELightUnits::Candelas);
	LumiereUV->SetIntensity(60.0f);
	LumiereUV->SetLightColor(FLinearColor(0.35f, 0.05f, 1.0f));
	LumiereUV->SetAttenuationRadius(PorteeFaisceau * FacteurPorteeLumiere);
	LumiereUV->SetOuterConeAngle(DemiAngleFaisceau);
	LumiereUV->SetInnerConeAngle(DemiAngleFaisceau * 0.6f);
	LumiereUV->SetVisibility(false); // eteinte au depart
}

void AOutilLampeUV::BeginPlay()
{
	Super::BeginPlay();

	// Une seule source pour le faisceau : meme angle que la detection, portee un peu plus longue.
	if (LumiereUV)
	{
		LumiereUV->SetAttenuationRadius(PorteeFaisceau * FacteurPorteeLumiere);
		LumiereUV->SetOuterConeAngle(DemiAngleFaisceau);
		LumiereUV->SetVisibility(false);
	}
}

void AOutilLampeUV::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Lampe detruite allumee : ses preuves ne doivent pas rester « sous la lampe ».
	Eteindre();
	Super::EndPlay(EndPlayReason);
}

void AOutilLampeUV::Ranger(USceneComponent* Support)
{
	Eteindre();
	Super::Ranger(Support);
}

void AOutilLampeUV::PrendreEnMain(USceneComponent* Support)
{
	Super::PrendreEnMain(Support);

	// Le faisceau part de l'axe de la camera, pas du mesh tenu en bas a droite : le
	// centre de l'ecran est toujours le centre du faisceau, quels que soient le mesh
	// et RotationEnMain. Enfant du mesh, la lumiere suit ensuite la camera avec lui.
	if (LumiereUV && Support)
	{
		LumiereUV->SetWorldLocationAndRotation(
			Support->GetComponentLocation() + Support->GetForwardVector() * AvanceFaisceau,
			Support->GetComponentRotation());
	}
}

void AOutilLampeUV::Poser(const FVector& Position, const FRotator& Rotation)
{
	Eteindre();
	Super::Poser(Position, Rotation);
}

void AOutilLampeUV::Basculer()
{
	if (bAllumee)
	{
		Eteindre();
		return;
	}

	UWorld* Monde = GetWorld();
	if (!Monde || !LumiereUV || GetEtat() != EEtatOutil::EnMain)
	{
		return;
	}

	bAllumee = true;
	LumiereUV->SetVisibility(true);
	UE_LOG(LogOutils, Display, TEXT("Lampe UV allumee : %s"), *GetActorNameOrLabel());

	// Tout de suite, puis regulierement : 10 recherches par seconde suffisent, pas de Tick.
	ChercherPreuves();
	Monde->GetTimerManager().SetTimer(MinuterieDetection, this, &AOutilLampeUV::ChercherPreuves,
		FMath::Max(IntervalleDetection, 0.03f), true);
}

void AOutilLampeUV::Eteindre()
{
	if (!bAllumee)
	{
		return;
	}

	bAllumee = false;
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieDetection);
	}
	if (LumiereUV)
	{
		LumiereUV->SetVisibility(false);
	}

	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : PreuvesEclairees)
	{
		if (UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			Preuve->DefinirSousLampeUV(false);
		}
	}
	PreuvesEclairees.Reset();
	UE_LOG(LogOutils, Display, TEXT("Lampe UV eteinte : %s"), *GetActorNameOrLabel());
}

void AOutilLampeUV::ChercherPreuves()
{
	const UWorld* Monde = GetWorld();
	const UEvidenceSubsystem* Registre = Monde ? Monde->GetSubsystem<UEvidenceSubsystem>() : nullptr;
	if (!Registre || !LumiereUV)
	{
		return;
	}

	FConeDeVue Faisceau;
	Faisceau.Origine = LumiereUV->GetComponentLocation();
	Faisceau.Direction = LumiereUV->GetForwardVector();
	Faisceau.Portee = PorteeFaisceau;
	Faisceau.DemiAngle = DemiAngleFaisceau;

	// Le joueur (a qui la lampe est attachee) et la lampe ne font pas obstacle.
	FCollisionQueryParams Parametres(FName(TEXT("FaisceauUV")), false, this);
	if (const AActor* Porteur = GetAttachParentActor())
	{
		Parametres.AddIgnoredActor(Porteur);
	}

	TArray<TWeakObjectPtr<UEvidenceComponent>> DansFaisceau;
	for (UEvidenceComponent* Preuve : Registre->GetPreuves())
	{
		if (!Preuve || !Preuve->PeutEtreReveleeParUV())
		{
			continue;
		}

		const AActor& Cible = *Preuve->GetOwner(); // non nul : verifie par PeutEtreReveleeParUV
		if (LigneDeVue::VoitActeur(*Monde, Faisceau, Cible,
			LigneDeVue::CalculerPointsVises(Cible, MargeAuDessusPreuveUV), Parametres,
			UEvidenceComponent::ToleranceSurfaceUV,
			bAfficherDebugFaisceau ? IntervalleDetection : -1.0f))
		{
			DansFaisceau.Add(Preuve);
		}
	}

	// Sorties du faisceau (ou nettoyees) : elles redeviennent une marque discrete, ou rien.
	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : PreuvesEclairees)
	{
		UEvidenceComponent* Preuve = PreuveFaible.Get();
		if (Preuve && !DansFaisceau.Contains(PreuveFaible))
		{
			Preuve->DefinirSousLampeUV(false);
		}
	}

	for (const TWeakObjectPtr<UEvidenceComponent>& PreuveFaible : DansFaisceau)
	{
		if (UEvidenceComponent* Preuve = PreuveFaible.Get())
		{
			Preuve->DefinirSousLampeUV(true);
			Preuve->MarquerDecouverte(); // sans effet si elle l'est deja
		}
	}
	PreuvesEclairees = MoveTemp(DansFaisceau);
}

// ---------------------------------------------------------------------------
// Commande console (tests, utilisee par la QA)
// ---------------------------------------------------------------------------

#if !UE_BUILD_SHIPPING

namespace
{
	/** Nettoyeur.LampeUV [0|1] : eteint / allume la lampe en main, puis ecrit son etat et les preuves UV. */
	void ExecuterLampeUV(const TArray<FString>& Args, UWorld* MondeDonne)
	{
		if (!MondeDonne || !MondeDonne->IsGameWorld())
		{
			UE_LOG(LogOutils, Warning, TEXT("Nettoyeur.LampeUV : a taper dans la console du jeu (Play)."));
			return;
		}

		const APlayerController* Controleur = MondeDonne->GetFirstPlayerController();
		const APawn* Pion = Controleur ? Controleur->GetPawn() : nullptr;
		UInventaireComponent* Inventaire = Pion ? Pion->FindComponentByClass<UInventaireComponent>() : nullptr;
		const AOutilLampeUV* Lampe = Inventaire ? Cast<AOutilLampeUV>(Inventaire->GetOutilEnMain()) : nullptr;

		if (Args.Num() > 0 && Lampe && Lampe->EstAllumee() != (Args[0] != TEXT("0")))
		{
			Inventaire->BasculerOutilEnMain();
		}

		UE_LOG(LogOutils, Display, TEXT("Lampe UV en main = %s"),
			!Lampe ? TEXT("non") : (Lampe->EstAllumee() ? TEXT("oui, allumee") : TEXT("oui, eteinte")));

		const UEvidenceSubsystem* Registre = MondeDonne->GetSubsystem<UEvidenceSubsystem>();
		if (!Registre)
		{
			return;
		}
		for (const UEvidenceComponent* Preuve : Registre->GetPreuves())
		{
			if (Preuve && Preuve->GetOwner() && Preuve->Visibilite == EEvidenceVisibilite::UVSeulement)
			{
				UE_LOG(LogOutils, Display, TEXT("  %s (%s) Position=(%s) Active=%s Decouverte=%s SousLampe=%s Visable=%s VuePolice=%s"),
					*Preuve->GetOwner()->GetActorNameOrLabel(), *Preuve->NomAffiche.ToString(),
					*Preuve->GetOwner()->GetActorLocation().ToCompactString(),
					Preuve->Etat == EEvidenceState::Active ? TEXT("oui") : TEXT("non"),
					Preuve->bDecouverte ? TEXT("oui") : TEXT("non"),
					Preuve->bSousLampeUV ? TEXT("oui") : TEXT("non"),
					Preuve->GetOwner()->GetActorEnableCollision() ? TEXT("oui") : TEXT("non"),
					Preuve->bVueParPolice ? TEXT("oui") : TEXT("non"));
			}
		}
	}

	FAutoConsoleCommandWithWorldAndArgs CommandeLampeUV(
		TEXT("Nettoyeur.LampeUV"),
		TEXT("Ecrit l'etat de la lampe UV en main et des preuves UV (LogOutils). Nettoyeur.LampeUV 1 | 0 : l'allume ou l'eteint d'abord."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterLampeUV));
}

#endif // !UE_BUILD_SHIPPING
