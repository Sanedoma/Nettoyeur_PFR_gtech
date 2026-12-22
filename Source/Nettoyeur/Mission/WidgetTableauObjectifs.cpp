#include "WidgetTableauObjectifs.h"

#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "MissionDataAsset.h"
#include "MissionSubsystem.h"

#define LOCTEXT_NAMESPACE "WidgetTableauObjectifs"

UWidgetTableauObjectifs::UWidgetTableauObjectifs(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Valeurs par defaut, modifiables dans les Class Defaults de WBP_Tableau.
	FormatObjectif = LOCTEXT("FormatObjectif", "- {0}");
	FormatSeuil = LOCTEXT("FormatSeuil", "Suspicion maximale : {Seuil} {Seuil}|plural(one=point,other=points)");
	FormatChrono = LOCTEXT("FormatChrono", "Temps restant : {Temps}");
	TexteSansMission = LOCTEXT("SansMission", "Aucune mission dans ce niveau.");
}

void UWidgetTableauObjectifs::NativeConstruct()
{
	Super::NativeConstruct();

	// Un widget de UWidgetComponent n'a pas forcement de joueur proprietaire :
	// on passe par le monde, qui existe toujours en jeu.
	UWorld* Monde = GetWorld();
	Mission = Monde ? Monde->GetSubsystem<UMissionSubsystem>() : nullptr;
	if (Mission)
	{
		// AddUniqueDynamic : NativeConstruct peut etre rappele (widget reconstruit).
		Mission->OnPhaseChange.AddUniqueDynamic(this, &UWidgetTableauObjectifs::GererChangementPhase);
		Mission->OnChronoChange.AddUniqueDynamic(this, &UWidgetTableauObjectifs::GererChangementChrono);
	}

	// Etat actuel : la mission a peut-etre deja demarre (ordre des BeginPlay non garanti).
	RafraichirTextes();
}

void UWidgetTableauObjectifs::NativeDestruct()
{
	if (Mission)
	{
		Mission->OnPhaseChange.RemoveDynamic(this, &UWidgetTableauObjectifs::GererChangementPhase);
		Mission->OnChronoChange.RemoveDynamic(this, &UWidgetTableauObjectifs::GererChangementChrono);
	}
	Mission = nullptr;

	Super::NativeDestruct();
}

void UWidgetTableauObjectifs::GererChangementPhase(EPhaseMission NouvellePhase)
{
	RafraichirTextes();
}

void UWidgetTableauObjectifs::GererChangementChrono(float TempsRestant)
{
	RafraichirChrono(TempsRestant);
}

void UWidgetTableauObjectifs::RafraichirTextes()
{
	const UMissionDataAsset* Donnees = Mission ? Mission->GetMission() : nullptr;

	if (TexteNomMission)
	{
		TexteNomMission->SetText(Donnees ? Donnees->NomMission : TexteSansMission);
	}

	if (TexteBriefing)
	{
		TexteBriefing->SetText(Donnees ? Donnees->Briefing : FText::GetEmpty());
	}

	if (TexteObjectifs)
	{
		// Une ligne par objectif non vide : « - Nettoyer le sang », etc.
		TArray<FText> Lignes;
		if (Donnees)
		{
			for (const FText& Objectif : Donnees->Objectifs)
			{
				if (!Objectif.IsEmpty())
				{
					Lignes.Add(FText::Format(FormatObjectif, Objectif));
				}
			}

			// D043 : le seuil vient du Data Asset, il ne peut pas contredire la vraie regle.
			if (!FormatSeuil.IsEmpty())
			{
				Lignes.Add(FText::Format(FormatObjectif,
					FText::FormatNamed(FormatSeuil, TEXT("Seuil"), Donnees->SeuilSuspicion)));
			}
		}
		TexteObjectifs->SetText(FText::Join(FText::AsCultureInvariant(TEXT("\n")), Lignes));
	}

	RafraichirChrono(Mission ? Mission->GetTempsRestant() : 0.0f);
}

void UWidgetTableauObjectifs::RafraichirChrono(float TempsRestant)
{
	if (!TexteChrono)
	{
		return;
	}

	// Sans mission, pas de chrono a montrer.
	if (!Mission || Mission->GetPhase() == EPhaseMission::Aucune)
	{
		TexteChrono->SetText(FText::GetEmpty());
		return;
	}

	TexteChrono->SetText(FText::FormatNamed(FormatChrono, TEXT("Temps"), UMissionSubsystem::FormaterTemps(TempsRestant)));
}

#undef LOCTEXT_NAMESPACE
