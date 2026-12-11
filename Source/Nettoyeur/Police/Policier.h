#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Pawn.h"
#include "Policier.generated.h"

class ACheminRonde;
class UCapsuleComponent;
class USceneComponent;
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

	/** Oriente la tete : balayage (degres) a gauche / droite, et inclinaison vers le bas. */
	void OrienterRegard(float AngleLacet);

	/** Appelee par MinuterieRegard : preuves puis joueur. */
	void Regarder();

	/**
	 * Vrai si Cible est vue : au moins un des Points est dans le cone, a portee, et
	 * le rayon des yeux jusqu'a lui n'est arrete par rien d'autre que Cible (ou ce qui
	 * lui est attache).
	 */
	bool VoitActeur(const AActor* Cible, const TArray<FVector>& PointsVises) const;
};
