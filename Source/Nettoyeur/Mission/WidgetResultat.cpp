#include "WidgetResultat.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MissionDataAsset.h"
#include "MissionSubsystem.h"

#define LOCTEXT_NAMESPACE "WidgetResultat"

UWidgetResultat::UWidgetResultat(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// L'ecran recoit le focus clavier en mode « UI seulement » (voir le personnage).
	// Reglage a faire a la construction : il n'est plus lu ensuite.
	SetIsFocusable(true);

	// Valeurs par defaut, modifiables dans les Class Defaults de WBP_Resultat.
	TexteSucces = LOCTEXT("Succes", "MISSION RÉUSSIE");
	TexteEchec = LOCTEXT("Echec", "MISSION ÉCHOUÉE");
	TexteRaisonRonde = LOCTEXT("RaisonRonde", "La police a terminé sa ronde.");
	TexteRaisonEchappe = LOCTEXT("RaisonEchappe", "Tu t'es échappé avant la fin.");
	TexteRaisonArrete = LOCTEXT("RaisonArrete", "Tu as été arrêté par la police.");

	// T010 : le verdict dit POURQUOI (arrete, ou trop / pas assez de preuves vues).
	TexteVerdictArrete = LOCTEXT("VerdictArrete", "Échec : la police t'a vu.");
	TexteVerdictEchecScore = LOCTEXT("VerdictEchecScore",
		"Échec : la police a trouvé trop de preuves (suspicion {Score} > seuil {Seuil}).\n"
		"Toi, elle ne t'a pas vu.");
	TexteVerdictSucces = LOCTEXT("VerdictSucces",
		"Réussite : la police n'a pas trouvé assez de preuves (suspicion {Score} ≤ seuil {Seuil}).");

	FormatDetails = LOCTEXT("FormatDetails",
		"{Raison}\n"
		"{Verdict}\n"
		"Suspicion : {Score} {Score}|plural(one=point,other=points) (seuil : {Seuil})\n"
		"Preuves vues par la police : {Vues}\n"
		"Preuves restantes dans la maison (non vues, elles ne comptent pas) : {Restantes}\n"
		"Preuves emportées avec toi : {Emportees}\n"
		"Preuves évacuées dehors : {Evacuees}\n"
		"Preuves traitées (nettoyées + évacuées) : {Traitees}\n"
		"Traces laissées par toi : {Traces}\n"
		"Temps utilisé : {Temps}");

	// T015 : va dans {Traces}, donc aussi dans un WBP dont FormatDetails serait surcharge.
	FormatTraces = LOCTEXT("FormatTraces",
		"{Total}. Encore dans la maison : {Pas} pas ({PasVus} {PasVusAccord}|plural(one=vu,other=vus)), "
		"{Empreintes} {EmpreintesAccord}|plural(one=empreinte,other=empreintes) ({EmpreintesVues} {EmpreintesVuesAccord}|plural(one=vue,other=vues)), "
		"{Sang} {SangAccord}|plural(one=tache,other=taches) de sang ({SangVu} {SangVuAccord}|plural(one=vue,other=vues))");
	TexteAucuneTrace = LOCTEXT("AucuneTrace", "aucune");
}

void UWidgetResultat::NativeConstruct()
{
	Super::NativeConstruct();

	if (BoutonRetourMenu)
	{
		// OnClicked = l'evenement « On Clicked » du bouton dans le Graphe.
		BoutonRetourMenu->OnClicked.AddUniqueDynamic(this, &UWidgetResultat::GererClicRetourMenu);
	}
}

void UWidgetResultat::NativeDestruct()
{
	if (BoutonRetourMenu)
	{
		BoutonRetourMenu->OnClicked.RemoveDynamic(this, &UWidgetResultat::GererClicRetourMenu);
	}

	Super::NativeDestruct();
}

