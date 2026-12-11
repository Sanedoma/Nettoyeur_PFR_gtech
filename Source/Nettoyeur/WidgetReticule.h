#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WidgetReticule.generated.h"

/**
 * T010 (demande du developpeur) : le reticule, un petit carre au centre de l'ecran
 * pour savoir ou l'on vise. Entierement dessine par le C++ (NativePaint) : aucun
 * element a poser dans un Concepteur, aucun Widget Blueprint necessaire.
 * Cree par APersonnageNettoyeur (comme la ceinture et le HUD de mission), donc
 * present en mission comme dans un niveau de test ; cache par le personnage quand
 * l'ecran de resultat s'affiche. Le menu principal n'a pas de personnage : pas de reticule.
 * Pour changer taille ou couleurs sans C++ : creer un Widget Blueprint enfant de
 * WidgetReticule et le choisir dans Classe Widget Reticule du personnage.
 */
UCLASS()
class NETTOYEUR_API UWidgetReticule : public UUserWidget
{
	GENERATED_BODY()

public:
	UWidgetReticule(const FObjectInitializer& ObjectInitializer);

	/** Cote du carre central (unites d'interface, ~pixels en 1080p). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reticule",
		meta = (ClampMin = "1.0", ClampMax = "32.0"))
	float Taille = 5.0f;

	/** Couleur du carre (alpha = opacite). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reticule")
	FLinearColor Couleur = FLinearColor(1.0f, 1.0f, 1.0f, 0.8f);

	/** Epaisseur du contour sombre autour du carre (0 = pas de contour), pour le voir sur un fond clair. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reticule",
		meta = (ClampMin = "0.0", ClampMax = "8.0"))
	float EpaisseurContour = 1.0f;

	/** Couleur du contour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reticule")
	FLinearColor CouleurContour = FLinearColor(0.0f, 0.0f, 0.0f, 0.5f);

protected:
	virtual void NativeConstruct() override;

	/** Dessine le contour puis le carre, au centre de la zone du widget (tout l'ecran). */
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
};
