# A001 — Tester le pipeline Blender → Unreal avec un objet simple (seau)

**Statut :** ✅ Validée par le développeur (2026-12-23)
**Piste :** Art
**Agents :** `blender-modelisation` → `editeur-contenu` (import) → `qa`
**Branche :** `art/A001-test-pipeline`
**Dépendances :** aucune côté code (utilise le profil [Pull] existant). L'import attend que la piste code n'occupe pas l'éditeur (CLAUDE.md §4).
**Étape du GDD :** préparation de l'étape 9 (appartement et objets de mission), §6.2 (objets physiques)

## Objectif
Faire passer **un seul objet** par tout le circuit : modélisation Blender → export FBX → import Unreal → objet physique tirable en jeu. Les réglages qui marchent deviennent la version 1 de `doc/art/pipeline.md`.

## Travail attendu
### `blender-modelisation`
1. Mettre en place l'arborescence `Art/` décrite dans `doc/art/pipeline.md` §2 (dossiers vides avec un `.gitkeep`).
2. Créer `Art/Sources/Props/SM_Seau.blend` : seau d'environ **0,30 m de haut, 0,30 m de diamètre**, anse simple, pivot au centre de la base, budget « objet moyen » de la charte.
3. Deux collisions `UCX_SM_Seau_00` (corps) et éventuellement `_01` (anse) — ou une seule si suffisant.
4. UV propres ; **pas de texture finale** dans cette tâche : un matériau Blender nommé `MI_Seau` de couleur unie suffit.
5. Créer les préréglages d'export `Nettoyeur_SM` (pipeline §7) et exporter `Art/Export/Props/SM_Seau.fbx`.
6. Documenter chaque étape Blender comme un humain la ferait (CONVENTION §2, exemple Blender).

