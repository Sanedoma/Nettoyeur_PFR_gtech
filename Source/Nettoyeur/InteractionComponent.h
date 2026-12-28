#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionTypes.h"
#include "InteractionComponent.generated.h"

class UPhysicsHandleComponent;
class UPrimitiveComponent;
class UTrajectoireLancerComponent;

/** Diffusé quand l'acteur visé change (NewFocus vaut nullptr quand on ne vise plus rien). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusChanged, AActor*, NewFocus);

/** Diffusé quand le joueur commence (true) ou cesse (false) de tenir un objet (Pull ou Grab). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHoldChanged, bool, bIsHolding);

/**
 * T009 : diffusé quand R (Pull) vise un objet dont le profil autorise Pull mais qui ne
 * simule pas la physique (ex. corps cloué au sol) : le Pull est refusé, quelqu'un peut
 * l'expliquer au joueur (APersonnageNettoyeur affiche « Il est cloué au sol »).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPullRefuse, AActor*, Cible);

/** Diffusé quand le mode lancer s'active (true) ou se coupe (false). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnModeLancerChanged, bool, bActif);

/** Diffusé quand la puissance du lancer visé change (0 = minimum, 1 = maximum). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPuissanceLancerChanged, float, Puissance);

/**
 * Seule source de la visée du joueur : un sweep par image désigne l'acteur visé
 * (CurrentFocus). Gère aussi la saisie physique Pull / Grab des objets qui l'autorisent.
 * Les autres composants (nettoyage…) lisent GetCurrentFocus() ou écoutent OnFocusChanged
 * au lieu de lancer leur propre rayon.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInteractionComponent();

    /** Portée de la visée (cm), partagée par toutes les interactions. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Visee", meta = (ClampMin = "1.0"))
    float TraceDistance = 300.f;

    /** Distance devant le joueur à laquelle un objet tenu est maintenu (Pull et Grab). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Tenir", meta = (ClampMin = "1.0"))
    float HoldDistance = 150.f;

    /** Vitesse à laquelle l'objet tenu rejoint sa position voulue (Pull et Grab). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Tenir", meta = (ClampMin = "0.1"))
    float HoldInterpSpeed = 6.f;

    /**
     * D036 : rotation de l'objet tenu (Grab hors mode lancer, ou Pull) autour de la verticale
     * du monde, pour un cran de molette (degrés). Le Physics Handle fait la rotation en douceur.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Tenir", meta = (ClampMin = "1.0", ClampMax = "90.0", Units = "deg"))
    float PasRotationMolette = 15.f;

    /**
     * Impulsion du lancer (kg·cm/s), appliquée dans la direction de la caméra.
     * Dépend de la masse : vitesse de départ = LaunchImpulse / masse (un objet lourd part moins vite).
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer", meta = (ClampMin = "0.0"))
    float LaunchImpulse = 15000.f;

    /** Plafond de la vitesse de départ d'un objet lancé (cm/s), quelle que soit sa masse. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer", meta = (ClampMin = "0.0", ClampMax = "5000.0"))
    float MaxLaunchSpeed = 1500.f;

    /**
     * Puissance du lancer visé : 0 = vitesse minimale, 1 = vitesse maximale de l'objet tenu
     * (voir CalculerVitesseLancerVise). Valeur de départ réglable ; la molette la change en jeu,
     * et elle est conservée d'un lancer à l'autre.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float PuissanceLancer = 0.6f;

    /** Vitesse à puissance 0, en fraction de la vitesse maximale de l'objet (0,2 = 20 %). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float PuissanceMinimale = 0.2f;

    /** Variation de PuissanceLancer pour un cran de molette. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise", meta = (ClampMin = "0.01", ClampMax = "0.5"))
    float PasMolette = 0.1f;

    /** Durée de vol simulée par la prédiction de trajectoire (s). Au-delà, l'arc s'arrête en l'air. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise", meta = (ClampMin = "0.5", ClampMax = "10.0", Units = "s"))
    float TempsMaxPrediction = 3.f;

    /**
     * Rayon maximal de la sphère glissée par la prédiction (cm). Le rayon réel est la plus petite
     * demi-taille de l'objet tenu, plafonnée par cette valeur (un grand objet ne « touche » pas trop tôt).
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise", meta = (ClampMin = "0.0", ClampMax = "50.0", Units = "cm"))
    float RayonPredictionMax = 15.f;

    /**
     * Décalage de l'objet tenu en mode lancer (cm), exprimé dans le repère de la caméra :
     * X = vers l'avant, Y = vers la droite, Z = vers le haut. Il s'ajoute à la position de
     * tenue normale (HoldDistance devant la caméra) : l'objet « s'arme » en bas à droite de
     * l'écran et ne cache plus le début de l'arc. Transition lissée par HoldInterpSpeed.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise")
    FVector DecalageModeLancer = FVector(-40.f, 35.f, -35.f);

    /** Dessine la visée à chaque image (trait vert = touche, rouge = rien). Faux par défaut. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Debug")
    bool bAfficherDebug = false;

    /** Diffusé à chaque changement de cible visée. */
    UPROPERTY(BlueprintAssignable, Category = "Interaction|Visee")
    FOnFocusChanged OnFocusChanged;

    /** Diffusé quand un objet est saisi ou relâché (le prompt se masque pendant qu'on tient). */
    UPROPERTY(BlueprintAssignable, Category = "Interaction|Tenir")
    FOnHoldChanged OnHoldChanged;

    /** T009 : diffusé quand un Pull est refusé parce que la cible ne simule pas la physique. */
    UPROPERTY(BlueprintAssignable, Category = "Interaction|Pull")
    FOnPullRefuse OnPullRefuse;

    /** Diffusé quand le mode lancer s'active ou se coupe (lancer, lâcher, objet perdu, annulation). */
    UPROPERTY(BlueprintAssignable, Category = "Interaction|Lancer vise")
    FOnModeLancerChanged OnModeLancerChanged;

    /** Diffusé quand la molette change la puissance du lancer visé. */
    UPROPERTY(BlueprintAssignable, Category = "Interaction|Lancer vise")
    FOnPuissanceLancerChanged OnPuissanceLancerChanged;

    /**
     * Le Physics Handle est normalement donné par le constructeur du personnage.
     * Sinon, BeginPlay cherche un Physics Handle sur l'acteur propriétaire.
     */
    void SetPhysicsHandle(UPhysicsHandleComponent* InPhysicsHandle);

    /**
     * Affichage de la trajectoire, normalement donné par le constructeur du personnage.
     * Sinon, BeginPlay le cherche sur l'acteur propriétaire. Sans lui, le lancer visé
     * fonctionne mais aucun arc n'est dessiné.
     */
    void SetTrajectoireLancer(UTrajectoireLancerComponent* InTrajectoire);

    /** Acteur actuellement visé (nullptr si rien). */
    UFUNCTION(BlueprintPure, Category = "Interaction|Visee")
    AActor* GetCurrentFocus() const;

    /**
     * T009 : la cible visée a changé d'état sans que la visée bouge (housse ouverte,
     * corps décroché) : rediffuse OnFocusChanged avec la même cible, pour que le prompt
     * se recalcule. Sans effet si rien n'est visé.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Visee")
    void SignalerChangementCible();

    /**
     * Vrai si l'acteur visé a un profil d'interactions qui autorise Interaction.
     * T015 : pour Grab et Pull, une preuve collée à un objet (empreinte) compte comme l'objet.
     */
    UFUNCTION(BlueprintPure, Category = "Interaction|Visee")
    bool CanFocusPerform(EInteractionType Interaction) const;

    /** Saisit la cible actuelle si son profil autorise Pull et si elle simule la physique. */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Pull")
    void Pull();

    /** Saisit la cible actuelle devant la caméra si son profil autorise Grab. */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Grab")
    void Grab();

    /**
     * Relâche l'objet tenu (Pull ou Grab). En mode lancer, le relâchement LANCE l'objet
     * à la vitesse du lancer visé (celle que montre la trajectoire) ; sinon simple lâcher.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Tenir")
    void ReleaseGrab();

    /**
     * Lancer direct, à pleine vitesse (comportement T002), sans passer par le mode lancer :
     * relâche l'objet tenu en Grab puis le pousse dans la direction de la caméra.
     * Sans effet (l'objet reste tenu) si rien n'est tenu, si l'objet est tiré en Pull
     * ou si son profil n'autorise pas Launch. Plus branchée par le graphe depuis T002b.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Lancer")
    void Launch();

    /**
     * Active le mode lancer (trajectoire affichée, relâcher = lancer) ou l'annule s'il est actif.
     * N'active rien si aucun objet n'est tenu en Grab ou si son profil n'autorise pas Launch.
     * Plus branchée par le graphe depuis D018 (remplacée par EntrerModeLancer / QuitterModeLancer).
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Lancer vise")
    void BasculerModeLancer();

    /**
     * Clic gauche (D018, appui seulement) :
     * - rien n'est tenu → Grab (l'objet reste tenu sans maintenir le bouton) ;
     * - objet tenu en Grab, mode lancer actif → lancer visé (ReleaseGrab) ;
     * - objet tenu en Grab, hors mode lancer → simple lâcher (ReleaseGrab) ;
     * - objet tiré en Pull (R maintenue) → rien : le Pull se termine en relâchant R.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Tenir")
    void ActionPrincipale();

    /**
     * Clic droit appuyé (D018) : active le mode lancer si un objet est tenu en Grab et que
     * son profil autorise Launch. Sans effet sinon, ou si le mode est déjà actif.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Lancer vise")
    void EntrerModeLancer();

    /**
     * Clic droit relâché (D018) : coupe le mode lancer ; l'objet reste tenu.
     * Sans effet si le mode est déjà inactif (par exemple après un lancer).
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Lancer vise")
    void QuitterModeLancer();

    /**
     * Touche R relâchée (D018) : lâche l'objet SEULEMENT s'il est tiré en Pull.
     * Un objet porté en Grab (qui ne demande plus de maintenir un bouton) reste en main.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Pull")
    void RelacherPull();

    /**
     * Change la puissance du lancer visé d'un pas (PasMolette) dans le sens de ValeurMolette
     * (> 0 = plus fort, < 0 = moins fort), bornée entre 0 et 1. Sans effet hors mode lancer.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Lancer vise")
    void AjusterPuissanceLancer(float ValeurMolette);

    /**
     * D036 : fait tourner l'objet tenu (Grab ou Pull) de PasRotationMolette autour de la
     * verticale du monde, dans le sens de ValeurMolette (> 0 = vers la droite vu de dessus,
     * < 0 = vers la gauche). En Pull, c'est l'écart objet / vue (PullYawOffset) qui change,
     * l'objet continuant de tourner avec le joueur. Tangage et roulis inchangés.
     * Sans effet si rien n'est tenu ou en mode lancer (la molette y règle la puissance).
     * Appelée par APersonnageNettoyeur::UtiliserMolette.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Tenir")
    void TournerObjetTenu(float ValeurMolette);

    /** Vrai si le mode lancer est actif. */
    UFUNCTION(BlueprintPure, Category = "Interaction|Lancer vise")
    bool IsModeLancer() const;

    UFUNCTION(BlueprintPure, Category = "Interaction|Tenir")
    bool IsHoldingObject() const;

    /**
     * D039 : le joueur quitte la maison. Coupe le mode lancer (sans lancer), lâche l'objet
     * tenu, vide la cible visée (le prompt se cache) et arrête la visée : la vue du joueur
     * suit alors la caméra d'un policier, la visée ne doit pas partir de là.
     */
    UFUNCTION(BlueprintCallable, Category = "Interaction|Visee")
    void DesactiverVisee();

    /**
     * T015 : acteur que Grab ou Pull saisirait. C'est la cible visée, sauf si elle est une
     * preuve collée à un objet (empreinte découverte) : on saisit alors l'objet dessous.
     * T016 : lue aussi par les contenants (E, F et G).
     */
    AActor* GetCibleSaisie() const;

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

