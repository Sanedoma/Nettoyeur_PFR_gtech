#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EvidenceTypes.h"
#include "EvidenceComponent.generated.h"

class UEvidenceComponent;
class UEvidenceSubsystem;
class UEvidenceTypeDataAsset;

/**
 * Diffuse a chaque changement d'intensite, d'etat, de type, de decouverte ou
 * d'emplacement (APreuveNettoyable y abonne son apparence, le widget son prompt).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEvidenceChanged, UEvidenceComponent*, Preuve);

/**
 * Donnees d'une preuve, attachees a l'acteur qui la porte (GDD §5.1, §10.2).
 * Etat seulement : l'apparence (materiau, masquage) reste dans l'acteur
 * (GDD §5.2). S'enregistre aupres de UEvidenceSubsystem au BeginPlay, s'en
 * retire a l'EndPlay, et le previent a chaque changement (pas de Tick).
 *
 * T005 : si TypePreuve est renseigne, Type, NomAffiche, Gravite et Visibilite
 * viennent du Data Asset (recopies au BeginPlay, avant l'enregistrement) ;
 * sinon le composant garde ses valeurs propres, comme en T003/T004.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UEvidenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEvidenceComponent();

	/**
	 * Type de preuve (Data Asset). Renseigne : Type, NomAffiche, Gravite et
	 * Visibilite viennent de lui (grises dans les Details). Vide : le composant
	 * garde ses valeurs propres. En jeu, se change par DefinirTypePreuve.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve")
	TObjectPtr<UEvidenceTypeDataAsset> TypePreuve;

	/**
	 * Avec un TypePreuve : vrai = cette preuve garde la Gravite reglee ici au
	 * lieu de GraviteParDefaut du type (ex. une flaque plus grave que les autres).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (EditCondition = "TypePreuve != nullptr"))
	bool bSurchargerGravite = false;

	/** Famille de la preuve (recopiee du type s'il y en a un). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (EditCondition = "TypePreuve == nullptr"))
	EEvidenceType Type = EEvidenceType::Sang;

	/** Nom montre au joueur (recopie du type s'il y en a un et que son nom n'est pas vide). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (EditCondition = "TypePreuve == nullptr"))
	FText NomAffiche;

	/**
	 * Importance de la preuve dans le score (GDD §5.4 : sang 2, corps 4...).
	 * Valeur lue par le score. Avec un type : GraviteParDefaut du type, sauf si
	 * bSurchargerGravite.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (ClampMin = "0.0", UIMax = "10.0", EditCondition = "TypePreuve == nullptr || bSurchargerGravite"))
	float Gravite = 1.0f;

	/** Ce qu'il faut pour voir la preuve (recopiee du type s'il y en a un). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (EditCondition = "TypePreuve == nullptr"))
	EEvidenceVisibilite Visibilite = EEvidenceVisibilite::Directe;

	/**
	 * Quantite restante : 1 = intacte, 0 = effacee.
	 * Valeur de depart reglable ; en jeu, modifiee seulement par
	 * ReduireIntensite / DefinirIntensite (qui previennent le registre).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Intensite = 1.0f;

	/** Etat de depart reglable ; en jeu, modifie seulement par DefinirEtat / ReduireIntensite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve")
	EEvidenceState Etat = EEvidenceState::Active;

	/**
	 * Origine : vrai = trace laissee par le joueur (GDD §5.6, §9.4), faux = trace
	 * du crime. Mise a vrai par UEvidenceSubsystem::CreerPreuve.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve|Suivi")
	bool bCreeParJoueur = false;

	/**
	 * Vrai = le joueur a repere cette preuve (tableau du van, T008).
	 * Valeur de depart reglable ; en jeu, passe a vrai seulement par MarquerDecouverte.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve|Suivi")
	bool bDecouverte = false;

	/** Ou se trouve la preuve. Valeur de depart reglable ; en jeu, DefinirEmplacement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preuve|Suivi")
	EEvidenceEmplacement Emplacement = EEvidenceEmplacement::Scene;

	/**
	 * T007 (D025) : vrai = la police a vu cette preuve pendant sa ronde. Distinct
	 * de bDecouverte (repere par le JOUEUR). Seule la suspicion (D043) le
	 * lit. Pas reglable : en jeu, passe a vrai seulement par MarquerVueParPolice.
	 */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Preuve|Suivi")
	bool bVueParPolice = false;

	/** Intensite de la preuve au moment ou la police l'a vue (0 tant qu'elle n'est pas vue). */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Preuve|Suivi")
	float IntensiteVueParPolice = 0.0f;

	/**
	 * T014 : vrai = la preuve est en ce moment dans le faisceau de la lampe UV du joueur.
	 * Passager, ecrit seulement par DefinirSousLampeUV ; sert a l'apparence, a aucun score.
	 */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Preuve|Suivi")
	bool bSousLampeUV = false;

	/**
	 * Profondeur (cm) sous une surface a laquelle une preuve UV reste trouvable par une
	 * lampe (joueur ou police) : une empreinte posee a plat est souvent un peu enfoncee.
	 */
	static constexpr float ToleranceSurfaceUV = 2.0f;

	/** Diffuse apres chaque changement d'intensite ou d'etat. */
	UPROPERTY(BlueprintAssignable, Category = "Preuve")
	FOnEvidenceChanged OnEvidenceChanged;

	/**
	 * Action de nettoyage : retire Quantite a l'intensite (bornee a 0).
	 * Sans effet si la preuve n'est pas Active ou si Quantite <= 0.
	 * A 0, la preuve passe Neutralisee (nettoyage complet, GDD §5.2).
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void ReduireIntensite(float Quantite);

	/**
	 * Reglage direct de l'intensite (bornee 0..1), sans changer l'etat.
	 * Sert aux tests et a l'initialisation ; le nettoyage passe par ReduireIntensite.
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void DefinirIntensite(float NouvelleIntensite);

	/** Change l'etat (ex. Masquee quand on cache l'objet). */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void DefinirEtat(EEvidenceState NouvelEtat);

	/**
	 * Change le type de la preuve et recopie tout de suite ses valeurs (voir
	 * TypePreuve). nullptr = plus de type : les valeurs actuelles sont gardees.
	 * Utilisable avant le BeginPlay (CreerPreuve) comme apres (registre prevenu).
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve")
	void DefinirTypePreuve(UEvidenceTypeDataAsset* NouveauType);

	/**
	 * Le joueur a repere la preuve : bDecouverte = vrai, puis OnEvidenceChanged
	 * et OnPreuveDecouverte du registre. Sans effet si elle l'est deja
	 * (une seule diffusion par preuve).
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve|Suivi")
	void MarquerDecouverte();

	/**
	 * T014 : vrai = preuve « UV seulement » que le joueur n'a pas encore decouverte.
	 * Elle doit alors etre invisible et impossible a viser.
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|UV")
	bool EstNonRevelee() const { return Visibilite == EEvidenceVisibilite::UVSeulement && !bDecouverte; }

	/**
	 * T014 : vrai si la lampe UV peut faire apparaitre cette preuve : « UV seulement »,
	 * Active, pas evacuee, et son acteur n'est pas cache (range dans une housse).
	 * Vrai aussi pour une preuve deja decouverte : elle brille de nouveau sous la lampe.
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|UV")
	bool PeutEtreReveleeParUV() const;

	/** T014 : la preuve entre dans le faisceau de la lampe ou en sort. Diffuse OnEvidenceChanged si cela change. */
	UFUNCTION(BlueprintCallable, Category = "Preuve|UV")
	void DefinirSousLampeUV(bool bEclairee);

	/** Change l'emplacement (contenant, van...) ; diffuse OnEvidenceChanged s'il change. */
	UFUNCTION(BlueprintCallable, Category = "Preuve|Suivi")
	void DefinirEmplacement(EEvidenceEmplacement NouvelEmplacement);

	/**
	 * T008 (D027) : vrai = la preuve a ete evacuee dehors (emplacement HorsZone).
	 * Regle unique lue par le score, la ronde et le bilan : une preuve evacuee ne
	 * compte plus dans le score (numerateur), n'est pas vue par la police, mais
	 * garde sa gravite dans le total (comme une preuve detruite, D014).
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|Suivi")
	bool EstEvacuee() const { return Emplacement == EEvidenceEmplacement::HorsZone; }

	/**
	 * T008 : vrai si le type de la preuve autorise l'evacuation seule
	 * (UEvidenceTypeDataAsset::bEvacuableSeul). Sans type : vrai.
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|Suivi")
	bool PeutEtreEvacueeSeule() const;

	/**
	 * Gravite x Intensite si Active, sinon 0 (Neutralisee, Masquee v1, Invalide).
	 * T008 : 0 aussi si la preuve est evacuee (EstEvacuee).
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve")
	float GetContributionScore() const;

	/** Gravite comptee dans le total maximal : Gravite, sauf Invalide (0). */
	UFUNCTION(BlueprintPure, Category = "Preuve")
	float GetContributionMaximale() const;

	/**
	 * T007 : regle unique « la police peut-elle voir cette preuve ? » : Active,
	 * visibilite Directe (les preuves « UV seulement » et Invisibles lui echappent)
	 * et pas deja vue. T008 : et pas evacuee dehors. T016 : ni dissimulee dans un contenant ferme.
	 * Lue par la ronde simulee (T007) et par la vraie ronde (T010).
	 * T014 (D046) : bAvecLampeUV = le policier est a un arret et eclaire a l'UV ; les
	 * preuves « UV seulement » sont alors acceptees aussi, decouvertes par le joueur ou non.
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|Police")
	bool PeutEtreVueParPolice(bool bAvecLampeUV = false) const;

	/**
	 * La police voit la preuve : bVueParPolice = vrai et l'intensite du moment est
	 * gardee pour la suspicion (D043). Sans effet (renvoie faux) si PeutEtreVueParPolice
	 * est faux. Diffuse OnEvidenceChanged.
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuve|Police")
	bool MarquerVueParPolice(bool bAvecLampeUV = false);

	/**
	 * T010 : l'acteur qu'il faut REGARDER pour voir cette preuve. En general son
	 * proprietaire ; s'il est cache et attache a un autre acteur (corps range dans la
	 * housse), on remonte jusqu'au premier parent visible : la housse (D029 : la housse
	 * pleine dans la maison est vue). nullptr si rien de visible (pas de proprietaire,
	 * ou cache sans parent visible).
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|Police")
	AActor* GetActeurVisible() const;

	/**
	 * T016 (D048) : vrai = rangee dans un contenant ferme qui cache son contenu (sac,
	 * armoire). Faux dans la housse (D029), dans un contenant ouvert, et pour une empreinte
	 * laissee SUR le contenant (elle y est attachee, mais son emplacement reste Scene).
	 */
	UFUNCTION(BlueprintPure, Category = "Preuve|Police")
	bool EstDissimulee() const;

	/** Gravite x IntensiteVueParPolice si la police l'a vue, sinon 0 (points de suspicion, D043). */
	UFUNCTION(BlueprintPure, Category = "Preuve|Police")
	float GetContributionVueParPolice() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	/** Dans l'editeur : choisir un type (ou la surcharge) montre tout de suite ses valeurs. */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	/** Previent les abonnes et le registre du monde. */
	void NotifierChangement();

	/** Recopie famille, nom, gravite (sauf surcharge) et visibilite du type, sans rien diffuser. */
	void AppliquerTypePreuve();

	/** Registre des preuves du monde (nullptr hors jeu, ex. dans l'editeur). */
	UEvidenceSubsystem* GetRegistre() const;
};
