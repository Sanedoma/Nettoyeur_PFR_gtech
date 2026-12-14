#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Housse.generated.h"

class UBoxComponent;
class UComposantDepot;
class UInteractionProfileComponent;
class UStaticMeshComponent;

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
 * - On peut la rouvrir dans la maison : le contenu reste dedans (MVP).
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

	/** Interactions : Grab et Utiliser (ajoutees par le constructeur, D037). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Housse")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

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
	bool EstOuverte() const { return bOuverte; }

	UFUNCTION(BlueprintPure, Category = "Housse")
	bool EstVide() const;

	/** Objets ranges (corps, parties), dans l'ordre de rangement. */
	UFUNCTION(BlueprintPure, Category = "Housse")
	TArray<AActor*> GetContenu() const;

	/** « E : Ouvrir la housse » ou « E : Fermer la housse » (lu par le prompt). */
	UFUNCTION(BlueprintPure, Category = "Housse")
	FText GetTextePrompt() const { return bOuverte ? TexteFermer : TexteOuvrir; }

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

private:
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Housse")
	bool bOuverte = false;

	/** Objets ranges. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Housse")
	TArray<TObjectPtr<AActor>> Contenu;

	/** Abonnee a Depot->OnObjetDepose. */
	UFUNCTION()
	void GererDepot(AActor* Objet);

	/** Fermeture eclair visible si fermee. */
	void MettreAJourApparence();
};
