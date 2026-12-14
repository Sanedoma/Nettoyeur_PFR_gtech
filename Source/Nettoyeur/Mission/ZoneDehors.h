#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "ZoneDehors.generated.h"

class APawn;
class UBoxComponent;
class UEvidenceComponent;
class UPrimitiveComponent;

/**
 * Zone « Dehors » (T008, D027) : une boite placee derriere une porte ou une
 * fenetre ouverte sur l'exterieur. Une preuve qu'on peut porter, jetee ou posee
 * dedans, est EVACUEE : elle ne compte plus dans le score, la police ne la voit
 * pas, sa gravite reste dans le total (D014), et l'acteur disparait (cache).
 *
 * Quand ? Les quatre conditions a la fois :
 *   1. l'acteur porte un UEvidenceComponent et se trouve dans la boite ;
 *   2. il n'est ni tenu (Grab / Pull) ni attache au joueur (UMissionSubsystem::EstPorteParJoueur) ;
 *   3. sa preuve est Active ;
 *   4. son type l'autorise (UEvidenceTypeDataAsset::bEvacuableSeul), sinon refus + message.
 * Verifie a l'ENTREE dans la boite (evenement de chevauchement, examine a l'image
 * suivante) et, pour un objet
 * entre en etant tenu, quand on le RELACHE ou le LANCE dedans (minuterie courte,
 * active seulement tant qu'un objet tenu est dans la boite).
 *
 * Outils (AOutil) : un outil jete dehors disparait et sort de la ceinture, qu'il
 * soit souille (preuve evacuee) ou propre (pas une preuve, rien n'est compte).
 * Le joueur et les objets sans preuve ne sont jamais touches.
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

	/** Message montre quand une preuve ne peut pas sortir seule (corps, parties : T009). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors|Textes")
	FText TexteRefusHousse;

	/**
	 * Delai entre deux verifications d'un objet TENU dans la boite (s) : c'est le
	 * temps maximal entre le relachement (ou le lancer) dans la boite et l'evacuation.
	 * La minuterie ne tourne que tant qu'un objet tenu est dans la boite.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone dehors",
		meta = (ClampMin = "0.05", ClampMax = "2.0", Units = "s"))
	float IntervalleVerification = 0.2f;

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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/**
	 * Objets entres dans la boite pendant cette image, examines a l'image suivante
	 * (voir GererEntree). Pointeurs faibles : la zone ne garde personne en vie.
	 */
	TArray<TWeakObjectPtr<AActor>> EntreesAExaminer;

	/**
	 * Objets entres dans la boite pendant qu'on les tenait : on attend qu'ils soient
	 * relaches. Pointeurs faibles : la zone ne garde personne en vie.
	 */
	TArray<TWeakObjectPtr<AActor>> ObjetsTenus;

	/** Minuterie qui surveille ObjetsTenus (active seulement si la liste n'est pas vide). */
	FTimerHandle MinuterieObjetsTenus;

	/** Abonnee a Boite->OnComponentBeginOverlap : quelque chose entre dans la boite. */
	UFUNCTION()
	void GererEntree(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
		int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage);

	/** Image suivant une entree : examine chaque objet de EntreesAExaminer. */
	void ExaminerEntrees();

	/** Une image apres le debut de partie : traite ce qui etait deja dans la boite. */
	void ExaminerObjetsDejaPresents();

	/** Entree d'un objet : mis en attente s'il est tenu, sinon EvacuerSiPossible. */
	void ExaminerObjet(AActor* Acteur);

	/** Minuterie : un objet tenu est-il sorti de la boite, ou a-t-il ete relache dedans ? */
	void VerifierObjetsTenus();

	/** Vrai si l'acteur peut concerner la zone : pas un pion, et une preuve ou un outil. */
	bool EstCandidat(const AActor* Acteur) const;

	/** Vrai hors des phases Ronde et Resultat (pas de mission : vrai, pour les niveaux de test). */
	bool EvacuationPermise() const;

	/** Le pion du joueur (nullptr s'il n'y en a pas). */
	APawn* GetJoueur() const;

	/** Coupe physique et collision et cache l'acteur ; il reste en memoire (la preuve reste comptee). */
	void FaireDisparaitre(AActor* Acteur) const;

	/** Refus (type non evacuable seul) : log et message au joueur ; l'objet reste la. */
	void Refuser(const AActor* Acteur, const UEvidenceComponent* Preuve) const;
};
