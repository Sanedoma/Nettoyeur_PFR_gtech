#include "WidgetInteraction.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "ComposantNettoyage.h"
#include "Contenants/ComposantContenant.h"
#include "Corps/Corps.h"
#include "Evidence/EvidenceComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "InteractionComponent.h"
#include "Mission/BoutonEchapper.h"
#include "Mission/MissionSubsystem.h"
#include "Outils/Gants.h"
#include "Outils/InventaireComponent.h"
#include "Outils/Outil.h"
#include "Outils/OutilLampeUV.h"
#include "Outils/ToolDataAsset.h"
#include "PreuveNettoyable.h"

#define LOCTEXT_NAMESPACE "WidgetInteraction"

UWidgetInteraction::UWidgetInteraction(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Valeurs par défaut, modifiables dans les Class Defaults de WBP_Interaction.
	// L'ordre d'ajout est l'ordre d'affichage des lignes.
	TextesInteractions.Add(EInteractionType::Wipe, LOCTEXT("Wipe", "E : Nettoyer"));
	TextesInteractions.Add(EInteractionType::Pull, LOCTEXT("Pull", "R (maintenir) : Tirer"));
	TextesInteractions.Add(EInteractionType::Grab, LOCTEXT("Grab", "Clic droit (maintenir) : Porter"));
	TextesInteractions.Add(EInteractionType::Ramasser, LOCTEXT("Ramasser", "F : Ramasser"));
	TextesInteractions.Add(EInteractionType::Utiliser, LOCTEXT("Utiliser", "E : Utiliser"));
	TextesInteractions.Add(EInteractionType::Decrocher, LOCTEXT("Decrocher", "E : Décrocher"));

	TexteOutilRequis = LOCTEXT("OutilRequis", "Il faut : {Outils}");
	TexteAllumerLampe = LOCTEXT("AllumerLampe", "Clic gauche : Allumer la lampe");
	TexteEteindreLampe = LOCTEXT("EteindreLampe", "Clic gauche : Éteindre la lampe");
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

	// T006 : l'outil en main change la ligne Wipe. Pas de ceinture = mains vides.
	Inventaire = Pawn ? Pawn->FindComponentByClass<UInventaireComponent>() : nullptr;
	if (Inventaire)
	{
		Inventaire->OnInventaireChange.AddUniqueDynamic(
			this, &UWidgetInteraction::GererChangementInventaire);
	}

	if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		Mission->OnPhaseChange.AddUniqueDynamic(this, &UWidgetInteraction::GererChangementPhase);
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

	if (UMissionSubsystem* Mission = GetWorld() ? GetWorld()->GetSubsystem<UMissionSubsystem>() : nullptr)
	{
		Mission->OnPhaseChange.RemoveDynamic(this, &UWidgetInteraction::GererChangementPhase);
	}

	if (Inventaire)
	{
		Inventaire->OnInventaireChange.RemoveDynamic(
			this, &UWidgetInteraction::GererChangementInventaire);
	}
	Inventaire = nullptr;

	// La preuve visée survit au widget : on la débranche, sinon elle garderait un
	// abonné vers un widget retiré de l'écran.
	EcouterPreuveDe(nullptr);

	Super::NativeDestruct();
}

