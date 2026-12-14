#include "CheminRonde.h"

#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

ACheminRonde::ACheminRonde()
{
	// Pas de Tick : le chemin n'est qu'une donnee lue par le policier.
	PrimaryActorTick.bCanEverTick = false;

	// Racine sans forme : la position de l'acteur sert d'origine aux points.
	USceneComponent* Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);

#if WITH_EDITORONLY_DATA
	// Composant qui n'existe que dans l'editeur (absent du jeu exporte) : une icone
	// cliquable, sinon cet acteur invisible ne se selectionne que dans l'Organiseur.
	Icone = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icone"));
	if (Icone)
	{
		Icone->SetupAttachment(Racine);
	}
#endif

	// Cache en jeu : la police ne voit pas son chemin, le joueur non plus.
	SetActorHiddenInGame(true);
}

FVector ACheminRonde::GetPositionMonde(int32 Index) const
{
	if (!Points.IsValidIndex(Index))
	{
		return GetActorLocation();
	}

	// Position relative -> monde : applique la position, la rotation et l'echelle du chemin.
	return GetActorTransform().TransformPosition(Points[Index].Position);
}

bool ACheminRonde::EstArret(int32 Index) const
{
	return Points.IsValidIndex(Index) && Points[Index].bArret;
}

void ACheminRonde::DessinerDebug(float Duree) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}

	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FVector Point = GetPositionMonde(Index);
		if (Index > 0)
		{
			DrawDebugLine(Monde, GetPositionMonde(Index - 1), Point, FColor::Cyan, false, Duree, 0, 2.0f);
		}
		DrawDebugSphere(Monde, Point, EstArret(Index) ? 25.0f : 10.0f, 8, EstArret(Index) ? FColor::Orange : FColor::Cyan, false, Duree);
	}
}
