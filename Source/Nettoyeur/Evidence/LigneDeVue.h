#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;
struct FCollisionQueryParams;

/** Cone de vision ou de lumiere : d'ou il part, vers ou, jusqu'ou, et son ouverture. */
struct FConeDeVue
{
	FVector Origine = FVector::ZeroVector;

	/** Direction centrale, de longueur 1. */
	FVector Direction = FVector::ForwardVector;

	/** Portee (cm). */
	float Portee = 0.0f;

	/** Demi-angle (degres) : 45 = 90 degres d'ouverture en tout. */
	float DemiAngle = 0.0f;
};

/**
 * Test « voit-on cet acteur ? », partage par le regard des policiers (T010) et la
 * lampe UV du joueur (T014). Fonctions simples, sans etat : pas de classe.
 */
namespace LigneDeVue
{
	/**
	 * Deux points a viser sur Cible : le centre de sa forme principale, et un point
	 * MargeAuDessus cm plus haut que son sommet (une tache plate n'est pas cachee par le sol).
	 * Plus un point devant chaque marque ajoutee (APreuveNettoyable::AjouterMarque).
	 */
	TArray<FVector> CalculerPointsVises(const AActor& Cible, float MargeAuDessus);

	/**
	 * Vrai si au moins un des Points est dans le cone et si le rayon (canal Visibility)
	 * qui y mene n'est arrete par rien d'autre que Cible ou ce qui lui est attache.
	 *
	 * ToleranceSurface (cm) : 0 = strict. Plus : un point enfonce de moins que cela sous
	 * la surface touchee compte comme vu. Il en faut un peu pour une empreinte posee a
	 * plat sur un mur : sans collision, le rayon touche le mur et pas l'empreinte.
	 *
	 * DureeDebug (s) : 0 ou plus = dessine les rayons (vert libre, rouge bloque).
	 */
	bool VoitActeur(const UWorld& Monde, const FConeDeVue& Cone, const AActor& Cible,
		const TArray<FVector>& Points, const FCollisionQueryParams& Parametres,
		float ToleranceSurface = 0.0f, float DureeDebug = -1.0f);
}
