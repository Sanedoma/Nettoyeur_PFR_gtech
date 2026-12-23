#include "WidgetReticule.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

namespace
{
	// Proportions du dessin, en fraction du rayon des arcs.
	constexpr float RayonCercle = 0.13f;
	constexpr float EpaisseurArc = 0.034f;
	constexpr float EpaisseurCercle = 0.024f;

	/** Un trait qui s'affine : de Debut (epais) a Fin (pointe). */
	struct FPointe
	{
		FVector2f Debut;
		FVector2f Fin;
		float Epaisseur;
	};

	/** Points d'un arc de cercle centre sur Centre (angles en degres, 0 = vers la droite). */
	TArray<FVector2f> PointsArc(const FVector2f& Centre, float RayonArc, float AngleDebut, float AngleFin, int32 NbSegments)
	{
		TArray<FVector2f> Points;
		Points.Reserve(NbSegments + 1);
		for (int32 i = 0; i <= NbSegments; ++i)
		{
			const float Angle = FMath::DegreesToRadians(FMath::Lerp(AngleDebut, AngleFin, static_cast<float>(i) / NbSegments));
			Points.Add(Centre + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * RayonArc);
		}
		return Points;
	}
}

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

	// Le widget, ajoute au viewport, couvre tout l'ecran : son centre est le centre de l'ecran.
	const FVector2f Centre = FVector2f(AllottedGeometry.GetLocalSize()) * 0.5f;
	const FPaintGeometry Geometrie = AllottedGeometry.ToPaintGeometry();

	// Les pointes se repetent a gauche/droite (X) et en haut/bas (Y).
	TArray<FPointe> Pointes;
	for (const float X : { -1.0f, 1.0f })
	{
		Pointes.Add({ FVector2f(X * 0.06f, 0.0f), FVector2f(X * 0.645f, 0.0f), 0.03f }); // horizontale
		for (const float Y : { -1.0f, 1.0f })
		{
			Pointes.Add({ FVector2f(X * 0.707f, Y * 0.707f), FVector2f(X * 0.44f, Y * 0.44f), 0.034f }); // bout de l'arc
			Pointes.Add({ FVector2f(X * 0.12f, Y * 0.12f), FVector2f(X * 0.215f, Y * 0.195f), 0.03f }); // autour du cercle
		}
	}

	// Dessine tout le reticule ; Marge epaissit chaque trait (contour).
	auto Dessiner = [&](float Marge, const FLinearColor& CouleurTraits, int32 CoucheTraits)
	{
		const FLinearColor Teinte = CouleurTraits * InWidgetStyle.GetColorAndOpacityTint();
		auto Tracer = [&](TArray<FVector2f> Points, float Epaisseur)
		{
			FSlateDrawElement::MakeLines(OutDrawElements, CoucheTraits, Geometrie, MoveTemp(Points),
				ESlateDrawEffect::None, Teinte, true, FMath::Max(Epaisseur * Rayon, 1.0f) + 2.0f * Marge);
		};

		Tracer(PointsArc(Centre, Rayon, 135.0f, 225.0f, 24), EpaisseurArc); // arc gauche
		Tracer(PointsArc(Centre, Rayon, -45.0f, 45.0f, 24), EpaisseurArc); // arc droit
		Tracer(PointsArc(Centre, Rayon * RayonCercle, 0.0f, 360.0f, 24), EpaisseurCercle);

		// Une ligne Slate a une epaisseur fixe. Une pointe est donc faite de lignes emboitees qui
		// partent du meme point : la plus longue est la plus fine, la plus courte la plus epaisse.
		constexpr int32 NbLignes = 3;
		for (const FPointe& Pointe : Pointes)
		{
			for (int32 i = 1; i <= NbLignes; ++i)
			{
				const float Part = static_cast<float>(i) / NbLignes;
				Tracer({ Centre + Pointe.Debut * Rayon, Centre + FMath::Lerp(Pointe.Fin, Pointe.Debut, Part - 1.0f / NbLignes) * Rayon },
					Pointe.Epaisseur * Part);
			}
		}
	};

	// Contour d'abord (dessous), puis les traits (dessus) : une couche de plus chacun.
	if (EpaisseurContour > 0.0f)
	{
		Dessiner(EpaisseurContour, CouleurContour, ++Couche);
	}
	Dessiner(0.0f, Couleur, ++Couche);

	return Couche;
}
