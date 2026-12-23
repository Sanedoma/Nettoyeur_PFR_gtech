#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Pawn.h"
#include "Policier.generated.h"

class ACheminRonde;
class APlayerController;
class UCameraComponent;
class UCapsuleComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;
class USpotLightComponent;
class USpringArmComponent;
class UStaticMeshComponent;

/** Categorie de log de la ronde de police (filtre « LogPolice » dans l'Output Log). */
DECLARE_LOG_CATEGORY_EXTERN(LogPolice, Log, All);

/** Ou en est un policier (T010). */
UENUM(BlueprintType)
enum class EEtatPolicier : uint8
{
	/** Avant la ronde : cache, sans collision. */
	Cache   UMETA(DisplayName = "Caché"),
	/** Marche vers le point courant. */
	Marche  UMETA(DisplayName = "Marche"),
	/** Arrete a un point d'arret : balaie la piece du regard. */
	Arret   UMETA(DisplayName = "Arrêt"),
	/** Quelque chose bloque son passage : il attend, puis reessaie. */
	Bloque  UMETA(DisplayName = "Bloqué"),
	/** Chemin fini, ou mission terminee. */
	Fini    UMETA(DisplayName = "Fini")
};

/**
 * Un policier de la ronde (T010, D031). Pion simple, sans IA ni NavMesh.
 *
 * - Pose dans le niveau a l'entree de la maison, CACHE jusqu'a la ronde.
 *   UMissionSubsystem::LancerRonde appelle DemarrerRonde : il apparait la ou il est
 *   pose et suit son Chemin (ACheminRonde) en ligne droite, point par point, au sol.
 * - Aux points d'arret : s'arrete DureeArret secondes et balaie du regard (+/- AngleBalayage).
 * - Toutes les IntervalleRegard secondes (minuterie) : cone de vision + rayons vers
 *   chaque preuve que la police peut voir, et vers le joueur. Preuve touchee = vue
 *   (UEvidenceComponent::MarquerVueParPolice). Joueur vu TempsAvantArrestation
 *   secondes d'affilee = UMissionSubsystem::SignalerArrestation.
 * - Fin du chemin : UMissionSubsystem::SignalerFinChemin.
 *
 * Apparence : formes de base creees ici (corps, tete, casquette tournee vers le regard),
 * couleurs (materiaux) reglees dans le Blueprint BP_Policier.
 *
 * T011 :
 * - D038 : pendant la ronde, la zone qu'il voit est dessinee au sol (ChampVision) :
 *   un eventail de rayons horizontaux, recalcule toutes les IntervalleChampVision secondes.
 * - D039 : une camera en troisieme personne (BrasCamera + CameraSuivi) que la mission
 *   active (SuivreAvecCamera) quand le joueur s'est echappe.
 *
 * T014 (D046) : il porte une lampe. En marchant, elle est blanche ; a ses arrets elle
 * passe a l'UV et il voit aussi les preuves « UV seulement » jusqu'a PorteeLampeUV.
 */
UCLASS()
class NETTOYEUR_API APolicier : public APawn
{
	GENERATED_BODY()

public:
	APolicier();

	virtual void Tick(float DeltaSeconds) override;

	// --- Composants -----------------------------------------------------------

