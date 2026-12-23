# Journal — blender-modelisation

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

## A001 — Seau (test du pipeline) — 2026-12-22

**Objectif :** fournir un premier objet physique complet (mesh, UV, collision, FBX) pour tester le circuit Blender → Unreal. En jeu, le joueur le tirera au sol (profil [Pull]).
**Étape du GDD :** préparation de l'étape 9, §6.2 (objets physiques).
**Branche :** `art/A001-test-pipeline` (worktree `Nettoyeur_art`).
**Logiciel :** Blender 5.3.0 en français, piloté par le MCP Blender (add-on 2.0, laissé tel quel). Le mesh a été construit par script ; le §4 donne les gestes manuels équivalents, avec les mêmes cotes. Je n'ai pas rejoué ces gestes à la souris : le résultat manuel peut différer dans le détail (ordre des sommets, disposition des îlots UV).

### 1. Fichiers créés / modifiés
- `Art/Sources/Props/SM_Seau.blend` — créé — la source : `SM_Seau`, `UCX_SM_Seau_00`, matériau `MI_Seau`.
- `Art/Export/Props/SM_Seau.fbx` — créé — l'export pour Unreal (52 268 octets).
- `doc/agents/blender-modelisation.md`, `doc/notions.md`, `doc/taches/A001-test-pipeline-seau.md` — modifiés — documentation.
- L'arborescence `Art/` existait déjà (J001) : rien à créer. Les fichiers `SM_TacheSang*` n'ont pas été touchés.

### 2. Construction (le « pourquoi »)
Aucun code C++.
- **Anse rabattue vers l'avant (−Y), 25° sous l'horizontale.** Relevée, elle porterait l'objet à environ 43 cm de haut et gênerait la physique. Rabattue, le seau tient dans 30 × 30 × 30 cm. Elle sert aussi de **repère d'orientation** : sans elle, un seau est identique de tous les côtés et on ne pourrait pas contrôler l'avant dans Unreal.
- **Paroi avec une vraie épaisseur (environ 3 mm).** Unreal n'affiche par défaut que le côté avant d'une face : une paroi simple serait invisible vue de l'intérieur.
- **Fond en retrait de 3 mm**, posé sur un anneau à Z = 0, comme un vrai seau.
- **Pièces séparées dans un seul objet** (corps, tige, poignée, 2 oreilles) : elles s'interpénètrent sans être soudées. C'est plus simple et invisible.
- **Une seule collision**, un tronc de cône **plein** à 16 côtés. L'anse n'a pas la sienne. Conséquences acceptées : on ne peut rien mettre *dans* le seau (sa collision est pleine), et la poignée dépasse de la collision de 14 mm au maximum ; couché sur l'avant, le seau l'enfoncera donc un peu dans le sol. Oreilles : 5 mm de dépassement ; reste du corps : 1,7 mm.

> **Notion nouvelle — Vrille (Spin)** <a id="notion-vrille"></a>
> On dessine seulement le **demi-profil** d'un objet rond, puis Blender le fait tourner autour d'un axe, comme l'argile sur un tour de potier. 32 pas sur 360° = un seau à 32 côtés. (Ajoutée à `doc/notions.md`.)

