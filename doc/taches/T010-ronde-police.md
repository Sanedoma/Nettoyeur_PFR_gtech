# T010 — Ronde de police

**Statut :** En cours (gameplay-cpp)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T010-ronde-police`, depuis `tache/T009-corps-housse` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §9 (inspection) ; D024, D025, D026, D031
**Dépend de :** T007 (point d'accroche `LancerRonde` / `TerminerRonde` / `SignalerArrestation`), T009

## Objectif
Remplacer la ronde **simulée** de T007 par de **vrais policiers** qui marchent dans la maison et regardent autour d'eux :
- une preuve qu'ils **voient** compte dans le score final ;
- s'ils **voient le joueur**, c'est l'échec (arrestation) ;
- quand ils ont fini leur chemin, la mission se termine.

## Règles (D031, orchestrateur)

### Déroulement
- **Arrivée de la police.**
  - Fin du chrono → phase `Ronde` → les policiers du niveau **apparaissent** à leur point de départ (l'entrée de la maison) et commencent leur chemin.
  - Le joueur est **toujours dans la maison** pendant la ronde. Il peut :
    - continuer à nettoyer ;
    - se cacher derrière les murs ;
    - ou appuyer sur le bouton **S'échapper**.
- **S'échapper pendant la ronde.** Le reste de la ronde est **simulé** (règle T007) : chaque preuve Active, visible et non emportée est vue. La raison de fin est `Echappe`.
  - S'échapper **avant** la ronde : ronde simulée entière, comme en T007.
- **Fin de la ronde.** Quand **tous** les policiers ont fini leur chemin, `TerminerRonde()` est appelé et la raison de fin est `RondeTerminee`.
- **Niveau sans policiers.** Si le niveau n'a **aucun** policier, la ronde reste simulée (comportement T007). Les tests existants continuent de marcher.

### Les policiers
- **Acteur.** `APolicier` est un pion simple.
  - L'apparence est faite de formes de base bleues réglées dans le Blueprint : corps, tête, « casquette » qui montre la direction du regard.
  - Le pion n'a **pas d'IA ni de NavMesh** au MVP.
- **Chemin.** Le policier suit un chemin de points placés à la main : `ACheminRonde`, une liste de points modifiables dans le viewport ou une spline (à choisir et justifier). Il se déplace en ligne droite d'un point à l'autre, à vitesse constante :
  - `VitesseMarche`, défaut 150 cm/s ;
  - au sol, sans traverser les objets : un simple balayage (*sweep*) suffit. Si quelque chose bloque, il attend puis repart ; pas de pathfinding.
- **Arrêt aux points.** À chaque point marqué « arrêt », il s'arrête `DureeArret` secondes (défaut 3) et **balaie la pièce du regard** : rotation gauche-droite de ±`AngleBalayage`, défaut 60°.
- **Plusieurs policiers.** Chaque policier a son propre chemin (1 ou 2 policiers au MVP).

### Le regard (les rayons)
- **Rythme.** Toutes les `IntervalleRegard` secondes (défaut 0,2), le policier regarde dans un **cône** : demi-angle `DemiAngleVision` défaut 45°, portée `PorteeVision` défaut 1500 cm, depuis ses yeux.
- **Preuves.** Pour chaque preuve qui `PeutEtreVueParPolice()` (Active, visibilité Directe, ni évacuée ni emportée) et qui est dans le cône, il lance **des rayons** (*line traces*) vers elle. Si **un** rayon arrive sans obstacle, elle est **vue** : `MarquerVueParPolice()`, avec l'intensité figée (T007).
  - Pour une tache plate au sol, viser un point légèrement au-dessus de la surface, pour que le sol ne bloque pas le rayon.
  - Pour une preuve **dans la housse** : on vise la **housse**, son acteur parent (D029 : la housse pleine dans la maison est vue).
  - Les preuves en UV seulement ne sont **jamais** vues (règle existante).
- **Joueur.** Le même test se fait sur le **joueur** : deux rayons, vers la tête et vers le centre. Joueur vu → `SignalerArrestation()` → échec, raison `Arrete`, et la mission se termine **tout de suite**.
  - Petite tolérance réglable : il faut être vu pendant `TempsAvantArrestation` secondes d'affilée (défaut 0,5 s), pour qu'un simple coin d'écran ne suffise pas.
- **Ce qui n'est pas géré au MVP.** Pas de lumière ni d'ombre : on voit tout ce qui n'est pas masqué, la lampe UV restant à part. Pas de bruit, pas de poursuite.
- **Debug.** Commande et option `bAfficherDebugVision` qui dessinent le cône et les rayons (vert : libre, rouge : bloqué).

### Bilan
Aucun changement de formule : le score final reste celui de T007, calculé sur les preuves vues par la police. Une preuve que les policiers **ne voient pas** pendant leur ronde, parce qu'elle est cachée derrière un mur ou hors de leur chemin, **n'est pas vue** : c'est tout l'intérêt de la vraie ronde. Elle compte dans « Restantes », c'est-à-dire laissée dans la maison mais non vue.

## Travail attendu

### `gameplay-cpp`
1. `APolicier`, `ACheminRonde`, et la vision (rayons, cône, tolérance joueur).
2. **Brancher sur `UMissionSubsystem`.**
   - `LancerRonde()` fait apparaître ou active les policiers du niveau ; s'il n'y en a pas, il garde la ronde simulée.
   - Les policiers terminent la ronde avec `TerminerRonde()`. Un joueur vu déclenche `SignalerArrestation()`. S'échapper pendant la ronde simule le reste.
   - Utiliser une **source unique** pour la règle « porté par le joueur » (`EstPorteParJoueur`, D028/D030) : ce que le joueur porte pendant la ronde n'est **pas** vu à part. Le joueur lui-même peut être vu, et cela suffit.
3. **Policiers placés dans le niveau, cachés jusqu'à la ronde**, ou **apparaissant** à la ronde : choisir le plus simple et le justifier. Le level designer doit pouvoir placer chemin et départ dans le viewport.
4. **Commandes console** (hors Shipping) :
   - `Nettoyeur.Ronde.Etat` (policiers, point courant, preuves vues) ;
   - `Nettoyeur.Ronde.Debug 0|1` ;
   - `Nettoyeur.Ronde.Vitesse <x>` (accélérer les tests).
5. **HUD.** Pendant la ronde, le HUD de mission affiche « La police inspecte… » à la place du chrono : un texte par le C++, sans nouveau widget si possible.
6. **Documentation.**
   - Journal avec « Pièges / gestes clés ».
   - Notions : *line trace* et canaux, produit scalaire pour le cône, interpolation de rotation, *sweep*… si elles sont nouvelles.
   - **Procédure éditeur** pas à pas pour `editeur-contenu`. Les gestes non scriptables vont clic par clic pour le **développeur**.
   - **Procédure de test QA** avec valeurs attendues.
   - Statut : « Code écrit, à compiler ».

### `editeur-contenu`
- **`BP_Policier`** : formes bleues, avec la direction du regard visible.
- **Dans `Lvl_FirstPerson`**, niveau de mission jusqu'à T011 :
  - **un** policier avec un chemin qui fait le tour de la plate-forme et passe près des preuves ;
  - au moins **une preuve masquée** derrière un obstacle (mur ou caisse) qu'il ne doit pas voir ;
  - un endroit où le joueur peut se cacher.
- **Durée de la ronde de test** : environ 30 à 60 s, avec `DA_Mission_Maison` inchangé.

## Fichiers et assets autorisés
- **Code :** `Source/Nettoyeur/Police/*` (nouveau), `Source/Nettoyeur/Mission/*`, `Source/Nettoyeur/Evidence/*` (si une aide à la visée des preuves est nécessaire), `PersonnageNettoyeur.*` (si besoin pour la cible « joueur »).
- **Contenu :** `Content/Nettoyeur/Police/*` (nouveau), `Content/Nettoyeur/Mission/*`, `Lvl_FirstPerson`.

## Hors périmètre
- IA, NavMesh, poursuite, bruit, lumière et ombres.
- Animations et modèles Blender du policier (piste art).
- La maison (T011) et le packaging (T012).

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] Fin du chrono : le policier apparaît, suit son chemin, s'arrête et balaie aux points d'arrêt. Le HUD affiche « La police inspecte… ».
- [ ] Une preuve visible sur son chemin est **vue** (log + `Ronde.Etat`). Une preuve **masquée** par un obstacle ne l'est **pas**. Une preuve UV n'est jamais vue. La housse pleine dans la maison est vue.
- [ ] Joueur dans le cône sans obstacle pendant au moins 0,5 s → **échec** `Arrete` immédiat. Joueur caché derrière un obstacle → pas d'échec.
- [ ] Fin du chemin → écran de résultat, raison `RondeTerminee`. Le bilan correspond à ce que le policier a réellement vu (calcul dans le rapport QA).
- [ ] S'échapper pendant la ronde → reste simulé, raison `Echappe`. Niveau sans policier → ronde simulée comme en T007.
- [ ] Debug : cône et rayons visibles.
- [ ] Aucune régression : nettoyage, outils, Grab, Pull, lancer, mission, zone Dehors, corps, housse. Le log ne contient aucun Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- **Cas extrêmes à tester** :
  - joueur qui traverse le cône très vite (moins de 0,5 s) ;
  - preuve nettoyée **pendant** la ronde, avant ou après que le policier l'a vue ;
  - housse évacuée pendant la ronde (rien ne doit s'évacuer : phase Ronde, T008) ;
  - policier bloqué par un objet sur son chemin.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