	/** Racine : capsule de collision (180 cm de haut, rayon 35), profil Pawn. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<UCapsuleComponent> Capsule;

	/** Corps : cylindre du moteur (60 cm de diametre, 145 cm de haut), sans collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<UStaticMeshComponent> MeshCorps;

	/**
	 * Tete et yeux : point d'ou partent les rayons, 160 cm au-dessus du sol. Il tourne
	 * pendant le balayage et penche de InclinaisonRegard : son axe X EST le regard.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<USceneComponent> PivotRegard;

	/** Tete : sphere de 30 cm, enfant de PivotRegard, sans collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<UStaticMeshComponent> MeshTete;

	/** Casquette : cube aplati qui depasse vers l'avant (la visiere montre le regard), sans collision. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<UStaticMeshComponent> MeshCasquette;

	/**
	 * T014 : lampe tenue a hauteur des yeux, orientee comme le regard. Allumee pendant la
	 * ronde. Couleur, intensite, portee et cone sont imposes par le C++ (categorie Lampe).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<USpotLightComponent> LumiereLampe;

	/**
	 * D038 : zone vue, dessinee au sol pendant la ronde (maillage construit par le C++,
	 * coordonnees du monde). Sans collision, sans ombre, cachee hors ronde.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier")
	TObjectPtr<UProceduralMeshComponent> ChampVision;

	/**
	 * D039 : bras de camera (Spring Arm) derriere et au-dessus du policier. Il raccourcit
	 * quand un mur passe entre lui et sa camera (test de collision). Longueur, angle et
	 * retard se reglent dans ses Details (BP_Policier).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier|Camera")
	TObjectPtr<USpringArmComponent> BrasCamera;

	/** D039 : camera au bout du bras, utilisee seulement quand le joueur s'est echappe. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Policier|Camera")
	TObjectPtr<UCameraComponent> CameraSuivi;

	// --- Chemin et deplacement -----------------------------------------------

	/** Chemin a suivre (a choisir sur l'instance posee dans le niveau, pipette ou liste). */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Policier|Chemin")
	TObjectPtr<ACheminRonde> Chemin;

