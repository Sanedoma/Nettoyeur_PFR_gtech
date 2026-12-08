#include "ComposantNettoyage.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "InteractionProfileComponent.h"
#include "InteractionTypes.h"
#include "PreuveNettoyable.h"

UComposantNettoyage::UComposantNettoyage()
{
	// Pas de Tick : le nettoyage ne réagit qu'à l'appui sur E.
	PrimaryComponentTick.bCanEverTick = false;
}

void UComposantNettoyage::BeginPlay()
{
	Super::BeginPlay();

	AActor* Proprietaire = GetOwner();
	ComposantInteraction = Proprietaire
		? Proprietaire->FindComponentByClass<UInteractionComponent>()
		: nullptr;

	if (!ComposantInteraction)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("ComposantNettoyage : aucun InteractionComponent sur %s, le nettoyage est inactif."),
			*GetNameSafe(Proprietaire));
	}
}

APreuveNettoyable* UComposantNettoyage::TrouverPreuveEssuyable(AActor* Cible)
{
	if (!Cible)
	{
		return nullptr;
	}

	// 1. Le profil d'abord (D002) : l'objet doit accepter Wipe.
	const UInteractionProfileComponent* Profil =
		Cible->FindComponentByClass<UInteractionProfileComponent>();
	if (!Profil || !Profil->CanPerform(EInteractionType::Wipe))
	{
		return nullptr;
	}

	// 2. Seule APreuveNettoyable sait s'essuyer (T006 généralisera avec les outils).
	// 3. Et l'essuyage doit avoir un effet : preuve Active avec de l'intensité.
	APreuveNettoyable* Preuve = Cast<APreuveNettoyable>(Cible);
	return (Preuve && Preuve->PeutEtreEssuyee()) ? Preuve : nullptr;
}

void UComposantNettoyage::TenterNettoyage()
{
	APreuveNettoyable* Preuve = ComposantInteraction
		? TrouverPreuveEssuyable(ComposantInteraction->GetCurrentFocus())
		: nullptr;
	if (!Preuve)
	{
		return;
	}

	const float ProgressionAvant = Preuve->GetProgressionNettoyage();

	// La donnée change tout de suite dans Essuyer() : la progression lue juste
	// après est déjà la nouvelle (0.25, 0.5, 0.75 puis 1.0), comme avant T004.
	Preuve->Essuyer();

	const float Progression = Preuve->GetProgressionNettoyage();

	// Rien n'a changé : pas de rediffusion (évite un deuxième 1.0 par exemple).
	if (FMath::IsNearlyEqual(Progression, ProgressionAvant))
	{
		return;
	}

	if (bAfficherDebug)
	{
		UE_LOG(LogTemp, Log, TEXT("Progression nettoyage : %f"), Progression);
	}

	OnProgressionNettoyageChanged.Broadcast(Progression);
}

void UComposantNettoyage::DefinirWidgetInteraction(UUserWidget* Widget)
{
	// Simple mémorisation : le prompt est géré par UWidgetInteraction, qui écoute
	// lui-même OnFocusChanged. Plus aucun appel de fonction Blueprint par son nom.
	WidgetInteraction = Widget;
}
