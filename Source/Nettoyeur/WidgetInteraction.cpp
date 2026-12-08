#include "WidgetInteraction.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "ComposantNettoyage.h"
#include "Evidence/EvidenceComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "InteractionComponent.h"
#include "PreuveNettoyable.h"

#define LOCTEXT_NAMESPACE "WidgetInteraction"

UWidgetInteraction::UWidgetInteraction(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Valeurs par défaut, modifiables dans les Class Defaults de WBP_Interaction.
	// L'ordre d'ajout est l'ordre d'affichage des lignes.
	TextesInteractions.Add(EInteractionType::Wipe, LOCTEXT("Wipe", "E : Nettoyer"));
	TextesInteractions.Add(EInteractionType::Pull, LOCTEXT("Pull", "R (maintenir) : Tirer"));
	TextesInteractions.Add(EInteractionType::Grab, LOCTEXT("Grab", "Clic gauche : Saisir"));
}

void UWidgetInteraction::NativeConstruct()
{
	Super::NativeConstruct();

	// Le widget est créé par le personnage avec « Owning Player » = son PlayerController :
	// le pawn propriétaire est donc le personnage qui porte l'InteractionComponent.
	APawn* Pawn = GetOwningPlayerPawn();
	ComposantInteraction = Pawn ? Pawn->FindComponentByClass<UInteractionComponent>() : nullptr;

	if (!ComposantInteraction)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("WidgetInteraction : aucun InteractionComponent sur le pawn proprietaire (%s), le prompt reste masque."),
			*GetNameSafe(Pawn));
	}
	else
	{
		// AddUniqueDynamic : NativeConstruct peut être rappelé si le widget est retiré
		// puis remis à l'écran ; on ne veut pas être abonné deux fois.
		ComposantInteraction->OnFocusChanged.AddUniqueDynamic(
			this, &UWidgetInteraction::GererChangementCible);
		ComposantInteraction->OnHoldChanged.AddUniqueDynamic(
			this, &UWidgetInteraction::GererChangementTenue);
	}

	// Les événements ne partent qu'aux changements : on écoute tout de suite la preuve
	// déjà visée (s'il y en a une) et on affiche l'état courant.
	EcouterPreuveDe(ComposantInteraction ? ComposantInteraction->GetCurrentFocus() : nullptr);
	RafraichirPrompt();
}

void UWidgetInteraction::NativeDestruct()
{
	if (ComposantInteraction)
	{
		ComposantInteraction->OnFocusChanged.RemoveDynamic(
			this, &UWidgetInteraction::GererChangementCible);
		ComposantInteraction->OnHoldChanged.RemoveDynamic(
			this, &UWidgetInteraction::GererChangementTenue);
	}
	ComposantInteraction = nullptr;

	// La preuve visée survit au widget : on la débranche, sinon elle garderait un
	// abonné vers un widget retiré de l'écran.
	EcouterPreuveDe(nullptr);

	Super::NativeDestruct();
}

void UWidgetInteraction::GererChangementCible(AActor* NouvelleCible)
{
	EcouterPreuveDe(NouvelleCible);
	RafraichirPrompt();
}

void UWidgetInteraction::GererChangementPreuve(UEvidenceComponent* Preuve)
{
	// La preuve visée a changé d'intensité ou d'état (E, commande de test, Blueprint) :
	// même recalcul qu'au changement de visée, la règle TrouverPreuveEssuyable décide.
	RafraichirPrompt();
}

void UWidgetInteraction::EcouterPreuveDe(AActor* Cible)
{
	UEvidenceComponent* NouvellePreuve = Cible
		? Cible->FindComponentByClass<UEvidenceComponent>()
		: nullptr;

	// Même preuve qu'avant (ex. OnFocusChanged rediffusé) : rien à rebrancher.
	if (PreuveEcoutee.Get() == NouvellePreuve)
	{
		return;
	}

	// Get() rend nullptr si l'ancienne preuve a été détruite entre-temps :
	// il n'y a alors plus rien à débrancher.
	if (UEvidenceComponent* AnciennePreuve = PreuveEcoutee.Get())
	{
		AnciennePreuve->OnEvidenceChanged.RemoveDynamic(
			this, &UWidgetInteraction::GererChangementPreuve);
	}

	PreuveEcoutee = NouvellePreuve;

	// On écoute toute preuve visée, même non essuyable pour l'instant : une preuve
	// Invalide repassée Active (commande de test) doit faire réapparaître le prompt.
	if (NouvellePreuve)
	{
		NouvellePreuve->OnEvidenceChanged.AddUniqueDynamic(
			this, &UWidgetInteraction::GererChangementPreuve);
	}
}

void UWidgetInteraction::GererChangementTenue(bool bTientObjet)
{
	RafraichirPrompt();
}

void UWidgetInteraction::RafraichirPrompt()
{
	// Une ligne par interaction présente dans la table ET autorisée par le profil
	// de la cible. CanFocusPerform renvoie faux si rien n'est visé ou sans profil.
	TArray<FText> Lignes;
	const bool bTientObjet = ComposantInteraction && ComposantInteraction->IsHoldingObject();

	// Wipe : même règle que l'appui sur E (UComposantNettoyage::TrouverPreuveEssuyable).
	// Un acteur qui a Wipe dans son profil mais qu'on ne peut pas essuyer (pas une
	// preuve nettoyable, déjà neutralisée…) ne propose donc pas « Nettoyer ».
	APreuveNettoyable* PreuveVisee = (ComposantInteraction && !bTientObjet)
		? UComposantNettoyage::TrouverPreuveEssuyable(ComposantInteraction->GetCurrentFocus())
		: nullptr;

	if (ComposantInteraction && !bTientObjet)
	{
		for (const TPair<EInteractionType, FText>& Entree : TextesInteractions)
		{
			const bool bAutorisee = Entree.Key == EInteractionType::Wipe
				? PreuveVisee != nullptr
				: ComposantInteraction->CanFocusPerform(Entree.Key);
			if (!Entree.Value.IsEmpty() && bAutorisee)
			{
				Lignes.Add(Entree.Value);
			}
		}
	}

	if (TexteInteraction)
	{
		if (Lignes.Num() > 0)
		{
			// Retour à la ligne entre deux interactions (séparateur non traduit).
			TexteInteraction->SetText(FText::Join(FText::AsCultureInvariant(TEXT("\n")), Lignes));
			TexteInteraction->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			TexteInteraction->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (BarProgression)
	{
		// La barre montre toujours la progression de la preuve visée (0 si aucune) :
		// au changement de cible elle ne garde pas le remplissage de la précédente, et
		// à chaque changement de la preuve (essuyage, commande de test) elle suit.
		// MettreAJourProgression (Blueprint, OnProgressionNettoyageChanged) réécrit
		// ensuite la même valeur après un essuyage : pas de contradiction possible.
		BarProgression->SetPercent(PreuveVisee ? PreuveVisee->GetProgressionNettoyage() : 0.0f);
		BarProgression->SetVisibility(
			PreuveVisee ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

#undef LOCTEXT_NAMESPACE
