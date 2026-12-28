#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ComposantContenant.generated.h"

class APawn;
class UComposantDepot;
class UInteractionComponent;
class UPrimitiveComponent;

/** Journal des contenants (housse, sac poubelle, armoire). Filtre : LogContenant. */
DECLARE_LOG_CATEGORY_EXTERN(LogContenant, Log, All);

/** Le contenant vient de s'ouvrir ou de se fermer, ou son contenu a change. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnContenantChange);

/** De quel cote un objet ressort. */
UENUM(BlueprintType)
enum class ESortieContenant : uint8
{
	/** Un des quatre cotes (housse, sac). */
	Autour UMETA(DisplayName = "Autour"),
	/** Seulement devant, axe X du contenant (armoire, dos au mur). */
	Devant UMETA(DisplayName = "Devant")
};

/** Un objet range, et sa masse relevee AVANT de couper sa physique. */
USTRUCT(BlueprintType)
struct FElementContenu
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Contenant")
	TObjectPtr<AActor> Objet;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Contenant")
	float Masse = 0.0f;
};

/**
 * T016 (D048) : tout ce que la housse, le sac poubelle et l'armoire ont en commun.
 *
 * - ouvert / ferme (touche E), liste du contenu, limites (masse, nombre, taille) ;
 * - ranger un objet DEPOSE dans le volume de UComposantDepot : il est cache, sans
 *   physique, attache au contenant ; sa preuve et ses empreintes passent a Contenant ;
 * - le ressortir a une place libre (jamais dans un mur, dans le joueur, ni dehors) ;
 * - l'evacuer (zone Dehors), donner sa masse et le ralentissement du porteur ;
 * - dire si le contenu est cache a la police (DissimuleContenu).
 *
 * Ce qui est propre a un seul contenant reste dans sa classe : fuite, secousses et
 * passage du corps (AHousse), portes (AArmoire). Elles ecoutent OnContenantChange.
 *
 * Usage : dans le constructeur du proprietaire, creer le composant et appeler
 * DefinirSupport ; la rappeler au debut de son BeginPlay, avant Super::BeginPlay.
 */
UCLASS(ClassGroup = (Custom))
class NETTOYEUR_API UComposantContenant : public UActorComponent
{
	GENERATED_BODY()

public:
	UComposantContenant();

	/** Ouvert au debut de la partie ? */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant")
	bool bOuvertAuDepart = false;

	/** Accepte un corps entier (non cloue). Les parties du corps sont toujours acceptees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles")
	bool bAccepteCorps = false;

	/** Accepte les petits objets (profil Grab ou Pull) et les outils poses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles")
	bool bAccepteObjets = true;

	/** Vrai = ferme, son contenu n'est pas vu par la police. Faux pour la housse (D029). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles")
	bool bDissimuleSiFerme = true;

	/** Vrai = ouvert et vise, F ressort le dernier objet range. Faux pour la housse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles")
	bool bRepriseAvecF = true;

	/** Cotes ou un objet peut ressortir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles")
	ESortieContenant Sortie = ESortieContenant::Autour;

	/** Pendant ce delai (s), un objet qui vient de sortir n'est pas range a nouveau (T013). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Regles",
		meta = (ClampMin = "0.0", UIMax = "10.0", Units = "s"))
	float DelaiAvantRerangement = 1.5f;

	/** Masse totale maximale du contenu (kg). 0 = pas de limite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Limites",
		meta = (ClampMin = "0.0", UIMax = "200.0", Units = "kg"))
	float MasseMax = 0.0f;

	/** Nombre maximal d'objets. 0 = pas de limite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Limites",
		meta = (ClampMin = "0", UIMax = "20"))
	int32 NombreMax = 0;

	/** Plus grande dimension acceptee pour un objet (cm). 0 = pas de limite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Limites",
		meta = (ClampMin = "0.0", UIMax = "300.0", Units = "cm"))
	float TailleMax = 0.0f;

	/** Masse du contenu (kg) a partir de laquelle le porteur est ralenti au maximum (D037). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Poids",
		meta = (ClampMin = "1.0", UIMax = "300.0", Units = "kg"))
	float MasseReference = 100.0f;

	/** Vitesse de marche multipliee par ce facteur a MasseReference (0,4 = 40 %). Vide : 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Poids",
		meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float FacteurVitesseCharge = 0.4f;

	/** Ligne du prompt quand il est ferme (« E : Ouvrir le sac poubelle »). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteOuvrir;

	/** Ligne du prompt quand il est ouvert. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteFermer;

	/** Ligne du prompt de la touche F ; {0} = nom du dernier objet range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteReprendre;

	/** Message : plus de place (nombre ou masse totale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TextePlein;

	/** Message : objet plus grand que TailleMax, ou corps entier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteTropGrand;

	/** Message : objet qui depasse MasseMax a lui seul. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteTropLourd;

	/** Message : aucune place libre pour ressortir l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TextePasDePlace;

	/** Message de la zone Dehors : contenant ouvert. Vide = le texte de la zone (housse). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteOuvertDehors;

	/** Message de la zone Dehors : contenant vide. Vide = le texte de la zone (housse). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contenant|Textes")
	FText TexteVideDehors;

	/** Diffuse apres une ouverture, une fermeture, un rangement ou une sortie. */
	UPROPERTY(BlueprintAssignable, Category = "Contenant")
	FOnContenantChange OnContenantChange;

	/**
	 * Donne la forme a laquelle les objets ranges s'attachent (elle sert aussi a calculer
	 * ou ils ressortent) et la detection des depots.
	 */
	void DefinirSupport(UPrimitiveComponent* NouveauSupport, UComposantDepot* NouveauDepot);

