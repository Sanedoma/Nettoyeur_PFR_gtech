#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Housse.generated.h"

class UBoxComponent;
class UComposantContenant;
class UComposantDepot;
class UComposantSaignement;
class UInteractionComponent;
class UInteractionProfileComponent;
class UStaticMeshComponent;
struct FHitResult;

/**
 * La housse mortuaire (T009, D029) : UNE seule, posee au spawn.
 *
 * - Objet physique PORTE avec Grab (clic droit maintenu, D019, D037) ; E l'ouvre et la ferme (profil
 *   Utiliser). Pas de Pull ni de Launch : on ne la traine pas, on ne la lance pas.
 * - Intangible pour le joueur (canal Pawn ignore, D037, comme les outils) : il ne peut
 *   plus la cogner. Elle bloque toujours le decor et les objets ; visee et police
 *   (canal Visibility) inchangees.
 * - Ouverte : un corps (non cloue) ou une partie DEPOSE dans ZoneDepot (relache,
 *   lance, ou recouvert par la housse) y est RANGE : cache, sans physique ni
 *   collision, attache a la housse ; sa preuve passe a l'emplacement Contenant et
 *   il ne saigne plus. La detection est celle de la zone Dehors (UComposantDepot).
 * - Fermee : n'accepte plus rien. Plus son contenu est lourd, plus le joueur qui la
 *   porte ralentit (GetFacteurVitesse, D037, applique par la ceinture a sa vitesse de marche).
 * - Dans la maison, son contenu reste vu par la police (pas de cachette au MVP).
 * - Fermee et jetee dans la zone Dehors : tout son contenu est evacue (HorsZone),
 *   puis elle disparait (AZoneDehors::EvacuerHousse). Ouverte : refusee.
 * - T013 : portee OUVERTE et non vide, elle fuit (composant Fuite : du sang tombe au
 *   fil du chemin) et une secousse (choc contre le decor, ou regard tourne brusquement)
 *   fait sortir un element a cote d'elle. Fermee ou vide : rien.
 * - T013 : ouverte, elle laisse passer un corps qui entre dans ZoneDepot (elle ne le
 *   bloque plus) : on le tire dessus sans la pousser, on le lache, il est range.
 * - On peut la rouvrir dans la maison : le contenu reste dedans (MVP).
 * - T016 : le rangement, la sortie, l'evacuation et le poids sont dans UComposantContenant,
 *   partage avec le sac poubelle et l'armoire. Restent ici : fuite, secousses, passage du corps.
 * La housse elle-meme n'est PAS une preuve (pas de UEvidenceComponent).
 */
UCLASS()
class NETTOYEUR_API AHousse : public AActor
{
	GENERATED_BODY()

public:
	AHousse();

	/** Corps physique (racine) : boite invisible de 190 x 70 x 16 cm. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UBoxComponent> CorpsPhysique;

	/** Apparence de la housse (cube du moteur aplati, sans collision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UStaticMeshComponent> MeshHousse;

	/** Fermeture eclair : bande visible seulement quand la housse est fermee. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UStaticMeshComponent> MeshFermeture;

	/** Volume de depot (Trigger), un peu plus grand que la housse, au-dessus d'elle. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UBoxComponent> ZoneDepot;

	/** Detection des objets deposes dans ZoneDepot (meme mecanique que la zone Dehors). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UComposantDepot> Depot;

	/**
	 * T016 : regles communes aux contenants. Ouverte au depart, poids, delai et textes se
	 * reglent sur la housse (ci-dessous) : ils y sont recopies au debut de la partie.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UComposantContenant> Contenant;

	/** Interactions : Grab et Utiliser (ajoutees par le constructeur, D037). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/**
	 * T013 : sang qui coule de la housse portee ouverte et non vide (meme composant que le
	 * corps ; distance entre taches et plafond se reglent ici). Type Preuve Sang vide =
	 * celui du premier element range qui en a un.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UComposantSaignement> Fuite;

	/** Ouverte au debut de la partie ? */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse")
	bool bOuverteAuDepart = false;

