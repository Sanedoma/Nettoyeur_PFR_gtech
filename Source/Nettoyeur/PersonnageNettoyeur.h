#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Mission/MissionTypes.h"
#include "PersonnageNettoyeur.generated.h"

// Déclarations anticipées (dette n° 15) : le .h ne manipule que des pointeurs,
// les #include complets sont dans PersonnageNettoyeur.cpp.
class UComposantTracesJoueur;
class UInputAction;
class UInputComponent;
class UInteractionComponent;
class UInventaireComponent;
class UPhysicsHandleComponent;
class UTrajectoireLancerComponent;
class UWidgetCeinture;
class UWidgetHudMission;
class UWidgetReticule;
class UWidgetResultat;
struct FInputActionValue;

UCLASS()
class NETTOYEUR_API APersonnageNettoyeur : public ACharacter
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	/** Affichage de l'arc du lancer visé (points + marqueur d'impact), piloté par InteractionComponent. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UTrajectoireLancerComponent> TrajectoireLancer;

	/** Ceinture d'outils (T006) : emplacements, outil en main, poids. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outils")
	TObjectPtr<UInventaireComponent> Inventaire;

	/** T015 : pas dans le sang et empreintes que le joueur laisse derrière lui. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traces")
	TObjectPtr<UComposantTracesJoueur> TracesJoueur;

	/**
	 * Barre de la ceinture (WBP_Ceinture, enfant de UWidgetCeinture), créée et mise à
	 * l'écran par le C++ quand le joueur prend le contrôle. Vide = pas de barre.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Interface")
	TSubclassOf<UWidgetCeinture> ClasseWidgetCeinture;

	/** Touche F : ramasser l'outil visé (IA_RamasserOutil). Liée en C++, sortie Started. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionRamasserOutil;

	/** Touche G : lâcher l'outil en main (IA_LacherOutil). Liée en C++, sortie Started. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionLacherOutil;

	/**
	 * Touches 1 à 4 : une action par emplacement, dans l'ordre (case 0 = emplacement 1 :
	 * IA_Emplacement1, IA_Emplacement2...). Liées en C++, sortie Started.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TArray<TObjectPtr<UInputAction>> ActionsEmplacements;

	/**
	 * Molette (IA_PuissanceLancer, Axis1D) : liée en C++ à UtiliserMolette, sortie
	 * Triggered (une valeur par cran). Remplace le bloc molette du graphe Blueprint.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionMolette;

	/**
	 * T014 : clic gauche pour allumer / éteindre la lampe UV en main. Régler sur IA_Lancer :
	 * la même touche arme le lancer (bloc du graphe, inchangé) quand un objet est porté, et
	 * agit sur la lampe sinon. Porter un objet range l'outil en main : jamais les deux à la fois.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outils|Entrees")
	TObjectPtr<UInputAction> ActionAllumerOutil;

	/**
	 * T007 : touche E pour l'interaction Utiliser (bouton « S'echapper » ; T009 : housse,
	 * et Decrocher sur un corps cloue). Regler sur
	 * IA_Essuyer : la meme touche sert a Nettoyer et a Utiliser, la cible visee decide
	 * (une preuve n'autorise pas Utiliser, le bouton n'autorise pas Wipe). Liee en C++,
	 * sortie Started, A COTE du bloc Essuyer du graphe, qui ne change pas.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Entrees")
	TObjectPtr<UInputAction> ActionUtiliser;

	/**
	 * Chrono en haut de l'ecran (WBP_HudMission, enfant de UWidgetHudMission), cree
	 * par le C++ quand le joueur prend le controle, comme la ceinture. Vide = pas de chrono.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Interface")
	TSubclassOf<UWidgetHudMission> ClasseWidgetHudMission;

	/**
	 * Ecran de fin (WBP_Resultat, enfant de UWidgetResultat), affiche a la fin de la
	 * mission (jeu en pause, curseur visible). Vide = pas d'ecran (Warning a la fin).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mission|Interface")
	TSubclassOf<UWidgetResultat> ClasseWidgetResultat;

	/**
	 * T010 : reticule au centre de l'ecran (UWidgetReticule, dessine par le C++), cree
	 * avec la ceinture et cache a la fin de la mission. Par defaut la classe C++ elle-meme ;
	 * un Widget Blueprint enfant permet de changer taille et couleurs. Vide = pas de reticule.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Interface")
	TSubclassOf<UWidgetReticule> ClasseWidgetReticule;

	APersonnageNettoyeur();

	/**
	 * Aiguillage de la molette (T006, une seule fonction) : en mode lancer armé, règle
	 * la puissance (UInteractionComponent::AjusterPuissanceLancer, inchangée) ; sinon, si
	 * un objet est tenu (Grab ou Pull), le fait tourner autour de la verticale (D036,
	 * UInteractionComponent::TournerObjetTenu) ; sinon change d'outil en main (cran vers le
	 * haut = emplacement précédent, vers le bas = suivant). ValeurMolette : +1 / -1 par cran.
	 */
	UFUNCTION(BlueprintCallable, Category = "Outils")
	void UtiliserMolette(float ValeurMolette);

	/**
	 * D039 : le joueur s'échappe pendant une vraie ronde et quitte la maison. Lâche l'objet
	 * tenu et coupe la visée (UInteractionComponent::DesactiverVisee), s'immobilise (plus de
	 * gravité), coupe ses touches, ses collisions, se cache, et cache le réticule et la
	 * ceinture (la vue passe en troisième personne derrière un policier). Le HUD de mission
	 * reste (« La police inspecte… »). Appelée par UMissionSubsystem ; ce que le joueur
	 * portait est caché par la mission elle-même.
	 */
	UFUNCTION(BlueprintCallable, Category = "Mission")
	void QuitterMaison();