private:
    UPROPERTY()
    TObjectPtr<AActor> CurrentFocus = nullptr;

    /** Composant précis touché par la visée (un acteur peut avoir plusieurs composants). */
    UPROPERTY()
    TObjectPtr<UPrimitiveComponent> CurrentFocusComponent = nullptr;

    UPROPERTY()
    TObjectPtr<UPhysicsHandleComponent> PhysicsHandle = nullptr;

    UPROPERTY()
    TObjectPtr<UTrajectoireLancerComponent> TrajectoireLancer = nullptr;

    /** true = l'objet tenu l'a été par Grab ; false = par Pull, ou rien n'est tenu. */
    bool bIsGrabbing = false;

    /** true = mode lancer actif : la trajectoire est affichée et relâcher lance l'objet. */
    bool bModeLancer = false;

    /** Points de la trajectoire prédite, gardés d'une image à l'autre pour éviter une allocation par image. */
    TArray<FVector> PointsTrajectoire;

    FVector HeldTargetLocation = FVector::ZeroVector;
    FRotator HeldTargetRotation = FRotator::ZeroRotator;

    /**
     * Pull seulement (D036) : écart de lacet (degrés, entre -180 et 180) entre l'objet et la vue
     * du joueur, mémorisé à la saisie et modifié par la molette. Chaque image, lacet de l'objet =
     * lacet de la vue + cet écart : l'objet tourne avec le joueur autour de la verticale.
     */
    double PullYawOffset = 0.0;

    void UpdateFocus();
    void SetCurrentFocus(AActor* NewFocus);
    void UpdateHold(float DeltaTime);

    /**
     * Point de vue du joueur (caméra). Sans PlayerController, renvoie la position et
     * la rotation de l'acteur propriétaire et retourne false.
     */
    bool GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const;

    /**
     * Composant à saisir sur GetCibleSaisie : le composant touché (ou celui qui porte la
     * preuve touchée) s'il simule la physique, sinon le composant racine (ancien
     * comportement). nullptr si aucun ne convient.
     */
    UPrimitiveComponent* GetFocusPrimitive() const;

    /** Vrai si Actor a un profil d'interactions qui autorise Interaction. */
    static bool ActorAllows(const AActor* Actor, EInteractionType Interaction);

    /**
     * Relâchement commun (ancien corps de ReleaseGrab) : coupe le mode lancer, libère le
     * Physics Handle et diffuse OnHoldChanged(false) si un objet était tenu.
     */
    void RelacherObjet();

    /** Objet tenu en Grab dont le profil autorise Launch ; nullptr sinon. */
    UPrimitiveComponent* GetObjetLancable() const;

    /** Vitesse de départ maximale d'Objet (cm/s) : LaunchImpulse / masse, plafonnée par MaxLaunchSpeed. */
    float CalculerVitesseMaxLancer(const UPrimitiveComponent* Objet) const;

    /**
     * Vitesse du lancer visé (cm/s) selon PuissanceLancer. Seule formule utilisée à la fois
     * par la prédiction et par le lancer réel, pour qu'ils ne puissent pas diverger.
     */
    float CalculerVitesseLancerVise(const UPrimitiveComponent* Objet) const;

    /** Change l'état du mode lancer ; cache la trajectoire et diffuse OnModeLancerChanged au changement. */
    void DefinirModeLancer(bool bActif);

    /** Prédit la chute de l'objet tenu et la fait afficher (mode lancer, appelé depuis UpdateHold). */
    void MettreAJourTrajectoire(const FRotator& ViewRotation);
};
