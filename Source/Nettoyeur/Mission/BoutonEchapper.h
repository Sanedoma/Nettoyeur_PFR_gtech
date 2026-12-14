#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BoutonEchapper.generated.h"

class UInteractionProfileComponent;
class UStaticMeshComponent;

/**
 * Bouton « S'echapper » pose au point de depart (T007, D024) : le joueur le vise
 * et appuie sur E pour terminer la mission plus tot (UMissionSubsystem::Echapper :
 * la ronde se joue sans lui, puis l'ecran de resultat s'affiche).
 *
 * Il passe par le systeme d'interaction existant : son profil autorise
 * l'interaction Utiliser (ajoutee par le constructeur), le prompt affiche
 * TextePrompt et la touche E (APersonnageNettoyeur::EntreeUtiliser) appelle Utiliser.
 */
UCLASS()
class NETTOYEUR_API ABoutonEchapper : public AActor
{
	GENERATED_BODY()

public:
	ABoutonEchapper();

	/** Forme du bouton, composant racine (cylindre du moteur par defaut, a changer dans le Blueprint). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bouton")
	TObjectPtr<UStaticMeshComponent> MeshBouton;

	/** Interactions autorisees : Utiliser (ajoute par le constructeur). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bouton")
	TObjectPtr<UInteractionProfileComponent> ProfilInteractions;

	/** Ligne du prompt quand on vise le bouton (remplace la ligne « Utiliser » de WBP_Interaction). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bouton")
	FText TextePrompt;

	/**
	 * Appuyer sur le bouton : termine la mission (UMissionSubsystem::Echapper).
	 * Sans effet si aucune mission n'est en cours. Utilisateur = qui appuie (le joueur).
	 */
	UFUNCTION(BlueprintCallable, Category = "Bouton")
	void Utiliser(AActor* Utilisateur);
};