	/** Vitesse de marche constante (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "10.0", ClampMax = "1000.0", Units = "cm/s"))
	float VitesseMarche = 150.0f;

	/** Vitesse a laquelle il se tourne vers sa direction de marche (degres par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "30.0", ClampMax = "1080.0"))
	float VitesseRotation = 360.0f;

	/** Duree d'un arret aux points marques « arret » (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "0.0", ClampMax = "30.0", Units = "s"))
	float DureeArret = 3.0f;

	/** Balayage pendant un arret : la tete tourne de -AngleBalayage a +AngleBalayage (degres). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float AngleBalayage = 60.0f;

	/** Hauteur de marche franchie (cm) : marches, rampe, petit objet au sol. Plus haut = obstacle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "5.0", ClampMax = "60.0", Units = "cm"))
	float HauteurMarche = 20.0f;

	/** Bloque : temps d'attente avant de reessayer d'avancer (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "0.1", ClampMax = "10.0", Units = "s"))
	float DureeAttenteBloque = 1.0f;

	/**
	 * Bloque plus longtemps que cela sur le meme point (s) : il renonce a ce point et
	 * passe au suivant. Garantit que la ronde finit toujours (pas de pathfinding).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Chemin",
		meta = (ClampMin = "1.0", ClampMax = "60.0", Units = "s"))
	float DureeMaxBloque = 8.0f;

	// --- Regard ----------------------------------------------------------------

	/** Temps entre deux regards (cone + rayons), en secondes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "0.05", ClampMax = "2.0", Units = "s"))
	float IntervalleRegard = 0.2f;

	/** Demi-angle du cone de vision (degres) : 45 = 90 degres d'ouverture en tout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "5.0", ClampMax = "89.0"))
	float DemiAngleVision = 45.0f;

	/** Portee du regard (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "100.0", ClampMax = "5000.0", Units = "cm"))
	float PorteeVision = 1500.0f;

	/**
	 * Le regard penche vers le bas de cet angle (degres) : un policier qui inspecte
	 * regarde le sol devant lui. Sans cela, une tache a moins de 1,6 m de ses pieds
	 * sortirait du cone de 45 degres.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float InclinaisonRegard = 15.0f;

	/** Les rayons vers une preuve visent aussi ce point au-dessus d'elle (cm), pour qu'une tache au sol ne soit pas cachee par le sol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "0.5", ClampMax = "20.0", Units = "cm"))
	float MargeAuDessusPreuve = 3.0f;

	/** Le joueur doit etre vu ce temps d'affilee (s) pour etre arrete (un coin d'ecran ne suffit pas). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Regard",
		meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float TempsAvantArrestation = 0.5f;

	// --- Lampe (T014, D046) ---------------------------------------------------------

	/**
	 * Portee (cm) de sa lampe UV, a ses arrets seulement : au-dela, une preuve « UV
	 * seulement » n'est pas vue. Plus courte que PorteeVision (elle est plafonnee par elle).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Lampe",
		meta = (ClampMin = "50.0", ClampMax = "5000.0", Units = "cm"))
	float PorteeLampeUV = 500.0f;

	/** Couleur de la lampe a un arret (UV). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Lampe")
	FLinearColor CouleurLampeUV = FLinearColor(0.35f, 0.05f, 1.0f);

	/** Intensite de la lampe a un arret (candelas). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Lampe",
		meta = (ClampMin = "0.0", UIMax = "500.0"))
	float IntensiteLampeUV = 120.0f;

	/** Couleur de la lampe en marchant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Lampe")
	FLinearColor CouleurLampeMarche = FLinearColor(1.0f, 0.95f, 0.85f);

	/** Intensite de la lampe en marchant (candelas). 0 = pas de lampe en marchant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Lampe",
		meta = (ClampMin = "0.0", UIMax = "500.0"))
	float IntensiteLampeMarche = 30.0f;

	// --- Champ de vision visible (D038) -------------------------------------------

	/**
	 * Materiau de la zone vue au sol : translucide, non eclaire, deux faces (M_ChampVision,
	 * regle dans BP_Policier). Vide = rien n'est dessine (la ronde marche quand meme).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision")
	TObjectPtr<UMaterialInterface> MateriauChampVision;

	/** Faux = la zone vue n'est jamais dessinee (le regard reste le meme). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision")
	bool bAfficherChampVision = true;

	/**
	 * Nombre de rayons de l'eventail, du bord gauche au bord droit du cone. Plus il y en a,
	 * plus le contour suit finement les murs et les meubles (et plus c'est couteux).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision",
		meta = (ClampMin = "3", ClampMax = "128"))
	int32 NombreRayonsChampVision = 32;

	/** Temps entre deux recalculs de la zone (s). 0,1 = 10 fois par seconde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision",
		meta = (ClampMin = "0.02", ClampMax = "1.0", Units = "s"))
	float IntervalleChampVision = 0.1f;

	/** Hauteur de la zone au-dessus du sol sous le policier (cm) : assez pour ne pas scintiller avec le sol. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision",
		meta = (ClampMin = "0.5", ClampMax = "20.0", Units = "cm"))
	float HauteurChampVisionAuSol = 2.0f;

	/**
	 * Les rayons partent de cette distance SOUS les yeux (cm). 0 = a hauteur des yeux
	 * (160 cm) : la zone montre ou la tete du joueur serait vue, seuls les meubles hauts
	 * (armoire, colonne) la coupent. Vers 100 : les meubles bas la coupent aussi.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Champ de vision",
		meta = (ClampMin = "0.0", ClampMax = "150.0", Units = "cm"))
	float AbaissementRayonsChampVision = 0.0f;

	// --- Camera de suivi (D039) ---------------------------------------------------

	/** Duree du fondu entre la vue du joueur et la camera du policier (s). 0 = coupe franche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Camera",
		meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float DureeTransitionCamera = 1.0f;

	/** Debug : dessine le cone, les rayons (vert = libre, rouge = bloque) et le chemin. Commande Nettoyeur.Ronde.Debug. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policier|Debug")
	bool bAfficherDebugVision = false;

	/** Tests : multiplie la vitesse de marche et raccourcit les arrets (commande Nettoyeur.Ronde.Vitesse). */
	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category = "Policier|Debug")
	float MultiplicateurTemps = 1.0f;

	// --- Fonctions ---------------------------------------------------------------

	/**
	 * Appelee par UMissionSubsystem::LancerRonde : apparait, se pose au sol et part
	 * vers le premier point. Faux (Warning) sans chemin ou avec un chemin vide :
	 * il reste alors cache et ne compte pas dans la ronde.
	 */
	UFUNCTION(BlueprintCallable, Category = "Policier")
	bool DemarrerRonde();

	/** Mission terminee (resultat, arrestation, fuite) : s'immobilise, cesse de regarder. Reste visible s'il l'etait. */
	UFUNCTION(BlueprintCallable, Category = "Policier")
	void ArreterRonde();

	/**
	 * D039 : la vue de Controleur passe sur la camera de ce policier (troisieme personne),
	 * avec un fondu de DureeTransitionCamera. Appelee par la mission quand le joueur
	 * s'echappe. Sans effet si Controleur est nul.
	 */
	UFUNCTION(BlueprintCallable, Category = "Policier|Camera")
	void SuivreAvecCamera(APlayerController* Controleur);

	UFUNCTION(BlueprintPure, Category = "Policier")
	EEtatPolicier GetEtat() const { return Etat; }

	/** Index du point vise (ou du dernier point atteint quand le chemin est fini). */
	UFUNCTION(BlueprintPure, Category = "Policier")
	int32 GetIndexPoint() const { return IndexPoint; }

	/** Nombre de preuves que CE policier a vues. */
	UFUNCTION(BlueprintPure, Category = "Policier")
	int32 GetNombrePreuvesVues() const { return NombrePreuvesVues; }

	/** Ecrit l'etat du policier dans l'Output Log (commande Nettoyeur.Ronde.Etat). */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Policier|Debug")
	void LoguerEtat() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	EEtatPolicier Etat = EEtatPolicier::Cache;

	/** Point vise dans Chemin->Points. */
	int32 IndexPoint = 0;

	/** Temps passe dans l'etat Arret ou Bloque (s, deja multiplie par MultiplicateurTemps). */
	float TempsDansEtat = 0.0f;

	/** Temps total passe bloque en allant vers le point courant (s). */
	float TempsBloqueSurPoint = 0.0f;

	/** Heure de jeu ou le joueur a ete vu sans interruption ; -1 = pas vu au dernier regard. */
	double HeureDebutJoueurVu = -1.0;

	int32 NombrePreuvesVues = 0;

	/** Minuterie qui se repete : appelle Regarder toutes les IntervalleRegard secondes. */
	FTimerHandle MinuterieRegard;

	/** D038 : minuterie qui se repete : appelle MettreAJourChampVision toutes les IntervalleChampVision secondes. */
	FTimerHandle MinuterieChampVision;

	/** D038 : nombre de sommets de la section 0 du maillage (0 = pas encore creee). */
	int32 NombreSommetsChampVision = 0;

	/** D038 : tableaux du maillage, gardes d'un calcul a l'autre (pas d'allocation 10 fois par seconde). */
	TArray<FVector> SommetsChampVision;
	TArray<int32> TrianglesChampVision;
	TArray<FVector> NormalesChampVision;
	TArray<FVector2D> UVChampVision;

	/** D038 : affiche la zone vue et lance sa minuterie (debut de ronde). Rien sans materiau. */
	void DemarrerChampVision();

	/** D038 : cache la zone vue et coupe sa minuterie (fin de ronde, fin de mission). */
	void ArreterChampVision();

	/**
	 * D038 : eventail de NombreRayonsChampVision rayons horizontaux (canal Visibility)
	 * dans le cone du regard, puis reconstruit le maillage au sol, coupe aux impacts.
	 */
	void MettreAJourChampVision();

	/** Marche vers le point courant (appelee par Tick). */
	void Marcher(float DeltaSeconds);

	/**
	 * Avance de DeplacementHorizontal (Z ignore) : souleve de HauteurMarche, balaie
	 * la capsule (sweep), puis redescend au sol. Faux si un obstacle bloque (rien ne bouge).
	 */
	bool Avancer(const FVector& DeplacementHorizontal);

	/** Pose la capsule sur le sol sous elle (debut de ronde). */
	void PoserAuSol();

	/** Point courant atteint : arret ou point suivant. */
	void ArriverAuPoint();

	/** Passe au point suivant, ou finit le chemin. */
	void PasserAuPointSuivant();

	/** Dernier point fait : prevenir la mission. */
	void FinirChemin();

	/** T014 : regle la lampe selon Etat : UV a un arret, blanche en ronde, eteinte sinon. */
	void MettreAJourLampe();

	/** Oriente la tete : balayage (degres) a gauche / droite, et inclinaison vers le bas. */
	void OrienterRegard(float AngleLacet);

	/** Appelee par MinuterieRegard : preuves puis joueur. */
	void Regarder();

	/**
	 * Vrai si Cible est vue : au moins un des Points est dans le cone, a moins de Portee,
	 * et le rayon des yeux jusqu'a lui n'est arrete par rien d'autre que Cible (ou ce qui
	 * lui est attache). Voir LigneDeVue::VoitActeur pour ToleranceSurface.
	 */
	bool VoitActeur(const AActor* Cible, const TArray<FVector>& PointsVises, float Portee, float ToleranceSurface = 0.0f) const;
};
