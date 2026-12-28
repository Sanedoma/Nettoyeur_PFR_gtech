#include "WidgetCeinture.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InventaireComponent.h"
#include "Outil.h"
#include "TimerManager.h"
#include "ToolDataAsset.h"

#define LOCTEXT_NAMESPACE "WidgetCeinture"

UWidgetCeinture::UWidgetCeinture(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	FormatPoids = LOCTEXT("FormatPoids", "Poids : {Poids} kg");
	TexteGants = LOCTEXT("Gants", "Gants mis");
}

void UWidgetCeinture::NativeConstruct()
{
	Super::NativeConstruct();

	// Le message n'apparait que sur demande (GererMessage).
	if (TexteMessage)
	{
		TexteMessage->SetVisibility(ESlateVisibility::Hidden);
	}

	// Normalement le personnage a deja donne sa ceinture (DefinirInventaire) ;
	// sinon (widget cree a la main dans un graphe) on la cherche sur le pawn.
	if (!Inventaire)
	{
		APawn* Pawn = GetOwningPlayerPawn();
		DefinirInventaire(Pawn ? Pawn->FindComponentByClass<UInventaireComponent>() : nullptr);
		if (!Inventaire)
		{
			UE_LOG(LogOutils, Warning, TEXT("WidgetCeinture : aucun InventaireComponent sur le pawn proprietaire (%s), la barre reste vide."),
				*GetNameSafe(Pawn));
		}
		return;
	}

	// Widget remis a l'ecran apres un retrait : on se reabonne.
	Abonner();
	Rafraichir();
}

void UWidgetCeinture::NativeDestruct()
{
	Desabonner();

	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieMessage);
	}

	Super::NativeDestruct();
}

void UWidgetCeinture::DefinirInventaire(UInventaireComponent* NouvelInventaire)
{
	if (NouvelInventaire != Inventaire)
	{
		Desabonner();
		Inventaire = NouvelInventaire;
		Abonner();
	}
	Rafraichir();
}

void UWidgetCeinture::Abonner()
{
	if (Inventaire)
	{
		// AddUniqueDynamic : jamais deux abonnements au meme evenement.
		Inventaire->OnInventaireChange.AddUniqueDynamic(this, &UWidgetCeinture::GererChangementInventaire);
		Inventaire->OnMessageInventaire.AddUniqueDynamic(this, &UWidgetCeinture::GererMessage);
	}
}

void UWidgetCeinture::Desabonner()
{
	if (Inventaire)
	{
		Inventaire->OnInventaireChange.RemoveDynamic(this, &UWidgetCeinture::GererChangementInventaire);
		Inventaire->OnMessageInventaire.RemoveDynamic(this, &UWidgetCeinture::GererMessage);
	}
}

void UWidgetCeinture::GererChangementInventaire()
{
	Rafraichir();
}

void UWidgetCeinture::GererMessage(const FText& Message)
{
	if (!TexteMessage)
	{
		return;
	}

	TexteMessage->SetText(Message);
	TexteMessage->SetVisibility(ESlateVisibility::HitTestInvisible);

	// Minuterie : appelle EffacerMessage une fois, DureeMessage secondes plus tard.
	// Un nouveau message relance la meme minuterie (meme poignee) au lieu d'en empiler.
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().SetTimer(MinuterieMessage, this, &UWidgetCeinture::EffacerMessage, DureeMessage, false);
	}
}

void UWidgetCeinture::EffacerMessage()
{
	if (TexteMessage)
	{
		TexteMessage->SetVisibility(ESlateVisibility::Hidden);
	}
}

