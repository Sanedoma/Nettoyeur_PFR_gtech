#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EvidenceTypes.h"
#include "EvidenceSubsystem.generated.h"

class AActor;
class UEvidenceComponent;
class UEvidenceTypeDataAsset;

/** Categorie de log des preuves et du score (filtre « LogPreuves » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogPreuves, Log, All);

/** Diffuse quand le score de detection change (nouvelle valeur, 0..100). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnScoreDetectionChanged, float, NouveauScore);

/** Diffuse une fois par preuve, quand elle devient decouverte (tableau du van, T008). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPreuveDecouverte, UEvidenceComponent*, Preuve);

/**
 * Registre des preuves de la mission et calcul du score de detection
 * (GDD §5.5, §10.2, §10.5). Un exemplaire par monde de jeu, cree et detruit
 * par le moteur. Source unique du score : l'interface et l'inspection le lisent,
 * elles ne le recalculent pas.
 */
UCLASS()
class NETTOYEUR_API UEvidenceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Diffuse a chaque changement du score. */
	UPROPERTY(BlueprintAssignable, Category = "Preuves")
	FOnScoreDetectionChanged OnScoreChanged;

	/**
	 * Diffuse quand une preuve enregistree passe decouverte (MarquerDecouverte),
	 * une seule fois par preuve. Evite de s'abonner a chaque preuve une par une.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Preuves")
	FOnPreuveDecouverte OnPreuveDecouverte;

	/** Score de detection en %, toujours entre 0 et 100 (0 sans preuve). */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetScoreDetection() const { return ScoreDetection; }

	/**
	 * T013 (D043) : suspicion de la police, en POINTS (pas un pourcentage) :
	 * Somme(gravite x intensite AU MOMENT OU LA POLICE L'A VUE), preuves vues seulement.
	 * Aucune division : une preuve non vue ne compte ni pour ni contre le joueur.
	 * Calcule a la demande (lu une fois, a la fin de la mission). 0 si rien n'est vu.
	 */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetSuspicion() const;

	/** Denominateur du score de detection : gravites des preuves enregistrees (sauf Invalides) + gravite retiree. */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetTotalMaximal() const;

	/** Preuves enregistrees encore valides, dans l'ordre d'enregistrement. */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	TArray<UEvidenceComponent*> GetPreuves() const;

	/** Preuves deja reperees par le joueur (bDecouverte), dans l'ordre d'enregistrement. */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	TArray<UEvidenceComponent*> GetPreuvesDecouvertes() const;

	/** Traces laissees par le joueur (bCreeParJoueur), dans l'ordre d'enregistrement. */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	TArray<UEvidenceComponent*> GetPreuvesCreeesParJoueur() const;

	/** Preuves qui se trouvent a cet emplacement (scene, contenant, van...). */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	TArray<UEvidenceComponent*> GetPreuvesParEmplacement(EEvidenceEmplacement EmplacementCherche) const;

	/**
	 * Fait apparaitre une nouvelle preuve en jeu (traces, debris, trainees : T010, T011).
	 * Fait apparaitre Type->ClasseAApparaitre a Transform, lui ajoute un
	 * UEvidenceComponent si elle n'en a pas, applique le type, regle l'origine,
	 * attache l'acteur a Support s'il est fourni. La preuve s'enregistre
	 * d'elle-meme (BeginPlay). Renvoie son composant, ou nullptr (avec un
	 * Warning dans LogPreuves) si le type est absent ou n'a pas de classe.
	 * Intensite (T015) : intensite de depart, 0..1 (une trace de pas est de plus en plus pale).
	 */
	UFUNCTION(BlueprintCallable, Category = "Preuves")
	UEvidenceComponent* CreerPreuve(UEvidenceTypeDataAsset* Type, const FTransform& Transform,
		AActor* Support = nullptr, bool bCreeParJoueur = true, float Intensite = 1.0f);

	/** Affiche (ou retire) le score et la liste des preuves en haut de l'ecran. */
	UFUNCTION(BlueprintCallable, Category = "Preuves|Debug")
	void DefinirAffichageDebug(bool bAfficher);

	UFUNCTION(BlueprintPure, Category = "Preuves|Debug")
	bool EstAffichageDebugActif() const { return bAfficherDebug; }

	// BlueprintPure = false : une fonction const serait sinon un noeud pur (sans broche d'execution).
	/** Ecrit le score et la liste des preuves dans l'Output Log (commande Nettoyeur.Score). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Preuves|Debug")
	void LoguerEtat() const;

	/**
	 * Ecrit la ligne du score, puis chaque preuve de Liste avec TOUS ses champs,
	 * dans l'Output Log (commande Nettoyeur.ListePreuves). Titre = filtre utilise.
	 */
	void LoguerListeComplete(const TArray<UEvidenceComponent*>& Liste, const FString& Titre) const;

	/** Appele par UEvidenceComponent::BeginPlay. */
	void EnregistrerPreuve(UEvidenceComponent* Preuve);

	/**
	 * Appele par UEvidenceComponent::EndPlay. bPreuveDetruite = vraie destruction
	 * en cours de partie : la gravite de la preuve reste alors dans le total (D014).
	 */
	void DesenregistrerPreuve(UEvidenceComponent* Preuve, bool bPreuveDetruite = false);

	/** Gravite des preuves detruites, gardee dans le total du score (D014). */
	UFUNCTION(BlueprintPure, Category = "Preuves")
	float GetGraviteRetiree() const { return GraviteRetiree; }

	/** Appele par UEvidenceComponent apres un changement d'intensite ou d'etat. */
	void NotifierChangementPreuve(UEvidenceComponent* Preuve);

	/** Appele par UEvidenceComponent::MarquerDecouverte ; diffuse OnPreuveDecouverte. */
	void NotifierPreuveDecouverte(UEvidenceComponent* Preuve);

protected:
	/** Seulement en jeu (Game) et en Play In Editor (PIE), pas dans le monde de l'editeur. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/**
	 * Registre. Pointeurs faibles : le registre ne garde pas une preuve en vie,
	 * et un composant detruit sans EndPlay devient simplement invalide.
	 */
	TArray<TWeakObjectPtr<UEvidenceComponent>> Preuves;

	/** Dernier score calcule (0..100). */
	float ScoreDetection = 0.0f;

	/**
	 * D014 : somme des gravites (GetContributionMaximale) des preuves detruites
	 * pendant la partie. Elles ont quitte le registre mais restent au denominateur ;
	 * elles comptent 0 au numerateur (plus rien de visible).
	 */
	float GraviteRetiree = 0.0f;

	/** Nombre de preuves detruites pendant la partie (pour le debug). */
	int32 NombrePreuvesDetruites = 0;

	/** Dernier total maximal (denominateur du score), garde pour le debug. */
	float TotalMaximal = 0.0f;

	/** Vrai = score et preuves affiches a l'ecran (commande Nettoyeur.AfficherScore). */
	bool bAfficherDebug = false;

	/** Recalcule le score, le diffuse s'il a change, met a jour l'affichage. */
	void RecalculerScore();

	/** Ecrit (ou efface) le message de debug a l'ecran. */
	void MettreAJourAffichage() const;

	/** Premiere ligne du debug : score, nombre de preuves, total, gravite retiree. */
	FString DecrireScore(int32 NombrePreuves) const;

	/** Cle du message a l'ecran : un meme message est remplace, pas empile. */
	uint64 GetCleAffichage() const;
};