	/**
	 * Masse physique de la housse (kg), imposee au debut de la partie. Le contenu ne s'y
	 * ajoute pas (D037) : il ne compte que pour la vitesse du joueur (GetFacteurVitesse).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse",
		meta = (ClampMin = "0.5", UIMax = "30.0", Units = "kg"))
	float MasseKg = 5.0f;

	/**
	 * D037 : masse du contenu (kg) a partir de laquelle le ralentissement est maximal
	 * (FacteurVitesseChargee). Moins lourd : ralentissement proportionnel.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Poids",
		meta = (ClampMin = "1.0", UIMax = "300.0", Units = "kg"))
	float MasseContenuReference = 100.0f;

	/**
	 * D037 : vitesse de marche multipliee par ce facteur quand le contenu atteint
	 * MasseContenuReference (0,4 = 40 % de la vitesse). Housse vide : 1 (aucun effet).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Poids",
		meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float FacteurVitesseChargee = 0.4f;

	/**
	 * T013 : vitesse d'approche (cm/s, perpendiculaire a l'obstacle) a partir de laquelle
	 * toucher le decor est une secousse. Repere : marcher de face dans un mur avec un corps
	 * de 70 kg dans la housse = environ 350 ; longer un mur = presque 0.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Secousse",
		meta = (ClampMin = "50.0", UIMax = "1000.0", Units = "cm/s"))
	float VitesseChocSecousse = 250.0f;

	/**
	 * T013 : vitesse a laquelle le joueur doit tourner le regard (degres par seconde,
	 * mesuree sur 0,1 s) pour que la housse balance brusquement. Marcher, demarrer,
	 * s'arreter ou tourner la housse a la molette ne comptent pas.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Secousse",
		meta = (ClampMin = "90.0", UIMax = "1500.0"))
	float VitesseBalancementSecousse = 450.0f;

	/** T013 : delai minimal entre deux elements qui sortent (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Secousse",
		meta = (ClampMin = "0.2", UIMax = "10.0", Units = "s"))
	float DelaiEntreSorties = 2.0f;

	/**
	 * T013 : delai (s) apres la saisie pendant lequel aucune secousse ne compte. Le ressort
	 * du Physics Handle amene la housse devant le joueur a plus de 2000 cm/s : toucher un
	 * mur ou un meuble a ce moment n'est pas une maladresse du joueur.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Secousse",
		meta = (ClampMin = "0.0", UIMax = "3.0", Units = "s"))
	float DelaiApresSaisie = 0.5f;

	/** T013 : pendant ce delai (s), un element qui vient de sortir n'est pas range a nouveau. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Secousse",
		meta = (ClampMin = "0.0", UIMax = "10.0", Units = "s"))
	float DelaiAvantRerangement = 1.5f;

	/** Ligne du prompt quand elle est fermee. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Textes")
	FText TexteOuvrir;

	/** Ligne du prompt quand elle est ouverte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Housse|Textes")
	FText TexteFermer;

	/** Touche E : ouvre si fermee, ferme si ouverte. Sans effet hors Nettoyage / niveau de test. */
	UFUNCTION(BlueprintCallable, Category = "Housse")
	void Utiliser(AActor* Utilisateur);

	UFUNCTION(BlueprintCallable, Category = "Housse")
	void Ouvrir();

	UFUNCTION(BlueprintCallable, Category = "Housse")
	void Fermer();

	UFUNCTION(BlueprintPure, Category = "Housse")
	bool EstOuverte() const;

	UFUNCTION(BlueprintPure, Category = "Housse")
	bool EstVide() const;

	/** Objets ranges (corps, parties), dans l'ordre de rangement. */
	UFUNCTION(BlueprintPure, Category = "Housse")
	TArray<AActor*> GetContenu() const;

	/** « E : Ouvrir la housse » ou « E : Fermer la housse » (lu par le prompt). */
	UFUNCTION(BlueprintPure, Category = "Housse")
	FText GetTextePrompt() const;

	/** D037 : masse totale du contenu (kg) : somme des MasseKg des corps et parties ranges. */
	UFUNCTION(BlueprintPure, Category = "Housse|Poids")
	float GetMasseContenu() const;

