#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ZoneDehors.generated.h"

class APawn;
class UBoxComponent;
class UComposantContenant;
class UComposantDepot;
class UEvidenceComponent;

/**
 * Zone « Dehors » (T008, D027) : une boite placee derriere une porte ou une
 * fenetre ouverte sur l'exterieur. Une preuve qu'on peut porter, jetee ou posee
 * dedans, est EVACUEE : elle ne compte plus dans le score, la police ne la voit
 * pas, sa gravite reste dans le total (D014), et l'acteur disparait (cache).
 *
 * Quand ? Les quatre conditions a la fois :
 *   1. l'acteur porte un UEvidenceComponent, est transportable (profil Grab ou
 *      Pull, T009) et se trouve dans la boite ;
 *   2. il n'est ni tenu (Grab / Pull) ni attache au joueur (UMissionSubsystem::EstPorteParJoueur) ;
 *   3. sa preuve est Active ;
 *   4. son type l'autorise (UEvidenceTypeDataAsset::bEvacuableSeul), sinon refus + message.
 * La detection (entree dans la boite, objet relache ou lance dedans) est faite par
 * UComposantDepot (T009 : mecanique partagee avec la housse) ; la zone recoit
 * OnObjetDepose et applique ces regles (EvacuerSiPossible).
 *
 * Outils (AOutil) : un outil jete dehors disparait et sort de la ceinture, qu'il
 * soit souille (preuve evacuee) ou propre (pas une preuve, rien n'est compte).
 * Contenant portable (housse T009, sac poubelle T016) : ferme, il evacue tout son contenu
 * puis disparait ; ouvert ou vide, il est refuse avec un message.
 * T016 (D048) : une preuve refusee n'est pas a l'abri. Au debut de la ronde, la police voit
 * d'office ce qui se trouve dans la zone (UMissionSubsystem::SignalerRestesDehors).
 * Empreintes collees a un objet (T015) : elles partent avec lui. Un objet sans preuve
 * propre (caisse) qui porte une empreinte active est donc evacue, comme une preuve.
 * Le joueur et les objets sans aucune preuve ne sont jamais touches.
 * Rien ne se passe pendant la ronde ni sur l'ecran de resultat.
 */
UCLASS()
class NETTOYEUR_API AZoneDehors : public AActor
{
	GENERATED_BODY()

public:
	AZoneDehors();

	/**
	 * Le volume (racine). Sa taille se regle dans les Details : Box Extent = demi-taille
	 * en cm (ou avec l'echelle de l'acteur). Profil de collision « Trigger » : il
	 * detecte sans rien bloquer et la visee (canal Visibility) le traverse.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone dehors")
	TObjectPtr<UBoxComponent> Boite;

	/**
	 * T009 : detection des objets deposes dans Boite (entree, ou relache / lance
	 * dedans). Son reglage IntervalleVerification (0,2 s) remplace celui de la zone.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone dehors")
	TObjectPtr<UComposantDepot> Depot;

	/** Message montre quand une preuve ne peut pas sortir seule (corps, parties : T009). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors|Textes")
	FText TexteRefusHousse;

	/** T009 : message montre quand on jette une housse OUVERTE dans la zone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors|Textes")
	FText TexteHousseOuverte;

	/** T009 (D030) : message montre quand on jette une housse VIDE et fermee dans la zone (refusee : elle est unique). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors|Textes")
	FText TexteHousseVide;

	/** Debug : montre le contour de la boite en jeu (cache par defaut, visible dans l'editeur). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors|Debug")
	bool bDebugAfficherEnJeu = false;

	/**
	 * Applique les regles d'evacuation a Acteur, SANS verifier qu'il est dans la
	 * boite (c'est le role de l'evenement de chevauchement ; la commande
	 * Nettoyeur.TestEvacuer s'en sert pour tester les regles). Renvoie vrai si
	 * l'acteur a ete evacue (et a disparu). Faux : objet sans preuve, joueur,
	 * objet tenu ou attache, deja evacue, preuve non Active, type refuse (message),
	 * ou phase de mission Ronde / Resultat.
	 */
	UFUNCTION(BlueprintCallable, Category = "Zone dehors")
	bool EvacuerSiPossible(AActor* Acteur);

	/** T016 : vrai si l'acteur touche la boite, ou si son centre est dedans (tache sans collision). */
	UFUNCTION(BlueprintPure, Category = "Zone dehors")
	bool ContientActeur(const AActor* Acteur) const;

	/** T015 : vrai si Point (monde) est dans la boite, rotation et echelle comprises. */
	UFUNCTION(BlueprintPure, Category = "Zone dehors")
	bool Contient(const FVector& Point) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Abonnee a Depot->OnObjetDepose : un objet a ete jete, pose ou relache dans la boite. */
	UFUNCTION()
	void GererDepot(AActor* Objet);

	/** T015 : preuves nettoyables encore actives collees a Acteur (empreintes de main). */
	static TArray<UEvidenceComponent*> GetPreuvesCollees(const AActor* Acteur);

	/** T009, T016 : contenant ferme -> son contenu est evacue et il disparait ; ouvert ou vide -> refus. */
	bool EvacuerContenant(UComposantContenant* Contenant);

	/** T016 : un objet refuse tombe sur place, dans la zone, au lieu de la traverser. */
	static void RetenirDansZone(AActor* Acteur);

	/**
	 * Vrai si l'acteur peut concerner la zone : pas un pion, et un outil, un contenant
	 * portable (T009, T016) ou une preuve TRANSPORTABLE (profil Grab ou Pull : une tache au sol
	 * creee dans la zone n'est pas evacuee, remarque 3 de la QA T008).
	 */
	bool EstCandidat(const AActor* Acteur) const;

	/** Vrai hors des phases Ronde et Resultat (pas de mission : vrai, pour les niveaux de test). */
	bool EvacuationPermise() const;

	/** Le pion du joueur (nullptr s'il n'y en a pas). */
	APawn* GetJoueur() const;

	/** Refus (type non evacuable seul) : log et message au joueur ; l'objet reste la. */
	void Refuser(const AActor* Acteur, const UEvidenceComponent* Preuve) const;
};