	/** Touche E : ouvre si ferme, ferme si ouvert. Sans effet pendant la ronde et le resultat. */
	UFUNCTION(BlueprintCallable, Category = "Contenant")
	void Utiliser();

	UFUNCTION(BlueprintCallable, Category = "Contenant")
	void Ouvrir();

	/** Ferme ; si le contenant est dans une zone Dehors, elle l'examine de nouveau (R1, T009). */
	UFUNCTION(BlueprintCallable, Category = "Contenant")
	void Fermer();

	UFUNCTION(BlueprintPure, Category = "Contenant")
	bool EstOuvert() const { return bOuvert; }

	UFUNCTION(BlueprintPure, Category = "Contenant")
	bool EstVide() const { return GetContenu().IsEmpty(); }

	/** Objets ranges, dans l'ordre de rangement. */
	UFUNCTION(BlueprintPure, Category = "Contenant")
	TArray<AActor*> GetContenu() const;

	/** Vrai si la police ne peut pas voir le contenu en ce moment (lu par UEvidenceComponent). */
	UFUNCTION(BlueprintPure, Category = "Contenant")
	bool DissimuleContenu() const { return bDissimuleSiFerme && !bOuvert; }

	/**
	 * Contenant que le joueur vise, directement ou a travers une empreinte collee dessus
	 * (nullptr sinon). Meme regle pour E, F, G et le prompt.
	 */
	static UComposantContenant* TrouverVise(const UInteractionComponent* Interaction);

	/** Ligne E du prompt ; vide pendant la ronde et le resultat, ou E n'agit pas. */
	UFUNCTION(BlueprintPure, Category = "Contenant")
	FText GetTextePrompt() const;

	/** Ligne F du prompt ; vide si rien a reprendre, ou pendant la ronde. */
	UFUNCTION(BlueprintPure, Category = "Contenant")
	FText GetTexteReprendre() const;

	/** Masse totale du contenu (kg). */
	UFUNCTION(BlueprintPure, Category = "Contenant|Poids")
	float GetMasseContenu() const;

	/** Facteur de vitesse du joueur qui porte le contenant : 1 vide, FacteurVitesseCharge au plus. */
	UFUNCTION(BlueprintPure, Category = "Contenant|Poids")
	float GetFacteurVitesse() const;

	/**
	 * Applique les regles de rangement a Objet, SANS verifier qu'il est dans le volume de
	 * depot. Vrai si range. Un depassement de limite affiche un message, une fois par depot.
	 */
	UFUNCTION(BlueprintCallable, Category = "Contenant")
	bool RangerSiPossible(AActor* Objet);

	/** Un nouveau depot commence (G appuye a nouveau) : un refus sera redit au joueur. */
	void OublierRefus(AActor* Objet) { RefusRecents.Remove(Objet); }

	/** Vrai si F peut ressortir un objet : reprise permise, ouvert, non vide. */
	UFUNCTION(BlueprintPure, Category = "Contenant")
	bool PeutReprendre() const { return bRepriseAvecF && bOuvert && !EstVide(); }

	/** Touche F : pose le dernier objet range a cote du contenant. Pas de place : message, faux. */
	UFUNCTION(BlueprintCallable, Category = "Contenant")
	bool ReprendreDernier();

	/**
	 * Ressort Objet s'il y a une place libre. bPoserAPlat : couche au niveau du sol du
	 * contenant (touche F) ; sinon a la hauteur du contenant, sans le tourner (housse).
	 */
	bool SortirObjet(AActor* Objet, bool bPoserAPlat);

	/**
	 * Le contenant ferme part dehors : chaque preuve Active du contenu, empreintes collees
	 * comprises, passe HorsZone. Renvoie le nombre de preuves evacuees.
	 */
	int32 EvacuerContenu();

	/** Ecrit l'etat dans l'Output Log (commande Nettoyeur.Contenant). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Contenant|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> Support;

	UPROPERTY()
	TObjectPtr<UComposantDepot> Depot;

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Contenant")
	bool bOuvert = false;

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Contenant")
	TArray<FElementContenu> Contenu;

	/** Objets sortis -> heure a partir de laquelle ils peuvent etre ranges a nouveau. */
	TMap<TWeakObjectPtr<AActor>, double> SortisRecemment;

	/** Objets refuses -> heure du message : un objet qui rebondit ne le repete pas. */
	TMap<TWeakObjectPtr<AActor>, double> RefusRecents;

	/** Composant du joueur dont on ecoute OnHoldChanged. */
	TWeakObjectPtr<UInteractionComponent> InteractionJoueur;

	/** Passage des minuteries apres BeginPlay : abonnement au joueur (il existe alors). */
	void Demarrer();

	/** Abonnee a OnHoldChanged : un objet repris en main peut etre refuse (et annonce) de nouveau. */
	UFUNCTION()
	void GererTenue(bool bTientObjet);

	/** Abonnee a Depot->OnObjetDepose. */
	UFUNCTION()
	void GererDepot(AActor* Objet);

	/** Refus : log, et message au joueur s'il n'a pas deja ete affiche pour ce depot. */
	void Refuser(AActor* Objet, const FText& Message);

	/** Cherche une place libre, sans mur entre elle et le contenant, et jamais dehors. */
	bool TrouverPlace(const AActor* Objet, bool bPoserAPlat, FVector& OutPosition, FQuat& OutRotation) const;

	/** Contenu ou etat change : abonnes, vitesse du porteur, prompt. */
	void NotifierChangement();

	APawn* GetJoueur() const;
};
