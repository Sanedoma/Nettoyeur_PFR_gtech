# T008 — Accroupissement

**Statut :** À faire (indépendante ; placée après T007 pour ne pas ouvrir deux tâches code en même temps)
**Agents :** `gameplay-cpp` (fonction), `editeur-contenu` (input)
**Branche :** `tache/T008-accroupissement`
**Étape du GDD :** §2.1 Version A (« déplacement FPS, regard et accroupissement »), §11 étape 2 point 3

## Objectif
Le joueur peut s'accroupir pour atteindre les preuves basses et passer sous des obstacles.

## Travail attendu
1. `APersonnageNettoyeur` : `bCanCrouch` activé, fonctions `BasculerAccroupi()` (ou appui/relâchement, choix documenté), hauteur de capsule accroupie réglable, transition de caméra lissée.
2. `IA_Accroupir` sur **Ctrl gauche** (vérifier les conflits) dans `IMC_Default`, relié dans `BP_FirstPersonCharacter` (graphe décrit nœud par nœud).
3. Pas de relevé possible sous un plafond bas (comportement natif de `UCharacterMovementComponent` vérifié).

## Critères d'acceptation
- [ ] Ctrl accroupit, la caméra descend sans à-coup.
- [ ] On ne peut pas se relever sous un obstacle bas.
- [ ] Essuyer, Grab, Pull marchent accroupi ; la visée part bien de la caméra baissée.
- [ ] Journal conforme (notions : `Crouch()`, capsule, `BaseEyeHeight`).
