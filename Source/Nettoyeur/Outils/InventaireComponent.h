#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Nettoyeur/Mission/MissionTypes.h"
#include "InventaireComponent.generated.h"

class AOutil;
class UInteractionComponent;
class USceneComponent;

/** Categorie de log des outils et de l'inventaire (filtre « LogOutils » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogOutils, Log, All);

/** Diffuse apres chaque changement de la ceinture : outil ramasse, lache, choisi ou range. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventaireChange);

/** Diffuse quand l'inventaire refuse une action et veut l'expliquer au joueur (ex. ceinture pleine). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMessageInventaire, const FText&, Message);

/**
 * Ceinture d'outils du joueur (T006, D021) : un nombre fixe d'emplacements
 * (4 par defaut) et l'index de l'outil en main (-1 = mains vides).
 *
 * - Ramasser : l'outil vise (F) va dans le premier emplacement libre, cache.
 * - Choisir : touches 1 a 4 (SelectionnerEmplacement) ou molette hors lancer
 *   arme (SelectionSuivante / Precedente) ; l'outil choisi apparait devant la camera.
 * - Lacher (G) : l'outil en main est pose devant le joueur, avec sa physique.
 * - Saisir ou tirer un objet (Grab / Pull reussi) range l'outil en main.
 * - Le poids total ralentit la marche (voir MettreAJourVitesse).
 *
 * Source unique de la ceinture : la barre (UWidgetCeinture), le prompt et le
 * nettoyage la lisent et ecoutent OnInventaireChange ; ils ne la recopient pas.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UInventaireComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventaireComponent();

	/** Nombre d'emplacements de la ceinture (lu au debut de la partie). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventaire", meta = (ClampMin = "1", ClampMax = "9"))
	int32 NombreEmplacements = 4;

	/**
	 * Ralentissement maximal du a la charge (0,3 = -30 % de vitesse de marche),
	 * atteint quand le poids total atteint PoidsDeReference.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventaire|Poids", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float ReductionVitesseMax = 0.3f;

	/** Poids total (kg) a partir duquel le ralentissement est maximal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventaire|Poids", meta = (ClampMin = "0.1", UIMax = "30.0", Units = "kg"))
	float PoidsDeReference = 5.0f;

	/** Distance devant les yeux du joueur ou l'outil lache est pose (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventaire", meta = (ClampMin = "20.0", ClampMax = "300.0", Units = "cm"))
	float DistanceLacher = 70.0f;

	/** Message montre quand on veut ramasser alors que tous les emplacements sont pris. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventaire|Textes")
	FText TexteCeinturePleine;

	/** Vitesse de marche sans charge (cm/s), lue sur le Character Movement au debut de la partie. */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Inventaire|Poids")
	float VitesseBase = 0.0f;

	/** Diffuse a chaque changement de la ceinture (la barre et le prompt se mettent a jour). */
	UPROPERTY(BlueprintAssignable, Category = "Inventaire")
	FOnInventaireChange OnInventaireChange;

	/** Diffuse un message pour le joueur (ceinture pleine ; T008 : tout message envoye par AfficherMessage). */
	UPROPERTY(BlueprintAssignable, Category = "Inventaire")
	FOnMessageInventaire OnMessageInventaire;

	/**
	 * Range Outil dans le premier emplacement libre (cache, pas en main).
	 * Refuse (false) : outil invalide ou pas au sol, objet porte (Grab / Pull),
	 * ou ceinture pleine (message TexteCeinturePleine diffuse, l'outil reste au sol).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	bool Ramasser(AOutil* Outil);

	/**
	 * Touche F : ramasse l'outil vise si son profil autorise Ramasser (visee de
	 * UInteractionComponent). T015 : sur des gants poses (AGants), les met.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	bool RamasserOutilVise();

	/** Touche G : pose l'outil en main devant le joueur, avec sa physique ; l'emplacement se libere. */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void LacherOutilEnMain();

	/**
	 * Touches 1 a 4 (Index 0 a 3) : prend en main l'outil de cet emplacement.
	 * Emplacement vide ou deja en main = mains vides (l'outil est range).
	 * Sans effet si un objet est porte (Grab / Pull) ou si l'index n'existe pas.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void SelectionnerEmplacement(int32 Index);

	/** Molette : prend en main l'outil de l'emplacement occupe suivant (en boucle). */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void SelectionSuivante();

	/** Molette : prend en main l'outil de l'emplacement occupe precedent (en boucle). */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void SelectionPrecedente();

	/**
	 * T014 : clic gauche. Allume ou eteint l'outil en main s'il a un interrupteur
	 * (la lampe UV), puis previent la barre et le prompt. Sans effet (faux) avec un
	 * autre outil, mains vides, ou si un objet est porte (le clic gauche arme le lancer).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	bool BasculerOutilEnMain();

	/** Range l'outil en main dans sa ceinture (mains vides). Sans effet si rien n'est en main. */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void RangerOutilEnMain();

	/**
	 * T008 : oublie Outil s'il occupe un emplacement (l'emplacement se libere ;
	 * s'il etait en main, mains vides). Ne touche pas a l'acteur lui-meme.
	 * Appelee quand un outil est evacue dehors. Renvoie faux s'il n'y etait pas.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	bool RetirerOutil(AOutil* Outil);

	/**
	 * T008 : montre un message au joueur, a l'endroit du message de la ceinture
	 * (diffuse OnMessageInventaire, affiche par WBP_Ceinture pendant DureeMessage).
	 * Sert aux autres systemes, ex. « Il faut le mettre dans la housse » (AZoneDehors).
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire")
	void AfficherMessage(const FText& Message);

	/**
	 * T015 (D047) : met des gants, jusqu'a la fin de la mission. Ils ne prennent pas de
	 * place dans la ceinture et ne pesent rien. Sans effet s'ils sont deja mis.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventaire|Gants")
	void MettreGants();

	/** T015 : vrai si le joueur porte des gants (il ne laisse pas d'empreintes). */
	UFUNCTION(BlueprintPure, Category = "Inventaire|Gants")
	bool PorteGants() const { return bPorteGants; }

	/** Outil tenu en main, ou nullptr (mains vides). */
	UFUNCTION(BlueprintPure, Category = "Inventaire")
	AOutil* GetOutilEnMain() const;

	/** Index de l'emplacement en main, -1 si mains vides. */
	UFUNCTION(BlueprintPure, Category = "Inventaire")
	int32 GetIndexEnMain() const { return IndexEnMain; }

	/** Outil de l'emplacement Index, ou nullptr (vide ou index hors ceinture). */
	UFUNCTION(BlueprintPure, Category = "Inventaire")
	AOutil* GetOutilDansEmplacement(int32 Index) const;

	/** Nombre d'emplacements de la ceinture en jeu. */
	UFUNCTION(BlueprintPure, Category = "Inventaire")
	int32 GetNombreEmplacements() const { return Emplacements.Num(); }

	/** Vrai si aucun emplacement n'est libre. */
	UFUNCTION(BlueprintPure, Category = "Inventaire")
	bool EstPleine() const;

	/** Somme des poids (kg) de tous les outils portes, en main ou ranges. */
	UFUNCTION(BlueprintPure, Category = "Inventaire|Poids")
	float GetPoidsTotal() const;

	/**
	 * Applique la formule de ralentissement (ceinture, contenant porte) au Character Movement
	 * du proprietaire. T016 : appelee aussi par un contenant porte dont le contenu change.
	 */
	void MettreAJourVitesse();

	/** Ecrit la ceinture, l'outil en main, le poids et la vitesse dans l'Output Log (commande Nettoyeur.Inventaire). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Inventaire|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Outils par emplacement ; nullptr = emplacement libre. Taille = NombreEmplacements. */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Inventaire")
	TArray<TObjectPtr<AOutil>> Emplacements;

	/** Emplacement de l'outil en main ; -1 = mains vides. */
	int32 IndexEnMain = INDEX_NONE;

	/** T015 : gants mis (D047 : jamais enleves). */
	bool bPorteGants = false;

	/** Visee et tenue d'objets du meme acteur, trouvee au BeginPlay. */
	UPROPERTY(Transient)
	TObjectPtr<UInteractionComponent> ComposantInteraction;

	/** Composant auquel on attache les outils portes : la camera du joueur (sinon la racine). */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> SupportOutils;

	/** Abonne a UInteractionComponent::OnHoldChanged : une saisie reussie range l'outil en main (D021). */
	UFUNCTION()
	void GererChangementTenue(bool bTientObjet);

	/** T015, abonnee a OnPhaseChange : met les gants si la mission commence avec (bCommencerAvecGants). */
	UFUNCTION()
	void GererPhaseMission(EPhaseMission NouvellePhase);

	/** Vrai si les mains sont prises par un objet (Grab ou Pull). */
	bool MainsOccupees() const;

	/** Change l'outil en main (INDEX_NONE = mains vides), puis diffuse. */
	void ChangerOutilEnMain(int32 NouvelIndex);

	/** Prochain emplacement occupe dans le sens Pas (+1 / -1), en boucle ; INDEX_NONE s'il n'y en a pas d'autre. */
	int32 TrouverEmplacementOccupe(int32 Pas) const;

	/** Vide les emplacements dont l'outil a ete detruit. */
	void OublierOutilsDetruits();

	/**
	 * T016 : le joueur vise un contenant OUVERT qui accepte les objets, G y range l'outil.
	 * Refuse (trop grand, plein...) : l'outil reste en main. Faux = pas de contenant vise.
	 */
	bool LacherDansContenantVise(AOutil& Outil);

	/** Vitesse et diffusion de OnInventaireChange, apres chaque changement. */
	void NotifierChangement();
};
