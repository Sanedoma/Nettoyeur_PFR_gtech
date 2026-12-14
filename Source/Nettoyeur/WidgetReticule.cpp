#include "WidgetReticule.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

UWidgetReticule::UWidgetReticule(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UWidgetReticule::NativeConstruct()
{
	Super::NativeConstruct();

	// Visible mais transparent pour la souris : ne gene jamais un clic (ecran de resultat, menus).
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

int32 UWidgetReticule::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	int32 Couche = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	// Pinceau blanc uni du style de base de Slate : la couleur vient de MakeBox.
	const FSlateBrush* Pinceau = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	if (!Pinceau)
	{
		return Couche;
	}

	// Le widget, ajoute au viewport, couvre tout l'ecran : son centre est le centre de l'ecran.
	const FVector2f Centre = FVector2f(AllottedGeometry.GetLocalSize()) * 0.5f;

	// Un carre de cote Cote, centre : position = centre - moitie du cote.
	auto DessinerCarre = [&](float Cote, const FLinearColor& CouleurCarre, int32 CoucheCarre)
	{
		const FVector2f TailleCarre(Cote, Cote);
		FSlateDrawElement::MakeBox(OutDrawElements, CoucheCarre,
			AllottedGeometry.ToPaintGeometry(TailleCarre, FSlateLayoutTransform(Centre - TailleCarre * 0.5f)),
			Pinceau, ESlateDrawEffect::None, CouleurCarre * InWidgetStyle.GetColorAndOpacityTint());
	};

	// Contour d'abord (dessous), puis le carre (dessus) : une couche de plus chacun.
	if (EpaisseurContour > 0.0f)
	{
		DessinerCarre(Taille + 2.0f * EpaisseurContour, CouleurContour, ++Couche);
	}
	DessinerCarre(Taille, Couleur, ++Couche);

	return Couche;
}
