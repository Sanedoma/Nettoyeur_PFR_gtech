# A003 — Kit modulaire et blockout de l'appartement de trois pièces

**Statut :** À faire (dépend d'A001 validée ; A002 souhaitable)
**Piste :** Art
**Agents :** `blender-modelisation` → `editeur-contenu` (import + assemblage du niveau) → `qa`
**Branche :** `art/A003-blockout-appartement`
**Étape du GDD :** §11 étape 9 (« construire un appartement gris simple de trois pièces »), §1.4

## Objectif
Un appartement de **trois pièces** jouable en blockout (formes et tailles justes, matériaux gris), construit avec un **kit de pièces modulaires** réutilisables, pour accueillir la première mission.

## Travail attendu
### `blender-modelisation`
1. Proposer au développeur un **plan** de l'appartement (3 pièces : par ex. séjour, cuisine, chambre ou salle de bain ; couloir/entrée) avec dimensions, en image ou schéma coté. **Le plan est validé par le développeur avant de modéliser.**
2. Fixer la grille du kit (pipeline §4, valeur **[À fixer A003]**) et la noter dans `doc/art/pipeline.md` via l'orchestrateur.
3. Modéliser dans `Art/Sources/Architecture/Kit_Appartement.blend` les pièces : `SM_Mur_100`, `SM_Mur_200`, `SM_Mur_300`, `SM_Mur_Porte`, `SM_Mur_Fenetre`, `SM_Sol_200x200`, `SM_Plafond_200x200`, `SM_Porte` (pivot sur la charnière), `SM_Encadrement_Porte` — noms et tailles définitifs selon la grille choisie.
4. Collisions `UCX_` simples, UV pour textures répétées.
5. Export d'un FBX par pièce dans `Art/Export/Architecture/`.

### `editeur-contenu`
1. Importer le kit dans `Content/Nettoyeur/Architecture/`.
2. Assembler l'appartement dans un niveau `L_Appartement01` (nouveau ; `L_Maison01` n'est pas modifié), avec l'aimantation à la grille (**Grid Snap**) réglée sur la grille du kit.
3. Placer un `PlayerStart`, un éclairage de base, et y déplacer pour test une `BP_PreuveNettoyable`, `BP_Seau` et `BP_ObjetPull_Test`.

## Hors périmètre
Mobilier, textures finales, éclairage d'ambiance (agent `rendu`, plus tard), changement de la map par défaut (décision de l'orchestrateur).

## Critères d'acceptation
- [ ] Plan validé par le développeur (date notée).
- [ ] Le joueur passe les portes sans accrocher, ne traverse aucun mur, ne tombe hors du niveau nulle part.
- [ ] Les pièces du kit s'emboîtent sans trou ni chevauchement visible sur la grille.
- [ ] Hauteur sous plafond, largeur des portes et des couloirs crédibles par rapport au joueur (valeurs notées).
- [ ] Nettoyage, Pull et prompt fonctionnent dans `L_Appartement01`.
- [ ] Budget du kit respecté (triangles par pièce notés).
- [ ] Journaux conformes ; le niveau peut être reconstruit à partir de la doc.