void UWidgetInteraction::GererChangementPhase(EPhaseMission NouvellePhase)
{
	RafraichirPrompt();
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

void UWidgetInteraction::GererChangementInventaire()
{
	// Outil choisi, rangé, ramassé ou lâché : la ligne Wipe (et Ramasser) peut changer.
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

	// T006 : outil en main (nullptr = mains vides) et outil visé (ligne Ramasser).
	const AOutil* OutilEnMain = Inventaire ? Inventaire->GetOutilEnMain() : nullptr;
	const UToolDataAsset* DonneesEnMain = OutilEnMain ? OutilEnMain->DonneesOutil.Get() : nullptr;
	const AOutil* OutilVise = ComposantInteraction ? Cast<AOutil>(ComposantInteraction->GetCurrentFocus()) : nullptr;

	// « E : Nettoyer (Éponge) », « F : Ramasser (Éponge) » : texte de la table + nom de l'outil.
	const FText FormatAvecOutil = LOCTEXT("AvecOutil", "{0} ({1})");

	// T007 : la cible « utilisable » donne elle-même sa ligne (« E : S'échapper »).
	// T009, T016 : un contenant aussi (« E : Ouvrir la housse », « E : Fermer le sac poubelle »).
	AActor* CibleVisee = ComposantInteraction ? ComposantInteraction->GetCurrentFocus() : nullptr;
	const ABoutonEchapper* BoutonVise = Cast<ABoutonEchapper>(CibleVisee);
	const UComposantContenant* ContenantVise = UComposantContenant::TrouverVise(ComposantInteraction);
	const AGants* GantsVises = Cast<AGants>(CibleVisee);
	FText TexteUtiliserCible = FText::GetEmpty();
	if (BoutonVise && !BoutonVise->TextePrompt.IsEmpty())
	{
		TexteUtiliserCible = BoutonVise->TextePrompt;
	}
	else if (ContenantVise && !(PreuveVisee && UComposantNettoyage::EstOutilCompatible(PreuveVisee, DonneesEnMain)))
	{
		// Vise a travers une empreinte : meme regle que E (APersonnageNettoyeur::EntreeUtiliser).
		TexteUtiliserCible = ContenantVise->GetTextePrompt();
	}
	// Un contenant sans texte (pendant la ronde, ou E sert a nettoyer) n'a pas de ligne E.
	const bool bUtiliserPossible = ContenantVise ? !TexteUtiliserCible.IsEmpty()
		: ComposantInteraction && ComposantInteraction->CanFocusPerform(EInteractionType::Utiliser);
	bool bLigneUtiliserFaite = false;

	// T009 : corps cloué visé, profil Décrocher. Même règle que l'appui sur E
	// (APersonnageNettoyeur::EntreeUtiliser et ACorps::Decrocher).
	const ACorps* CorpsADecrocher = Cast<ACorps>(CibleVisee);
	if (!CorpsADecrocher || !CorpsADecrocher->EstCloue() || bTientObjet || !ComposantInteraction
		|| !ComposantInteraction->CanFocusPerform(EInteractionType::Decrocher))
	{
		CorpsADecrocher = nullptr;
	}
	bool bLigneDecrocherFaite = false;

	// T013 : un corps cloué garde Pull dans son profil (R explique le refus, OnPullRefuse),
	// mais on ne propose pas « Tirer » : la ligne revient dès qu'il est décroché.
	const ACorps* CorpsVise = Cast<ACorps>(CibleVisee);
	const bool bPullImpossible = CorpsVise && CorpsVise->EstCloue();

	if (ComposantInteraction && !bTientObjet)
	{
		for (const TPair<EInteractionType, FText>& Entree : TextesInteractions)
		{
			const bool bAutorisee = Entree.Key == EInteractionType::Wipe
				? PreuveVisee != nullptr
				: Entree.Key == EInteractionType::Decrocher
					? CorpsADecrocher != nullptr
				: Entree.Key == EInteractionType::Utiliser
					? bUtiliserPossible
					: ComposantInteraction->CanFocusPerform(Entree.Key);
			if (Entree.Value.IsEmpty() || !bAutorisee
				|| (Entree.Key == EInteractionType::Pull && bPullImpossible))
			{
				continue;
			}

			// Wipe : même règle que l'appui sur E (UComposantNettoyage::EstOutilCompatible).
			if (Entree.Key == EInteractionType::Wipe)
			{
				if (!UComposantNettoyage::EstOutilCompatible(PreuveVisee, DonneesEnMain))
				{
					// Mauvais outil ou mains vides : on dit ce qu'il faut, E ne fera rien.
					Lignes.Add(FText::FormatNamed(TexteOutilRequis,
						TEXT("Outils"), UComposantNettoyage::DecrireOutilsRequis(PreuveVisee)));
				}
				else if (DonneesEnMain)
				{
					// « E : Nettoyer (Éponge) » : l'outil qui va servir.
					Lignes.Add(FText::Format(FormatAvecOutil, Entree.Value, DonneesEnMain->GetNomOutil()));
				}
				else
				{
					Lignes.Add(Entree.Value); // mains nues acceptées : comme avant T006
				}
				continue;
			}

			// Ramasser : nom de l'outil visé, ou le message de ceinture pleine.
			if (Entree.Key == EInteractionType::Ramasser && OutilVise)
			{
				if (Inventaire && Inventaire->EstPleine())
				{
					Lignes.Add(Inventaire->TexteCeinturePleine);
				}
				else if (OutilVise->DonneesOutil)
				{
					Lignes.Add(FText::Format(FormatAvecOutil, Entree.Value, OutilVise->DonneesOutil->GetNomOutil()));
				}
				else
				{
					Lignes.Add(Entree.Value);
				}
				continue;
			}

			// T015 : gants visés, leur propre texte ; rien si le joueur en porte déjà.
			if (Entree.Key == EInteractionType::Ramasser && GantsVises)
			{
				if (!Inventaire || !Inventaire->PorteGants())
				{
					Lignes.Add(GantsVises->TextePrompt);
				}
				continue;
			}

			// Décrocher : « E : Décrocher (Pied-de-biche) », ou ce qu'il manque.
			if (Entree.Key == EInteractionType::Decrocher)
			{
				Lignes.Add(CorpsADecrocher->EstOutilDecrocher(DonneesEnMain)
					? FText::Format(FormatAvecOutil, Entree.Value, DonneesEnMain->GetNomOutil())
					: CorpsADecrocher->TexteOutilManquant);
				bLigneDecrocherFaite = true;
				continue;
			}

			// Utiliser : le texte de la cible s'il y en a un, sinon celui de la table.
			if (Entree.Key == EInteractionType::Utiliser)
			{
				Lignes.Add(TexteUtiliserCible.IsEmpty() ? Entree.Value : TexteUtiliserCible);
				bLigneUtiliserFaite = true;
				continue;
			}

			Lignes.Add(Entree.Value);
		}

		// Table de WBP_Interaction sans ligne Utiliser (table surchargée dans le Blueprint
		// avant T007) : la ligne de la cible s'affiche quand même, à la fin.
		if (!bLigneUtiliserFaite && !TexteUtiliserCible.IsEmpty() && bUtiliserPossible)
		{
			Lignes.Add(TexteUtiliserCible);
		}

		// T016 : « F : Reprendre (Couteau) », même règle que la touche F
		// (APersonnageNettoyeur::EntreeRamasserOutil). Vide si rien à reprendre.
		const FText TexteReprendre = ContenantVise ? ContenantVise->GetTexteReprendre() : FText::GetEmpty();
		if (!TexteReprendre.IsEmpty())
		{
			Lignes.Add(TexteReprendre);
		}

		// Même secours pour Décrocher (table de WBP_Interaction sans ligne Décrocher).
		if (!bLigneDecrocherFaite && CorpsADecrocher)
		{
			Lignes.Add(CorpsADecrocher->EstOutilDecrocher(DonneesEnMain)
				? FText::Format(FormatAvecOutil, LOCTEXT("DecrocherSecours", "E : Décrocher"), DonneesEnMain->GetNomOutil())
				: CorpsADecrocher->TexteOutilManquant);
		}
	}

	// T014 : aide de la lampe UV, en dernier, indépendante de la cible visée.
	const AOutilLampeUV* Lampe = Cast<AOutilLampeUV>(OutilEnMain);
	if (Lampe && !bTientObjet)
	{
		const FText& TexteLampe = Lampe->EstAllumee() ? TexteEteindreLampe : TexteAllumerLampe;
		if (!TexteLampe.IsEmpty())
		{
			Lignes.Add(TexteLampe);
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
		// T009 : sur un corps cloué, la même barre montre le décrochage (0 -> 1).
		const float Pourcentage = PreuveVisee
			? PreuveVisee->GetProgressionNettoyage()
			: (CorpsADecrocher ? CorpsADecrocher->GetProgressionDecrochage() : 0.0f);
		BarProgression->SetPercent(Pourcentage);
		BarProgression->SetVisibility(
			(PreuveVisee || CorpsADecrocher) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

#undef LOCTEXT_NAMESPACE