void UWidgetCeinture::ConstruireCases(int32 Nombre)
{
	FondsCases.Reset();
	IconesCases.Reset();
	NomsCases.Reset();

	if (!BoiteCases || !WidgetTree)
	{
		return;
	}

	BoiteCases->ClearChildren();

	// Une case = Border (fond colore) > SizeBox (taille fixe) > Overlay (empile) :
	//   Image (icone, remplit la case), Texte (nom, centre), Texte (numero, en haut a gauche).
	// ConstructWidget = equivalent C++ d'un glisser depuis la Palette du Concepteur.
	for (int32 Index = 0; Index < Nombre; ++Index)
	{
		UBorder* Fond = WidgetTree->ConstructWidget<UBorder>();
		USizeBox* Taille = WidgetTree->ConstructWidget<USizeBox>();
		UOverlay* Pile = WidgetTree->ConstructWidget<UOverlay>();
		UImage* Icone = WidgetTree->ConstructWidget<UImage>();
		UTextBlock* Nom = WidgetTree->ConstructWidget<UTextBlock>();
		UTextBlock* Numero = WidgetTree->ConstructWidget<UTextBlock>();
		if (!Fond || !Taille || !Pile || !Icone || !Nom || !Numero)
		{
			return;
		}

		Fond->SetPadding(FMargin(4.0f));
		Fond->SetBrushColor(CouleurCase);
		Fond->SetVisibility(ESlateVisibility::HitTestInvisible);

		Taille->SetWidthOverride(TailleCase);
		Taille->SetHeightOverride(TailleCase);

		// La police par defaut (24) est trop grande pour une case : on la copie et on la reduit.
		FSlateFontInfo Police = Nom->GetFont();
		Police.Size = static_cast<float>(TaillePolice);
		Nom->SetFont(Police);
		Nom->SetJustification(ETextJustify::Center);
		Nom->SetAutoWrapText(true);

		Numero->SetFont(Police);
		Numero->SetText(FText::AsNumber(Index + 1));

		Fond->SetContent(Taille);
		Taille->SetContent(Pile);

		if (UOverlaySlot* EmplacementIcone = Pile->AddChildToOverlay(Icone))
		{
			EmplacementIcone->SetHorizontalAlignment(HAlign_Fill);
			EmplacementIcone->SetVerticalAlignment(VAlign_Fill);
		}
		if (UOverlaySlot* EmplacementNom = Pile->AddChildToOverlay(Nom))
		{
			EmplacementNom->SetHorizontalAlignment(HAlign_Center);
			EmplacementNom->SetVerticalAlignment(VAlign_Center);
		}
		if (UOverlaySlot* EmplacementNumero = Pile->AddChildToOverlay(Numero))
		{
			EmplacementNumero->SetHorizontalAlignment(HAlign_Left);
			EmplacementNumero->SetVerticalAlignment(VAlign_Top);
		}

		if (UHorizontalBoxSlot* EmplacementCase = BoiteCases->AddChildToHorizontalBox(Fond))
		{
			EmplacementCase->SetPadding(FMargin(EcartCases * 0.5f, 0.0f));
		}

		FondsCases.Add(Fond);
		IconesCases.Add(Icone);
		NomsCases.Add(Nom);
	}
}

void UWidgetCeinture::Rafraichir()
{
	const int32 Nombre = Inventaire ? Inventaire->GetNombreEmplacements() : 0;
	if (FondsCases.Num() != Nombre)
	{
		ConstruireCases(Nombre);
	}

	const int32 IndexEnMain = Inventaire ? Inventaire->GetIndexEnMain() : INDEX_NONE;

	for (int32 Index = 0; Index < FondsCases.Num(); ++Index)
	{
		const AOutil* Outil = Inventaire ? Inventaire->GetOutilDansEmplacement(Index) : nullptr;
		const UToolDataAsset* Donnees = Outil ? Outil->DonneesOutil.Get() : nullptr;
		UTexture2D* Texture = Donnees ? Donnees->Icone.Get() : nullptr;

		// Case de l'outil en main surlignee.
		if (UBorder* Fond = FondsCases[Index])
		{
			Fond->SetBrushColor(Index == IndexEnMain ? CouleurCaseActive : CouleurCase);
		}

		// Icone si l'outil en a une...
		if (UImage* Icone = IconesCases[Index])
		{
			if (Texture)
			{
				Icone->SetBrushFromTexture(Texture);
				Icone->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				Icone->SetVisibility(ESlateVisibility::Collapsed);
			}
		}

		// ... sinon son nom (en attendant les icones de la piste art).
		if (UTextBlock* Nom = NomsCases[Index])
		{
			if (Outil && !Texture)
			{
				Nom->SetText(Donnees ? Donnees->GetNomOutil() : FText::FromString(Outil->GetActorNameOrLabel()));
				Nom->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				Nom->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	if (TextePoids)
	{
		// Une decimale : « Poids : 2,3 kg » (le separateur suit la langue du jeu).
		FNumberFormattingOptions Format;
		Format.MinimumFractionalDigits = 1;
		Format.MaximumFractionalDigits = 1;
		const float Poids = Inventaire ? Inventaire->GetPoidsTotal() : 0.0f;
		const FText Ligne = FText::FormatNamed(FormatPoids, TEXT("Poids"), FText::AsNumber(Poids, &Format));

		// T015 : « Poids : 2,3 kg  |  Gants mis », dans le meme bloc de texte.
		const bool bGants = Inventaire && Inventaire->PorteGants();
		TextePoids->SetText(bGants
			? FText::Format(LOCTEXT("PoidsEtGants", "{0}  |  {1}"), Ligne, TexteGants)
			: Ligne);
	}
}

#undef LOCTEXT_NAMESPACE
