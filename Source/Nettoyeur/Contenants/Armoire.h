#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Armoire.generated.h"

class UBoxComponent;
class UComposantContenant;
class UComposantDepot;
class UInteractionProfileComponent;
class UStaticMeshComponent;

/**
 * L'armoire (T016, D048) : contenant FIXE a deux portes. Pas de physique, pas de Grab :
 * rien ne la deplace. Fermee, elle cache son contenu et bloque le regard.
 * Exterieur 110 (Y) x 74 (X) x 210 cm, interieur 100 x 65 x 200 cm. L'avant est l'axe X ;
 * l'origine est au sol, au milieu.
 *
 * Les portes arretent toujours la visee et le regard, mais ne touchent ni joueur, ni objet,
 * ni policier tant qu'elles bougent ou restent ouvertes. Fermees, elles deviennent
 * solides des que rien n'est dans leur passage.
 */
UCLASS()
class NETTOYEUR_API AArmoire : public AActor
{
	GENERATED_BODY()

public:
	AArmoire();

	/** Encombrement complet, sans collision : support des objets ranges, calcul des sorties. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UBoxComponent> Encombrement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshFond;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshCoteGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshCoteDroit;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshDessus;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshDessous;

	/** Gonds : on tourne le gond, la porte suit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<USceneComponent> GondGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<USceneComponent> GondDroit;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshPorteGauche;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UStaticMeshComponent> MeshPorteDroite;

	/** Volume de depot : l'interieur. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UBoxComponent> ZoneDepot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UComposantDepot> Depot;

	/** Regles, limites et textes de l'armoire. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UComposantContenant> Contenant;

	/** Interaction : Utiliser. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armoire")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Angle des portes ouvertes (degres). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armoire|Portes",
		meta = (ClampMin = "30.0", ClampMax = "170.0", Units = "deg"))
	float AngleOuverture = 100.0f;

	/** Duree du mouvement des portes (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armoire|Portes",
		meta = (ClampMin = "0.05", UIMax = "3.0", Units = "s"))
	float DureeMouvement = 0.5f;

	/** Vrai si les portes sont fermees et arretent joueur et objets. */
	UFUNCTION(BlueprintPure, Category = "Armoire|Portes")
	bool SontPortesSolides() const { return bPortesSolides; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Allume seulement pendant le mouvement des portes. */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** 0 = fermees, 1 = ouvertes. */
	float Ouverture = 0.0f;

	bool bPortesSolides = false;

	FTimerHandle MinuterieSolidite;

	/** Abonnee a Contenant->OnContenantChange : lance le mouvement si l'etat a change. */
	UFUNCTION()
	void GererChangement();

	void PlacerPortes();

	void DefinirPortesSolides(bool bSolides);

	/** Portes fermees : solides si personne ni rien n'est dans l'encadrement, sinon on reessaie. */
	void EssayerPortesSolides();
};
