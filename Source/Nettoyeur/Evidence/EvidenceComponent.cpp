#include "EvidenceComponent.h"

#include "Engine/World.h"
#include "EvidenceSubsystem.h"

UEvidenceComponent::UEvidenceComponent()
{
	// Pas de Tick : la preuve ne change que quand une action l'appelle.
	PrimaryComponentTick.bCanEverTick = false;
}

void UEvidenceComponent::BeginPlay()
{
	Super::BeginPlay();

	// Les bornes de l'editeur ne protegent pas d'une valeur ecrite par le C++
	// ou par un Blueprint : on garantit qu'une preuve neuve est dans 0..1.
	Intensite = FMath::Clamp(Intensite, 0.0f, 1.0f);
	Gravite = FMath::Max(Gravite, 0.0f);

	if (UWorld* Monde = GetWorld())
	{
		if (UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
		{
			Registre->EnregistrerPreuve(this);
		}
	}
}

void UEvidenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Acteur detruit, fin de partie ou changement de niveau : on quitte le registre.
	// Seule une vraie destruction en cours de partie (Destroyed) garde la gravite
	// de la preuve dans le total du score (D014) ; arret de Play, changement de
	// niveau ou dechargement d'un sous-niveau ne comptent pas comme destruction.
	if (UWorld* Monde = GetWorld())
	{
		if (UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
		{
			Registre->DesenregistrerPreuve(this, EndPlayReason == EEndPlayReason::Destroyed);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UEvidenceComponent::ReduireIntensite(float Quantite)
{
	if (Etat != EEvidenceState::Active || Quantite <= 0.0f)
	{
		return;
	}

	Intensite = FMath::Clamp(Intensite - Quantite, 0.0f, 1.0f);

	// Regle du GDD §5.2 : nettoyage complet = preuve neutralisee.
	// Tolerance : avec un pas comme 0,1, dix soustractions en float laissent un
	// reste de l'ordre de 0,0000001 au lieu de 0 ; ce reste compte comme 0.
	if (Intensite <= UE_KINDA_SMALL_NUMBER)
	{
		Intensite = 0.0f;
		Etat = EEvidenceState::Neutralisee;
	}

	NotifierChangement();
}

void UEvidenceComponent::DefinirIntensite(float NouvelleIntensite)
{
	const float IntensiteBornee = FMath::Clamp(NouvelleIntensite, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(IntensiteBornee, Intensite))
	{
		return;
	}

	Intensite = IntensiteBornee;
	NotifierChangement();
}

void UEvidenceComponent::DefinirEtat(EEvidenceState NouvelEtat)
{
	if (NouvelEtat == Etat)
	{
		return;
	}

	Etat = NouvelEtat;
	NotifierChangement();
}

float UEvidenceComponent::GetContributionScore() const
{
	// Masquee contribue 0 en v1 : regle PROVISOIRE (GDD §5.5 demande une regle
	// explicite ; elle pourra devenir une fraction quand l'inspection existera).
	return Etat == EEvidenceState::Active ? Gravite * Intensite : 0.0f;
}

float UEvidenceComponent::GetContributionMaximale() const
{
	// Une preuve Neutralisee ou Masquee reste dans le total : elle faisait partie
	// de la scene, la neutraliser doit faire BAISSER le score.
	return Etat == EEvidenceState::Invalide ? 0.0f : Gravite;
}

void UEvidenceComponent::NotifierChangement()
{
	OnEvidenceChanged.Broadcast(this);

	if (UWorld* Monde = GetWorld())
	{
		if (UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
		{
			Registre->NotifierChangementPreuve(this);
		}
	}
}
