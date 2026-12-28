#include "EvidenceComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "EvidenceSubsystem.h"
#include "EvidenceTypeDataAsset.h"
#include "Nettoyeur/Contenants/ComposantContenant.h"

UEvidenceComponent::UEvidenceComponent()
{
	// Pas de Tick : la preuve ne change que quand une action l'appelle.
	PrimaryComponentTick.bCanEverTick = false;
}

void UEvidenceComponent::BeginPlay()
{
	Super::BeginPlay();

	// T005 : le type est recopie ICI, avant l'enregistrement, pour que la toute
	// premiere valeur du score utilise deja la gravite du Data Asset. C'est la
	// recopie qui fait foi : changer GraviteParDefaut dans le DA suffit, les
	// valeurs enregistrees dans les acteurs du niveau sont remplacees ici.
	AppliquerTypePreuve();

	// Les bornes de l'editeur ne protegent pas d'une valeur ecrite par le C++
	// ou par un Blueprint : on garantit qu'une preuve neuve est dans 0..1.
	Intensite = FMath::Clamp(Intensite, 0.0f, 1.0f);
	Gravite = FMath::Max(Gravite, 0.0f);

	if (UEvidenceSubsystem* Registre = GetRegistre())
	{
		Registre->EnregistrerPreuve(this);
	}
}

void UEvidenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Acteur detruit, fin de partie ou changement de niveau : on quitte le registre.
	// Seule une vraie destruction en cours de partie (Destroyed) garde la gravite
	// de la preuve dans le total du score (D014) ; arret de Play, changement de
	// niveau ou dechargement d'un sous-niveau ne comptent pas comme destruction.
	if (UEvidenceSubsystem* Registre = GetRegistre())
	{
		Registre->DesenregistrerPreuve(this, EndPlayReason == EEndPlayReason::Destroyed);
	}

	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void UEvidenceComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	// Confort d'edition seulement : les champs grises montrent les valeurs du type.
	// En jeu, c'est la recopie du BeginPlay qui compte (elle relit le DA a jour).
	const FName NomPropriete = PropertyChangedEvent.GetPropertyName();
	if (NomPropriete == GET_MEMBER_NAME_CHECKED(UEvidenceComponent, TypePreuve)
		|| NomPropriete == GET_MEMBER_NAME_CHECKED(UEvidenceComponent, bSurchargerGravite))
	{
		AppliquerTypePreuve();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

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

void UEvidenceComponent::DefinirTypePreuve(UEvidenceTypeDataAsset* NouveauType)
{
	if (NouveauType == TypePreuve)
	{
		return;
	}

	TypePreuve = NouveauType;
	AppliquerTypePreuve();

	// Avant le BeginPlay (CreerPreuve) personne n'ecoute encore et le registre
	// ignore une preuve non enregistree : la diffusion est alors sans effet.
	NotifierChangement();
}

void UEvidenceComponent::MarquerDecouverte()
{
	// Deja decouverte : rien, pour qu'une preuve ne soit annoncee qu'une fois.
	if (bDecouverte)
	{
		return;
	}

	bDecouverte = true;

	// Abonnes de la preuve (apparence, prompt) et affichage de debug du registre.
	NotifierChangement();

	// Annonce globale pour qui suit TOUTES les preuves (tableau du van, T008).
	if (UEvidenceSubsystem* Registre = GetRegistre())
	{
		Registre->NotifierPreuveDecouverte(this);
	}
}

bool UEvidenceComponent::PeutEtreReveleeParUV() const
{
	return Visibilite == EEvidenceVisibilite::UVSeulement
		&& Etat == EEvidenceState::Active
		&& !EstEvacuee()
		&& GetOwner() && !GetOwner()->IsHidden();
}

void UEvidenceComponent::DefinirSousLampeUV(bool bEclairee)
{
	if (bEclairee == bSousLampeUV)
	{
		return;
	}

	bSousLampeUV = bEclairee;

	// Seulement les abonnes de la preuve (son apparence) : le score ne depend pas de la
	// lampe, inutile de faire recalculer le registre.
	OnEvidenceChanged.Broadcast(this);
}

void UEvidenceComponent::DefinirEmplacement(EEvidenceEmplacement NouvelEmplacement)
{
	if (NouvelEmplacement == Emplacement)
	{
		return;
	}

	Emplacement = NouvelEmplacement;
	NotifierChangement();
}

void UEvidenceComponent::AppliquerTypePreuve()
{
	// Sans type : valeurs propres du composant, comportement T003/T004 inchange.
	if (!TypePreuve)
	{
		return;
	}

	Type = TypePreuve->Famille;
	Visibilite = TypePreuve->Visibilite;

	// Un nom vide dans le DA est un oubli de reglage : on garde celui du composant
	// plutot que d'afficher une ligne sans nom.
	if (!TypePreuve->NomAffiche.IsEmpty())
	{
		NomAffiche = TypePreuve->NomAffiche;
	}

	if (!bSurchargerGravite)
	{
		Gravite = FMath::Max(TypePreuve->GraviteParDefaut, 0.0f);
	}
}

bool UEvidenceComponent::PeutEtreEvacueeSeule() const
{
	// Sans type : rien ne l'interdit (comportement des preuves T003/T004).
	return !TypePreuve || TypePreuve->bEvacuableSeul;
}

float UEvidenceComponent::GetContributionScore() const
{
	// Masquee contribue 0 en v1 : regle PROVISOIRE (GDD §5.5 demande une regle
	// explicite ; elle pourra devenir une fraction quand l'inspection existera).
	// T008 (D027) : une preuve evacuee reste Active (on ne l'a pas nettoyee) mais
	// elle n'est plus dans la maison : elle contribue 0. Sa gravite reste dans
	// GetContributionMaximale (total), sinon evacuer ferait monter le score des autres.
	// Avant toute evacuation, l'emplacement vaut Scene : le score est inchange.
	return Etat == EEvidenceState::Active && !EstEvacuee() ? Gravite * Intensite : 0.0f;
}

float UEvidenceComponent::GetContributionMaximale() const
{
	// Une preuve Neutralisee ou Masquee reste dans le total : elle faisait partie
	// de la scene, la neutraliser doit faire BAISSER le score.
	return Etat == EEvidenceState::Invalide ? 0.0f : Gravite;
}

bool UEvidenceComponent::PeutEtreVueParPolice(bool bAvecLampeUV) const
{
	// D046 : a l'oeil nu, ou sous la lampe UV d'un policier a l'arret.
	const bool bVisibilitePermise = Visibilite == EEvidenceVisibilite::Directe
		|| (bAvecLampeUV && Visibilite == EEvidenceVisibilite::UVSeulement);

	// D024 / D025 : sans lampe, la police ne voit qu'a l'oeil nu. Une preuve nettoyee
	// (Neutralisee), cachee (Masquee) ou incoherente (Invalide) n'est pas vue.
	// T008 : une preuve evacuee dehors n'est plus dans la maison que la police inspecte.
	return !bVueParPolice
		&& Etat == EEvidenceState::Active
		&& !EstEvacuee()
		&& !EstDissimulee()
		&& bVisibilitePermise;
}

bool UEvidenceComponent::EstDissimulee() const
{
	if (Emplacement != EEvidenceEmplacement::Contenant)
	{
		return false;
	}

	// On remonte les attaches : empreinte -> couteau -> sac.
	for (const AActor* Acteur = GetOwner(); Acteur; Acteur = Acteur->GetAttachParentActor())
	{
		if (const UComposantContenant* Contenant = Acteur->FindComponentByClass<UComposantContenant>())
		{
			return Contenant->DissimuleContenu();
		}
	}
	return false;
}

bool UEvidenceComponent::MarquerVueParPolice(bool bAvecLampeUV)
{
	if (!PeutEtreVueParPolice(bAvecLampeUV))
	{
		return false;
	}

	bVueParPolice = true;

	// On fige l'intensite du moment : si la preuve changeait encore apres la ronde,
	// la suspicion resterait celle de ce que la police a vu.
	IntensiteVueParPolice = Intensite;

	NotifierChangement();
	return true;
}

AActor* UEvidenceComponent::GetActeurVisible() const
{
	// Cache et attache : on regarde son contenant (GetAttachParentActor = parent direct,
	// puis le parent du parent...). Ex. corps -> housse.
	AActor* Acteur = GetOwner();
	while (Acteur && Acteur->IsHidden() && Acteur->GetAttachParentActor())
	{
		Acteur = Acteur->GetAttachParentActor();
	}

	return (Acteur && !Acteur->IsHidden()) ? Acteur : nullptr;
}

float UEvidenceComponent::GetContributionVueParPolice() const
{
	return bVueParPolice ? Gravite * IntensiteVueParPolice : 0.0f;
}

void UEvidenceComponent::NotifierChangement()
{
	OnEvidenceChanged.Broadcast(this);

	if (UEvidenceSubsystem* Registre = GetRegistre())
	{
		Registre->NotifierChangementPreuve(this);
	}
}

UEvidenceSubsystem* UEvidenceComponent::GetRegistre() const
{
	// GetSubsystem rend nullptr dans un monde sans registre (editeur, apercu) :
	// voir UEvidenceSubsystem::DoesSupportWorldType.
	const UWorld* Monde = GetWorld();
	return Monde ? Monde->GetSubsystem<UEvidenceSubsystem>() : nullptr;
}
