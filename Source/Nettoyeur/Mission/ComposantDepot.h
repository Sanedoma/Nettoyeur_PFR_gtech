#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "ComposantDepot.generated.h"

class AActor;
class APawn;
class UPrimitiveComponent;

/** Diffuse quand un objet est « depose » dans le volume surveille (voir UComposantDepot). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjetDepose, AActor*, Objet);

/**
 * Mecanique de depot partagee (T009, extraite de AZoneDehors de T008) : surveille
 * un volume (une boite en Trigger) et previent son proprietaire, par OnObjetDepose,
 * quand un objet y est DEPOSE, c'est-a-dire :
 *   - il entre dans le volume sans etre porte par le joueur (lance, pousse, tombe) ;
 *   - ou il y est entre en etant porte (Grab / Pull) et il y est RELACHE ou LANCE.
 * C'est le proprietaire qui decide quoi faire de l'objet (la zone Dehors l'evacue,
 * la housse le range) : ce composant ne connait ni les preuves, ni les regles.
 *
 * Deux cas concrets l'utilisent (GDD §10.2) : AZoneDehors et AHousse.
 * Pas de Tick : evenement d'entree, examen differe (SetTimerForNextTick), et une
 * minuterie courte seulement tant qu'un objet porte est dans le volume.
 *
 * Usage : dans le constructeur du proprietaire, creer le composant et lui donner
 * son volume (DefinirVolume) ; au BeginPlay du proprietaire, s'abonner a OnObjetDepose.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NETTOYEUR_API UComposantDepot : public UActorComponent
{
	GENERATED_BODY()

public:
	UComposantDepot();

	/**
	 * Delai entre deux verifications d'un objet PORTE dans le volume (s) : temps
	 * maximal entre le relachement (ou le lancer) dans le volume et le depot.
	 * La minuterie ne tourne que tant qu'un objet porte est dans le volume.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Depot",
		meta = (ClampMin = "0.05", ClampMax = "2.0", Units = "s"))
	float IntervalleVerification = 0.2f;

	/** Vrai = au debut de la partie, examine aussi les objets deja poses dans le volume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Depot")
	bool bExaminerAuDepart = true;

	/** Diffuse pour chaque objet depose (le proprietaire applique ses regles). */
	UPROPERTY(BlueprintAssignable, Category = "Depot")
	FOnObjetDepose OnObjetDepose;

	/**
	 * Volume a surveiller (boite en Trigger du proprietaire). A appeler dans le
	 * constructeur du proprietaire ET au debut de son BeginPlay, avant Super::BeginPlay
	 * (le BeginPlay de ce composant s'abonne au volume : il doit deja le connaitre).
	 */
	void DefinirVolume(UPrimitiveComponent* NouveauVolume);

	/** Volume surveille (nullptr si DefinirVolume n'a pas ete appele). */
	UPrimitiveComponent* GetVolume() const { return Volume; }

	/**
	 * Examine maintenant tous les objets qui sont DEJA dans le volume (ils n'enverront
	 * pas de nouvel evenement d'entree). Ex. : la housse qu'on rouvre sur une partie.
	 */
	UFUNCTION(BlueprintCallable, Category = "Depot")
	void ExaminerObjetsPresents();

	/**
	 * Fait sortir un acteur du jeu SANS le detruire (choix T008) : physique coupee,
	 * puis collision coupee, puis cache. L'acteur reste en memoire : sa preuve reste
	 * dans le registre. Utilise par la zone Dehors (evacuer) et la housse (ranger).
	 */
	static void CacherActeur(AActor* Acteur);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Volume surveille (composant du meme acteur), donne par DefinirVolume. */
	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> Volume;

	/** Objets entres pendant cette image, examines au prochain passage des minuteries. */
	TArray<TWeakObjectPtr<AActor>> EntreesAExaminer;

	/** Objets entres en etant portes : on attend qu'ils soient relaches dans le volume. */
	TArray<TWeakObjectPtr<AActor>> ObjetsTenus;

	/** Minuterie qui surveille ObjetsTenus (active seulement si la liste n'est pas vide). */
	FTimerHandle MinuterieObjetsTenus;

	/** Abonnee a Volume->OnComponentBeginOverlap : quelque chose entre. */
	UFUNCTION()
	void GererEntree(UPrimitiveComponent* ComposantVolume, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
		int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage);

	/** Prochain passage des minuteries apres une entree : examine EntreesAExaminer. */
	void ExaminerEntrees();

	/** Un objet est dans le volume : mis en attente s'il est porte, sinon depose. */
	void ExaminerObjet(AActor* Acteur);

	/** Minuterie : un objet porte est-il sorti du volume, ou a-t-il ete relache dedans ? */
	void VerifierObjetsTenus();

	/** Vrai si l'acteur peut etre depose : pas un pion, pas le proprietaire, pas deja attache a lui. */
	bool EstCandidat(const AActor* Acteur) const;

	/** Le pion du joueur (nullptr s'il n'y en a pas). */
	APawn* GetJoueur() const;
};