> **Notion nouvelle — Couture UV (seam)** <a id="notion-couture-uv"></a>
> Pour mettre à plat une boîte en carton, on coupe certaines arêtes. Une couture est cette coupe : Blender y sépare le mesh quand il le déplie. Chaque morceau à plat est un **îlot**. On cache les coutures là où on les voit peu (ici à l'arrière et sous le rebord). (Ajoutée à `doc/notions.md`.)

> **Notion nouvelle — Ombrage lisse et arêtes nettes** <a id="notion-aretes-nettes"></a>
> L'**ombrage lisse** adoucit la lumière entre deux faces : un cylindre à 32 côtés paraît rond sans polygone de plus. Une **arête nette** (sharp) interdit cet adoucissement là où l'objet a un vrai angle, par exemple entre le fond et la paroi. (Ajoutée à `doc/notions.md`.)

> **Notion nouvelle — Collision convexe `UCX_`** <a id="notion-collision-convexe"></a>
> Une forme est **convexe** si elle n'a aucun creux : une ficelle tendue entre deux de ses points reste toujours dedans. Le moteur physique calcule très vite les chocs entre formes convexes. On modélise donc une enveloppe simple autour de l'objet ; Unreal la reconnaît à son nom, `UCX_` + nom du mesh + `_00`, et ne l'affiche pas en jeu. (Ajoutée à `doc/notions.md`.)

### 3. Configuration
- Scène → **Unités** : Métrique, échelle 1,0, mètres (déjà en place, vérifié).
- Propriétés → **Sortie** → Cadence : **30 i/s** (pipeline §9 ; sans effet sur un objet fixe).
- Préréglage `Nettoyeur_SM` : il existait depuis J001, relu et utilisé sans modification.

### 4. Étapes dans Blender (comme un humain les ferait)

**4.1 Préparer le fichier**
1. Nouveau fichier **Général**. En **Mode Objet** : `A` (tout sélectionner), `X` → **Supprimer** (cube, lumière, caméra).
2. `Ctrl+Maj+S` (**Fichier → Enregistrer sous**) → `Art/Sources/Props/SM_Seau.blend`.

**4.2 Le corps, à la Vrille** (voir [Vrille](#notion-vrille))
1. `Maj+C` (curseur 3D à l'origine). `Maj+A` → **Maillage → Plan**. `Tab` (**Mode Édition**), `A`, puis `M` → **Fusionner → Au centre** : il reste un seul sommet. Pavé `3` (vue de droite).
2. `N` → onglet **Élément** : donne au sommet la position X = 0 et les valeurs Y et Z du premier point ci-dessous. Puis, pour chaque point suivant : `E` (**Maillage → Extruder**), `Entrée`, et saisis Y et Z.

| # | Y (rayon, m) | Z (m) | Partie |
|---|---|---|---|
| 1 | 0 | 0,003 | centre du dessous |
| 2 | 0,092 | 0,003 | bord du retrait |
| 3 | 0,095 | 0 | anneau d'appui, intérieur |
| 4 | 0,103 | 0 | anneau d'appui, extérieur |
| 5 | 0,106 | 0,003 | bas de la paroi |
| 6 | 0,1425 | 0,286 | haut de la paroi |
| 7 | 0,149 | 0,287 | dessous du rebord |
| 8 | 0,150 | 0,290 | rebord |
| 9 | 0,150 | 0,297 | rebord |
| 10 | 0,148 | 0,300 | dessus du rebord |
| 11 | 0,143 | 0,300 | dessus du rebord |
| 12 | 0,141 | 0,297 | haut de l'intérieur |
| 13 | 0,1039 | 0,011 | bas de l'intérieur |
| 14 | 0,100 | 0,008 | bord du fond |
| 15 | 0 | 0,008 | centre du fond |

3. `A`, puis outil **Vrille (Spin)** dans la barre d'outils à gauche (ou `F3` → « Spin »). Dans **Ajuster la dernière opération** : Pas = **32**, Angle = **360°**, Centre = **0 / 0 / 0**, Axe = **0 / 0 / 1**.
4. `A`, `M` → **Par distance** (0,0001 m) pour souder le début et la fin du tour. `Maj+N` (**Maillage → Normales → Recalculer vers l'extérieur**).
5. `Tab`. Dans l'Outliner, renomme l'objet et son maillage `SM_Seau`.

**4.3 L'anse et sa poignée**
1. Mode Objet, `Maj+A` → **Maillage → Cercle** : Sommets = **48**, Rayon = **0,1465 m**, remplissage **Rien**.
2. `Tab`, pavé `7` (dessus), supprime les sommets de la moitié **+Y** (`X` → **Sommets**) en gardant les deux extrémités sur l'axe X.
3. `A`, avec le pivot sur le **curseur 3D** (`.`) : `S` `Y` `1,0785` ; puis `R` `X` `25` (l'avant descend) ; puis `G` `Z` `0,27`. Contrôle : le point avant doit être à Y = −0,143, Z = 0,203.
4. `Tab`. `Maj+D` puis `Échap` : garde une copie pour la poignée.
5. Sur l'original : **Objet → Convertir → Courbe**. Propriétés → **Données de la courbe** → **Géométrie → Biseau** : Rond, Profondeur = **0,003 m**, Résolution = **2**, **Remplir les extrémités** coché.
6. Sur la copie : en Mode Édition, ne garde que les **7 sommets** du milieu, puis même conversion avec Profondeur = **0,008 m** et Résolution = **4**.
7. Reconvertis les deux : **Objet → Convertir → Maillage**.

**4.4 Les oreilles** (les attaches de l'anse)
1. `Maj+A` → **Maillage → Cylindre** : Sommets = **12**, Rayon = **0,011 m**, Profondeur = **0,011 m**, Position **0,1445 / 0 / 0,27**, Rotation Y = **90°**.
2. `Maj+D`, puis `X` `-0,289` `Entrée` pour l'autre côté.
3. Sélectionne oreilles, tige et poignée, puis le corps **en dernier** ; `Ctrl+J` (**Objet → Joindre**). `Ctrl+A` → **Toutes les transformations**.
4. L'origine doit être en 0 / 0 / 0. Sinon : `Maj+C`, puis clic droit → **Définir l'origine → Origine au curseur 3D**.

**4.5 Lissage** (voir [arêtes nettes](#notion-aretes-nettes))
1. Mode Objet, clic droit → **Ombrage lisse**.
2. `Tab`, `2` (arêtes). **Sélectionner → Sélectionner les arêtes vives** (Select Sharp Edges), angle **50°**, puis **Arête → Marquer comme vive**.
3. `Alt+clic` sur le cercle du bord du fond intérieur (point 14), `Maj+Alt+clic` sur celui du retrait dessous (point 2) → **Arête → Marquer comme vive**. Sinon la lumière bave sur ces deux disques plats.
4. **Piège rencontré :** mon premier seuil, 40°, marquait aussi les arêtes en long de la tige. La tige a 8 côtés, donc 45° entre deux faces : elle paraissait taillée au couteau. À 50°, elle est ronde (536 → 280 arêtes nettes).

**4.6 Dépliage UV** (voir [couture](#notion-couture-uv))
1. Mode Édition, `2`. `Alt+clic` sur les cercles des points **4, 6, 11 et 13**, puis sélectionne à l'arrière (+Y) la ligne verticale du point 4 au point 13 en passant par le rebord. Fais de même pour une ligne en long et les deux bouts de la tige, de la poignée et de chaque oreille.
2. **Arête → Marquer une couture** (menu `Ctrl+E`).
3. `A`, `U` → **Déplier → Basé sur l'angle**.
4. Espace **Édition d'UV**, `A`, **UV → Moyenner l'échelle des îlots**, puis **UV → Empaqueter les îlots** : Rotation cochée, Méthode de marge **Fraction**, Marge **0,008**.

**4.7 Matériau**
Propriétés → **Matériau → Nouveau**, nommé `MI_Seau`. BSDF guidé : Couleur de base **0,10 / 0,20 / 0,27** (bleu-gris désaturé, neutre par rapport aux preuves), Rugosité **0,5**, Métallique **0**. Couleur provisoire : la palette sera fixée en A002.

**4.8 Collision** (voir [collision convexe](#notion-collision-convexe))
1. Mode Objet, `Maj+A` → **Maillage → Cône** : Sommets = **16**, Rayon 1 = **0,109 m**, Rayon 2 = **0,154 m**, Profondeur = **0,30 m**, Position Z = **0,15 m**, Rotation Z = **11,25°** (un plat face à l'avant).
2. `Ctrl+A` → **Toutes les transformations**, puis origine en 0 / 0 / 0 comme en 4.4.
3. Nomme l'objet et son maillage `UCX_SM_Seau_00`. Propriétés → **Objet → Affichage dans la vue → Afficher comme : Filaire**. Aucun matériau.

**4.9 Contrôles** : Superpositions → **Orientation des faces** (rien en rouge à l'extérieur) et **Statistiques** ; `N` → Élément → Dimensions. Puis `Ctrl+S`.

### 4 bis. Export / import
- `Art/Sources/Props/SM_Seau.blend` → `Art/Export/Props/SM_Seau.fbx` → (à faire par `editeur-contenu`) `Content/Nettoyeur/Props/SM_Seau`.
- Gestes : sélectionne `SM_Seau` **et** `UCX_SM_Seau_00`. **Fichier → Exporter → FBX (.fbx)** → Préréglages d'opérateur → `Nettoyeur_SM` → vérifie **Objets sélectionnés**, Avant **−Y**, Haut **Z**, **Échelle d'unité FBX**, Lissage **Face** → **Exporter FBX**.
- Options qui diffèrent de `doc/art/pipeline.md` : aucune.
- Contrôle du FBX, réimporté dans un **second Blender lancé à part**, scène vide :

| Mesure | `SM_Seau` | `UCX_SM_Seau_00` |
|---|---|---|
| Dimensions X × Y × Z | 0,300 × 0,301 × 0,300 m | 0,302 × 0,302 × 0,300 m |
| Z min / max | 0 / 0,300 | 0 / 0,300 |
| Triangles | 1 480 | 60 |
| Position / rotation / échelle | 0 / 0 / 1 | 0 / 0 / 1 |
| UV / matériau | `UVMap` / `MI_Seau` | aucun / aucun |
| Avant | poignée à Y = −0,151, donc −Y | symétrique |

- **À savoir :** le FBX contient deux objets, sans caméra ni lumière. Dans le fichier, chaque objet porte une **rotation de 180° autour de Z**, écrite par l'exporteur à cause de « Avant −Y ». Blender l'annule à la réimportation ; ce contrôle ne dit donc **pas** où sera l'avant dans Unreal.

### 5. Compilation et tests
- Compilation : sans objet.
- Géométrie : 750 sommets, 744 faces, 0 arête ouverte ou non-manifold, 0 sommet en double ; normales sorties sur les 5 pièces (volume signé positif) ; 0 face dégénérée.
- Anse / corps : 3,4 mm de jeu au minimum, pas de traversée hors des oreilles.
- UV : un calque, entre 0,008 et 0,992, 0 pixel de chevauchement (mesuré à 1024²), 54 % de surface utilisée, environ 10 px/cm en 1024².
- Collision : fermée et convexe (vérifié), 32 sommets.
- Non testé : tout ce qui concerne Unreal.

### 6. Git
- Aucun commit (consigne de l'orchestrateur). À committer : les deux fichiers `SM_Seau` et les trois fichiers de doc.
- `git check-attr filter` : `.blend` et `.fbx` → **lfs**. `git lfs ls-files` ne les listera qu'après `git add`.

### 7. Résultat et points ouverts
**Checklist pipeline §10**
- [x] Nom et rangement conformes.
- [x] Dimensions : **0,300 × 0,301 × 0,300 m**.
- [x] Transformations appliquées, pivot au centre de la base (0 / 0 / 0).
- [x] Normales correctes : vérifiées par calcul, pas avec l'overlay.
- [x] Collision `UCX_SM_Seau_00` présente.
- [x] Budget « objet moyen » : **1 480 / 5 000 triangles**, 1 matériau, aucune texture (prévu par la fiche).
- [x] Export avec les valeurs du préréglage `Nettoyeur_SM`.
- [x] Aspect contrôlé dans le viewport : seau bleu-gris, rebord épais, anse rabattue devant. Pas de capture enregistrée dans le dépôt.

**Points ouverts**
- **Orientation dans Unreal : non confirmée.** Le pipeline attend l'avant vers +X. Or J001, exportée avec le même préréglage, est arrivée avec 60 cm en X et 45 cm en Y, comme dans Blender : les axes X et Y n'ont pas été échangés. L'avant du seau risque donc d'arriver sur l'axe **Y**. À mesurer à l'import grâce à l'anse.
- Le préréglage `Nettoyeur_SM` n'existe que dans `%APPDATA%` du développeur, pas dans le dépôt. *(Orchestrateur, 2026-12-22 : une copie est maintenant versionnée dans `Art/Presets/`.)*

## J001 — Tache de sang (Blender) — 2026-11-16

**Objectif :** fournir à Unreal une vraie tache de sang (mesh + textures) et un **masque d'effacement** pour que le nettoyage partiel soit visible : à chaque essuyage, la tache se retire des bords vers le centre.
**Étape du GDD :** §5.3 « Sang statique — flaque sur carrelage — nettoyage », §6 nettoyage partiel, étape 6 du plan.
**Branche :** `tache/J001-tache-de-sang` (aucun commit fait par moi, à la demande de l'orchestrateur).
**Logiciel :** Blender 5.3.0, interface en **français**, piloté par le MCP Blender (protocole 16). Toutes les actions faites par script sont retraduites en gestes ci-dessous.

### 1. Fichiers créés / modifiés
- `Art/` — créé : arborescence complète du pipeline §2 (`Sources/{Props,Mobilier,Architecture,Personnages}`, `Textures`, `Export/{Props,Mobilier,Architecture,Personnages,Animations}`), chaque dossier avec un `.gitkeep` vide pour que Git le conserve.
- `Art/Sources/Props/SM_TacheSang.blend` — créé : la **source** (mesh `SM_TacheSang`, matériau `MI_TacheSang` avec Progression animée, sol d'aperçu `Sol_Apercu`, script texte `generer_textures_TacheSang.py` embarqué).
- `Art/Sources/Props/SM_TacheSang_textures.py` — créé : copie lisible du script de génération des textures (le même que celui embarqué dans le `.blend`), pour pouvoir le relire dans Git.
- `Art/Textures/T_TacheSang_BC.png` — créé : couleur de base, 1024², PNG 8 bits RGB.
- `Art/Textures/T_TacheSang_ORM.png` — créé : R = AO, G = rugosité, B = métal, 1024², PNG 8 bits RGB.
- `Art/Textures/T_TacheSang_Masque.png` — créé : masque d'effacement, 1024², PNG 8 bits **niveaux de gris** (1 canal).
- `Art/Export/Props/SM_TacheSang.fbx` — créé : export pour Unreal (52 Ko).
- `doc/jalons/J001/captures/blender/01_… à 16_….png` — créés : captures du compte rendu (liste en §5).
- Hors dépôt : `%APPDATA%\Blender Foundation\Blender\5.3\scripts\presets\operator\export_scene.fbx\Nettoyeur_SM.py` — préréglage d'export (pipeline §7). Il vit dans la config utilisateur de Blender, pas dans le projet.

### 2. Construction (le « pourquoi »)
- **Une seule surface, sans dessous.** Une tache n'est jamais vue par en dessous : un fond doublerait les triangles pour rien. La surface est donc ouverte (bord libre au sol).
- **Anneaux concentriques.** La flaque est un disque de 48 sommets par anneau, 9 anneaux + un sommet central (éventail de triangles au centre). Chaque goutte : 16 sommets, 4 anneaux + centre. La silhouette irrégulière vient d'une ellipse dont le rayon varie avec l'angle (petites ondulations).
- **Bombé, bords arrondis.** Hauteur d'un anneau : `z = 0,5 mm + (H − 0,5 mm) × √(1 − ρ²)` (ρ = 0 au centre, 1 au bord). Le profil en racine carrée donne un bord qui « tombe » arrondi, comme une goutte réelle. H = 2,8 mm pour la flaque, 1,3 à 2,0 mm pour les gouttes. L'anneau extérieur est à **z = 0** exactement (posé au sol), le suivant, 1 mm plus à l'intérieur, déjà à ~0,7 mm : la surface visible ne se superpose donc pas au sol (pas de scintillement / z-fighting), sauf la ligne du bord.
- **Recadrage.** Après la première construction (0,556 × 0,401 m), j'ai mis l'ensemble à l'échelle (X × 1,079, Y × 1,122) et recentré pour que la **boîte englobante totale** (flaque + gouttes) fasse **0,60 × 0,45 m**, centrée sur l'origine. C'est la boîte entière qui fait 60 × 45 cm (critère d'import), la flaque seule fait ~0,51 × 0,37 m.
- **Pas de collision `UCX_`.** La tache n'est pas un objet physique (on ne la saisit pas, elle ne tombe pas) : pipeline §5 n'exige une collision simple que pour les objets interactifs Grab/Pull. Dans Unreal, elle doit seulement être **touchée par le sweep de visée** (canal Visibility) : une collision simple **générée par Unreal** (boîte, « Generate Missing Collision » ✅ au §8 du pipeline, puisqu'il n'y a pas d'`UCX_`) suffit. Modéliser des `UCX_` ici n'apporterait rien et alourdirait le fichier.

### 3. Configuration
- Scène → Propriétés de la scène → **Unités** : Système **Métrique**, Échelle d'unité **1,0**, Longueur **Mètres** (déjà la valeur par défaut, vérifiée).
- Propriétés de la sortie → **Cadence d'images** : 24 → **30 i/s** (pipeline §9). Timeline : Début **1**, Fin 250 → **60**.
- Préréglage d'export `Nettoyeur_SM` : créé (n'existait pas ; A001 n'est pas encore passée).

### 4. Étapes dans Blender (comme un humain les ferait)

**4.1 Préparer le fichier**
1. Lancer Blender → **Général**. Dans le viewport, en **Mode Objet**, cliquer le cube, `X` → **Supprimer** (on garde la caméra et la lumière, inutiles mais inoffensives).
2. Panneau **Propriétés** → onglet **Scène** (cône + sphères) → **Unités** : vérifier Métrique / 1,0 / Mètres.
3. Onglet **Sortie** (imprimante) → **Format** → Cadence d'images : **30**. Dans la **Timeline** en bas : Début = **1**, Fin = **60**.
4. `Ctrl+Maj+S` (Fichier → Enregistrer sous) → `Art/Sources/Props/SM_TacheSang.blend`.

**4.2 Forme de base : la flaque** (capture 01)
1. Curseur 3D à l'origine : `Maj+C`. `Maj+A` → **Maillage** → **Cercle**. Panneau **Ajuster la dernière opération** (en bas à gauche) : Sommets = **48**, Rayon = **0,22 m**, Type de remplissage = **Rien**.
2. `S` `Y` `0,77` `Entrée` pour en faire une ellipse (0,44 × 0,34 m). Renommer l'objet `SM_TacheSang` (double-clic dans l'Outliner) ainsi que son maillage (onglet **Données de l'objet**, triangle vert).
3. `Tab` → **Mode Édition**, `2` (sélection d'arêtes)… puis `1` (sommets). Activer l'**édition proportionnelle** (`O`, rayon ~0,08 m à la molette) et déplacer quelques sommets du bord (`G`) vers l'extérieur ou l'intérieur pour casser l'ellipse en silhouette de flaque (lobes, creux). Script : 5 ondulations sinusoïdales du rayon (ordres 2, 3, 5, 7, 11, amplitudes 2 à 9 %).
4. Le bord sélectionné (`A`), créer les anneaux intérieurs : `E` (extruder) puis immédiatement `S` (échelle) avec les valeurs successives **0,995 → 0,97 → 0,92 → 0,84 → 0,72 → 0,56 → 0,38 → 0,18** (chaque valeur est relative au bord : 0,97/0,995 = 0,975 pour le 2e, etc. — plus simple : taper l'échelle, puis vérifier visuellement que l'anneau tombe au bon endroit). Après chaque anneau, `G` `Z` pour le monter à sa hauteur (en mm) : 0,73 – 1,1 – 1,4 – 1,8 – 2,2 – 2,5 – 2,7 – 2,8.
5. Fermer le centre en éventail : dernier anneau sélectionné, `E` puis `S` `0` `Entrée`, puis `M` → **Fusionner → Au centre**. On obtient 48 triangles autour d'un sommet central à 2,8 mm.
6. `Tab` → Mode Objet. Clic droit → **Ombrage lisse** (Shade Smooth).

**4.3 Gouttes satellites** (capture 02)
1. Pour chacune des **6 gouttes** : `Maj+A` → **Maillage** → **Cercle**, Sommets = **16**, Rayon 1 à 2,6 cm, placées autour de la flaque (surtout vers +X / −Y, comme une projection), certaines aplaties (`S` `Y` 0,6–0,8) et tournées (`R` `Z`).
2. Même construction qu'en 4.2 avec seulement 3 anneaux : **0,97 → 0,75 → 0,42** + centre fusionné, hauteur max 1,3 à 2,0 mm.
3. Sélectionner toutes les gouttes puis la flaque **en dernier** (`Maj+clic`), `Ctrl+J` → **Joindre** : un seul objet `SM_TacheSang`, un seul matériau.
4. Recadrage (voir §2) : `S` `X` `1,079` puis `S` `Y` `1,122`, ajuster la position pour centrer la boîte sur l'origine, puis `Ctrl+A` → **Toutes les transformations**.
5. Vérifier l'origine : elle doit être au **centre de la base** (0 ; 0 ; 0). Si besoin : curseur à l'origine (`Maj+C`), puis clic droit → **Définir l'origine → Origine au curseur 3D**.

**4.4 Vérification des dimensions** (capture 03)
- Pavé numérique `7` (vue de dessus, orthogonale), `N` pour ouvrir la **barre latérale** → onglet **Élément** → Dimensions : **X = 0,6 m, Y = 0,45 m, Z = 0,0028 m**. Position 0/0/0, Rotation 0°, Échelle 1,000.

**4.5 Dépliage UV** (capture 04)
1. Espace de travail **Édition d'UV** (onglet en haut). Dans le viewport de droite : `Tab` (Mode Édition), `A` (tout sélectionner), pavé `7` (vue de dessus).
2. `U` → **Projection depuis la vue** (Project From View). La tache étant plate, une projection de dessus est le dépliage idéal : aucune déformation, aucun chevauchement.
3. Dans l'éditeur UV de gauche, mettre l'échelle pour que **0,62 m de tache = toute la largeur de la texture** (même échelle en X et en Y, pour des texels carrés) et centrer : formule obtenue `u = 0,5 + x / 0,62`, `v = 0,5 + y / 0,62`. Résultat : U de 0,016 à 0,984, V de 0,137 à 0,863 (une bande vide en haut et en bas, prix d'une échelle uniforme sur un objet plus large que haut).
4. Un seul calque UV, nommé `UVMap` (onglet **Données de l'objet** → **Cartes UV**) : c'est l'UV0 d'Unreal. Pas d'UV de lightmap (pipeline §6).

**4.6 Textures** (captures 05 à 07)
Les trois textures sont calculées par un script Python **dans Blender**, parce qu'elles doivent suivre exactement la silhouette du mesh (même formule de contour) et que le masque demande un dégradé précis. Pour le refaire à la main :
1. Espace de travail **Scripting** → éditeur de **Texte** → menu de sélection de texte → `generer_textures_TacheSang.py` (déjà dans le `.blend`).
2. **Texte → Exécuter le script** (`Alt+P`). Il écrit les 3 PNG dans `Art/Textures/` (chemin absolu dans la variable `DOSSIER` en tête de la partie textures — à modifier si le projet change de place).
3. Recharger les images dans Blender : dans un éditeur d'image, **Image → Recharger** (`Alt+R`).

Ce que fait le script (pour chaque pixel) :
- il retrouve le point (x, y) de la tache que ce pixel couvre (inverse de la projection UV), puis son **rayon relatif ρ** dans la flaque ou dans une goutte (0 = centre, 1 = bord), avec la même formule de contour que le mesh ;
- il calcule un **bruit fractal** (grilles aléatoires de 6 à 256 cases, interpolées en douceur et additionnées) pour casser la régularité ;
- **BC** (sRGB) : mélange entre une couleur de bord (sRGB 0,44 / 0,045 / 0,035, rouge un peu bruni = sang qui sèche) et une couleur de cœur (0,26 / 0,012 / 0,016, rouge très sombre = sang épais), × un grain de ±8 %. Hors de la tache : couleur de bord (marge de filtrage).
- **ORM** : R = **1** partout (pas d'occlusion utile sur 3 mm d'épaisseur), G = rugosité **≈ 0,18 au centre** (humide, brillant) → **≈ 0,55 au bord** (séché, mat), ± bruit ; B = **0** (non métallique).
- **Masque** : flaque `0,02 + 0,97 × f`, avec `f = 1 − ρ²` déformé par le bruit (les valeurs 0 et 1 restent fixes, le bruit agit au milieu → front d'effacement irrégulier). Le choix `1 − ρ²` fait que la **surface restante ≈ 1 − Progression** : mesuré sur le masque, il reste **74 % / 50 % / 23 % / 3 %** de la flaque à Progression 0,25 / 0,5 / 0,75 / 0,95 — chaque essuyage enlève donc environ un quart visible. Gouttes : 0,02 à 0,13 → elles disparaissent dès le premier essuyage. Bord de la flaque ≈ 0,05, cœur 0,99. Hors tache : 0. Le minimum de 0,02 dans la tache garantit qu'**à Progression 0 tout est visible** (test `Masque > Progression`).
- Écriture en **PNG 8 bits** non compressé avec perte (BC et ORM en RGB, Masque en gris 1 canal).

Alternative 100 % manuelle (si on ne veut pas de script) : espace **Peinture de texture**, nouvelle image 1024² noire, pinceau blanc doux à faible force sur le cœur, plusieurs passes du centre vers les bords, puis un pinceau de texture « nuages » pour le bord irrégulier. Moins précis (la surface effacée par essuyage ne sera pas régulière).

**4.7 Matériau d'aperçu `MI_TacheSang`** (capture 08)
1. Espace **Shading**. Objet sélectionné → dans l'**éditeur de shader**, **Nouveau** → renommer le matériau `MI_TacheSang`.
2. Ajouter (`Maj+A`) :
   - **Texture → Texture image** ×3 : `T_TacheSang_BC.png` (Espace colorimétrique **sRGB**), `T_TacheSang_ORM.png` et `T_TacheSang_Masque.png` (Espace colorimétrique **Non-couleur** : ce sont des données, pas des couleurs). Extension : **Étendre**.
   - **Convertisseur → Séparer la couleur** (mode RVB) : entrée = Couleur de l'ORM.
   - **Entrée → Valeur** : la renommer et l'étiqueter **Progression** (`F2`, et panneau `N` → Nœud → Étiquette).
   - **Convertisseur → Math** réglé sur **Supérieur à** : Valeur = Masque, Seuil = Progression. Sortie → **Alpha** du BSDF guidé. → *pixel visible si Masque > Progression.*
   - **Math → Soustraire** : Masque − Progression = « écart ».
   - **Convertisseur → Plage de valeurs** (Map Range), interpolation **Pas lissé** (Smooth Step), Limiter ✅ : De min **0**, De max **0,04**, Vers min **1**, Vers max **0** → vaut 1 juste au bord de l'effacement, 0 plus loin : c'est la **bande de bord**.
   - **Plage de valeurs** n°2 (linéaire) : entrée = Progression, De 0 à **0,02** → 0 à 1. Elle éteint la bande à Progression 0 (sinon le bord intact serait assombri dès le départ).
   - **Math → Multiplier** : bande × interrupteur = « Bande ».
   - **Couleur → Mélanger** (type Couleur, mode **Multiplier**) : A = BC, B = gris (0,35 ; 0,30 ; 0,30), Facteur = Bande → **Couleur de base** : la bande est plus sombre.
   - **Mélanger** (type Flottant) : A = Vert de l'ORM (rugosité), B = **0,85**, Facteur = Bande → **Rugosité** : la bande est plus mate (sang étalé par le chiffon).
3. Onglet **Matériau** → **Réglages** → Méthode de rendu : **Tramé** (Dithered) (valeur par défaut d'EEVEE dans Blender 5) : l'alpha 0/1 se comporte comme le mode **Masked** d'Unreal.
4. Appliquer le matériau à l'objet (un seul emplacement de matériau).
5. Sol d'aperçu (non exporté) : `Maj+A` → **Maillage → Plan**, Taille 1,2 m, nommé `Sol_Apercu`, matériau `Apercu_Carrelage` (nœud **Damier**, échelle 6, gris chauds), et dans l'Outliner l'icône flèche (sélectionnable) désactivée pour ne jamais l'exporter par erreur.

**4.8 Animation de Progression** (captures 09 à 13)
1. Timeline à l'image **1**. Dans le nœud **Progression**, valeur **0**, survoler le champ et appuyer sur `I` (insérer une image clé ; le champ devient jaune).
2. Aller à l'image **60**, valeur **1**, `I`.
3. Rendre la variation régulière : ouvrir l'**Éditeur de graphe** (ou la Feuille d'exposition), `A` pour sélectionner les deux clés, `T` → **Linéaire**. Sans cela, l'interpolation par défaut (Bézier) accélère puis ralentit : j'ai mesuré 0,156 au lieu de 0,25 au quart du temps avant correction.
4. Contrôle : Progression = (image − 1) / 59 → 0,25 à l'image 15,75 ; 0,5 à 30,5 ; 0,75 à 45,25 ; 1 à 60. Les captures sont prises à ces sous-images exactes (`frame_set` avec sous-image), donc aux valeurs exactes 0 / 0,25 / 0,5 / 0,75 / 1. À la main : image 16, 31, 45 donnent 0,254 / 0,508 / 0,746.
5. Lecture (`Espace`) dans le viewport en **Aperçu matériau** (`Z` → Aperçu du matériau) : les gouttes disparaissent d'abord, puis la flaque se rétracte de façon irrégulière vers son cœur, avec un liseré sombre et mat au front d'effacement ; à l'image 60 il ne reste rien.

**4.9 Statistiques et contrôle des normales** (capture 14)
- Viewport → menu **Superpositions** (deux cercles) → cocher **Statistiques** : objet sélectionné **823 sommets, 816 faces, 1 488 triangles** (les « / 827 … / 1 490 » de la capture comptent le sol d'aperçu).
- Même menu → **Orientation des faces** : dans Blender 5 la face avant est transparente et la face arrière rouge ; **aucune zone rouge** sur la tache vue de dessus → toutes les normales regardent vers +Z. (Vérifié aussi par script : 0 face dont la normale pointe vers le bas.)

**4.10 Sauvegarde**
- `Fichier → Données externes → Rendre les chemins relatifs` : les images pointent vers `//..\..\Textures\…` (le `.blend` reste valable si le dépôt est déplacé). Puis `Ctrl+S`.

### 4 bis. Export / import
- `Art/Sources/Props/SM_TacheSang.blend` → `Art/Export/Props/SM_TacheSang.fbx` → (à faire par `editeur-contenu`) `Content/Nettoyeur/Props/SM_TacheSang`.
- Gestes (captures 15 et 16) : Mode Objet, cliquer **uniquement** `SM_TacheSang`. **Fichier → Exporter → FBX (.fbx)**. Dans la fenêtre :
  - **Inclure** : Limiter à **Objets sélectionnés** ✅ ; Types d'objet : **Maillage** seul.
  - **Transformation** : Échelle **1,00** ; Appliquer les échelles **Échelle d'unité FBX** ; Vers l'avant **−Y** ; Haut **Z** ; Appliquer l'unité ✅ ; Utiliser transformation d'espace ✅ (défaut) ; Appliquer la transformation ❌ (défaut).
  - **Géométrie** : Lissage **Face** ; Appliquer les modificateurs ✅ (aucun modificateur sur l'objet de toute façon).
  - **Armature** : Ajouter des os feuilles ❌. **Animation** (case de la section) ❌ — un mesh statique n'emporte pas l'animation du matériau (elle ne concerne que l'aperçu Blender).
  - En haut de la colonne : **Préréglages d'opérateur** → **+** → nom `Nettoyeur_SM` → OK. La prochaine fois : menu Préréglages → `Nettoyeur_SM`.
  - Nom de fichier `SM_TacheSang.fbx`, dossier `Art/Export/Props/` → **Exporter FBX**.
- **Options qui diffèrent du pipeline** : aucune. Deux options absentes du tableau §7 réglées explicitement dans le préréglage : Animation précalculée ❌ (mesh statique, conforme à la ligne « uniquement pour un export d'animation ») et Mode groupé désactivé.
- **Mesures de contrôle** (FBX réimporté dans une scène temporaire de Blender, puis scène supprimée) : 1 objet maillage, dimensions **0,600 × 0,450 × 0,0028 m**, Z min **0**, rotation 0, échelle 1, **816 faces / 1 488 triangles**, 1 calque UV `UVMap`, **1 matériau** (`MI_TacheSang`), pas de sol ni de caméra exportés. FBX 7.4, 52 636 octets.
- À l'import Unreal (`editeur-contenu`) : Generate Missing Collision ✅ (pas d'`UCX_`), Import Materials ❌, Import Textures ❌ (pipeline §8). Textures : `T_TacheSang_BC` sRGB ✅ ; `T_TacheSang_ORM` sRGB ❌, compression **Masks** ; `T_TacheSang_Masque` sRGB ❌, compression **Grayscale** (ou Masks).

### 5. Compilation et tests
- Compilation : sans objet (piste art).
- Tests dans Blender :
  - dimensions panneau `N` → 0,6 × 0,45 × 0,0028 m ✅ ; pivot (0, 0, 0) au centre de la base ✅ ; transformations appliquées (rot 0, échelle 1) ✅ ;
  - normales : 0 face vers le bas, overlay sans rouge ✅ ;
  - textures : 1024 × 1024 chacune ✅, Masque en 8 bits 1 canal ✅ ;
  - animation : Progression mesurée 0 / 0,25 / 0,5 / 0,75 / 1 aux images 1 / 15,75 / 30,5 / 45,25 / 60 ✅ ; à 60 la tache a entièrement disparu (vérifié par rendu) ✅ ;
  - FBX réimporté : voir 4 bis ✅.
- **Captures** (`doc/jalons/J001/captures/blender/`, toutes 1920 × ~1000 sauf 15–16 en 1060 × 600, toutes vérifiées à l'œil) :
  | Fichier | Contenu |
  |---|---|
  | `01_forme_de_base_flaque.png` | Flaque seule, filaire, anneaux concentriques |
  | `02_gouttes_satellites.png` | Flaque + 6 gouttes |
  | `03_vue_dessus_dimensions_panneauN.png` | Vue de dessus, panneau N : 0,6 × 0,45 × 0,0028 m |
  | `04_UV_projection_vue_de_dessus.png` | Espace Édition d'UV, UV sur la texture BC |
  | `05_texture_T_TacheSang_BC.png` | Couleur de base |
  | `06_texture_T_TacheSang_ORM.png` | ORM (jaune-orange = R 1 + G rugosité ; plus foncé au centre = plus brillant) |
  | `07_texture_T_TacheSang_Masque.png` | Masque (affiché plus clair par Blender car Non-couleur) |
  | `08_materiau_MI_TacheSang_noeuds.png` | Graphe de nœuds en plein écran |
  | `09` à `13_effacement_progression_0 / 025 / 050 / 075 / 100.png` | Espace Shading, viewport + nœuds, Progression 0 → 1 |
  | `14_statistiques_triangles_orientation_faces.png` | Superpositions Statistiques + Orientation des faces |
  | `15_export_FBX_Nettoyeur_SM.png` | Fenêtre d'export : Inclure + Transformation |
  | `16_export_FBX_transformation_et_animation.png` | Même fenêtre défilée : Appliquer la transformation ❌, Géométrie / Armature / Animation (Animation ❌) |
  Les captures sont des **captures de la fenêtre Blender** (Fenêtre → Enregistrer une capture d'écran), pas des rendus.

### 6. Git
- Aucun commit (consigne de l'orchestrateur). Fichiers à committer par l'orchestrateur : `Art/**` (sauf `SM_TacheSang.blend1`, ignoré par `.gitignore`), `doc/jalons/J001/captures/blender/*.png`, ce journal, la fiche J001.
- `git check-attr filter` : `.blend`, `.fbx`, `.png` → **lfs** ✅ (`git lfs ls-files` ne les listera qu'après `git add`).

### 7. Checklist pipeline §10
- [x] Nom conforme au §3, fichier rangé au §2 : `SM_TacheSang` (.blend / .fbx / objet / maillage), `T_TacheSang_BC/_ORM/_Masque`, matériau `MI_TacheSang`.
- [x] Dimensions réelles vérifiées : **0,600 × 0,450 × 0,0028 m** (boîte totale flaque + gouttes).
- [x] Transformations appliquées (rot 0°, échelle 1), pivot au **centre de la base** (0 ; 0 ; 0), base à Z = 0, avant −Y / haut +Z (objet symétrique sans « avant » marqué).
- [x] Normales correctes (overlay Orientation des faces, 0 face inversée).
- [x] Collisions `UCX_` : **non requises** (preuve non physique, voir §2) → collision simple générée par Unreal.
- [x] Budget : **1 488 triangles ≤ 2 000** (petit objet), **3 textures 1024²** (= budget), **1 matériau**.
- [x] Export avec le préréglage `Nettoyeur_SM`.
- [x] Captures jointes (16).

### 8. Ce que j'ai demandé au MCP Blender → ce que ça a fait
| # | Demande (outil MCP) | Résultat |
|---|---|---|
| 1 | `get_addon_status`, `get_scene_info` | Blender 5.3.0, add-on à jour, génération IA et bibliothèques **désactivées** ; scène par défaut non sauvegardée |
| 2 | `execute_blender_code` : vider la scène, unités, 30 i/s, 1 → 60, enregistrer sous | `SM_TacheSang.blend` créé dans `Art/Sources/Props/` |
| 3 | `execute_blender_code` (bmesh) : construire la flaque en anneaux, puis les 6 gouttes, recadrer | 816 faces, 1 488 triangles, 0,60 × 0,45 × 0,0028 m, 0 normale inversée |
| 4 | `execute_blender_code` : projection UV de dessus | Calque `UVMap`, U 0,016–0,984, V 0,137–0,863 |
| 5 | `execute_blender_code` : script numpy de génération des textures, stocké dans le `.blend` | 3 PNG 1024² écrits ; réglages corrigés deux fois après contrôle visuel (BC trop sombre ; masque qui effaçait 50 % au premier quart → passé en `1 − ρ²`) |
| 6 | `execute_blender_code` : graphe `MI_TacheSang` + images clés de Progression | Matériau fonctionnel ; clés passées de Bézier à **Linéaire** après mesure |
| 7 | `look` (rendus d'aperçu, angles, vue de dessus) | Contrôle de l'aspect (sang lisible sur carrelage), de la bande de bord et de la disparition à 1 |
| 8 | `execute_blender_code` : `screen.screenshot` de la fenêtre | 16 captures PNG ; détection de captures **périmées** quand Blender est en arrière-plan → contournement par un aller-retour plein écran pour forcer le redessin, puis vérification de chaque image |
| 9 | `execute_blender_code` : préréglage `Nettoyeur_SM` + export FBX + réimport de contrôle dans une scène temporaire | FBX 52 Ko conforme (dimensions, 1 matériau, 1 UV) |
| 10 | Après la fermeture de Blender pendant l'interruption : relance de Blender sur une **copie de l'autosave**, contrôle du contenu, `Enregistrer sous` vers la source | Aucun travail perdu (mesh, matériau, animation, script) ; `.blend` final sauvegardé |

### 9. Notions nouvelles (à reporter dans `doc/notions.md`, section « Blender et 3D » — non modifié par moi, consigne)
> **Mode Objet / Mode Édition** — en Mode Objet on manipule l'objet entier (déplacer, tourner, mettre à l'échelle) ; en Mode Édition (`Tab`) on modifie ses sommets, arêtes et faces (`1`/`2`/`3`).

> **Origine (pivot)** — le petit point orange de l'objet : c'est le point que Unreal utilisera comme pivot (position, rotation). Pour un objet posé au sol, on la met au centre de la base pour que « placer à Z = 0 » le pose exactement sur le sol.

> **Appliquer les transformations (`Ctrl+A`)** — « grave » l'échelle et la rotation dans les sommets et remet l'objet à échelle 1 / rotation 0 ; sinon Unreal recevrait un objet à l'échelle 1,079 et des collisions ou des matériaux incohérents.

> **Normales et orientation des faces** — chaque face a un côté « avant » (sa normale). Le moteur n'affiche souvent que ce côté : une normale inversée = un trou. Overlay **Orientation des faces** : rouge = face arrière visible.

> **Triangles vs quads, éventail** — Blender travaille en quads (4 côtés), le GPU et Unreal en triangles : un quad = 2 triangles. Le budget de la charte se compte en triangles (overlay Statistiques). Un éventail (triangles autour d'un sommet central) ferme un disque.

> **UV / projection depuis la vue** — les UV disent quel pixel de la texture va sur quel point du mesh (espace 0–1). Pour un objet plat vu de dessus, projeter depuis la vue de dessus donne un dépliage sans déformation.

> **Texture ORM** — trois textures en niveaux de gris rangées dans les canaux R (occlusion ambiante), G (rugosité), B (métal) d'une seule image : une seule texture à charger au lieu de trois.

> **sRGB / Non-couleur** — une couleur (BC) est stockée en sRGB et doit être convertie ; une donnée (rugosité, masque) doit être lue telle quelle : Blender « Non-couleur », Unreal « sRGB décoché ». Une erreur ici fausse la rugosité et le seuil d'effacement.

> **Masque d'effacement par seuil** — une texture en gris dit dans quel ordre la tache disparaît ; on compare chaque pixel à un paramètre (Progression) : visible si Masque > Progression. C'est le principe du mode **Masked** d'Unreal (et du mode **Tramé** d'EEVEE).

> **Images clés et interpolation** — `I` sur un champ enregistre sa valeur à l'image courante ; Blender interpole entre les clés (Bézier par défaut = accélère puis ralentit ; Linéaire = vitesse constante, `T` dans l'éditeur de graphe).

> **Préréglage d'opérateur** — bouton **+** en haut d'une fenêtre d'export : mémorise toutes les options sous un nom (`Nettoyeur_SM`) pour ne jamais les ressaisir.

> **Échelle d'unité FBX** — FBX travaille en centimètres, Blender en mètres : « Appliquer les échelles = Échelle d'unité FBX » + « Appliquer l'unité » font arriver l'objet à la bonne taille dans Unreal (1 m Blender = 100 unités Unreal) avec une échelle de 1.

### 10. Résultat et points ouverts
- **Prêt pour import** : mesh, 3 textures et FBX livrés, budgets respectés, aperçu animé validé dans Blender.
- **Pour `editeur-contenu`** : importer `Art/Export/Props/SM_TacheSang.fbx` dans `Content/Nettoyeur/Props/` (Generate Missing Collision ✅) et les 3 PNG de `Art/Textures/` dans `Content/Nettoyeur/Materiaux/` (réglages en 4 bis). Vérifier Approx Size ≈ 60 × 45 × 0,3 cm et 1 488 triangles.
- **Attention collision** : la boîte générée ne fera que ~3 mm de haut. Si le sweep de visée la rate, mettre une collision un peu plus haute dans Unreal (boîte de quelques cm, éditeur de Static Mesh → Collision → Add Box Simplified Collision puis l'agrandir en Z) — à signaler, pas à modéliser ici.
- **Pour `rendu`** : reproduire la logique du graphe (§4.7) : Opacity Mask = Masque − Progression (Clip 0) ou `Masque > Progression` ; bande = 1 − smoothstep(0 ; 0,04 ; Masque − Progression), éteinte quand Progression < 0,02 ; BC × 0,35 et rugosité → 0,85 dans la bande. Le canal R de l'ORM vaut 1 (AO inutile).
- **Z-fighting possible** sur la ligne du bord extérieur (z = 0 = sol) : invisible en pratique dans Blender ; si Unreal scintille, poser l'acteur 1 mm au-dessus du sol plutôt que modifier le mesh.
- **Pipeline (proposition à l'orchestrateur)** : ajouter au §10 une ligne « surface ouverte autorisée pour les traces au sol (sang, liquides) » et au §8 le réglage Grayscale des masques. Le préréglage `Nettoyeur_SM` vit dans `%APPDATA%` : en garder une copie dans le dépôt (`Art/Presets/`) serait utile — non fait, hors fiche.
- **Incident** : Blender s'est fermé pendant l'interruption de session ; le travail a été récupéré depuis l'autosave (`%TEMP%\SM_TacheSang_29000_autosave.blend`, 17:59) et réenregistré à sa place. Rien n'a été perdu (vérifié). Le `.blend1` est une sauvegarde automatique ignorée par Git.
- Aspect : à la verticale, le sang humide (rugosité 0,18) reflète beaucoup le ciel HDRI de l'aperçu (reflet bleuté-violet) ; dans Unreal, sous l'éclairage de la pièce, à réévaluer avec `rendu` (rugosité du cœur ajustable entre 0,15 et 0,3).