	/**
	 * D037 : facteur de vitesse du joueur qui porte la housse (lu par UInventaireComponent),
	 * ouverte ou fermee : 1 vide, puis de 1 a FacteurVitesseChargee selon
	 * GetMasseContenu() / MasseContenuReference (plafonne a 1).
	 */
	UFUNCTION(BlueprintPure, Category = "Housse|Poids")
	float GetFacteurVitesse() const;

	/**
	 * Applique les regles de rangement a Objet, SANS verifier qu'il est dans ZoneDepot
	 * (commande Nettoyeur.TestRanger). Vrai si range. Faux : housse fermee, objet
	 * ni corps ni partie, corps cloue, deja range, porte par le joueur, mission finie.
	 */
	UFUNCTION(BlueprintCallable, Category = "Housse")
	bool RangerSiPossible(AActor* Objet);

	/**
	 * Appelee par la zone Dehors quand la housse fermee sort : chaque preuve Active
	 * du contenu passe HorsZone. Renvoie le nombre de preuves evacuees.
	 */
	int32 EvacuerContenu();

	/** Ecrit l'etat de la housse dans l'Output Log (commande Nettoyeur.Housse). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Housse|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** T013 : allume seulement pendant un port maladroit (portee, ouverte, non vide). */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** T013 : vrai si elle est portee, ouverte et non vide (elle fuit, les secousses comptent). */
	bool bPortMaladroit = false;

	/** Vitesse de la housse relevee avant le dernier pas de physique : vitesse d'arrivee d'un choc. */
	FVector VitesseAvantPhysique = FVector::ZeroVector;

	/** Direction du regard du joueur au debut de la mesure du balancement, et sa duree (s). */
	FVector DernierRegard = FVector::ForwardVector;
	float TempsMesureBalancement = 0.0f;

	/** Heure de jeu avant laquelle aucun element ne peut sortir. */
	double HeureProchaineSortie = 0.0;

	/** Une sortie est deja demandee pour le prochain passage des minuteries. */
	bool bSortieDemandee = false;

	/** Un recalcul de MettreAJourPassageCorps est deja demande. */
	bool bPassageDemande = false;

	/** Composant du joueur dont on ecoute OnHoldChanged. */
	TWeakObjectPtr<UInteractionComponent> InteractionJoueur;

	/** Passage des minuteries apres BeginPlay : abonnement au joueur (il existe alors). */
	void Demarrer();

	/** Abonnee a OnHoldChanged du joueur (il saisit ou lache un objet, peut-etre la housse). */
	UFUNCTION()
	void GererTenue(bool bTientObjet);

	/** Recalcule bPortMaladroit ; allume ou eteint la fuite et le Tick. */
	void MettreAJourPort();

	/** Abonnee a CorpsPhysique->OnComponentHit : choc contre le decor ? */
	UFUNCTION()
	void GererChoc(UPrimitiveComponent* Composant, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
		FVector ImpulsionNormale, const FHitResult& Impact);

	/** Une secousse a eu lieu : un element sortira au prochain passage des minuteries, si le delai le permet. */
	void SignalerSecousse(const TCHAR* Cause, float Mesure);

	/** Sort le dernier element range pour lequel il y a de la place a cote de la housse. */
	void SortirElement();

	/** Abonnees a ZoneDepot : un corps entre dans la zone ou en sort. */
	UFUNCTION()
	void GererEntreeZone(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
		int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage);

	UFUNCTION()
	void GererSortieZone(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
		int32 IndexCorps);

	/** Demande MettreAJourPassageCorps pour le prochain passage des minuteries. */
	void DemanderMiseAJourPassage();

	/** N4 : housse ouverte et corps dans ZoneDepot -> elle ne bloque plus les objets physiques. */
	void MettreAJourPassageCorps();

	/** Recopie les reglages de la housse dans Contenant (avant le BeginPlay de celui-ci). */
	void ConfigurerContenant();

	/** Abonnee a Contenant->OnContenantChange : ouverture, fermeture, rangement, sortie. */
	UFUNCTION()
	void GererChangementContenant();

	/** Fermeture eclair visible si fermee. */
	void MettreAJourApparence();
};