protected:
	/** Refuse le saut tant qu'un objet est tenu. */
	virtual bool CanJumpInternal_Implementation() const override;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Appelée quand un contrôleur prend (ou quitte) le personnage : crée la barre si besoin. */
	virtual void NotifyControllerChanged() override;

	/** Branche les touches des outils (F, G, 1 à 4, molette) sur les fonctions C++. */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	/** Barre de la ceinture affichée à l'écran (nullptr tant qu'elle n'est pas créée). */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetCeinture> WidgetCeinture;

	/** Crée WidgetCeinture et l'ajoute à l'écran, une seule fois, pour un joueur local. */
	void CreerWidgetCeinture();

	/** Chrono à l'écran (nullptr tant qu'il n'est pas créé). */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetHudMission> WidgetHudMission;

	/** T010 : réticule à l'écran (nullptr tant qu'il n'est pas créé). */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetReticule> WidgetReticule;

	/** Crée WidgetReticule et l'ajoute à l'écran, une seule fois, pour un joueur local. */
	void CreerWidgetReticule();

	/** Écran de résultat (nullptr tant que la mission n'est pas finie). */
	UPROPERTY(Transient)
	TObjectPtr<UWidgetResultat> WidgetResultat;

	/**
	 * Interface du joueur local (T007) : ceinture, chrono, et entrées « jeu seulement »
	 * (curseur caché). Appelée au BeginPlay et à la prise de contrôle.
	 */
	void PreparerInterfaceJoueur();

	/** Crée WidgetHudMission et l'ajoute à l'écran, une seule fois, pour un joueur local. */
	void CreerWidgetHudMission();

	/**
	 * Abonnée à UMissionSubsystem::OnMissionTerminee : lâche l'objet tenu, affiche
	 * l'écran de résultat, met le jeu en pause, montre le curseur, entrées UI seulement.
	 */
	UFUNCTION()
	void GererFinMission(const FResultatMission& Resultat);

	// Fonctions appelées par les touches (voir SetupPlayerInputComponent).
	void EntreeRamasserOutil();
	void EntreeLacherOutil();
	void EntreeEmplacement(int32 Index);
	void EntreeMolette(const FInputActionValue& Valeur);
	void EntreeAllumerOutil();

	/**
	 * Touche E (T007, T009) : selon la cible visée et son profil, Utiliser (bouton
	 * S'échapper, housse : ouvrir / fermer) ou Décrocher (corps cloué, pied-de-biche).
	 */
	void EntreeUtiliser();

	/** T009 : abonnée à UInteractionComponent::OnPullRefuse : corps cloué -> « Il est cloué au sol ». */
	UFUNCTION()
	void GererPullRefuse(AActor* Cible);
};