void UWidgetResultat::AfficherResultat(const FResultatMission& Resultat)
{
	if (TexteTitre)
	{
		TexteTitre->SetText(Resultat.bSucces ? TexteSucces : TexteEchec);
	}

	if (!TexteDetails)
	{
		return;
	}

	FText TexteRaison;
	switch (Resultat.Raison)
	{
	case ERaisonFinMission::Echappe:
		TexteRaison = TexteRaisonEchappe;
		break;
	case ERaisonFinMission::Arrete:
		TexteRaison = TexteRaisonArrete;
		break;
	default:
		TexteRaison = TexteRaisonRonde;
		break;
	}

	// FFormatNamedArguments : la liste { nom -> valeur } que FormatNamed remplit.
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("Raison"), TexteRaison);
	// D043 : des points. On donne le NOMBRE (pas un texte) : FText l'ecrit selon la langue,
	// sans decimale inutile (« 17 », « 3,5 »), et |plural peut choisir « point » / « points ».
	Arguments.Add(TEXT("Score"), Resultat.Suspicion);
	Arguments.Add(TEXT("Seuil"), Resultat.SeuilSuspicion);
	Arguments.Add(TEXT("Vues"), FText::AsNumber(Resultat.NombrePreuvesVues));
	Arguments.Add(TEXT("Restantes"), FText::AsNumber(Resultat.NombrePreuvesRestantes));
	// T008 : nouvelles lignes du bilan (preuves emportees en s'echappant, evacuees dehors).
	Arguments.Add(TEXT("Emportees"), FText::AsNumber(Resultat.NombrePreuvesEmportees));
	Arguments.Add(TEXT("Evacuees"), FText::AsNumber(Resultat.NombrePreuvesEvacuees));
	Arguments.Add(TEXT("Traitees"), FText::AsNumber(Resultat.NombrePreuvesTraitees));

	// T015 : pas, empreintes et sang repandu, avec ce que la police en a vu.
	Arguments.Add(TEXT("Total"), Resultat.NombreTracesJoueur);
	// En francais, 0 est au singulier (« 0 vu »), mais |plural suit la langue du texte source,
	// l'anglais, ou 0 est au pluriel : {NomAccord} vaut donc 1 quand le nombre vaut 0.
	auto AjouterNombre = [&Arguments](const FString& Nom, int32 Nombre)
	{
		Arguments.Add(Nom, Nombre);
		Arguments.Add(Nom + TEXT("Accord"), FMath::Max(Nombre, 1));
	};
	AjouterNombre(TEXT("Pas"), Resultat.TracesPas.Restantes);
	AjouterNombre(TEXT("PasVus"), Resultat.TracesPas.Vues);
	AjouterNombre(TEXT("Empreintes"), Resultat.TracesEmpreintes.Restantes);
	AjouterNombre(TEXT("EmpreintesVues"), Resultat.TracesEmpreintes.Vues);
	AjouterNombre(TEXT("Sang"), Resultat.TracesSang.Restantes);
	AjouterNombre(TEXT("SangVu"), Resultat.TracesSang.Vues);
	Arguments.Add(TEXT("Traces"), Resultat.NombreTracesJoueur > 0
		? FText::Format(FormatTraces, Arguments) : TexteAucuneTrace);
	Arguments.Add(TEXT("Temps"), UMissionSubsystem::FormaterTemps(Resultat.TempsUtilise));

	// T010 : verdict. Meme regle que UMissionSubsystem::CalculerResultat (D043) :
	// arrete = echec quoi qu'il arrive ; sinon bSucces dit si la suspicion <= seuil.
	const FText& FormatVerdict = Resultat.Raison == ERaisonFinMission::Arrete ? TexteVerdictArrete
		: (Resultat.bSucces ? TexteVerdictSucces : TexteVerdictEchecScore);
	Arguments.Add(TEXT("Verdict"), FText::Format(FormatVerdict, Arguments));

	TexteDetails->SetText(FText::Format(FormatDetails, Arguments));
}

void UWidgetResultat::GererClicRetourMenu()
{
	// Un seul clic compte : le changement de niveau a lieu a l'image suivante.
	if (BoutonRetourMenu)
	{
		BoutonRetourMenu->SetIsEnabled(false);
	}

	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}

	// La pause appartient au monde qu'on quitte ; on la leve quand meme, par proprete.
	UGameplayStatics::SetGamePaused(this, false);

	const UMissionSubsystem* Mission = Monde->GetSubsystem<UMissionSubsystem>();
	const UMissionDataAsset* Donnees = Mission ? Mission->GetMission() : nullptr;
	if (Donnees && !Donnees->NiveauMenu.IsNull())
	{
		// OpenLevel detruit ce monde et en charge un nouveau : tout repart de zero.
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, Donnees->NiveauMenu);
		return;
	}

	// Reglage oublie : plutot que de laisser le joueur bloque, on relance le niveau.
	UE_LOG(LogMission, Warning, TEXT("Retour au menu : NiveauMenu n'est pas regle dans le Data Asset de la mission, le niveau est relance."));
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

#undef LOCTEXT_NAMESPACE