### `editeur-contenu`
1. Importer `SM_Seau.fbx` dans `Content/Nettoyeur/Props/` avec les réglages du pipeline §8.
2. Vérifier : dimensions (~30 × 30 × 30 cm), orientation (anse dans le bon sens, objet debout), collision simple visible, aucun avertissement d'import.
3. Créer `BP_Seau` (Blueprint enfant d'`Actor` avec `StaticMeshComponent` racine qui simule la physique + `InteractionProfileComponent` avec [Pull]) en suivant le modèle de `BP_ObjetPull_Test`, et le placer dans `Lvl_FirstPerson`.
4. Décider avec l'orchestrateur : **Nanite activé ou non** pour ce type d'objet (noter le choix et la raison).

### Corrections du pipeline
Si l'objet arrive mal orienté, à la mauvaise taille ou avec des normales fausses, l'agent concerné **corrige le réglage**, documente l'essai et le résultat, et propose la modification de `doc/art/pipeline.md` à l'orchestrateur (qui l'applique et retire les mentions **[À valider A001]** confirmées).

## Fichiers / assets autorisés
`Art/` (arborescence + `SM_Seau.blend`, `SM_Seau.fbx`), `Content/Nettoyeur/Props/SM_Seau`, `Content/Nettoyeur/Props/BP_Seau`, `Lvl_FirstPerson` (placement uniquement), `.gitattributes` / `.gitignore` seulement si un format manque.

## Critères d'acceptation
- [x] `SM_Seau.blend` respecte la checklist du pipeline §10 (valeurs mesurées notées dans le journal).
- [x] Le `.blend` et le `.fbx` sont suivis par Git LFS (`git lfs ls-files` les liste).
- [x] Dans Unreal, `SM_Seau` mesure environ 30 cm, est debout, l'avant dans la direction attendue.
- [x] La collision simple est présente et correspond à la forme ; le seau tombe et roule de façon crédible.
- [x] En jeu : viser le seau affiche « R (maintenir) : Tirer » ; R maintenu le fait glisser au sol ; relâcher le lâche.
- [x] Non-régression : nettoyage, Pull de `BP_ObjetPull_Test`, prompt inchangés.
- [x] `doc/art/pipeline.md` passe en version 1 (réglages confirmés ou corrigés).
- [x] Journaux conformes à `doc/CONVENTION.md` (sections Blender et export/import complètes).

## Réalisation blender-modelisation
_2026-12-22 — détail dans `doc/agents/blender-modelisation.md`, entrée A001._

- **Livré :** `Art/Sources/Props/SM_Seau.blend` et `Art/Export/Props/SM_Seau.fbx` (préréglage `Nettoyeur_SM`, sans écart au pipeline).
- **Mesuré dans le FBX réimporté dans Blender :** 30,0 × 30,1 × 30,0 cm, 1 480 triangles, 1 UV, 1 matériau (`MI_Seau`), pivot au centre de la base.
- **Collision :** une seule, `UCX_SM_Seau_00` (tronc de cône plein, 60 triangles). Rien ne peut donc entrer dans le seau.
- **Avant de l'objet :** le côté où l'anse est rabattue (−Y dans Blender).

**À vérifier par l'importeur** (cible `Content/Nettoyeur/Props/`, réglages du pipeline §8, *Generate Missing Collision* décoché)
1. Un seul Static Mesh `SM_Seau` est créé ; `UCX_SM_Seau_00` ne devient pas un mesh visible.
2. Approx Size ≈ 30 × 30 × 30 cm, 1 480 triangles, seau debout, bas à Z = 0.
3. **Direction de l'anse :** noter l'axe exact (+X, −X, +Y ou −Y). Le pipeline attend +X, ce n'est pas confirmé, et l'import de J001 laisse penser que ce sera l'axe Y. Si ce n'est pas +X, le signaler avant de corriger.
4. Collision simple : **une** forme convexe qui suit le corps. L'anse dépasse de 14 mm au plus, c'est voulu.
5. Ombrage : paroi et anse lisses, angles nets au rebord et au fond, intérieur visible (pas de trou).
6. Aucun avertissement d'import.
7. En jeu : le seau glisse, bascule et roule sans trembler ; regarder s'il est gênant que la poignée entre un peu dans le sol quand il est couché dessus.

## Réalisation editeur-contenu
_2026-12-22 — détail dans `doc/agents/editeur-contenu.md`, entrée A001._

- **Livré :** `SM_Seau` et `BP_Seau` dans `Content/Nettoyeur/Props/` ; un `BP_Seau` dans `Lvl_FirstPerson` en (50 ; −190 ; 211).
- **Mesuré dans Unreal :** 30,1 × 30,0 × 30,0 cm, pivot au centre de la base, 1 480 triangles, 1 UV, 1 emplacement `MI_Seau`, 1 collision convexe, aucun avertissement d'import.
- **Orientation : l'avant est sur +X**, avec *Offset Rotation* = −90° en lacet et *Force Front X Axis* décoché (D044). Sans réglage, il arrive sur +Y.
- **Réimport vérifié :** après relecture depuis le disque, deux réimports simples donnent le même résultat, sans rotation cumulée. Matériau, collision, normales et `BP_Seau` sont conservés.
- **Pourquoi pas *Force Front X Axis* :** même résultat au premier import, mais la case n'est pas mémorisée dans l'asset ; un réimport simple a remis l'avant sur +Y.
- **`BP_Seau` :** mesh en racine, *Simulate Physics*, masse 1,2 kg, profil [Pull]. Collision **Custom** : comme *PhysicsActor*, mais **Pawn = Ignore** ; *Can Character Step Up On* = No.
- **Réglages d'import hors pipeline :** *Import Collisions* coché avec repli *None* ; *Recompute Normals* décoché (coché, les arêtes nettes sont perdues).
- **Nanite :** désactivé (D044).
- **Matériau :** `MI_Corps_Metal` (gris uni existant), provisoire.

**À vérifier par `qa`**
1. Mesures ci-dessus, dans l'éditeur de `SM_Seau`.
2. Critère « l'avant dans la direction attendue » : la poignée doit être du côté **+X**. La contrôler aussi après un réimport.
3. En jeu, **à la main et à vitesse normale** (mes essais étaient ralentis et pilotés par script) : prompt, glisser, lâcher, bascule, roulement.
4. Pas essayé : contre un mur, une marche, au bord du vide ; **Reimport** par le menu, à la souris.
5. Seau couché sur l'anse : la poignée entre de 14 mm dans le sol. Gênant ou non ?
6. Non-régression : nettoyage d'une tache et Pull de `BP_ObjetPull_Test` (un essai de chaque, réussi).

## Retour QA
_2026-12-22 — détail dans `doc/agents/qa.md`._

**D1 (à corriger par `editeur-contenu`) :** quand le joueur marche dans le seau, ou le tire en avançant contre un mur ou un rebord, le seau peut traverser le décor (contre un mur : 7 essais sur 7 à 60 images/s). `BP_Seau` bloque la capsule du joueur. Avec la réponse de collision **Pawn = Ignore**, comme les outils et la housse (D037) : 0 traversée sur 63 essais.

**Correction de D1 (`editeur-contenu`, 2026-12-22) :** **Pawn = Ignore** dans `BP_Seau` ; l'acteur placé en hérite. Contrôle court en Play : joueur passé à travers le seau 3 fois sur 3 sans le bouger ; seau tiré en avançant contre `Mur_Cachette` 3 fois, 0 traversée. À confirmer par `qa` à 30, 60 et 120 images/s.

**Contre-vérification (2026-12-22) : D1 corrigé.** 0 traversée sur 63 essais avec le Blueprint enregistré, à 30, 60 et 120 images/s.

## Tests du développeur

**Dans Unreal**, niveau `Lvl_FirstPerson` :
1. Ouvre `SM_Seau` (`Content/Nettoyeur/Props`). Il est debout, mesure environ 30 cm, et sa poignée est du côté de la flèche rouge (X). Affiche la collision simple : une forme pleine suit le seau.
2. **Play**, vise le seau : « R (maintenir) : Tirer ». Maintiens **R**, recule, tourne : il glisse derrière toi. Relâche : il se pose.
3. Tire-le jusqu'à `Mur_Cachette` et continue d'avancer contre le mur : il reste de ton côté.
4. Tire-le par-dessus le bord du disque central (10 cm), dans les deux sens : il ne passe pas sous le sol.
5. Marche droit dans le seau, plusieurs fois : tu passes **à travers**, il ne bouge pas. C'est voulu (D045), comme pour les outils et la housse.
6. Nettoie une tache avec l'éponge et tire le cube `BP_ObjetPull_Test` : comme avant.
7. Hors Play, clic droit sur `SM_Seau` → **Reimport** : la poignée reste vers X. Ferme sans enregistrer.

**Dans Blender**, `Art/Sources/Props/SM_Seau.blend` :
8. Tourne autour du seau : rebord épais, intérieur visible, anse rabattue vers l'avant (−Y). Superpositions → **Orientation des faces** : tout l'extérieur est bleu.

## Fil pédagogique
- **Ce que le joueur voit :** un seau bleu-gris est posé dans le niveau de test. On le vise, on le tire avec R, il glisse et se pose. C'est le premier objet du jeu fabriqué dans Blender de bout en bout.
- **L'idée en mots simples :** Blender est l'atelier où l'on fabrique le seau, Unreal est la scène de théâtre où l'on joue avec. Entre les deux, on l'envoie dans un carton (le fichier FBX). Il faut coller la bonne étiquette dessus : sa taille, où est l'avant, et une forme simple et invisible qui dit à la physique où il commence et où il s'arrête.
- **Ce qu'on apprend :** créer un objet rond avec la vrille ; déplier un objet (UV) ; garder des arêtes nettes ; dessiner une collision `UCX_` ; exporter en FBX avec un préréglage ; importer dans Unreal et contrôler taille, orientation et collision ; réimporter après une modification. Voir `doc/notions.md` et `doc/art/pipeline.md`.
- **Étapes à refaire :** 1) régler Blender en mètres ; 2) dessiner le profil du seau et le faire tourner ; 3) ajouter l'anse, rabattue vers l'avant comme repère ; 4) déplier les UV ; 5) créer `UCX_SM_Seau_00` ; 6) exporter ; 7) importer avec les réglages du pipeline §8 ; 8) créer `BP_Seau` avec la physique et l'interaction Tirer ; 9) l'essayer en jeu. Détail : journaux `blender-modelisation.md` et `editeur-contenu.md`, entrées A001.
- **Pièges rencontrés :**
  - Le seau arrivait tourné d'un quart de tour. Un premier réglage corrigeait le problème, mais Unreal ne le gardait pas en mémoire : au réimport suivant, l'erreur revenait. Leçon : essayer aussi la deuxième fois, pas seulement la première.
  - Unreal effaçait les arêtes nettes de Blender (*Recompute Normals*).
  - Le joueur poussait le seau, trop léger, à travers les murs. Le joueur passe maintenant à travers le seau (D045).
- **Pour aller plus loin :** change la forme du seau dans Blender (plus haut, plus évasé), réexporte et réimporte : l'objet du jeu se met à jour tout seul. Ou fabrique une bassine avec la même méthode.
