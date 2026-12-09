#include "ComposantNettoyage.h"

#include "Blueprint/UserWidget.h"
#include "Evidence/EvidenceComponent.h"
#include "Evidence/EvidenceTypeDataAsset.h"
#include "GameFramework/Actor.h"
#include "InteractionComponent.h"
#include "InteractionProfileComponent.h"
#include "InteractionTypes.h"
#include "Outils/InventaireComponent.h"
#include "Outils/Outil.h"
#include "Outils/ToolDataAsset.h"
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

	// T006 : l'outil en main vient de la ceinture. Sans ceinture, on nettoie à mains
	// nues : les preuves qui exigent un outil ne se nettoient alors pas.
	Inventaire = Proprietaire
		? Proprietaire->FindComponentByClass<UInventaireComponent>()
		: nullptr;

	if (!Inventaire)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("ComposantNettoyage : aucun InventaireComponent sur %s, nettoyage à mains nues seulement."),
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

	// 2. Seule APreuveNettoyable sait s'essuyer.
	// 3. Et l'essuyage doit avoir un effet : preuve Active avec de l'intensité.
	// (L'outil est vérifié à part, par EstOutilCompatible : le prompt doit pouvoir
	// dire « Il faut : Éponge » sur une preuve essuyable avec le mauvais outil.)
	APreuveNettoyable* Preuve = Cast<APreuveNettoyable>(Cible);
	return (Preuve && Preuve->PeutEtreEssuyee()) ? Preuve : nullptr;
}

bool UComposantNettoyage::EstOutilCompatible(const APreuveNettoyable* Preuve, const UToolDataAsset* Outil)
{
	if (!Preuve)
	{
		return false;
	}

	// Preuve sans type (ou sans composant) : mains nues acceptées, comme en T004.
	const UEvidenceTypeDataAsset* Type = Preuve->ComposantPreuve ? Preuve->ComposantPreuve->TypePreuve.Get() : nullptr;
	if (!Type)
	{
		return true;
	}

	// On ne compte que les cases remplies de la liste : une case vide (oubli dans
	// le Data Asset) ne doit pas rendre la preuve impossible à nettoyer.
	bool bOutilRequis = false;
	for (const TObjectPtr<UToolDataAsset>& Compatible : Type->OutilsCompatibles)
	{
		if (!Compatible)
		{
			continue;
		}
		bOutilRequis = true;
		if (Compatible.Get() == Outil)
		{
			return true;
		}
	}

	// Liste vide : aucun outil requis, n'importe quoi convient (mains nues comprises).
	return !bOutilRequis;
}

FText UComposantNettoyage::DecrireOutilsRequis(const APreuveNettoyable* Preuve)
{
	const UEvidenceTypeDataAsset* Type = (Preuve && Preuve->ComposantPreuve)
		? Preuve->ComposantPreuve->TypePreuve.Get()
		: nullptr;
	if (!Type)
	{
		return FText::GetEmpty();
	}

	TArray<FText> Noms;
	for (const TObjectPtr<UToolDataAsset>& Compatible : Type->OutilsCompatibles)
	{
		if (Compatible)
		{
			Noms.Add(Compatible->GetNomOutil());
		}
	}

	// « Éponge ou Serpillière » : le séparateur est traduisible.
	return FText::Join(NSLOCTEXT("ComposantNettoyage", "SeparateurOutils", " ou "), Noms);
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

	// T006 : l'outil en main (nullptr = mains vides) doit convenir à la preuve.
	// Même règle que le prompt : s'il affiche « Il faut : ... », E ne fait rien.
	AOutil* Outil = Inventaire ? Inventaire->GetOutilEnMain() : nullptr;
	const UToolDataAsset* DonneesOutil = Outil ? Outil->DonneesOutil.Get() : nullptr;
	if (!EstOutilCompatible(Preuve, DonneesOutil))
	{
		return;
	}

	const float ProgressionAvant = Preuve->GetProgressionNettoyage();

	// Avec un outil : son efficacité. À mains nues : la valeur de la preuve (T004).
	// La donnée change tout de suite : la progression lue juste après est déjà la
	// nouvelle (0.25, 0.5, 0.75 puis 1.0 à mains nues), comme avant T004.
	const float Quantite = DonneesOutil
		? DonneesOutil->ProgressionParEssuyage
		: Preuve->ProgressionParEssuyage;
	Preuve->EssuyerAvecProgression(Quantite);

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

	// Outil souillé (T006) : chaque essuyage EFFECTIF d'une preuve de la famille Sang
	// salit l'outil. Souiller() ne fait rien pour un outil non souillable (chiffon).
	if (Outil && Preuve->ComposantPreuve && Preuve->ComposantPreuve->Type == EEvidenceType::Sang)
	{
		Outil->Souiller();
	}

	OnProgressionNettoyageChanged.Broadcast(Progression);
}

void UComposantNettoyage::DefinirWidgetInteraction(UUserWidget* Widget)
{
	// Simple mémorisation : le prompt est géré par UWidgetInteraction, qui écoute
	// lui-même OnFocusChanged. Plus aucun appel de fonction Blueprint par son nom.
	WidgetInteraction = Widget;
}
