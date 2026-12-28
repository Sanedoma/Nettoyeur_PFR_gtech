# Journal — editeur-contenu

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

---

## T016 — Contenants : Blueprints du sac et de l'armoire, placement — 2026-12-28

**Objectif :** avoir un vrai sac poubelle et une vraie armoire à essayer dans le niveau de test.
**Étape du GDD :** §5, §10.2 ; décision D048.
**Branche :** `tache/T016-contenants` (**aucun commit** : l'orchestrateur commite).

> Fait par script, éditeur fermé. Le §4 donne les gestes équivalents ; je ne les ai pas rejoués à la souris.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Contenants/BP_SacPoubelle.uasset` — créé — le sac.
- `Content/Nettoyeur/Contenants/BP_Armoire.uasset` — créé — l'armoire.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` — `5/A7/RFUV5…` (l'armoire) et `8/MR/GPCGQ…` (le sac), créés. Voir [One File Per Actor](#notion-ofpa).
- `doc/taches/T016-contenants.md`, ce journal.

Aucun asset existant modifié, aucun matériau créé.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.1 Le sac
1. **Navigateur de contenu (Content Browser)** → `Contenu/Nettoyeur` → clic droit → **Nouveau dossier (New Folder)** → `Contenants`.
2. Dedans : clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes (All Classes)** → `SacPoubelle` → **Sélectionner** → nom `BP_SacPoubelle`. C'est un [Blueprint enfant](#notion-blueprint-enfant) : formes, tailles et collisions viennent du C++.
3. Double-clic → panneau **Composants (Components)** → **MeshSac** → **Détails (Details)** → *Matériaux (Materials)* → élément 0 = `MI_Policier_BleuFonce`.
4. **MeshNoeud** → élément 0 = `MI_Housse_Noir`.
5. **Contenant** → vérifie, sans rien changer : *Masse Max* **15**, *Nombre Max* **4**, *Taille Max* **88**, *Masse Reference* **30**, *Sortie* **Autour**.
6. **Compiler (Compile)**, **Enregistrer (Save)**.

**Pourquoi bleu nuit et pas noir ?** La housse est déjà noire, et le sac est posé à côté d'elle. En bleu nuit, il reste sombre, se détache du sol orange et ne se confond pas avec la housse. Le nœud est noir pour ressortir sur le sac.

#### 4.2 L'armoire
1. Même dossier, même geste avec `Armoire` → `BP_Armoire`.
2. Sélectionne **MeshFond**, **MeshCoteGauche**, **MeshCoteDroit**, **MeshDessus**, **MeshDessous** (`Ctrl` + clic) → *Matériaux* → élément 0 = `MI_Maison_Bois`.
3. **MeshPorteGauche** et **MeshPorteDroite** → élément 0 = `MI_Maison_Blanc`.
4. **Contenant** → vérifie : *Masse Max* **40**, *Nombre Max* **8**, *Taille Max* **120**, *Sortie* **Devant**.
5. **Compiler**, **Enregistrer**. Ne touche pas à la collision : le code règle celle des portes.

#### 4.3 Placement
Ouvre `Contenu/FirstPerson/Lvl_FirstPerson` et glisse les deux Blueprints dans la vue. Dans **Détails** → *Transformation*, rotation 0 et échelle inchangée :

| Acteur | Position | Sol dessous |
|---|---|---|
| `BP_Armoire` | **-400 / -250 / 200** | z = 200, l'origine est au sol |
| `BP_SacPoubelle` | **-170 / 60 / 235** | z = 210, l'origine est au milieu du sac (25 cm plus haut) |

Le sol n'a pas la même hauteur aux deux endroits : le disque orange dépasse de 10 cm.

Enregistre avec **Fichier (File)** → **Enregistrer les fichiers choisis (Choose Files to Save)**, en ne cochant que ces deux acteurs. *Tout enregistrer* prendrait aussi `SM_Cylinder` et `SM_QuarterCylinder`, que l'éditeur signale parfois comme modifiés sans raison connue.

### 5. Compilation et tests
**Compilation :** aucune (pas de code). Les deux Blueprints compilent sans erreur.

Jeu lancé dans un processus séparé, à 60 images/s fixes. Les touches sont envoyées par script.

| Vérifié dans `Lvl_FirstPerson` | Obtenu |
|---|---|
| Valeurs de **Contenant**, dans les Blueprints puis sur les acteurs en jeu | celles de la fiche |
| Repos pendant 10 s, centre et quatre coins | écart au sol 0,00 cm, déplacement 0,00 cm, rotation 0 |
| Ronde complète sans rien faire, vitesse 1 | **44** points, 7 preuves vues, 30,8 s : mêmes horaires qu'avant T016 |
| Policier bloqué ? | non : jamais immobile pendant qu'il marche |
| Distance du policier à l'armoire / au sac | 190 cm / **0,7 cm** : il traverse le sac (voir §7) |

| Sac | Obtenu |
|---|---|
| Fermé, couteau lâché dessus | rien n'entre |
| E ; couteau porté puis lâché ; bras ; chiffon avec G | les trois sont rangés et cachés |
| Caisse de 25 kg | « Trop lourd pour le sac » |
| E, porter, poser, E | contenu gardé ; vitesse 544 cm/s au lieu de 600 |
| F trois fois | chiffon, bras, couteau : le dernier rangé sort en premier, rien n'est ravalé après 2 s |
| Ranger encore, fermer | accepté |

| Armoire | Obtenu |
|---|---|
| E | portes à 100° puis à 0°, solides seulement fermées |
| Couteau porté puis lâché dedans, trois positions du joueur | rangé trois fois sur trois |
| Bras, caisse, serpillière avec G | rangés (31,5 kg sur 40) |
| Fermée, le joueur avance dessus | arrêté ; l'armoire ne bouge pas |
| F jusqu'à la vider, puis ranger encore, fermer | sortis devant les portes ; accepté à nouveau |
| Serpillière sortie, puis F dessus | elle se ramasse |

**Écran, captures 1920 × 1080 regardées :** les trois lignes du prompt tiennent, centrées, entières et lisibles grâce à leur contour, même quand la troisième tombe sur le sol orange. Les textes de l'armoire aussi. Les portes claires se distinguent bien de l'intérieur en bois.

**Journal :** aucun Warning ni Error du jeu. Un avertissement du moteur, `Unreal Trace Server`, est apparu dans certains essais lancés en parallèle.

**Erreurs de mes essais, pas du jeu :** un couteau tenu pendant que je déplaçais le joueur d'un coup est tombé à côté de l'armoire, et une serpillière était visée à travers une porte ouverte. Refaits en marchant et de face : corrects. Ma première mesure disait aussi le policier immobile 268 images : elle lisait sa vitesse, qui vaut zéro pour ce personnage. Refaite avec ses positions : 150 cm/s, aucun arrêt.

### 6. Git
Aucun commit.

### 7. Résultat et points ouverts
- Les étapes A à D de la fiche sont faites, aux positions prévues.
- **Le policier traverse le sac.** Il est posé sur le dernier segment de la ronde (y = 30). Il ne l'arrête pas, car le sac est intangible pour tous les personnages. C'est seulement étrange à voir (vérifié sur une capture). Je n'ai pas déplacé le sac, puisque la ronde n'est pas gênée.
- **Un sac ouvert se reconnaissait seulement au nœud absent.** Corrigé ensuite par l'orchestrateur : `BP_SacPoubelle` a **MeshOuverture**, une plaque sombre sur le dessus (`MI_Housse_Noir`, Élément 0), visible seulement sac ouvert.
- Fermée, l'armoire est un bloc clair : seule la fente entre les portes la fait lire comme un meuble (ni poignée, ni bois visible de face).
- Sous la lumière rasante, le dessus du sac paraît gris clair. Les teintes sont provisoires.
- Le contenu d'un contenant ouvert ne se voit pas : seul le prompt nomme le dernier objet.
- **Pas testé :** les touches physiques, une autre résolution, une ronde avec les contenants ouverts ou pleins, l'évacuation par la zone Dehors avec ces Blueprints (mesurée par `gameplay-cpp` avec les classes C++).

### 8. Pièges pour le fil pédagogique
- L'origine du sac est au milieu, celle de l'armoire au sol : la même hauteur ne convient pas aux deux.
- *Tout enregistrer* prend aussi des fichiers qu'on n'a pas voulu changer.

---

## T015 — Traces du joueur : câblage des pas, des gants et des fiches de mission — 2026-12-23

**Objectif :** faire marcher les traces du joueur avec de vrais assets, et poser une paire de gants dans le niveau de test.
**Étape du GDD :** §3, §5.3 ; décisions D045, D047.
**Branche :** `tache/T015-traces-joueur` (**aucun commit** : l'orchestrateur commite).

> Fait par script dans l'éditeur. Le §4 donne les gestes équivalents ; je ne les ai pas rejoués à la souris.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Preuves/BP_Preuve_TracePas.uasset` — créé — la forme d'une trace de pas.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas.uasset` — modifié — fait apparaître ce Blueprint.
- `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` — modifié — deux réglages du composant **TracesJoueur** ; graphe non touché.
- `Content/Nettoyeur/Outils/BP_Gants.uasset` — créé — la paire de gants.
- `Content/Nettoyeur/Mission/DA_Mission_Test.uasset` — créé — copie de `DA_Mission_Maison`, sans gants au départ.
- `Content/Nettoyeur/Mission/DA_Mission_Maison.uasset` — modifié — case des gants cochée.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` — `6/OH/HF24…` créé (les gants), `8/7F/3IZ9…` modifié (`ConfigMission`). Voir [One File Per Actor](#notion-ofpa).
- `doc/taches/T015-traces-joueur.md`, `doc/notions.md`, ce journal.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucun réglage de projet modifié.

### 4. Étapes dans l'éditeur

#### 4.1 Le Blueprint des pas
1. **Navigateur de contenu (Content Browser)** → `Contenu/Nettoyeur/Preuves` → clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes (All Classes)** → `PreuveNettoyable` → nom `BP_Preuve_TracePas`.
2. Composant **MeshPreuve** : *Static Mesh* = `Cube` (contenu du moteur, `BasicShapes`) ; *Échelle (Scale)* = **0,28 / 0,11 / 0,005**, soit 28 × 11 × 0,5 cm ; *Matériau* élément 0 = `M_Tache` (provisoire).
3. Composant **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_TracePas`. **Compiler (Compile)**, **Enregistrer (Save)**.
4. `Preuves/Types/DA_TypePreuve_TracePas` → *Classe A Apparaitre* : `BP_PreuveNettoyable` → **`BP_Preuve_TracePas`**. **Enregistrer**.

#### 4.2 Le joueur
`Contenu/FirstPerson/Blueprints/BP_FirstPersonCharacter` → panneau **Composants (Components)** → **TracesJoueur** → **Détails (Details)** :
- *Traces | Pas* → *Type Preuve Trace Pas* : vide → `DA_TypePreuve_TracePas` ;
- *Traces | Empreintes* → *Type Preuve Empreinte* : vide → `DA_TypePreuve_Empreinte`.

**Compiler**, **Enregistrer**. L'avertissement du journal disparaît.

#### 4.3 Les gants
1. `Contenu/Nettoyeur/Outils` → clic droit → **Classe Blueprint** → **Toutes les classes** → `Gants` → nom `BP_Gants`.
2. Composant **MeshGants** → *Matériau* élément 0 = `MI_Policier_Bleu` (bleu comme des gants jetables, provisoire). Les outils voisins sont blancs ou gris. **Compiler**, **Enregistrer**.
3. Ouvre `Contenu/FirstPerson/Lvl_FirstPerson`, glisse `BP_Gants` dans la vue : *Position* **180 / 70 / 211,5**, rotation 0. Ne touche pas à l'échelle : 0,2 / 0,12 / 0,03 vient du Blueprint.

Ils sont 70 cm devant la rangée des outils : 30 cm les séparent du pied-de-biche et 50 cm du chiffon, donc on ne vise pas l'un pour l'autre.

#### 4.4 Les deux fiches de mission
1. `Contenu/Nettoyeur/Mission` → clic droit sur `DA_Mission_Maison` → **Dupliquer (Duplicate)** → `DA_Mission_Test`. **Dupliquer avant de cocher** : la copie garde la case décochée. **Enregistrer**.
2. `DA_Mission_Maison` → *Mission | Regles* → ***Le joueur commence avec des gants*** **coché**. **Enregistrer**.
3. Dans `Lvl_FirstPerson`, **Organiseur (Outliner)** → `ConfigMission` → **Détails** → *Mission* : `DA_Mission_Maison` → **`DA_Mission_Test`**.
4. `Ctrl+S`.

<a id="notion-asset-partage"></a>
> **Notion nouvelle — Un asset partagé change partout à la fois**
> Un acteur ne contient pas sa fiche : il garde seulement une **référence**, comme une adresse. `L_Maison` et `Lvl_FirstPerson` pointaient vers la même fiche. Cocher une case changeait donc les deux niveaux. Pour les régler séparément, on duplique la fiche et on change l'adresse dans un des deux. Le prix : une copie ne suit plus l'original. Avant de modifier un asset : clic droit → **Visionneuse de références (Reference Viewer)** montre qui l'utilise. (Ajoutée à `doc/notions.md`.)

#### 4.5 Rien d'autre à ajouter au niveau
`BP_TacheSang_1` a derrière elle, vers l'ouest, juste assez de sol plat pour les six pas. Il y a deux caisses et un seau à porter, une caisse à tirer. Aucune tache ajoutée : les 44 points auraient changé.

#### Contour des textes de la ceinture (retouche de l'orchestrateur, 2026-12-23)
`Content/Nettoyeur/Outils/WBP_Ceinture` → **Concepteur (Designer)** → `TextePoids`, puis `TexteMessage` → *Apparence* → **Police (Font)** → **Réglages de contour (Outline Settings)** : *Taille* **1**, *Couleur* noir, opacité 0,9 → **Compiler**, **Enregistrer**. Même raison qu'au chronomètre en T014 : le blanc se perdait sur un sol clair. Contour de 1 et non 2, car ces textes sont petits. Fait par script.

### 5. Compilation et tests
**Compilation :** aucune (pas de code). Blueprints compilés sans erreur.

Le jeu est lancé dans un processus séparé, donc il relit les assets **depuis le disque**. Mesures à 60 images/s fixes, sans image. Les touches sont envoyées par script.

| Pas (`Lvl_FirstPerson`) | Obtenu |
|---|---|
| Marcher de l'est vers l'ouest dans `BP_TacheSang_1` | 6 `BP_Preuve_TracePas` de 28 × 11 cm, de x = 26 à x = −324, tous les 70 cm, gauche et droit ; intensités 1 ; 0,83 ; 0,67 ; 0,5 ; 0,33 ; 0,17 |
| Remarcher dessus / contourner la tache à 95 cm | 0 nouvelle trace / 0 |
| `BP_TacheSang_2` vers l'ouest | 6 pas ; ils descendent la marche de 10 cm, et le dernier est couché sur la rampe (27°) |
| Éponge sur un pas | « E : Nettoyer (Éponge) », effacé en 4 essuyages |

| Empreintes et gants | Obtenu |
|---|---|
| Porter une caisse sans gants | 1 empreinte, non découverte ; elle suit la caisse (écart 0,0 cm) ; toujours 1 après reprise |
| Tirer une caisse sans gants | 1 empreinte sur elle |
| Viser les gants, 4 endroits, caméra à 2,3–2,6 m | visés à chaque fois, avec 6 à 10° de marge de gauche à droite ; chiffon, pied-de-biche et serpillière toujours visables |
| F | « F : Mettre les gants », puis « Poids : 0.0 kg \| Gants mis » ; ceinture et vitesse inchangées |
| Gants mis : porter une caisse, porter le seau, tirer | aucune empreinte |

| Ronde complète sans rien faire, vitesse 1 | Suspicion | Gants au départ |
|---|---|---|
| `Lvl_FirstPerson` | **44** | non |
| `L_Maison` | **40** | oui |

**Écran, captures 1920 × 1080 regardées :**
- « Poids : 3.2 kg | Gants mis » tient au-dessus de la ceinture, centré.
- Écran de résultat avec 19 traces : la plus longue ligne fait environ 1 350 px et laisse 287 px de chaque côté. Rien ne déborde, **aucun widget modifié**. Cette partie-là tournait à 15 images/s : elle prouve la mise en page, pas des mesures. Ses nombres sont cohérents (15 pas + 2 empreintes + 2 taches = 19).

**Journal :** aucun Warning ni Error du jeu.

### 6. Git
Aucun commit.

### 7. Résultat et points ouverts
- Les étapes A à E de la fiche sont faites.
- Avec `M_Tache`, les six pas ont **la même couleur** : la pâleur attend le matériau de `rendu`.
- *(Corrigé ensuite par un contour de 1, voir §4.)* Le texte du poids était blanc sans contour : on le lit mal au-dessus du sol jaune très éclairé. Ce n'est pas un débordement, je ne l'ai pas changé. Correction possible : le même contour que le chronomètre (T014, §4.8) sur `TextePoids` de `WBP_Ceinture`.
- Le personnage du modèle a déjà des mains noires gantées, avec ou sans gants. Seul le texte dit la vérité.
- `DA_Mission_Test` est une copie : une règle changée dans `DA_Mission_Maison` est à reporter à la main.
- **Pas testé :** la touche F physique, une résolution autre que 1920 × 1080, l'empreinte éclairée à la lampe UV et le chiffon avec ces assets, l'évacuation dehors, la serpillière sur un pas, le saut (déjà mesurés par `gameplay-cpp` avec des formes provisoires, sauf la serpillière).

### 8. Pièges pour le fil pédagogique
- Cocher une case dans une fiche utilisée par deux niveaux.
- Cocher d'abord et dupliquer ensuite : la copie serait cochée aussi.
- Ajouter une tache « pour tester » : le score de référence change.

---

## T014 — Lampe UV, empreintes de test, seau à porter — 2026-12-23

**Objectif :** donner au joueur une vraie lampe UV à ramasser, des empreintes à trouver dans le niveau de test, et un seau qui se porte et se redresse.
**Étape du GDD :** étape 8, §7.1 et §5.5 ; décisions D045, D046.
**Branche :** `tache/T014-lampe-uv` (**aucun commit** : l'orchestrateur commite).

> Fait par le MCP Unreal. Le §4 donne les gestes équivalents ; je ne les ai pas rejoués à la souris.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Outils/DA_Outil_LampeUV.uasset` — créé — fiche de l'outil (nom, poids).
- `Content/Nettoyeur/Outils/BP_Outil_LampeUV.uasset` — créé — la lampe.
- `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` — modifié — un réglage dans *Class Defaults* ; graphe non touché.
- `Content/Nettoyeur/Props/BP_Seau.uasset` — modifié — se porte au lieu de se tirer.
- `Content/Nettoyeur/Maps/L_Maison.umap` — modifié — une empreinte retirée.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` — quatre fichiers créés (la lampe et trois empreintes), un modifié (`2/4K/88L8…`, l'empreinte déjà présente). Voir [One File Per Actor](#notion-ofpa).
- `doc/taches/T014-lampe-uv.md`, `doc/notions.md`, ce journal.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucun réglage de projet modifié.

### 4. Étapes dans l'éditeur

#### 4.1 La fiche de l'outil
1. **Navigateur de contenu (Content Browser)** → `Contenu/Nettoyeur/Outils` → clic droit → **Divers (Miscellaneous)** → **Data Asset** → `ToolDataAsset` → nom `DA_Outil_LampeUV`.
2. Double-clic : *Nom Affiche* = `Lampe UV` ; *Poids* = **0,5** ; *Devient Souille* **décoché**. **Enregistrer (Save)**.

Elle n'est dans aucune liste *Outils Compatibles* : la lampe ne nettoie donc pas les empreintes.

#### 4.2 Le Blueprint de la lampe
1. Même dossier → clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes (All Classes)** → `OutilLampeUV` → nom `BP_Outil_LampeUV`. Dupliquer le chiffon donnerait la mauvaise classe parente.
2. Composant **MeshOutil** : *Static Mesh* = `Cylinder` (contenu du moteur) ; *Échelle (Scale)* = **0,04 / 0,04 / 0,2**, soit 4 cm de diamètre et 20 cm de long ; *Matériau* élément 0 = `MI_Corps_Metal` (gris, provisoire).
3. **Class Defaults** → *Donnees Outil* = `DA_Outil_LampeUV` ; *Rotation En Main* → Y (Pitch) = **−90**. Un cylindre est debout : −90 le couche, le haut vers l'avant.
4. *Decalage En Main* laissé à **45 / 25 / −25** : sur la capture, la lampe est en bas à droite, pointée vers l'avant, et ne cache ni le centre ni la ceinture.
5. **LumiereUV** non touchée. **Compiler (Compile)**, **Enregistrer**.

#### 4.3 La touche
`Contenu/FirstPerson/Blueprints/BP_FirstPersonCharacter` → **Class Defaults** → *Outils | Entrees* → *Action Allumer Outil* : vide → **`IA_Lancer`**. **Compiler**, **Enregistrer**. L'avertissement « actions d'outils ne sont pas renseignees » disparaît.

#### 4.4 Le seau
`BP_Seau` → composant **InteractionProfile** → *Allowed Interactions* : [Pull] → **[Grab, Launch]** ; *Redresser En Main* **coché**. **Compiler**, **Enregistrer**.
L'acteur du niveau en hérite sans être réenregistré. Je l'ai laissé en (50 ; −190 ; 211) : debout au sol, c'est une place logique.

#### 4.5 Placer la lampe et les empreintes
Ouvre `Contenu/FirstPerson/Lvl_FirstPerson`.
1. Glisse `BP_Outil_LampeUV` : *Position* **250 / −85 / 212,5**, *Rotation* Y (Pitch) **90** (couchée).
2. Glisse trois fois `BP_PreuveNettoyable`. Pour chacune : *Échelle* **0,25 / 0,25 / 0,005** ; composant **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_Empreinte`.

| Nom | Position | Rotation X (Roll) |
|---|---|---|
| `Empreinte_Mur` | 87,5 / 350 / 287,5 | −90 |
| `Empreinte_DerriereMur` | 87,5 / 370 / 312,5 | 90 |
| `Empreinte_ArretPolice` | −162,5 / −72,5 / 210 | 0 |

3. Sur ces trois-là **et** sur l'ancienne `BP_PreuveNettoyable` : composant **MeshPreuve** → **Collision** → *Collision Presets* = **Custom** → ligne **Pawn** = **Ignore** ([collision personnalisée](#notion-collision-custom)).
4. **Fichier → Tout enregistrer (Save All)**.

La position tombe sur un **coin** : le pivot de `SM_Cube` n'est pas au centre. Le centre est à 12,5 cm.

<a id="notion-face-objet-plat"></a>
> **Notion nouvelle — De quel côté regarde un objet plat**
> Un objet plat posé au sol montre sa face du dessus : son axe **+Z local** (la flèche bleue). Sur un mur, c'est encore cette face que le joueur doit voir : on tourne l'objet jusqu'à ce que la flèche bleue sorte du mur. Pour la vérifier, passe le repère du viewport en **local** (icône globe / cube). Avec la rotation inverse, l'objet est au même endroit mais montre son dessous : invisible avec un cube uni, faux dès qu'il a un motif. (Ajoutée à `doc/notions.md`.)

Je m'étais d'abord trompé de sens sur les deux empreintes du mur ; corrigé avant d'enregistrer.

#### 4.6 Retirer l'empreinte de `L_Maison`
1. Ouvre `Contenu/Nettoyeur/Maps/L_Maison`. Dans l'**Organiseur (Outliner)**, dossier `Preuves`, sélectionne `Empreinte_TableCuisine`.
2. Note ses réglages (flèches de réinitialisation dans **Détails** = [valeurs surchargées](#notion-valeur-surchargee)). Ils sont dans la fiche T014.
3. **Suppr**, puis `Ctrl+S`.

Contrôle : j'ai comparé tous les acteurs avant le retrait et après relecture du disque (nom, classe, dossier, tags, positions, meshes, matériaux, collisions, type de preuve). 103 → 102 acteurs, un seul retiré, **aucun autre changement**.

À l'enregistrement, l'éditeur a affiché « Extraction impossible depuis le contrôle de révision » pour `L_Maison`. Le fichier a bien été écrit : la relecture ci-dessus le prouve.

#### 4.7 La lampe orange du niveau de test (retouche de l'orchestrateur, 2026-12-23)
`Lvl_FirstPerson` → **Organiseur (Outliner)** → `PointLight_Orange` → **Détails** → *Lumière (Light)* → *Intensité (Intensity)* : **8 000 → 60** candelas, comme les pièces de `L_Maison` → **Ctrl+S**. À 8 000, elle noyait le violet de la lampe UV. Couleur et position inchangées. Fait par script.

#### 4.8 Chronomètre en haut, textes lisibles (retouche de l'orchestrateur, 2026-12-23)
1. `Content/Nettoyeur/Mission/WBP_HudMission` → **Concepteur (Designer)** → `TexteChrono` → **Détails** → *Emplacement (Slot)* → **Ancres (Anchors)** : préréglage **haut-centre** au lieu de **centre** ; *Position* 0 / 30 ; *Alignement* 0,5 / 0. L'ancre est le point de l'écran d'où se mesure la position : avec l'ancre au centre, « 30 » voulait dire 30 sous le viseur.
2. Même élément → *Apparence* → **Police (Font)** → **Réglages de contour (Outline Settings)** : *Taille* **2**, *Couleur* noir, opacité 0,9.
3. `Content/Nettoyeur/WBP_Interaction` → `TexteInteraction` : même contour. Position inchangée.
4. **Compiler**, **Enregistrer** les deux.

Un contour plutôt qu'un fond : le texte est caché par le C++ quand il est vide, mais un fond séparé resterait affiché. Fait par script.

### 5. Compilation et tests
**Compilation :** aucune (pas de code). Blueprints compilés sans erreur.

**Relecture depuis le disque**, dans un processus de jeu neuf : parent, références, réglages des tableaux ci-dessus présents ; seau placé [Grab, Launch], redressement oui, *Pawn* = Ignore, 1,2 kg ; lampe 0,5 kg.

**En jeu, `Lvl_FirstPerson`, sans image, 60 images/s.** Les actions des touches sont envoyées par script. À la main : Play, puis F, 1, clic gauche.

| Essai | Obtenu |
|---|---|
| Viser la lampe à 1,8 m | « F : Ramasser (Lampe UV) » |
| F, puis 1 | rangée dans l'emplacement 1, puis en main ; « Clic gauche : Allumer la lampe » |
| Viser `Empreinte_Mur`, lampe éteinte | la visée touche le mur, aucun prompt de l'empreinte |
| Clic gauche | allumée ; `Empreinte_Mur` découverte et visable ; `Empreinte_DerriereMur` non ; « Éteindre la lampe » |
| Se détourner, éteindre | elle reste découverte ; « Il faut : Chiffon » |
| Seau couché (82°), prendre | 0,3° en main après 2 s ; reposé debout |
| Seau retourné (180°), prendre | 0,4° en main ; reposé debout |
| Clic gauche en portant le seau | arme le lancer |
| Lampe au sol pendant 90 s | glisse de 2 cm puis reste immobile |
| Avertissement sur la touche non réglée | absent ; aucun Warning ni Error dans les trois journaux d'essai |

**Rondes complètes, vitesse 1, 60 images/s :**

| Niveau, sans rien faire | Preuves vues | Suspicion |
|---|---|---|
| `L_Maison` | 11 | **40** |
| `Lvl_FirstPerson` | 7, dont `Empreinte_ArretPolice` (point 3) et `Empreinte_Mur` (point 4) à l'UV | 44 |

**Dans l'éditeur, avec image :** la lampe se ramasse, s'allume et révèle `Empreinte_Mur` ; captures regardées. À 3 images/s en arrière-plan, le seau retourné n'était qu'à 37° après 2 s et je l'ai reposé couché. Le même essai passe à 60 images/s : c'est la lenteur de l'éditeur, pas un réglage.

### 6. Git
Aucun commit.

### 7. Résultat et points ouverts
- L'aspect UV des empreintes et les lumières restent à faire par `rendu`. Sous la lumière orange de `Lvl_FirstPerson`, le faisceau se voit à peine.
- L'empreinte déjà présente dépasse seulement en partie de la caisse `BP_ObjetPull_Test`, posée dessus. Je n'ai déplacé ni l'une ni l'autre.
- La police voit aussi `Empreinte_Mur` : voulu ou non, cela ne gêne pas les essais.
- **Pas testé :** la vraie touche de la souris, le chiffon sur ces empreintes, G lampe allumée, `Empreinte_DerriereMur` éclairée depuis l'arrière, l'empreinte sous la caisse.

### 8. Pièges pour le fil pédagogique
- Dupliquer un autre outil pour faire la lampe : la classe parente serait fausse.
- Coller un objet plat au mur à l'envers : rien ne le montre tant que le matériau est uni.
- Juger un ressort physique dans un éditeur à 3 images/s.

## A001 — Import du seau (test du pipeline) et `BP_Seau` — 2026-12-22

**Objectif :** faire entrer dans le jeu le premier objet modélisé dans Blender, le rendre tirable (touche R), et vérifier par des mesures les réglages d'import de `doc/art/pipeline.md` §8.
**Étape du GDD :** préparation de l'étape 9, §6.2 (objets physiques).
**Branche :** `art/A001-test-pipeline` (non changée, **aucun commit** : consigne de l'orchestrateur).

> Import, Blueprint et essais ont été faits par le MCP Unreal. Le §4 donne les gestes équivalents dans l'éditeur ; je ne les ai pas rejoués à la souris. Pour les options de la fenêtre d'import, je donne le nom **anglais** : je n'ai pas relevé leur traduction dans l'éditeur français. *Offset Rotation* et *Import Collisions* sont les noms écrits dans le code d'Unreal 5.7 (relevés par `qa`, vérifiés).

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Props/SM_Seau.uasset` — créé — le mesh importé de `Art/Export/Props/SM_Seau.fbx`.
- `Content/Nettoyeur/Props/BP_Seau.uasset` — créé — le seau physique et tirable.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/B/1H/B659IREJS6736T067FVCN1.uasset` — créé — l'acteur `BP_Seau` placé dans le niveau (voir [One File Per Actor](#notion-ofpa)). Le fichier `Lvl_FirstPerson.umap` lui-même ne change pas.
- `doc/agents/editeur-contenu.md`, `doc/notions.md`, `doc/taches/A001-test-pipeline-seau.md` — modifiés.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucun réglage de projet modifié.

### 4. Étapes dans l'éditeur

#### 4.1 Importer le mesh
1. **Navigateur de contenu (Content Browser)** → `Contenu/Nettoyeur/Props` → **Importer (Import)** → `Art/Export/Props/SM_Seau.fbx`.
2. Dans la fenêtre d'options ([Interchange](#notion-interchange)) :

| Option | Valeur | Pourquoi |
|---|---|---|
| Import Static Meshes | coché | c'est un objet fixe |
| Import Skeletal Meshes / Import Animations | décochés | ni os ni animation |
| Combine Static Meshes | coché | pipeline §8 |
| **Build Nanite** | **décoché** (coché par défaut) | voir §7 |
| **Import Collisions** | **coché** | sinon la forme `UCX_` du FBX n'est pas importée non plus |
| **Fallback Collision Type** | **None** (*Convex 18DOP* par défaut) | interdit à Unreal d'inventer une collision si aucune `UCX_` n'est trouvée |
| **Recompute Normals** | **décoché** (coché par défaut) | garde les arêtes nettes faites dans Blender (essai ci-dessous) |
| Import Materials / Import Textures | décochés | pipeline §8 |

3. **Importer**.
4. Double-clic sur `SM_Seau` → **Détails (Details)** → **Emplacements de matériau (Material Slots)** → élément `MI_Seau` → choisis `MI_Corps_Metal` (gris uni, déjà dans le projet). C'est **provisoire** : le matériau par défaut est un damier qui gêne pour juger la forme. **Enregistrer (Save)**.

> **Notion nouvelle — Recalculer les normales à l'import (*Recompute Normals*)** <a id="notion-recompute-normals"></a>
> Une [normale](blender-modelisation.md) dit dans quelle direction un point « regarde », donc comment il prend la lumière. À une arête nette, un même point a **deux** normales, une par côté : c'est ce qui rend l'angle visible. Le FBX contient les normales choisies dans Blender. Si *Recompute Normals* est coché, Unreal les jette et les recalcule. (Ajoutée à `doc/notions.md`.)

> **Notion nouvelle — Collision importée et collision de repli (*Import Collisions*, *Fallback Collision Type*)** <a id="notion-collision-repli"></a>
> L'ancienne case *Generate Missing Collision* est remplacée par deux réglages. *Import Collisions* autorise l'import des formes `UCX_` ; *Fallback Collision Type* dit quoi fabriquer **s'il n'y en a pas**. Pour un objet qui a ses `UCX_` : *Import Collisions* coché et repli sur **None**. (Ajoutée à `doc/notions.md`.)

**Mesures** (éditeur de mesh → **Détails** et texte du viewport ; vue **Collision simple** pour la forme verte) :

| Contrôle | Attendu | Mesuré dans Unreal |
|---|---|---|
| Assets créés | 1 mesh | 1 (`SM_Seau`) ; la forme `UCX_` n'est pas devenue un mesh |
| Dimensions X × Y × Z | ≈ 30 × 30 × 30 cm | **30,0 × 30,1 × 30,0 cm** |
| Pivot | centre de la base | X et Y centrés, bas à **Z = 0** |
| Triangles / UV | 1 480 / 1 | **1 480 / 1** |
| Emplacements de matériau | 1 | 1, nommé `MI_Seau` |
| Collision simple | 1 forme convexe | **1 convexe, 32 sommets**, de Z = 0 à 30, rayon 10,9 → 15,4 cm |
| Faces retournées | 0 | 0 |
| **Avant (poignée)** | **+X** | +Y au premier import, **+X après le réimport du §4.4** |
| Avertissements d'import | aucun | aucun dans le journal de l'éditeur |

**Essai — les normales.** Le même FBX importé deux fois, dans un dossier d'essai supprimé ensuite :

| *Recompute Normals* | Points avec 2 normales (sur 750) | Résultat |
|---|---|---|
| coché (défaut) | **0** | toutes les arêtes nettes sont perdues |
| **décoché** | **280** | arêtes nettes gardées |

**Essai — l'orientation.** Dans Blender l'avant est vers −Y. Unreal inverse l'axe Y à l'import, donc −Y devient +Y. Trois variantes, supprimées après mesure :

| Réglage d'import | Avant obtenu |
|---|---|
| par défaut (premier import) | **+Y** |
| *Force Front X Axis* coché (écarté, §4.4) | **+X** |
| ***Offset Rotation*, lacet (Yaw) = −90°** (**état livré**, §4.4) | **+X**, mêmes sommets que la ligne précédente |
| *Offset Rotation*, lacet (Yaw) = +90° | −X |

La collision tourne avec le mesh dans les variantes. Réglage retenu et application : §4.4.

> **Notion nouvelle — Mettre l'avant sur +X à l'import (*Offset Rotation*, *Force Front X Axis*)** <a id="notion-force-front-x"></a>
> Dans Unreal, « devant » est l'axe **+X** : c'est la flèche rouge, et c'est ce que rend *Get Actor Forward Vector*. Un objet dont l'avant regarde +Y paraît donc tourné d'un quart de tour pour le code. Deux options tournent l'objet pendant l'import : *Offset Rotation* (un angle choisi, mémorisé dans l'asset) et *Force Front X Axis* (une case, oubliée au réimport, voir §4.4). (Ajoutée à `doc/notions.md`.)

#### 4.2 Créer `BP_Seau`
Modèle : `BP_ObjetPull_Test`, relu avant (mesh en racine, *PhysicsActor*, profil [Pull]).
1. Dans `Contenu/Nettoyeur/Props`, clic droit → **Classe Blueprint (Blueprint Class)** → **Acteur (Actor)** → nomme-la `BP_Seau`, puis double-clic.
2. Panneau **Composants (Components)** → **Ajouter (Add)** → **Static Mesh**, nommé `StaticMesh`. Glisse-le **sur** `DefaultSceneRoot` pour en faire la [nouvelle racine](#notion-changer-racine).
3. `StaticMesh` sélectionné, panneau **Détails** :
   - *Static Mesh* = `SM_Seau` ; *Mobilité (Mobility)* = **Déplaçable (Movable)** ;
   - *Collision Presets* = **PhysicsActor** ; *Simulate Physics* **coché** ; puis la correction du §4.5 (*Pawn* = Ignore) ;
   - *Mass (kg)* : case cochée, **1,2** ([masse imposée](#notion-masse-override)). Estimation pour un seau vide de 30 cm. Sans elle, Unreal calculerait la masse d'un bloc **plein**, car la collision est pleine.
4. **Ajouter** → **Interaction Profile**, nommé `InteractionProfile` → **Détails** → *Allowed Interactions* → **+** → **Pull**.
5. **Compiler (Compile)** puis **Enregistrer (Save)**. L'Event Graph reste vide.

#### 4.3 Placer le seau
1. **Fichier → Ouvrir un niveau** → `Contenu/FirstPerson/Lvl_FirstPerson`.
2. Glisse `BP_Seau` dans le viewport. **Détails** → *Position* = **50 / −190 / 211**, *Rotation* = 0 / 0 / 0. Le sol de la plateforme est à Z = 210.
3. `Ctrl+S`. Aucun autre acteur n'a été déplacé.

Pourquoi ici : c'est la zone des objets de test, et le trajet du policier passe à environ 90 cm. Sa capsule fait 35 cm de rayon, il ne touche donc pas le seau.

#### 4.4 Réimporter avec l'avant sur +X (décision D044)
**Réglage retenu :** *Offset Rotation*, lacet (Yaw) = **−90°** ; *Force Front X Axis* **décoché** ; le reste comme au §4.1.
1. Clic droit sur `SM_Seau` → **Réimporter (Reimport)**, avec ce réglage. Fait par le MCP avec la fonction de réimport d'Unreal, sur le même asset ; je ne l'ai pas refait à la souris, ni vérifié où la fenêtre montre cette option pendant un réimport.
2. **Enregistrer (Save)**.

| Contrôle | Après réimport |
|---|---|
| Avant (poignée) | **+X** |
| Dimensions X × Y × Z | **30,1 × 30,0 × 30,0 cm**, bas à Z = 0 |
| Triangles / UV | 1 480 / 1 |
| Points avec 2 normales | 280 : arêtes nettes gardées |
| Collision | 1 convexe, tournée avec le mesh |
| Matériau, Nanite | `MI_Corps_Metal` conservé, Nanite non |
| `BP_Seau` et l'acteur placé | pointent toujours vers `SM_Seau` ; physique, masse 1,2 kg, [Pull] et position inchangés |

**Contrôle du réimport.** Asset enregistré, relu depuis le disque, puis réimporté **deux fois** sans rien préciser : mêmes valeurs à chaque fois. La rotation est mémorisée et **ne se cumule pas**. *Import Collisions*, *Fallback Collision Type*, *Recompute Normals* et Nanite sont mémorisés aussi.

**Pourquoi *Force Front X Axis* a été écarté.** Je l'avais d'abord appliqué : l'avant arrivait bien sur +X. Mais cette case n'est pas enregistrée dans l'asset : après relecture depuis le disque, un réimport simple a remis l'avant sur **+Y**. Le code d'Unreal 5.7 le confirme : `UInterchangeAssetImportData::Serialize` écrit les réglages du pipeline (dont *Offset Rotation*), pas ceux du lecteur FBX (dont *Force Front X Axis*). Les deux donnent les mêmes sommets. **Ne pas les cumuler** : cela ferait deux quarts de tour.

`BP_Seau` et l'acteur du niveau ont été réenregistrés sans changement de valeur : la relecture du mesh les avait marqués modifiés.

#### 4.5 Correction D1 : le joueur ne touche plus le seau (D045)
**Défaut trouvé par `qa` :** poussé ou tiré contre un mur, le seau traversait le décor. *PhysicsActor* bloque la capsule du joueur ; un objet de 1,2 kg coincé entre elle et un mur est éjecté. Même problème et même remède que pour les outils et la housse, qui le règlent en C++ ; ici, un réglage du Blueprint suffit.
1. Ouvre `BP_Seau`, composant `StaticMesh`, panneau **Détails** → **Collision**.
2. *Collision Presets* → **Custom** (voir [Collision personnalisée](#notion-collision-custom)). Garde *Collision Enabled* = **Query and Physics** et *Object Type* = **PhysicsBody**.
3. Ligne **Pawn** → **Ignore**. Toutes les autres restent sur **Block** : *Visibility* (la visée), *WorldStatic* (murs et sol), *PhysicsBody*, etc.
4. *Can Character Step Up On* = **No** (il était sur Yes).
5. **Compiler**, **Enregistrer**.

Relu depuis le disque : réglages présents. L'acteur placé dans `Lvl_FirstPerson` en hérite, sans surcharge de collision. Il ne les a montrés qu'après rechargement du niveau ; juste après la relecture du Blueprint, il affichait encore l'ancien profil.

Conséquence voulue : le joueur **traverse** le seau au lieu de le pousser du pied. Les amortissements ajoutés aux outils n'ont pas été repris (hors demande).

### 4 bis. Export / import
- `Art/Export/Props/SM_Seau.fbx` → `Content/Nettoyeur/Props/SM_Seau`.
- Écarts avec `doc/art/pipeline.md` §8 : *Import Collisions* **coché** avec repli **None** (le pipeline dit *Generate Missing Collision* décoché) ; *Recompute Normals* **décoché** (absent du pipeline) ; `MI_Corps_Metal` au lieu de `MI_Gris`, qui n'existe pas.
- Mesures : tableau du §4.1.

### 5. Compilation et tests
- Compilation C++ : sans objet. `BP_Seau` compile.
- Essais en Play dans `Lvl_FirstPerson`, avec les vraies Input Actions du joueur (*IA_Move*, *IA_Pull*, *IA_Essuyer*) envoyées par script. Le regard, lui, était orienté directement. Pour les chutes, le seau était replacé pendant le Play, ce que le jeu ne fait pas. L'éditeur tournait à environ 3 images/s : temps ralenti avec [`slomo`](#notion-slomo-pie), 0,25 en général et 0,05 pour la traction.

| Essai | Attendu | Obtenu |
|---|---|---|
| Départ | se pose | Z 211 → **210,0**, droit, immobile |
| Viser, à 1,3 m | prompt | « R (maintenir) : Tirer » |
| R maintenu, marche arrière, seau debout | glisse | suit le joueur, 0,8 à 1,6 cm au-dessus du sol, penche de **4,5°** au plus, prompt masqué |
| Lâcher R | se pose | lâché, droit, à Z 210,0 en 0,5 s ; immobile au contrôle fait 6 s après |
| Tourner le regard de 57° en tirant | tourne avec | seau tourné de 57° |
| Chute de 1,2 m, droit | se pose | debout, en 2,0 s |
| Chute de 1,2 m, penché | tombe | finit à l'envers, ouverture au sol, en 2,7 s |
| Couché sur l'anse | ne tremble pas | stable, incliné à 81,6°, endormi après 3 s |
| Tirer le seau couché | glisse couché | oui, reste couché |
| Couché, lancé à 150 cm/s | roule | roule en courbe (il est conique), arrêt en 7,7 s |
| Tirer `BP_ObjetPull_Test` | inchangé | prompt, tiré puis lâché |
| Nettoyer `BP_TacheSang_1`, éponge en main | inchangé | « E : Nettoyer (Éponge) », tache disparue |

- **Après le réimport (+X, fait alors avec *Force Front X Axis* ; mêmes sommets et même collision que la version livrée)**, nouvel essai court en Play : se pose à Z 210,0, prompt affiché, tiré (penche de 2,3° au point mesuré), lâché, se repose droit en 0,7 s ; couché, il est stable et s'endort. Les essais du tableau datent d'avant le réimport.
- **Après la correction D1** (Play, `slomo` 0,05 pour les passages) : prompt inchangé ; joueur passé à travers le seau **3 fois sur 3**, le seau ne bouge pas ; seau tiré en avançant 1,5 s contre `Mur_Cachette` **3 fois**, il reste du côté du joueur et ne passe pas sous le sol. Lâché là, il finit droit, couché ou appuyé, à cheval sur le bord de la plateforme.
- **Aspect** (captures relues) : debout, l'intérieur est visible, sans trou, l'anse est propre. Couché sur l'anse, la poignée entre dans le sol de **14 mm** (calculé avec les sommets du mesh). On la voit s'enfoncer de près ; je ne la trouve pas gênante à hauteur de joueur.
- Pendant le Play, l'éditeur affichait « Video memory has been exhausted », environ 600 Mo de trop. Blender était ouvert en même temps ; je n'ai pas cherché la cause.

### 6. Git
Aucun commit. À committer : les trois `.uasset` du §1 et les trois fichiers de doc. `git check-attr filter` sur `SM_Seau.uasset` → **lfs**.

### 7. Résultat et points ouverts
- **Orientation : réglée, l'avant est sur +X** (*Offset Rotation*, lacet −90°, D044). Pour les meshes à os, à tester à part.
- **Nanite : non** (retenu en D044) pour les props de cette taille. Nanite sert surtout aux meshes très denses ; à 1 480 triangles, le gain attendu est négligeable. C'est un raisonnement, je n'ai pas mesuré les performances. Attention, la case est **cochée par défaut**.
- `SM_TacheSang` (J001) a été importée avec *Recompute Normals* coché. Non modifiée.
- **Pas testé :** le jeu à vitesse et fluidité normales, à la main ; le **Reimport** par le menu, à la souris ; le choc avec le policier, dont la capsule est aussi concernée par *Pawn* = Ignore.
- L'éditeur signale comme modifiés `SM_Cylinder` et `SM_QuarterCylinder` (`Content/LevelPrototyping/Meshes`). Ils sont apparus dans cette liste pendant mes imports d'essai, cause inconnue. **Je ne les ai pas enregistrés**, et `git status` ne montre aucun changement dans `Content/LevelPrototyping` ; répondre « ne pas enregistrer » à la fermeture.

### 8. Pièges pour le fil pédagogique
- Décocher *Import Collisions* parce qu'on a déjà des `UCX_` : on perd justement les `UCX_`.
- *Recompute Normals* coché : l'objet paraît mou, et on cherche l'erreur dans Blender alors qu'elle est à l'import.
- *Force Front X Axis* est oublié quand l'asset est relu depuis le disque : un réimport simple remet l'avant sur +Y.
- Un objet léger qui bloque le joueur finit éjecté à travers un mur. Essayer aussi contre les murs, pas seulement en terrain dégagé.
- Un objet rond cache un problème d'orientation : c'est l'anse qui l'a révélé.

## T012 — Exécutable du Sprint 1 (packaging Development et Shipping) — 2026-12-14

**Objectif :** transformer le projet en un **jeu Windows autonome** (`Nettoyeur.exe`) qu'on lance sans Unreal : menu principal → maison → mission → résultat → menu → Quitter. Deux versions : **Development** (pour tester, console active) et **Shipping** (le livrable du sprint).
**Étape du GDD :** fin du Sprint 1 (D023, D024) — aucune fonctionnalité nouvelle.
**Branche :** `tache/T012-executable` (non changée, **aucun commit** : l'orchestrateur commite). Aucun C++ touché, aucun asset modifié.

> Tout a été fait **éditeur fermé**, en ligne de commande (PowerShell). Chaque réglage est retraduit en clics dans *Project Settings* (§3), et la commande de packaging en clics dans le menu *Platforms* (§4.2).

### 1. Fichiers créés / modifiés
- `Config/DefaultGame.ini` — **modifié** : nom et description du projet ; réglages de packaging (configuration de build, cartes à inclure).
- `.gitignore` — **modifié** : `Builds/` (les exécutables ne sont jamais versionnés) et `Build/*/FileOpenOrder/` (journaux produits par le cook, voir §7).
- `Config/DefaultEngine.ini` — **vérifié, non modifié** : `GameDefaultMap=/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal` (réglé en T007).
- **Produits, non versionnés** : `Builds/Sprint01/Development/Windows/` et `Builds/Sprint01/Shipping/Windows/` (les deux exécutables) ; `Saved/Cooked/Windows/` (contenu cuit, dossier de travail du moteur).
- Doc : cette entrée, `doc/notions.md` (6 notions), `doc/taches/T012-executable.md` (réalisation, procédure de test, statut).

### 2. Implémentation du code
Aucune.

### 3. Configuration
Tous les réglages ci-dessous sont dans `Config/DefaultGame.ini`. Dans l'éditeur, on les fait par **Modifier (Edit) → Paramètres du projet (Project Settings)** ; l'éditeur écrit lui-même ces lignes dans le `.ini`.

| Réglage dans l'éditeur | Ligne du `.ini` | Avant → après | Pourquoi |
|---|---|---|---|
| *Projet (Project) → Description → À propos (About) → Nom du projet (Project Name)* | `[/Script/EngineSettings.GeneralProjectSettings]` `ProjectName=Nettoyeur` | vide → **Nettoyeur** | Nom du jeu (fiche : « Nettoyeur ») |
| *Projet → Description → À propos → Description* | même section, `Description=Nettoyeur - simulation FPS : nettoyer une scene de crime avant l'inspection (Sprint 1)` | vide → ce texte | Description courte du jeu (sans accents pour rester en ASCII dans le `.ini`) |
| *Projet → Packaging → Projet (Project) → Configuration de build (Build Configuration)* | `[/Script/UnrealEd.ProjectPackagingSettings]` `BuildConfiguration=PPBC_Shipping` | Development (défaut) → **Shipping** | La version livrée est la Shipping ; c'est la configuration utilisée par *Platforms → Windows → Package Project*. Pour une Development, voir §4.2 |
| *Projet → Packaging → Packaging → (flèche ▾ des options avancées) → Liste des cartes à inclure dans un build packagé (List of maps to include in a packaged build)* : bouton **+** deux fois, puis les « … » de chaque ligne pour choisir la carte | `+MapsToCook=(FilePath="/Game/Nettoyeur/Maps/L_MenuPrincipal")` et `+MapsToCook=(FilePath="/Game/Nettoyeur/Maps/L_Maison")` | liste vide → **2 cartes** | Liste vide = le cook prend **toutes** les cartes du projet, y compris `Lvl_FirstPerson` et `L_Maison01` (niveaux de test). Avec la liste, seules ces deux cartes et ce qu'elles référencent sont cuites |
| *Projet → Cartes et modes (Maps & Modes) → Carte par défaut du jeu (Game Default Map)* | `DefaultEngine.ini`, `GameDefaultMap=…L_MenuPrincipal` | inchangé | Le jeu démarre sur le menu (T007) |

Pas d'icône ni d'écran de démarrage personnalisés (valeurs par défaut, comme le dit la fiche). Le **dossier de sortie** n'est pas un réglage du projet : dans l'éditeur, *Package Project* le demande à chaque fois (§4.2) ; en ligne de commande, c'est l'option `-stagingdirectory`.

### 4. Étapes

#### 4.1 Avant de packager
1. **Fermer l'éditeur Unreal** (le cook ouvre le projet dans un éditeur sans fenêtre, `UnrealEditor-Cmd.exe` ; deux éditeurs sur les mêmes fichiers peuvent se gêner). Vérifier dans PowerShell : `Get-Process UnrealEditor` ne renvoie rien.
2. Vérifier la **place disque** : il faut compter **≈ 5 Go libres** pour les deux builds (voir §7, piège 1).

#### 4.2 Packager — ligne de commande (ce qui a été fait) et équivalent dans l'éditeur
Commande lancée dans **PowerShell** (pas Git Bash : l'espace de « Program Files » le fait échouer), depuis n'importe quel dossier :

```powershell
$p = "C:/Users/ouz_s/Documents/Unreal Projects/Nettoyeur_PFR_gtech"
& "C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun `
  -project="$p/Nettoyeur.uproject" -target=Nettoyeur -platform=Win64 `
  -clientconfig=Development `
  -build -cook -stage -pak `
  -stagingdirectory="$p/Builds/Sprint01/Development" `
  -noP4 -utf8output -unattended -nocompileeditor
```
Pour la Shipping : la même commande avec `-clientconfig=Shipping` et `-stagingdirectory="$p/Builds/Sprint01/Shipping"`.

Ce que veut dire chaque option ([notion BuildCookRun](#notion-packaging-buildcookrun)) :
- `RunUAT.bat BuildCookRun` : lance l'**Unreal Automation Tool**, le programme qui enchaîne toutes les étapes du packaging.
- `-project` : le `.uproject` ; `-target=Nettoyeur` : la cible **jeu** (`Source/Nettoyeur.Target.cs`), pas la cible éditeur ; `-platform=Win64` : Windows 64 bits.
- `-clientconfig=Development|Shipping` : la [configuration](#notion-development-shipping).
- `-build` : compile le C++ du jeu ; `-cook` : [cuit](#notion-cook) le contenu ; `-stage` : copie tout ce qu'il faut pour jouer dans un dossier ([staging](#notion-staging-archive)) ; `-pak` : range le contenu dans des [fichiers pak](#notion-pak-iostore).
- `-stagingdirectory` : où écrire le jeu prêt à lancer (le jeu est dans le sous-dossier `Windows/`).
- `-noP4` : pas de Perforce (on utilise Git) ; `-utf8output` : journal lisible avec les accents ; `-unattended` : aucune fenêtre de question ; `-nocompileeditor` : ne recompile pas l'éditeur (il est déjà à jour, le cook s'en sert tel quel).
- **Écart avec la consigne** : la consigne proposait `-archive -archivedirectory=…`. L'archive est une **copie** du dossier de staging (par défaut `Saved/StagedBuilds/`) ; avec seulement 8 Go libres sur `C:`, j'ai écrit le staging **directement** dans `Builds/Sprint01/<Config>` : on obtient exactement le même dossier `Windows/`, sans copie en double (≈ 1,8 Go économisés) et sans rien écrire dans `Saved/StagedBuilds`.

**Équivalent dans l'éditeur** (ce que le développeur fera la prochaine fois) :
1. Barre d'outils du haut → menu **Plates-formes (Platforms)** → **Windows** → **Configuration binaire (Binary Configuration)** → **Development** (ou **Shipping**).
2. Même menu → **Windows** → **Packager le projet (Package Project)**.
3. Dans la fenêtre de choix de dossier, créer/choisir `Builds/Sprint01/Development` (ou `…/Shipping`) → **Sélectionner un dossier**.
4. Une notification « Packaging project for Windows… » apparaît en bas à droite ; **Afficher le journal (Show Output Log)** pour suivre. À la fin : « Packaging complete » (ou « Packaging failed » + le message dans l'Output Log, catégorie `UATHelper`).
5. Le jeu est dans `Builds/Sprint01/<Config>/Windows/`.

#### 4.3 Résultats des deux builds
| | Development | Shipping |
|---|---|---|
| Durée totale | **6 min 03 s** | **1 min 04 s** |
| Compilation du C++ du jeu | 95 s (9 actions) | 36 s (fichiers intermédiaires Shipping déjà présents) |
| Cook | 260 s — **593 paquets**, `Success - 0 error(s), 0 warning(s)` | 20 s — 593 paquets, 0 erreur, 0 avertissement (les shaders étaient déjà dans le cache, voir [cook](#notion-cook)) |
| Stage + pak | ≈ 8 s | ≈ 6 s |
| Taille du dossier `Windows/` | **≈ 1,05 Go** | **≈ 723 Mo** |
| dont exe / symboles `.pdb` | `Nettoyeur.exe` 316 Mo / `Nettoyeur.pdb` 356 Mo | `Nettoyeur-Win64-Shipping.exe` 170 Mo / `.pdb` 230 Mo |
| dont contenu (paks) | ≈ 280 Mo (`Nettoyeur-Windows.ucas` 267 Mo + `.pak` 10,6 Mo + `.utoc` + `global.*`) | ≈ 282 Mo (`.ucas` 280 Mo) |

**Avertissements :** aucun, ni à la compilation, ni au cook (`0 error(s), 0 warning(s)` dans les deux cas). Aucun asset référencé manquant, aucun asset non cuit signalé.

**Cartes cuites** (manifeste `Manifest_UFSFiles_Win64.txt` dans `Windows/`) : `L_MenuPrincipal.umap`, `L_Maison.umap` et `Engine/Maps/Entry.umap` (petite carte vide du moteur, toujours incluse). **Pas** de `Lvl_FirstPerson` ni de `L_Maison01`. 128 fichiers de `Content/Nettoyeur` sont inclus. Des assets de `Content/FirstPerson` le sont aussi (`BP_FirstPersonCharacter`, `BP_FirstPersonGameMode`, `ABP_FP_Copy`, etc.) : c'est normal, le personnage du jeu hérite du template First Person et `GlobalDefaultGameMode` pointe sur `BP_FirstPersonGameMode`.

### 5. Compilation et tests
- **Compilation :** par `BuildCookRun -build` (ci-dessus) → `Result: Succeeded` pour Development et Shipping.
- **Lancement Development (automatisé, éditeur fermé)** — l'exe lancé est `Builds/Sprint01/Development/Windows/Nettoyeur/Binaries/Win64/Nettoyeur.exe` (le vrai jeu ; `Windows/Nettoyeur.exe` n'est qu'un petit lanceur qui démarre celui-ci). Après chaque essai, le processus a été fermé par son PID. Journal de l'exe : `Builds/Sprint01/Development/Windows/Nettoyeur/Saved/Logs/Nettoyeur.log` ([notion](#notion-log-executable)).
  1. `Nettoyeur.exe -log -windowed -ResX=1280 -ResY=720` → `LoadMap: /Game/Nettoyeur/Maps/L_MenuPrincipal` en 0,06 s ; fenêtre « NETTOYEUR / Jouer / Quitter » (capture vérifiée). Le processus est vivant au bout de 25 s.
  2. `Nettoyeur.exe /Game/Nettoyeur/Maps/L_Maison -log -windowed -ResX=1280 -ResY=720 -ExecCmds="Nettoyeur.ListePreuves, Nettoyeur.Ronde.Vitesse 5, Nettoyeur.Mission.Echapper"` (la carte en premier argument court-circuite le menu ; `-ExecCmds` tape des commandes console au démarrage) → `Mission demarree : DA_Mission_Maison (Mission 1 — La maison), chrono 480 s, seuil 25.0 %` ; **13 preuves, Total maximal = 53.00**, `Corps_Demembre` 12 (surchargée), aucune évacuée ; `Le joueur s'echappe`, `Camera : la vue suit le policier Policier_1 (troisieme personne)`, `0 objet(s) emporte(s)` ; ronde complète (arrêts 0, 3, 4, 6, 8, 10, 12, 14, 16, 19) ; `ECHEC | Raison = Echappe | Score final = 75.5 % | Vues = 11 | Restantes = 2` — **identique à l'éditeur** (T011 Q15).
  3. Même lancement avec `-ExecCmds="Nettoyeur.Ronde.Vitesse 2, Nettoyeur.Mission.Duree 3"` (le joueur reste au point de départ, dans l'entrée) → `Fin du chrono : la police arrive`, `Policier_1 voit le joueur`, `arrestation`, `ECHEC | Raison = Arrete | 75.5 %`.
  4. Captures d'écran : la maison est éclairée, matériaux corrects (murs, sol, sang, policier bleu), tableau de mission lisible avec accents, chrono 07:54, réticule, ceinture 1–4 et « Poids : 0.0 kg » ; pendant la ronde, vue en 3e personne derrière le policier, texte « La police inspecte… », **zone jaune-orangé translucide du champ de vision visible au sol** (D038), y compris par la fenêtre. Aucun matériau gris à damier.
  - Dans les 4 journaux : **aucune ligne Warning ni Error**. Les seules lignes « Failed to load 'aqProf.dll' / 'VtuneApi.dll' / 'WinPixGpuCapturer.dll' » sont normales : la Development cherche des outils de profilage facultatifs qui ne sont pas installés.
- **Lancement Shipping** — `Builds/Sprint01/Shipping/Windows/Nettoyeur.exe -windowed -ResX=1280 -ResY=720` : deux processus (`Nettoyeur` = lanceur, `Nettoyeur-Win64-Shipping` ≈ 1 Go de mémoire), toujours vivants au bout de 25 s, fenêtre titrée « Nettoyeur » avec le menu (capture). **Pas de journal** : en Shipping le log est désactivé (aucun dossier `Saved/Logs`, ni dans le build ni dans `%LOCALAPPDATA%\Nettoyeur`) ; `-log` ouvre une console qui reste vide. Lancée avec `/Game/Nettoyeur/Maps/L_Maison` en argument, la Shipping **ignore la carte** et ouvre le menu : c'est voulu par Unreal (on ne peut pas sauter le menu d'un jeu livré). Les deux processus ont été fermés par leur PID.
- **Non testé par moi (à faire par la QA et le développeur, procédure dans la fiche) :** le clic sur **Jouer** et **Quitter**, **Retour au menu**, une partie jouée à la main (réussite, échec, fuite) — dans les deux versions. Je n'ai pas simulé la souris sur le bureau du développeur.

### 6. Git
- Aucun commit (l'orchestrateur commite). `git status` : ` M .gitignore`, ` M Config/DefaultGame.ini`. `Builds/` et `Build/Windows/FileOpenOrder/` n'apparaissent plus (vérifié avec `git check-ignore -v Builds/x` → `.gitignore:30:Builds/`).
- Aucun `.uasset` ni `.umap` modifié par le packaging.

### 7. Résultat et points ouverts
**Pièges rencontrés (pour le Fil pédagogique)**
1. **La place disque.** Il restait 8,1 Go sur `C:` au départ, **2,3 Go** à la fin. Le packaging écrit à plusieurs endroits : le contenu cuit (`Saved/Cooked`, ≈ 670 Mo), les fichiers de compilation (`Intermediate/Build/Win64/x64/Nettoyeur/`, ≈ 3,8 Go pour Development + Shipping), les binaires du jeu dans `Binaries/Win64` du projet, puis les builds (1,05 Go + 723 Mo). C'est pour ça que j'ai écrit le staging directement dans `Builds/` au lieu d'archiver une copie. **Avant un prochain packaging, il faut libérer de la place** (par exemple supprimer l'ancien `Builds/Sprint01/Development` une fois testé, ou vider le dossier temporaire Windows, ≈ 10 Go).
2. **Un dossier `Build/` (sans s) apparaît** à la racine après le cook : `Build/Windows/FileOpenOrder/*.log` (l'ordre dans lequel les fichiers ont été lus, pour optimiser les paks). Ce sont des journaux régénérés à chaque cook : ignorés par Git. Attention, `Build/` peut aussi contenir des fichiers à versionner (icône du jeu) : on n'ignore que `FileOpenOrder`.
3. **Quel exe lancer ?** `Windows/Nettoyeur.exe` (à la racine du build) est le lanceur à donner au joueur ; le vrai jeu est `Windows/Nettoyeur/Binaries/Win64/Nettoyeur.exe` (Development) ou `Nettoyeur-Win64-Shipping.exe` (Shipping). Les deux marchent ; le lanceur ajoute un second processus.
4. **La Shipping n'écrit pas de journal et ignore la console** : pour diagnostiquer un problème, on reproduit dans la Development.
5. **Le premier cook est long** (≈ 4 min, surtout la compilation des shaders), le second très court (20 s) : les shaders compilés sont gardés dans le cache (DDC) et réutilisés.

**Gestes clés :** fermer l'éditeur → *Project Settings → Packaging* (liste des cartes) → *Platforms → Windows → Package Project* (ou `RunUAT BuildCookRun`) → lancer `Windows/Nettoyeur.exe` → lire `Saved/Logs/Nettoyeur.log` du build (Development).

**Points ouverts pour l'orchestrateur**
- Place disque très faible (2,3 Go) : à signaler au développeur avant tout autre build ou import.
- `BuildConfiguration` est réglé sur **Shipping** : un *Package Project* depuis l'éditeur fera une Shipping tant qu'on ne change pas *Binary Configuration*.
- Le bouton **Jouer**, le retour au menu et Quitter n'ont été vérifiés que par lecture du journal (Development) et capture (menu, maison, ronde) ; la partie jouée à la main reste à faire par la QA.

<a id="notion-cook"></a>
> **Notion nouvelle — Cook (cuisson du contenu)**
> Dans l'éditeur, les assets (`.uasset`, `.umap`) sont dans un format **pour l'édition** : ils gardent tout ce qu'il faut pour être modifiés, et les shaders des matériaux sont compilés à la volée. Un jeu livré n'a pas d'éditeur : il faut **convertir** chaque asset dans le format final de la plate-forme (Windows ici) — textures compressées pour la carte graphique, shaders compilés pour DirectX, données d'éditeur retirées. C'est le **cook**. Le cooker part des **cartes à inclure** (*List of maps to include*) et suit toutes les références (dures et « soft », comme le `TSoftObjectPtr` du niveau dans `WidgetMenuPrincipal`), plus les assets chargés au démarrage par le C++ (les `ConstructorHelpers` vers `/Engine/BasicShapes`). Un asset que rien ne référence n'est **pas** cuit : c'est la cause n°1 des « matériaux gris » ou objets manquants en exécutable (ex. un asset chargé par une chaîne de caractères calculée). Résultat dans `Saved/Cooked/Windows/`. Le premier cook est long (compilation de tous les shaders) ; les suivants réutilisent le cache (DDC).

<a id="notion-packaging-buildcookrun"></a>
> **Notion nouvelle — Packaging et `BuildCookRun` (Unreal Automation Tool)**
> **Packager**, c'est fabriquer le dossier du jeu autonome. Unreal enchaîne : **Build** (compiler le C++ de la cible *jeu*, sans l'éditeur) → **Cook** (convertir le contenu) → **Stage** (rassembler exe, DLL et contenu dans un dossier) → **Pak** (empaqueter le contenu) → éventuellement **Archive** (copier le résultat ailleurs). Dans l'éditeur, *Platforms → Windows → Package Project* lance tout ; en coulisse il appelle le programme **UAT** (`Engine/Build/BatchFiles/RunUAT.bat`) avec la commande `BuildCookRun`. On peut l'appeler soi-même (éditeur fermé) : c'est reproductible, on voit le journal complet et on choisit chaque étape par une option (`-build -cook -stage -pak`).

<a id="notion-development-shipping"></a>
> **Notion nouvelle — Configurations Development et Shipping**
> Le même code est compilé de plusieurs façons. **Development** : optimisé mais garde la console (`~`), les commandes de test (`Nettoyeur.*`), le journal `Saved/Logs`, les vérifications (`check`) : on s'en sert pour tester l'exécutable. **Shipping** : la version qu'on livre ; tout ce qui sert au développeur est retiré (pas de console, pas de commandes, pas de journal, pas de carte passée en argument), l'exe est plus petit (170 Mo contre 316 Mo ici) et un peu plus rapide. Dans notre code, les commandes console sont entourées de `#if !UE_BUILD_SHIPPING` : elles n'existent tout simplement pas en Shipping. Il existe aussi *DebugGame* (débogage du code du jeu) et *Test*, inutilisés ici.

<a id="notion-pak-iostore"></a>
> **Notion nouvelle — Fichiers pak (`.pak`, `.utoc`, `.ucas`)**
> Au lieu de livrer des milliers de petits fichiers cuits, Unreal les range dans quelques **gros fichiers** dans `Windows/Nettoyeur/Content/Paks/` : c'est plus rapide à lire et plus propre. Depuis UE 5, la plupart du contenu va dans le format **IoStore** : `.ucas` (les données, 267–280 Mo ici) et `.utoc` (la table des matières qui dit où est chaque asset) ; le petit `.pak` (≈ 11 Mo) garde les fichiers qui ne sont pas des assets (`.ini`, polices, etc.) ; `global.utoc/.ucas` contient les données partagées. La liste lisible de ce qui est dedans est dans `Windows/Manifest_UFSFiles_Win64.txt`.

<a id="notion-staging-archive"></a>
> **Notion nouvelle — Staging et archive**
> Le **staging** (mise en place) copie dans un dossier tout ce qu'il faut pour lancer le jeu, avec l'arborescence finale : `Windows/Nettoyeur.exe` (lanceur), `Windows/Nettoyeur/Binaries/Win64/` (le vrai exe et ses DLL), `Windows/Nettoyeur/Content/Paks/` (le contenu), `Windows/Engine/` (DLL et fichiers du moteur). Par défaut ce dossier est `Saved/StagedBuilds/` ; l'**archive** (`-archive -archivedirectory=…`) en fait ensuite une copie à l'endroit voulu. On peut aussi écrire le staging directement où on veut avec `-stagingdirectory=…` (fait ici pour économiser la place). Ce dossier `Windows/` se copie tel quel sur un autre PC : c'est le jeu.

<a id="notion-log-executable"></a>
> **Notion nouvelle — Journal de l'exécutable, carte en argument et `-ExecCmds`**
> Un exe **Development** écrit son journal dans son propre dossier : `Windows/Nettoyeur/Saved/Logs/Nettoyeur.log` (et pas dans le `Saved/` du projet) ; `-log` ouvre en plus une console qui l'affiche en direct. Options utiles au lancement : `-windowed -ResX=1280 -ResY=720` (fenêtre au lieu du plein écran) ; un chemin de carte en premier argument (`/Game/Nettoyeur/Maps/L_Maison`) pour démarrer directement dessus ; `-ExecCmds="cmd1, cmd2"` pour taper des commandes console dès le démarrage (ex. `Nettoyeur.Mission.Echapper`). Ça permet de tester sans souris et de lire le résultat dans le journal. En **Shipping**, rien de tout ça : pas de journal, pas de commandes, la carte en argument est ignorée.

---

## T011 — D040 maison agrandie, D038 matériau du champ de vision, D037 vérification de la housse — 2026-12-13

**Objectif :** (1) donner au champ de vision des policiers (D038, code `gameplay-cpp`) son matériau ; (2) vérifier que la housse posée dans `L_Maison` est bien intangible et portée (D037) ; (3) agrandir la maison d'environ 25 % avec des portes de 120 cm (D040), puis refaire et revérifier tout ce qui dépend des cotes : chemin de ronde, cachettes, zones Dehors, murs invisibles, couteau masqué, équilibrage ; (4) tester en jeu D037, D038, D039 dans la nouvelle maison.
**Étape du GDD :** §4 (niveau), §9 (inspection) ; décisions D037, D038, D039, D040.
**Branche :** `tache/T011-maison` (non changée, **aucun commit** : l'orchestrateur commite). Aucun C++ touché, aucune compilation.

> Tout a été fait dans l'éditeur ouvert par le MCP Unreal (`ue_python`), retraduit en gestes ci-dessous ; correspondance au §8. **Aucun graphe Blueprint** à monter (le matériau n'a que deux constantes). `Lvl_FirstPerson` et `L_Maison01` **ne sont pas modifiés** (`git status`).

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Police/M_ChampVision.uasset` — **créé** : matériau translucide non éclairé jaune-orangé de la zone vue par la police (LFS vérifié : `git check-attr filter` → `lfs`).
- `Content/Nettoyeur/Police/BP_Policier.uasset` — **modifié** : *Class Defaults* → *Materiau Champ Vision* = `M_ChampVision`. Rien d'autre.
- `Content/Nettoyeur/Maps/L_Maison.umap` — **modifié** : maison reconstruite en 20 × 14 m (murs refaits, tout le reste déplacé), chemin de ronde refait, *Duree Arret* de `Policier_1` remise à la valeur du Blueprint (3 s). Toujours **103 acteurs**, mêmes libellés et dossiers.
- `doc/agents/editeur-contenu.md` (cette entrée), `doc/notions.md` (1 notion), `doc/taches/T011-maison.md` (tests du développeur, procédure QA, statut).
- **Non modifiés :** `BP_Housse` (vérifié seulement), `DA_Mission_Maison` (480 s), `WBP_MenuPrincipal`, tous les autres Blueprints, `Lvl_FirstPerson`, `L_Maison01`.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucune (ni Project Settings, ni `.ini`).

### 4. Étapes dans l'éditeur

#### 4.1 D038 — le matériau `M_ChampVision`
1. **Navigateur de contenu** → `Content/Nettoyeur/Police/` → clic droit dans le vide → **Matériau (Material)** → nommer `M_ChampVision` → double-clic pour ouvrir l'**éditeur de matériau**.
2. Cliquer le **nœud résultat** (le grand nœud `M_ChampVision` à droite) → panneau **Détails** :
   - *Material* → **Blend Mode** = **Translucent** ;
   - **Shading Model** = **Unlit** ;
   - **Two Sided** = **coché**.
   Voir la notion [matériau translucide non éclairé](#notion-translucent-unlit-usage) : *Translucent* laisse voir le sol à travers, *Unlit* ignore les lumières (la zone a la même couleur dans une pièce sombre ou éclairée), *Two Sided* dessine les triangles quelle que soit leur face.
3. Graphe (2 nœuds, 2 connexions) :
   - maintenir **3** + clic gauche dans le graphe → nœud **Constant3Vector** → dans ses Détails, *Constant* = **R 1 ; G 0,6 ; B 0,1** (jaune-orangé) ;
   - maintenir **1** + clic gauche → nœud **Constant** → *Value* = **0,25** ;
   - broche de sortie du **Constant3Vector** → broche **Emissive Color** du nœud résultat ;
   - broche de sortie du **Constant** → broche **Opacity** du nœud résultat.
4. **Appliquer (Apply)** puis **Enregistrer (Save)**. (Facultatif proposé par `gameplay-cpp`, non fait : estomper avec la distance via *TexCoord*. Le développeur jugera en jeu.)
5. Ouvrir `Content/Nettoyeur/Police/BP_Policier` → bouton **Class Defaults** → catégorie **Policier | Champ de vision** → **Materiau Champ Vision** = `M_ChampVision` (menu déroulant, ou glisser l'asset depuis le Navigateur). Les autres valeurs restent par défaut (32 rayons, 0,1 s, 2 cm, abaissement 0). **Compiler** → **Enregistrer**.
6. Vérification de l'instance : `L_Maison` → **Organiseur** → `Policier_1` → Détails → *Policier | Champ de vision* → *Materiau Champ Vision* affiche `M_ChampVision` **sans flèche jaune** : l'instance ne surcharge pas, elle hérite du Blueprint ([valeur héritée](#notion-valeur-surchargee)). Rien à corriger.

#### 4.2 D037 — vérifier la housse posée dans `L_Maison`
1. `L_Maison` → **Organiseur** → `Spawn/Housse` → Détails → composant **CorpsPhysique** → *Collision* → déplier *Collision Presets* : préréglage **Custom**, **Pawn = Ignore** ; WorldStatic, WorldDynamic, PhysicsBody, Visibility, Camera = **Block**. **Aucune flèche jaune** : ce sont exactement les valeurs du Blueprint (comparées une à une avec les *Class Defaults* de `BP_Housse`). Rien à réinitialiser.
2. Composant **ProfilInteractions** → *Allowed Interactions* = **[Grab, Utiliser]**. Conforme.
3. Le seul changement fait sur la housse est son **emplacement** (§4.5).

#### 4.3 D040 — le nouveau plan (cotes en cm, repère du monde)
X vers l'est, Y vers le sud, nord en haut (Y = 0). Murs **300 cm** de haut, **20 cm** d'épaisseur, **centrés** sur les lignes ci-dessous. Sol z = 0, plafond z 300 → 320. **Maison 20 × 14 m** (x 0 → 2000, y 0 → 1400), soit +25 % en largeur et +27 % en profondeur.

**Méthode.** Plutôt que d'étirer l'ancienne maison (une mise à l'échelle × 1,25 aurait donné des portes de 125 cm, des murs de 25 cm et des cotes non rondes), j'ai gardé **les mêmes pièces dans le même ordre** et posé de nouvelles lignes de murs en nombres ronds, puis **reconstruit les murs** et **déplacé** tout le reste (meubles, preuves, spawn, lumières, zones, bloqueurs) : les acteurs gardent leurs libellés, leurs dossiers et leurs réglages d'instance (état du corps, type de l'empreinte, chemin du policier…). Ce que le jeu « connaît » ne change donc pas, seules les cotes changent.

```
x (cm)  0   130  250 375  565 685 750 870      1125     1380 1500 1565 1685       2000
y=0     +-------------------[F1]-----------------+---------------[F2]-----------------+
        |K|canape|  table      (500-620)         |  plan de travail (y 10-70)  chaise |
        | |      |  basse                        |    bras                            |
y=250   | |      |                               P3 ~traînée~               table     P2  -> DEHORS
        |bout    |       CORPS      SALON        P3 (y 250-370)            +empreinte P2  (y 250-370)
y=370   |  lampe                   11,05 x 6,05  |        CUISINE 8,55 x 6,05   frigo |
y=625   +--P1--+----------------P4----------biblio+---------P5---------------------------+
        |(130-250)            (750-870)          |     (1380-1500)                      |
        |      P6 (y 680-800)        COULOIR 16,15 x 2,05                               |
y=850   | ENTRÉE+-------P7--------------------------+-----P8---------+[col.]-[C2]--------+
        | 3,55  |     (565-685)        lit        |  (1565-1685)                        |
        |  x    |                                 | lavabo                              |
y=1000  PE 7,55 |                                 |        SALLE DE BAIN 6,9 x 5,3      |
        |outils |      CHAMBRE 9,15 x 5,3         |   bras    tache                     |
y=1120  PE tabl.|   jambe                         |                                     |
        |housse |armoire                          |                                     |
        |bouton |[C1]                             | WC                     baignoire    |
y=1400  +-------+-------------[F3]----------------+-----------------[F4]--------------+
                              (785-905)                             (1595-1715)
 PE = porte d'entrée (ouest, y 1000-1120)   P2 = porte arrière (est, y 250-370, alignée sur P3)
 F1-F4 = fenêtres 120 x 100 cm, z 90 -> 190   P1, P3-P8 = portes intérieures 120 x 210 cm
 K = couteau masqué (fente de 60 cm entre le mur ouest et le canapé, accès par le nord)
 [C1] cachette derrière l'armoire (460 ; 1320)   [C2] cachette derrière la colonne (1795 ; 900)
```

| Pièce | Intérieur (entre faces de murs) | Ancienne |
|---|---|---|
| Salon | x 10 → 1115, y 10 → 615 : **11,05 × 6,05 m** | 8,8 × 4,8 |
| Cuisine | x 1135 → 1990, y 10 → 615 : **8,55 × 6,05 m** | 6,8 × 4,8 |
| Couloir | x 385 → 1990, y 635 → 840 : **16,05 × 2,05 m** | 12,8 × 1,8 |
| Entrée | x 10 → 365, y 635 → 1390 : **3,55 × 7,55 m** | 2,8 × 5,8 |
| Chambre | x 385 → 1290, y 860 → 1390 : **9,05 × 5,3 m** | 7,3 × 3,8 |
| Salle de bain | x 1310 → 1990, y 860 → 1390 : **6,8 × 5,3 m** | 5,3 × 3,8 |

| Ouverture | Mur (ligne) | Position | Taille |
|---|---|---|---|
| PE porte d'entrée | ouest (x = 0) | y 1000 → 1120 | 120 × 210 |
| P2 porte arrière | est (x = 2000) | y 250 → 370 | 120 × 210 |
| F1 fenêtre salon | nord (y = 0) | x 500 → 620 | 120 × 100, z 90 → 190 |
| F2 fenêtre cuisine | nord | x 1500 → 1620 | idem |
| F3 fenêtre chambre | sud (y = 1400) | x 785 → 905 | idem |
| F4 fenêtre salle de bain | sud | x 1595 → 1715 | idem |
| P1 entrée → salon | y = 625 | x 130 → 250 | 120 × 210 |
| P4 salon → couloir | y = 625 | x 750 → 870 | idem |
| P5 cuisine → couloir | y = 625 | x 1380 → 1500 | idem |
| P3 salon → cuisine | x = 1125 | y 250 → 370 | idem (alignée sur P2) |
| P6 entrée → couloir | x = 375 | y 680 → 800 | idem |
| P7 couloir → chambre | y = 850 | x 565 → 685 | idem |
| P8 couloir → salle de bain | y = 850 | x 1565 → 1685 | idem |

**Écart (à valider par l'orchestrateur) :** les **portes extérieures** (PE et P2) font aussi **120 cm** (100 avant). D040 ne parle que des portes intérieures, mais la raison de D040 est de porter la housse : la housse pleine sort par P2, il serait incohérent qu'elle passe toutes les portes sauf la dernière. Les murs invisibles et les zones suivent.

#### 4.4 Murs, sol, plafond
1. **Organiseur** → dossier `Maison/Murs` → sélectionner les 39 anciens morceaux (clic sur le premier, Maj+clic sur le dernier) → **Suppr**. (Les murs sont des cubes sans réglage particulier : les refaire est plus sûr que de déplacer 39 morceaux un par un.)
2. Refaire chaque morceau comme en T011 (§4.4 de l'entrée « La maison (greybox) ») : **Placer des acteurs** → *Formes* → **Cube** → glisser ; pour un pavé de x0 à x1, y0 à y1, z0 à z1 : *Emplacement* = milieux, *Échelle* = tailles / 100 ; *Matériaux → Élément 0* = `M_Mur` ; *Mobilité* **Static** ; F2 pour le libellé ; glisser dans `Maison/Murs`. Un mur percé = un morceau plein de chaque côté, un **linteau** au-dessus de la porte (z 210 → 300), ou une **allège** (z 0 → 90) + un linteau (z 190 → 300) pour une fenêtre.

| Mur (préfixe) | Ligne | Étendue | Ouvertures | Morceaux |
|---|---|---|---|---|
| `Mur_Nord` | y = 0 | x −10 → 2010 | F1, F2 | 7 |
| `Mur_Sud` | y = 1400 | x −10 → 2010 | F3, F4 | 7 |
| `Mur_Ouest` | x = 0 | y 10 → 1390 | PE | 3 |
| `Mur_Est` | x = 2000 | y 10 → 1390 | P2 | 3 |
| `Mur_SalonCuisine_Couloir` | y = 625 | x 10 → 1990 | P1, P4, P5 | 7 |
| `Mur_Salon_Cuisine` | x = 1125 | y 10 → 615 | P3 | 3 |
| `Mur_Entree` | x = 375 | y 635 → 1390 | P6 | 3 |
| `Mur_Couloir_Chambre_SdB` | y = 850 | x 385 → 1990 | P7, P8 | 5 |
| `Mur_Chambre_SdB` | x = 1300 | y 860 → 1390 | — | 1 |

   Exemple, `Mur_Nord` : `_1` x −10 → 500 (Emplacement (245 ; 0 ; 150), Échelle (5,1 ; 0,2 ; 3)) ; `_2` allège F1 x 500 → 620, z 0 → 90 ((560 ; 0 ; 45), (1,2 ; 0,2 ; 0,9)) ; `_3` linteau F1 z 190 → 300 ((560 ; 0 ; 245), (1,2 ; 0,2 ; 1,1)) ; `_4` x 620 → 1500 ((1060 ; 0 ; 150), (8,8 ; 0,2 ; 3)) ; `_5` / `_6` allège / linteau F2 (x 1500 → 1620) ; `_7` x 1620 → 2010 ((1815 ; 0 ; 150), (3,9 ; 0,2 ; 3)). **39 morceaux**, comme avant.
3. Dalles (sélectionner, Détails → Transformation) :
   - `Sol_Maison` : *Emplacement* (1000 ; 700 ; −10), *Échelle* (20,2 ; 14,2 ; 0,2) → x −10 → 2010, y −10 → 1410, z −20 → 0 ;
   - `Plafond` : (1000 ; 700 ; 310), même échelle → z 300 → 320 ;
   - `Sol_Dehors` : *Emplacement* (1000 ; 700 ; −11), échelle inchangée (80 × 80 m).

#### 4.5 Meubles, spawn, preuves, lumières (déplacés)
Pour chaque acteur : clic dans l'**Organiseur** → **Détails** → *Transformation* → *Emplacement* (et *Échelle* pour les meubles, cubes à pivot centré : Échelle = taille / 100). Tous les meubles sont posés au sol (bas à z = 0).

| Meuble | x | y | haut | Note |
|---|---|---|---|---|
| `Salon_Canape` | 70 → 160 | 120 → 330 | 85 | **inchangé** (coin nord-ouest identique : fente du couteau de 60 cm) |
| `Salon_BoutDeCanape` | 10 → 70 | 330 → 380 | 80 | inchangé |
| `Salon_TableBasse` | 200 → 300 | 180 → 280 | 45 | inchangé |
| `Salon_Bibliotheque` | 1070 → 1115 | 450 → 590 | 180 | contre le mur salon / cuisine |
| `Cuisine_PlanDeTravail` | 1160 → 1980 | 10 → 70 | 90 | sous F2 |
| `Cuisine_Frigo` | 1920 → 1990 | 525 → 615 | 190 | |
| `Cuisine_Table` | 1620 → 1770 | 425 → 525 | 75 | porte l'empreinte, hors de l'axe P3 → P2 |
| `Chambre_Lit` | 1090 → 1290 | 960 → 1120 | 50 | |
| `Chambre_TableDeNuit` | 1230 → 1290 | 900 → 955 | 55 | |
| `Chambre_Armoire` | 385 → 535 | 1180 → 1240 | 210 | **cachette 1** derrière (sud), entre l'armoire et le mur sud (150 cm) |
| `SdB_Lavabo` | 1310 → 1360 | 1000 → 1080 | 85 | |
| `SdB_WC` | 1310 → 1370 | 1310 → 1380 | 45 | |
| `SdB_Baignoire` | 1700 → 1980 | 1310 → 1380 | 55 | |
| `SdB_Colonne` | 1700 → 1750 | 860 → 945 | 200 | **cachette 2** à l'est, contre le mur nord |
| `Entree_SocleBouton` | 20 → 60 | 1330 → 1370 | 95 | |

| Acteur | Emplacement | Note |
|---|---|---|
| `PlayerStart` | (190 ; 1250 ; 100), Yaw −90 | regard vers le nord (P6 et P1 en face) |
| `ConfigMission` | (100 ; 1300 ; 200) | `DA_Mission_Maison` inchangé |
| `TableauObjectifs` | (357 ; 1062 ; 160), Yaw 180 | contre le mur est de l'entrée, face à la porte d'entrée |
| `BoutonEchapper` | (40 ; 1350 ; 100) | sur le socle |
| `Housse` | (230 ; 1330 ; 8,5) | contre le mur sud de l'entrée (premier essai à y 1345 : sa boîte touchait le mur, corrigé) |
| `Outil_Eponge` / `_Serpillere` / `_Chiffon` / `_PiedDeBiche` | (300 ; 920 ; 3) / (290 ; 980 ; 2,5) / (300 ; 1040 ; 1,5) / (300 ; 1100 ; 2) | rotations inchangées |
| `Policier_1` | (70 ; 1060 ; 92) | à l'intérieur, derrière la porte d'entrée ; *Duree Arret* **3** (voir §4.7) |

| Preuve | Emplacement | Pièce | Gravité |
|---|---|---|---|
| `Corps_Demembre` (état Démembré, inchangé) | (650 ; 380 ; 11) | salon | 12 |
| `Bras_Cuisine` | (1375 ; 175 ; 5) | cuisine | 4 |
| `Jambe_Chambre` | (800 ; 1100 ; 7) | chambre | 4 |
| `Bras_SdB` | (1500 ; 1150 ; 5) | salle de bain | 4 |
| `Couteau_DerriereCanape` | (43 ; 200 ; 0,5) **inchangé** | salon, masqué | 6 |
| `Lampe_Renversee` | (310 ; 510 ; 12,5) | salon | 3 |
| `Chaise_Renversee` | (1840 ; 190 ; 22,5) | cuisine | 3 |
| `Tache_Salon1` / `Tache_Salon2` | (590 ; 460 ; 0,1) / (810 ; 290 ; 0,1) | salon | 2 + 2 |
| `Trainee_SalonCuisine1` / `2` | (1070 ; 310 ; 0,1) / (1180 ; 310 ; 0,1) | de part et d'autre du seuil P3 | 2 + 2 |
| `Tache_SdB` | (1450 ; 1200 ; 0,1) | salle de bain | 2 |
| `Empreinte_TableCuisine` | (1682 ; 463 ; 75) | sur la table (même coin relatif) | 7 (UV) |

**Lumières** : les 6 Point Lights au centre de leur pièce, z 270 : `Lumiere_Entree` (190 ; 1010), `_Salon` (560 ; 310), `_Cuisine` (1560 ; 310), `_Couloir` (1190 ; 740), `_Chambre` (840 ; 1125), `_SdB` (1650 ; 1125). *Intensity* inchangée (60 cd) ; **Attenuation Radius 900 → 1100** (pièces plus grandes). `Soleil`, `SkyAtmosphere`, `SkyLight`, `Brouillard` recentrés en (1000 ; 700) (z inchangés).

#### 4.6 Dehors : zones et murs invisibles (même règle qu'avant)
Zones (`Box Extent` 150 inchangé) — **10 cm après** la face extérieure du mur, jamais à l'intérieur :

| Zone | Emplacement | Boîte |
|---|---|---|
| `ZoneDehors_PorteEntree` | (−170 ; 1060 ; 150) | x −320 → −20 |
| `ZoneDehors_PorteArriere` | (2170 ; 310 ; 150) | x 2020 → 2320 |
| `ZoneDehors_FenetreSalon` | (560 ; −170 ; 150) | y −320 → −20 |
| `ZoneDehors_FenetreCuisine` | (1560 ; −170 ; 150) | y −320 → −20 |
| `ZoneDehors_FenetreChambre` | (845 ; 1570 ; 150) | y 1420 → 1720 |
| `ZoneDehors_FenetreSdB` | (1655 ; 1570 ; 150) | y 1420 → 1720 |

Murs invisibles (déplacés et redimensionnés, **réglages de collision inchangés** : Custom, Query Only, WorldStatic, tout Ignore sauf **Pawn = Block**, cachés en jeu) :

| Bloqueur | x | y | z |
|---|---|---|---|
| `Bloqueur_PorteEntree` | −10 → 10 | 995 → 1125 | 0 → 215 |
| `Bloqueur_PorteArriere` | 1990 → 2010 | 245 → 375 | 0 → 215 |
| `Bloqueur_FenetreSalon` | 495 → 625 | −10 → 10 | 85 → 195 |
| `Bloqueur_FenetreCuisine` | 1495 → 1625 | −10 → 10 | 85 → 195 |
| `Bloqueur_FenetreChambre` | 780 → 910 | 1390 → 1410 | 85 → 195 |
| `Bloqueur_FenetreSdB` | 1590 → 1720 | 1390 → 1410 | 85 → 195 |

#### 4.7 Le chemin de ronde `Chemin_Ronde1`
`Chemin_Ronde1` reste en (0 ; 0 ; 0) : ses points sont donc des coordonnées du monde. **Détails → Ronde → Points** : modifier les 20 éléments (*Position* X ; Y ; 0 et case *Arrêt*). Même logique qu'avant : le segment qui **arrive** à un arrêt **entre** dans la pièce (le policier regarde où il marche), les arrêts de la chambre et de la salle de bain sont **dans l'embrasure**.

| # | Position | Arrêt | Rôle |
|---|---|---|---|
| départ | `Policier_1` (70 ; 1060) | | derrière la porte d'entrée |
| 0 | (190 ; 720) | ☑ | seuil entrée → salon (P1), regard nord |
| 1 | (190 ; 560) | ☐ | passe P1 |
| 2 | (430 ; 430) | ☐ | contourne la table basse |
| 3 | (620 ; 130) | ☑ | salon, sous F1 |
| 4 | (950 ; 520) | ☑ | salon, coin sud-est |
| 5 | (1020 ; 310) | ☐ | devant P3 |
| 6 | (1250 ; 310) | ☑ | seuil cuisine, regard est |
| 7 | (1560 ; 310) | ☐ | |
| 8 | (1800 ; 330) | ☑ | cuisine, près de P2 |
| 9 | (1440 ; 380) | ☐ | revient vers P5 |
| 10 | (1440 ; 740) | ☑ | sort par P5, regard sud (couloir) |
| 11 | (1625 ; 740) | ☐ | |
| 12 | (1625 ; 960) | ☑ | **dans** la salle de bain, 100 cm après le mur (voir ci-dessous) |
| 13 | (1625 ; 740) | ☐ | |
| 14 | (1190 ; 740) | ☑ | couloir, regard ouest |
| 15 | (625 ; 740) | ☐ | |
| 16 | (625 ; 880) | ☑ | embrasure de la chambre (P7), regard sud |
| 17 | (625 ; 740) | ☐ | |
| 18 | (280 ; 740) | ☐ | passe P6 bien droit |
| 19 | (160 ; 960) | ☑ | fin dans l'entrée |

- **Pourquoi l'arrêt 12 est plus profond** : dans l'embrasure (880), la salle de bain plus large laissait tout son coin nord-est (≈ 2 × 2,4 m) hors de vue — une « cachette » beaucoup trop grande. À 960, le policier voit toute la pièce sauf une bande le long du mur nord, derrière la colonne : c'est la cachette 2. (`SdB_Colonne` a aussi été essayée plus étroite : sans effet, ce n'était pas elle qui cachait le coin.)
- **Durée** : chemin de 58,9 m à 150 cm/s = 39,2 s de marche, 10 arrêts. Simulation : *Duree Arret* 4 s → 78,5 s ; 3,5 s → 73,5 s (mesuré **85,7 s** éditeur en arrière-plan, trop près de 90) ; **3 s → 69,5 s** simulé, **79,3 s** mesuré (arrière-plan). Retenu : **3 s**, c'est la valeur du Blueprint : sur `Policier_1`, *Policier | Chemin* → *Duree Arret* = **3** (la flèche jaune de l'ancienne surcharge à 4 disparaît ; on peut aussi cliquer la flèche « Réinitialiser à la valeur par défaut »).
- **Contrôle « le policier ne se bloque pas »** : capsule de 35 × 90 cm (profil *Pawn*, objets physiques et housse ignorés, D033) glissée le long des 20 segments → **aucun obstacle**. En PIE : aucun `passage bloque` (5 rondes).

#### 4.8 Les cachettes et le couteau masqué (revérifiés)
Simulation de la ronde ([notion](#notion-simulation-ronde) : pas de 0,05 s, regard toutes les 0,2 s, balayage ±60°, cône 45° penché de 15°, rayons Visibility vers la tête (160 cm) et le centre (96 cm) du joueur) :
- **Cachette 1 — chambre, derrière l'armoire** : zone **x 420 → 500, y 1275 → 1355** jamais vue (à x 520, vu à 60,8 s). Point conseillé **(460 ; 1320)** : `BugItGo 460 1320 100 0 90 0`.
- **Cachette 2 — salle de bain, derrière la colonne** : bande **x 1785 → 1960, y 895 → 925** (entre le mur nord et y 930) jamais vue ; derrière la colonne, le rayon est en plus coupé par elle. Point conseillé **(1795 ; 900)** : `BugItGo 1795 900 100 0 180 0`.
- Hors cachette (3 s) : centre de la chambre (840 ; 1125) vu à 58 s, salle de bain (1650 ; 1125) à 42 s, entrée (190 ; 1250) à 65 s.
- **Couteau masqué** : coin nord-ouest du salon inchangé (canapé, bout de canapé, mur). Rayons Visibility **sans cône** (plus sévère que le jeu) depuis tout le chemin (pas de 10 cm), 5 hauteurs d'yeux (130 à 200 cm), 9 points du couteau : **0 libre sur 26 415**. Visée du joueur (sphère de 10 cm, 300 cm, tangage ≥ −70°) depuis le passage nord du canapé : **240** positions atteignent le couteau. Et en PIE, saisi pour de vrai (§5).
- **Préparation des preuves** : la police voit les mêmes **11** preuves qu'avant (tout sauf le couteau et l'empreinte UV).

#### 4.9 Enregistrer et relire
**Fichier → Enregistrer tout (Ctrl+Maj+S)**, puis **Fichier → Ouvrir le niveau** → `L_MenuPrincipal`, puis à nouveau `L_Maison` (pour relire le fichier, pas la mémoire). Relu : 103 acteurs ; `Sol_Maison` x −10 → 2010, y −10 → 1410 ; linteau P1 x 130 → 250, z 210 → 300 ; linteau P2 y 250 → 370 ; canapé x 70 → 160 ; couteau x 37 → 43 ; armoire y 1180 → 1240 ; colonne x 1700 → 1750, y 860 → 945 ; `Bloqueur_PorteArriere` y 245 → 375 ; `ZoneDehors_PorteArriere` x 2020 → 2320 ; housse y 1275 → 1385 ; `Policier_1` (70 ; 1060 ; 92), *Duree Arret* 3, *Materiau Champ Vision* `M_ChampVision` ; les 20 points du chemin conformes au tableau.

#### 4.10 Équilibrage (inchangé)
Mêmes 13 preuves, **total 53** : sans rien faire, la police voit 40 → **75,5 %** (> 60 %) ; scénario minimal (housse avec corps + 3 morceaux par P2 ; couteau, lampe, chaise par les fenêtres ; aucune tache nettoyée) : 5 taches vues = 10 → **18,9 %** (< 25 %) ; en nettoyant 3 taches : 4 / 53 = 7,5 %. Chrono **480 s** gardé : la maison est plus grande (≈ +20 s de trajets), mais la housse se porte maintenant (plus rapide que la traîne) ; à revoir si le développeur manque de temps.

### 5. Compilation et tests
- **Compilation** : aucune. `BP_Policier` compilé sans erreur.
- **Éditeur (avant PIE)** : chaque ouverture extérieure traversée par une petite sphère : profil **Pawn → bloqué par le Bloqueur** (6/6), profil **PhysicsActor → passe** (6/6), rayon **Visibility → libre** (6/6). Aucun objet de départ (preuve, outil, housse) n'interpénètre un mur ou un meuble (boîtes comparées).
- **PIE 1 — ronde, cachette 1, *Duree Arret* 3,5** (essai) : jamais vu, 11 vues, `ECHEC | RondeTerminee | 75.5 % | Vues = 11 | Restantes = 2` ; durée **85,7 s** → trop près de 90 : passage à 3 s. **D038** : avant la ronde, `Ronde.Etat` → `Champ de vision = cache` ; pendant, `Champ de vision = affiche`, composant visible, matériau `M_ChampVision` ; sommets relevés au point 3 (sous F1) : le bord de l'éventail s'arrête à **y = 10** (face du mur nord) et à **x = 1115** (mur salon / cuisine) → **coupé par les murs** ; à l'écran de résultat : **caché**.
- **PIE 2 — cachette 2** (`BugItGo 1795 900 100 0 180 0`, 3 s, vitesse 1) : arrêts 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 (3,0 s), **aucun `passage bloque`**, **jamais `voit le joueur`**, `ECHEC | RondeTerminee | Score final = 75.5 % | Vues = 11 | Restantes = 2` ; durée **79,3 s** (14:41:51,1 → 14:43:10,4).
- **PIE 3 — hors cachette** (840 ; 1125) : `voit le joueur` après l'arrêt 14, en arrivant à la chambre, puis `joueur vu depuis 0.67 s, arrestation` → **`ECHEC | Raison = Arrete`** (66,6 s après le début de la ronde).
- **PIE 4 — D037 + scénario de réussite** (vraies entrées de mouvement, [notion](#notion-slomo-pie)) :
  1. joueur en (230 ; 1190) regard sud, tangage −50° → cible = `Housse` → `Grab` (clic droit maintenu) → tenue ; 6 crans de molette (`TournerObjetTenu`) → la housse tourne de 90° ;
  2. demi-tour, marche vers le nord : la housse passe **P1** (120 cm) et entre au salon ; posée (relâcher le clic droit) en (444 ; 465) ;
  3. **intangible** : le joueur traverse la housse au sol (aller-retour de (323 ; 449) à (560 ; 470)) → la housse n'a **pas bougé** (déplacement 0,00 cm) ;
  4. `Nettoyeur.Housse ouvrir` puis `Nettoyeur.TestRanger` du corps et des 3 morceaux (raccourci : le rangement réel par traîne n'a pas été refait), `fermer` → `4 objet(s) … Masse contenu = 88.0 kg | Facteur de vitesse = 0.47` ;
  5. ressaisie (clic droit maintenu), 6 crans dans l'autre sens (grand côté vers l'est), marche plein est sur y = 310 : la housse passe **P3** puis **P2** ; vitesse du joueur **283 cm/s** (600 × 0,47, D037) ; le joueur s'arrête au bloqueur (x 1942), la housse est dans la zone ; lâchée (relâcher le clic droit) → **`Housse evacuee dehors : Housse, 4 preuve(s) evacuee(s)`** ;
  6. **couteau** : joueur en (61 ; 65), tangage −45°, lacet 97° → cible = `Couteau_DerriereCanape` (vraie visée) → saisi → marche jusqu'à (560 ; 170), regard nord → `EntrerModeLancer` + `ActionPrincipale` → `Preuve evacuee dehors : Couteau_DerriereCanape` (F1) ;
  7. **lampe** → F1, **chaise** → F2 : même geste (viser, saisir, marcher, lancer) → `Preuve evacuee dehors` pour chacune ;
  8. F3, F4 et PE : outil posé devant l'ouverture et lancé par une vitesse ([notion](#notion-test-lancer-script)) → `Outil jete dehors` : `Outil_Serpillere` (F3), `Outil_Chiffon` (F4), `Outil_Eponge` (PE) ;
  9. **sorties à pied** : marche contre P2 → arrêt à x = 1956 ; contre PE → arrêt à x = 44 ; sauts (`LaunchCharacter` 900 cm/s vers dehors, 400–500 vers le haut) devant F1, F2 (debout sur le plan de travail), F3, F4 → reste dedans (y = 45 / 44 / 1355 / 1355) ;
  10. cachette 1, `FinChrono`, vitesse 1 : jamais vu, 5 taches vues → **`SUCCES | RondeTerminee | Score final = 18.9 % | Vues = 5 | Restantes = 1 | Evacuees = 7 | Traitees = 7`** ; durée 79,3 s.
  > Piège rencontré : l'éditeur en arrière-plan tourne à 3 images/s ; la housse tenue (ressort du Physics Handle) **oscillait** d'avant en arrière à chaque image et le test ne voulait rien dire. Avec `slomo 0.25` (le temps du jeu ralenti), chaque image ne fait plus avancer le jeu que de 0,08 s et la housse se tient normalement. En jeu réel (60 images/s), aucun réglage n'est nécessaire.
- **PIE 5 — D039, s'échapper pendant le nettoyage** (partie neuve, `Nettoyeur.Mission.Echapper`) : logs `Le joueur s'echappe : la ronde se joue sans lui`, `Camera : la vue suit le policier Policier_1 (troisieme personne)`, `… quitte la maison (cache, sans collision ni entrees)`, `0 objet(s) emporte(s)` ; *view target* = `Policier_1` ; caméra relevée en (90 ; 1004 ; 259), (242 ; 603 ; 255), (456 ; 388 ; 259) : toujours derrière le policier, sous le plafond, dans la maison ; personnage caché et sans collision ; ronde complète (81,2 s) ; **`ECHEC | Raison = Echappe | Score final = 75.5 % | Vues = 11 | Restantes = 2`** : le **couteau caché n'est pas vu** (avant D039 : 86,8 %). **Retour au menu** (clic diffusé) → `LoadMap: L_MenuPrincipal`, `BP_GameModeMenu_C` ; **Jouer** → `LoadMap: L_Maison`, `Mission demarree … 480 s`.
- **PIE 6 — D039, s'échapper pendant la ronde** (partie lancée depuis le menu, cachette 1, `FinChrono`, `Echapper` 22 s après) : `Le joueur s'echappe pendant la ronde : les policiers continuent sans lui`, caméra sur le policier, il finit son chemin (79,3 s au total) → **`ECHEC | Raison = Echappe | 75.5 % | Vues = 11 | Restantes = 2`**.
- **Log** (14:39 → 14:56) : **aucun Warning ni Error** hors `LogPython` (une erreur de mes propres scripts de test).
- **Non testés ici** (gestes à la souris, pour la QA / le développeur) : rendu visuel du champ de vision et de la caméra (l'éditeur était en arrière-plan, captures impossibles) ; rangement du corps par traîne réelle dans la housse ; nettoyage des taches ; S'échapper avec un objet en main (E3 du journal gameplay-cpp).

### 6. Git
Aucun commit (consigne). À committer : `Content/Nettoyeur/Maps/L_Maison.umap`, `Content/Nettoyeur/Police/BP_Policier.uasset`, `Content/Nettoyeur/Police/M_ChampVision.uasset` (nouveau, LFS), `doc/agents/editeur-contenu.md`, `doc/notions.md`, `doc/taches/T011-maison.md`. Message proposé : `T011: agrandir la maison (D040), créer M_ChampVision (D038) et revérifier la housse (D037)`.

### 7. Résultat et points ouverts
- **Fait** : D038 matériau assigné et vérifié en jeu ; D037 housse conforme (pas de surcharge), portée par les portes de 120 cm jusqu'à P2, intangible ; D040 maison 20 × 14 m reconstruite, chemin, cachettes, zones, bloqueurs, couteau masqué revérifiés ; ronde 79–81 s (arrière-plan), 69,5 s simulée ; 75,5 % / 18,9 % inchangés ; D039 testé dans les deux cas.
- **Écarts à valider (orchestrateur)** : portes extérieures à 120 cm ; *Duree Arret* revenue à 3 s (valeur du Blueprint) ; arrêt 12 dans la salle de bain (pas dans l'embrasure) ; chrono gardé à 480 s.
- **Observation D038** : par une fenêtre, l'éventail des rayons sort de la maison (les rayons partent à 160 cm, la fenêtre est ouverte de 90 à 190) : la zone jaune est donc aussi dessinée **dehors**, au sol, jusqu'à 15 m. C'est cohérent (la police voit par la fenêtre) mais peut surprendre ; à juger en jeu (réglage code, hors de mon périmètre).
- **Geste du développeur** : aucun montage. Vérifier en jeu, éditeur au premier plan : l'aspect de la zone jaune (couleur, opacité 0,25), la caméra en troisième personne.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `AssetTools.create_asset("M_ChampVision", …, Material, MaterialFactoryNew)` + `set_editor_property("blend_mode" / "shading_model" / "two_sided")` | clic droit → Matériau ; nœud résultat → Détails |
| `MaterialEditingLibrary.create_material_expression(Constant3Vector / Constant)` + `connect_material_property(…, MP_EMISSIVE_COLOR / MP_OPACITY)` + `recompile_material` | touche 3 / 1 + clic, relier les broches, Appliquer |
| `get_default_object(BP_Policier_C).set_editor_property("materiau_champ_vision", …)` + `compile_blueprint` + `save_loaded_asset` | BP_Policier → Class Defaults → Materiau Champ Vision ; Compiler ; Enregistrer |
| lecture `CorpsPhysique.get_collision_response_to_channel`, `allowed_interactions` (instance et CDO) | Détails de la housse → Collision, ProfilInteractions ; chercher une flèche jaune |
| `destroy_actor` (murs) + `spawn_actor_from_class(StaticMeshActor)` + `set_static_mesh(Cube)` + `set_material(0, M_Mur)` + `set_actor_scale3d` + `set_actor_label` + `set_folder_path` | Organiseur → Suppr ; Placer des acteurs → Cube ; Détails → Transformation, Matériaux ; F2 ; glisser dans le dossier |
| `set_actor_location` / `set_actor_scale3d` (meubles, preuves, spawn, zones, bloqueurs, lumières) ; `light_component.attenuation_radius` | Détails → Transformation ; Détails → Light → Attenuation Radius |
| `CheminRonde.set_editor_property("points", [PointRonde(position, arret)])` ; `Policier_1.set_editor_property("duree_arret", 3)` | Détails → Ronde → Points ; Policier \| Chemin → Duree Arret |
| `capsule_trace_single_by_profile(…, "Pawn")`, `line_trace_single`, `sphere_trace_single(_by_profile)`, simulation de la ronde | PIE + `Nettoyeur.Ronde.Debug 1`, marcher / lancer / se cacher, lire le log |
| `editor_request_begin_play` / `end_play` ; `execute_console_command(…)` | bouton Jouer / Échap ; touche ² → commande |
| PIE : `set_control_rotation`, `InteractionComponent.action_principale`, `tourner_objet_tenu(±1)`, `entrer_mode_lancer` | tourner la souris ; clic droit maintenu (porter) ; molette ; clic gauche (armer le lancer) *(touches D019, corrigé après QA R7)* |
| PIE : rappel d'image (`register_slate_post_tick_callback`) qui appelle `add_movement_input` vers des points | marcher avec ZQSD |
| PIE : `slomo 0.25` / `0.5` / `1` | (rien : en jeu normal à 60 images/s ce n'est pas nécessaire) |
| PIE : `ProceduralMeshLibrary.get_section_from_procedural_mesh(ChampVision, 0)` | regarder la zone jaune au sol pendant la ronde |
| PIE : `get_view_target`, `player_camera_manager.get_camera_location` | regarder l'écran après S'échapper |
| PIE : `WBP_Resultat.bouton_retour_menu.on_clicked.broadcast()`, `WBP_MenuPrincipal.bouton_jouer…` | cliquer Retour au menu, puis Jouer |
| `ue_save_all` ; `load_level` | Fichier → Enregistrer tout ; Fichier → Ouvrir le niveau |

### 9. Pièges pour le fil pédagogique
- **Agrandir un greybox, c'est redessiner le plan, pas étirer** : × 1,25 sur tout donnerait des murs de 25 cm et des portes de 125 cm. On garde les pièces et on choisit de nouvelles cotes rondes ; les acteurs gardent leurs noms et leurs réglages, seules les positions changent.
- **Tout ce qui dépend des cotes est à refaire** : chemin, cachettes, zones, bloqueurs, lumières (rayon d'atténuation). Le coin du couteau a été gardé à l'identique exprès : une cachette d'objet validée ne se déplace pas sans tout revérifier.
- **Une pièce plus grande crée des angles morts** : le coin de la salle de bain devenait invisible depuis l'embrasure. On avance l'arrêt dans la pièce plutôt que d'ajouter des meubles.
- **La durée de la ronde se règle par les arrêts** : 39 s de marche + 10 × 3 s ; à 3 images/s, compter environ 10 s de plus.
- **Une instance qui surcharge garde sa valeur** : la flèche jaune de *Duree Arret* (4) ; revenir à 3 = revenir au Blueprint.
- **Le test physique dépend des images par seconde** : un objet tenu par ressort oscille à 3 images/s ; `slomo` rend le test fiable sans rien changer au jeu.

<a id="notion-slomo-pie"></a>
> **Notion nouvelle — Ralentir le temps du jeu (`slomo`) et piloter le personnage par ses vraies entrées pendant un test**
> - `slomo 0.25` (console, en PIE) multiplie le temps du jeu par 0,25 : chaque image fait avancer la physique, les minuteries et le mouvement quatre fois moins. Quand l'éditeur est en arrière-plan (3 images/s), un pas de physique de 0,33 s est trop grand pour un ressort raide (celui du Physics Handle) : l'objet tenu dépasse sa cible, revient, repart. Ralenti, chaque pas ne dure plus que 0,08 s et le comportement redevient celui du jeu. `slomo 1` remet le temps normal. Ce n'est **pas** un réglage du jeu : rien n'est enregistré.
> - Pour tester « à pied » sans manette, on peut appeler `AddMovementInput(direction, 1)` sur le personnage **à chaque image** (c'est exactement ce que font les touches ZQSD) : le *Character Movement* applique ses vraies règles (vitesse maximale, collisions, murs invisibles). Contrairement à une téléportation, un objet tenu suit normalement et ne traverse pas les murs.
> (Ajoutée à `doc/notions.md`.)

---

## T011 — correctifs QA R2/R3 — 2026-12-11

**Objectif :** corriger les remarques R2 (bloquant : le couteau masqué ne pouvait pas être ramassé) et R3 (mineur : matériau de `Sol_Dehors` mal noté) du rapport QA de T011.
**Étape du GDD :** §4 (niveau), §9 (inspection). **Branche :** `tache/T011-maison` (non changée, **aucun commit** : l'orchestrateur commite). Aucun C++ touché (R1, le Pull, est corrigé en parallèle par `gameplay-cpp` ; je ne l'ai **pas** testé).

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Maps/L_Maison.umap` — canapé décalé, couteau recentré dans la fente, un meuble ajouté (`Salon_BoutDeCanape`). 103 acteurs (102 + 1).
- `doc/agents/editeur-contenu.md` — cette entrée ; rectificatifs dans l'entrée T011 (§4.4 `Sol_Dehors`, §4.5, §4.8, §4.11, §5).
- `doc/taches/T011-maison.md` — paragraphe « Correctifs R2/R3 » sous ma section Réalisation.

### 2. Implémentation du code
Aucune.

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.1 Le problème (R2), en clair
La visée du joueur est une **sphère de 10 cm de rayon** poussée sur 300 cm depuis la caméra, et la caméra ne peut pas regarder plus bas que **−70°**. Le couteau était couché dans une fente de **25 cm** entre le mur ouest (face à x = 10) et le canapé (x = 35). Une sphère de 20 cm de diamètre qui descend en biais dans une fente de 25 cm touche forcément le bord du canapé ou le mur avant le couteau : on ne pouvait **jamais** le viser. Règle à retenir : **une cachette pour un objet à ramasser doit être au moins 2,5 fois plus large que la sphère de visée** et accessible sous un angle de moins de 70°.

#### 4.2 Élargir la fente : déplacer le canapé
1. Ouvrir `Content/Nettoyeur/Maps/L_Maison`.
2. **Organiseur** → dossier `Maison/Meubles` → clic sur `Salon_Canape`.
3. **Détails** → *Transformation* → *Emplacement* X : **80 → 115** (Y 225 et Z 42,5 inchangés). Le canapé va maintenant de x **70 à 160** : fente de **60 cm** (de 10 à 70).
   > Pourquoi 60 et pas 50 : la capsule du joueur fait 68 cm de diamètre, il ne peut donc toujours pas **entrer** dans la fente (c'est voulu, le couteau reste « derrière »), mais la caméra peut se placer **au-dessus de son ouverture nord** (x ≈ 50) et viser vers le bas à environ −45°, bien loin de la limite de −70°.

#### 4.3 Recentrer le couteau dans la fente
1. Clic sur `Couteau_DerriereCanape` (dossier `Preuves`).
2. **Détails** → *Emplacement* X : **28 → 43** (Y 200, Z 0,5, Yaw 90 inchangés). Le pivot de ce mesh est dans un coin : avec Yaw 90, le couteau couvre x **37 → 43**, y 200 → 230, c'est-à-dire le **milieu** de la fente (10 → 70).

#### 4.4 Refermer le bout sud de la fente : `Salon_BoutDeCanape`
Le premier contrôle des lignes de vue (§5) a montré qu'une fente plus large se voit **en enfilade depuis le sud** : en marchant de l'entrée vers le salon (segment départ → point 0 de la ronde), le policier regarde vers le nord, à travers la porte P1, **tout le long** de la fente, jusqu'au couteau (rayons libres depuis (131 ; 638) à (147 ; 580)). Il fallait donc fermer ce bout-là par un meuble.
1. **Placer des acteurs** → *Formes* → **Cube** → glisser dans le viewport.
2. **Détails** → *Emplacement* = **(40 ; 355 ; 40)** ; *Rotation* 0 ; *Échelle* = **(0,6 ; 0,5 ; 0,8)** → un petit meuble de 60 × 50 × 80 cm (x 10 → 70, y 330 → 380, z 0 → 80), collé au bout sud du canapé et au mur ouest.
3. *Matériaux → Élément 0* = `MI_Maison_Bois` ; *Collision Presets* = **BlockAll** (défaut du cube) ; *Mobilité* = **Static** (comme les autres meubles).
4. **Organiseur** → F2 → `Salon_BoutDeCanape` → le glisser dans le dossier `Maison/Meubles`.
   > Premier essai à **60 cm** de haut : un rayon rasant passait encore au-dessus, depuis (136 ; 618). À **80 cm**, plus aucun.

La fente ne s'ouvre plus que **par le nord**, dans le passage de 110 cm entre le mur nord et le canapé (y 10 → 120). Pour s'y rendre depuis la porte P1, on contourne la table basse par l'est (le passage entre le canapé, x 160, et la table basse, x 200, ne fait plus que 40 cm : le joueur ne s'y faufile pas).

#### 4.5 R3 — `Sol_Dehors`
J'ai corrigé **le journal**, pas le niveau : `Sol_Dehors` porte bien `WorldGridMaterial` (matériau par défaut du moteur, la grille grise à carreaux). Je le garde : il est neutre, et sa grille aide à juger les distances quand on regarde dehors. Rien à faire dans l'éditeur. (Pour vérifier : clic sur `Sol_Dehors` → **Détails** → *Matériaux* → *Élément 0*.)

#### 4.6 Enregistrer
**Fichier → Enregistrer tout (Ctrl+Maj+S)**. Contrôle « le fichier fait foi » : j'ai **rechargé** `L_Maison` depuis le disque (Fichier → Ouvrir le niveau) et relu les trois acteurs : canapé x 70 → 160, bout de canapé x 10 → 70 / y 330 → 380 / z 0 → 80, couteau x 37 → 43 ; 103 acteurs.

### 5. Compilation et tests
- **Compilation** : aucune.
- **Éditeur — ce que la police peut voir** (rayons Visibility du niveau, *sans* tenir compte du cône de vision, donc plus sévère que le jeu) : depuis chaque point du chemin de ronde tous les **5 cm**, à 5 hauteurs d'yeux (130, 145, 162, 180, 200 cm), vers 9 points du couteau (centre et coins) :
  - canapé décalé seul : **165 rayons libres sur 13 230**, tous depuis le segment départ → point 0 (et le retour 18 → 19) à travers P1 → refusé ;
  - avec le bout de canapé de 60 cm : 3 positions encore libres ;
  - avec le bout de canapé de **80 cm** : **0 rayon libre sur 43 335**.
- **Éditeur — la visée du joueur** (sphère de 10 cm, 300 cm, tangage ≥ −70°) depuis le passage nord : **1 484** combinaisons (position, hauteur de caméra, point visé) atteignent le couteau, par exemple caméra en (44 ; 44 ; 160), tangage −43°.
- **Éditeur — le chemin du policier** : capsule de 35 × 90 cm glissée le long des 20 segments (profil *Pawn*, objets physiques ignorés, D033) → **aucun obstacle**. Passage nord du canapé (capsule du joueur, de x 330 à 50 à y 65) → libre.
- **PIE 1 — ronde complète, joueur dans la cachette 1** (`BugItGo 400 1010 100 0 90 0`, `Walk`, `Nettoyeur.Mission.FinChrono`, vitesse 1) :
  - `ListePreuves` : 13 preuves, total 53,00, `Couteau_DerriereCanape … VuePolice=non` ;
  - arrêts aux points 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 ; **aucun `passage bloque`**, **jamais** `voit le joueur` ; 11 preuves vues, **pas le couteau** ;
  - **`ECHEC | Raison = RondeTerminee | Score final = 75.5 % | Vues = 11 | Restantes = 2`** (couteau, empreinte) — inchangé ;
  - durée : 15:24:30,18 → 15:25:50,51 = **80,3 s** (dans 60–90 s).
- **PIE 2 — le couteau à la vraie visée, puis un vrai lancer** :
  1. Joueur posé en (50 ; 65), au nord du canapé, au-dessus de l'ouverture de la fente ; regard tourné vers le couteau (*Control Rotation* : tangage **−45°**, lacet 94°). Caméra mesurée en (51 ; 52 ; 168), couteau à **233 cm**.
  2. `GetCurrentFocus` de l'`InteractionComponent` = **`Couteau_DerriereCanape`** (la vraie visée du jeu, pas un rayon à moi).
  3. saisie (= clic droit maintenu, D019) → `IsHoldingObject` = **vrai** ; le couteau sort de la fente (z 0,5 → 56).
  4. Joueur déplacé par petits pas de 40–50 cm (déplacement **avec collision**) le long du mur nord, puis vers (436 ; 238), face au nord, tangage +5° : le couteau tenu suit et se place devant la fenêtre F1 (473 ; 137 ; 137).
  5. armer le lancer (= clic gauche pendant le port, D019) → `IsModeLancer` = vrai ; lancer (= relâcher le clic droit) → le couteau part → log **`Preuve evacuee dehors : Couteau_DerriereCanape (Couteau), gravite 6.00`** ; il finit dehors en y = −32.
  > Un premier essai avait **téléporté** le joueur de 400 cm d'un coup : l'objet tenu, tiré vers le point de saisie, est passé de l'autre côté du mur. Ce n'est pas un défaut du jeu (on ne se téléporte pas en jouant), mais je l'ai jeté et refait le test pas à pas.
- **Log** (sessions du correctif) : aucun Warning ni Error du jeu. Un seul Warning, du moteur : `Many (31) failed FindConsoleObject() for 'Walk'`, causé par la commande de triche `Walk` tapée en console pendant le test (sans rapport avec le niveau).
- **Non testés ici** : la vraie traîne de la housse (R1, correctif C++ en cours, retest par la QA après Live Coding) ; la cachette 2 (salle de bain, loin du salon, rien n'y a changé).

### 6. Git
Aucun commit (consigne). En attente : `Content/Nettoyeur/Maps/L_Maison.umap` (LFS), `doc/agents/editeur-contenu.md`, `doc/taches/T011-maison.md`.

### 7. Résultat et points ouverts
- **R2 corrigé** : la preuve masquée reste invisible pour la ronde et se ramasse avec la vraie visée, puis s'évacue par un vrai lancer.
- **R3 corrigé** côté doc.
- **À l'orchestrateur** : l'écart « S'échapper compte le couteau comme vu » (86,8 %) est inchangé (code T007 / T010).
- **Geste du développeur** : aucun montage. À la validation : aller au nord du canapé (contourner la table basse par l'est), regarder vers le bas dans la fente, maintenir le clic droit sur le couteau, puis le lancer (clic gauche pour l'arc, relâcher le clic droit) par la fenêtre du salon.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `actor.set_actor_location(...)` sur `Salon_Canape` et `Couteau_DerriereCanape` | Détails → Transformation → Emplacement |
| `spawn_actor_from_class(StaticMeshActor)` + `set_static_mesh(Cube)` + `set_actor_scale3d` + `set_material(0, MI_Maison_Bois)` + `set_folder_path` + `set_actor_label` | Placer des acteurs → Cube → glisser ; Détails → Transformation, Matériaux ; Organiseur → F2, glisser dans le dossier |
| `line_trace_single` (Visibility) depuis le chemin de ronde | PIE + `Nettoyeur.Ronde.Debug 1` : un rayon vert qui touche le couteau = vu |
| `sphere_trace_single` (rayon 10 cm) depuis la caméra | en PIE, regarder le couteau : le prompt de saisie apparaît |
| `capsule_trace_single_by_profile(…, "Pawn")` | lancer la ronde et chercher `passage bloque` dans le log ; marcher dans le passage |
| `load_level(L_Maison)` puis relecture des acteurs | Fichier → Ouvrir le niveau, cliquer les acteurs, lire les Détails |
| PIE : `pawn.set_actor_location` (avec collision), `controller.set_control_rotation`, `InteractionComponent.get_current_focus`, `action_principale`, `entrer_mode_lancer` | marcher (ZQSD), tourner la souris, clic droit maintenu pour porter, clic gauche pour armer, relâcher le clic droit pour lancer (D019) |
| `ue_save_all` | Fichier → Enregistrer tout |

### 9. Pièges pour le fil pédagogique
- **Une cachette d'objet se dimensionne à la visée** : sphère de visée de 10 cm + limite de −70° du regard = une fente de 25 cm est inatteignable. Calculer avant de placer.
- **Élargir une cachette ouvre des lignes de vue** : la fente de 60 cm se voyait en enfilade depuis l'entrée, à travers une porte. Toute modification d'une cachette se revérifie depuis **tout** le chemin de ronde.
- **Un rayon « rasant » compte** : 60 cm de meuble ne suffisaient pas, 80 cm oui. On vérifie à plusieurs hauteurs d'yeux, pas seulement au centre.
- **Le journal doit décrire le niveau tel qu'il est enregistré** (R3), et un test par téléportation ne vaut pas « testé à la main » (R2).

---

## T011 — La maison (greybox) : niveau `L_Maison`, meubles, preuves, dehors, ronde (éditeur) — 2026-12-11

**Objectif :** le niveau de mission du sprint : une maison de plain-pied en formes grises où l'on joue une mission complète, du menu jusqu'à l'écran de résultat, avec un équilibrage qui oblige à vraiment nettoyer, évacuer et se cacher.
**Étape du GDD :** §4 (niveau / maison), §9 (inspection) ; décisions D024, D027, D029, D031, D033.
**Branche :** `tache/T011-maison` (non changée, **aucun commit** : l'orchestrateur commite). Aucune compilation C++ (aucun code).

> Tout a été fait dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`). Chaque action est retraduite en gestes ci-dessous ; le §8 donne la correspondance « appel MCP → geste manuel ». Aucun graphe Blueprint, aucun Concepteur : **rien à monter par le développeur**. `Lvl_FirstPerson` et `L_Maison01` **ne sont pas modifiés** (vérifié par `git status`).

### 1. Fichiers créés / modifiés
**Créés**
- `Content/Nettoyeur/Maps/L_Maison.umap` — le niveau de mission. **Niveau simple** (pas World Partition, [notion](#notion-niveau-simple)) : tout est dans ce seul fichier, il n'y a **aucun** fichier dans `__ExternalActors__`.
- `Content/Nettoyeur/Maison/` (dossier nouveau) :
  - `MI_Maison_Bois`, `MI_Maison_Tissu`, `MI_Maison_Blanc`, `MI_Maison_Literie`, `MI_Maison_Bloqueur` — instances de `BasicShapeMaterial` pour distinguer les meubles (et les murs invisibles dans l'éditeur) ;
  - `BP_Preuve_Chaise`, `BP_Preuve_Lampe` — objets saisissables et lançables qui portent une preuve « objet déplacé » (copies de `BP_Preuve_Couteau`).
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_ObjetDeplace.uasset` — type de preuve « Objet déplacé » (famille ObjetDeplace, gravité 3, Directe, évacuable seul). **Données seulement** : aucun code nécessaire.

**Modifiés**
- `Content/Nettoyeur/Mission/WBP_MenuPrincipal.uasset` — Class Defaults *Niveau Mission* : `Lvl_FirstPerson` → **`L_Maison`**.

**Non modifiés** : `DA_Mission_Maison` (chrono gardé à 480 s, voir §4.10), `Lvl_FirstPerson`, `L_Maison01`, `BP_Policier`, tous les Blueprints existants.

Tous les nouveaux fichiers passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune. Rien ne manquait côté C++ : chaque besoin de la fiche s'est réglé avec les classes existantes (`AZoneDehors`, `ACheminRonde`, `APolicier`, `AConfigMission`, preuves…) et un Data Asset de type.

### 3. Configuration
Aucune (Project Settings inchangés : *Game Default Map* reste `L_MenuPrincipal` depuis T007, voir [Maps & Modes](#notion-maps-modes-world-settings) ; le menu envoie maintenant vers `L_Maison`).

### 4. Étapes dans l'éditeur

#### 4.0 Inventaire avant de commencer (fiche, travail attendu 1)
Relevé dans `Lvl_FirstPerson` (lecture seule) :

| Élément | Réglage repris dans `L_Maison` |
|---|---|
| World Settings → *GameMode Override* | `BP_FirstPersonGameMode` (personnage du jeu, HUD, ceinture, réticule) |
| `ConfigMission` | *Mission* = `DA_Mission_Maison` (480 s, seuil 25 %, niveau menu `L_MenuPrincipal`) |
| Zone Dehors | `AZoneDehors`, *Box Extent* réglable, profil *Trigger* posé par le C++ |
| Ronde | `ACheminRonde` (points en coordonnées relatives au chemin, case *Arrêt*), `BP_Policier` (*Chemin* sur l'instance) |
| Empreinte | une `BP_PreuveNettoyable` dont le composant `ComposantPreuve` a *Type Preuve* = `DA_TypePreuve_Empreinte` (surcharge d'instance) |
| Types existants | Sang 2, Empreinte 7 (**UV seulement**), TracePas 3, Arme (couteau) 6, Corps 10, Partie de corps 4, OutilSouillé 3 ; **aucun type « objet déplacé » générique** → création de `DA_TypePreuve_ObjetDeplace` (autorisé par la fiche) |
| États du corps | `DA_EtatCorps_Demembre` : bras et jambes cachés, **+2** de gravité (corps = 12) |

#### 4.1 Plan de la maison (cotes en cm, repère du monde)
X vers la droite (est), Y vers le bas (sud) ; le nord est en haut (Y = 0). Murs de **300 cm** de haut, **20 cm** d'épaisseur, **centrés** sur les lignes indiquées. Sol à z = 0, plafond de z 300 à 320.

```
x (cm) 0     300        900 1050       1600   (1 colonne = 50 cm, 1 ligne = 100 cm)
y=0    +-------F1--------+-----F2------+
       |canape           |plan travail |
       |   SALON 9x5     | CUISINE 7x5 |
y=250  |      corps      P3      table P2  (porte arriere)
       |(couteau)        |             |
y=500  +-P1--+-----P4----+---P5--------+
y=600  |     P6   COULOIR 13x1,8       |
y=700  |     +--P7----------+---P8-----+
       |ENTR | CHAMBRE 7,5x4|SdB 5,5x4 |
y=850  PE3x6 |armoire   lit |     col. |
       |     |cach.1        |     cach2|
       |     |              |lav.baign.|
y=1100 +-----+-----F3-------+---F4-----+
```

| Ouverture | Mur | Position | Taille |
|---|---|---|---|
| PE porte d'entrée | ouest (x = 0) | y 800 → 900 | 100 × 210 cm |
| P2 porte arrière (cuisine) | est (x = 1600) | y 200 → 300 | 100 × 210 cm |
| F1 fenêtre salon | nord (y = 0) | x 390 → 510 | 120 × 100 cm, z 90 → 190 |
| F2 fenêtre cuisine | nord | x 1190 → 1310 | idem |
| F3 fenêtre chambre | sud (y = 1100) | x 615 → 735 | idem |
| F4 fenêtre salle de bain | sud | x 1265 → 1385 | idem |
| P1 entrée → salon | y = 500 | x 100 → 200 | 100 × 210 cm, sans battant |
| P4 salon → couloir | y = 500 | x 600 → 700 | idem |
| P5 cuisine → couloir | y = 500 | x 1100 → 1200 | idem |
| P3 salon → cuisine | x = 900 | y 200 → 300 | idem |
| P6 entrée → couloir | x = 300 | y 550 → 650 | idem |
| P7 couloir → chambre | y = 700 | x 450 → 550 | idem |
| P8 couloir → salle de bain | y = 700 | x 1250 → 1350 | idem |

**Écarts au plan indicatif de la fiche (justifiés) :** 16 × 11 m respecté ; **4 fenêtres** (au lieu d'au moins 3) pour qu'il y ait une fenêtre dans chaque pièce à preuves ; une porte **salon → cuisine** (P3) **alignée** sur la porte arrière (même y 200–300) : c'est le **chemin de la housse pleine**, en ligne droite du salon jusque dehors (une housse de 190 cm qu'on traîne passe mal deux virages serrés dans un couloir) ; une porte entrée → salon (P1) **et** une porte couloir → salon (P4) : la maison fait une boucle, plus agréable à parcourir et utile à la ronde.

#### 4.2 Créer le niveau (procédure)
1. **Fichier → Nouveau niveau (New Level)** → **Niveau vide (Empty Level)** → **Créer**. *Pas* « Open World » : on veut un **niveau simple**, sans World Partition ([notion](#notion-niveau-simple)), comme `L_MenuPrincipal`.
2. **Fichier → Enregistrer le niveau sous** → `Content/Nettoyeur/Maps/` → `L_Maison` → **Enregistrer**.
3. **Fenêtre → Paramètres du monde (World Settings)** → *Game Mode* → **GameMode Override** = `BP_FirstPersonGameMode`. **Ctrl+S**.
4. Dans l'**Organiseur (Outliner)**, j'ai rangé les acteurs dans des **dossiers** (clic droit → *Créer un dossier*, puis glisser les acteurs) : `Maison/Murs`, `Maison/Meubles`, `Eclairage`, `Dehors/Zones`, `Dehors/Bloqueurs`, `Spawn`, `Spawn/Outils`, `Preuves`, `Police`. Ça ne change rien au jeu, ça rend les 102 acteurs lisibles.

#### 4.3 Matériaux de greybox (dossier `Content/Nettoyeur/Maison/`)
1. **Navigateur de contenu** → `Content/Nettoyeur/` → clic droit → **Nouveau dossier** → `Maison`.
2. Dans `Maison/` : clic droit → **Matériau → Instance de matériau** → nom (tableau) → double-clic → **Détails** → *Parent* = `BasicShapeMaterial` (`/Engine/BasicShapes/`, cocher **Afficher le contenu du moteur** dans les réglages du sélecteur s'il n'apparaît pas) → *Vector Parameter Values* → cocher **Color** → valeur → **Enregistrer**. Voir [instance de matériau](rendu.md#notion-material-instance).

| Instance | Color (R ; G ; B) | Pour |
|---|---|---|
| `MI_Maison_Bois` | 0,30 ; 0,17 ; 0,08 | tables, armoire, bibliothèque, table de nuit, chaise |
| `MI_Maison_Tissu` | 0,40 ; 0,07 ; 0,07 | canapé |
| `MI_Maison_Blanc` | 0,80 ; 0,80 ; 0,78 | cuisine, salle de bain, lampe |
| `MI_Maison_Literie` | 0,25 ; 0,35 ; 0,55 | lit |
| `MI_Maison_Bloqueur` | 0 ; 0,9 ; 0,9 (cyan) | murs invisibles : on les voit dans l'éditeur, cachés en jeu |

Murs et plafond : `M_Mur` ; sol : `M_Sol` (`Content/Nettoyeur/Materiaux/`, comme `L_Maison01`).

#### 4.4 Murs, sol, plafond ([greybox](#notion-greybox))
Chaque morceau est un **Cube** du moteur : **Placer des acteurs (Place Actors)** → *Formes (Shapes)* → **Cube** → glisser dans le viewport. Le cube fait 100 cm et son pivot est **au centre**. Pour un pavé qui va de x0 à x1, y0 à y1, z0 à z1 :
- **Emplacement** = ((x0 + x1)/2 ; (y0 + y1)/2 ; (z0 + z1)/2) ;
- **Échelle** = ((x1 − x0)/100 ; (y1 − y0)/100 ; (z1 − z0)/100) ;
- *Matériaux → Élément 0* = `M_Mur` ; *Collision Presets* = **BlockAll** (défaut du cube) ; libellé (F2) dans l'Organiseur.

**Un mur percé** se monte en **morceaux** autour de l'ouverture : morceau plein à gauche, morceau plein à droite, un **linteau** au-dessus (z 210 → 300 pour une porte ; z 190 → 300 pour une fenêtre) et, pour une fenêtre, une **allège** dessous (z 0 → 90). Exemple : le mur nord (y = 0, de x −10 à 1610) avec F1 (x 390–510) et F2 (x 1190–1310) donne 7 morceaux :

| Libellé | x | y | z | Emplacement | Échelle |
|---|---|---|---|---|---|
| `Mur_Nord_1` | −10 → 390 | −10 → 10 | 0 → 300 | (190 ; 0 ; 150) | (4 ; 0,2 ; 3) |
| `Mur_Nord_2` (allège F1) | 390 → 510 | −10 → 10 | 0 → 90 | (450 ; 0 ; 45) | (1,2 ; 0,2 ; 0,9) |
| `Mur_Nord_3` (linteau F1) | 390 → 510 | −10 → 10 | 190 → 300 | (450 ; 0 ; 245) | (1,2 ; 0,2 ; 1,1) |
| `Mur_Nord_4` | 510 → 1190 | −10 → 10 | 0 → 300 | (850 ; 0 ; 150) | (6,8 ; 0,2 ; 3) |
| `Mur_Nord_5` / `_6` | 1190 → 1310 | | 0 → 90 / 190 → 300 | allège / linteau F2 | |
| `Mur_Nord_7` | 1310 → 1610 | −10 → 10 | 0 → 300 | (1460 ; 0 ; 150) | (3 ; 0,2 ; 3) |

Les autres murs suivent la même règle (39 morceaux en tout) :

| Mur (préfixe du libellé) | Ligne | Étendue | Ouvertures | Morceaux |
|---|---|---|---|---|
| `Mur_Nord` | y = 0 | x −10 → 1610 | F1, F2 | 7 |
| `Mur_Sud` | y = 1100 | x −10 → 1610 | F3 (615–735), F4 (1265–1385) | 7 |
| `Mur_Ouest` | x = 0 | y 10 → 1090 | PE (800–900) | 3 |
| `Mur_Est` | x = 1600 | y 10 → 1090 | P2 (200–300) | 3 |
| `Mur_SalonCuisine_Couloir` | y = 500 | x 10 → 1590 | P1, P4, P5 | 7 |
| `Mur_Salon_Cuisine` | x = 900 | y 10 → 490 | P3 | 3 |
| `Mur_Entree` | x = 300 | y 510 → 1090 | P6 | 3 |
| `Mur_Couloir_Chambre_SdB` | y = 700 | x 310 → 1590 | P7, P8 | 5 |
| `Mur_Chambre_SdB` | x = 1050 | y 710 → 1090 | — | 1 |

Les murs extérieurs le long de X débordent de 10 cm aux deux bouts (−10 et 1610) pour fermer les angles ; les murs intérieurs s'arrêtent sur la face des murs qu'ils touchent.

Dalles :
| Libellé | Étendue | Emplacement | Échelle | Matériau |
|---|---|---|---|---|
| `Sol_Maison` | x −10 → 1610, y −10 → 1110, z −20 → 0 | (800 ; 550 ; −10) | (16,2 ; 11,2 ; 0,2) | `M_Sol` |
| `Plafond` | idem, z 300 → 320 | (800 ; 550 ; 310) | (16,2 ; 11,2 ; 0,2) | `M_Mur` |
| `Sol_Dehors` | 80 × 80 m, dessus à z −1 | (800 ; 550 ; −11) | (80 ; 80 ; 0,2) | `WorldGridMaterial` (matériau par défaut du moteur, laissé tel quel : la grille aide à juger les distances dehors) — *corrigé R3, l'entrée disait à tort `BasicShapeMaterial`* |

`Sol_Dehors` (1 cm sous le sol de la maison, pas de [Z-fighting](#notion-z-fighting)) reçoit les objets jetés dehors : sans lui, ils tomberaient sans fin.

#### 4.5 Meubles (statiques, avec collision)
Même geste (Cube, échelle, matériau). Collision **BlockAll** : ils arrêtent le joueur, le policier et les rayons de la police — c'est ce qui permet de **cacher** une preuve ou le joueur.

| Libellé | x | y | z (haut) | Matériau | Rôle |
|---|---|---|---|---|---|
| `Salon_Canape` | ~~35 → 125~~ **70 → 160** (correctif R2) | 120 → 330 | 85 | Tissu | le couteau est caché derrière (fente de ~~25~~ **60 cm** contre le mur, voir « Correctifs QA R2/R3 ») |
| `Salon_BoutDeCanape` (ajouté, R2) | 10 → 70 | 330 → 380 | 80 | Bois | ferme le bout sud de la fente : sans lui, la police verrait le couteau par la porte P1 |
| `Salon_TableBasse` | 200 → 300 | 180 → 280 | 45 | Bois | |
| `Salon_Bibliotheque` | 845 → 890 | 340 → 480 | 180 | Bois | |
| `Cuisine_PlanDeTravail` | 930 → 1580 | 10 → 70 | 90 | Blanc | sous la fenêtre F2 (allège à 90) |
| `Cuisine_Frigo` | 1520 → 1590 | 400 → 490 | 190 | Blanc | |
| `Cuisine_Table` | 1280 → 1430 | 330 → 430 | 75 | Bois | porte l'empreinte |
| `Chambre_Lit` | 840 → 1040 | 820 → 980 | 50 | Literie | |
| `Chambre_Armoire` | 310 → 460 | 880 → 940 | 210 | Bois | **cachette 1** derrière (côté sud) |
| `Chambre_TableDeNuit` | 980 → 1040 | 760 → 815 | 55 | Bois | |
| `SdB_Baignoire` | 1300 → 1580 | 1010 → 1080 | 55 | Blanc | sous la fenêtre F4 |
| `SdB_Lavabo` | 1070 → 1120 | 880 → 960 | 85 | Blanc | |
| `SdB_WC` | 1070 → 1130 | 1010 → 1080 | 45 | Blanc | |
| `SdB_Colonne` | 1360 → 1410 | 715 → 800 | 200 | Blanc | **cachette 2** derrière (côté est), ajoutée après la vérification des lignes de vue (§4.9) |
| `Entree_SocleBouton` | 20 → 60 | 1030 → 1070 | 95 | `BasicShapeMaterial` | socle du bouton S'échapper |

(Tous posés au sol : bas à z = 0.)

#### 4.6 Éclairage
1. **Placer des acteurs** → *Lumières (Lights)* → **Directional Light** → libellé `Soleil`, *Rotation* Y (Pitch) = **−45**, Z (Yaw) = **30** ; *Atmosphere Sun Light* coché. **Sky Atmosphere** (`SkyAtmosphere`), **Sky Light** (*Real Time Capture* coché), **Exponential Height Fog** (`Brouillard`) : c'est le ciel bleu qu'on voit par les fenêtres. Sans eux, les fenêtres sont des trous noirs.
2. Une **Point Light** par pièce, à **z = 270** (sous le plafond), au centre de la pièce : `Lumiere_Entree` (150 ; 800), `Lumiere_Salon` (450 ; 250), `Lumiere_Cuisine` (1250 ; 250), `Lumiere_Couloir` (950 ; 600), `Lumiere_Chambre` (675 ; 900), `Lumiere_SdB` (1325 ; 900). **Détails** → *Light* → *Intensity Units* = **Candelas**, *Intensity* = **60** ; *Attenuation Radius* = **900**.
   > Premier essai à 400 cd : l'intérieur était éblouissant et l'**exposition automatique** de la caméra s'est réglée sur lui, si bien que le ciel des fenêtres paraissait **noir**. À 60 cd, l'intérieur reste bien lisible et le ciel est bleu (captures en PIE). Voir [notion](#notion-lumiere-exposition).

#### 4.7 Dehors : zones et murs invisibles (D027)
**Zones Dehors** — **Placer des acteurs** → chercher `Zone Dehors` → glisser → **Détails** → composant **Boite** → *Box Extent* = **(150 ; 150 ; 150)** (une boîte de 3 × 3 × 3 m) :

| Libellé | Emplacement | Boîte (monde) | Distance à l'intérieur |
|---|---|---|---|
| `ZoneDehors_PorteEntree` | (−170 ; 850 ; 150) | x −320 → −20, y 700 → 1000 | 10 cm de la face extérieure du mur (x = −10) |
| `ZoneDehors_PorteArriere` | (1770 ; 250 ; 150) | x 1620 → 1920, y 100 → 400 | idem (face à 1610) |
| `ZoneDehors_FenetreSalon` | (450 ; −170 ; 150) | y −320 → −20 | idem |
| `ZoneDehors_FenetreCuisine` | (1250 ; −170 ; 150) | y −320 → −20 | idem |
| `ZoneDehors_FenetreChambre` | (675 ; 1270 ; 150) | y 1120 → 1420 | idem |
| `ZoneDehors_FenetreSdB` | (1325 ; 1270 ; 150) | y 1120 → 1420 | idem |

Chaque zone commence **10 cm après** la face extérieure du mur : elle ne touche **jamais** l'intérieur (remarque QA de T008), mais un objet qui franchit l'ouverture y entre aussitôt. Elle est large (3 m) et haute (z 0 → 300) pour attraper aussi un objet lancé en cloche.

**Murs invisibles** ([notion](#notion-mur-invisible-pawn)) — un **Cube** dans l'épaisseur de chaque ouverture extérieure, un peu plus grand qu'elle :

| Libellé | x | y | z |
|---|---|---|---|
| `Bloqueur_PorteEntree` | −10 → 10 | 795 → 905 | 0 → 215 |
| `Bloqueur_PorteArriere` | 1590 → 1610 | 195 → 305 | 0 → 215 |
| `Bloqueur_FenetreSalon` | 385 → 515 | −10 → 10 | 85 → 195 |
| `Bloqueur_FenetreCuisine` | 1185 → 1315 | −10 → 10 | 85 → 195 |
| `Bloqueur_FenetreChambre` | 610 → 740 | 1090 → 1110 | 85 → 195 |
| `Bloqueur_FenetreSdB` | 1260 → 1390 | 1090 → 1110 | 85 → 195 |

Pour chacun, **Détails** :
1. *Matériaux → Élément 0* = `MI_Maison_Bloqueur` (cyan, pour le voir dans l'éditeur).
2. *Collision* → *Collision Presets* = **Custom…** ; *Collision Enabled* = **Query Only (No Physics Collision)** ; *Object Type* = **WorldStatic** ; dans le tableau *Collision Responses*, cliquer l'en-tête **Ignore** (tout passe à Ignore), puis cocher **Block** sur la seule ligne **Pawn**. Vérifier : Visibility = Ignore, Camera = Ignore, PhysicsBody = Ignore.
3. *Collision* → *Generate Overlap Events* = **décoché**.
4. *Rendu (Rendering)* → **Actor Hidden In Game** = **coché** ; *Lumière* → *Cast Shadow* = **décoché**.

#### 4.8 Spawn et preuves
**Spawn (entrée)** — glisser depuis le Navigateur de contenu ou *Placer des acteurs* :

| Libellé | Asset / classe | Emplacement | Rotation | Note |
|---|---|---|---|---|
| `PlayerStart` | Player Start | (150 ; 950 ; 100) | Z (Yaw) = **−90** | regard vers le nord : salon (P1) et couloir (P6) en face |
| `ConfigMission` | Config Mission | (100 ; 1000 ; 200) | 0 | *Mission* = `DA_Mission_Maison` ; **un seul** |
| `TableauObjectifs` | `BP_TableauObjectifs` | (282 ; 850 ; 160) | Yaw **180** | contre le mur est de l'entrée, face au joueur ; planche de z 85 à 235 |
| `BoutonEchapper` | `BP_BoutonEchapper` | (40 ; 1050 ; 100) | 0 | posé sur `Entree_SocleBouton` (95 cm) |
| `Housse` | `BP_Housse` | (185 ; 1045 ; 8,5) | 0 | **une seule**, à plat contre le mur sud |
| `Outil_Eponge` | `BP_Outil_Eponge` | (240 ; 780 ; 3) | 0 | sous le tableau |
| `Outil_Serpillere` | `BP_Outil_Serpillere` | (220 ; 830 ; 2,5) | Y (Pitch) = 90 | couchée (100 cm de long : décalée de 20 cm pour ne pas toucher le mur) |
| `Outil_Chiffon` | `BP_Outil_Chiffon` | (240 ; 880 ; 1,5) | 0 | |
| `Outil_PiedDeBiche` | `BP_Outil_PiedDeBiche` | (230 ; 930 ; 2) | Pitch 90 | couché |

**Le crime** — corps démembré dans le salon, ses morceaux ailleurs :

| Libellé | Asset | Emplacement | Rotation | Pièce | Gravité | Vue par la ronde ? |
|---|---|---|---|---|---|---|
| `Corps_Demembre` | `BP_Corps`, *Etat Corps* = `DA_EtatCorps_Demembre` | (520 ; 300 ; 11) | 0 | salon | **12** (10 + 2) | oui |
| `Bras_Cuisine` | `BP_PartieCorps_Bras` | (1100 ; 140 ; 5) | Pitch 90 | cuisine | 4 | oui |
| `Jambe_Chambre` | `BP_PartieCorps_Jambe` | (620 ; 920 ; 7) | Pitch 90 | chambre | 4 | oui |
| `Bras_SdB` | `BP_PartieCorps_Bras` | (1250 ; 900 ; 5) | Pitch 90, Yaw 90 | salle de bain | 4 | oui |
| `Couteau_DerriereCanape` | `BP_Preuve_Couteau` | ~~(28 ; 200 ; 0,5)~~ **(43 ; 200 ; 0,5)** (R2) | Yaw 90 | salon, **entre le canapé et le mur** | 6 | **non (masquée)** |
| `Lampe_Renversee` | `BP_Preuve_Lampe` | (250 ; 410 ; 12,5) | Pitch 90 (couchée) | salon | 3 | oui |
| `Chaise_Renversee` | `BP_Preuve_Chaise` | (1470 ; 150 ; 22,5) | X (Roll) 90 (sur le flanc) | cuisine | 3 | oui |
| `Tache_Salon1` | `BP_TacheSang` | (470 ; 370 ; 0,1) | Yaw 20 | salon | 2 | oui |
| `Tache_Salon2` | `BP_TacheSang` | (650 ; 230 ; 0,1) | Yaw −30 | salon | 2 | oui |
| `Trainee_SalonCuisine1` | `BP_TacheSang`, échelle (1,8 ; 0,6 ; 1) | (845 ; 250 ; 0,1) | 0 | salon, jusqu'au seuil P3 | 2 | oui |
| `Trainee_SalonCuisine2` | `BP_TacheSang`, échelle (1,8 ; 0,6 ; 1) | (955 ; 250 ; 0,1) | 0 | cuisine, depuis le seuil P3 | 2 | oui |
| `Tache_SdB` | `BP_TacheSang` | (1180 ; 960 ; 0,1) | Yaw 45 | salle de bain | 2 | oui |
| `Empreinte_TableCuisine` | `BP_PreuveNettoyable`, échelle (0,25 ; 0,25 ; 0,02) | (1342 ; 368 ; 75) | 0 | sur la table de la cuisine | 7 | non (UV seulement) |

Gestes particuliers :
- **Corps** : après l'avoir glissé, **Détails → Corps → Etat Corps** = `DA_EtatCorps_Demembre` : bras et jambes disparaissent aussitôt dans le viewport ([OnConstruction](gameplay-cpp.md#notion-onconstruction)).
- **Traînée** : deux taches étirées (*Échelle* X = 1,8, Y = 0,6 → 108 × 27 cm) bout à bout de part et d'autre du seuil P3 (2 cm d'écart pour éviter le [Z-fighting](#notion-z-fighting)) : du salon (x 791) à la cuisine (x 1009). Ce sont **deux** taches de la liste (5 taches en tout, dont la traînée).
- **Empreinte** : glisser `BP_PreuveNettoyable` → **Détails** → composant **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_Empreinte` ; *Échelle* de l'acteur = **(0,25 ; 0,25 ; 0,02)**.
  > **Piège** : la racine de ce Blueprint est le mesh lui-même, réglé à (0,8 ; 0,8 ; 0,02) dans le Blueprint. L'échelle de l'**acteur** placé **remplace** cette valeur (c'est la même). Mon premier essai à (0,3 ; 0,3 ; 1) a donné un pavé de 30 × 30 × **100 cm** sur la table. Il faut garder Z = 0,02. Le pivot de `SM_Cube` (gabarit) est dans un **coin** : l'empreinte couvre x 1342 → 1367, y 368 → 393.

**Type et Blueprints « objet déplacé »** :
1. `Content/Nettoyeur/Preuves/Types/` → clic droit → **Divers → Data Asset** → `EvidenceTypeDataAsset` → `DA_TypePreuve_ObjetDeplace` : *Famille* = **Objet déplacé** ; *Nom Affiche* = `Objet déplacé` ; *Description* = `Un objet renversé ou déplacé pendant le crime.` ; *Gravite Par Defaut* = **3** ; *Visibilite* = **Directe** ; *Evacuation → Evacuable Seul* = **coché**. **Enregistrer**.
2. Clic droit sur `Content/Nettoyeur/Preuves/BP_Preuve_Couteau` → **Dupliquer** → `BP_Preuve_Chaise` → le **déplacer** dans `Content/Nettoyeur/Maison/` (glisser → *Déplacer ici*) ; même chose pour `BP_Preuve_Lampe`. ([Dupliquer ≠ enfant](#notion-dupliquer-blueprint).)
3. Dans chacun, composant mesh racine (**StaticMesh**) :

| | `BP_Preuve_Chaise` | `BP_Preuve_Lampe` |
|---|---|---|
| Static Mesh | `Cube` (moteur, pivot au centre) | `Cylinder` (moteur) |
| Échelle | (0,45 ; 0,45 ; 0,9) → 45 × 45 × 90 cm | (0,25 ; 0,25 ; 0,6) → Ø 25 × 60 cm |
| Matériaux → Élément 0 | `MI_Maison_Bois` | `MI_Maison_Blanc` |
| Physique → Mass (kg) (case cochée) | **4** | **2** |

   Hérités de la copie, vérifiés : *Simulate Physics* ✓, *Collision Presets* = PhysicsActor, *Generate Overlap Events* ✓ (indispensable pour la zone Dehors), *Use CCD* ✓, *Allowed Interactions* = [Grab, Launch].
4. Composant **Evidence** → *Type Preuve* = `DA_TypePreuve_ObjetDeplace`. **Compiler** → **Enregistrer**.

#### 4.9 La ronde : chemin, policier, cachettes
1. **Placer des acteurs** → `Chemin Ronde` → *Emplacement* (0 ; 0 ; 0) (les points relatifs sont alors des coordonnées du monde) → libellé `Chemin_Ronde1`.
2. *Ronde → Points* → **+** vingt fois ; pour chaque élément : *Position* (X ; Y ; 0) et la case *Arrêt* :

| # | Position (x ; y) | Arrêt | Rôle |
|---|---|---|---|
| départ | `Policier_1` en (70 ; 850) | | juste derrière la porte d'entrée, **à l'intérieur** |
| 0 | (150 ; 570) | ☑ | seuil entrée → salon, regard vers le salon |
| 1 | (150 ; 430) | ☐ | entre dans le salon (P1) |
| 2 | (350 ; 350) | ☐ | contourne la table basse |
| 3 | (500 ; 110) | ☑ | salon, sous la fenêtre |
| 4 | (760 ; 400) | ☑ | salon, coin sud-est (évite le corps) |
| 5 | (820 ; 250) | ☐ | devant P3 |
| 6 | (1000 ; 250) | ☑ | seuil cuisine, regard vers l'est |
| 7 | (1250 ; 250) | ☐ | |
| 8 | (1450 ; 270) | ☑ | cuisine, près de la porte arrière |
| 9 | (1150 ; 300) | ☐ | évite la table |
| 10 | (1150 ; 560) | ☑ | sort par P5, regard vers le sud (couloir) |
| 11 | (1300 ; 560) | ☐ | |
| 12 | (1300 ; 730) | ☑ | **dans l'embrasure** de la salle de bain (P8), regard vers le sud |
| 13 | (1300 ; 560) | ☐ | |
| 14 | (950 ; 560) | ☑ | couloir, regard vers l'ouest |
| 15 | (500 ; 560) | ☐ | |
| 16 | (500 ; 730) | ☑ | **dans l'embrasure** de la chambre (P7), regard vers le sud |
| 17 | (500 ; 600) | ☐ | |
| 18 | (220 ; 600) | ☐ | repasse P6 bien droit |
| 19 | (120 ; 760) | ☑ | fin dans l'entrée |

3. Glisser `BP_Policier` → *Emplacement* (**70 ; 850 ; 92**), *Rotation* 0 (face à l'intérieur) → libellé `Policier_1` → *Policier | Chemin* → *Chemin* = `Chemin_Ronde1` → *Duree Arret* = **4** (au lieu de 3, voir ci-dessous).

**Pourquoi ces points.** Le policier regarde **dans sa direction de marche** ; à un arrêt il garde la direction du dernier segment et balaie ±60° (cône de ±45° en plus). Pour « regarder vers l'intérieur » d'une pièce, le **segment qui arrive** à l'arrêt doit donc **entrer** dans la pièce (ex. 11 → 12 va vers le sud). Il entre dans le salon et la cuisine ; pour la chambre et la salle de bain, il s'arrête **dans l'embrasure** (10 cm à l'intérieur), comme le demande la fiche (« arrêts au seuil, regard vers l'intérieur »).
> Premier essai : arrêts à 50 cm **dans le couloir** (y = 640). Les montants de la porte cachaient alors presque toute la chambre (le joueur au milieu de la chambre n'était **jamais** vu) : trop facile. Dans l'embrasure, le policier voit toute la pièce sauf derrière les grands meubles.

**Durée.** Chemin de 43,7 m à 150 cm/s = 29,1 s de marche ; 10 arrêts. Avec 3 s par arrêt (défaut), la simulation donnait **60,6 s** : trop près du bas de la plage 60–90 s. Plutôt que d'ajouter des points sans intérêt, j'ai mis *Duree Arret* = **4 s sur l'instance** (le Blueprint garde 3 s) : simulation **73 s**, balayage plus lent donc plus lisible. Mesuré en PIE : voir §5.

**Contrôles faits avant de jouer** (refaisables à la main, voir §8) :
- **Le policier ne se bloque pas** : une capsule de 35 × 90 cm, soulevée de 20 cm, glissée le long de chaque segment avec le profil *Pawn* (en ignorant les objets physiques, D033) : **aucun obstacle**. (Le premier tracé 18 → 19 (360 ; 600) → (120 ; 760) touchait le montant de P6 : corrigé en (500 ; 600) → (220 ; 600) → (120 ; 760).)
- **Ce qu'il voit** : simulation de la ronde ([notion](#notion-simulation-ronde)) : il voit les **11** preuves directes sauf le **couteau** (derrière le canapé) ; l'empreinte est « UV seulement ».
- **Cachettes** : grille de positions du joueur (tête à 160 cm, centre à 96 cm) testée contre toute la ronde :
  - **Cachette 1 — chambre, derrière l'armoire** : zone **x 360 → 440, y 980 → 1040** (entre l'armoire et le mur sud). Point conseillé **(400 ; 1010)**. Le reste de la chambre est vu (arrêt 16).
  - **Cachette 2 — salle de bain, derrière la colonne** : zone **x 1460 → 1540, y 780 → 900**. Point conseillé **(1500 ; 800)**. Sans la colonne, le coin était vu de loin, à travers deux portes (depuis la cuisine, à 23,8 s) : j'ai ajouté `SdB_Colonne` (§4.5).
  - Hors cachette : chambre au centre (700 ; 900) vu à 59,6 s, salle de bain (1200 ; 850) vu à 43,8 s, entrée (150 ; 950) vu à 65,4 s.

#### 4.10 Menu et chrono
1. Ouvrir `Content/Nettoyeur/Mission/WBP_MenuPrincipal` → **Class Defaults** → *Menu* → **Niveau Mission** = `L_Maison` → **Compiler** → **Enregistrer**.
2. `DA_Mission_Maison` → *Niveau Menu* : **inchangé** (`L_MenuPrincipal`). *Duree Nettoyage* : **inchangée, 480 s**. Justification (estimation d'une partie qui réussit, joueur qui connaît les commandes) :

| Action | Temps estimé |
|---|---|
| Découvrir la maison (6 pièces) | 40 s |
| Housse : entrée → salon (≈ 6 m traînés), l'ouvrir, y traîner le corps | 30 s |
| Aller chercher les 3 morceaux (cuisine, chambre, salle de bain) et les lâcher dans la housse | 75 s |
| Fermer, traîner la housse pleine (vitesse × 0,6) du salon à la porte arrière (≈ 11 m, en ligne droite par P3) | 25 s |
| Trouver et jeter le couteau, la lampe, la chaise par les fenêtres | 45 s |
| Prendre l'éponge, nettoyer 3 à 5 taches (4 essuyages chacune) | 40 à 60 s |
| Rejoindre une cachette | 15 s |
| **Total** | **≈ 4 min 30 à 5 min** |

8 min laissent ≈ 3 min de marge pour une **première** partie (chercher le couteau, rater un lancer, revenir chercher un outil) sans être trop larges : à 6 min, une première partie serait presque impossible ; à 10 min, il n'y a plus de pression. **480 s** reste donc la bonne valeur (le Data Asset n'est pas modifié).

#### 4.11 Équilibrage : total des gravités et scénario qui réussit
**Total du niveau** (`Nettoyeur.ListePreuves` → 13 preuves, *Total maximal* = **53,00**) :

| Preuves | Nombre × gravité | Somme | Vue par la ronde si on ne fait rien |
|---|---|---|---|
| Corps démembré | 1 × 12 | 12 | oui |
| Parties de corps | 3 × 4 | 12 | oui |
| Couteau (masqué derrière le canapé) | 1 × 6 | 6 | **non** |
| Taches de sang (dont 2 de traînée) | 5 × 2 | 10 | oui |
| Empreinte (UV seulement) | 1 × 7 | 7 | **non** |
| Objets déplacés (lampe, chaise) | 2 × 3 | 6 | oui |
| **Total** | 13 preuves | **53** | vues : 12 + 12 + 10 + 6 = **40** |

- **Sans rien faire** : 40 / 53 = **75,5 %** (> 60 % ✓, seuil 25 %).
- **Scénario qui réussit** (§5 test 4 ; *rectificatif R2* : dans cette première version, le couteau n'avait été sorti qu'en le **téléportant** devant la fenêtre — on ne pouvait pas le viser dans sa fente de 25 cm. Après le correctif R2, il a été **visé, saisi et lancé** par la fenêtre du salon pour de vrai, voir « Correctifs QA R2/R3 ») : corps + 3 morceaux dans la housse, housse fermée sortie par la **porte arrière** (24 évacués) ; lampe, chaise et couteau jetés par les fenêtres (12 évacués) ; **aucune** tache nettoyée. Vues : 5 taches = 10 → 10 / 53 = **18,9 %** → **SUCCÈS**. En nettoyant en plus 3 taches : 4 / 53 = 7,5 %.
- **Ce qui ne suffit pas** : laisser le corps (12 + 12 = 24 vus de plus) échoue toujours ; évacuer corps et morceaux mais laisser lampe et chaise et toutes les taches : 16 / 53 = 30,2 % → échec. Il faut donc traiter **la plupart** des preuves, comme le demande la fiche.
- Les preuves créées par le joueur (traces de sang en traînant le corps hors de la housse) **s'ajoutent** au total : bien ramener la housse jusqu'au corps.

#### 4.12 Enregistrer
**Fichier → Enregistrer tout (Ctrl+Maj+S)** : `L_Maison.umap`, le dossier `Maison/`, le type, `WBP_MenuPrincipal`.

### 5. Compilation et tests
- **Compilation C++** : aucune. **Blueprints** `BP_Preuve_Chaise`, `BP_Preuve_Lampe`, `WBP_MenuPrincipal` : compilés sans erreur.
- **Éditeur (avant PIE)** : chemin de la ronde balayé (capsule *Pawn*) → aucun obstacle ; chaque ouverture extérieure traversée par une petite sphère : profil **Pawn → touche le Bloqueur**, profil **PhysicsActor → passe**, rayon **Visibility → libre** (6 / 6).
- **PIE 1 — ronde complète, sans rien faire, joueur dans la cachette 1** (`BugItGo 400 1010 100 0 90 0` puis `Walk`, puis `Nettoyeur.Mission.FinChrono`, vitesse 1) :
  - `ListePreuves` → 13 preuves, **total 53,00**, corps **12 (surchargée)** ;
  - arrêts aux points 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 (4,0 s), **aucun `passage bloque`**, **jamais** `voit le joueur` ;
  - vues : `Lampe_Renversee` (2 s), puis corps, `Bras_Cuisine`, chaise, 4 taches (salon) ; `Bras_SdB`, `Tache_SdB` (arrêt 12) ; `Jambe_Chambre` (arrêt 16) → `fin du chemin (11 preuve(s) vue(s))` ;
  - **`ECHEC | Raison = RondeTerminee | Score final = 75.5 % | Vues = 11 | Restantes = 2`** (couteau, empreinte). Identique à la simulation.
  - **Durée : 80,8 s** (14:43:58,9 → 14:45:19,6). L'éditeur était en arrière-plan (≈ 3 images/s : chaque point et chaque arrêt « déborde » d'une image de 0,33 s) ; la simulation à pas fin donne 73 s. Dans les deux cas, **dans 60–90 s**.
- **PIE 2 — ouvertures, housse, réussite, cachette 2** :
  1. Objets lancés depuis l'intérieur à travers chaque ouverture (placés juste devant l'ouverture, vitesse de 400 cm/s vers dehors et 150 vers le haut, [notion](#notion-test-lancer-script)) : `Preuve evacuee dehors` pour **Lampe (F1), Chaise (F2), Couteau (F3)** ; `Outil jete dehors` pour **Serpillière (F4)** et **Chiffon (PE)**. *Rectificatif R2 : le couteau avait été **téléporté** devant F3, ce qui prouvait seulement que l'ouverture laisse passer l'objet ; il n'était **pas** ramassable à la main (QA, R2). Vrai test après correctif : « Correctifs QA R2/R3 ».*
  2. `Housse ouvrir` → `TestRanger` corps + 3 morceaux → `Housse fermer` (4 objets, facteur 0,60) → housse poussée à 450 cm/s vers la **porte arrière** → `Housse evacuee dehors : Housse, 4 preuve(s)`.
  3. Le joueur ne sort pas : téléporté devant chaque ouverture puis **projeté** vers dehors (`LaunchCharacter`, 900 cm/s) : porte d'entrée → arrêté à x = 45 (bloqueur à 10 + rayon 35) ; porte arrière → x = 1555 ; fenêtres : arrêté par l'allège / le plan de travail / la baignoire puis par le mur (le joueur, 192 cm de haut, ne passe pas une fenêtre de 100 cm), et le bloqueur en plus. Debout **sur** le plan de travail, poussé vers F2 : il reste à y = 44.
  4. Joueur dans la **cachette 2** (`BugItGo 1500 800 100 0 90 0`, `Walk`), `Ronde.Vitesse 2`, `FinChrono` : aucune vue du joueur ; 5 taches vues → **`SUCCES | Score final = 18.9 % | Vues = 5 | Restantes = 1 | Evacuees = 7 | Traitees = 7`**. Conforme au calcul (10 / 53). *(Les 7 évacuations comptent le couteau téléporté de l'étape 1 : voir le rectificatif ci-dessus.)*
- **PIE 3 — hors cachette** : joueur au centre de la chambre (700 ; 900), vitesse 1 → `voit le joueur` en arrivant au point 16, puis à l'arrêt `joueur vu depuis 0.67 s, arrestation` → **`ECHEC | Raison = Arrete`**.
  > À vitesse **×4** avec l'éditeur en arrière-plan, l'arrêt ne dure que 1 s (3 images) : le joueur n'a été vu qu'une image et **pas arrêté**. Les tests de cachette et d'arrestation se font à vitesse 1 (ou ×2 au plus), éditeur au premier plan.
- **PIE 4 — menu** : PIE sur `L_MenuPrincipal` → clic sur **Jouer** (diffusé sur le bouton, [notion](#notion-test-lancer-script)) → `LoadMap: /Game/Nettoyeur/Maps/L_Maison`, `Game class is 'BP_FirstPersonGameMode_C'`, `Mission demarree : DA_Mission_Maison … 480 s` ; `Nettoyeur.Mission.Echapper` → résultat ; clic **Retour au menu** → `LoadMap: /Game/Nettoyeur/Maps/L_MenuPrincipal`, `BP_GameModeMenu_C`.
- **PIE 5 — visuel** (captures en PIE) : couloir depuis l'entrée (tableau lisible, portes, porte d'entrée) ; salon (canapé, table, fenêtre avec ciel bleu après réglage des lumières).
- **Log** : depuis le début des tests (14:43), **aucun Warning ni Error** hors `LogPython` (mes propres erreurs de script pendant la construction, sans rapport avec le jeu).
- **Non testés ici** (gestes à la souris, pour la QA) : lancers réels visés par chaque fenêtre, housse réellement traînée jusqu'à la porte arrière, nettoyage, HUD et prompts à l'écran.

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers en attente : `Content/Nettoyeur/Maps/L_Maison.umap`, `Content/Nettoyeur/Maison/` (7 assets), `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_ObjetDeplace.uasset`, `Content/Nettoyeur/Mission/WBP_MenuPrincipal.uasset` ; tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** niveau `L_Maison` complet (6 pièces, 6 ouvertures extérieures, plafond, éclairage), spawn, 13 preuves, 6 zones Dehors, 6 murs invisibles, ronde de 20 points, 2 cachettes, menu → `L_Maison`.
- **Écarts à la fiche** : 4 fenêtres au lieu de 3 ; porte salon → cuisine et double accès au salon (chemin de la housse, boucle) ; *Duree Arret* = 4 s sur l'instance du policier (durée de ronde) ; `SdB_Colonne` ajoutée pour la cachette 2 ; une seule empreinte (pour garder le score « sans rien faire » loin au-dessus de 60 % : avec deux, 40 / 60 = 66,7 %).
- **Point pour l'orchestrateur — S'échapper avec une preuve masquée** : `Nettoyeur.Mission.Echapper` (PIE 4) a donné **12 vues, 86,8 %** : la ronde **simulée** (D024, D031 : « S'échapper → ronde simulée sans le joueur ») compte toute preuve Directe comme vue, **y compris le couteau caché** derrière le canapé, que la vraie ronde ne voit pas. Fuir avant la ronde est donc pénalisé par rapport à rester caché. Ce n'est pas un réglage du niveau (code de T007 / T010) : à trancher (accepter, ou faire jouer la vraie ronde sans le joueur).
- **Lien avec la remarque 4 du développeur** (dénominateur) : l'empreinte (7) et le couteau masqué (6) gonflent le total sans jamais pouvoir être vus ; le seuil de 25 % reste atteignable (§4.11).
- Geste du développeur : aucun montage ; seulement le contrôle visuel et la validation en jeu.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `LevelEditorSubsystem.new_level("/Game/Nettoyeur/Maps/L_Maison", is_partitioned_world=False)` | Fichier → Nouveau niveau → **Niveau vide** → Enregistrer sous |
| `world_settings.set_editor_property("default_game_mode", BP_FirstPersonGameMode_C)` | Paramètres du monde → GameMode Override |
| `EditorActorSubsystem.spawn_actor_from_class(StaticMeshActor)` + `set_static_mesh(Cube)` + `set_actor_scale3d` + `set_material(0, …)` | Placer des acteurs → Formes → Cube → glisser ; Détails → Transformation, Matériaux |
| `set_actor_label`, `set_folder_path("Maison/Murs")` | Organiseur → F2 ; clic droit → Créer un dossier, glisser |
| `set_collision_profile_name("Custom")`, `set_collision_enabled(QUERY_ONLY)`, `set_collision_object_type(WORLD_STATIC)`, `set_collision_response_to_all_channels(IGNORE)`, `set_collision_response_to_channel(PAWN, BLOCK)` | Détails → Collision → Collision Presets = Custom ; Collision Enabled ; Object Type ; en-tête Ignore ; ligne Pawn = Block |
| `set_actor_hidden_in_game(True)`, `cast_shadow = False` | Détails → Rendu → Actor Hidden In Game ; Lumière → Cast Shadow |
| `spawn_actor_from_class(DirectionalLight / SkyAtmosphere / SkyLight / ExponentialHeightFog / PointLight)` + `intensity_units`, `intensity`, `attenuation_radius`, `real_time_capture`, `atmosphere_sun_light` | Placer des acteurs → Lumières / Effets visuels ; Détails → Light |
| `spawn_actor_from_class(ZoneDehors)` + `BoxComponent.box_extent` | Placer des acteurs → Zone Dehors ; composant Boite → Box Extent |
| `spawn_actor_from_class(BP_…_C, position, rotation)` | glisser depuis le Navigateur de contenu ; Détails → Transformation |
| `corps.set_editor_property("etat_corps", …)`, `config.set_editor_property("mission", …)`, `EvidenceComponent.type_preuve` | Détails de l'acteur placé → Corps / Mission / ComposantPreuve |
| `AssetTools.create_asset(… MaterialInstanceConstant …)` + `MaterialEditingLibrary` | clic droit → Matériau → Instance de matériau ; Parent ; Color |
| `AssetTools.create_asset(… DataAssetFactory(EvidenceTypeDataAsset))` + `set_editor_property` | clic droit → Divers → Data Asset → EvidenceTypeDataAsset ; Détails |
| `EditorAssetLibrary.duplicate_asset(BP_Preuve_Couteau → Maison/BP_Preuve_Chaise)` + composants (`static_mesh`, `relative_scale3d`, `body_instance.mass_in_kg_override`) + `compile_blueprint` | clic droit → Dupliquer, déplacer ; Composants → StaticMesh → Détails ; Compiler, Enregistrer |
| `CheminRonde.set_editor_property("points", [PointRonde(...)])`, `policier.set_editor_property("chemin" / "duree_arret", …)` | Détails → Ronde → Points (+, Position, Arrêt) ; Policier \| Chemin → Chemin, Duree Arret |
| `get_default_object(WBP_MenuPrincipal_C).set_editor_property("niveau_mission", L_Maison)` | WBP_MenuPrincipal → Class Defaults → Niveau Mission |
| `capsule_trace_single_by_profile(…, 35, 90, "Pawn")` le long des segments | poser le chemin, lancer la ronde avec `Nettoyeur.Ronde.Debug 1` et chercher `passage bloque` dans le log |
| `sphere_trace_single_by_profile(…, "Pawn" / "PhysicsActor")`, `line_trace_single(Visibility)` à travers les ouvertures | en PIE : marcher contre l'ouverture ; lancer un objet par l'ouverture ; `Ronde.Debug 1` (rayons verts) |
| simulation de la ronde (script de pas de 0,2 s, cône, rayons) | PIE + `Nettoyeur.Ronde.Debug 1`, caché à l'endroit testé, lire le log |
| `ue_save_all` | Fichier → Enregistrer tout |
| `editor_request_begin_play()` / `editor_request_end_play()` ; `load_level(L_MenuPrincipal)` | bouton **Jouer** / **Échap** ; Fichier → Ouvrir le niveau |
| `execute_console_command(monde_PIE, "…")` | en PIE, touche **²** → commande → Entrée |
| `root.set_world_location(…, teleport)` + `set_physics_linear_velocity(…)` (PIE) | **lancer** l'objet à la main : le prendre (clic droit maintenu), viser la fenêtre, clic gauche |
| `pawn.launch_character(…)` (PIE) | marcher / sauter contre l'ouverture |
| `bouton_jouer.on_clicked.broadcast()` (PIE) | cliquer **Jouer** dans le menu, puis **Retour au menu** |

### 9. Pièges pour le fil pédagogique
- **Une porte se construit en trois morceaux** (gauche, droite, linteau), une fenêtre en quatre (+ allège) : un mur est une liste de pavés autour des trous, pas un « mur avec un trou ».
- **L'échelle d'un acteur dont la racine est le mesh remplace celle du Blueprint** : l'empreinte réglée à (0,3 ; 0,3 ; 1) est devenue un pavé d'un mètre de haut ([notion](gameplay-cpp.md#notion-echelle-heritee)).
- **Le policier regarde là où il marche** : pour qu'il regarde dans une pièce à un arrêt, le dernier segment doit entrer dans la pièce. Un arrêt 50 cm trop en arrière dans le couloir, et les montants de la porte lui cachent toute la pièce.
- **Une cachette se vérifie depuis tout le chemin, y compris à travers plusieurs portes** : le coin de la salle de bain était vu depuis la cuisine, en enfilade par deux portes. Une colonne de rangement a réglé le problème.
- **Lumière intérieure trop forte = ciel noir** : la caméra s'adapte à ce qu'elle voit le plus ([notion](#notion-lumiere-exposition)).
- **Un mur invisible bien réglé n'arrête que ce qu'on veut** : Pawn bloqué, physique et rayons libres. On le vérifie avec trois tests (joueur, objet, regard de la police).
- **Le temps de la ronde dépend des arrêts** : 10 arrêts × 4 s = 40 s sur 73 s. On règle la durée par les arrêts, pas par la vitesse.
- **Éditeur en arrière-plan = 3 images/s** : les durées mesurées sont un peu plus longues, et `Ronde.Vitesse 4` peut « rater » le joueur. Tester les cachettes à vitesse 1, éditeur au premier plan.
- **Calculer l'équilibrage avant de jouer** : la somme des gravités et la liste « vue / pas vue » donnent le score sans rien faire et le scénario minimal qui réussit.

<a id="notion-greybox"></a>
> **Notion nouvelle — Greybox (ou *blockout*)**
> Un niveau en **formes simples** (cubes gris, quelques couleurs pour distinguer les meubles) construit **avant** les vrais décors. Il sert à régler ce qui compte pour le jeu — tailles des pièces, largeur des portes, lignes de vue, cachettes, distances, durée d'une ronde — sans perdre de temps sur l'apparence. Tout y est facile à déplacer ; quand le jeu est bon, les artistes remplacent les cubes par les vrais modèles (ici, plus tard, le kit modulaire A003) **aux mêmes cotes**. Règle d'or : des cotes en nombres ronds, notées dans un plan, pour pouvoir tout reconstruire. (Ajoutée à `doc/notions.md`.)

<a id="notion-niveau-simple"></a>
> **Notion nouvelle — Niveau simple (sans World Partition)**
> Un niveau **World Partition** (modèle « Open World », comme `Lvl_FirstPerson`) découpe le monde en cellules chargées selon la position du joueur et enregistre **chaque acteur dans son propre fichier** ([One File Per Actor](#notion-ofpa), dossier `__ExternalActors__`). Un **niveau simple** (Fichier → Nouveau niveau → **Niveau vide**, ou *Basique*) charge tout d'un coup et enregistre **tout dans le `.umap`**. Pour une maison de 16 × 11 m, le découpage ne sert à rien : un seul fichier est plus simple à suivre dans Git (un seul binaire LFS qui change). Inconvénient : deux personnes ne peuvent pas modifier le niveau en même temps — ce n'est pas un problème sur un projet solo. (Ajoutée à `doc/notions.md`.)

<a id="notion-mur-invisible-pawn"></a>
> **Notion nouvelle — Mur invisible qui ne bloque que le joueur**
> Application de la [collision personnalisée](#notion-collision-custom) : un cube **caché en jeu** (*Actor Hidden In Game*) dont la collision est réglée pour ne répondre qu'à un seul canal. Chaque objet a un **type** (*Object Type* : Pawn pour le joueur et le policier, PhysicsBody pour un objet qui simule, WorldStatic pour le décor) et une **réponse** (Ignore / Overlap / Block) à chaque type et à chaque canal de rayon (Visibility, Camera). Deux objets se bloquent seulement si **les deux** répondent Block à l'autre. Ici : *Query Only* (pas de collision physique : un objet lancé, simulé par la physique, ne le « voit » pas), *Object Type* WorldStatic, tout en **Ignore** sauf **Pawn = Block**. Résultat : le joueur bute dessus (son déplacement teste le canal Pawn), le couteau lancé et la housse traînée passent, et les rayons de la police (Visibility) le traversent. (Ajoutée à `doc/notions.md`.)

<a id="notion-lumiere-exposition"></a>
> **Notion nouvelle — Intensité d'une Point Light (candelas) et exposition automatique**
> Une **Point Light** éclaire dans toutes les directions jusqu'à son *Attenuation Radius*. Son *Intensity* se lit dans l'unité choisie (*Intensity Units*) : en **candelas**, 60 cd suffit pour une pièce de 5 m. La caméra du jeu a une **exposition automatique** (comme l'œil ou un téléphone) : elle s'ajuste à la lumière moyenne de l'image. Si l'intérieur est très éclairé, elle « ferme » et tout ce qui est moins lumineux — le ciel vu par une fenêtre — paraît noir. Pour équilibrer intérieur et extérieur, on baisse les lampes plutôt que de monter le soleil. (Ajoutée à `doc/notions.md`.)

<a id="notion-test-lancer-script"></a>
> **Notion nouvelle — Tester un comportement physique en PIE sans manette (téléporter, donner une vitesse, diffuser un clic)**
> Pour vérifier qu'une ouverture laisse passer un objet, on peut, pendant le PIE, **placer** l'objet juste devant (téléportation) puis lui **donner une vitesse** (`SetPhysicsLinearVelocity`) : la suite est de la vraie physique, et c'est la vraie zone Dehors qui réagit. De même, `LaunchCharacter` pousse le joueur comme un saut, et le mouvement du personnage s'arrête vraiment sur le mur. Pour un bouton d'interface, on peut **diffuser** son événement *OnClicked* : le C++ abonné réagit comme à un clic. Ces raccourcis **ne remplacent pas** le test à la main (viser, lancer, cliquer) : ils prouvent que le niveau est bien réglé, la QA vérifie que c'est jouable. Ils ne **modifient** aucune propriété d'éditeur (règle QA). (Ajoutée à `doc/notions.md`.)

---


## T010 — Ronde de police : matériaux, `BP_Policier`, chemin, policier et mur-cachette dans le niveau (éditeur) — 2026-12-11

**Objectif :** donner au code de T010 son contenu : un policier bleu dont on voit la direction du regard, un chemin de ronde autour de la plate-forme, et un mur qui cache une preuve (le bras) et sert de cachette au joueur.
**Étape du GDD :** §9 (inspection) ; décisions D031, D032.
**Branche :** `tache/T010-ronde-police` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `327e3e1`, éditeur ouvert.

> Comme pour T009, tout a été fait dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`). Chaque action est retraduite en clics ci-dessous, dans l'ordre P1 à P5 de la fiche (qui fait foi). Le §8 donne la correspondance « appel MCP → geste manuel ». Aucun graphe, aucun Concepteur : **rien à monter par le développeur**. Seul un contrôle visuel reste à faire (le viewport ne se capture pas quand l'éditeur est en arrière-plan, voir §5).
>
> **Les positions de la fiche ont été contrôlées avant d'être gardées** (consigne de l'orchestrateur) : trois écarts, justifiés en 4.3 et résumés en §7.

### 1. Fichiers créés / modifiés
**Créés**
- `Content/Nettoyeur/Police/` (dossier nouveau) :
  - `MI_Policier_Bleu.uasset` — instance de `BasicShapeMaterial`, bleu (corps, tête) ;
  - `MI_Policier_BleuFonce.uasset` — instance de `BasicShapeMaterial`, bleu nuit (casquette) ;
  - `BP_Policier.uasset` — Blueprint enfant de la classe C++ `Policier`.
- Trois acteurs posés dans `Lvl_FirstPerson` ([One File Per Actor](#notion-ofpa)), dans `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` :
  - `D/45/BFTKIJZIYU9APD6TULUMHS.uasset` — `Chemin_Ronde1` ;
  - `7/36/H3NOCFZGEJ216X3OT371XV.uasset` — `Policier_1` ;
  - `C/X7/PP5OWI6Q6YSZJGD66ZEEYQ.uasset` — `Mur_Cachette`.

**Non modifiés** : `DA_Mission_Maison` (chrono 480 s, seuil 25 %), `WBP_HudMission`, le `.umap`, tous les acteurs existants (rien déplacé).

Les six `.uasset` passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T010).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`, aucun PIE, `git status` propre.
- Les classes C++ `Policier` et `CheminRonde` existent (C++ compilé pris en compte).
- Inventaire : aucun dossier `Content/Nettoyeur/Police/`, aucun policier ni chemin dans le niveau. On crée.
- **Relevé complet des obstacles** autour de la plate-forme (liste des acteurs et de leur boîte englobante, voir §8). Deux obstacles **absents des repères de la fiche** :
  - `BP_ObjetPull_Test` (T001) : un cube de **1 m** en (−20 ; 270), x −70 → 30, y 220 → 320, z 210 → 310 ;
  - `BP_ObjetGrab_Test1` et `BP_ObjetGrab_SansLancer` : cubes de 40 cm en x 200 → 240, y −150 → −110 et y 150 → 190.

#### 4.1 Matériaux bleus (P1)
1. **Navigateur de contenu** → `Content/Nettoyeur/` → clic droit dans le vide → **Nouveau dossier** → `Police`.
2. Dans `Police/` : clic droit → **Matériau (Material)** → **Instance de matériau (Material Instance)** → nommer `MI_Policier_Bleu` → double-clic.
3. **Détails** → *Général* → *Parent* = `BasicShapeMaterial` (`/Engine/BasicShapes/` ; dans le sélecteur, roue dentée → cocher **Afficher le contenu du moteur** s'il n'apparaît pas) → *Parameter Values* → *Vector Parameter Values* → cocher **Color** → **R 0,05 ; G 0,15 ; B 0,6 ; A 1** → **Enregistrer** (Ctrl+S).
4. Même chose : `MI_Policier_BleuFonce`, *Color* = **R 0,02 ; G 0,04 ; B 0,15**. **Enregistrer**.

Voir [instance de matériau](rendu.md#notion-material-instance).

#### 4.2 `BP_Policier` (P2)
1. `Content/Nettoyeur/Police/` → clic droit → **Classe Blueprint** → **Toutes les classes (All Classes)** → taper `Policier` → **Policier** → **Sélectionner** → nommer `BP_Policier` → double-clic.
2. Panneau **Composants** : constaté `Capsule` (racine, rayon 35, demi-hauteur 90), `MeshCorps` (cylindre, échelle 0,6 ; 0,6 ; 1,45, à z −17,5), `PivotRegard` (z +70 = 160 cm du sol) → `MeshTete` (sphère, échelle 0,3) et `MeshCasquette` (cube, échelle 0,4 ; 0,32 ; 0,08, à x +8, z +13). Tous hérités du C++ ; rien déplacé.
3. Cliquer **MeshCorps** → **Détails** → *Matériaux* → *Élément 0* = `MI_Policier_Bleu`. Même chose pour **MeshTete**. **MeshCasquette** → `MI_Policier_BleuFonce`.
4. Viewport du Blueprint : la casquette dépasse de 8 cm vers la **flèche X** (rouge) : c'est l'avant, la direction du regard.
   > Écart de lecture avec la fiche (P2.4) : la tête n'est **pas** penchée dans le viewport du Blueprint. L'inclinaison de 15° (*Inclinaison Regard*) est appliquée par le C++ **au lancement du jeu** (`BeginPlay` → `OrienterRegard`) ; dans l'éditeur, *PivotRegard* a une rotation (0 ; 0 ; 0). Rien à corriger.
5. **Class Defaults** : valeurs du C++ vérifiées, **non modifiées** — *Vitesse Marche* 150, *Duree Arret* 3, *Angle Balayage* 60, *Hauteur Marche* 20, *Demi Angle Vision* 45, *Portee Vision* 1500, *Inclinaison Regard* 15, *Temps Avant Arrestation* 0,5.
6. **Compiler** (aucun message) → **Enregistrer**.

#### 4.3 Chemin et policier dans `Lvl_FirstPerson` (P3)

**Contrôle des positions de la fiche avant de les garder.** Trois vérifications, faites par traces dans le niveau (§8), chacune refaisable à la main :
1. **Le sol sous chaque point et le long de chaque segment** (trace verticale tous les 1/20 du segment) : tous les points sont sur la plate-forme ou l'arène, pas dans le vide.
2. **Rien ne bloque la capsule** (capsule de 35 × 90 cm soulevée de 20 cm, glissée d'un échantillon au suivant avec le profil *Pawn*, comme le fait `Avancer` en C++).
3. **Ce que le policier voit** : la ronde a été **simulée pas à pas** (toutes les 0,2 s, 150 cm/s, balayage ±60° aux arrêts, regard penché de 15°, cône de 45°, portée 15 m) avec, à chaque pas, les mêmes deux rayons que le C++ vers chaque preuve ([notion](#notion-simulation-ronde)).

Résultat sur le chemin **de la fiche** :
- segment 4 → 5 (de (−280 ; 250) à (150 ; 220)) : **traverse `BP_ObjetPull_Test`** (cube de 1 m). Il ne peut pas passer entre ce cube et la housse (55 cm d'écart pour une capsule de 70 cm), ni entre le cube et le mur (30 cm). Le policier serait resté bloqué 8 s puis aurait renoncé au point 5 ;
- au départ (1400 ; 0) et en marchant vers le pied de la rampe, **`Tete_Corps` est vue** : elle est dans l'arène, à découvert, à 41° de l'axe du regard (cône : 45°). La fiche l'attend non vue ;
- le joueur caché derrière le mur à x ≥ −50 (bout du mur côté +X) **est visible depuis l'arène** : le rayon passe à côté du mur de 3 m.

**Écarts retenus** (corrections minimales) :

| | Fiche | Retenu | Pourquoi |
|---|---|---|---|
| Départ de `Policier_1` | (1400 ; 0 ; 92) | **(1000 ; 0 ; 92)** | à 10 m du pied de rampe, la tête est encore à 48° de l'axe du regard (hors cône) ; tout le reste de la ronde la voit derrière le bord de la plate-forme |
| Point 4 → point 5 | (−280 ; 250) → (150 ; 220) | (−280 ; 250) → **(−230 ; 30)** → **(100 ; 30)** | contourne la housse et le cube Pull par le bas (y = 30) |
| Points | 6, arrêts 1, 3, 4, 5 | **7**, arrêts **1, 3, 4, 5, 6** | le point ajouté (−230 ; 30) est un arrêt : sans lui, la ronde ne durait que ≈ 28 s (cible 30–60 s) |
| `Mur_Cachette` | (−100 ; 360 ; 300), échelle (3 ; 0,2 ; 2) | **(−50 ; 360 ; 300)**, échelle **(4 ; 0,2 ; 2)** | mur de 4 m (x −250 → 150) au lieu de 3 m : la cachette entière est hors de vue (voir 4.4) |

Gestes :
1. **Placer des acteurs (Place Actors)** (bouton **+** de la barre d'outils, ou **Fenêtre → Placer des acteurs**) → chercher « Chemin Ronde » → glisser dans le viewport.
2. **Détails** → *Transformation* → *Emplacement* = **(0 ; 0 ; 210)**, *Rotation* (0 ; 0 ; 0), *Échelle* 1 → **Organiseur (Outliner)** → **F2** → `Chemin_Ronde1`.
3. **Détails** → *Ronde* → *Points* → **+** sept fois, puis déplier chaque élément et remplir (positions **relatives** au chemin, Z sans importance) :

| Index | Position (X ; Y ; Z) relative | Monde (x ; y), sol | Arrêt | Rôle |
|---|---|---|---|---|
| 0 | (950 ; 0 ; −210) | (950 ; 0), arène z 0 | ☐ | pied de la rampe |
| 1 | (430 ; −120 ; −10) | (430 ; −120), z 200 | **☑** | haut de la rampe : tache 2, couteau, corps cloué |
| 2 | (330 ; −280 ; −10) | (330 ; −280), z 200 | ☐ | contourne le socle du bouton (80 cm de marge) |
| 3 | (−150 ; −280 ; 0) | (−150 ; −280), z 210 | **☑** | côté gauche : corps cloué |
| 4 | (−280 ; 250 ; −10) | (−280 ; 250), z 200 | **☑** | côté droit, devant le bout du mur |
| 5 | **(−230 ; 30 ; 0)** | (−230 ; 30), z 210 | **☑** | *ajouté* : retour par le bas de la housse |
| 6 | **(100 ; 30 ; 0)** | (100 ; 30), z 210 | **☑** | fin : tache 1, corps décapité (ancien point 5) |

   Les losanges des points apparaissent dans le viewport quand `Chemin_Ronde1` est sélectionné ([MakeEditWidget](gameplay-cpp.md#notion-make-edit-widget)) ; on peut les déplacer à la souris (W).
4. Navigateur → glisser `BP_Policier` dans le viewport → *Emplacement* = **(1000 ; 0 ; 92)**, *Rotation* Z = **180** (face à la rampe) → Organiseur → **F2** → `Policier_1`.
5. **Détails** → *Policier | Chemin* → *Chemin* = `Chemin_Ronde1` (liste déroulante, ou pipette puis clic sur l'icône du chemin dans le viewport).

Distances entre le centre du policier et l’obstacle le plus proche (il faut plus de 35 cm, rayon de la capsule) : socle du bouton 80 cm (segment 2 → 3 à y = −280, socle y −200 → −160) ; tableau 99 cm (segment 1 → 2) ; housse ≥ 95 cm (segment 3 → 4) et 65 cm (segment 5 → 6 à y = 30, housse y 95 → 165) ; corps cloué ≥ 110 cm ; `BP_ObjetGrab_*` ≥ 1 m. Aucun blocage détecté par la capsule glissée.

#### 4.4 Mur-cachette (P4)
1. **Placer des acteurs** → *Formes de base (Shapes)* → **Cube** → glisser dans le viewport → Organiseur → **F2** → `Mur_Cachette`.
2. **Détails** → *Emplacement* = **(−50 ; 360 ; 300)** ; *Rotation* 0 ; *Échelle* = **(4 ; 0,2 ; 2)** → mur de 400 × 20 × 200 cm, de x −250 à 150, y 350 → 370, posé sur les blocs (z 200 → 400). Matériau `BasicShapeMaterial` (défaut). *Collision Presets* = **BlockAll** (défaut du cube : bloque le canal Visibility et le policier).
3. Il cache `Bras_Corps` (−100 ; 420 ; 205,5), **non déplacé**.
4. **Cachette du joueur** (vérifiée par rayons depuis tous les points du chemin tous les 20 cm, **sans** tenir compte du cône, donc avec marge) : zone **x −250 → −50, y 400 → 470** (derrière la moitié gauche du mur). Point conseillé : **(−150 ; 440)**. À x ≥ 0 et y ≥ 440, on redevient visible depuis l'arène en début de ronde.
5. **Fichier → Enregistrer tout (Ctrl+Maj+S)**.

#### 4.5 Contrôle des lignes de vue (simulation dans l'éditeur, avant PIE)
Simulation de la ronde retenue (voir [notion](#notion-simulation-ronde)) : durée ≈ **31 s** ; vues : `Corps_Decapite`, `BP_TacheSang_1`, `BP_TacheSang_2`, `Couteau_Test`, `Corps_Cloue` (et la housse, vide, qui n'est pas une preuve) ; **non vues** : `Tete_Corps` (dans le cône à la fin, mais derrière le bord de la plate-forme), `Bras_Corps` (**82 rayons dans le cône, 82 bloqués** par le mur, 0 libre). Le PIE (§5) a donné exactement la même liste.

### 5. Compilation et tests
- **Compilation C++** : aucune (faite par gameplay-cpp, commit `327e3e1`).
- **Compilation du Blueprint** `BP_Policier` : sans erreur ni avertissement.
- **Capture du viewport : échec**, comme en T009 (éditeur en arrière-plan, ≈ 3 images/s : le viewport ne se dessine pas). Contrôle visuel laissé au développeur (§7).
- **PIE, une session**, vitesse 1 (`editor_request_begin_play`, commandes envoyées au monde PIE, lecture de `Saved/Logs/Nettoyeur.log`) :
  1. `Nettoyeur.ListePreuves` → **8 preuves, total 45,00**.
  2. `Nettoyeur.Ronde.Etat` → `phase = Nettoyage | 1 policier(s)` ; `Policier_1 | Etat = Cache | Point 1/7 | Position = (1000 ; 0 ; 92)`.
  3. `Nettoyeur.Ronde.Debug 1` → `debug de la vision affiche`.
  4. Joueur téléporté dans la cachette : `BugItGo -150 440 300 0 -90 0` ([notion](#notion-bugitgo)).
  5. `Nettoyeur.Mission.FinChrono` → `Fin du chrono : la police arrive.`, `debut de la ronde (7 point(s), chemin Chemin_Ronde1)`, `1 policier(s) en route`.
  6. Vu en **marchant vers la rampe** (dans les 3 premières secondes) : `Corps_Decapite`, `BP_TacheSang_1`, `Corps_Cloue`, `Couteau_Test`, `BP_TacheSang_2`. `Ronde.Etat` à 3 s : `Etat = Marche | Point 2/7 (arret)`, **5 preuves vues, 66,7 %**.
  7. Arrêts aux points 1, 3, 4, 5, 6 (`arret au point N (3.0 s)`), **aucun `passage bloque`**, **jamais** `voit le joueur`.
  8. `fin du chemin (5 preuve(s) vue(s))` → `Tous les policiers ont fini leur chemin.` → **`ECHEC | Raison = RondeTerminee | Score final = 66.7 % | Vues = 5 | Restantes = 3 | Emportees = 0 | Evacuees = 0 | Traitees = 0`**. **Conforme à Q4.**
  9. **Durée de la ronde à vitesse 1 : 33,7 s** (02:12:22,9 → 02:12:56,6). Dans la cible 30–60 s.
  10. Policier à la fin : (100 ; 30 ; 300) = sol 210 + 90, état `Fini`.
  11. Log : aucun Warning ni Error du jeu pendant la session.
- **Non testés ici** (gestes de la QA) : arrestation (Q6), traversée rapide (Q7), S'échapper (Q8–Q9), niveau sans policier (Q10), caisse sur le chemin (Q11), HUD « La police inspecte… » à l'écran, aspect visuel du policier et du balayage.

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers en attente : 3 assets (`Content/Nettoyeur/Police/`) et 3 fichiers d'acteurs (§1), tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** P1 à P5 ; résultat Q4 obtenu en PIE (5 vues, 66,7 %, `RondeTerminee`), ronde de 33,7 s.
- **Écarts à la fiche** (4.3) : départ (1000 ; 0) au lieu de (1400 ; 0) ; 7 points au lieu de 6 (point (−230 ; 30) ajouté, arrêt), dernier point (100 ; 30) au lieu de (150 ; 220) ; mur de 4 m centré en x −50 au lieu de 3 m en x −100 ; tête du Blueprint non penchée dans l'éditeur (normal).
- **Conséquences pour la procédure QA** (fiche mise à jour) : Q1 `Point 1/7`, Q2 le policier apparaît en (1000 ; 0) et s'arrête aux points 1, 3, 4, 5, **6** ; cachette **x −250 → −50, y 400 → 470** (`BugItGo -150 440 300 0 -90 0`).
- **Geste du développeur** : regarder le policier en jeu (bleu, casquette bleu nuit vers l'avant, tête qui balaie aux arrêts) et le mur (aucun geste de montage).
- **Point pour l'orchestrateur** : la marge de la tête au départ est faible (48° contre 45°). Si le départ est reculé, ou si *Demi Angle Vision* est augmenté, `Tete_Corps` sera vue (6 vues, 75,6 %). C'est voulu par la fiche qu'elle ne le soit pas ; une vraie maison (T011) réglera la question avec des murs.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `EditorAssetLibrary.make_directory("/Game/Nettoyeur/Police")` | Navigateur → clic droit → Nouveau dossier |
| `AssetTools.create_asset(nom, dossier, MaterialInstanceConstant, MaterialInstanceConstantFactoryNew)` + `MaterialEditingLibrary.set_material_instance_parent` + `set_material_instance_vector_parameter_value("Color", …)` | Clic droit → Matériau → Instance de matériau ; Détails → Parent ; Vector Parameter Values → Color |
| `AssetTools.create_asset("BP_Policier", …, Blueprint, BlueprintFactory(parent_class=Policier))` | Clic droit → Classe Blueprint → Toutes les classes → `Policier` |
| `SubobjectDataSubsystem.k2_gather_subobject_data_for_blueprint` + `composant.set_material(0, MI)` | Panneau Composants → cliquer le composant → Matériaux → Élément 0 |
| lecture `get_default_object(...).get_editor_property("vitesse_marche" …)` | Class Defaults → lire les valeurs |
| `BlueprintEditorLibrary.compile_blueprint` + `save_loaded_asset` | **Compiler** puis **Enregistrer** |
| `get_all_level_actors()` + `get_actor_bounds()` | Cliquer chaque objet du décor et lire *Emplacement* / *Échelle* dans Détails (ou la boîte en mode **Afficher → Limites**) |
| `SystemLibrary.line_trace_single(monde, (x, y, 1500), (x, y, −500))` | glisser un objet au point et appuyer sur **End** (le poser au sol) pour lire la hauteur |
| `SystemLibrary.capsule_trace_single_by_profile(…, 35, 90, "Pawn")` | poser temporairement un `BP_Policier` sur le trajet, regarder s'il touche un objet (ou lancer la ronde avec `Ronde.Debug 1` et chercher `passage bloque` dans le log) |
| simulation de la ronde (rayons `line_trace_single` canal Visibility, cône calculé) | PIE + `Nettoyeur.Ronde.Debug 1` : regarder les rayons verts / rouges vers chaque preuve, puis `Nettoyeur.Ronde.Etat` |
| `EditorActorSubsystem.spawn_actor_from_class(CheminRonde)` / `spawn_actor_from_object(BP_Policier / Cube)` + `set_actor_label` | Placer des acteurs → glisser ; Organiseur → F2 |
| `chemin.set_editor_property("points", [PointRonde(position, arret)…])` | Détails → Ronde → Points → **+** → Position, case Arrêt |
| `policier.set_editor_property("chemin", Chemin_Ronde1)` | Détails → Policier \| Chemin → Chemin (liste ou pipette) |
| `set_actor_location`, `set_actor_scale3d` | Détails → Transformation |
| `EditorLoadingAndSavingUtils.save_dirty_packages(True, True)` | Fichier → Enregistrer tout |
| `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()` | bouton **Jouer** / **Échap** |
| `SystemLibrary.execute_console_command(monde_PIE, "…")` | en PIE, touche **`** (²) → taper la commande → Entrée |
| `execute_console_command(monde_PIE, "BugItGo -150 440 300 0 -90 0")` | idem : console → `BugItGo …` (ou marcher jusque derrière le mur) |

### 9. Pièges pour le fil pédagogique
- **Une position calculée sur le papier ne suffit pas** : la fiche ignorait le cube Pull de 1 m posé en T001. Avant de tracer un chemin, on **liste tout ce qui est posé** dans la zone (Organiseur, ou cliquer chaque objet), pas seulement les objets de la tâche précédente.
- **Le cône de vision est large** : 45° de chaque côté + 15° vers le bas. Une preuve « sur le côté » est souvent dedans. Une preuve en contrebas n'est cachée que si **un objet** (ici le bord de la plate-forme) coupe le rayon. Sans obstacle, seule la portée (15 m) et l'angle la protègent.
- **Une cachette se vérifie depuis tout le chemin, pas depuis un point** : le mur de 3 m cachait le joueur des points d'arrêt, mais pas de l'arène où le policier arrive. Il faut penser au chemin complet, y compris le départ.
- **Un point ajouté change la durée** : chaque arrêt ajoute `DureeArret` (3 s). Pour régler la durée d'une ronde, on joue sur les arrêts plutôt que sur la vitesse (réglée pour tous les policiers).
- **La tête n'est pas penchée dans l'éditeur** : ce que fait le C++ au `BeginPlay` (orientation du regard, masquage) ne se voit qu'en jeu ; le viewport du Blueprint montre l'état « construit ».
- **Policier caché ≠ policier absent** : avant la ronde, il est invisible et sans collision, mais il **existe** (`Ronde.Etat` le liste). Ne pas le supprimer pour « nettoyer » le niveau : la ronde redeviendrait simulée (T007).
- **Tester la ronde en restant caché** : sinon le test finit en arrestation après 0,6 s. `BugItGo` évite de marcher jusqu'à la cachette.

<a id="notion-simulation-ronde"></a>
> **Notion nouvelle — Vérifier des lignes de vue avant de jouer (simuler un regard)**
> Une **ligne de vue** existe entre deux points si un rayon ([Line Trace](gameplay-cpp.md#notion-line-trace-sweep)) tiré de l'un à l'autre sur le canal *Visibility* ([canaux](gameplay-cpp.md#notion-canaux-collision)) ne touche rien d'autre que la cible. Pour savoir **à l'avance** ce qu'un garde verra, on refait son trajet en pensée : on découpe le chemin en petits pas (ici 30 cm, soit 0,2 s à 150 cm/s), on calcule à chaque pas la position des yeux (sol + 160 cm), la direction du regard (direction de marche, penchée de 15°, plus le balayage aux arrêts), puis pour chaque cible : est-elle dans le cône (produit scalaire, [notion](gameplay-cpp.md#notion-produit-scalaire)) et à portée ? si oui, le rayon est-il libre ? À la main, on obtient la même chose en jouant avec le **debug** (`Nettoyeur.Ronde.Debug 1` : rayons verts = libres, rouges = bloqués) et en regardant le log. La simulation a l'avantage de tester **sans attendre** la ronde et de compter les rayons (ici 82 rayons vers le bras, tous bloqués). (Ajoutée à `doc/notions.md`.)

<a id="notion-bugitgo"></a>
> **Notion nouvelle — `BugItGo x y z pitch yaw roll` : se téléporter en PIE**
> Commande console du moteur (hors Shipping) qui place le personnage du joueur à la position (x ; y ; z) en cm, regard (pitch ; yaw ; roll) en degrés. Utile pour refaire un test au même endroit sans marcher. Son pendant `BugIt` écrit dans le log la commande `BugItGo` de la position actuelle (pour la noter et la rejouer). Le z est celui du **centre** de la capsule du joueur : sol + ≈ 96 cm ; un z un peu trop haut fait tomber le joueur, trop bas le coince dans le sol. (Ajoutée à `doc/notions.md`.)

---

## T009 — Corps et housse : Data Assets, Blueprints, matériaux de couleur, niveau (éditeur) — 2026-12-10

**Objectif :** donner au code de T009 son contenu : les types de preuve du corps et des parties, les quatre états du corps, le pied-de-biche, les Blueprints du corps, des parties et de la housse, puis poser dans `Lvl_FirstPerson` un corps décapité, sa tête, un bras, un corps cloué, la housse et le pied-de-biche.
**Étape du GDD :** §5.3, §5.4, §6, §8 ; décisions D024, D027, D029, D030.
**Branche :** `tache/T009-corps-housse` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `7112d68`, éditeur ouvert.

> Les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`). Chacune est retraduite en clics ci-dessous, dans l'ordre de la procédure C1 à C8 de la fiche, qui fait foi. Le §8 donne la correspondance « appel MCP → geste manuel ». **Tout a pu être fait proprement par script** : aucun graphe, aucun Concepteur. Il reste au développeur un seul contrôle **visuel** (fiche, G1) : la capture du viewport n'a pas fonctionné (éditeur en arrière-plan, voir §5).

### 1. Fichiers créés / modifiés
**Créés**
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Corps.uasset` — famille Corps, gravité 10, Directe, non évacuable seul.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_PartieCorps.uasset` — famille Corps, gravité 4, Directe, non évacuable seul.
- `Content/Nettoyeur/Corps/` (dossier nouveau) :
  - `DA_EtatCorps_Poignarde`, `DA_EtatCorps_Decapite`, `DA_EtatCorps_Demembre`, `DA_EtatCorps_Cloue` — les quatre états ;
  - `BP_Corps` — enfant de la classe C++ `Corps` ;
  - `BP_PartieCorps_Tete`, `BP_PartieCorps_Bras`, `BP_PartieCorps_Jambe` — enfants de `PartieCorps` (la tête créée, les deux autres **dupliquées** de la tête) ;
  - `BP_Housse` — enfant de `Housse` ;
  - `MI_Corps_Peau`, `MI_Corps_Vetements`, `MI_Corps_Metal`, `MI_Housse_Noir`, `MI_Housse_Fermeture` — instances de `BasicShapeMaterial` (couleurs facultatives de C3.7 et C6.4).
- `Content/Nettoyeur/Outils/DA_Outil_PiedDeBiche.uasset` et `BP_Outil_PiedDeBiche.uasset` (copie de `BP_Outil_Chiffon`).
- Six acteurs posés dans `Lvl_FirstPerson` ([One File Per Actor](#notion-ofpa)), dans `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` :
  - `0/V7/B71TH0QKRY55SDPSW9LN0K.uasset` — `Corps_Decapite` ;
  - `6/PH/EMZPCH275ETBNHD4UBVX54.uasset` — `Corps_Cloue` ;
  - `2/NN/73F2XD99EUKAMCZQ6Y00NR.uasset` — `Tete_Corps` ;
  - `D/YP/ZIGNXD6XRCCPKR32M8GKFW.uasset` — `Bras_Corps` ;
  - `9/L3/I9QTG2Z6KKDS2BEPTNJ1M7.uasset` — `Housse` ;
  - `5/KO/64DP236YKBTA23BMEUDGS4.uasset` — `PiedDeBiche`.

**Supprimé du niveau (pas du Content Browser)** : l'acteur `PartieCorps_Test` (T008), fichier `E/O0/OG4HQ1TLVYGUBMG60BHRP5.uasset`. Les assets `DA_TypePreuve_PartieCorps_Test` et `BP_Preuve_PartieCorps_Test` restent.

**Non modifié** : `WBP_Interaction` (la ligne Décrocher y est déjà, héritée du C++ : voir 4.7) ; le `.umap` (One File Per Actor).

Tous les `.uasset` passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T009).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`, aucun PIE en cours, `git status` propre.
- Les classes C++ `Corps`, `PartieCorps`, `Housse`, `EtatCorpsDataAsset`, `ComposantDepot` existent (C++ compilé pris en compte) ; l'énumération des interactions contient bien **Decrocher**.
- Inventaire : aucun dossier `Content/Nettoyeur/Corps/`, aucun type « Corps » ni « Partie de corps » (seulement le type de test de T008), aucun pied-de-biche. On crée.

#### 4.1 Types de preuve (C1)
1. **Navigateur de contenu** → `Content/Nettoyeur/Preuves/Types/` → clic droit dans le vide → **Divers (Miscellaneous)** → **Data Asset** → classe **EvidenceTypeDataAsset** → **Sélectionner** → nommer `DA_TypePreuve_Corps`. Même chose pour `DA_TypePreuve_PartieCorps`.
2. Double-clic sur chacun → **Détails** :

| Champ | `DA_TypePreuve_Corps` | `DA_TypePreuve_PartieCorps` |
|---|---|---|
| Famille | **Corps** | **Corps** |
| Nom Affiche | `Corps` | `Partie de corps` |
| Description | `Un corps sans vie.` | `Un morceau de corps.` |
| Gravite Par Defaut | **10** | **4** |
| Visibilite | Directe | Directe |
| Classe A Apparaitre | (vide) | (vide) |
| Outils Compatibles | (vide) | (vide) |
| Evacuation → Evacuable Seul | **décoché** | **décoché** |

3. **Enregistrer** (Ctrl+S) chacun.

#### 4.2 États du corps (C2)
1. **Navigateur de contenu** → `Content/Nettoyeur/` → clic droit → **Nouveau dossier** → `Corps`.
2. Dans `Corps/` : clic droit → **Divers** → **Data Asset** → classe **EtatCorpsDataAsset** → quatre fois, avec les noms du tableau.
3. Détails de chacun ([Data Asset](gameplay-cpp.md#notion-data-asset)) :

| Champ (*Etat du corps*) | `_Poignarde` | `_Decapite` | `_Demembre` | `_Cloue` |
|---|---|---|---|---|
| Nom Affiche | `Poignardé` | `Décapité` | `Démembré` | `Cloué` |
| Description | `Plusieurs coups de couteau.` | `La tête a été tranchée.` | `Bras et jambes tranchés.` | `Cloué au sol par les mains.` |
| Cloue | ☐ | ☐ | ☐ | **☑** |
| Gravite Supplementaire | 0 | 0 | **2** | 0 |
| Apparence → Tete Visible | ☑ | **☐** | ☑ | ☑ |
| Apparence → Bras Visibles | ☑ | ☑ | **☐** | ☑ |
| Apparence → Jambes Visibles | ☑ | ☑ | **☐** | ☑ |

4. **Enregistrer** chacun.

#### 4.3 Couleurs du proxy (C3.7 et C6.4, facultatif mais fait)
Pour que les quatre états se lisent à l'œil (critère de la fiche), j'ai créé cinq **instances de matériau** ([notion](rendu.md#notion-material-instance)) du matériau gris des formes de base du moteur :
1. `Content/Nettoyeur/Corps/` → clic droit → **Matériau (Material)** → **Instance de matériau (Material Instance)** → nommer (tableau).
2. Double-clic → **Détails** → *Parent* = `BasicShapeMaterial` (`/Engine/BasicShapes/`, cocher **Afficher le contenu du moteur** dans les réglages du sélecteur s'il n'apparaît pas) → *Parameter Values* → *Vector Parameter Values* → cocher **Color** → valeur :

| Instance | Color (R ; G ; B) | Pour |
|---|---|---|
| `MI_Corps_Peau` | 0,8 ; 0,6 ; 0,5 | tête, bras du corps ; les trois parties |
| `MI_Corps_Vetements` | 0,15 ; 0,2 ; 0,35 | tronc, jambes du corps |
| `MI_Corps_Metal` | 0,3 ; 0,3 ; 0,3 | clous ; pied-de-biche |
| `MI_Housse_Noir` | 0,02 ; 0,02 ; 0,02 | housse |
| `MI_Housse_Fermeture` | 0,6 ; 0,6 ; 0,6 | bande de fermeture |

3. **Enregistrer** chacune.

> Écart minime : le pied-de-biche (dossier `Outils/`) utilise `MI_Corps_Metal` (dossier `Corps/`) au lieu d'une sixième instance du même gris. Sans conséquence ; à renommer `MI_Metal` plus tard si la piste rendu le souhaite.

#### 4.4 `BP_Corps` (C3)
1. `Content/Nettoyeur/Corps/` → clic droit → **Classe Blueprint** → **Toutes les classes (All Classes)** → taper `Corps` → **Corps** → **Sélectionner** → `BP_Corps` → double-clic.
2. Panneau **Composants** : constaté `CorpsPhysique` (racine), `Tronc`, `Tete`, `BrasGauche`, `BrasDroit`, `JambeGauche`, `JambeDroite`, `ClouGauche`, `ClouDroit`, `ProfilInteractions`, `ComposantPreuve`, `Saignement`, tous hérités du C++. Rien déplacé.
3. Cliquer **ComposantPreuve** → **Détails** → *Preuve* → *Type Preuve* = `DA_TypePreuve_Corps`.
4. Cliquer **Saignement** → *Saignement* → *Type Preuve Sang* = `DA_TypePreuve_Sang`. Laissés : *Distance Entre Taches* 150, *Max Taches Creees* 20, *Intervalle Verification* 0,1, *Deplacement Minimal* 1, *Hauteur Recherche Sol* 300.
5. Cliquer **Tete**, puis **BrasGauche**, puis **BrasDroit** → *Matériaux* → *Élément 0* = `MI_Corps_Peau`. **Tronc**, **JambeGauche**, **JambeDroite** → `MI_Corps_Vetements`. **ClouGauche**, **ClouDroit** → `MI_Corps_Metal`.
6. Bouton **Class Defaults** → *Corps* → *Masse Kg* = **70** (déjà la valeur) ; *Etat Corps* : **laissé vide** ; *Corps | Decrocher* → *Outil Decrocher* = `DA_Outil_PiedDeBiche` (créé en 4.6 : je l'ai fait avant) ; *Progression Par Appui* = **0,34**.
7. **ProfilInteractions** → *Allowed Interactions* = **[Pull, Decrocher]** (vérifié, non modifié).
8. **Compiler** (aucun message) → **Enregistrer**.

#### 4.5 Parties du corps (C4)
1. `Content/Nettoyeur/Corps/` → clic droit → **Classe Blueprint** → **Toutes les classes** → `PartieCorps` → `BP_PartieCorps_Tete` → double-clic.
2. **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_PartieCorps` ; **Saignement** → *Type Preuve Sang* = `DA_TypePreuve_Sang`.
3. **MeshPartie** (racine) → *Static Mesh*, *Transformation → Échelle* selon le tableau ; *Matériaux → Élément 0* = `MI_Corps_Peau`.
4. **Class Defaults** → *Partie du corps* → *Masse Kg* selon le tableau. *Allowed Interactions* = **[Grab, Launch]** (vérifié).
5. **Compiler** → **Enregistrer**. Puis dans le Navigateur, clic droit sur `BP_PartieCorps_Tete` → **Dupliquer** → `BP_PartieCorps_Bras`, et encore → `BP_PartieCorps_Jambe` ; dans chaque copie, changer mesh, échelle et masse, **Compiler**, **Enregistrer**.

| | `BP_PartieCorps_Tete` | `BP_PartieCorps_Bras` | `BP_PartieCorps_Jambe` |
|---|---|---|---|
| Static Mesh | `Sphere` (moteur, défaut) | `Cylinder` (moteur) | `Cylinder` (moteur) |
| Échelle de MeshPartie | 0,22 ; 0,22 ; 0,22 | 0,10 ; 0,10 ; 0,60 | 0,14 ; 0,14 ; 0,85 |
| Taille obtenue | boule de 22 cm | 60 cm × Ø 10 cm | 85 cm × Ø 14 cm |
| Masse Kg | 5 | 4 | 10 |

Constat : *Collision Presets* affiche **Custom** (et non PhysicsActor) : c'est voulu par le C++, qui part de PhysicsActor puis met le canal **Pawn** en *Ignore* pour que le joueur ne bute pas sur les morceaux. *Generate Overlap Events* = ✓ (nécessaire pour la housse et la zone Dehors, piège T008).

#### 4.6 Pied-de-biche (C5)
1. `Content/Nettoyeur/Outils/` → clic droit → **Divers** → **Data Asset** → **ToolDataAsset** → `DA_Outil_PiedDeBiche` : *Nom Affiche* = `Pied-de-biche` ; *Poids* = **3** ; *Progression Par Essuyage* = 0,25 ; *Devient Souille* = **décoché**. **Enregistrer**. Il n'est ajouté à **aucune** liste *Outils Compatibles*.
2. Clic droit sur `BP_Outil_Chiffon` → **Dupliquer** → `BP_Outil_PiedDeBiche` → double-clic.
3. **MeshOutil** : *Static Mesh* = `Cylinder` (moteur) ; *Échelle* = **(0,03 ; 0,03 ; 0,6)** (barre de 60 cm, Ø 3 cm) ; *Matériaux → Élément 0* = `MI_Corps_Metal`.
4. **Class Defaults** → *Donnees Outil* = `DA_Outil_PiedDeBiche` ; *Decalage En Main* = **(60 ; 30 ; −35)** ; *Rotation En Main* : **Y (Pitch) = −60**, X et Z = 0.
   > La fiche écrit « (−60 ; 0 ; 0) » ; j'ai recopié la serpillière, qu'elle cite en exemple, dont la valeur est *Pitch* = −60 (2ᵉ case, **Y**, du panneau Détails). Le panneau affiche les rotations dans l'ordre X = Roll, Y = Pitch, Z = Yaw.
5. *Allowed Interactions* = **[Ramasser]** (hérité du chiffon, vérifié). **Compiler** → **Enregistrer**.
6. Retour à `BP_Corps` (4.4, étape 6) pour *Outil Decrocher*.

#### 4.7 `BP_Housse` (C6)
1. `Content/Nettoyeur/Corps/` → **Classe Blueprint** → **Toutes les classes** → `Housse` → `BP_Housse` → double-clic.
2. Composants constatés : `CorpsPhysique` (racine, boîte 190 × 70 × 16 cm), `MeshHousse`, `MeshFermeture`, `ZoneDepot` (boîte 220 × 110 × 100 cm, au-dessus), `Depot`, `ProfilInteractions`.
3. **Class Defaults** → *Housse* : *Ouverte Au Depart* = décoché ; *Masse Kg* = 5 ; *Facteur Vitesse Pleine* = 0,6 ; *Texte Ouvrir* = `E : Ouvrir la housse`, *Texte Fermer* = `E : Fermer la housse` — **toutes valeurs par défaut du C++, vérifiées, non modifiées**. *Allowed Interactions* = **[Pull, Utiliser]**.
4. **MeshHousse** → *Élément 0* = `MI_Housse_Noir` ; **MeshFermeture** → `MI_Housse_Fermeture`.
5. **Compiler** → **Enregistrer**.

#### 4.8 `WBP_Interaction` : ligne Décrocher (C7) — rien à faire
1. Ouvrir `Content/Nettoyeur/WBP_Interaction` → **Class Defaults** → *Interaction | Prompt* → *Textes Interactions*.
2. Constat : la ligne **Decrocher → `E : Décrocher`** est **déjà là**, en dernière position, sans que personne l'ait ajoutée. Elle vient du C++ (valeur par défaut de `UWidgetInteraction`), et le Blueprint en hérite même s'il a modifié une autre ligne (Grab : `Clic droit (maintenir) : Porter`) : voir [notion](#notion-tmap-delta).
3. Ajouter la même ligne à la main ne changerait rien au fichier (identique au défaut). **Rien modifié, rien enregistré.**

#### 4.9 Placement dans `Lvl_FirstPerson` (C8)
**Relevé du terrain** (traces verticales tous les 1,5 m, voir §8) : la plate-forme du spawn est une croix arrondie d'environ 5 m de rayon, dessus à **z = 200** (blocs `SM_Cube13/14/15/16`, quarts de cylindre) et **z = 210** sur le disque central (`SM_Cylinder`, rayon 3,5 m : marche de 10 cm). Quatre rampes en descendent, dont **`SM_Ramp11`** vers +X (x 500 → 900, y −200 → 200 ; z 200 → 0, pente 27°). Le sol de l'arène est à z = 0. La zone Dehors (T008) occupe x 520 → 720, y −530 → −230, au pied de la plate-forme, à gauche de la rampe.

| Acteur (libellé) | Asset | Emplacement (cm) | Rotation | Pourquoi là |
|---|---|---|---|---|
| `Corps_Decapite` | `BP_Corps`, *Etat Corps* = `DA_EtatCorps_Decapite` | **(380 ; 300 ; 211)** | 0 | sur la plate-forme, **avant-droite** du joueur (4,4 m) : droit devant, le tableau (x 320) et la rampe gênent. Bas de la boîte à z = 200 (sol + 11 cm). Boîte x 299 → 461, y 270 → 330 : entièrement sur le quart de cylindre (4 coins vérifiés) |
| `Tete_Corps` | `BP_PartieCorps_Tete` | **(650 ; 420 ; 11,5)** | 0 | plus loin, **en contrebas** sur le sol de l'arène, à 2,95 m du corps |
| `Bras_Corps` | `BP_PartieCorps_Bras` | **(−100 ; 420 ; 205,5)** | Y (Pitch) = 90 (couché) | encore ailleurs, à droite derrière le joueur, sur `SM_Cube14` (4,9 m du corps) |
| `Corps_Cloue` | `BP_Corps`, *Etat Corps* = `DA_EtatCorps_Cloue` | **(−420 ; 0 ; 211,5)** | Z (Yaw) = 90 | **derrière** le joueur, sur `SM_Cube16` (boîte x −450 → −390, y −81 → 81), ≥ 4,8 m des autres corps |
| `Housse` | `BP_Housse` | **(−60 ; 130 ; 218,5)** | 0 | au spawn, **à droite** du joueur (y > 0), à plat sur le disque (bas à 210,5). Sa boîte verte (x −170 → 50, y 75 → 185) ne contient rien |
| `PiedDeBiche` | `BP_Outil_PiedDeBiche` | **(250 ; 100 ; 212)** | Y (Pitch) = 90 (couché) | à côté des trois outils de T006 (x 250, y −50 → 50) |

Gestes :
1. **Organiseur (Outliner)** → cliquer `PartieCorps_Test` → **Suppr** (l'asset reste dans le Navigateur).
2. Glisser `BP_Corps` du Navigateur dans le viewport → **Détails** → *Transformation* → *Emplacement* et *Rotation* du tableau → *Corps* → *Etat Corps* = `DA_EtatCorps_Decapite` : **la tête disparaît aussitôt dans le viewport** ([OnConstruction](gameplay-cpp.md#notion-onconstruction)) → Organiseur → **F2** → `Corps_Decapite`.
3. Même chose pour les cinq autres lignes du tableau (pour `Corps_Cloue`, les deux clous gris apparaissent sur les mains).
4. Vérifications (tableau ci-dessus) : aucune boîte ne touche la zone Dehors (x 520 → 720, y −530 → −230) ; la plus proche, la tête, est à **6,4 m** de son bord (y 409 contre −230). Aucun objet n'est dans la boîte verte de la housse.
5. **Fichier → Enregistrer tout (Ctrl+Maj+S)**.

**Chemin de la housse jusqu'à la zone Dehors** (vérifié par relevé, à confirmer à la souris par la QA) :
- depuis (−60 ; 130), traîner vers +X en restant vers y ≈ 130 : le tableau des objectifs est en y −105 → 105 et **en l'air** (bas à z 285), la housse passe à côté ; le seul obstacle est le pied-de-biche (x 220 → 280, y ≈ 100), que le joueur aura ramassé, sinon il est poussé ;
- descendre **la rampe `SM_Ramp11`** (4 m de large, pente 27° : le personnage la monte et la descend, angle maximal de marche ≈ 45°) ; la housse (70 cm de large) y tient largement ;
- en bas (x ≈ 950), tourner à gauche (−Y) puis revenir vers la zone (620 ; −380) sur le sol plat.
- Raccourci possible : depuis le bord gauche de la plate-forme (y ≈ −500), la pousser dans le vide : elle tombe de 2 m à côté de la zone.

### 5. Compilation et tests
- **Compilation C++** : aucune (faite par l'orchestrateur, commit `7112d68`).
- **Compilation des Blueprints** : `BP_Corps`, `BP_PartieCorps_Tete/_Bras/_Jambe`, `BP_Housse`, `BP_Outil_PiedDeBiche` → sans erreur ni avertissement.
- **États du proxy (éditeur)** : quatre `BP_Corps` temporaires posés côte à côte (un par état), visibilité des formes lue puis acteurs **supprimés avant d'enregistrer** :

| État | Tête | Bras | Jambes | Clous |
|---|---|---|---|---|
| Poignardé | visible | visibles | visibles | cachés |
| Décapité | **cachée** | visibles | visibles | cachés |
| Démembré | visible | **cachés** | **cachés** | cachés |
| Cloué | visible | visibles | visibles | **visibles** |

  **Capture : échec.** `ue_screenshot` et la capture haute résolution n'ont rien produit : l'éditeur tournait en arrière-plan (« max tick rate 3 » dans le log), le viewport ne se dessine pas. Contrôle visuel laissé au développeur (fiche, G1).
- **PIE, une session** (`editor_request_begin_play`, commandes envoyées au monde PIE, lecture du log) :
  - `Nettoyeur.ListePreuves` → **8 preuves, total 45,00, 100 %** ; `Corps_Decapite` et `Corps_Cloue` gravité 10, `Tete_Corps` et `Bras_Corps` gravité 4, tous `Emplacement=Scene`. **Conforme** (2 + 2 + 7 + 6 + 10 + 10 + 4 + 4).
  - `Nettoyeur.Corps` → 4 lignes ; `Corps_Cloue` : `Cloue = oui (decrochage 0 %)` ; taches 0 / 20 partout. `Nettoyeur.Housse` → `fermee | 0 objet(s) | Facteur de vitesse = 1.00`.
  - Positions après quelques secondes de physique : rien n'a glissé (corps à z 211, bras à 205,2, pied-de-biche roulé de 2 cm), **aucune tache créée** par la mise en place.
  - `Nettoyeur.TestDecrocher` → `Corps Corps_Cloue decroche : il peut etre traine.` (100 %) ; le corps se pose à z 211,25 sans bouger.
  - `Nettoyeur.Housse ouvrir` → ouverte ; `Nettoyeur.TestRanger Corps_Decapite`, `Tete_Corps`, `Bras_Corps` → `range` ×3 ; `Nettoyeur.Housse fermer` → `fermee (3 objet(s))`, facteur **0,60**.
  - `Nettoyeur.Corps` → les trois rangés : `Dans la housse = oui | Emplacement = Contenant | ne saigne plus`.
  - `Nettoyeur.TestEvacuer Housse` → 3 × `Preuve evacuee dehors (dans la housse)`, `Housse evacuee dehors : Housse, 3 preuve(s)` ; score **60,0 %**, total 45 ; `ListePreuves HorsZone` → 3 lignes `Evacuee=oui`. **Conforme** (100 × 27 / 45).
  - `Nettoyeur.Mission.Echapper` → `ECHEC | Raison = Echappe | Score final = 44.4 % | Vues = 4 | Restantes = 1 | Evacuees = 3 | Traitees = 3`. **Conforme** à Q8 (100 × 20 / 45).
  - Log : aucun Warning ni Error de `LogCorps`, `LogPreuves`, `LogMission`, `LogOutils`. (Une erreur `LogPython` vient d'une ligne de mon propre script de lecture, pas du jeu ; un Warning `LogHttp` de l'éditeur, sans rapport.)
- **Non testés ici** (gestes à la souris, relèvent de la QA) : traîner réellement corps et housse, taches de sang en mouvement, décrochage en 3 appuis avec la barre, prompts, lancer dans la housse, zone Dehors par un vrai Pull.

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers en attente : voir §1 (19 assets, 6 acteurs ajoutés, 1 acteur supprimé) ; tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** C1 à C8 en entier, plus les couleurs facultatives.
- **Geste du développeur :** **G1** (fiche) — regarder les quatre états et le placement.
- **Total de référence** : 21 → **45** (comme prévu par la fiche).
- **Écarts à la fiche, sans conséquence :**
  - *Rotation En Main* du pied-de-biche : Pitch = −60 (comme la serpillière), voir 4.6 ;
  - `MI_Corps_Metal` partagé par les clous et le pied-de-biche ;
  - le corps décapité est à l'**avant-droite** (4,4 m), pas pile devant : devant, il y a le tableau puis la rampe, que la fiche demande d'éviter ;
  - C7 : rien à ajouter, la ligne est héritée.
- Question pour l'orchestrateur : aucune.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `AssetRegistry.get_assets_by_path(…, recursive=True)` | Navigateur de contenu → parcourir les dossiers |
| `unreal.load_class(None, "/Script/Nettoyeur.Corps")` … | Clic droit → Classe Blueprint → Toutes les classes → chercher `Corps` |
| `AssetTools.create_asset(nom, dossier, EvidenceTypeDataAsset / EtatCorpsDataAsset / ToolDataAsset, DataAssetFactory)` | Clic droit → Divers → Data Asset → classe → Sélectionner → nom |
| `da.set_editor_property("famille" / "gravite_par_defaut" / "evacuable_seul" / "cloue" / "tete_visible" / "poids" …)` | Double-clic sur le Data Asset → Détails → champ |
| `AssetTools.create_asset(nom, dossier, MaterialInstanceConstant, MaterialInstanceConstantFactoryNew)` + `MaterialEditingLibrary.set_material_instance_parent` + `set_material_instance_vector_parameter_value("Color", …)` | Clic droit → Matériau → Instance de matériau ; Détails → Parent ; Vector Parameter Values → Color |
| `AssetTools.create_asset(nom, dossier, Blueprint, BlueprintFactory(parent_class=Corps / PartieCorps / Housse))` | Clic droit → Classe Blueprint → Toutes les classes → classe parente → nom |
| `EditorAssetLibrary.duplicate_asset(source, destination)` | Clic droit → Dupliquer → nom |
| `SubobjectDataSubsystem.k2_gather_subobject_data_for_blueprint` puis composant | Ouvrir le Blueprint → panneau Composants → cliquer le composant |
| `composant.set_editor_property("type_preuve" / "type_preuve_sang" / "static_mesh" / "relative_scale3d")`, `set_material(0, MI)` | Détails du composant → Type Preuve, Type Preuve Sang, Static Mesh, Échelle, Matériaux → Élément 0 |
| `get_default_object(bp.generated_class()).set_editor_property("masse_kg" / "outil_decrocher" / "progression_par_appui" / "donnees_outil" / "decalage_en_main" / "rotation_en_main")` | Bouton **Class Defaults** → champ |
| lecture `get_default_object(WBP_Interaction).get_editor_property("textes_interactions")` et du CDO C++ | WBP_Interaction → Class Defaults → Textes Interactions (regarder les lignes) |
| `BlueprintEditorLibrary.compile_blueprint` + `EditorAssetLibrary.save_loaded_asset` | **Compiler** puis **Enregistrer** |
| `SystemLibrary.line_trace_single(monde, (x, y, 1000), (x, y, −200))` sur une grille | Cliquer les blocs du décor et lire leur position et leur taille ; ou glisser un objet et appuyer sur **End** (le poser au sol) pour lire la hauteur |
| `EditorActorSubsystem.destroy_actor(PartieCorps_Test)` | Organiseur → cliquer → **Suppr** |
| `EditorActorSubsystem.spawn_actor_from_class(BP_…, position, rotation)` + `set_actor_label` | Glisser depuis le Navigateur ; Détails → Transformation ; Organiseur → F2 |
| `corps.set_editor_property("etat_corps", DA_EtatCorps_…)` | Détails de l'acteur placé → Corps → Etat Corps |
| `get_actor_bounds`, `get_editor_property("tete").is_visible()` | Regarder le viewport ; Détails → composant `Tete` → *Visible* |
| `ue_save_all` | Fichier → Enregistrer tout |
| `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()` | bouton **Jouer** / **Échap** |
| `SystemLibrary.execute_console_command(monde_PIE, "Nettoyeur.…")` | en PIE, touche **`** → taper la commande → Entrée |
| `AutomationLibrary.take_high_res_screenshot` (sans résultat) | en éditeur : **Fenêtre → Capture haute résolution**, ou simplement une capture d'écran Windows |

### 9. Pièges pour le fil pédagogique
- **Le proxy se voit dans l'éditeur grâce à `OnConstruction`** : changer *Etat Corps* sur l'acteur placé cache la tête tout de suite. Si rien ne change, c'est que le C++ n'est pas recompilé, ou que l'on a modifié le Data Asset d'état sans toucher l'acteur (le viewport ne se met à jour qu'au prochain déplacement de l'acteur).
- **Placer « au sol » = sol + demi-hauteur** : la racine du corps est une boîte de 22 cm de haut, son pivot au centre : sur un sol à z = 200, elle va à z = 211. Une sphère de 22 cm (tête) à sol + 11. Un cylindre couché (bras, Ø 10 cm) à sol + 5. Trop bas : l'objet est éjecté au démarrage ; trop haut : il tombe et **saigne peut-être** (il se déplace) — ici, aucune tache au démarrage, c'est le contrôle à faire.
- **Un sol n'est pas toujours plat** : la plate-forme a une marche de 10 cm entre le disque (210) et les blocs (200). Poser un corps à cheval sur la marche le fait basculer. On vérifie les quatre coins avant de poser.
- **Penser au chemin d'un objet qu'on traîne** ([notion](#notion-chemin-praticable)) : un objet lourd traîné ne saute pas ; il lui faut une rampe ou un bord d'où tomber, et un passage plus large que lui.
- **Une ligne « déjà là » n'est pas forcément enregistrée dans le Blueprint** ([notion](#notion-tmap-delta)) : la ligne Décrocher vient du C++.
- **Rotation : X, Y, Z = Roll, Pitch, Yaw** dans le panneau Détails. « Pencher » un outil vers l'avant, c'est le *Pitch* (Y), pas la première case.
- **Un acteur temporaire posé pour vérifier doit être supprimé avant Enregistrer tout**, sinon il devient un fichier d'acteur de plus dans `__ExternalActors__` et dans le niveau.

<a id="notion-tmap-delta"></a>
> **Notion nouvelle — Dictionnaire (TMap) hérité du C++ : le Blueprint n'enregistre que ses différences**
> Un champ « dictionnaire » (clé → valeur, ici *Textes Interactions* : type d'interaction → texte) déclaré en C++ a une valeur par défaut écrite dans le code. Quand un Blueprint change **une** ligne (ici Grab), Unreal n'enregistre dans le fichier que **ce qui diffère** du défaut : les lignes changées, ajoutées ou retirées. Les autres lignes viennent du C++ à chaque chargement. Conséquence pratique : une clé **ajoutée plus tard dans le C++** (ici Décrocher) apparaît toute seule dans le Blueprint, sans rien enregistrer. À l'inverse, retirer une ligne dans le Blueprint est mémorisé comme un retrait. Pour savoir si une ligne est « à soi » ou héritée, on compare avec la classe C++ ou on regarde la flèche jaune *Réinitialiser à la valeur par défaut*. (Ajoutée à `doc/notions.md`.)

<a id="notion-chemin-praticable"></a>
> **Notion nouvelle — Chemin praticable pour un objet traîné**
> Le personnage du gabarit monte une pente jusqu'à ≈ 45° (*Walkable Floor Angle* du *Character Movement*) et une marche jusqu'à ≈ 45 cm (*Max Step Height*). Un objet **traîné** (ici la housse, le corps) n'a pas ces facilités : c'est une boîte physique tirée par une force, qui frotte, bute sur un rebord et peut se coincer dans un passage trop étroit. Avant de poser un objet qu'il faudra emmener ailleurs, on vérifie le trajet : **hauteur du sol** le long du chemin (marches, trous), **largeur** des passages (objet + marge), et une **rampe** pour changer de niveau (ici `SM_Ramp11`, pente 27°) ou un bord d'où on peut le faire tomber. (Ajoutée à `doc/notions.md`.)

---

## T008 — Évacuer dehors : types de preuve de test, Blueprints de test, zone Dehors dans le niveau (éditeur) — 2026-12-10

**Objectif :** donner au code de T008 son contenu de test : deux types de preuve (arme, partie de corps refusée), deux objets saisissables qui portent une preuve, et une zone « Dehors » signalée dans `Lvl_FirstPerson`, atteignable d'un lancer depuis le point d'apparition.
**Étape du GDD :** §5 (preuves, emplacements) ; décisions D024, D026, D027, D028.
**Branche :** `tache/T008-evacuer-dehors` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `7eed06a`, éditeur ouvert.

> Les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`). Chacune est retraduite en clics ci-dessous (procédure E1 à E6 de la fiche, qui fait foi) ; le §8 donne la correspondance « appel MCP → geste manuel ». **Tout a pu être fait proprement par script** : aucun graphe, aucun Concepteur à toucher. Il reste au développeur un seul contrôle **visuel** (fiche, G1).

### 1. Fichiers créés / modifiés
**Créés**
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Arme.uasset` — type de preuve « Couteau » : famille **ObjetDeplace** (D028), gravité 6, Directe, évacuable seul.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_PartieCorps_Test.uasset` — type « Partie de corps (test) » : famille Corps, gravité 4, Directe, **Evacuable Seul décoché**.
- `Content/Nettoyeur/Preuves/BP_Preuve_Couteau.uasset` — copie de `BP_ObjetGrab_Test1` (cube 30 × 6 × 3 cm, 0,5 kg, Grab + Launch) avec un composant `Evidence` → `DA_TypePreuve_Arme`.
- `Content/Nettoyeur/Preuves/BP_Preuve_PartieCorps_Test.uasset` — copie de `BP_Preuve_Couteau` : sphère de 25 cm, 3 kg, `Evidence` → `DA_TypePreuve_PartieCorps_Test`.
- Cinq acteurs posés dans `Lvl_FirstPerson` ([One File Per Actor](#notion-ofpa)), dans `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/` :
  - `0/FU/VGXIXAO18EE52PQLKA7UZO.uasset` — `ZoneDehors_Test` ;
  - `2/DI/WYEW79VY7A35K8XOTBC2P9.uasset` — `Marquage_Dehors` ;
  - `D/FF/PEUBKY9B9IKQYACTZ4K15W.uasset` — `Texte_Dehors` ;
  - `C/12/VD7GHWKMU94ZI72XW1FVQI.uasset` — `Couteau_Test` ;
  - `E/O0/OG4HQ1TLVYGUBMG60BHRP5.uasset` — `PartieCorps_Test`.

**Modifiés :** aucun (`WBP_Resultat` vérifié, pas touché ; le `.umap` n'est pas modifié grâce à One File Per Actor).

Tous les `.uasset` passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T008).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`, aucun PIE en cours, `git status` propre.
- La classe C++ `ZoneDehors` est chargée et `EvidenceTypeDataAsset` a bien la case *Evacuable Seul* (C++ compilé pris en compte).
- Inventaire de `Content/Nettoyeur/Preuves/` : 4 types (`Sang`, `Empreinte`, `TracePas`, `OutilSouille`), `BP_ObjetGrab_Test1`, `BP_ObjetPull_Test`, `BP_PreuveNettoyable`, `BP_TacheSang`. **Aucun** type « arme » ni « partie de corps », aucune preuve portable : on crée.
- Repérage du niveau (positions en cm) : le joueur apparaît en **(0, 0, 302)**, regard vers **+X**. Il est sur une **plate-forme** dont le dessus est à **z = 210** (le disque `SM_Cylinder`, rayon 3,5 m) prolongée par des blocs (`SM_Cube13`…) jusqu'à x = 500 ; au-delà, le **sol de l'arène est à z = 0**. Le tableau des objectifs (T007) est en x = 320, droit devant, et masque la direction +X pile ; la rampe `SM_Ramp11` occupe x 500 → 900, y −200 → 200.

#### 4.1 Type de preuve « arme » (E1)
Voir [Data Asset](gameplay-cpp.md#notion-data-asset).
1. **Navigateur de contenu** → `Content/Nettoyeur/Preuves/Types/` → clic droit dans le vide → **Divers (Miscellaneous)** → **Data Asset** → classe **EvidenceTypeDataAsset** → **Sélectionner** → nommer `DA_TypePreuve_Arme`.
2. Double-clic → **Détails** :
   - *Famille* = **Objet déplacé** ;
   - *Nom Affiche* = `Couteau` ; *Description* = `L'arme du crime.` ;
   - *Gravite Par Defaut* = **6** ; *Visibilite* = **Directe** ;
   - *Classe A Apparaitre* : vide ; *Outils Compatibles* : vide ;
   - catégorie **Evacuation** → *Evacuable Seul* = **coché** (déjà la valeur par défaut).
3. **Enregistrer** (Ctrl+S).

#### 4.2 Type de preuve refusé (E2)
1. Même dossier, même méthode → `DA_TypePreuve_PartieCorps_Test`.
2. *Famille* = **Corps** ; *Nom Affiche* = `Partie de corps (test)` ; *Description* : vide ; *Gravite Par Defaut* = **4** ; *Visibilite* = **Directe** ; **Evacuation → *Evacuable Seul* = décoché**.
3. **Enregistrer**.

#### 4.3 Blueprint du couteau (E3)
Voir [Dupliquer un Blueprint](#notion-dupliquer-blueprint).
1. `Content/Nettoyeur/Preuves/` → clic droit sur `BP_ObjetGrab_Test1` → **Dupliquer (Duplicate)** → nommer `BP_Preuve_Couteau` → double-clic.
2. Panneau **Composants** → cliquer le mesh racine **StaticMesh** → **Détails** :
   - *Static Mesh* : **inchangé** = `SM_Cube` (`/Game/LevelPrototyping/Meshes/`, hérité de la caisse ; la fiche dit « Cube moteur » : c'est en fait le cube du gabarit, 1 m de côté, pivot **dans un coin bas**, voir §7) ;
   - **Transformation → Échelle** = **(0,30 ; 0,06 ; 0,03)** (30 × 6 × 3 cm) ;
   - **Physique** : *Simulate Physics* ✓ (déjà) ; cocher la case devant *Mass (kg)* puis **0,5** ;
   - **Collision** : *Collision Presets* = **PhysicsActor** (déjà) ; **Generate Overlap Events** = ✓ (déjà coché sur la caisse, vérifié) ; ouvrir la flèche des options avancées de *Collision* → *Use CCD* = **✓** ([CCD](gameplay-cpp.md#notion-ccd)).
3. Composant **InteractionProfile** → *Allowed Interactions* = **[Grab, Launch]** (hérité, vérifié).
4. **+ Ajouter (Add)** → taper `Evidence` → **Evidence** → il s'ajoute sous le mesh. **Détails** → catégorie *Preuve* → *Type Preuve* = `DA_TypePreuve_Arme`.
5. **Compiler** (aucun message) → **Enregistrer**.

#### 4.4 Blueprint de la partie de corps (E4)
1. Clic droit sur `BP_Preuve_Couteau` → **Dupliquer** → `BP_Preuve_PartieCorps_Test` → double-clic.
2. Mesh racine : *Static Mesh* = `Sphere` (moteur, `/Engine/BasicShapes/Sphere` : cocher **Afficher le contenu du moteur** dans les réglages du sélecteur s'il n'apparaît pas) ; **Échelle** = **(0,25 ; 0,25 ; 0,25)** (25 cm de diamètre) ; *Mass (kg)* = **3**. Le reste est hérité de la copie (PhysicsActor, Generate Overlap Events ✓, Use CCD ✓, Grab + Launch).
3. Composant **Evidence** (déjà là, copié) → *Type Preuve* = `DA_TypePreuve_PartieCorps_Test`.
4. **Compiler** → **Enregistrer**.

#### 4.5 Zone, marquage, texte et objets dans `Lvl_FirstPerson` (E5)
**Choix de l'emplacement.** Droit devant (+X), le tableau des objectifs et la rampe gênent. J'ai pris la direction **avant-gauche** du joueur (−31° par rapport au regard de départ), au pied de la plate-forme, sur le sol de l'arène : centre de la zone en **(620 ; −380)**. Distance au point d'apparition : **7,3 m**, et **≈ 2,5 m** depuis le bord de la plate-forme : un lancer moyen y arrive. La boîte (x 520 → 720, y −530 → −230, z 0 → 300) ne touche aucun décor (le quart de cylindre `SM_QuarterCylinder6` s'arrête à x = 500, la rampe `SM_Ramp11` à y = −200). Son haut (z = 300) dépasse le niveau de la plate-forme (210) : un objet lancé à plat depuis la plate-forme entre par le côté. Le mot « DEHORS » se voit depuis le point d'apparition (capture de contrôle en PIE, à gauche de l'écran).

1. **Placer des acteurs (Place Actors)** (bouton **+** de la barre d'outils → *Placer des acteurs*) → champ de recherche → `ZoneDehors` → glisser **Zone Dehors** dans le viewport.
2. **Détails** → **Transformation** → *Emplacement* = **(620 ; −380 ; 150)**, *Rotation* = (0 ; 0 ; 0). Le bas de la boîte est au sol (150 − 150 = 0). Libellé : sélectionner l'acteur dans l'**Organiseur (Outliner)** → **F2** → `ZoneDehors_Test`.
3. Composant **Boite** : *Box Extent* = **(100 ; 150 ; 150)** (valeur par défaut, non modifiée) ; *Collision Presets* affiche **Trigger** et *Generate Overlap Events* ✓ (réglés par le C++, non modifiés).
4. Marquage au sol : **Placer des acteurs** → **Formes (Shapes)** → **Cube** → glisser dans le viewport. **Détails** :
   - *Emplacement* = **(620 ; −380 ; 1)** ; *Échelle* = **(2 ; 3 ; 0,01)** : une plaque de 2 × 3 m et 1 cm d'épaisseur dont le dessus est à 1,5 cm du sol (pas de [Z-fighting](#notion-z-fighting)) ;
   - *Collision Presets* = **NoCollision** ;
   - *Matériaux* → élément 0 = `MI_FirstPersonColorway` (`Content/FirstPerson/`, l'orange du gabarit, *Base Color* = 1 ; 0,33 ; 0) ;
   - libellé (F2) `Marquage_Dehors`.
5. Texte : **Placer des acteurs** → rechercher `Text Render` → glisser **Text Render** dans le viewport ([notion](#notion-text-render)). **Détails** :
   - *Emplacement* = **(620 ; −380 ; 200)** ; *Rotation* Z (lacet, *Yaw*) = **148,5°** : le texte fait face au point d'apparition (angle de la direction zone → joueur, `atan2(380 ; −620)`) ;
   - composant *TextRender* → *Text* = `DEHORS` ; *Text Render Color* = **R 255, G 140, B 0, A 255** ; *World Size* = **50** ; *Horizontal Alignment* = **Center** ;
   - libellé `Texte_Dehors`.
6. Objets de test : depuis le **Navigateur de contenu**, glisser `BP_Preuve_Couteau` dans le viewport → *Emplacement* = **(150 ; −100 ; 215)**, libellé `Couteau_Test` ; glisser `BP_Preuve_PartieCorps_Test` → *Emplacement* = **(150 ; 100 ; 235)**, libellé `PartieCorps_Test`. Tous deux sur la plate-forme, 1,5 m devant le joueur, 2 m l'un de l'autre, loin de la zone. Contrôlé en PIE : ils tombent de quelques millimètres et **reposent à z = 210** (la sphère ne roule pas).
7. **Fichier → Enregistrer tout (Save All, Ctrl+Maj+S)** : cinq nouveaux fichiers d'acteurs.

#### 4.6 Écran de résultat (E6) — vérification seulement
1. Ouvrir `WBP_Resultat` → **Class Defaults** → *Resultat | Textes* → **Format Details**.
2. Constat : **pas de flèche jaune** (« Réinitialiser à la valeur par défaut ») ; la valeur est **identique** au texte du C++ (9 lignes, dont *Preuves emportées avec toi : {Emportees}* et *Preuves évacuées dehors : {Evacuees}*). Rien à faire, rien enregistré.
3. Le contrôle visuel des 9 lignes à l'écran reste au développeur (fiche, G1) : l'outil de capture du MCP ne photographie que le rendu 3D du viewport, pas l'interface UMG.

### 5. Compilation et tests
- **Compilation C++** : aucune (faite par l'orchestrateur, commit `7eed06a`).
- **Compilation des Blueprints** : `BP_Preuve_Couteau`, `BP_Preuve_PartieCorps_Test` → sans erreur ni avertissement.
- **Test 1 — inventaire (PIE)** : Jouer → console → `Nettoyeur.ListePreuves`. Attendu : 5 preuves, total **21**, 100 %. Obtenu :
  ```
  LogPreuves: Score de detection : 100.0 % (5 preuve(s)) | Total maximal = 21.00 ...
  LogPreuves:   [3] Couteau_Test (Couteau) TypePreuve=DA_TypePreuve_Arme Famille=ObjetDeplace Gravite=6.00 ... Emplacement=Scene Contribution=6.00/6.00 VuePolice=non Evacuee=non
  LogPreuves:   [4] PartieCorps_Test (Partie de corps (test)) TypePreuve=DA_TypePreuve_PartieCorps_Test Famille=Corps Gravite=4.00 ... Emplacement=Scene Contribution=4.00/4.00 VuePolice=non Evacuee=non
  ```
  **Conforme.**
- **Test 2 — évacuation par commande** : `Nettoyeur.TestEvacuer 3` (couteau) puis `Nettoyeur.TestEvacuer 4` (partie de corps) puis `Nettoyeur.ListePreuves HorsZone`. Obtenu :
  ```
  LogPreuves: Preuve evacuee dehors : Couteau_Test (Couteau), gravite 6.00 : ne compte plus dans le score, reste dans le total.
  LogPreuves: Nettoyeur.TestEvacuer : Couteau_Test -> evacue
  LogPreuves: Score de detection : 71.4 % (5 preuve(s)) | Total maximal = 21.00 ...
  LogPreuves: Evacuation refusee : PartieCorps_Test (Partie de corps (test), type DA_TypePreuve_PartieCorps_Test) ne peut pas sortir seul (bEvacuableSeul = faux) : il faut la housse.
  LogPreuves: Nettoyeur.TestEvacuer : PartieCorps_Test -> non evacue
  LogPreuves:   [3] Couteau_Test (Couteau) ... Emplacement=HorsZone Contribution=0.00/6.00 VuePolice=non Evacuee=oui
  ```
  **Conforme** : 15 / 21 = 71,4 %, total inchangé, refus + log. Lecture seule de l'état en PIE : le couteau a `bHidden` = vrai (caché), la partie de corps reste visible.
- **Test 3 — bilan** : `Nettoyeur.Mission.Echapper` puis `Nettoyeur.Mission.Etat`. Obtenu :
  ```
  LogMission: Ronde simulee : 3 preuve(s) vue(s) par la police.
  LogMission:   Resultat : ECHEC | Raison = Echappe | Score final = 38.1 % (seuil 25.0 %) | Vues = 3 | Restantes = 1 | Emportees = 0 | Evacuees = 1 | Traitees = 1 | Traces du joueur = 0 | Temps utilise = 4.7 s
  ```
  Calcul : vues = 2 taches (2 + 2) + partie de corps (4) = 8 → 8 / 21 = **38,1 %** ; restante = empreinte (UV) ; évacuée = couteau ; Traitées = 0 nettoyée + 1 évacuée = 1. **Conforme.**
- Aucun Warning ni Error du jeu dans `Saved/Logs/Nettoyeur.log` pendant ces sessions (seulement les avertissements de démarrage de l'éditeur, sans rapport).
- **Non testés ici** (gestes à la souris, relèvent de la QA) : lancer réel du couteau dans la zone, lâcher en Grab dans la zone, outils dans la zone, caisse sans preuve.

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers en attente : voir §1 ; tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** E1 à E6 en entier.
- **Geste du développeur** : **G1** (fiche) — contrôle visuel de l'écran de résultat (9 lignes lisibles).
- Écarts à la fiche, sans conséquence :
  - le mesh du couteau est `SM_Cube` du gabarit *LevelPrototyping* (hérité de la caisse), pas le `Cube` du moteur. Son **pivot est dans un coin bas**, pas au centre : l'objet « tourne » autour d'un coin quand on règle sa rotation. Sans effet sur la saisie (le Physics Handle prend le point visé) ;
  - *Description* de `DA_TypePreuve_PartieCorps_Test` laissée vide (non demandée).
- **Visibilité du marquage au sol** : depuis le point d'apparition, la plaque orange est **cachée par le bord de la plate-forme** (elle est 2 m plus bas). On la voit en s'avançant au bord. Le texte « DEHORS » (à hauteur de la plate-forme) se voit, lui, dès l'apparition. Si le développeur veut voir la plaque de loin, il suffit de monter le texte ou d'ajouter un panneau vertical ; la vraie maison (T011) remplacera tout cela.
- Question pour l'orchestrateur : aucune.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python`) | Geste manuel équivalent |
|---|---|
| `AssetRegistry.get_assets_by_path("/Game/Nettoyeur/Preuves", recursive=True)` | Navigateur de contenu → parcourir `Content/Nettoyeur/Preuves/` |
| `AssetTools.create_asset(name, path, EvidenceTypeDataAsset, DataAssetFactory(data_asset_class=EvidenceTypeDataAsset))` ×2 | Clic droit → Divers → Data Asset → EvidenceTypeDataAsset → Sélectionner → nom |
| `da.set_editor_property("famille" / "nom_affiche" / "description" / "gravite_par_defaut" / "visibilite" / "evacuable_seul", …)` | Double-clic sur le Data Asset → Détails → champs |
| `EditorAssetLibrary.duplicate_asset(source, destination)` | Clic droit sur le Blueprint → Dupliquer → nom |
| `SubobjectDataSubsystem.k2_gather_subobject_data_for_blueprint` + `get_associated_object` | Ouvrir le Blueprint → panneau Composants → cliquer un composant |
| `StaticMeshComponent.set_editor_property("static_mesh" / "relative_scale3d" / "generate_overlap_events")`, `set_collision_profile_name("PhysicsActor")` | Détails du composant → Static Mesh, Transformation → Échelle, Collision |
| `body_instance` : `simulate_physics`, `override_mass` + `mass_in_kg_override`, `use_ccd` | Détails → Physique → Simulate Physics, case + valeur *Mass (kg)* ; Collision (avancé) → Use CCD |
| `SubobjectDataSubsystem.add_new_subobject(AddNewSubobjectParams(new_class=EvidenceComponent))` | Panneau Composants → **+ Ajouter** → Evidence |
| `EvidenceComponent.set_editor_property("type_preuve", DA_…)` | Détails → Preuve → Type Preuve |
| `BlueprintEditorLibrary.compile_blueprint` + `EditorAssetLibrary.save_loaded_asset` | **Compiler** puis **Enregistrer** |
| `EditorActorSubsystem.spawn_actor_from_class(ZoneDehors / StaticMeshActor / TextRenderActor / BP_…, position, rotation)` | Glisser depuis Placer des acteurs ou le Navigateur de contenu ; Détails → Transformation |
| `set_actor_label(...)` | Organiseur → F2 → nom |
| `static_mesh_component.set_static_mesh(Cube)`, `set_actor_scale3d`, `set_material(0, MI_FirstPersonColorway)` | (déjà fait en glissant *Formes → Cube*) ; Détails → Échelle ; Matériaux → élément 0 |
| `text_render.set_editor_property("text" / "text_render_color" / "world_size" / "horizontal_alignment")` | Détails du Text Render → Text, Text Render Color, World Size, Horizontal Alignment |
| `SystemLibrary.line_trace_single(...)` vers le bas, `get_actor_bounds` | Regarder la scène, cliquer les acteurs et lire leurs positions et tailles (ou touche **End** pour poser un acteur sur le sol) |
| `get_default_object(WBP_Resultat_C).get_editor_property("format_details")` comparé au CDO C++ | WBP_Resultat → Class Defaults → Format Details : flèche jaune ou non |
| `ue_save_all` | Fichier → Enregistrer tout |
| `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()` | bouton **Jouer** / **Échap** |
| `SystemLibrary.execute_console_command(monde_PIE, "Nettoyeur.…")` | en PIE, touche **`** → taper la commande → Entrée |
| lecture `get_actor_location`, `bHidden` des acteurs en PIE (lecture seule) | en PIE, **F8** (éjecter) → cliquer l'acteur → Détails |

### 9. Pièges pour le fil pédagogique
- **Generate Overlap Events doit être coché des deux côtés** : la zone l'a (C++), mais un objet qui ne l'a pas **traverse la zone sans que rien ne se passe**, sans aucun message d'erreur ([notion](gameplay-cpp.md#notion-overlap)). C'est la première chose à vérifier si « le couteau ne disparaît pas ».
- **Dupliquer ≠ créer un enfant** : la copie est indépendante ; corriger la caisse plus tard ne corrige pas le couteau ([notion](#notion-dupliquer-blueprint)).
- **Le pivot n'est pas toujours au centre** : `SM_Cube` du gabarit a son pivot dans un coin bas, le `Cube` du moteur au centre. Avant de placer « au sol » un objet, regarder où est son pivot (ici le couteau à z = 215 repose à 210 ; la sphère, pivot au centre, doit être posée à sol + rayon).
- **Une plaque au sol se cache derrière un rebord** : poser un repère au sol 2 m plus bas que le joueur le rend invisible depuis le haut ; un repère **vertical** (texte, panneau) se voit de loin.
- **Un Text Render n'est lisible que d'un côté** : il faut le tourner vers le joueur (lacet calculé = direction zone → joueur), sinon le mot est illisible de dos.
- **Vérifier une surcharge** : dans *Class Defaults*, la petite **flèche jaune** à droite d'un champ signale une valeur changée par rapport au parent C++. Pas de flèche = le Blueprint suit le C++, et tout changement du texte dans le code arrive tout seul.

<a id="notion-dupliquer-blueprint"></a>
> **Notion nouvelle — Dupliquer un Blueprint (copie) vs Blueprint enfant**
> Clic droit → **Dupliquer** fait une **copie complète et indépendante** : composants, réglages et graphe sont recopiés, puis les deux vivent leur vie. Un **Blueprint enfant** (clic droit → *Créer une classe Blueprint enfant*) **hérite** au contraire de son parent : ce qu'on change dans le parent se répercute dans l'enfant, sauf les valeurs surchargées. On duplique quand on veut un point de départ et rien de plus (ici : un objet de test qui ressemble à la caisse) ; on fait un enfant quand plusieurs objets doivent partager un même réglage dans la durée (ex. les outils de T006). (Ajoutée à `doc/notions.md`.)

<a id="notion-text-render"></a>
> **Notion nouvelle — Text Render (texte en 3D dans le niveau)**
> Un acteur **Text Render** affiche un texte **dans le monde**, comme un objet : il a une position, une rotation, une taille (*World Size*, hauteur des lettres en cm), une couleur (*Text Render Color*) et un alignement. Contrairement à un widget UMG, il ne suit pas l'écran : on le voit de loin, plus petit, et il est fait pour être lu **de face** (de dos, il disparaît ou se lit à l'envers). Il ne bloque rien et sert de panneau de repère pendant le prototypage. (Ajoutée à `doc/notions.md`.)

---

## T007 — Mission, menus et résultat : Widget Blueprints, menu, Data Asset, réglages, niveau (éditeur) — 2026-12-09

**Objectif :** donner au code de T007 son contenu : le Data Asset de la mission « maison », les quatre Widget Blueprints (chrono, tableau, résultat, menu), le niveau du menu principal avec son Game Mode, la carte de démarrage du jeu, les réglages du personnage, et le tableau des objectifs, le bouton « S'échapper » et la configuration de mission posés au départ du joueur.
**Étape du GDD :** §4.6, §9, §10.5 ; décisions D024, D025, D026.
**Branche :** `tache/T007-mission-menus` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `f3c2ad3`, éditeur ouvert.

> Les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`, `ue_console_command`). Chacune est retraduite en clics ci-dessous (procédure A à J de la fiche, qui fait foi) ; le §8 donne la correspondance « appel MCP → geste manuel ».
> **Les quatre Widget Blueprints sont créés avec la bonne classe parente mais leur Concepteur est VIDE** : l'arbre de widgets n'est pas modifiable proprement par Python (constaté en T006). Le remplir est un **geste du développeur** (fiche, section « Gestes du développeur », G1 à G4), avec le retrait du faux « Mission terminée » (section K). Tant que ce n'est pas fait, le jeu tourne (aucun plantage, aucun Warning en jeu : le C++ vérifie chaque pointeur) mais **rien ne s'affiche** : ni chrono, ni tableau, ni écran de résultat, ni boutons du menu.

### 1. Fichiers créés / modifiés
**Créés** (tous dans `Content/Nettoyeur/Mission/`, sauf mention)
- `WBP_HudMission.uasset` — Widget Blueprint enfant de `WidgetHudMission` (chrono en haut de l'écran). **Concepteur vide** (G1).
- `WBP_Tableau.uasset` — enfant de `WidgetTableauObjectifs` (contenu du tableau des objectifs). **Concepteur vide** (G2).
- `WBP_Resultat.uasset` — enfant de `WidgetResultat` (écran de fin). **Concepteur vide** (G3).
- `WBP_MenuPrincipal.uasset` — enfant de `WidgetMenuPrincipal` ; Class Defaults *Niveau Mission* = `Lvl_FirstPerson`. **Concepteur vide** (G4).
- `BP_ControleurMenu.uasset` — Blueprint enfant de `ControleurMenu` (PlayerController du menu) ; *Classe Widget Menu* = `WBP_MenuPrincipal`.
- `BP_GameModeMenu.uasset` — Blueprint enfant de `Game Mode Base` ; *Player Controller Class* = `BP_ControleurMenu`, *Default Pawn Class* = Aucun.
- `BP_TableauObjectifs.uasset` — Blueprint enfant de `TableauObjectifs` ; composant *Ecran* → *Widget Class* = `WBP_Tableau`.
- `BP_BoutonEchapper.uasset` — Blueprint enfant de `BoutonEchapper` ; *MeshBouton* : échelle (0,3 ; 0,3 ; 0,1), matériau `BasicShapeMaterial`.
- `DA_Mission_Maison.uasset` — Data Asset `MissionDataAsset` (nom, briefing, 4 objectifs, 480 s, 25 %, niveau du menu).
- `Content/Nettoyeur/Maps/L_MenuPrincipal.umap` — niveau vide du menu (sans World Partition : un seul fichier), *GameMode Override* = `BP_GameModeMenu`.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/8/7F/…` (`ConfigMission`), `…/E/JB/…` (`BP_TableauObjectifs`), `…/B/UL/…` (`SM_SocleBouton`), `…/D/72/…` (`BP_BoutonEchapper`) — les quatre acteurs posés dans le niveau ([One File Per Actor](#notion-ofpa)).

**Modifiés**
- `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` — Class Defaults *Mission | Entrees* et *Mission | Interface*. **Graphe non modifié** (le bloc « Mission terminée » est le geste K du développeur).
- `Content/Nettoyeur/WBP_Interaction.uasset` — ligne *Utiliser* de *Textes Interactions* enregistrée dans l'asset (elle existait déjà comme valeur par défaut C++).
- `Config/DefaultEngine.ini` — `GameDefaultMap` (voir §3).

Tous les `.uasset` / `.umap` passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T007).

### 3. Configuration
- `Config/DefaultEngine.ini`, section `[/Script/EngineSettings.GameMapsSettings]` : `GameDefaultMap` = `/Game/FirstPerson/Lvl_FirstPerson.Lvl_FirstPerson` → `/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal` — le jeu lancé (Standalone, packagé) démarre sur le menu. `EditorStartupMap` **inchangée** (`Lvl_FirstPerson` : l'éditeur s'ouvre toujours sur le niveau de travail). `GlobalDefaultGameMode` inchangé (`BP_FirstPersonGameMode` ; le menu le remplace par son *GameMode Override*). Voir [Maps & Modes et World Settings](#notion-maps-modes-world-settings).

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`, aucun PIE en cours, `git status` propre.
- Les neuf classes C++ de T007 sont chargées (C++ compilé pris en compte).
- Inventaire : pas de dossier `Content/Nettoyeur/Mission/` ; `Content/Nettoyeur/Maps/` existe déjà (contient `L_Maison01`) ; aucun asset de mission, de menu ni de Game Mode de menu.

#### 4.1 Dossier (procédure A)
**Navigateur de contenu (Content Browser)** → `Content/Nettoyeur/` → clic droit dans le vide → **Nouveau dossier (New Folder)** → `Mission`.

#### 4.2 Widget Blueprints (procédure B — partie faite)
Voir [Widget Blueprint enfant d'une classe C++](#notion-widget-parent-cpp).
1. Dans `Content/Nettoyeur/Mission/` → clic droit → **Interface utilisateur (User Interface)** → **Widget Blueprint** → fenêtre *Choisir la classe parente* → **Toutes les classes (All Classes)** → taper `WidgetHudMission` → la choisir → **Sélectionner** → nommer `WBP_HudMission`.
2. Même chose pour `WBP_Tableau` (parent `WidgetTableauObjectifs`), `WBP_Resultat` (parent `WidgetResultat`), `WBP_MenuPrincipal` (parent `WidgetMenuPrincipal`).
3. Ouvrir `WBP_MenuPrincipal` → bouton **Class Defaults** (barre d'outils) → **Détails** → catégorie *Menu* → **Niveau Mission** = `Lvl_FirstPerson` (liste déroulante). Compiler, Enregistrer.
4. **Le Concepteur reste vide** : à la compilation, chaque WBP affiche dans le *Journal de compilation* « Une association de widget requise "TexteChrono" de type Text n'a pas été trouvée » (une ligne par élément manquant). C'est **attendu** : c'est exactement la liste des éléments que le développeur doit placer (fiche, G1 à G4). Voir la notion [Widget Blueprint « coquille »](#notion-wbp-coquille).

#### 4.3 PlayerController et Game Mode du menu (procédure C)
1. `Content/Nettoyeur/Mission/` → clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes** → `ControleurMenu` → **Sélectionner** → `BP_ControleurMenu`. Ouvrir → **Class Defaults** → *Menu* → **Classe Widget Menu** = `WBP_MenuPrincipal`. **Compiler**, **Enregistrer**.
2. Clic droit → **Classe Blueprint** → bouton **Game Mode Base** (section *Classes courantes*) → `BP_GameModeMenu`. Ouvrir → **Class Defaults** → *Classes* : **Player Controller Class** = `BP_ControleurMenu` ; **Default Pawn Class** = **Aucun (None)** ; *HUD Class* laissé à `HUD`. **Compiler**, **Enregistrer**. Voir [Game Mode](#notion-game-mode).

#### 4.4 Niveau du menu (procédure D)
1. **Fichier → Nouveau niveau (New Level)** → **Niveau vide (Empty Level)** → **Créer**. (Pas *Basique* ni *Open World* : le menu n'a besoin ni de sol, ni de lumière, ni de World Partition ; on ne voit que le widget, sur fond noir.)
2. **Fichier → Enregistrer le niveau sous (Save Current Level As)** → `Content/Nettoyeur/Maps/` → nom `L_MenuPrincipal` → **Enregistrer**.
3. **Fenêtre → Paramètres du monde (Window → World Settings)** → catégorie *Game Mode* → **GameMode Override** = `BP_GameModeMenu`. **Ctrl+S**.
4. Revenir sur le niveau de travail : **Fichier → Ouvrir le niveau** → `Content/FirstPerson/Lvl_FirstPerson`.

#### 4.5 Data Asset de mission (procédure E)
Voir [Data Asset](gameplay-cpp.md#notion-data-asset).
1. `Content/Nettoyeur/Mission/` → clic droit → **Divers (Miscellaneous)** → **Data Asset** → `MissionDataAsset` → **Sélectionner** → `DA_Mission_Maison`.
2. Ouvrir → **Détails** :

   | Champ (catégorie) | Valeur |
   |---|---|
   | Nom Mission (Mission) | `Mission 1 — La maison` |
   | Briefing (Mission) | `Un appel anonyme. Une maison, une victime, et pas beaucoup de temps avant que la police ne fasse sa ronde. Fais disparaître les traces.` |
   | Objectifs (Mission) | bouton **+** quatre fois : [0] `Nettoyer le sang`, [1] `Effacer les empreintes`, [2] `Ne rien laisser derrière soi`, [3] `Partir avant la police` |
   | Duree Nettoyage (Mission \| Regles) | `480` (s = 8 min) |
   | Seuil Reussite (Mission \| Regles) | `25` |
   | Niveau Menu (Mission \| Niveaux) | `L_MenuPrincipal` |
3. **Enregistrer**. (Le *Niveau Menu* ne peut être choisi qu'**après** l'étape 4.4, puisque le niveau doit exister.)

#### 4.6 Project Settings (procédure F)
**Modifier → Paramètres du projet (Edit → Project Settings)** → *Projet* → **Cartes et modes (Maps & Modes)** → *Default Maps* → **Game Default Map** = `L_MenuPrincipal`. **Editor Startup Map : ne pas toucher** (reste `Lvl_FirstPerson`). Les Project Settings s'enregistrent tout seuls dans `Config/DefaultEngine.ini` (vérifier la ligne `GameDefaultMap=/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal`).

#### 4.7 Blueprints du tableau et du bouton (procédure G)
1. Clic droit → **Classe Blueprint** → **Toutes les classes** → `TableauObjectifs` → `BP_TableauObjectifs`. Ouvrir → panneau **Composants** → sélectionner **Ecran** → **Détails** → *Interface utilisateur (User Interface)* → **Widget Class** = `WBP_Tableau`. Vérifié sans changer : *Space* = **World**, *Draw Size* = **1000 × 700**, position relative X = 3,5 (juste devant la planche), échelle 0,2 (l'écran mesure donc 200 × 140 cm) ; *Panneau* = cube aplati 5 × 210 × 150 cm. **Compiler**, **Enregistrer**. Voir [UWidgetComponent](gameplay-cpp.md#notion-widgetcomponent).
2. Clic droit → **Classe Blueprint** → `BoutonEchapper` → `BP_BoutonEchapper`. Ouvrir → composant **MeshBouton** (cylindre du moteur) → **Détails** → *Transformation* → **Échelle** = (0,3 ; 0,3 ; 0,1) → disque de 30 cm de diamètre et 10 cm d'épaisseur ; *Matériaux* → **Élément 0** = `BasicShapeMaterial`. **Class Defaults** → *Bouton* → **Texte Prompt** = « E : S'échapper » (valeur par défaut, vérifiée). Composant **ProfilInteractions** → *Allowed Interactions* = [**Utiliser**] (vérifié, mis par le C++). **Compiler**, **Enregistrer**.

#### 4.8 `BP_FirstPersonCharacter` (procédure H)
Ouvrir `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → **Class Defaults** → **Détails** :
- *Mission | Entrees* → **Action Utiliser** = `IA_Essuyer` (aucune Input Action créée : la même touche E sert, la cible visée décide — D026) ;
- *Mission | Interface* → **Classe Widget Hud Mission** = `WBP_HudMission`, **Classe Widget Resultat** = `WBP_Resultat`.
**Compiler** (aucune erreur, aucun avertissement), **Enregistrer**. **Graphe non touché.**

#### 4.9 `WBP_Interaction` (procédure I)
Ouvrir `Content/Nettoyeur/WBP_Interaction` → **Class Defaults** → *Interaction | Prompt* → **Textes Interactions** : la ligne **Utiliser** → « E : Utiliser » était **déjà là** (valeur par défaut du C++, contrairement à la ligne Ramasser de T006). Valeur réécrite à l'identique pour qu'elle soit enregistrée dans l'asset. **Compiler**, **Enregistrer**. Le bouton affiche de toute façon son propre texte « E : S'échapper ».

#### 4.10 `Lvl_FirstPerson` (procédure J)
Repères relevés dans le niveau : *Player Start* en (0, 0, 302), regard vers **+X** ; plateforme ronde (cylindre aplati, rayon 350 cm) dont le dessus est à **z = 205** ; les trois outils en x = 250 ; tache 1 en (150, 0).
1. Panneau **Placer des acteurs (Place Actors)** → chercher « Config Mission » → glisser dans le niveau → **Détails** → *Transformation* → Position (−100 ; 0 ; 260) (sans importance, acteur invisible) ; *Mission* → **Mission** = `DA_Mission_Maison`. Libellé dans l'Outliner : `ConfigMission`. **Un seul** dans le niveau.
2. Glisser `BP_TableauObjectifs` (Navigateur de contenu → vue) → Position (**320 ; 0 ; 360**), Rotation Z (lacet) = **180**. Le centre est à 155 cm au-dessus de la plateforme, la planche va de 80 à 230 cm. Rotation 180 : la face avant (axe X, flèche rouge) regarde vers −X, donc vers le joueur qui apparaît en (0, 0) et regarde +X : le tableau est **droit devant au spawn**, derrière les outils.
3. **Socle du bouton** (choix de l'agent : la fiche dit « sur un socle ou un mur », la plateforme n'a pas de mur proche) : **Placer des acteurs** → *Formes de base (Basic)* → **Cube** → glisser → libellé `SM_SocleBouton` ; Position (**200 ; −180 ; 252,5**), Échelle (**0,4 ; 0,4 ; 0,95**) → colonne de 40 × 40 × 95 cm posée sur la plateforme (de 205 à 300) ; matériau `BasicShapeMaterial`.
4. Glisser `BP_BoutonEchapper` → Position (**200 ; −180 ; 305**), rotation nulle : le disque est posé à plat sur le socle, à **~1 m** au-dessus de la plateforme, un peu à droite du joueur (à ~2,7 m du spawn), visible dès le départ.
5. **Fichier → Enregistrer tout (Save All, Ctrl+Maj+S)** : quatre nouveaux fichiers d'acteurs dans `__ExternalActors__`.

> **Piège — le pivot des formes de base est au centre.** Le cube du moteur a son origine au **centre** (pas en bas). Placé à z = 205 (le dessus de la plateforme), le socle était à moitié enterré. Correction : z = 205 + (hauteur / 2) = 205 + 47,5 = **252,5**. Même chose pour le cylindre du bouton (z = 300 + 5).

### 5. Compilation et tests
- **Compilation C++** : aucune (faite par l'orchestrateur, commit `f3c2ad3`).
- **Compilation des Blueprints** : `BP_ControleurMenu`, `BP_GameModeMenu`, `BP_TableauObjectifs`, `BP_BoutonEchapper`, `BP_FirstPersonCharacter`, `WBP_Interaction` → sans erreur ni avertissement. Les quatre WBP → « association de widget requise … non trouvée » (attendu, Concepteur vide, voir §4.2).
- **Test 1 — mission (PIE sur `Lvl_FirstPerson`)** : Jouer (PIE) → `Nettoyeur.Mission.Etat` → `Nettoyeur.Mission.Duree 20` → attendre la fin → `Nettoyeur.Mission.Etat` → arrêt du PIE.
  - Attendu : démarrage de la mission avec les valeurs du Data Asset ; fin du chrono → ronde simulée → `ECHEC`, `RondeTerminee`, 36,4 % (= 100 × (2×1 + 2×1) / 11) ; aucun Warning.
  - Obtenu (log `Saved/Logs/Nettoyeur.log`) :
    ```
    LogMission: Mission demarree : DA_Mission_Maison (Mission 1 — La maison), chrono 480 s, seuil 25.0 %
    LogMission: Phase de mission : Nettoyage
    LogMission: Mission : DA_Mission_Maison | Phase = Nettoyage | Chrono = 08:00 (479.6 s restantes sur 480) | Seuil = 25.0 %
    LogMission:   Score de detection (risque, toutes les preuves actives) = 100.0 % | Score vu par la police = 0.0 % | Total = 11.00
    LogMission: Chrono regle a 20 s.
    LogMission: Fin du chrono : la police arrive.
    LogMission: Phase de mission : Ronde
    LogMission: Ronde simulee : 2 preuve(s) vue(s) par la police.
    LogMission: Phase de mission : Resultat
    LogMission:   Resultat : ECHEC | Raison = RondeTerminee | Score final = 36.4 % (seuil 25.0 %) | Vues = 2 | Restantes = 1 | Traitees = 0 | Traces du joueur = 0 | Temps utilise = 23.3 s
    ```
    **Conforme.** Aucun Warning ni Error du jeu pendant la session (ni `ActionUtiliser`, ni `ClasseWidgetResultat`, ni `NiveauMenu`). Écran de résultat, HUD et tableau **non vérifiables visuellement** : Concepteurs vides.
- **Test 2 — menu (PIE sur `L_MenuPrincipal`)** : log `Game class is 'BP_GameModeMenu_C'` ; lecture de l'état (sans rien modifier) : PlayerController = `BP_ControleurMenu_C`, curseur visible, **aucun pion**, un widget `WBP_MenuPrincipal_C` à l'écran (vide). Aucun Warning. Retour sur `Lvl_FirstPerson` ensuite.
- Non testés (relèvent des gestes du développeur puis de la QA) : affichage du chrono, du tableau, de l'écran de résultat ; boutons Jouer / Quitter / Retour au menu ; E sur le bouton ; Standalone.

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers en attente : voir §1 ; tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** procédure A à J, sauf le **contenu des Concepteurs** des quatre WBP (B).
- **Gestes du développeur** (fiche, section « Gestes du développeur ») : **G1** `WBP_HudMission`, **G2** `WBP_Tableau`, **G3** `WBP_Resultat`, **G4** `WBP_MenuPrincipal`, **K** retrait du faux « Mission terminée ». Puis contrôle rapide **G5**.
- Écart à la fiche : ajout de `SM_SocleBouton` (cube du moteur) sous le bouton, pour qu'il ne flotte pas.
- **Reprise après interruption (limite d'usage)** : l'éditeur n'était plus joignable par le MCP ; l'état a été vérifié **sur disque** : les 9 assets de `Content/Nettoyeur/Mission/`, `L_MenuPrincipal.umap` (référence `BP_GameModeMenu`), les 4 fichiers d'acteurs, et les références enregistrées (`DA_Mission_Maison` → `L_MenuPrincipal`, `BP_FirstPersonCharacter` → `IA_Essuyer`, `WBP_HudMission`, `WBP_Resultat`, `WBP_MenuPrincipal` → `Lvl_FirstPerson`, `BP_TableauObjectifs` → `WBP_Tableau`, `ConfigMission` → `DA_Mission_Maison`). Tout avait été enregistré avant l'interruption.
- Question pour l'orchestrateur : aucune.

### 8. Correspondance appel MCP → geste manuel
| Appel MCP (`ue_python` sauf mention) | Geste manuel équivalent |
|---|---|
| `EditorAssetLibrary.make_directory("/Game/Nettoyeur/Mission")` | Navigateur de contenu → clic droit → Nouveau dossier → `Mission` |
| `AssetTools.create_asset(..., WidgetBlueprint, WidgetBlueprintFactory(parent_class=...))` ×4 | Clic droit → Interface utilisateur → Widget Blueprint → Toutes les classes → classe C++ → Sélectionner |
| `get_default_object(WBP_MenuPrincipal_C).set_editor_property("niveau_mission", Lvl_FirstPerson)` | WBP_MenuPrincipal → Class Defaults → Menu → Niveau Mission |
| `create_asset(..., Blueprint, BlueprintFactory(parent_class=...))` ×4 | Clic droit → Classe Blueprint → (Toutes les classes) → parent |
| `set_editor_property("classe_widget_menu" / "player_controller_class" / "default_pawn_class")` sur les CDO | Class Defaults → Détails des Blueprints du menu |
| `CDO.ecran.set_editor_property("widget_class", WBP_Tableau_C)` | BP_TableauObjectifs → Composants → Ecran → Widget Class |
| `CDO.mesh_bouton` : `relative_scale3d`, `set_material(0, ...)` | BP_BoutonEchapper → Composants → MeshBouton → Échelle, Matériaux |
| `BlueprintEditorLibrary.compile_blueprint` puis `EditorAssetLibrary.save_asset` | bouton **Compiler** puis **Enregistrer** |
| `create_asset(..., DataAssetFactory(data_asset_class=MissionDataAsset))` + `set_editor_property` | Clic droit → Divers → Data Asset → MissionDataAsset ; remplir les Détails |
| `LevelEditorSubsystem.new_level(...)` puis `save_current_level()` | Fichier → Nouveau niveau → Niveau vide ; Enregistrer le niveau sous |
| `get_world_settings().set_editor_property("default_game_mode", ...)` | Paramètres du monde → GameMode Override |
| `GameMapsSettings.set_editor_property("game_default_map", ...)` + modification de la ligne dans `DefaultEngine.ini` | Paramètres du projet → Cartes et modes → Game Default Map |
| `CDO(BP_FirstPersonCharacter / WBP_Interaction).set_editor_property(...)` | Class Defaults → Détails (catégories Mission, Interaction \| Prompt) |
| `EditorActorSubsystem.spawn_actor_from_class(...)`, `set_actor_label`, `set_actor_location`, `set_actor_scale3d`, `set_editor_property("mission", ...)` | Glisser depuis Placer des acteurs / le Navigateur de contenu ; Détails → Transformation ; Détails → Mission |
| `EditorLoadingAndSavingUtils.save_dirty_packages(True, True)` | Fichier → Enregistrer tout (Ctrl+Maj+S) |
| `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()` | bouton **Jouer** / **Échap** (ou bouton Arrêter) |
| `ue_console_command("Nettoyeur.Mission.Etat")`, `"Nettoyeur.Mission.Duree 20"` | en PIE, touche **`** (console) → taper la commande → Entrée |

### 9. Pièges pour le fil pédagogique
- **Un Widget Blueprint « coquille » compile avec des messages, mais le jeu ne plante pas** : la liste « association requise non trouvée » est la liste des choses à faire dans le Concepteur ([notion](#notion-wbp-coquille)).
- **Le pivot des formes de base est au centre** : poser un cube « sur » un sol = z du sol + demi-hauteur (§4.10).
- **On ne peut choisir un niveau dans un champ que s'il existe** : créer `L_MenuPrincipal` avant de remplir *Niveau Menu* du Data Asset (ordre D avant E).
- **Game Default Map ≠ Editor Startup Map** : la première décide où démarre le **jeu**, la seconde ce que l'**éditeur** ouvre. On ne change que la première ; le bouton Jouer de l'éditeur (PIE) lance toujours le niveau **ouvert**, pas le menu ([notion](#notion-maps-modes-world-settings)).
- **(Script) Une référence de niveau (`TSoftObjectPtr<UWorld>`)** ne se règle pas en Python avec un simple chemin : il faut charger le niveau et passer l'objet. Dans l'éditeur, c'est un simple choix dans la liste.
- **(Script) Les Project Settings modifiés par Python ne sont pas écrits dans le `.ini`** : la valeur change en mémoire seulement ; l'agent a aussi modifié la ligne du fichier. Par la fenêtre Paramètres du projet, l'écriture est automatique.

<a id="notion-wbp-coquille"></a>
> **Notion nouvelle — Widget Blueprint « coquille » : associations requises manquantes**
> Quand on crée un Widget Blueprint dont la classe parente C++ déclare des éléments `BindWidget` ([notion](gameplay-cpp.md#notion-bindwidget)), son Concepteur est d'abord **vide**. Au bouton **Compiler**, le *Journal de compilation* liste « Une association de widget requise "TexteChrono" de type Text n'a pas été trouvée » pour chaque élément attendu : le nom **et** le type à créer. Tant que la liste n'est pas vide, le widget peut quand même être créé en jeu, mais les pointeurs C++ restent vides (`nullptr`) : notre code les teste avant de s'en servir (`if (TexteChrono)`), donc **rien ne s'affiche et rien ne plante**. On complète la coquille dans le Concepteur (Palette → Hiérarchie → renommer avec F2) jusqu'à ce que **Compiler** ne dise plus rien. (Ajoutée à `doc/notions.md`.)

---

## T006 — Outils et ceinture : Data Assets, Blueprints, entrées, prompt, barre, niveau (éditeur) — 2026-12-09

**Objectif :** donner au code de T006 son contenu : trois outils (éponge, serpillière, chiffon) en Data Assets et en Blueprints, le type de preuve « outil souillé », les compatibilités outil / preuve, les touches F, G et 1 à 4, les réglages du personnage, la ligne « F : Ramasser » du prompt, la barre `WBP_Ceinture` et les trois outils posés au départ du joueur (D024).
**Étape du GDD :** §6 (outils), §4.6 ; décisions D021, D022, D024.
**Branche :** `tache/T006-outils-inventaire` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `c1cb991`, éditeur ouvert.

> Les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`, `ue_console_command`). Chacune est retraduite en clics ci-dessous (procédure A à H de la fiche, qui fait foi) ; le §8 donne la correspondance « appel MCP → geste manuel ».
> **Deux gestes restent à faire par le développeur**, parce qu'ils ne sont pas scriptables proprement : **(1)** retirer le bloc molette du graphe de `BP_FirstPersonCharacter` (§4.5 b), **(2)** placer les trois éléments de `WBP_Ceinture` dans le Concepteur (§4.7 b). Voir §7.

### 1. Fichiers créés / modifiés
**Créés**
- `Content/Nettoyeur/Outils/` — dossier des outils.
- `Content/Nettoyeur/Outils/DA_Outil_Eponge.uasset`, `DA_Outil_Serpillere.uasset`, `DA_Outil_Chiffon.uasset` — Data Assets `ToolDataAsset` (nom, poids, efficacité, souillure).
- `Content/Nettoyeur/Outils/BP_Outil_Eponge.uasset`, `BP_Outil_Serpillere.uasset`, `BP_Outil_Chiffon.uasset` — Blueprints enfants de `Outil` (mesh de forme de base + Data Asset + position en main).
- `Content/Nettoyeur/Outils/WBP_Ceinture.uasset` — Widget Blueprint enfant de `WidgetCeinture`. **Concepteur encore vide** (voir §4.7 b).
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_OutilSouille.uasset` — type de preuve de l'outil taché de sang.
- `Content/Input/Actions/IA_RamasserOutil`, `IA_LacherOutil`, `IA_Emplacement1` à `IA_Emplacement4` (`.uasset`) — six Input Actions booléennes.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/C/J3/…`, `…/7/O6/…`, `…/5/VK/…` — les trois outils posés dans le niveau ([One File Per Actor](#notion-ofpa)).

**Modifiés**
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Sang`, `DA_TypePreuve_TracePas`, `DA_TypePreuve_Empreinte` — liste *Outils Compatibles* remplie.
- `Content/Input/IMC_Default.uasset` — 10 lignes de mapping ajoutées.
- `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` — Class Defaults *Outils | Entrees* et *Outils | Interface*. **Graphe non modifié.**
- `Content/Nettoyeur/WBP_Interaction.uasset` — ligne *Ramasser* de *Textes Interactions* enregistrée dans l'asset.
- `Content/FirstPerson/Lvl_FirstPerson.umap` — réenregistré par **Enregistrer le niveau** (2 octets de différence d'en-tête ; les acteurs sont dans les fichiers externes).

Tous ces fichiers passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T006).

### 3. Configuration
Aucun réglage de projet modifié.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`, aucun PIE en cours.
- Inventaire : aucun dossier `Outils`, aucun asset d'outil, aucune Input Action d'outil. Les classes `ToolDataAsset`, `Outil`, `WidgetCeinture` sont bien chargées (C++ compilé pris en compte).
- `IMC_Default` : **F** et **G** ne servaient à rien (lignes existantes : Espace, ZQSD, flèches, E, R, clics, molette).

#### 4.1 Data Assets des outils (procédure A)
Voir [Data Asset](gameplay-cpp.md#notion-data-asset).
1. **Navigateur de contenu (Content Browser)** → `Content/Nettoyeur/` → clic droit dans le vide → **Nouveau dossier (New Folder)** → `Outils` → double-clic pour entrer.
2. Clic droit → **Divers (Miscellaneous)** → **Data Asset** → dans la fenêtre, taper `ToolDataAsset`, le choisir → **Sélectionner (Select)** → nommer `DA_Outil_Eponge`. Recommencer pour `DA_Outil_Serpillere` et `DA_Outil_Chiffon`.
3. Ouvrir chacun (double-clic) → **Détails (Details)** :

   | Champ (catégorie) | `DA_Outil_Eponge` | `DA_Outil_Serpillere` | `DA_Outil_Chiffon` |
   |---|---|---|---|
   | Nom Affiche (Outil) | `Éponge` | `Serpillière` | `Chiffon` |
   | Icone (Outil) | vide | vide | vide |
   | Poids (Outil) | 0,3 | 2 | 0,2 |
   | Progression Par Essuyage (Outil \| Nettoyage) | 0,25 | 0,5 | 0,25 |
   | Devient Souille (Outil \| Souillure) | ✓ | ✓ | ☐ |
   | Type Preuve Souillure | `DA_TypePreuve_OutilSouille` | `DA_TypePreuve_OutilSouille` | vide (grisé) |
   | Intensite Souillure Par Essuyage | 0,25 | 0,25 | 0,25 (grisé, sans effet) |

   *Type Preuve Souillure* ne peut être choisi qu'**après** l'étape 4.3 (le DA n'existe pas encore) : revenir ici ensuite. Le champ est grisé tant que *Devient Souille* est décoché ([EditCondition](gameplay-cpp.md#notion-editcondition)).
4. **Enregistrer (Save)** (Ctrl+S) dans chaque fenêtre.

#### 4.2 Blueprints des outils (procédure B)
Voir [Blueprint enfant](#notion-blueprint-enfant), [Class Defaults](#notion-class-defaults), [composant hérité](#notion-composants-herites).
1. Dans `Content/Nettoyeur/Outils/` : clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes (All Classes)** → chercher `Outil` → **Sélectionner** → `BP_Outil_Eponge`. Double-clic pour l'ouvrir.
2. Panneau **Composants** → cliquer **MeshOutil** (racine héritée du C++) → **Détails** :
   - **Static Mesh** → *Static Mesh* = `Cube` (cocher **Afficher le contenu du moteur (Show Engine Content)** dans les options de la liste si besoin ; chemin `/Engine/BasicShapes/Cube`).
   - **Matériaux** → *Élément 0* = `BasicShapeMaterial` (`/Engine/BasicShapes/`).
   - **Transformation** → *Échelle (Scale)* = **(0,12 ; 0,08 ; 0,05)**.
   - **Physique** et **Collision** : ne rien toucher (*Simulate Physics* ✓ et préréglage *PhysicsActor*, déjà réglés par le C++ — vérifié).
3. Bouton **Class Defaults** → **Détails** → **Outil** → *Donnees Outil* = `DA_Outil_Eponge` ; **Outil | En main** → *Decalage En Main* = (45 ; 25 ; −25), *Rotation En Main* = (0 ; 0 ; 0).
4. **Compiler (Compile)** → **Enregistrer (Save)**.
5. Même méthode pour les deux autres :

   | | `BP_Outil_Eponge` | `BP_Outil_Serpillere` | `BP_Outil_Chiffon` |
   |---|---|---|---|
   | Static Mesh | `Cube` | `Cylinder` | `Cube` |
   | Échelle | (0,12 ; 0,08 ; 0,05) | (0,04 ; 0,04 ; 1,0) | (0,2 ; 0,2 ; 0,02) |
   | Taille réelle | 12 × 8 × 5 cm | Ø 4 cm × 100 cm | 20 × 20 × 2 cm |
   | Donnees Outil | `DA_Outil_Eponge` | `DA_Outil_Serpillere` | `DA_Outil_Chiffon` |
   | Decalage En Main | (45 ; 25 ; −25) | (70 ; 35 ; −45) | (45 ; 25 ; −25) |
   | Rotation En Main | (0 ; 0 ; 0) | Pitch (Y) = **−60** | (0 ; 0 ; 0) |

   Pourquoi ces échelles : les formes de base du moteur font **100 cm** de côté (le cylindre 100 cm de haut, 100 cm de diamètre) ; une échelle de 0,12 donne donc 12 cm. Ce sont des tailles d'objets réels tenus à une main (la serpillière : le manche seul), en attendant les meshes de la piste art.
6. Vérifié dans chaque BP : composant **ProfilInteractions** → *Allowed Interactions* = **[Ramasser]** (mis par le C++ ; ne pas l'enlever).

#### 4.3 Types de preuve (procédure C)
1. `Content/Nettoyeur/Preuves/Types/` → clic droit → **Divers** → **Data Asset** → `EvidenceTypeDataAsset` → `DA_TypePreuve_OutilSouille`. Ouvrir → **Détails** :
   - *Famille* = **Sang** ; *Nom Affiche* = `Outil souillé` ; *Description* = `Un outil de nettoyage taché de sang.` ;
   - *Gravite Par Defaut* = **3** ; *Visibilite* = **Directe** ;
   - *Classe A Apparaitre* = **vide** (« Aucun ») : cette preuve n'apparaît jamais seule, le C++ l'ajoute à l'outil lui-même (D022) ;
   - *Outils Compatibles* = **vide**.
   **Enregistrer**.
2. Revenir dans `DA_Outil_Eponge` et `DA_Outil_Serpillere` → *Type Preuve Souillure* = `DA_TypePreuve_OutilSouille` → **Enregistrer** (fait en 4.1).
3. Compatibilités : ouvrir chaque type → catégorie **Type de preuve | Outils** → *Outils Compatibles* → bouton **+** une fois par outil → choisir le DA dans la liste de chaque case :

   | Type de preuve | Case 0 | Case 1 |
   |---|---|---|
   | `DA_TypePreuve_Sang` | `DA_Outil_Eponge` | `DA_Outil_Serpillere` |
   | `DA_TypePreuve_TracePas` | `DA_Outil_Serpillere` | `DA_Outil_Eponge` |
   | `DA_TypePreuve_Empreinte` | `DA_Outil_Chiffon` | — |

   L'ordre compte : c'est l'ordre des noms dans le prompt « Il faut : Éponge ou Serpillière ». **Enregistrer** les trois.

#### 4.4 Entrées (procédure D)
Voir [Input Action et IMC](#notion-enhanced-input).
1. `Content/Input/Actions/` → clic droit → **Entrée (Input)** → **Action d'entrée (Input Action)** → `IA_RamasserOutil`. Ouvrir : *Value Type* = **Digital (bool)** (valeur par défaut), aucun *Trigger*, aucun *Modifier*. **Enregistrer**.
2. Idem : `IA_LacherOutil`, `IA_Emplacement1`, `IA_Emplacement2`, `IA_Emplacement3`, `IA_Emplacement4`.
3. Ouvrir `Content/Input/IMC_Default` → **Mappings** → bouton **+** (une ligne par touche) → choisir l'action dans la liste, puis cliquer l'icône clavier et appuyer sur la touche (ou la choisir dans la liste déroulante) :

   | Action | Touche(s) (nom dans la liste) |
   |---|---|
   | `IA_RamasserOutil` | **F** |
   | `IA_LacherOutil` | **G** |
   | `IA_Emplacement1` | **1** (`One`) **et** **&** (`Ampersand`) |
   | `IA_Emplacement2` | **2** (`Two`) **et** **é** (`E_AccentAigu`) |
   | `IA_Emplacement3` | **3** (`Three`) **et** **"** (`Quote`) |
   | `IA_Emplacement4` | **4** (`Four`) **et** **'** (`Apostrophe`) |

   Soit **10 lignes**, sans Trigger ni Modifier. La ligne `IA_PuissanceLancer` → *Mouse Wheel Axis* reste **inchangée**. **Enregistrer**. Voir la notion [touches AZERTY](#notion-touches-azerty) ci-dessous.

<a id="notion-touches-azerty"></a>
> **Notion nouvelle — Plusieurs touches pour une même action, et touches AZERTY dans Enhanced Input**
> Un **Input Mapping Context** peut contenir **plusieurs lignes pour la même Input Action** : chaque ligne relie une touche à l'action, et n'importe laquelle la déclenche. Le code (ou le graphe) n'écoute que l'action ; il ne sait pas quelle touche a servi.
> Sur un clavier **AZERTY**, la rangée du haut tapée sans Maj produit `&`, `é`, `"`, `'`… Unreal nomme alors la touche d'après **le caractère imprimé** : `Ampersand`, `E_AccentAigu`, `Quote`, `Apostrophe`, et **non** `One`, `Two`… C'est pourquoi chaque emplacement a deux lignes : `One` (QWERTY, pavé du haut avec Maj, ou clavier d'un autre joueur) et `Ampersand` (AZERTY sans Maj). Les lettres, elles, ne posent pas ce problème (`F`, `G`, `Z`, `Q` ont le même nom partout).
> Exemple : `IA_Emplacement2` ← `Two` **et** `E_AccentAigu` ; sur ton clavier, appuyer sur la touche « é/2 » sans Maj déclenche la ligne `E_AccentAigu`.

#### 4.5 `BP_FirstPersonCharacter` (procédure E)
**a) Class Defaults — fait.**
1. Ouvrir `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → bouton **Class Defaults** → **Détails** :
   - **Outils | Entrees** : *Action Ramasser Outil* = `IA_RamasserOutil` ; *Action Lacher Outil* = `IA_LacherOutil` ; *Actions Emplacements* → **+** quatre fois → cases 0 à 3 = `IA_Emplacement1`, `IA_Emplacement2`, `IA_Emplacement3`, `IA_Emplacement4` (dans cet ordre) ; *Action Molette* = `IA_PuissanceLancer`.
   - **Outils | Interface** : *Classe Widget Ceinture* = `WBP_Ceinture`.
2. Panneau **Composants** → composant hérité **Inventaire** : *Nombre Emplacements* 4, *Reduction Vitesse Max* 0,3, *Poids De Reference* 5, *Distance Lacher* 70 — valeurs du C++, **non modifiées**.
3. **Compiler** → **Enregistrer**.

**b) Graphe — À FAIRE PAR LE DÉVELOPPEUR : supprimer le bloc molette.**
Pourquoi ce n'est pas fait : les nœuds d'un graphe ne sont pas accessibles proprement par Python (on peut les lister, pas lire leur action ni les supprimer), et je n'ai pas piloté l'interface à l'écran. Tant que ce bloc reste, **un cran de molette, lancer armé, change la puissance de deux pas** (une fois par le C++ `UtiliserMolette`, une fois par le graphe) : c'est le test Q10 de la QA.
1. Ouvrir `BP_FirstPersonCharacter` → onglet **Event Graph**.
2. `Ctrl+F` → taper `IA_PuissanceLancer` → double-clic sur le résultat : la vue se centre sur le nœud rouge **EnhancedInputAction IA_PuissanceLancer**.
3. Clic sur ce nœud, puis `Ctrl`+clic sur le nœud **Ajuster Puissance Lancer** relié à sa broche d'exécution. S'il y a un nœud **Get Interaction Component** (ou la variable *Interaction Component*) relié **uniquement** à *Ajuster Puissance Lancer*, `Ctrl`+clic dessus aussi ; s'il part aussi vers un autre nœud, **le laisser**.
4. Touche **Suppr** : les nœuds et leurs fils disparaissent.
5. Ne toucher à aucun autre bloc (Grab, Lancer, Pull, Essuyer, déplacement, caméra).
6. **Compiler** (0 erreur, 0 avertissement) → **Enregistrer**. Une capture de la zone vide pour la QA est bienvenue.
Rien à ajouter : F, G, 1–4 et la molette sont branchés en C++ (`APersonnageNettoyeur::SetupPlayerInputComponent`, voir [entrées en C++](gameplay-cpp.md#notion-entrees-cpp)).

#### 4.6 `WBP_Interaction` (procédure F)
1. Ouvrir `Content/Nettoyeur/WBP_Interaction` → onglet **Graphe** → bouton **Class Defaults** → **Interaction | Prompt** → *Textes Interactions*.
2. Constat : la ligne **Ramasser → `F : Ramasser`** était **déjà affichée** (valeur venue du C++, la table de ce Blueprint n'avait pas été surchargée). Je l'ai quand même **saisie dans l'asset** (même texte) pour qu'elle y soit écrite noir sur blanc — geste manuel : si la ligne manque, **+** → clé **Ramasser**, valeur `F : Ramasser`.
3. *Texte Outil Requis* = `Il faut : {Outils}` (valeur C++, inchangée ; `{Outils}` doit rester tel quel).
4. **Compiler** → **Enregistrer**. Contrôle : le fichier `.uasset` contient bien le texte `F : Ramasser`.

#### 4.7 `WBP_Ceinture` (procédure G)
**a) Création — fait.**
1. `Content/Nettoyeur/Outils/` → clic droit → **Interface utilisateur (User Interface)** → **Widget Blueprint** → **Toutes les classes** → `WidgetCeinture` → **Sélectionner** → `WBP_Ceinture`. (Autre chemin : créer un *User Widget*, puis **Graphe → Paramètres de classe (Class Settings) → Classe parente (Parent Class)** = `WidgetCeinture`.) Voir la notion [Widget Blueprint enfant d'une classe C++](#notion-widget-parent-cpp).
2. **Class Defaults → Ceinture** : valeurs du C++ conservées (*Taille Case* 64, *Ecart Cases* 6, *Taille Police* 10, *Format Poids* `Poids : {Poids} kg`, *Duree Message* 2,5).
3. **Compiler** → **Enregistrer**.

**b) Concepteur — À FAIRE PAR LE DÉVELOPPEUR.** L'arbre de widgets du Concepteur n'est pas modifiable par Python (la racine de l'arbre n'est pas exposée). Sans ces trois éléments, le jeu marche mais **la barre est invisible** (les liaisons sont facultatives, donc aucun message d'erreur).
1. Ouvrir `WBP_Ceinture` → onglet **Concepteur (Designer)**.
2. **Palette** → glisser un **Canvas Panel** dans la **Hiérarchie** (il devient la racine). Le sélectionner → **Détails** → *Visibility* = **Not Hit-Testable (Self & All Children)** (la barre ne capte pas la souris).
3. Glisser un **Horizontal Box** sur le Canvas Panel → en haut des **Détails**, le renommer **`BoiteCases`** (nom exact, sensible à la casse) :
   - *Anchors* (Ancres) → le préréglage **en bas au centre** ;
   - *Position X* = 0, *Position Y* = −20 ; *Alignment* = (0,5 ; 1,0) ; *Size To Content* ✓.
   - Le laisser **vide** : le C++ y crée une case par emplacement au lancement.
4. Glisser un **Text** sur le Canvas → renommer **`TextePoids`** → mêmes ancres, *Position X* 0, *Position Y* = −100, *Alignment* (0,5 ; 1,0), *Size To Content* ✓, *Font → Size* = 14.
5. Glisser un **Text** → renommer **`TexteMessage`** → mêmes ancres, *Position X* 0, *Position Y* = −130, *Alignment* (0,5 ; 1,0), *Size To Content* ✓, *Color and Opacity* = orange (ex. R 1, G 0,5, B 0), *Font → Size* = 16. (Le C++ le cache au démarrage.)
6. Vérifier que les trois éléments ont **Is Variable** ✓ (case à côté du nom, en haut des Détails).
7. **Compiler** : le **Résultat de la compilation (Compiler Results)** ne doit rien dire sur « BindWidget ». Puis **Enregistrer**.
8. Contrôle : **Jouer** → en bas de l'écran, 4 cases numérotées 1 à 4 et `Poids : 0,0 kg`.

<a id="notion-widget-parent-cpp"></a>
> **Notion nouvelle — Widget Blueprint enfant d'une classe C++ (liaison par le nom)**
> Comme un Blueprint d'acteur peut hériter d'une classe C++ ([Blueprint enfant](#notion-blueprint-enfant)), un **Widget Blueprint** peut avoir pour **classe parente** une classe C++ dérivée de `UUserWidget` (ici `UWidgetCeinture`). Le C++ apporte la logique (écouter l'inventaire, construire les cases) ; le Widget Blueprint apporte la **mise en page** faite à la souris dans le Concepteur.
> Le lien entre les deux se fait **par le nom** : une variable C++ marquée [`BindWidget` / `BindWidgetOptional`](gameplay-cpp.md#notion-bindwidget) nommée `BoiteCases` est remplie avec l'élément du Concepteur qui porte **exactement** ce nom et ce type (ici un *Horizontal Box*). Une faute de frappe (`Boitecases`) = pas de liaison. Avec `BindWidget`, la compilation échoue ; avec `BindWidgetOptional` (notre cas), elle réussit et l'élément est simplement ignoré — d'où une barre invisible sans message.
> On choisit la classe parente à la création (**Toutes les classes**) ou après coup dans **Graphe → Paramètres de classe → Classe parente**.

#### 4.8 `Lvl_FirstPerson` (procédure H)
1. Le **Player Start** est en (0 ; 0 ; 302) et regarde vers +X ; le sol est à Z = 210 (vérifié). Les deux taches de sang sont en (150 ; 0) et (−60 ; −150).
2. Glisser depuis le Content Browser dans le viewport, puis régler **Détails → Transformation** :

   | Acteur (libellé) | Position (X ; Y ; Z) | Rotation |
   |---|---|---|
   | `BP_Outil_Eponge` | (250 ; −50 ; 213) | (0 ; 0 ; 0) |
   | `BP_Outil_Serpillere` | (250 ; 0 ; 212,5) | Pitch (Y) = **90** (couchée, manche dans l'axe X) |
   | `BP_Outil_Chiffon` | (250 ; 50 ; 211,5) | (0 ; 0 ; 0) |

   Soit 2,5 m devant le joueur, 50 cm d'écart, posés juste au-dessus du sol (la physique les fait tomber de quelques millimètres). La serpillière est couchée pour ne pas tomber au lancement ; la placer debout la ferait basculer.
3. **Fichier → Enregistrer le niveau** (Ctrl+S). Trois nouveaux fichiers d'acteurs apparaissent dans `__ExternalActors__` ([One File Per Actor](#notion-ofpa)).

### 5. Compilation et tests
- Compilation C++ : aucune (déjà faite, `c1cb991`). Blueprints : chaque BP, le WBP et le personnage compilés sans erreur.
- **Contrôle rapide (PIE)** — procédure : **Jouer** (Play) dans `Lvl_FirstPerson` ; console (touche `²` / `` ` ``) :
  1. `Nettoyeur.Inventaire` → attendu 0/4, poids 0, vitesse = base. **Obtenu :** `Inventaire : 0/4 emplacement(s) | En main = rien | Poids = 0.00 kg (reference 5.00 kg) | Vitesse = 600.0 cm/s (base 600.0, reduction 0.0 %)`, 4 lignes `(vide)`.
  2. `Nettoyeur.TestDonnerOutil /Game/Nettoyeur/Outils/BP_Outil_Eponge` → **Obtenu :** `Outil ramasse : BP_Outil_Eponge_C_0 dans l'emplacement 1.`
  3. `Nettoyeur.Inventaire` → **Obtenu :** `1/4 … Poids = 0.30 kg … Vitesse = 589.2 cm/s (base 600.0, reduction 1.8 %)` et `[1] … (Éponge) 0.30 kg Souillure=non`. Calcul attendu : 600 × (1 − 0,3 × 0,3/5) = 600 × 0,982 = **589,2** ✓.
  4. Lecture (sans rien modifier) des outils du monde PIE : les trois outils posés sont bien **Au sol** à leur place, avec le bon Data Asset ; la serpillière a roulé de 5 cm (cylindre couché), sans conséquence.
  5. Arrêt du PIE (**Stop** / Échap).
- **Log** (`Saved/Logs/Nettoyeur.log`, depuis le lancement du PIE) : **aucune ligne Warning ni Error**.
- **Non testé ici** (rôle de la QA, et dépend des deux gestes manuels) : F / G / 1–4 / molette au clavier, affichage de la barre, nettoyage filtré, souillure.

### 6. Git
- Branche `tache/T006-outils-inventaire`, **aucun commit** (consigne de l'orchestrateur). Fichiers listés au §1, tous en LFS.

### 7. Résultat et points ouverts
- **Fait :** procédures A, B, C, D, E.1–E.2 (Class Defaults), F, G.1 (création), H ; contrôle PIE OK.
- **À faire par le développeur (avant la QA) :**
  1. **§4.5 b** — supprimer le bloc *IA_PuissanceLancer → Ajuster Puissance Lancer* du graphe de `BP_FirstPersonCharacter`, Compiler, Enregistrer.
  2. **§4.7 b** — placer `BoiteCases`, `TextePoids`, `TexteMessage` dans le Concepteur de `WBP_Ceinture`, Compiler, Enregistrer.
- **À vérifier en jeu :** les touches AZERTY (`&`, `é`, `"`, `'`) déclenchent bien les emplacements (test Q2/Q3) ; la position en main de la serpillière (valeurs de départ, à ajuster à l'œil).
- **Remarque :** le log nomme l'outil donné par la console `BP_Outil_Eponge_C_0` puis `BP_Outil_Eponge0` (nom interne puis libellé) : sans conséquence, signalé à `gameplay-cpp` pour cohérence des messages.
- **Pièges rencontrés (fil pédagogique) :**
  - Le nom Python d'un booléen C++ `bDevientSouille` est `devient_souille` (le `b` disparaît) ; dans l'éditeur, il s'affiche *Devient Souille*.
  - Les tailles des formes de base : 100 cm → échelle 0,12 = 12 cm.
  - Sur clavier AZERTY, « 1 » n'est pas la touche `One` mais `Ampersand`.
  - Une table (*Map*) héritée du C++ peut déjà contenir la nouvelle ligne si le Blueprint ne l'a jamais surchargée : regarder avant d'ajouter.
  - Un Widget Blueprint aux liaisons **facultatives** compile sans erreur même vide : « ça compile » ne veut pas dire « ça s'affiche ».
  - Ce qui ne se scripte pas proprement (nœuds d'un graphe, arbre du Concepteur) se fait à la main.

### 8. Correspondance appels MCP → gestes manuels
| Appel MCP (résumé) | Ce que ça a fait | Geste manuel équivalent |
|---|---|---|
| `ue_status` | Vérifie la connexion à l'éditeur | — |
| `ue_python` : registre d'assets sur `/Game/Nettoyeur`, `/Game/Input`, `/Game/FirstPerson/Blueprints` | Inventaire de l'existant | Parcourir ces dossiers dans le Content Browser |
| `ue_python` : `AssetTools.create_asset` + `DataAssetFactory` (classe `EvidenceTypeDataAsset` / `ToolDataAsset`) | Crée les 4 Data Assets | §4.1 étape 2, §4.3 étape 1 |
| `ue_python` : `set_editor_property` sur les DA puis `save_asset` | Remplit nom, poids, efficacité, souillure, famille, gravité, compatibilités | §4.1 étape 3, §4.3 ; Ctrl+S |
| `ue_python` : `create_asset` + `BlueprintFactory` (parent `Outil`) ; propriétés du **Class Default Object** et de son composant `MeshOutil` ; `compile_blueprint` ; `save_asset` | Crée et règle les 3 `BP_Outil_*` | §4.2 (Composants → MeshOutil ; Class Defaults ; Compiler ; Enregistrer) |
| `ue_python` : `create_asset` + `InputAction_Factory` ; `value_type` = Boolean | Crée les 6 IA | §4.4 étapes 1–2 |
| `ue_python` : `IMC_Default.map_key(action, touche)` ×10 | Ajoute les lignes de mapping | §4.4 étape 3 (+, action, touche) |
| `ue_python` : propriétés du CDO de `BP_FirstPersonCharacter` ; compile ; save | Règle les entrées et la classe de la barre | §4.5 a |
| `ue_python` : lecture des nœuds de l'Event Graph | Liste les nœuds ; impossible de lire leur action ou de les supprimer | → geste manuel §4.5 b |
| `ue_python` : `textes_interactions[Ramasser]` sur le CDO de `WBP_Interaction` | Écrit la ligne dans l'asset | §4.6 |
| `ue_python` : `create_asset` + `WidgetBlueprintFactory` (parent `WidgetCeinture`) ; compile ; save | Crée `WBP_Ceinture` | §4.7 a |
| `ue_python` : `line_trace_single` vers le bas en (250 ; y) | Mesure la hauteur du sol (Z = 210) | Regarder la position Z du sol dans les Détails / poser l'objet avec **Fin** (End) pour le coller au sol |
| `ue_python` : `EditorActorSubsystem.spawn_actor_from_class` ×3 ; `save_current_level` | Pose les 3 outils, enregistre le niveau | §4.8 (glisser-déposer, Transformation, Ctrl+S) |
| `ue_python` : `editor_request_begin_play` / `editor_request_end_play` | Lance / arrête le PIE | Boutons **Jouer** / **Arrêter** |
| `ue_console_command` : `Nettoyeur.Inventaire`, `Nettoyeur.TestDonnerOutil …` | Commandes de test | Console en jeu (touche `²`) |
| `ue_python` : lecture des outils du monde PIE (`get_all_actors_of_class`, lecture seule) | Vérifie position, état, Data Asset | Pendant le jeu : **Éjecter (F8)** puis sélectionner l'acteur dans l'Organiseur |

---

## T005 — Types de preuve en données : Data Assets et câblage (éditeur) — 2026-12-09

**Objectif :** créer les trois types de preuve (Data Assets de classe `EvidenceTypeDataAsset`), faire pointer `BP_PreuveNettoyable` (donc `BP_TacheSang`) vers le type Sang et le cube de test du niveau vers le type Empreinte, puis vérifier le score au lancement.
**Étape du GDD :** §5.2 (état / apparence), §5.5 (visibilité) ; `doc/design/catalogue-preuves.md` §3.
**Branche :** `tache/T005-types-preuve` (non changée, **aucun commit**, consigne de l'orchestrateur). C++ compilé au commit `1885270`, éditeur relancé.

> Toutes les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_python`, `ue_play`, `ue_console_command`). Chacune est retraduite en clics ci-dessous (procédure A à E de la fiche, qui fait foi) ; le §8 donne la correspondance « appel MCP → geste manuel ». Aucun graphe Blueprint n'a été touché.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Preuves/Types/` — **créé** — dossier des types de preuve.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Sang.uasset` — **créé** — Sang, gravité 2, Directe, classe à faire apparaître `BP_TacheSang`.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Empreinte.uasset` — **créé** — Empreinte, gravité 7, UV seulement, **sans** classe (cas de test « type sans classe »).
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas.uasset` — **créé** — Empreinte, gravité 3, Directe, classe `BP_PreuveNettoyable`.
- `Content/Nettoyeur/Preuves/BP_PreuveNettoyable.uasset` — **modifié** — `ComposantPreuve` → *Type Preuve* = `DA_TypePreuve_Sang`.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/4K/88L837GP1UXR8WCQRFDYHE.uasset` — **modifié** — le cube de test : *Type Preuve* = `DA_TypePreuve_Empreinte`, *Surcharger Gravite* décoché.
- `Content/Nettoyeur/Preuves/BP_TacheSang.uasset` et les deux taches du niveau (`…/2/O5/Q06XCKJ8NA3S08IO9BRZ87`, `…/B/NR/BA0071LCMCAM9FDEY149ZP`) — **réenregistrés sans changement de réglage**. L'éditeur les a marqués « modifiés » quand le défaut du parent a changé (voir la notion [propagation d'un défaut](#notion-propagation-defaut)). Une recherche du texte `DA_TypePreuve_Sang` dans ces trois fichiers ne trouve **rien** : ils ne stockent aucune surcharge et héritent du type de `BP_PreuveNettoyable`.
- Tous les `.uasset` passent par LFS (`git check-attr filter` → `lfs`). Le `.umap` n'est pas modifié ([One File Per Actor](#notion-ofpa)).

### 2. Implémentation du code
Aucune (code de `gameplay-cpp`, voir son journal, entrée T005).

### 3. Configuration
Aucun réglage de projet modifié.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- Niveau ouvert : `Lvl_FirstPerson`. Aucun PIE en cours.
- Inventaire : `Content/Nettoyeur/Preuves/` ne contenait que `BP_ObjetGrab_Test1`, `BP_ObjetPull_Test`, `BP_PreuveNettoyable`, `BP_TacheSang`. Aucun Data Asset de type de preuve n'existait.
- La classe `EvidenceTypeDataAsset` est bien chargée par l'éditeur (le C++ compilé est pris en compte).

#### 4.1 Créer les trois types de preuve (procédure A)
Voir [Data Asset](gameplay-cpp.md#notion-data-asset).
1. **Navigateur de contenu (Content Browser)** → dossier `Content/Nettoyeur/Preuves`. Clic droit dans le vide → **Nouveau dossier (New Folder)** → `Types`. Double-clic pour y entrer.
2. Clic droit dans le vide → **Divers (Miscellaneous)** → **Data Asset**. Dans **Choisir une classe pour l'instance de Data Asset (Pick Class For Data Asset Instance)**, taper `EvidenceTypeDataAsset`, la sélectionner → **Sélectionner (Select)**. Nommer `DA_TypePreuve_Sang`.
3. Double-clic sur l'asset. **Détails (Details)** → catégorie **Type de preuve** :

   | Champ | `DA_TypePreuve_Sang` | `DA_TypePreuve_Empreinte` | `DA_TypePreuve_TracePas` |
   |---|---|---|---|
   | Famille | Sang | Empreinte | Empreinte |
   | Nom Affiche | `Tache de sang` | `Empreinte digitale` | `Trace de pas` |
   | Description | `Sang au sol ou sur une surface. Se nettoie.` | `Empreinte laissée sur un objet. Visible à la lampe UV.` | `Trace de pas laissée par le nettoyeur.` |
   | Gravite Par Defaut | 2 | 7 | 3 |
   | Visibilite | Directe | UV seulement | Directe |
   | Creation en jeu → Classe A Apparaitre | `BP_TacheSang` | **(vide)** | `BP_PreuveNettoyable` |

   Pour **Classe A Apparaitre** : clic sur la liste déroulante, taper le nom du Blueprint, le choisir. Pour la laisser vide : ne rien choisir (« Aucun / None »).
4. **Enregistrer (Save)** (Ctrl+S) dans chaque fenêtre de Data Asset. Recommencer les étapes 2 à 4 pour les deux autres types.

Pourquoi le type Empreinte n'a pas de classe : aucun acteur « empreinte » n'existe encore, et ce cas sert au test QA « type sans classe → log clair, pas de crash ».

#### 4.2 `BP_PreuveNettoyable` → type Sang (procédure B)
1. Double-clic sur `Content/Nettoyeur/Preuves/BP_PreuveNettoyable`.
2. Panneau **Composants (Components)** → **ComposantPreuve** (hérité du C++).
3. **Détails** → catégorie **Preuve** → **Type Preuve** = `DA_TypePreuve_Sang`. **Surcharger Gravite** reste décoché. Valeurs affichées (grisées) : Type Sang, Nom Affiche « Tache de sang », Gravite 2, Visibilite Directe.
4. **Compiler (Compile)** puis **Enregistrer (Save)**.

#### 4.3 Vérifier `BP_TacheSang` (procédure C)
1. Double-clic sur `BP_TacheSang` → **Composants** → **ComposantPreuve** → **Détails** → **Preuve**.
2. Constaté : **Type Preuve** = `DA_TypePreuve_Sang`, **sans** flèche jaune ([valeur héritée](#notion-valeur-surchargee)) ; Type, Nom Affiche, Gravite, Visibilite = Sang / « Tache de sang » / 2 / Directe, sans surcharge. `BP_TacheSang` est bien enfant de `BP_PreuveNettoyable`. Rien à corriger. (Le fichier a été réenregistré par **Tout enregistrer**, sans surcharge, voir §1.)

#### 4.4 Le cube de test → type Empreinte (procédure D)
1. Dans `Lvl_FirstPerson`, **Organiseur (Outliner)** → clic sur **`BP_PreuveNettoyable`** (le cube en −40 / 220 / 210).
2. **Détails** → composant **ComposantPreuve** → **Preuve** :
   - **Surcharger Gravite** : décoché (il l'était déjà) ;
   - **Type Preuve** = `DA_TypePreuve_Empreinte`.
   Les champs grisés affichent alors Empreinte, « Empreinte digitale », 7, UV seulement.
3. Les deux taches (`BP_TacheSang_1`, `BP_TacheSang_2`) ont été contrôlées : Type Preuve = `DA_TypePreuve_Sang` hérité, Surcharger Gravite décoché, Gravite 2, Intensite 1, Etat Active, Cree Par Joueur / Decouverte décochés, Emplacement Scene. Aucune surcharge involontaire. Il n'y a pas d'autre preuve dans le niveau.

**Constat important (pas un problème, mais à connaître).** Juste après l'étape 4.2, avant de toucher au cube, ses anciennes valeurs de T004 (Empreinte / « Empreinte (test) » / 7) affichaient **Sang / « Tache de sang » / 2** dans les Détails, et l'éditeur avait marqué le cube et les deux taches comme modifiés. Explication : quand on change un défaut du Blueprint, l'éditeur **propage** la nouvelle valeur aux instances qui ne la surchargeaient pas ([propagation d'un défaut](#notion-propagation-defaut)). Le cube a donc reçu *Type Preuve* = Sang ; le composant, qui recopie le type dès qu'on change *Type Preuve* dans l'éditeur (affichage, voir D020), a remplacé ses champs par ceux du type Sang. Le fichier du cube n'a pas été enregistré dans cet état : l'étape 4.4 lui donne directement le type Empreinte, qui remplace de toute façon ces champs au lancement. Le nom affiché du cube devient « Empreinte digitale » (nom du DA), comme prévu par la fiche.

#### 4.5 Enregistrement
**Fichier → Tout enregistrer (File → Save All)**. Fichiers listés : `BP_TacheSang` et les trois acteurs (deux taches, le cube) ; les DA et `BP_PreuveNettoyable` avaient déjà été enregistrés. Après coup, plus aucun fichier modifié.

### 5. Compilation et tests
- Compilation : rien à compiler côté C++ (fait par l'orchestrateur). `BP_PreuveNettoyable` compilé sans erreur.
- **Contrôle rapide (procédure E)** : bouton **Jouer (Play)** (le MCP lance en mode *Simuler*, ce qui suffit : les preuves font leur BeginPlay et s'enregistrent). Console (touche `²`) : `Nettoyeur.ListePreuves`, puis `Nettoyeur.Score`. Puis **Arrêter (Stop)**, `Échap`.
  - Obtenu (Output Log, filtre **LogPreuves**) :
    ```
    Score de detection : 100.0 % (3 preuve(s)) | Total maximal = 11.00 dont gravite retiree = 0.00 (0 preuve(s) detruite(s))
    [0] BP_TacheSang_1 (Tache de sang) TypePreuve=DA_TypePreuve_Sang Famille=Sang Gravite=2.00 Intensite=1.00 Etat=Active Visibilite=Directe Origine=Crime Decouverte=non Emplacement=Scene Contribution=2.00/2.00
    [1] BP_TacheSang_2 (Tache de sang) TypePreuve=DA_TypePreuve_Sang Famille=Sang Gravite=2.00 ... Origine=Crime Decouverte=non Emplacement=Scene
    [2] BP_PreuveNettoyable (Empreinte digitale) TypePreuve=DA_TypePreuve_Empreinte Famille=Empreinte Gravite=7.00 Intensite=1.00 Etat=Active Visibilite=UVSeulement Origine=Crime Decouverte=non Emplacement=Scene Contribution=7.00/7.00
    ```
  - Attendu : score 100 %, valeurs venant des DA → **conforme**. Total = 11 (deux taches à 2 + le cube à 7), comme en T004 avec deux taches.
  - Log : aucun Warning ni Error du jeu pendant le PIE (seul un avertissement de dépréciation Python, venant de mon propre script de contrôle).
  - Consignes respectées : aucun Python branché sur un delegate, aucun `set_editor_property` pendant le PIE (seulement des commandes console).

### 6. Git
Aucun commit (consigne de l'orchestrateur). Fichiers à committer : voir §1.

### 7. Résultat et points ouverts
- Les trois types existent, `BP_PreuveNettoyable` / `BP_TacheSang` sont de type Sang, le cube est de type Empreinte, score 100 % au lancement.
- **Pour `qa` :** le niveau contient **deux** taches + le cube (total 11, pas 9 comme écrit dans la procédure de test de la fiche, qui suppose une seule tache). Valeurs à adapter : étape 4 (gravité Sang à 4) → total 15 ; étape 5 (cube surchargé à 5) → total 9 ; étape 7 → total 11 → 14.
- Les fichiers `BP_TacheSang` et des deux taches ont été réécrits sans changement de réglage (diff binaire seulement).

### 8. Ce que j'ai demandé au MCP Unreal → ce que ça a fait → équivalent manuel

| # | Appel MCP | Effet | Geste manuel |
|---|---|---|---|
| 1 | `ue_python` : lister les assets de `/Game/Nettoyeur/Preuves`, charger la classe `EvidenceTypeDataAsset` | Inventaire (§4.0) | Navigateur de contenu |
| 2 | `ue_python` : `make_directory`, puis `AssetTools.create_asset` avec une `DataAssetFactory` (classe `EvidenceTypeDataAsset`) ×3, `set_editor_property` des six champs, `save_loaded_asset` | 3 DA créés et enregistrés | §4.1 |
| 3 | `ue_python` : sur le CDO de `BP_PreuveNettoyable_C`, composant `ComposantPreuve` : `modify()`, `type_preuve = DA_TypePreuve_Sang` ; `compile_blueprint`, `save_loaded_asset` | Défaut du Blueprint réglé, propagé aux enfants et instances | §4.2 |
| 4 | `ue_python` : relire le composant de preuve sur les CDO de `BP_PreuveNettoyable_C`, `BP_TacheSang_C` et sur les 3 acteurs du niveau | Contrôles §4.3, §4.4 | Détails de chaque Blueprint / acteur |
| 5 | `ue_python` : dans une transaction (annulable par `Ctrl+Z`), `surcharger_gravite = False`, `type_preuve = DA_TypePreuve_Empreinte` sur le composant du cube | Cube réglé | §4.4 |
| 6 | `ue_python` : `save_dirty_packages` | 4 fichiers écrits | Fichier → Tout enregistrer |
| 7 | `ue_play`, `ue_console_command` (`Nettoyeur.ListePreuves`, `Nettoyeur.Score`), puis `LevelEditorSubsystem.editor_request_end_play()` (l'outil `ue_stop_play` a échoué : fonction absente en 5.7) | Contrôle §5 | Jouer, console, Arrêter |
| 8 | Recherche du texte `DA_TypePreuve_…` dans les `.uasset` (shell) | Prouve l'absence de surcharge dans `BP_TacheSang` et les taches | Flèche jaune absente dans Détails |

### 9. Notion nouvelle (ajoutée à `doc/notions.md`)

<a id="notion-propagation-defaut"></a>
> **Notion nouvelle — Propagation d'un défaut aux enfants et aux instances**
> Quand tu modifies une valeur dans un Blueprint (ses **Class Defaults** ou un composant), l'éditeur la **recopie tout de suite** dans tous les Blueprints enfants et toutes les instances placées dans les niveaux **qui ne surchargeaient pas** ce champ ([valeur héritée ou surchargée](#notion-valeur-surchargee)). Ceux qui avaient une flèche jaune gardent leur valeur. Les fichiers touchés sont marqués modifiés (astérisque) et apparaissent dans **Tout enregistrer**, même si rien n'a changé dans leurs réglages propres.
> Exemple T005 : *Type Preuve* = `DA_TypePreuve_Sang` dans `BP_PreuveNettoyable` est apparu aussitôt dans `BP_TacheSang`, les deux taches et le cube. Pour le cube, le composant a en plus recopié les valeurs du type (code de `PostEditChangeProperty`), ce qui a remplacé ses anciennes surcharges d'instance de T004. Leçon : après avoir changé un défaut de Blueprint, **relis les instances qui avaient des réglages particuliers** avant d'enregistrer.

---

## T002b — Lancer visé : entrée molette, matériau de la trajectoire, objet de test (éditeur) — 2026-12-08

**Objectif :** brancher côté éditeur le lancer visé codé par `gameplay-cpp` : une action « puissance » sur la molette, un matériau transparent pour l'arc de trajectoire, et la caisse de test rapprochée du point d'apparition. Le graphe d'entrée du personnage est **décrit** pour que tu le montes toi-même.
**Étape du GDD :** §6.2 (lancer prévisible), §11 étape 3.
**Branche :** `tache/T002b-lancer-vise` (non changée, **aucun commit**, consigne de l'orchestrateur). Code compilé au commit `aeff390`.

> Toutes les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_status`, `ue_python`). Chacune est retraduite en clics ci-dessous ; le §8 donne la correspondance « appel MCP → geste manuel ». **Le graphe de `BP_FirstPersonCharacter` n'a pas été touché** (lu seulement).

### 1. Fichiers créés / modifiés
- `Content/Input/Actions/IA_PuissanceLancer.uasset` — **créé** — Input Action *Axis1D (float)* : la molette règle la puissance du lancer.
- `Content/Input/IMC_Default.uasset` — **modifié** — une ligne ajoutée (n° 16) : `IA_PuissanceLancer` ← **Mouse Wheel Axis**. Les 16 lignes existantes (0 à 15) sont inchangées.
- `Content/Nettoyeur/Materiaux/M_TrajectoireLancer.uasset` — **créé** — matériau translucide non éclairé, blanc bleuté, opacité 0,35, autorisé sur les Instanced Static Meshes.
- `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` — **modifié** — seulement le composant hérité **TrajectoireLancer** : *Materials → Element 0* = `M_TrajectoireLancer`. **Graphe non modifié.**
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/3/6N/8BSGYZCK9EMQ2EXLYF0DEW.uasset` — **modifié** — l'instance `BP_ObjetGrab_Test1` est déplacée près du point d'apparition (voir §4.5). Le `.umap` n'est pas modifié ([One File Per Actor](#notion-ofpa)).
- `doc/agents/editeur-contenu.md` (cette entrée), `doc/notions.md` (1 notion), `doc/taches/T002b-lancer-vise.md` (statut, procédure).
- Les deux nouveaux `.uasset` passent par LFS (`git check-attr filter` → `lfs`).

### 2. Implémentation du code
Aucune. Les fonctions utilisées (`BasculerModeLancer`, `AjusterPuissanceLancer(ValeurMolette)`, `ReleaseGrab`) et le composant `UTrajectoireLancerComponent` viennent de `gameplay-cpp` (entrée T002b).

### 3. Configuration
Aucune (pas de Project Settings ni de `.ini`).

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de modifier
- `ue_status` : un seul éditeur (*Nettoyeur*, 5.7.4), niveau `Lvl_FirstPerson`, **aucun asset « sale »** au départ.
- **`BP_FirstPersonCharacter` compile avec la nouvelle DLL** : ouvre-le → **Compiler** → coche verte, **Résultats du compilateur** vide ; dans le journal, une ligne `LogBlueprint: Compiling Blueprint …BP_FirstPersonCharacter` et aucune erreur ni avertissement `LogBlueprint`. La compilation ne l'a pas rendu « sale ».
- **Composant hérité `TrajectoireLancer` présent** : panneau **Composants** → `CollisionCylinder`, `Arrow`, `CharMoveComp`, `CharacterMesh0`, `PhysicsHandle`, `InteractionComponent`, **`TrajectoireLancer`** (classe *Trajectoire Lancer Component*). Ses **Détails** avant modification : *Static Mesh* = **Sphere** (`/Engine/BasicShapes/Sphere`), *Materials* vide, *Collision Presets* = **NoCollision**, *Cast Shadow* **décoché**. Conforme au C++. Voir [Composant hérité](#notion-composants-herites).
- `InteractionComponent` → **Détails → Interaction | Lancer vise** : Puissance Lancer **0,6**, Puissance Minimale **0,2**, Pas Molette **0,1** (valeurs du C++, non modifiées).
- **La molette est libre** : `IMC_Default` a 16 lignes (Espace, A manette, Z/Q/S/D, flèches, sticks, E, R, clic gauche, clic droit) et `IMC_MouseLook` une seule (`IA_MouseLook` ← *Mouse XY 2D-Axis*). Aucune n'utilise la molette.
- **Dossier des matériaux du projet** : `Content/Nettoyeur/Materiaux/` (`M_Mur`, `M_Sol`, `M_Tache`, `M_TacheSang`…). C'est là que va le nouveau matériau.

#### 4.1 Créer `IA_PuissanceLancer`
1. **Content Browser** → `Content/Input/Actions`.
2. Clic droit dans le vide → **Entrée (Input)** → **Action d'entrée (Input Action)** → nom **`IA_PuissanceLancer`**, Entrée.
3. Double-clic dessus → **Détails** → **Action** → **Type de valeur (Value Type)** = **Axis1D (float)**. Pas de *Triggers*, pas de *Modifiers*.
4. **Enregistrer** (`Ctrl+S`).

Pourquoi *Axis1D* : la molette n'est pas un bouton ; chaque cran donne une valeur **+1** (vers l'avant) ou **−1** (vers l'arrière) pendant une image. Le signe dit dans quel sens changer la puissance. Voir [Input Action Axis1D sur la molette](gameplay-cpp.md#notion-input-axis1d-molette).

#### 4.2 Mapper la molette dans `IMC_Default`
1. **Content Browser** → `Content/Input` → double-clic **`IMC_Default`**.
2. **+** à côté de **Mappings** → nouvelle ligne en bas.
3. Menu déroulant de la ligne → **`IA_PuissanceLancer`**.
4. Sélecteur de touche → déplie la liste → **Souris (Mouse)** → **Axe de la molette de la souris (Mouse Wheel Axis)** (ou clique l'icône clavier puis tourne la molette).
5. Aucun *Trigger* ni *Modifier*. **Enregistrer**.

Résultat relu : 17 lignes, la n° 16 = `IA_PuissanceLancer` ← `MouseWheelAxis`, 0 trigger, 0 modifier ; lignes 0 à 15 identiques à avant (IA_Lancer toujours sur clic droit).

#### 4.3 Créer `M_TrajectoireLancer`
1. **Content Browser** → `Content/Nettoyeur/Materiaux` → clic droit → **Matériau (Material)** → nom **`M_TrajectoireLancer`** → double-clic.
2. Clique dans le vide du graphe (sélectionne le nœud principal) → **Détails** :
   - **Material → Mode de fusion (Blend Mode)** = **Translucent** ;
   - **Material → Modèle d'ombrage (Shading Model)** = **Unlit** ;
   - **Utilisation (Usage)** → coche **Used with Instanced Static Meshes**.
3. Graphe :
   - maintiens **3** + clic gauche → nœud **Constant3Vector** ; dans ses Détails, **Constant** = **R 0,8 / G 0,9 / B 1,0** (blanc légèrement bleuté) ;
   - maintiens **1** + clic gauche → nœud **Constant** ; **Value** = **0,35** ;
   - fil : sortie du **Constant3Vector** → broche **Emissive Color** du nœud principal ;
   - fil : sortie du **Constant** → broche **Opacity** du nœud principal.
   (Avec *Unlit*, seules *Emissive Color* et *Opacity* sont actives : les autres broches sont grisées.)
4. **Appliquer (Apply)** puis **Enregistrer**.

Pourquoi ces réglages : voir la notion ci-dessous. Pas de paramètres ni d'instance : la couleur et l'opacité sont figées ; si `rendu` veut les régler plus tard, il transformera les deux constantes en paramètres (clic droit sur le nœud → *Convert to Parameter*) et fera une `MI_`.

<a id="notion-translucent-unlit-usage"></a>
> **Notion nouvelle — Matériau translucide non éclairé (Translucent + Unlit) et drapeaux d'utilisation (*Usage*)**
> - **Blend Mode = Translucent** : le pixel est **mélangé** avec ce qu'il y a derrière, selon **Opacity** (0 = invisible, 1 = opaque ; 0,35 = on voit surtout le décor à travers). Différent de *Masked* (pixel gardé ou jeté, voir [Blend Mode Masked](rendu.md#notion-masked-opacity-mask)). Coût : les objets translucides sont dessinés à part, après le reste ; à petite surface (des petites sphères) c'est négligeable.
> - **Shading Model = Unlit** : le matériau **ignore la lumière** ; sa couleur vient de **Emissive Color** telle quelle. Un indicateur d'interface (arc, viseur) doit rester lisible dans une pièce sombre : c'est pour ça qu'on ne l'éclaire pas.
> - **Usage (drapeaux d'utilisation)** : Unreal compile une version du shader **par type de mesh** qui utilise le matériau (static mesh, skeletal mesh, instances, particules, splines…). La case **Used with Instanced Static Meshes** demande la version « instances ». Sans elle, dans l'éditeur Unreal la coche souvent seul (et rend l'asset « sale ») ; dans un jeu empaqueté, il afficherait à la place le **matériau par défaut** (damier gris). On la coche donc à la création pour tout matériau posé sur un *Instanced Static Mesh* (voir [Instanced Static Mesh](gameplay-cpp.md#notion-instanced-static-mesh)).

#### 4.4 Assigner le matériau au composant `TrajectoireLancer`
1. Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` (onglet **Viewport** ou **Event Graph**, peu importe).
2. Panneau **Composants** → clique **TrajectoireLancer** (hérité).
3. **Détails** → **Matériaux (Materials)** → **Élément 0 (Element 0)** = **`M_TrajectoireLancer`** (menu déroulant, ou glisse l'asset depuis le Content Browser).
4. **Static Mesh** : laisse **Sphere**. Catégorie **Trajectoire** (Espacement Points 25, Taille Point 4, Taille Marqueur 30, Epaisseur Marqueur 1, Nombre Points Max 64) : **non modifiée**.
5. **Compiler** (coche verte, aucun message) → **Enregistrer**.

Pourquoi ici et pas dans le C++ : le C++ ne fixe que le mesh (moteur, toujours présent) ; le matériau est un asset du projet, donc une **surcharge** dans le Blueprint (flèche jaune à côté du champ, voir [Valeur héritée ou surchargée](#notion-valeur-surchargee)). Le composant n'a pas de propriété matériau à lui : on utilise le slot *Materials* standard de tout mesh.

Vérifié après enregistrement : le CDO du Blueprint relu donne `Materials = [M_TrajectoireLancer]`, *Static Mesh* = Sphere ; le `.uasset` enregistré contient bien la référence au matériau ; journal : compilation sans erreur ni avertissement.

#### 4.5 Rapprocher `BP_ObjetGrab_Test1` du point d'apparition
Constat : le seul objet saisissable et lançable du niveau était à **(−600, 1650, 1)**, au pied du muret nord, à environ **17 m** du `PlayerStart` (0, 0, 302). Pour les tests clavier et QA, je l'ai mis **sur la plateforme de départ**.
- Plateforme : `SM_Cylinder`, centre (0, 0), rayon **3,5 m**, dessus à **Z = 210**. Le joueur apparaît au centre, regard vers **+X**.
- Nouvelle position : **(200, −150, 211)**, rotation 0, échelle d'instance 1 (l'échelle 0,4 est dans le Blueprint). Le pivot de `SM_Cube` étant à un **coin de la base**, la caisse occupe X 200 → 240, Y −150 → −110, Z 211 → 251 : posée 1 cm au-dessus du sol, elle tombe dessus au lancement. En jeu, elle est **devant le joueur, légèrement à droite, à ~2,5 m**.
- Dégagement vérifié par des tirs de rayon verticaux sur toute l'emprise : seul le sol de la plateforme dessous. Distances : `BP_TacheSang_1` (150, 0) à ~1,1 m, `BP_TacheSang_2` (−60, −150) à 2,6 m, cube « Empreinte (test) » et `BP_ObjetPull_Test` (côté Y +) à plus de 3,5 m ; bord de la plateforme à ≥ 0,6 m.

À la main :
1. **Organiseur (Outliner)** → clique **`BP_ObjetGrab_Test1`**.
2. **Détails → Transformation → Emplacement** : X **−600 → 200**, Y **1650 → −150**, Z **1 → 211**. Rotation et échelle inchangées.
3. **Fichier → Enregistrer le niveau actuel** (`Ctrl+S`) : seul le fichier de cet acteur est écrit.

Conséquence : le test « le lancer contre un mur ne traverse pas » de T002 n'a plus de mur à 1,3 m ; pour le test **j** de la fiche, il suffit de porter la caisse jusqu'au muret nord (descendre la rampe nord) ou contre `SM_Cube13` (bloc à l'est de la plateforme).

#### 4.6 Objet Grab sans Launch : **aucun n'existe** — proposition (non faite)
Profils des acteurs du niveau : `BP_ObjetGrab_Test1` **[Grab, Launch]**, `BP_ObjetPull_Test` **[Pull]**, `BP_PreuveNettoyable` / `BP_TacheSang_1` / `BP_TacheSang_2` **[Wipe]**. Le critère « un objet sans `Launch` n'entre pas en mode lancer » (test **g**) n'est donc pas testable en l'état.
Proposition (à valider par l'orchestrateur) : **placer une 2e instance** de `BP_ObjetGrab_Test1` sur la plateforme, par exemple en **(200, 150, 211)** (symétrique de la première), libellé `BP_ObjetGrab_SansLancer`, et **sur l'instance seulement** : **Détails** → composant **InteractionProfile** → **Allowed Interactions** → supprimer l'élément **Lancer (Launch)** (laisser **Saisir (Grab)**). Aucun nouvel asset, aucun changement du Blueprint ; c'est une surcharge d'instance (flèche jaune). Alternative plus lourde : un Blueprint enfant `BP_ObjetGrab_SansLancer` — inutile tant qu'il ne sert qu'au test.

#### 4.7 Graphe de `BP_FirstPersonCharacter` — À FAIRE PAR TOI
Le graphe a été **lu** (export texte de l'Event Graph, équivalent de *Ctrl+A* puis *Ctrl+C* dans le graphe, voir [Copier des nœuds en texte](#notion-copier-noeuds-texte)), **pas modifié**. Positions relevées (coordonnées du graphe ; X vers la droite, Y vers le bas) :

| Bloc | Nœuds actuels | Position |
|---|---|---|
| **Lancer** | *EnhancedInputAction IA_Lancer* ; *Get InteractionComponent* ; *Launch* | (3632, −1296) ; (3984, −1424) ; (4176, −1296) — à droite du cadre de commentaire « Jump Input », juste **sous** le bloc *IA_Essuyer* (3648, −1584) |
| **Grab** | *EnhancedInputAction IA_Grab* ; *Release Grab* ; *Grab* ; *Get InteractionComponent* | (2864, −368) ; (3248, −368) ; (3328, −176) ; (2928, 16) — à droite du bloc *IA_Pull* (2112, −416) |

Câblage actuel relevé : *IA_Lancer* **Started → Launch** ; *Get InteractionComponent → Target* de *Launch*. *IA_Grab* **Started → Grab** ; **Completed → Release Grab** et **Canceled → Release Grab** ; *Get InteractionComponent* → Target de *Grab* et de *Release Grab*. Le bloc Grab est **déjà bon**.

Le plus simple pour trouver un bloc : **Ctrl+F** dans l'Event Graph → tape « IA_Lancer » → double-clic sur le résultat : la vue se centre sur le nœud.

**a) Bloc Lancer : remplacer *Launch* par *Basculer Mode Lancer***
1. **Ctrl+F** → « IA_Lancer » → double-clic sur le résultat.
2. Clique le nœud **Launch** (à droite de *IA_Lancer*) → **Suppr**. Les deux fils (Started → exec, Interaction Component → Target) disparaissent avec lui. La fonction C++ `Launch` reste disponible si on en a besoin un jour.
3. Tire un fil depuis la broche bleue **Interaction Component** du *Get InteractionComponent* (au-dessus, à gauche) et lâche dans le vide → tape **Basculer Mode Lancer** → choisis **Basculer Mode Lancer** (catégorie *Interaction | Lancer vise*). Le nœud est créé avec **Target** déjà relié.
4. Relie **Started** de *EnhancedInputAction IA_Lancer* → **exec (entrée)** de *Basculer Mode Lancer*.
5. Laisse *Triggered, Ongoing, Canceled, Completed, Action Value* libres. *Started* = une seule fois par appui : un appui entre dans le mode, l'appui suivant en sort.

**b) Bloc Puissance (nouveau) — pose-le à droite du bloc Lancer, vers (4500, −1300), zone vide**
1. Clic droit dans le vide → tape **IA_PuissanceLancer** → choisis **EnhancedInputAction IA_PuissanceLancer** (catégorie *Enhanced Action Events*). Sa broche **Action Value** est un **float** (vert clair), parce que l'action est Axis1D.
2. Panneau **Mon Blueprint (My Blueprint)** → section **Composants** → glisse **InteractionComponent** dans le graphe → **Get InteractionComponent** (ou réutilise celui du bloc Lancer : une sortie peut alimenter plusieurs nœuds).
3. Depuis la broche **Interaction Component** → lâche dans le vide → **Ajuster Puissance Lancer** (catégorie *Interaction | Lancer vise*) : Target relié.
4. Relie :
   - **Triggered** de *IA_PuissanceLancer* → **exec (entrée)** de *Ajuster Puissance Lancer* ;
   - **Action Value** de *IA_PuissanceLancer* → **Valeur Molette** de *Ajuster Puissance Lancer*.
5. Pourquoi *Triggered* et pas *Started* : chaque cran de molette est une impulsion d'une image ; *Triggered* tombe à chaque cran. Avec *Started*, deux crans rapides consécutifs peuvent n'être vus que comme un (l'action ne repasse pas par « relâché » entre eux). Voir [Sorties d'un nœud d'Input Action](#notion-evenements-input).

**c) Bloc Grab : seulement vérifier**
**Ctrl+F** → « IA_Grab » : **Completed** et **Canceled** de *IA_Grab* → exec de **Release Grab**, et **Target** de *Release Grab* ← *Get InteractionComponent*. C'est déjà le cas (relevé ci-dessus). C'est *Release Grab* qui lance l'objet quand le mode lancer est actif : rien à ajouter.

**d) Compiler (Compile)** → coche verte, **Résultats du compilateur** sans erreur ni avertissement → **Enregistrer (Save)**.

Ensuite, envoie une capture des blocs Lancer et Puissance (ou leur copie texte, *Ctrl+C* sur les nœuds) pour que `qa` vérifie les fils.

### 5. Compilation et tests
- C++ : compilé avant mon passage (commit `aeff390`), éditeur relancé avec la nouvelle DLL.
- `BP_FirstPersonCharacter` : 2 compilations (avant et après le matériau) sans erreur ni avertissement (`Saved/Logs/Nettoyeur.log`).
- Vérifié par lecture dans l'éditeur : `IA_PuissanceLancer` = Axis1D, 0 trigger, 0 modifier ; `IMC_Default` = 17 lignes, n° 16 molette ; `M_TrajectoireLancer` = Translucent / Unlit / Used with Instanced Static Meshes, Emissive ← Constant3Vector (0,8 ; 0,9 ; 1), Opacity ← Constant 0,35 ; composant `TrajectoireLancer` : Materials = [M_TrajectoireLancer], Sphere ; instance de la caisse en (200, −150, 211) ; plus aucun asset sale après enregistrement.
- **Test en jeu : non réalisé** : le graphe (§4.7) doit d'abord être monté par toi. Ensuite : **Jouer**, la caisse est devant à droite ; tenir clic gauche, clic droit → arc blanc bleuté transparent ; molette → l'arc s'allonge/raccourcit ; relâcher clic gauche → lancer. Liste complète dans la fiche (tests a à n).

### 6. Git
- Branche : `tache/T002b-lancer-vise` (active, non changée).
- Commits : **aucun** (consigne de l'orchestrateur). Nouveaux `.uasset` en LFS.

### 7. Résultat et points ouverts
- Fait (par outil, retraduit ci-dessus) : `IA_PuissanceLancer`, mapping molette, `M_TrajectoireLancer`, matériau sur `TrajectoireLancer`, caisse de test rapprochée.
- **Laissé au développeur** : graphe §4.7 (Lancer → Basculer Mode Lancer, bloc Puissance), Compile + Save.
- **Ouvert (orchestrateur)** : pas d'objet Grab sans Launch pour le test **g** ; proposition §4.6 (2e instance avec Launch retiré sur l'instance).
- Le test « mur proche » de T002 n'a plus de mur à côté de la caisse : porter la caisse vers un mur pour le test **j**.

### 8. Correspondance appels MCP → gestes manuels
| Appel MCP (`ue_python` sauf mention) | Geste manuel |
|---|---|
| `ue_status` | regarder le titre de la fenêtre et le niveau ouvert |
| `compile_blueprint` + lecture des composants du CDO | ouvrir le Blueprint → **Compiler** → panneau **Composants** → **Détails** |
| lecture de `IMC_Default` / `IMC_MouseLook` | ouvrir l'IMC et lire la liste **Mappings** |
| export T3D de l'Event Graph (lecture seule) | dans l'Event Graph, **Ctrl+A**, **Ctrl+C**, coller dans un éditeur de texte |
| `create_asset(InputAction)` + `value_type = AXIS1D` | §4.1 |
| `IMC_Default.map_key(IA_PuissanceLancer, MouseWheelAxis)` | §4.2 |
| `create_asset(Material)`, `blend_mode`, `shading_model`, `used_with_instanced_static_meshes`, `create_material_expression` ×2, `connect_material_property` ×2 | §4.3 |
| `TrajectoireLancer.override_materials = [M_TrajectoireLancer]` sur le CDO + compilation | §4.4 |
| `save_asset` ×4 | **Enregistrer** dans chaque éditeur d'asset |
| tirs de rayon (`line_trace_single`) pour le sol et le dégagement | regarder dans la fenêtre 3D, vue de dessus (**Haut**, `Alt+J`) |
| `set_actor_location(200, −150, 211)` + `save_packages` | §4.5 |

---

## T004 — Réglages des preuves pour le score (éditeur) — 2026-12-08

**Objectif :** vérifier que les Blueprints se chargent sans erreur avec le nouveau C++ (composant `ComposantPreuve`, variable `ProgressionNettoyage` supprimée) et préparer `Lvl_FirstPerson` pour le test du score : deux taches de sang (gravité 2) et un cube « Empreinte (test) » de gravité 7.
**Étape du GDD :** §11 étape 6, §5.4 (gravités), §6.3.
**Branche :** `tache/T004-nettoyage-preuves` (non changée, **aucun commit**, consigne de l'orchestrateur).

> Toutes les actions ont été faites dans l'éditeur **ouvert** par le MCP Unreal (`ue_status`, `ue_python` = Python exécuté dans l'éditeur). Chacune est retraduite en clics ; le tableau du §8 donne la correspondance « appel MCP → équivalent manuel ».

### 1. Fichiers créés / modifiés
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/4K/88L837GP1UXR8WCQRFDYHE.uasset` — **modifié** — l'acteur `BP_PreuveNettoyable` (le cube posé en −40, 220, 210) : son composant `ComposantPreuve` devient Type **Empreinte**, Nom Affiche **« Empreinte (test) »**, Gravite **7**. Fichier LFS (`git check-attr filter` → `lfs`). Voir [One File Per Actor](#notion-ofpa).
- `doc/agents/editeur-contenu.md` (cette entrée), `doc/notions.md` (1 notion), `doc/taches/T004-nettoyage-sur-preuves.md` (cases cochées, statut).
- **Non modifiés (vérifiés seulement) :** `BP_FirstPersonCharacter`, `WBP_Interaction`, `BP_PreuveNettoyable` (asset), `BP_TacheSang`, les acteurs `BP_TacheSang_1` et `BP_TacheSang_2`, le `.umap`.

### 2. Implémentation du code
Aucune (pas de C++). Le composant `ComposantPreuve` et `GetProgressionNettoyage()` viennent de `gameplay-cpp` (entrée T004).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- `ue_status` : un seul éditeur (*Nettoyeur*, 5.7.4), niveau ouvert `Lvl_FirstPerson`, **aucun asset « sale »** (non enregistré) au départ.
- L'éditeur tourne bien avec la **nouvelle DLL** : la classe C++ `PreuveNettoyable` expose `ComposantPreuve` et `GetProgressionNettoyage`, et **plus** de variable `ProgressionNettoyage`. À la main : ouvre `BP_PreuveNettoyable` → le panneau **Composants** montre `ComposantPreuve` sous `MeshPreuve` et `ProfilInteractions`.

#### 4.1 Chargement et compilation des 4 Blueprints (étape 0 de la consigne)
1. **Content Browser** → double-clic sur chacun de : `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter`, `Content/Nettoyeur/WBP_Interaction`, `Content/Nettoyeur/Preuves/BP_PreuveNettoyable`, `Content/Nettoyeur/Preuves/BP_TacheSang`.
2. Dans chaque éditeur : bouton **Compiler (Compile)** en haut à gauche → l'icône doit rester une **coche verte** ; le panneau **Résultats du compilateur (Compiler Results)** doit être vide.
3. Ferme sans enregistrer si rien n'a changé (l'astérisque `*` n'apparaît pas sur l'onglet).

**Résultat :** les 4 compilent **sans erreur ni avertissement** (journal `Saved/Logs/Nettoyeur.log` : quatre lignes `LogBlueprint: Compiling Blueprint …` et aucune ligne `Error`/`Warning` `LogBlueprint` ; les seules erreurs du journal depuis l'ouverture sont celles du démarrage de l'éditeur, sans rapport : DLL de profilage absentes, icônes VisionOS manquantes, `LogAutomationTest: Condition failed` du moteur). La compilation n'a rendu aucun asset « sale ».

**Recherche des usages de `ProgressionNettoyage` :** recherche du texte dans tous les `.uasset` de `Content/` → seul `BP_FirstPersonCharacter` le contient, et uniquement sous la forme **`OnProgressionNettoyageChanged`** (le delegate, toujours présent dans le C++) et de son Custom Event **`RecevoirProgressionNettoyage`** (le « Mission terminée », connu, dette n° 14). **Aucun nœud ne lisait la variable supprimée** ; `WBP_Interaction` ne la mentionne pas (le widget passe par le C++ `UWidgetInteraction`). Rien à réparer.
- À la main : dans chaque Blueprint, **Ctrl+Maj+F** (Rechercher dans tous les Blueprints / *Find in Blueprints*) → taper `ProgressionNettoyage` → on ne doit trouver que le *Bind Event to On Progression Nettoyage Changed* et l'événement `RecevoirProgressionNettoyage` de `BP_FirstPersonCharacter`. Un nœud qui lirait une variable disparue apparaîtrait en erreur (bandeau rouge « ERROR ») à la compilation.

#### 4.2 `BP_PreuveNettoyable` : vérifier le composant de preuve (point 1 de la fiche)
1. Ouvre `Content/Nettoyeur/Preuves/BP_PreuveNettoyable`.
2. Panneau **Composants (Components)** → clique **ComposantPreuve** (composant **hérité** du C++ : il ne peut pas être supprimé ni renommé, voir [Composant hérité](#notion-composants-herites)).
3. Panneau **Détails** → catégorie **Preuve** : lu **Type = Sang**, **Nom Affiche = « Tache de sang »**, **Gravite = 2**, **Intensite = 1**, **Etat = Active**. Ce sont les valeurs du C++ : **rien à changer**.
4. **Compiler** → coche verte.
5. **Pas d'enregistrement** : la compilation n'a pas modifié l'asset (pas d'astérisque). Un composant créé par le C++ n'a pas besoin d'être « resauvé » dans le Blueprint : il est recréé à chaque chargement par le constructeur C++ ; le `.uasset` ne stockerait que des valeurs **surchargées**, et il n'y en a aucune. J'ai donc respecté la consigne « ne sauvegarder que les assets modifiés » (écart volontaire avec « Compiler, Enregistrer » de la fiche, sans conséquence).

#### 4.3 `BP_TacheSang` : hérite, sans surcharge (point 2)
1. Ouvre `BP_TacheSang` → **Composants** → **ComposantPreuve** → **Détails → Preuve**.
2. Lu : Sang / « Tache de sang » / **Gravite 2** / Intensite 1 / Active, **sans flèche jaune** « Réinitialiser à la valeur par défaut » à droite des champs → valeurs **héritées**, pas surchargées (voir la notion [Valeur héritée ou surchargée](#notion-valeur-surchargee) ci-dessous). Si un jour on change la gravité dans `BP_PreuveNettoyable` ou dans le C++, la tache suivra.
3. **Compiler** → coche verte. Pas d'enregistrement (asset inchangé).

#### 4.4 Instances dans `Lvl_FirstPerson` (points 3 et 4)
État trouvé : trois preuves placées, toutes Sang / « Tache de sang » / 2 / 1 / Active :
| Acteur (Organiseur) | Position | Fichier acteur |
|---|---|---|
| `BP_PreuveNettoyable` (le cube) | −40 / 220 / 210 | `…/2/4K/88L837GP1UXR8WCQRFDYHE` |
| `BP_TacheSang_1` | 150 / 0 / 210,1 | `…/2/O5/Q06XCKJ8NA3S08IO9BRZ87` |
| `BP_TacheSang_2` | −60 / −150 / 210,1 | `…/B/NR/BA0071LCMCAM9FDEY149ZP` |

**Le cube devient l'empreinte de test (gravité 7) :**
1. **Organiseur (Outliner)** → clique **`BP_PreuveNettoyable`** (le cube).
2. Panneau **Détails** : en haut, dans la liste des composants de l'acteur, clique **ComposantPreuve**.
3. Catégorie **Preuve** :
   - **Type** : Sang → **Empreinte** ;
   - **Nom Affiche** : « Tache de sang » → **« Empreinte (test) »** ;
   - **Gravite** : 2 → **7**.
   - Laisse **Intensite = 1** et **Etat = Active**.
   Une flèche jaune apparaît à droite de ces trois champs : ce sont des **surcharges d'instance** (seul ce cube est concerné, le Blueprint reste à Sang / 2).
4. **Fichier → Enregistrer le niveau actuel** (`Ctrl+S`) : en One File Per Actor, seul le petit fichier de cet acteur est écrit.

**Les taches : non modifiées.**
- `Nom Affiche` par tache (facultatif) : **pas fait**, jugé inutile. `Nettoyeur.Score` affiche le **nom de l'acteur** (`BP_TacheSang_1`, `BP_TacheSang_2`) avant le Nom Affiche, et les commandes `Nettoyeur.Test*` acceptent ce nom : les deux taches se distinguent déjà sans toucher à leurs fichiers.
- `BP_TacheSang_2` : laissée telle quelle (Sang, gravité 2), comme demandé. `qa` utilise soit la configuration 2 + 2 + 7 (total 11), soit `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` en PIE pour revenir à 2 + 7 (total 9).
- **Aucun composant Evidence ajouté à la main** (point 5 de la fiche) : chaque acteur n'a qu'un `ComposantPreuve`.

#### 4.5 Enregistrement
Liste des paquets « sales » avant enregistrement : **un seul**, `/Game/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/4K/88L837GP1UXR8WCQRFDYHE` (le cube). Enregistré seul ; ensuite plus rien de sale. À la main : **Fichier → Enregistrer tout** → la fenêtre liste les fichiers modifiés ; vérifie qu'il n'y a que l'acteur du cube avant de valider.

### 5. Compilation et tests
- C++ : rien à compiler ici (compilé par l'orchestrateur, commit `b9c174f`).
- Blueprints : 4 compilations sans erreur ni avertissement (§4.1).
- **Vérifié par lecture dans l'éditeur (MCP)** : composants de `BP_PreuveNettoyable` et `BP_TacheSang` = `MeshPreuve`, `ProfilInteractions`, `ComposantPreuve` (un seul composant de preuve chacun) ; valeurs du §4.2/4.3 ; instance cube = Empreinte / « Empreinte (test) » / 7 / 1 / Active ; taches 1 et 2 = Sang / 2 / 1 / Active.
- **Test en jeu : non réalisé** (rôle de `qa`, scénarios a à s de la fiche). Attendu au lancement avec `Nettoyeur.Score` : trois preuves listées, **Total maximal = 11.00** (2 + 2 + 7), score **100 %** ; après `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` : **Total maximal = 9.00**.

### 6. Git
- Branche `tache/T004-nettoyage-preuves`, **aucun commit** (consigne). À committer par l'orchestrateur : le fichier acteur du §1 (LFS vérifié), ce journal, `doc/notions.md`, la fiche T004.

### 7. Résultat et points ouverts
- Aucun problème de chargement ; aucun Blueprint ne lisait `ProgressionNettoyage`.
- `BP_PreuveNettoyable` et `BP_TacheSang` non resauvés (inchangés) : c'est voulu, voir §4.2.
- Le cube reste visuellement un carré rouge-brun (`M_Tache`) alors qu'il est désormais une « empreinte » : c'est une preuve **de test** ; un vrai mesh/matériau d'empreinte relèvera d'une tâche art.
- `BP_PreuveNettoyable` était déjà ouvert dans un éditeur au moment de mon passage (ouvert par le développeur ou une session précédente) : je ne l'ai ni fermé ni modifié.

### 8. Ce que j'ai demandé au MCP Unreal → ce que ça a fait → équivalent manuel
| # | Demande au MCP | Ce que ça a fait | Équivalent manuel |
|---|---|---|---|
| 1 | `ue_status` | Éditeur 5.7.4 connecté | — |
| 2 | `ue_python` : charger la classe `/Script/Nettoyeur.PreuveNettoyable`, lister ses propriétés ; lister `/Game/Nettoyeur` ; paquets sales | Nouvelle DLL confirmée, rien de sale | Ouvrir `BP_PreuveNettoyable`, regarder Composants ; compteur « non enregistrés » en bas à droite |
| 3 | `ue_python` : `BlueprintEditorLibrary.compile_blueprint` sur les 4 Blueprints, puis lecture de la fin de `Nettoyeur.log` | 4 compilations propres | Bouton **Compiler** dans chaque éditeur, panneau Résultats du compilateur |
| 4 | Recherche de texte `ProgressionNettoyage` dans les `.uasset` (shell) | Seuls le delegate et `RecevoirProgressionNettoyage` | **Ctrl+Maj+F** (Find in Blueprints) |
| 5 | `ue_python` : lire `composant_preuve` sur le CDO de `BP_PreuveNettoyable_C` / `BP_TacheSang_C` et sur les 3 acteurs du niveau | Valeurs des §4.2–4.4 | Composants → ComposantPreuve → Détails ; Organiseur → acteur → Détails |
| 6 | `ue_python` : dans une transaction (annulable par `Ctrl+Z`), `modify()` puis `type = EMPREINTE`, `nom_affiche = "Empreinte (test)"`, `gravite = 7` sur le `ComposantPreuve` du cube | Instance réglée | §4.4 étapes 1 à 3 |
| 7 | `ue_python` : `get_dirty_content_packages` + `get_dirty_map_packages`, puis `save_packages` | 1 fichier écrit | Fichier → Enregistrer tout, en vérifiant la liste |

### 9. Notion nouvelle (ajoutée à `doc/notions.md`)

<a id="notion-valeur-surchargee"></a>
> **Notion nouvelle — Valeur héritée ou surchargée (flèche jaune « Réinitialiser »)**
> Une propriété a une valeur **par défaut** qui descend en cascade : constructeur C++ → Blueprint parent → Blueprint enfant → **instance** placée dans le niveau. À chaque étage, tant qu'on ne touche pas au champ, il **hérite** de l'étage du dessus. Dès qu'on le modifie, il est **surchargé** (*overridden*) : une petite **flèche jaune** (« Réinitialiser à la valeur par défaut », *Reset to Default*) apparaît à droite du champ dans **Détails**, et seule cette valeur est enregistrée dans l'asset ou dans le fichier de l'acteur. Cliquer la flèche efface la surcharge et le champ suit de nouveau le parent.
> Exemple T004 : `BP_TacheSang` affiche Gravite 2 **sans** flèche (hérité du C++ via `BP_PreuveNettoyable`) ; le cube placé affiche Gravite 7 **avec** flèche (surcharge d'instance, seul ce cube vaut 7). Piège : une valeur surchargée ne suit plus les changements du parent — c'est pourquoi on évite de surcharger « pour rien ».

---

## J001 — Intégration de la tache de sang (MCP) — 2026-11-16

**Objectif :** faire entrer dans Unreal la tache de sang modélisée dans Blender (mesh + 3 textures), en faire une preuve nettoyable `BP_TacheSang` et en poser deux au sol dans `Lvl_FirstPerson`, **tout en pilotant l'éditeur par le MCP Unreal**.
**Étape du GDD :** §5.3 « Sang statique — flaque sur carrelage — nettoyage », §6 nettoyage partiel, étape 6 du plan.
**Branche :** `tache/J001-tache-de-sang` (non changée, **aucun commit**, consigne de l'orchestrateur).

> Toutes les actions ci-dessous ont été faites dans l'éditeur **ouvert**, par les outils du MCP Unreal (`ue_python` = exécution de Python dans l'éditeur, `ue_create_blueprint`, `ue_spawn_actor`, `ue_set_camera`, `ue_screenshot`). Chacune est **retraduite en clics** pour que tu puisses la refaire seul. Le tableau du §8 résume « ce que j'ai demandé au MCP → ce que ça a fait → équivalent manuel » pour le compte rendu.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Props/SM_TacheSang.uasset` — **créé** — le Static Mesh de la flaque, importé depuis `Art/Export/Props/SM_TacheSang.fbx` ; collision simple = une boîte de 60 × 45 × **2 cm** (§4.2).
- `Content/Nettoyeur/Materiaux/T_TacheSang_BC.uasset` — **créé** — couleur du sang (sRGB, compression Default).
- `Content/Nettoyeur/Materiaux/T_TacheSang_ORM.uasset` — **créé** — occlusion / rugosité / métal (sRGB décoché, compression Masks).
- `Content/Nettoyeur/Materiaux/T_TacheSang_Masque.uasset` — **créé** — masque d'effacement (sRGB décoché, compression Grayscale).
- `Content/Nettoyeur/Preuves/BP_TacheSang.uasset` — **créé** — Blueprint enfant de `BP_PreuveNettoyable` : la preuve « tache de sang ».
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/O5/Q06XCKJ8NA3S08IO9BRZ87.uasset` — **créé** — l'acteur `BP_TacheSang_1` placé dans le niveau (voir [One File Per Actor](#notion-ofpa)).
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/B/NR/BA0071LCMCAM9FDEY149ZP.uasset` — **créé** — l'acteur `BP_TacheSang_2`.
- `doc/jalons/J001/captures/unreal/01_… à 10_….png` — **créés** — captures du compte rendu (liste au §5).
- `doc/agents/editeur-contenu.md` (cette entrée), `doc/notions.md` (5 notions), `doc/taches/J001-jalon-tache-de-sang.md` (critère coché + état).
- **Non touchés :** `BP_PreuveNettoyable` (le cube) et sa preuve placée, tous les autres acteurs du niveau, le `.umap`, le C++, `Art/`, `PointLight_Orange` (fichier non suivi `.../0/I6/`, toujours là).

### 2. Implémentation du code
Aucune (pas de C++). Le code utilisé est l'animation de `APreuveNettoyable` écrite par `gameplay-cpp` (entrée J001, contrat matériau en §4).

### 3. Configuration
Aucune (pas de Project Settings ni de `.ini`). Les réglages d'import ont été passés **pour cet import seulement**, sans changer les préférences de l'éditeur.

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- `ue_status` : un seul éditeur, projet *Nettoyeur*, 5.7.4. Je suis le seul agent dans l'éditeur.
- Inventaire de `Content/Nettoyeur/` : aucun asset « TacheSang » existant ; `Props/` n'existait pas (créé par l'import). Pas de `MI_Gris` dans le projet (le pipeline §8 en parle comme matériau provisoire) : voir §4.3, matériau provisoire.
- **`BP_PreuveNettoyable` est bien le Blueprint du cube de nettoyage** : classe parente `PreuveNettoyable` (C++), `MeshPreuve` = `SM_Cube` à l'échelle 0,8 × 0,8 × 0,02, matériau `M_Tache`, *Progression Par Essuyage* 0,25, profil **[Wipe]**. `BP_TacheSang` en est donc l'enfant, comme demandé.
- L'éditeur tourne avec la DLL recompilée : *Nom Parametre Progression* (`Progression`) et *Duree Animation Essuyage* (0,4) existent dans les Class Defaults.

#### 4.1 Importer `SM_TacheSang.fbx`
Unreal 5.7 importe les FBX avec **Interchange** (voir la notion [Interchange](#notion-interchange)) : la fenêtre d'import ne ressemble plus tout à fait à celle des tutoriels UE4, mais les options du pipeline §8 s'y retrouvent.
1. **Navigateur de contenu (Content Browser)** → `Contenu/Nettoyeur` → clic droit dans le vide → **Nouveau dossier (New Folder)** → `Props`. Double-clic pour y entrer.
2. Bouton **Importer (Import)** → choisis `Art/Export/Props/SM_TacheSang.fbx` → **Ouvrir**.
3. Fenêtre **Interchange / Options d'import FBX** :
   - **Maillages statiques (Static Meshes)** → *Import Static Meshes* **coché** ; *Combine Static Meshes* **coché** (pipeline : Combine Meshes) ; *Import Skeletal Meshes* **décoché** ;
   - **Build Nanite** : **décoché** (pipeline §8 : Nanite non ; un objet de 1 488 triangles n'en a pas besoin) ;
   - **Collision** : **coché** (= *Generate Missing Collision*, puisque le FBX n'a pas de `UCX_`) ; *Type de collision de repli (Fallback Collision Type)* = **Box** — **écart noté** : la valeur par défaut est *Convex 18DOP* ; pour une flaque plate, une boîte est la forme la plus simple et la plus robuste, et c'est elle qu'on agrandit ensuite (§4.2) ;
   - **Matériaux (Materials)** → *Import Materials* **décoché** ; **Textures** → *Import Textures* **décoché** (les matériaux sont faits par `rendu`, les textures importées à part) ;
   - **Animations** → *Import Animations* **décoché**.
4. **Importer (Import)**.

Résultat : `SM_TacheSang` dans `Content/Nettoyeur/Props/`. Comme aucun matériau n'est importé, le slot 0 (nommé `MI_TacheSang`, le nom du matériau Blender) reçoit le matériau par défaut **WorldGridMaterial** (damier gris).

**Contrôles faits après import** (ouvre l'asset par double-clic : l'éditeur de Static Mesh affiche ces chiffres en haut à gauche du viewport, et le panneau **Détails** les détaille) :
| Contrôle | Où le lire | Valeur | Attendu |
|---|---|---|---|
| Dimensions | **Détails → Taille approximative (Approx Size)** | **60,0 × 45,0 × 0,28 cm** (X −30 → 30, Y −22,5 → 22,5, Z 0 → 0,28) | ≈ 60 × 45 × 0,28 ✔ |
| Orientation | viewport : la flaque est **à plat**, Z = 0 sous la flaque | pivot au centre de la base, rien sous Z = 0 | ✔ |
| Triangles / sommets | texte du viewport, et **Détails → LOD 0** | **1 488 triangles**, 823 sommets | 1 488 (journal Blender) ✔ |
| Canaux UV | texte du viewport | 1 | ✔ |
| Nanite | **Détails → Paramètres Nanite → Activer la prise en charge** | décoché | ✔ |
| Collision | texte du viewport « Nombre primitives de collision » | 1 boîte | ✔ (puis agrandie, §4.2) |
| Matériaux | **Détails → Emplacements de matériau** | 1 slot, WorldGridMaterial | ✔ (provisoire) |
| Message Log | **Fenêtre → Journal des messages** | aucun avertissement d'import remonté par l'outil | — |

#### 4.2 Collision simple : une boîte de 2 cm au lieu de 2,8 mm
**Constat.** La boîte générée a la hauteur du mesh : **0,28 cm**. La visée du joueur est un **sweep de sphère de 10 cm** sur le canal *Visibility* (`InteractionComponent::UpdateFocus`, voir [Line Trace vs Sweep](gameplay-cpp.md#notion-line-trace-sweep)). Une sphère qui descend en biais vers le sol touche le **sol** avant la flaque quand on vise le **bord proche** de la tache : le point de contact de la sphère est décalé vers le joueur.

**Mesure** (faite par MCP, en lançant le même sweep de sphère 10 cm, longueur 300 cm, depuis 3 points d'œil à 370 cm de haut, vers 31 points répartis sur la flaque, soit 93 visées) :
| Collision | Visées qui touchent la tache | Ratées |
|---|---|---|
| boîte d'origine, 0,28 cm | 87 / 93 | 6, toutes sur le **bord proche** (x = −0,9) → le sweep touche le sol |
| **boîte 60 × 45 × 2 cm** | **93 / 93** | 0 |

**Décision : boîte de 2 cm de haut**, posée sur Z = 0 (de 0 à 2 cm). Pas plus haut, parce que la trace qui pose les objets au sol après un Grab (`InteractionComponent.cpp`, même canal *Visibility*) poserait un objet lâché sur la tache 2 cm au-dessus du sol ; avec 2 cm c'est invisible en pratique. La collision ne bloque **ni le joueur ni les objets physiques** (réglage du Blueprint, §4.3) : elle ne sert qu'à la visée.

Étapes manuelles (éditeur de Static Mesh de `SM_TacheSang`) :
1. Double-clic sur `SM_TacheSang` ; bouton **Collision** de la barre d'outils du viewport (icône œil → **Collision simple (Simple Collision)**) pour **afficher** la boîte verte.
2. Clique sur la boîte verte dans le viewport pour la sélectionner. Panneau **Détails** → la boîte apparaît (*Box Elem*) avec **Centre (Center)** et **X / Y / Z** (tailles complètes, en cm).
3. Laisse **X = 60** et **Y = 45** (déjà la taille de la flaque) ; mets **Z = 2** et **Centre Z = 1** (la boîte va alors de 0 à 2 cm ; X et Y du centre ≈ 0).
   - Variante sans la sélectionner : menu **Collision → Supprimer la collision (Remove Collision)**, puis **Collision → Ajouter une collision simplifiée en boîte (Add Box Simplified Collision)**, puis touche **R** (échelle) et tirer la poignée bleue (Z) vers le haut, ou saisir les valeurs ci-dessus dans **Détails**.
4. **Enregistrer (Save)** (`Ctrl+S`).

Vérifié : un rayon vertical au centre de la tache placée touche maintenant à Z = 212,1 (210,1 + 2) au lieu de 210,38 ; capture 10 (boîte filaire autour de la flaque).

> Détail technique, pour comprendre une bizarrerie : après avoir modifié la boîte par script, les taches **déjà placées** gardaient l'ancienne forme physique en mémoire. Il a fallu réaffecter le mesh à leur composant (vider puis remettre `SM_TacheSang`) pour qu'Unreal reconstruise leur collision. À la main, l'éditeur de Static Mesh le fait tout seul à l'enregistrement.

#### 4.3 Importer les 3 textures
1. **Content Browser** → `Content/Nettoyeur/Materiaux` → **Importer** → sélectionne les trois fichiers `Art/Textures/T_TacheSang_BC.png`, `T_TacheSang_ORM.png`, `T_TacheSang_Masque.png` → **Ouvrir**. (Pas de fenêtre d'options pour un PNG : Unreal crée trois *Texture* en sRGB / compression Default.)
2. Double-clic sur chaque texture ; panneau **Détails** :
| Texture | **Texture → sRGB** | **Compression → Paramètres de compression (Compression Settings)** | Format obtenu |
|---|---|---|---|
| `T_TacheSang_BC` | **coché** (laisser) | **Default (BC1 or BC3 with alpha)** (laisser) | DXT1 |
| `T_TacheSang_ORM` | **décoché** | **Masks (no sRGB)** | DXT1 (BC1) |
| `T_TacheSang_Masque` | **décoché** | **Grayscale (G8/16, R8/16)** | G8 |
3. **Enregistrer** chaque texture (`Ctrl+S` dans son éditeur, ou disquette).

Pourquoi : une couleur (BC) est stockée en sRGB ; une **donnée** (rugosité, masque) doit être lue telle quelle, sinon le seuil d'effacement `Masque > Progression` serait faussé (voir [sRGB / Non-couleur](blender-modelisation.md) côté Blender et la notion [Compression de texture](#notion-compression-texture)). Les trois textures font 1 024 × 1 024, 11 mips, groupe *World*.

#### 4.4 Créer `BP_TacheSang`
1. **Content Browser** → `Content/Nettoyeur/Preuves` → clic droit sur **`BP_PreuveNettoyable`** → **Créer une classe Blueprint enfant (Create Child Blueprint Class)**. Nomme-la **`BP_TacheSang`**. (Équivalent : clic droit dans le vide → **Classe Blueprint** → *Toutes les classes* → `BP_PreuveNettoyable`.) Voir [Blueprint enfant](#notion-blueprint-enfant).
2. Double-clic pour l'ouvrir. Panneau **Composants** → clique **Mesh Preuve (MeshPreuve)** (hérité du C++). Panneau **Détails** :
   - **Transformation → Échelle (Scale)** = **1 / 1 / 1** — *obligatoire* : le parent l'a réglée à 0,8 × 0,8 × 0,02 pour aplatir le cube ; sans ça, la flaque serait écrasée ;
   - **Maillage statique (Static Mesh)** → *Static Mesh* = **`SM_TacheSang`** ;
   - **Matériaux → Élément 0** : **laissé à `M_Tache`** (hérité du parent), **provisoire** : `rendu` le remplace par `MI_TacheSang`. Avec `M_Tache`, la tache est rouge-brun unie et **ne s'anime pas** (ce matériau n'a pas de paramètre `Progression`) : c'est normal tant que `MI_TacheSang` n'est pas posé ;
   - **Rendu (Rendering) → Projeter une ombre (Cast Shadow)** = **décoché** — une flaque de 3 mm n'a pas d'ombre visible, et ça évite des artefacts d'ombre au ras du sol ;
   - **Collision → Préréglages de collision (Collision Presets)** = **Custom…** puis :
     - *Collision activée (Collision Enabled)* = **Query Only (No Physics Collision)** ;
     - *Type d'objet (Object Type)* = **WorldDynamic** ;
     - dans le tableau des réponses : clique **Ignorer (Ignore)** sur la ligne d'en-tête (tout ignorer), puis **Bloquer (Block)** sur la seule ligne **Visibility**.
     Résultat : la visée (sweep *Visibility*) touche la tache ; le joueur et les objets physiques passent dessus sans la sentir. Voir la notion [Collision personnalisée](#notion-collision-custom).
3. **Valeurs par défaut de classe (Class Defaults)** → **Détails** — rien à changer, vérifié :
   - **Actor → Tick → Start with Tick Enabled** : **décoché** (hérité du C++, contrat `gameplay-cpp` §4.5) ;
   - **Nettoyage → Progression Par Essuyage** = 0,25 ; **Nettoyage | Apparence → Nom Parametre Progression** = `Progression`, **Duree Animation Essuyage** = 0,4.
4. Composant **Profil Interactions (ProfilInteractions)** → *Allowed Interactions* = **[Essuyer (Wipe)]**, hérité, non modifié.
5. **Compiler (Compile)** → coche verte. **Enregistrer (Save)**.

> Remarque à la création : un Blueprint enfant d'un **autre Blueprint** reçoit des nœuds *Event BeginPlay*, *Event ActorBeginOverlap*, *Event Tick* « fantômes » (grisés) dans son Event Graph. Le premier passage du compilateur a affiché dans *Résultats du compilateur* trois messages « *Parent: BeginPlay … avait une signature de fonction non valide - cela a désormais été corrigé* » : Unreal a réparé tout seul les nœuds d'appel au parent ; à la recompilation, plus aucun message. Ces nœuds fantômes ne s'exécutent pas et ne changent rien : **ne les relie pas** (le C++ fait déjà tout).

#### 4.5 Placer deux taches dans `Lvl_FirstPerson`
Le joueur apparaît en (0, 0, 302) sur la plateforme circulaire dont le sol est à **Z = 210** (mesuré par un rayon vertical). Les taches sont posées à **Z = 210,1** : **1 mm au-dessus du sol**, pour éviter le **z-fighting** du bord de la flaque (voir la notion [Z-fighting](#notion-z-fighting)).
1. Niveau `Lvl_FirstPerson` ouvert. Fais glisser **`BP_TacheSang`** du Content Browser dans le viewport, sur la plateforme.
2. **Détails → Transformation** : **Translation** = **150 / 0 / 210,1**, **Rotation** = 0 / 0 / 0. Dans l'**Organiseur (Outliner)**, clic droit → **Renommer** → `BP_TacheSang_1`.
3. Recommence : `BP_TacheSang_2`, **Translation** = **−60 / −150 / 210,1**, **Rotation Z (lacet)** = **35°** (pour que les deux taches ne soient pas identiques à l'œil).
4. **Fichier → Enregistrer le niveau actuel** (`Ctrl+S`) : seuls les 2 petits fichiers des acteurs sont écrits (One File Per Actor).

Les deux taches sont à 1,5 m et 1,6 m du point d'apparition, à portée immédiate. La preuve cube `BP_PreuveNettoyable` (−40, 220, 210) est gardée telle quelle.

#### 4.6 Enregistrement
Pas de **Tout enregistrer** à l'aveugle : j'ai listé les paquets modifiés (exactement les 7 attendus : `SM_TacheSang`, 3 textures, `BP_TacheSang`, les 2 acteurs) puis enregistré **ceux-là seulement**. À la main : **Fichier → Enregistrer tout** ouvre une fenêtre qui liste les fichiers modifiés ; vérifie qu'il n'y a que ceux-là avant de valider. Après coup, plus aucun asset « sale » (le compteur « non enregistrés » en bas à droite revient à 0).

#### 4.7 Les captures (comment elles ont été faites)
- **`ue_screenshot`** (capture 09) déclenche un *HighResShot* du viewport de niveau. Il a d'abord **échoué** (« Screenshot did not appear … within 20s ») : quand l'éditeur est en arrière-plan, Unreal ralentit et ne redessine plus le viewport. Il a fonctionné après avoir mis la fenêtre d'Unreal au premier plan.
- Les **éditeurs d'assets** (Static Mesh, textures, Blueprint) et le Content Browser flottant ne sont pas accessibles à `ue_screenshot` (il ne capture que le viewport). Je les ai ouverts **par MCP** (`ue_python` : *Asset Editor Subsystem → open editor for assets*, *sync browser to objects* pour placer le Content Browser sur le bon dossier) puis capturés avec une capture de **fenêtre Windows** (PowerShell, `PrintWindow`) — l'équivalent de **Win+Maj+S → Fenêtre**. Les fenêtres ont été agrandies à 1 400–1 600 px pour que le panneau Détails montre sRGB et la compression.
- L'affichage des collisions dans le viewport (captures 03 et 10) a été activé par la commande console **`ShowFlag.Collision 1`** (à la main : viewport → menu **Afficher (Show)** → **Collision**, ou dans l'éditeur de mesh : **Collision → Collision simple**), puis remis par défaut (`ShowFlag.Collision 2`).
- Le message rouge « Video memory has been exhausted … » visible sur certaines captures est un avertissement de la carte graphique (mémoire vidéo saturée par l'éditeur), sans rapport avec la tache. La lumière très orange vient de `PointLight_Orange` (non suivi, non touché) posé à 90 cm au-dessus de la plateforme.

### 5. Compilation et tests
- C++ : rien à compiler (hors périmètre ; DLL déjà recompilée par l'orchestrateur).
- `BP_TacheSang` : compilé sans erreur ni avertissement (2ᵉ compilation).
- **Vérifié dans l'éditeur (lecture par MCP)** : dimensions, triangles, UV, Nanite, collision de `SM_TacheSang` ; sRGB / compression / format des 3 textures ; composants et Class Defaults de `BP_TacheSang` (mesh, échelle 1, *Custom* Query Only, Visibility = Block, Pawn = Ignore, Camera = Ignore, profil [Wipe], Start with Tick Enabled = faux, `Progression`, 0,4 s) ; position des 2 acteurs ; visée par sweep simulé 93/93.
- **Test en jeu : non réalisé** (hors consigne ; le matériau animé n'existe pas encore). Procédure pour `qa` / le développeur, **après** le passage de `rendu` :
  1. **Jouer (Play)** dans `Lvl_FirstPerson`. Devant toi (vers +X) la tache 1, à droite la tache 2.
  2. Viser la tache 1 → *attendu* « E : Nettoyer » + barre ; viser son **bord proche** aussi.
  3. **E** quatre fois → la tache s'efface en ~0,4 s par quart, des bords vers le centre ; au 4ᵉ, elle disparaît à la fin de l'animation et la visée passe au sol.
  4. Marcher sur une tache : aucun obstacle, aucune marche.
  5. La preuve cube (`BP_PreuveNettoyable`) se nettoie comme avant.

Captures produites (`doc/jalons/J001/captures/unreal/`, toutes relues à l'œil) :
| Fichier | Contenu | Outil |
|---|---|---|
| `01_content_browser_import_SM_TacheSang.png` | Content Browser, `Nettoyeur/Props` : `SM_TacheSang` importé | `ue_python` (sync browser) + capture de fenêtre |
| `02_content_browser_import_textures.png` | `Nettoyeur/Materiaux` : les 3 textures sélectionnées (vignettes BC, Masque, ORM) | idem |
| `03_static_mesh_editor_SM_TacheSang_stats_collision.png` | Éditeur de Static Mesh : 1 488 triangles, 823 sommets, 1 UV, taille 60 × 45, 1 collision, Nanite décoché, boîte de collision filaire | `ue_python` (open editor) + `ShowFlag.Collision` + capture de fenêtre |
| `04_texture_T_TacheSang_BC_sRGB_Default.png` | Éditeur de texture BC : sRGB coché, Default, DXT1 | idem |
| `05_texture_T_TacheSang_ORM_Masks_sans_sRGB.png` | ORM : sRGB décoché, Masks (no sRGB) | idem |
| `06_texture_T_TacheSang_Masque_Grayscale_sans_sRGB.png` | Masque : sRGB décoché, Grayscale, format G8 | idem |
| `07_BP_TacheSang_composants_details.png` | `BP_TacheSang` : parent *BP Preuve Nettoyable*, composants hérités, échelle 1, `SM_TacheSang`, `M_Tache` provisoire, Start with Tick Enabled décoché | idem |
| `08_niveau_taches_placees_organiseur_details.png` | Éditeur de niveau : `BP_TacheSang_1` sélectionné (150 / 0 / 210,1), les 2 taches dans l'Organiseur | `ue_set_camera` + capture de fenêtre |
| `09_niveau_ue_screenshot_deux_taches.png` | Viewport seul, les 2 taches sur la plateforme | **`ue_screenshot`** |
| `10_niveau_collision_simple_boite_2cm.png` | Gros plan sur la tache 1 avec la boîte de collision 60 × 45 × 2 cm | `ue_set_camera` + `ShowFlag.Collision` + capture de fenêtre |

**Captures que l'étudiant peut refaire à la main s'il veut mieux cadrer** : l'éditeur de Static Mesh vu de dessus (le viewport de cet éditeur ne se pilote pas par MCP : la flaque y est vue presque de profil) — ouvre `SM_TacheSang`, menu **Collision → Collision simple**, oriente la vue au-dessus (clic droit maintenu + souris), `Win+Maj+S`.

### 6. Git
- Branche : `tache/J001-tache-de-sang` (active, non changée). **Aucun commit** (consigne).
- Fichiers à committer par l'orchestrateur : les 5 `.uasset` de `Content/Nettoyeur/`, les 2 fichiers `__ExternalActors__/.../2/O5/` et `.../B/NR/`, les 10 PNG, ce journal, `doc/notions.md`, la fiche J001. **Ne pas** committer `.../0/I6/` (PointLight non suivi, décision du développeur). `git check-attr filter` → **lfs** pour les `.uasset` et les `.png`.

### 7. Résultat et points ouverts
- **Pour `rendu`** : créer `M_TacheSang` (Masked, paramètre scalaire **`Progression`**, défaut 0) + `MI_TacheSang` dans `Content/Nettoyeur/Materiaux/`, puis l'assigner à **`BP_TacheSang` → MeshPreuve → Matériaux → Élément 0** (c'est là que `M_Tache` est surchargé : poser le matériau sur le seul slot du mesh `SM_TacheSang` **ne suffirait pas**, la surcharge du Blueprint passerait devant). Assigner aussi au slot de `SM_TacheSang` (aperçu propre dans le Content Browser) est un plus. Les 2 acteurs placés n'ont pas de surcharge de matériau : ils suivront le Blueprint.
- **Héritage du cube** : `BP_TacheSang` hérite de `BP_PreuveNettoyable` ; si quelqu'un change un réglage du cube que la tache ne surcharge pas (collision, profil, progression par essuyage), la tache change aussi. L'échelle, le mesh, le matériau, l'ombre et la collision sont surchargés dans `BP_TacheSang`, donc protégés.
- **Collision de 2 cm** : un objet lâché par Grab au-dessus d'une tache se pose 2 cm au-dessus du sol (trace *Visibility* de pose). À surveiller par `qa` ; si gênant, passer à 1 cm (critère : rester ≥ 93/93 au test de visée).
- **Pipeline (proposition à l'orchestrateur)** : §8 mentionne un matériau provisoire `MI_Gris` qui n'existe pas dans le projet ; préciser l'option Interchange *Fallback Collision Type* (Box pour les objets plats) et les réglages de texture (Masks / Grayscale) ; ajouter la consigne « 1 mm au-dessus du sol » pour les traces au sol.
- **Captures** : un cadrage de l'éditeur de Static Mesh vu de dessus reste à faire à la main si l'étudiant le souhaite (§5).
- `PointLight_Orange` éclaire très fortement la plateforme en orange : il fausse l'aspect du sang sur les captures ; décision au développeur (déjà signalé en T000/T002).

### 8. Ce que j'ai demandé au MCP Unreal → ce que ça a fait → équivalent manuel
| # | Demande au MCP (outil + paramètres essentiels) | Ce que ça a fait | Équivalent manuel |
|---|---|---|---|
| 1 | `ue_status` ; `ue_python` : lister `/Game/Nettoyeur` | Éditeur 5.7.4 trouvé ; inventaire : pas de TacheSang existant, `BP_PreuveNettoyable` présent | Regarder le Content Browser |
| 2 | `ue_python` : *Interchange Manager → import asset* de `SM_TacheSang.fbx` vers `/Game/Nettoyeur/Props/`, pipeline générique avec `build_nanite=False`, `collision=True`, `fallback_collision_type=BOX`, `combine_static_meshes=True`, `import_materials=False`, `import_textures=False`, `import_animations=False` | `SM_TacheSang` créé, 60 × 45 × 0,28 cm, 1 488 tri, 1 boîte de collision, WorldGridMaterial | Content Browser → Importer → fenêtre d'options Interchange (§4.1) |
| 3 | `ue_python` : lire `get_bounds`, `get_static_mesh_description().get_triangle_count`, `agg_geom.box_elems`, `nanite_settings` | Mesures du §4.1 | Ouvrir le mesh, lire le viewport et Détails |
| 4 | `ue_python` : *Asset Tools → import asset tasks* des 3 PNG vers `/Game/Nettoyeur/Materiaux`, puis `srgb` / `compression_settings` (Masks, Grayscale) | 3 textures créées et réglées | Importer, puis Détails de chaque texture (§4.3) |
| 5 | `ue_create_blueprint` : `BP_TacheSang`, dossier `/Game/Nettoyeur/Preuves`, parent `/Game/Nettoyeur/Preuves/BP_PreuveNettoyable` | Blueprint enfant créé | Clic droit sur le parent → Créer une classe Blueprint enfant |
| 6 | `ue_python` : sur le composant `MeshPreuve` du CDO de `BP_TacheSang` : `static_mesh`, `relative_scale3d=(1,1,1)`, `set_collision_enabled(QUERY_ONLY)`, `set_collision_object_type(WORLD_DYNAMIC)`, réponses Ignore sauf Visibility = Block, `cast_shadow=False` ; *compile blueprint* | Composant réglé, compilé, profil devenu *Custom* | Panneau Composants → MeshPreuve → Détails (§4.4), Compiler |
| 7 | `ue_python` : rayons verticaux `line_trace_single` autour de (0, 0) | Sol de la plateforme à Z = 210 | Regarder la position Z du sol / poser l'acteur avec la touche Fin (End) |
| 8 | `ue_spawn_actor` ×2 : `/Game/Nettoyeur/Preuves/BP_TacheSang`, labels `BP_TacheSang_1` (150, 0, 210,1) et `_2` (−60, −150, 210,1, lacet 35°) | 2 acteurs dans le niveau | Glisser le Blueprint dans le viewport, saisir la Translation (§4.5) |
| 9 | `ue_python` : 93 `sphere_trace_single` (rayon 10, canal Visibility, 300 cm) avant/après ; modification de `body_setup.agg_geom.box_elems[0]` (Z = 2, centre Z = 1) | 87/93 → **93/93** visées | Éditeur de Static Mesh → sélectionner la boîte → Détails (§4.2) ; test réel = Play et viser |
| 10 | `ue_python` : `sync_browser_to_objects`, `open_editor_for_assets`, `close_all_editors_for_asset` ; `ue_set_camera` ; console `ShowFlag.Collision 1/2` ; `ue_screenshot` | Bons écrans ouverts pour les 10 captures | Double-clics, déplacer la vue, menu Afficher → Collision, Win+Maj+S |
| 11 | `ue_python` : `get_dirty_content_packages` / `get_dirty_map_packages`, puis `save_packages` sur ces 7 paquets | 7 fichiers écrits, plus rien de « sale » | Fichier → Enregistrer tout, en vérifiant la liste |

### 9. Notions nouvelles (ajoutées à `doc/notions.md`)

<a id="notion-interchange"></a>
> **Notion nouvelle — Interchange (le système d'import d'Unreal 5)**
> Depuis UE 5.5, les FBX, OBJ, glTF et les images sont importés par **Interchange** au lieu de l'ancien importeur FBX. Interchange lit le fichier, puis applique un **pipeline** (une liste de réglages : faut-il créer des Static Meshes, des matériaux, des textures, de la collision, Nanite…) et crée les assets. La fenêtre d'options d'import montre ce pipeline ; les cases du pipeline §8 (*Generate Missing Collision*, *Import Materials*…) y portent parfois un nom un peu différent (*Collision*, *Fallback Collision Type*). Un **Reimport** réutilise les réglages enregistrés dans l'asset (Détails → *Asset Import Data*), d'où la règle « Reimport, jamais supprimer puis réimporter ».

<a id="notion-compression-texture"></a>
> **Notion nouvelle — Compression d'une texture (Compression Settings) et sRGB dans Unreal**
> Unreal ne garde pas le PNG tel quel : il le **compresse** pour la carte graphique. Le réglage **Compression Settings** dit ce que contient l'image : **Default** pour une couleur (BC1/DXT1, ou BC3 s'il y a de l'alpha) ; **Masks (no sRGB)** pour des données rangées dans R, G, B (ORM) — chaque canal est lu tel quel ; **Grayscale** pour une seule valeur par pixel (masque) — format G8, sans perte de précision sur ce canal. La case **sRGB** dit si les valeurs sont des couleurs à convertir (coché) ou des nombres à lire directement (décoché). Erreur classique : un masque laissé en sRGB → la valeur 0,5 du fichier est lue ≈ 0,21 et l'effacement part beaucoup trop vite. Côté Blender : [sRGB / Non-couleur](blender-modelisation.md).

<a id="notion-collision-custom"></a>
> **Notion nouvelle — Collision personnalisée (Custom) : Query Only, Object Type, réponses par canal**
> Au lieu d'un préréglage (*BlockAllDynamic*, *PhysicsActor*…), on peut choisir **Custom** et régler trois choses : **Collision Enabled** — *Query Only* = l'objet répond aux traces/sweeps mais pas à la physique (on le traverse) ; *Physics Only* = l'inverse ; *Query and Physics* = les deux. **Object Type** — ce que l'objet « est » pour les autres (WorldDynamic = objet du décor qui peut bouger). **Réponses** — pour chaque canal de trace (*Visibility*, *Camera*) et chaque type d'objet (*Pawn*, *PhysicsBody*…) : Ignore / Overlap / Block. Pour une tache au sol : Query Only + Block sur *Visibility* seulement → visable, mais ni le joueur ni les objets ne butent dessus. Voir aussi [Canaux de collision](gameplay-cpp.md#notion-canaux-collision) et [Simulate Physics et Collision Presets](#notion-collision-physique).

<a id="notion-collision-simple-mesh"></a>
> **Notion nouvelle — Collision simple d'un Static Mesh (boîte, sphère, capsule, convexe)**
> Un Static Mesh a deux collisions possibles : la **complexe** (ses vrais triangles, chère) et la **simple** (quelques formes : boîtes, sphères, capsules, enveloppes convexes), utilisée par défaut pour la physique et les traces. Elle se voit dans l'éditeur de Static Mesh (**Collision → Collision simple**, filaire vert), s'ajoute par le menu **Collision** (*Add Box Simplified Collision*…), se modifie en sélectionnant la forme (Détails : centre, X/Y/Z) ou avec les gizmos (W/E/R). Elle **n'a pas à coller au mesh** : on la fait plus grande quand ça sert le gameplay (ici, une boîte de 2 cm pour une flaque de 3 mm, pour que la visée l'attrape).

<a id="notion-z-fighting"></a>
> **Notion nouvelle — Z-fighting**
> Quand deux surfaces sont exactement au même endroit (la flaque à Z = 0 sur le sol à Z = 0), la carte graphique ne sait pas laquelle est devant : elles « se battent » et l'image scintille en rayures quand la caméra bouge. Remède le plus simple : décaler l'une des deux d'une petite distance — ici l'acteur est posé **1 mm** au-dessus du sol (Z = 210,1 au lieu de 210). Un decal (projection sur le sol) évite le problème autrement ; ce sera le travail de `rendu` plus tard (GDD : decals de sang).

---

## T002 — Lancer un objet tenu (éditeur) — 2026-11-16

**Objectif :** donner au joueur une touche « Lancer » et un objet de test qu'on peut vraiment saisir (Grab) puis lancer, placé près d'un mur pour le test « ne traverse pas ».
**Étape du GDD :** §11 étape 3 (« Ajouter le lancer avec une impulsion limitée »), §6.2.
**Branche :** `tache/T002-lancer-objet`

> Les actions 4.1 à 4.4 ont été faites dans l'éditeur ouvert par les outils MCP (exécution Python à distance). Chacune est retraduite ci-dessous en clics, pour que tu puisses la refaire seul. **Le graphe de `BP_FirstPersonCharacter` (§4.5) n'a pas été touché** : le nœud *Launch* n'existera qu'après la recompilation du C++ (l'éditeur tourne encore avec l'ancienne DLL). C'est toi qui le montes.

### 1. Fichiers créés / modifiés
- `Content/Input/Actions/IA_Lancer.uasset` — **créé** — Input Action « Lancer » (booléen).
- `Content/Input/IMC_Default.uasset` — **modifié** — une ligne ajoutée : `IA_Lancer` ← **clic droit**. Les 15 lignes existantes sont inchangées.
- `Content/Nettoyeur/Preuves/BP_ObjetGrab_Test1.uasset` — **modifié** — la *Geometry Collection* vide est supprimée, le cube `StaticMesh` devient la racine ; échelle 0,4 ; masse imposée 25 kg ; profil **[Grab, Launch]** (Pull retiré).
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/3/6N/8BSGYZCK9EMQ2EXLYF0DEW.uasset` — **créé** — l'instance de `BP_ObjetGrab_Test1` placée dans `Lvl_FirstPerson` (un fichier par acteur, voir [One File Per Actor](#notion-ofpa)). Le `.umap` lui-même n'est pas modifié.
- `doc/agents/editeur-contenu.md` (cette entrée), `doc/notions.md` (2 notions), `doc/taches/T002-lancer-objet.md` (statut).
- **Non touchés :** `BP_FirstPersonCharacter`, tous les autres acteurs du niveau, le PointLight non suivi (`Content/__ExternalActors__/.../0/I6/`, signalé en T000 ; il est chargé dans le niveau sous le nom `PointLight_Orange`, en (0, 0, 300)).

### 2. Implémentation du code
Aucune (pas de C++ dans cette partie). Le code utilisé est `UInteractionComponent::Launch()` (voir `gameplay-cpp.md`, entrée T002).

### 3. Configuration
Aucune (pas de Project Settings ni de `.ini` modifiés).

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de modifier
- **Dossier réel des Input Actions** : `Content/Input/Actions/` (y sont `IA_Essuyer`, `IA_Grab`, `IA_Pull`, `IA_Jump`, `IA_Move`, `IA_Look`, `IA_MouseLook`). C'est bien le chemin de la fiche.
- **Touches déjà prises dans `IMC_Default`** : Espace, A/Croix manette, Z Q S D, les 4 flèches, sticks manette, **E** (Essuyer), **R** (Pull), **clic gauche** (Grab). `IMC_MouseLook` n'utilise que l'axe XY de la souris. → **Le clic droit est libre** : c'est lui qui est choisi (geste naturel : le clic gauche tient, le clic droit lance).
- **Qui utilise `BP_ObjetGrab_Test1` ?** Clic droit sur l'asset → **Visualiseur de références (Reference Viewer)** : **rien à gauche** (aucun niveau, aucun Blueprint ne l'utilisait). Le changement de structure ne pouvait donc rien casser ailleurs. L'asset est aussi suivi par Git (LFS) : il peut être restauré à sa version d'avant avec Git si besoin.
- **Aucun asset « sale »** (modifié non enregistré) dans l'éditeur avant de commencer.

#### 4.1 Créer `IA_Lancer`
1. **Content Browser** → dossier `Content/Input/Actions`.
2. Clic droit dans le vide → **Entrée (Input)** → **Action d'entrée (Input Action)**.
3. Nomme l'asset **`IA_Lancer`**, Entrée.
4. Double-clique dessus. Panneau **Détails** → catégorie **Action** → **Type de valeur (Value Type)** = **Digital (bool)** (c'est la valeur par défaut : il n'y a rien à changer, mais vérifie-le). Pas de *Triggers*, pas de *Modifiers* (comme `IA_Grab`).
5. **Enregistrer (Save)** (icône disquette ou `Ctrl+S`).

Rappel : *Digital (bool)* = un bouton, appuyé ou non. Voir [Input Action et Input Mapping Context](#notion-enhanced-input).

#### 4.2 Ajouter `IA_Lancer` au clic droit dans `IMC_Default`
1. **Content Browser** → `Content/Input` → double-clic sur **`IMC_Default`**.
2. À côté de **Mappings**, clique sur le **+** : une nouvelle ligne vide apparaît en bas.
3. Dans le menu déroulant de la ligne (« None »), choisis **`IA_Lancer`**.
4. Sous la ligne, clique sur l'icône **clavier** du sélecteur de touche, puis **clique avec le bouton droit de la souris** (ou déplie la liste et choisis **Bouton droit de la souris (Right Mouse Button)**).
5. Ne mets **aucun** *Trigger* ni *Modifier* (comme `IA_Grab` : un appui simple).
6. **Enregistrer**.

Résultat : 16 mappings, la dernière ligne = `IA_Lancer` ← *Right Mouse Button*. Aucune autre ligne changée.

#### 4.3 Rendre `BP_ObjetGrab_Test1` saisissable et lançable
État avant (relevé en T000) : racine = `GeometryCollection` **vide** (aucune *Rest Collection*), enfant = `StaticMesh` (`SM_Cube`, 1 m de côté, *Simulate Physics* coché, *PhysicsActor*), `InteractionProfile` = **[Pull]**.

Pourquoi changer la racine plutôt qu'ajouter un mesh : la racine est le composant qui **porte la position de l'acteur**. Un composant **enfant** qui simule la physique se détache en jeu : le cube tomberait et roulerait pendant que l'acteur (et sa position dans l'**Organiseur**) resterait sur place. Avec le mesh en racine, l'acteur **est** le cube. La *Geometry Collection* vide ne servait à rien (aucune géométrie) : elle est supprimée.

1. **Content Browser** → `Content/Nettoyeur/Preuves` → double-clic sur **`BP_ObjetGrab_Test1`**.
2. Panneau **Composants** : fais glisser **`StaticMesh`** et lâche-le **sur** `GeometryCollection` (la racine) → choisis **Faire de ce composant la nouvelle racine (Make New Root)**. (Variante : clic droit sur `StaticMesh` → **Définir comme racine (Set as Root)** selon la version.) `StaticMesh` passe en haut de l'arbre, `GeometryCollection` devient son enfant. Voir la notion [Changer le composant racine](#notion-changer-racine).
3. Clic droit sur **`GeometryCollection`** → **Supprimer (Delete)** (ou touche Suppr).
4. Sélectionne **`StaticMesh`** → panneau **Détails** :
   - **Transformation (Transform)** → **Échelle (Scale)** = **0,4 / 0,4 / 0,4** (cube de 40 cm au lieu d'1 m) ;
   - **Maillage statique (Static Mesh)** → *Static Mesh* = **`SM_Cube`** (`Content/LevelPrototyping/Meshes`, déjà en place, inchangé) ; matériau `MI_PrototypeGrid_Gray` inchangé ;
   - **Physique (Physics)** → **Simuler la physique (Simulate Physics)** = **coché** (déjà coché, vérifié) ;
   - **Physique** → **Masse (kg) (Mass (kg))** : coche la case à gauche du champ, puis valeur **25** ;
   - **Physique** → options avancées → **Utiliser CCD (Use CCD)** : **laissé décoché** (le C++ l'active au moment du lancer) ;
   - **Collision** → **Préréglages de collision (Collision Presets)** = **PhysicsActor** (déjà, vérifié). Voir [Simulate Physics et Collision Presets](#notion-collision-physique).
5. Sélectionne **`InteractionProfile`** → **Détails** → catégorie *Interactions* → **Allowed Interactions** :
   - élément 0 : remplace **Tirer (Pull)** par **Saisir (Grab)** ;
   - clique **+** → élément 1 = **Lancer (Launch)**.
   Résultat : **[Grab, Launch]**, sans Pull.
6. **Compiler (Compile)** puis **Enregistrer (Save)**.

Pourquoi 25 kg imposés : la masse calculée d'un cube dépend de sa taille (voir la notion [Masse d'un corps physique](#notion-masse-override)) ; en l'imposant, le résultat du lancer est **prévisible** : avec les réglages par défaut du C++ (`LaunchImpulse` 15000, `MaxLaunchSpeed` 1500), vitesse de départ = 15000 ÷ 25 = **600 cm/s** (6 m/s, un lancer d'objet lourd à deux mains). Pour le test « objet lourd » de `qa` (point 7), il suffit de changer cette valeur à 50 (→ 300 cm/s).

Vérification faite après l'opération (relue dans l'éditeur) : composants = `StaticMesh` (racine) + `InteractionProfile` ; `Simulate Physics` vrai, preset `PhysicsActor`, masse de l'instance placée = **25,0 kg**, boîte englobante 40 × 40 × 40 cm.

#### 4.4 Placer une instance dans `Lvl_FirstPerson`
Emplacement choisi : **au sol, au nord de la plateforme centrale, 1,3 m devant un mur plat**. Le joueur apparaît sur la plateforme centrale (PlayerStart en (0, 0, 302)) ; il descend la rampe nord (`SM_Ramp12`) et trouve la caisse à gauche, contre le muret nord (`SM_Cube5`, face à y = 1800, 2 m de haut).

1. Le niveau `Lvl_FirstPerson` est ouvert (carte de démarrage).
2. **Content Browser** → `Content/Nettoyeur/Preuves` → fais glisser **`BP_ObjetGrab_Test1`** dans la fenêtre 3D.
3. L'acteur sélectionné, panneau **Détails** → **Transformation** :
   - **Emplacement (Location)** = **X −600, Y 1650, Z 1** ;
   - **Rotation** = 0, 0, 0 ; **Échelle** = 1, 1, 1 (l'échelle 0,4 est dans le Blueprint, pas sur l'instance).
   Z = 1 parce que le pivot de `SM_Cube` est **à la base** du cube (pas au centre) : Z = 1 le pose 1 cm au-dessus du sol (sol à Z = 0), il tombe dessus au lancement du jeu.
4. Libellé dans l'**Organiseur (Outliner)** : `BP_ObjetGrab_Test1`.
5. **Fichier → Enregistrer le niveau actuel (Save Current Level)**, ou `Ctrl+S` : seul le petit fichier de l'acteur est écrit (`Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/3/6N/8BSGYZCK9EMQ2EXLYF0DEW.uasset`).

Distances : bord de la caisse (y = 1670) → mur (y = 1800) = **1,3 m** ; aucun autre obstacle à moins d'1 m (rampe `SM_Ramp7` à 2 m à l'ouest). Aucun acteur existant n'a été déplacé ni supprimé.

#### 4.5 Graphe de `BP_FirstPersonCharacter` — À FAIRE PAR TOI, après recompilation
**Pré-requis :** fermer l'éditeur, compiler le C++ (Build.bat, commande dans `CLAUDE.md` §6), rouvrir l'éditeur. Sans ça, le nœud *Launch* n'apparaît pas dans le menu.

Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → onglet **Event Graph**. Repère le bloc **Grab** existant (`Ctrl+F` → « IA_Grab ») : il contient le nœud rouge **EnhancedInputAction IA_Grab**, un **Get InteractionComponent**, le nœud **Grab** (relié à *Started*) et un nœud **Release Grab** déjà présent mais **dont la broche exec d'entrée n'est reliée à rien** (relevé T000, §3.c).

**a) Lancer (nouveau bloc, à poser sous le bloc Grab)**
1. Clic droit dans le vide → tape **IA_Lancer** → choisis **EnhancedInputAction IA_Lancer** (catégorie *Événements d'entrée améliorés / Enhanced Action Events*).
2. Dans le panneau **Composants**, fais glisser **InteractionComponent** dans le graphe → **Get InteractionComponent** (ou réutilise celui du bloc Grab : une sortie de données peut aller vers plusieurs nœuds).
3. Tire un fil depuis la broche bleue **Interaction Component** de ce *Get* → tape **Launch** → choisis **Launch** (catégorie *Interaction | Lancer*). Le nœud est créé avec sa broche **Target** déjà reliée.
4. Connexions :
   - broche **Started** de *IA_Lancer* → broche **exec (entrée)** de *Launch* ;
   - broche **Interaction Component** de *Get InteractionComponent* → broche **Target** de *Launch*.
5. Laisse libres *Triggered, Ongoing, Canceled, Completed, Action Value* de *IA_Lancer*. **Started** = une fois par appui (sinon *Triggered*, appelé à chaque image tant que le bouton est tenu, relancerait à chaque image). Voir [Sorties d'un nœud d'Input Action](#notion-evenements-input).

**b) Relâcher le clic gauche lâche l'objet (B2, hérité de T000)** — dans le bloc Grab existant, rien à créer :
1. broche **Completed** de *IA_Grab* → broche **exec (entrée)** du nœud **Release Grab** existant ;
2. broche **Canceled** de *IA_Grab* → **même** broche exec d'entrée de *Release Grab* (une broche exec d'entrée accepte plusieurs fils) ;
3. vérifie que **Target** de *Release Grab* est bien relié à **Interaction Component** du *Get InteractionComponent* du bloc (c'était le cas en T000).
C'est exactement le montage déjà en place pour Pull (*IA_Pull* Completed + Canceled → Release Grab).

**c) Compiler (Compile)** (bouton en haut à gauche, il doit devenir vert) puis **Enregistrer (Save)**.

Ordre des événements, pour comprendre : tu tiens le clic gauche (Grab), tu appuies sur le clic droit → *Launch* relâche l'objet et le lance ; quand tu relâches ensuite le clic gauche, *Release Grab* est appelé alors que rien n'est tenu → il ne fait rien (prévu dans le C++). Garder `IA_Lancer` séparé de `IA_Grab` est indispensable : si la même touche déclenchait aussi *Release Grab* avant *Launch*, il n'y aurait plus rien à lancer.

**Vérification attendue de ta part :** une capture de ces deux blocs (ou un copier-coller texte des nœuds, voir [Copier des nœuds en texte](#notion-copier-noeuds-texte)) pour que `qa` contrôle les fils.

<a id="notion-changer-racine"></a>
> **Notion nouvelle — Changer le composant racine d'un Blueprint**
> Le composant **racine** (en haut de l'arbre du panneau **Composants**) définit la position, la rotation et l'échelle de l'acteur entier ; tous les autres composants de scène le suivent. Pour mettre un autre composant à sa place : glisse ce composant **sur** la racine actuelle et choisis **Make New Root** (l'ancienne racine devient son enfant), puis supprime l'ancienne racine si elle ne sert plus. Une racine ne peut pas être supprimée tant qu'elle a plusieurs enfants sans remplaçant ; un composant hérité du C++ ne peut pas être déplacé. Pourquoi c'est important pour la physique : si un composant **enfant** simule la physique, il se détache de l'acteur en jeu ; l'acteur reste là où il était placé, seul le mesh tombe. Pour un objet qu'on saisit ou qu'on lance, le mesh qui simule doit donc être la **racine**. Avant ce genre de changement : vérifier que rien ne référence le Blueprint (Reference Viewer) et avoir un commit propre.

<a id="notion-masse-override"></a>
> **Notion nouvelle — Masse d'un corps physique (calculée ou imposée, *Mass (kg)*)**
> Par défaut, Unreal **calcule** la masse d'un objet physique à partir du volume de sa forme de collision et de la densité de son matériau physique (puis la « tasse » un peu pour que les gros objets ne soient pas absurdes) : un cube deux fois plus grand est beaucoup plus lourd. On le lit dans **Détails → Physique → Masse (kg)** (champ grisé). Cocher la case à gauche de ce champ **impose** la masse (ici 25 kg) : elle ne dépend plus ni de la taille ni de l'échelle. On le fait quand on veut un comportement **prévisible** (lancer, poids porté), comme ici. L'échelle de l'objet ne change alors plus sa masse. La masse compte pour le Physics Handle (un objet lourd suit moins vite) et pour le lancer (voir [Impulsion, masse et AddImpulse](gameplay-cpp.md#notion-impulsion-addimpulse)).

### 5. Compilation et tests
- Compilation C++ : hors de mon périmètre ; faite ensuite par `qa` le 2026-11-16 (éditeur fermé) : 0 erreur, 0 avertissement.
- Blueprint `BP_ObjetGrab_Test1` : compilé sans erreur dans l'éditeur.
- Vérifications faites (lecture dans l'éditeur, pas en jeu) : liste des mappings de `IMC_Default` (16 lignes, dernière `IA_Lancer` ← Right Mouse Button) ; `IA_Lancer` Value Type = Digital (bool) ; composants et réglages de `BP_ObjetGrab_Test1` (§4.3) ; instance placée en (−600, 1650, 1), masse 25 kg ; plus aucun asset sale après l'enregistrement.
- **Test en jeu : non réalisé.** Impossible tant que le C++ n'est pas compilé et le graphe monté. Procédure (développeur puis `qa`, liste complète dans la fiche) :
  1. Recompiler, monter le graphe §4.5, **Compile** + **Save**.
  2. **Jouer (Play)** dans `Lvl_FirstPerson`, descendre la rampe nord, aller à la caisse grise de 40 cm devant le muret.
  3. Viser la caisse : *attendu* le prompt « Clic gauche : Saisir » (une ligne).
  4. Tenir le clic gauche : la caisse est saisie ; relâcher : elle tombe (B2).
  5. Saisir, viser le muret, clic droit : la caisse part vers le muret (~6 m/s), rebondit, ne le traverse pas ; le prompt réapparaît.
  6. Clic droit sans rien tenir : rien, rien dans l'Output Log.

### 6. Git
- Branche : `tache/T002-lancer-objet` (active, non changée).
- Commits : **aucun** (consigne de l'orchestrateur). Les 2 nouveaux `.uasset` passent bien par LFS (`git check-attr filter` → `lfs`).

### 7. Résultat et points ouverts
- Fait par outil (retraduit ci-dessus) : `IA_Lancer`, mapping clic droit, `BP_ObjetGrab_Test1` (racine, échelle, masse, profil), instance dans le niveau, enregistrement des 4 fichiers seulement.
- **Laissé au développeur** : recompilation, puis graphe §4.5 (Lancer + Release Grab sur Completed/Canceled de IA_Grab).
- Le prompt du widget n'a pas d'entrée *Lancer* (non demandé, voir fiche) : avec [Grab, Launch], il n'affichera qu'une ligne ; le multi-lignes de T001 reste non vérifiable avec cet objet.
- `PointLight_Orange` (fichier non suivi `.../0/I6/`) toujours présent dans le niveau, non touché : décision au développeur.
- Le C++ n'étant pas compilé, l'enum *Lancer (Launch)* existait déjà (T001) : le profil [Grab, Launch] est donc valide dès maintenant, sans recompilation.

---

## T000 (partie A) — Vérifier la config éditeur et documenter l'existant — 2026-11-11

**Objectif :** savoir exactement comment le prototype est câblé côté éditeur (Blueprints, inputs, widget, niveaux, réglages) avant de toucher au code, pour que les tâches T001+ partent d'une base connue.
**Étape du GDD :** préalable (§10.1).
**Branche :** `tache/T000-verification-existant`

> Cette partie est en **lecture seule** : aucun asset n'a été créé, modifié, sauvegardé ni supprimé. Toutes les informations ci-dessous ont été relevées dans l'éditeur ouvert (Unreal 5.7.4), puis chaque relevé est retraduit en « comment le voir toi-même dans l'éditeur ».

### 1. Fichiers créés / modifiés
- `doc/agents/editeur-contenu.md` — modifié — cette entrée.
- `doc/notions.md` — modifié — ajout des notions éditeur rencontrées (sections Éditeur, Moteur, Physique, Entrées, Interface, Outils). Les notions C++ ne sont pas touchées (partie B).
- **Aucun asset** (`.uasset` / `.umap`) modifié.

### 2. Implémentation du code
Aucune (pas de C++ dans cette partie). Les notions éditeur sont expliquées au fil du §4, dans des blocs « Notion nouvelle ».

### 3. Configuration
Aucune modification. Relevé des réglages existants :

| Réglage | Où le voir | Valeur relevée |
|---|---|---|
| Carte par défaut du jeu (Game Default Map) | **Modifier (Edit) → Paramètres du projet (Project Settings) → Projet → Cartes et modes (Maps & Modes)** → *Default Maps* | `/Game/FirstPerson/Lvl_FirstPerson` |
| Carte de démarrage de l'éditeur (Editor Startup Map) | même endroit | `/Game/FirstPerson/Lvl_FirstPerson` |
| Mode de jeu global par défaut (Default GameMode) | même endroit → *Default Modes* | `BP_FirstPersonGameMode` |
| Fichier correspondant | `Config/DefaultEngine.ini`, section `[/Script/EngineSettings.GameMapsSettings]` | mêmes valeurs (`GameDefaultMap`, `EditorStartupMap`, `GlobalDefaultGameMode`) |
| Exécution Python à distance | **Project Settings → Plugins → Python → Enable Remote Execution** | activé (`bRemoteExecution=True` dans `DefaultEngine.ini`) — c'est ce qui permet aux outils d'inspecter l'éditeur |

### 4. Étapes dans l'éditeur (relevés des 8 points)

#### Comment ces relevés ont été faits (et comment les refaire)
Les outils MCP `mcp__unreal__*` ne trouvaient pas l'éditeur au démarrage (l'éditeur répond lentement à la découverte réseau quand il est en arrière-plan). L'inspection a donc été faite par l'exécution Python à distance de l'éditeur, **en lecture seule** : lecture des classes parentes, des composants, des Class Defaults, des Input Mapping Contexts, et **export texte des graphes Blueprint** (le même texte que celui que l'éditeur met dans le presse-papiers quand on copie des nœuds).

**Équivalent manuel** — tout ce qui suit se vérifie à la main :
- Classe parente : ouvrir le Blueprint, regarder en haut à droite **Classe parente (Parent class)**, ou bouton **Paramètres de classe (Class Settings)** → panneau **Détails** → *Class Options* → **Parent Class**.
- Composants : ouvrir le Blueprint → panneau **Composants (Components)** en haut à gauche.
- Graphe : ouvrir le Blueprint → onglet **Event Graph** (ou une fonction dans **Mon Blueprint (My Blueprint)** → *Fonctions*).
- Astuce pour relever un graphe nœud par nœud sans se tromper : voir la notion [Copier des nœuds en texte](#notion-copier-noeuds-texte).

<a id="notion-copier-noeuds-texte"></a>
> **Notion nouvelle — Copier des nœuds en texte (T3D)**
> Dans un graphe Blueprint, sélectionne des nœuds puis **Ctrl+C**, et colle (**Ctrl+V**) dans un éditeur de texte (Bloc-notes). Tu obtiens un texte qui commence par `Begin Object Class=/Script/BlueprintGraph.K2Node_...`. Chaque nœud y liste ses broches (`CustomProperties Pin (PinName="execute", ... LinkedTo=(K2Node_CallFunction_13 ...))`). La partie `LinkedTo` dit **à quelle broche de quel nœud** chaque broche est reliée. C'est le moyen le plus fiable de relever un graphe, et c'est exactement ce que les outils ont lu ici. À l'inverse, coller ce texte dans un graphe recrée les nœuds (pratique pour partager un graphe).

---

#### Point 1 — Classe parente de `BP_FirstPersonCharacter`

**Résultat : la classe parente est bien `PersonnageNettoyeur` (`APersonnageNettoyeur`, C++).**

| Blueprint | Dossier | Classe parente |
|---|---|---|
| `BP_FirstPersonCharacter` | `Content/FirstPerson/Blueprints/` | **`PersonnageNettoyeur`** (C++, module Nettoyeur) |
| `BP_FirstPersonCharacter_Backup` | `Content/FirstPerson/Blueprints/` | `Character` (classe moteur) |
| `BP_FirstPersonGameMode` | `Content/FirstPerson/Blueprints/` | `GameModeBase` |
| `BP_FirstPersonPlayerController` | `Content/FirstPerson/Blueprints/` | `PlayerController` |
| `BP_FirstPersonCameraManager` | `Content/FirstPerson/Blueprints/` | `PlayerCameraManager` |
| `BP_PreuveNettoyable` | `Content/Nettoyeur/Preuves/` | **`PreuveNettoyable`** (C++) |
| `BP_ObjetGrab_Test1` | `Content/Nettoyeur/Preuves/` | `Actor` |
| `BP_ObjetPull_Test` | `Content/Nettoyeur/Preuves/` | `Actor` |
| `WBP_Interaction` | `Content/Nettoyeur/` | `UserWidget` |

**Pour le vérifier toi-même :**
1. **Content Browser** → dossier `Content/FirstPerson/Blueprints`.
2. Double-clique sur `BP_FirstPersonCharacter`.
3. En haut à droite de la fenêtre du Blueprint : texte **Classe parente : PersonnageNettoyeur**.
4. (Variante) Bouton **Paramètres de classe (Class Settings)** dans la barre d'outils → panneau **Détails** → *Class Options* → **Parent Class** = `PersonnageNettoyeur`.

<a id="notion-blueprint-enfant"></a>
> **Notion nouvelle — Blueprint enfant (classe parente)**
> Un Blueprint est toujours une **classe enfant** d'une autre classe, sa **classe parente**. Il **hérite** de tout ce que le parent définit : composants, variables, fonctions. Ici `BP_FirstPersonCharacter` est l'enfant de la classe C++ `APersonnageNettoyeur` : tout ce que le C++ crée (le `PhysicsHandle`, l'`InteractionComponent`) apparaît automatiquement dans le Blueprint, marqué « hérité ». C'est la règle du projet : **la logique en C++ (le parent), la configuration en Blueprint (l'enfant)**. Changer la classe parente d'un Blueprint existant s'appelle le **reparentage** (Class Settings → Parent Class) ; c'est une opération risquée (on peut perdre des références), d'où la règle « commit propre avant ».

---

#### Point 2 — Composants de `BP_FirstPersonCharacter` (et ordre)

**Résultat : `ComposantNettoyage` ET `InteractionComponent` sont présents.**

Ordre tel qu'il apparaît dans le panneau **Composants** (arbre des composants « de scène » d'abord, puis les composants sans position) :

```
BP_FirstPersonCharacter (Self)
└─ CapsuleComponent            (hérité — Character)        ← composant racine
   ├─ ArrowComponent           (hérité — Character)
   └─ Mesh                     (hérité — Character)        SkeletalMesh = SKM_Manny_Simple
      └─ FirstPersonMesh       (ajouté dans le Blueprint)  SkeletalMesh = SKM_Manny_Simple
         └─ FirstPersonCamera  (ajouté dans le Blueprint)  FOV 90, Use Pawn Control Rotation = coché
CharacterMovement              (hérité — Character)
InteractionComponent           (hérité — C++ APersonnageNettoyeur)
PhysicsHandle                  (hérité — C++ APersonnageNettoyeur)
ComposantNettoyage             (ajouté dans le Blueprint, pas en C++)
```

Réglages lus sur ces composants :

| Composant | Propriété (catégorie dans Détails) | Valeur |
|---|---|---|
| `InteractionComponent` | `Trace Distance` (Interaction \| Pull) | 300 |
| | `Hold Distance` | 150 |
| | `Hold Interp Speed` | 6 |
| `PhysicsHandle` | `Linear Damping` / `Linear Stiffness` | 200 / 750 |
| | `Angular Damping` / `Angular Stiffness` | 500 / 1500 |
| | `Interpolation Speed` | 50 |
| | `Soft Linear Constraint` / `Soft Angular Constraint` / `Interpolate Target` | cochés |
| `ComposantNettoyage` | (aucune propriété éditable, seulement l'événement `On Progression Nettoyage Changed`) | — |

Point à noter : `InteractionComponent` et `PhysicsHandle` sont créés **en C++** (dans le constructeur d'`APersonnageNettoyeur`), alors que `ComposantNettoyage` a été **ajouté à la main dans le Blueprint** (bouton **+ Ajouter**). Les deux marchent, mais ce n'est pas homogène (à garder en tête pour T001).

Le socket exact sur lequel `FirstPersonCamera` est attachée à `FirstPersonMesh` n'a **pas** pu être lu par script. **Pour le relever :** sélectionne `FirstPersonCamera` dans **Composants** → panneau **Détails** → catégorie **Transform** / ligne **Parent Socket**.

**Pour le vérifier toi-même :**
1. Ouvre `BP_FirstPersonCharacter`, onglet **Fenêtre d'affichage (Viewport)** ou **Event Graph** (le panneau Composants est visible dans les deux).
2. Panneau **Composants** en haut à gauche : la liste ci-dessus. Les composants hérités ont la mention *(hérité)* / *(Inherited)* et ne peuvent pas être supprimés ni renommés.
3. Clique sur `InteractionComponent` → panneau **Détails** → catégorie **Interaction | Pull** : les trois valeurs ci-dessus.

<a id="notion-composants-herites"></a>
> **Notion nouvelle — Panneau Composants, composant hérité ou ajouté**
> Un **composant** est une brique attachée à un acteur (une caméra, un mesh, un comportement…). Dans le panneau **Composants** d'un Blueprint, on voit deux sortes de composants : les **hérités** (créés par la classe parente — en C++ avec `CreateDefaultSubobject`, ou par un Blueprint parent) et les **ajoutés** dans ce Blueprint avec **+ Ajouter (Add)**. Les composants « de scène » (qui ont une position : caméra, mesh, capsule) forment un **arbre** : un enfant suit son parent quand il bouge. Les composants « logiques » (sans position, comme `CharacterMovement` ou `ComposantNettoyage`) sont listés à part, sous l'arbre. Le **composant racine** (Root) est le sommet de l'arbre : c'est lui qui définit la position de l'acteur.

---

#### Point 3 — Graphe d'événements de `BP_FirstPersonCharacter` (Essuyer, Grab, Pull)

Le graphe **Event Graph** contient : les entrées du modèle First Person (Move, Look, MouseLook, Jump, contrôles tactiles), plus **4 blocs ajoutés pour Nettoyeur** : Essuyer, Pull, Grab, et l'initialisation du widget (point 4).

Noms de nœuds : je donne le nom **anglais** (nom interne, c'est aussi ce qu'on tape dans la recherche du menu clic droit). Si ton éditeur affiche les nœuds en français, l'intitulé peut être traduit (ex. *Event BeginPlay* → *Événement BeginPlay*). Option : **Modifier → Préférences de l'éditeur → Général → Région et langue → Utiliser des noms localisés pour les nœuds** (décoché = noms anglais).

##### 3.a — Essuyer (`IA_Essuyer`, touche E)
Nœuds :
1. **EnhancedInputAction IA_Essuyer** (événement d'entrée, clic droit → chercher « IA_Essuyer »).
2. **Get ComposantNettoyage** (variable, glissée depuis le panneau Composants).
3. **Tenter Nettoyage** (fonction de `ComposantNettoyage`, catégorie *Nettoyage*).

Connexions :
- broche **Started** de *IA_Essuyer* → broche **exec (entrée)** de *Tenter Nettoyage*
- broche **Composant Nettoyage** de *Get ComposantNettoyage* → broche **Target** de *Tenter Nettoyage*
- Les broches *Triggered, Ongoing, Canceled, Completed, Action Value* de *IA_Essuyer* ne sont **pas** reliées.

→ Un appui sur E appelle **une seule fois** `UComposantNettoyage::TenterNettoyage()` (celle du **composant**, pas la version vide `APersonnageNettoyeur::TenterNettoyage()`, qui n'est appelée par aucun Blueprint).

**Nœuds morts à côté (jamais exécutés)** — un bloc de test resté dans le graphe :
- **Get FirstPersonCamera** → **Get World Location** (`K2_GetComponentLocation`) et → **Get Forward Vector**
- **Get Forward Vector** (Return Value) → broche **A** d'un **Multiply** (vecteur × float, B = **300**)
- **Multiply** (Return Value) → **A** d'un **Add** (vecteur + vecteur) ; **Get World Location** (Return Value) → **B** de l'**Add**
- **Get World Location** (Return Value) → **Start** de **Line Trace By Channel** (`LineTraceSingle`) ; **Add** (Return Value) → **End**
- Réglages du Line Trace : Trace Channel = **Visibility** (TraceTypeQuery1), Draw Debug Type = **For Duration**, Draw Time = **5**, Ignore Self = coché
- **Out Hit** → **Break Hit Result** (aucune sortie utilisée)
- broche **exec sortie** du Line Trace → **Print String** (« Touche E détécter », bleu, 2 s, *Development Only*)
- **La broche exec d'entrée du Line Trace n'est reliée à rien** : ce bloc ne s'exécute **jamais**. C'est un ancien test, sans effet en jeu. Il ne faut pas le confondre avec le Line Trace permanent fait en C++ par `UComposantNettoyage` (dette n° 1).

##### 3.b — Pull (`IA_Pull`, touche R)
Nœuds : **EnhancedInputAction IA_Pull**, **Get InteractionComponent**, **Pull** (fonction d'`InteractionComponent`, catégorie *Interaction | Pull*), **Release Grab** (même composant).

Connexions :
- **Started** de *IA_Pull* → **exec** de *Pull*
- **Completed** de *IA_Pull* → **exec** de *Release Grab*
- **Canceled** de *IA_Pull* → **exec** de *Release Grab* (les deux broches vont au même nœud)
- **Interaction Component** de *Get InteractionComponent* → **Target** de *Pull* et → **Target** de *Release Grab*

→ R enfoncée : on commence à tirer ; R relâchée (ou action annulée) : on lâche.

##### 3.c — Grab (`IA_Grab`, clic gauche)
Nœuds : **EnhancedInputAction IA_Grab**, **Get InteractionComponent** (un second exemplaire), **Grab** (catégorie *Interaction | Grab*), **Release Grab**.

Connexions :
- **Started** de *IA_Grab* → **exec** de *Grab*
- **Interaction Component** de *Get InteractionComponent* → **Target** de *Grab* et → **Target** de *Release Grab*
- **Le nœud *Release Grab* de ce bloc n'a AUCUNE broche exec reliée** : il ne s'exécute jamais. Les broches *Completed* / *Canceled* de *IA_Grab* sont libres.

→ **Écart important :** un clic gauche saisit l'objet, mais **relâcher le clic ne le lâche pas**. Re-cliquer ne le lâche pas non plus (le C++ `Grab()` sort immédiatement si on tient déjà un objet). En l'état, le seul moyen de lâcher un objet saisi par Grab est de relâcher **R** (Completed de IA_Pull → Release Grab, qui agit sur le même PhysicsHandle). C'est cohérent avec le commit « début du Grab » : le Grab est inachevé.

##### 3.d — Le reste du graphe (modèle First Person, inchangé)
| Événement | Appelle | Remarque |
|---|---|---|
| IA_Move **Triggered** (Action Value X / Y) | fonction **Move** (Left/Right, Forward/Backward) | |
| IA_Look **Triggered** | fonction **Aim** (Yaw, Pitch) | manette |
| IA_MouseLook **Triggered** | fonction **Aim** | souris |
| IA_Jump **Started** / **Completed** | **Jump** / **Stop Jumping** | |
| Primary/Secondary Thumbstick, Touch Jump Start/End | Move / Aim / Jump / Stop Jumping | interface tactile `BPI_TouchInterface` (inutile sur PC) |

<a id="notion-event-graph"></a>
> **Notion nouvelle — Event Graph, broches d'exécution et de données**
> L'**Event Graph** est le graphe où l'on réagit à des **événements** (début de partie, touche pressée…). Un nœud a deux sortes de broches : les **broches d'exécution** (blanches, en forme de flèche) qui donnent **l'ordre** dans lequel les nœuds s'exécutent, et les **broches de données** (colorées) qui transportent des valeurs (un vecteur, un objet, un booléen). Règle à retenir : **un nœud dont la broche exec d'entrée n'est reliée à rien ne s'exécute jamais**, même s'il est rempli (c'est le cas du Line Trace de test et du Release Grab orphelin ci-dessus). Les nœuds « purs » (sans broche exec, ex. *Get Forward Vector*, *Multiply*) sont calculés seulement quand un nœud exécuté lit leur sortie. Un *Print String* marqué **Development Only** n'apparaît pas dans un jeu packagé en Shipping.

**Pour le vérifier toi-même :**
1. Ouvre `BP_FirstPersonCharacter` → onglet **Event Graph**.
2. Cherche les nœuds rouges **IA_Essuyer**, **IA_Pull**, **IA_Grab** (Ctrl+F dans le graphe, tape le nom).
3. Suis les fils blancs depuis les broches *Started* / *Completed* / *Canceled*.
4. Repère le nœud *Release Grab* sous *Grab* : aucun fil blanc n'y arrive.

---

#### Point 4 — `WBP_Interaction` : création, affichage, `DefinirWidgetInteraction`, `AfficherInteraction`, progression

##### 4.a — Création du widget (Event Graph de `BP_FirstPersonCharacter`)
Nœuds, dans l'ordre d'exécution :
1. **Event BeginPlay**
2. **Create Widget** — *Class* = **WBP_Interaction** ; *Owning Player* ← **Get Player Controller** (*Player Index* = 0)
3. **Set NewVar** — variable du Blueprint, type *WBP_Interaction* (référence objet). **Elle s'appelle encore `NewVar`** (nom par défaut d'Unreal, jamais renommée).
4. **Definir Widget Interaction** (fonction de `ComposantNettoyage`, catégorie *Interface*) — *Target* ← **Get ComposantNettoyage** ; *Widget* ← sortie de *Create Widget*
5. **Bind Event to On Progression Nettoyage Changed** — *Target* ← **Get ComposantNettoyage** ; *Event* ← événement personnalisé **RecevoirProgressionNettoyage** (voir 4.d)
6. **Add to Viewport** — *Target* ← sortie de *Create Widget* ; *ZOrder* = 0

Connexions d'exécution : *Event BeginPlay* **then** → *Create Widget* → *Set NewVar* → *Definir Widget Interaction* → *Bind Event to On Progression Nettoyage Changed* → *Add to Viewport*.
Connexions de données : **Return Value** de *Create Widget* → **NewVar** de *Set NewVar*, → **Widget** de *Definir Widget Interaction*, → **Target** de *Add to Viewport*. **Return Value** de *Get Player Controller* → **Owning Player** de *Create Widget*. **Output Delegate** (petit carré rouge) de *RecevoirProgressionNettoyage* → **Event** de *Bind Event to…*.

→ Le widget est créé **par le personnage** (pas par le PlayerController ni le HUD), au BeginPlay, puis donné au C++ par `DefinirWidgetInteraction`. Le C++ appelle ensuite la fonction Blueprint `AfficherInteraction` par son nom (`FindFunction` + `ProcessEvent`, dette n° 5).

##### 4.b — Contenu visuel de `WBP_Interaction` (onglet **Concepteur / Designer**)
Hiérarchie (panneau **Hiérarchie**) :
```
[WBP_Interaction]
└─ CanvasPanel (CanvasPanel_1058)
   ├─ TexteObjectifMission  (Text)        visible   texte « Mission 1 — Première maison »   ancre haut-gauche, position (40, 40)
   ├─ BarProgression        (ProgressBar) **Hidden** Percent = 0                               ancre haut-gauche, position (80, 112), taille 236 × 18
   └─ TexteInteraction      (Text)        **Hidden** texte « Appuie sur E pour nettoyer »       ancre au centre, position (5, 134), alignement 0.5
```
Les trois sont cochés **Is Variable** (sinon on ne pourrait pas les lire dans le graphe).

##### 4.c — Fonction `AfficherInteraction` (onglet **Graphe**, panneau **Mon Blueprint** → *Fonctions*)
Entrée : un paramètre **Afficher** (booléen).
Nœuds : **AfficherInteraction** (nœud d'entrée), **Branch**, 4 × **Set Visibility**, **Get TexteInteraction**, **Get BarProgression**.

Connexions :
- **then** de l'entrée → **exec** de *Branch* ; **Afficher** → **Condition** de *Branch*
- *Branch* **True** → *Set Visibility* (Target = TexteInteraction, In Visibility = **Visible**) → *Set Visibility* (Target = BarProgression, **Visible**)
- *Branch* **False** → *Set Visibility* (Target = TexteInteraction, **Hidden**) → *Set Visibility* (Target = BarProgression, **Hidden**)

→ Le texte et la barre apparaissent / disparaissent **ensemble**. Le texte est figé : il dit toujours « Appuie sur E pour nettoyer » (pas de texte différent pour Grab / Pull).

##### 4.d — Événement lié à `OnProgressionNettoyageChanged` (Event Graph du personnage)
Événement personnalisé **RecevoirProgressionNettoyage** (nœud *Custom Event*), une sortie **Progression** (float).
Nœuds : *RecevoirProgressionNettoyage*, **>=** (*Greater Equal*, B = **1.0**), **Branch** n° 1, **Get MissionTerminee** (booléen du Blueprint, défaut *false*), **NOT Boolean**, **Branch** n° 2, **Set MissionTerminee** (= **true**), **Afficher Mission Terminee** (fonction du widget), **Mettre A Jour Progression** (fonction du widget), **Get NewVar** (via la sortie de *Set NewVar*).

Connexions :
- **Progression** → **A** de *>=* ; **Progression** → **Progression** de *Mettre A Jour Progression*
- **then** de l'événement → **exec** de *Branch 1* ; **Return Value** de *>=* → **Condition** de *Branch 1*
- *Branch 1* **False** (progression < 1) → **exec** de *Mettre A Jour Progression*
- *Branch 1* **True** (progression ≥ 1) → **exec** de *Branch 2*
- **MissionTerminee** → **A** de *NOT* ; **Return Value** de *NOT* → **Condition** de *Branch 2*
- *Branch 2* **True** (mission pas encore terminée) → *Set MissionTerminee* (coché) → *Afficher Mission Terminee* → *Mettre A Jour Progression*
- *Branch 2* **False** : rien n'est relié
- **Target** de *Afficher Mission Terminee* et de *Mettre A Jour Progression* ← sortie **Output Get** de *Set NewVar* (donc le widget créé au BeginPlay)

Fonctions appelées dans le widget :
- **MettreAJourProgression** (entrée *Progression*, double) : *Print String* « (Fonction Appelee) » (*Development Only*) → *Set Percent* (Target = BarProgression, In Percent ← Progression) → *Print String* (texte ← *To String (Float)* de Progression, *Development Only*). Les deux Print String affichent du debug à l'écran à chaque essuyage.
- **AfficherMissionTerminee** : *Set Text* (Target = TexteObjectifMission, In Text = « MISSION TERMINÉE ! »).

→ **Écart à signaler :** la « mission terminée » est décidée **dans le Blueprint du personnage**, dès qu'**une** preuve atteint 100 % (pas quand toutes les preuves sont nettoyées). C'est une logique de jeu en Blueprint, contraire à la règle « logique en C++ » : à reprendre quand l'inspection existera (GDD).

<a id="notion-widget-blueprint"></a>
> **Notion nouvelle — Widget Blueprint (UMG) : Concepteur, Graphe, Create Widget, Add to Viewport**
> Un **Widget Blueprint** (`WBP_`) est un élément d'interface 2D (texte, barre, bouton). Il a deux onglets : **Concepteur (Designer)**, où l'on place les éléments visuellement dans une **Hiérarchie** (ici un *Canvas Panel* qui contient deux textes et une barre), et **Graphe (Graph)**, où l'on écrit ses fonctions. Un élément n'est accessible dans le graphe que si la case **Is Variable** est cochée dans ses Détails. Pour l'afficher en jeu, il faut deux étapes : **Create Widget** (crée l'objet en mémoire, il faut lui donner un *Owning Player*) puis **Add to Viewport** (le dessine par-dessus l'image du jeu). La **Visibilité** *Hidden* cache un élément tout en gardant sa place ; *Collapsed* le cache et libère la place.

<a id="notion-bind-event"></a>
> **Notion nouvelle — Bind Event to (s'abonner à un événement C++) et Custom Event**
> Le C++ de `UComposantNettoyage` expose un **événement diffusable** `OnProgressionNettoyageChanged` (un *delegate dynamique multicast*, expliqué côté C++ en partie B). En Blueprint, on s'y **abonne** avec le nœud **Bind Event to On Progression Nettoyage Changed** : on lui branche, dans sa broche **Event** (carré rouge), la broche **Output Delegate** d'un **Custom Event** (événement personnalisé, clic droit → *Add Custom Event*). À partir de là, chaque fois que le C++ « diffuse » l'événement (`Broadcast`), le Custom Event s'exécute avec la valeur reçue. Le Custom Event doit avoir **les mêmes paramètres** que l'événement C++ (ici un float *Progression*) ; le plus simple pour l'obtenir est de tirer un fil depuis la broche *Event* et de choisir **Add Custom Event**, Unreal crée alors la bonne signature.

**Pour le vérifier toi-même :**
1. `BP_FirstPersonCharacter` → **Event Graph** → cherche **Event BeginPlay** et suis la chaîne.
2. Double-clique sur `WBP_Interaction` (`Content/Nettoyeur`) → onglet **Concepteur** → panneau **Hiérarchie** ; clique sur chaque élément → **Détails** → *Visibility*, *Text*, *Is Variable*.
3. Onglet **Graphe** → panneau **Mon Blueprint** → *Fonctions* → double-clic sur `AfficherInteraction`, `MettreAJourProgression`, `AfficherMissionTerminee`.

---

#### Point 5 — Touches de `IMC_Default` (et de `IMC_MouseLook`)

`IMC_Default` (`Content/Input/IMC_Default`) :

| Input Action | Touche | Modificateurs | Déclencheurs (Triggers) |
|---|---|---|---|
| `IA_Jump` | Barre espace | — | — |
| `IA_Jump` | Manette : bouton bas (A / Croix) | — | — |
| `IA_Move` | **Z** | Swizzle Input Axis Values (YXZ) | — |
| `IA_Move` | **S** | Swizzle (YXZ) + Negate (X, Y, Z) | — |
| `IA_Move` | **Q** | Negate (X, Y, Z) | — |
| `IA_Move` | **D** | — | — |
| `IA_Move` | Flèche haut | Swizzle (YXZ) | — |
| `IA_Move` | Flèche bas | Swizzle (YXZ) + Negate | — |
| `IA_Move` | Flèche droite | — | — |
| `IA_Move` | Flèche gauche | Negate | — |
| `IA_Move` | Manette : stick gauche 2D | Dead Zone (radiale, 0.2 → 1) + Scalar (1, 1, 1) | — |
| `IA_Look` | Manette : stick droit 2D | Dead Zone (radiale, 0.2 → 1) | — |
| **`IA_Essuyer`** | **E** | — | — |
| **`IA_Pull`** | **R** | — | — |
| **`IA_Grab`** | **Clic gauche (Left Mouse Button)** | — | — |

`IMC_MouseLook` (`Content/Input/IMC_MouseLook`) : `IA_MouseLook` ← **Souris XY 2D-Axis**, modificateur **Negate sur Y seulement** (pour que pousser la souris vers l'avant fasse lever la tête).

Les touches de déplacement sont **ZQSD** (clavier AZERTY) au lieu du WASD du modèle.

Les Input Actions :

| Asset (`Content/Input/Actions/`) | Value Type | Triggers sur l'action |
|---|---|---|
| `IA_Essuyer` | Digital (bool) | aucun |
| `IA_Grab` | Digital (bool) | aucun |
| `IA_Pull` | Digital (bool) | aucun |
| `IA_Jump` | Digital (bool) | Pressed, Released |
| `IA_Move` | Axis2D (Vector2D) | aucun |
| `IA_Look` | Axis2D | aucun |
| `IA_MouseLook` | Axis2D | aucun |

**Qui active ces IMC ?** Ce n'est pas le personnage mais **`BP_FirstPersonPlayerController`** (Event Graph) :
1. **Event BeginPlay** → **Branch** (Condition ← **Is Local Player Controller**)
2. *True* → **Sequence**
3. Sequence **Then 0** → **Add Mapping Context** (Target ← **Enhanced Input Local Player Subsystem** ; *Mapping Context* = **IMC_Default** ; *Priority* = 0)
4. Sequence **Then 1** → **Branch** (Condition ← sortie *Use Mobile Controls* de la fonction **Should Use Touch Controls**)
   - *True* → **Create Widget** (Class ← variable *Touch Controls Widget Class* ; Owning Player ← **Self**) → **Add to Player Screen**
   - *False* → (nœud de réacheminement) → **Add Mapping Context** (*Mapping Context* = **IMC_MouseLook**, *Priority* = 0)

<a id="notion-enhanced-input"></a>
> **Notion nouvelle — Enhanced Input : Input Action (IA) et Input Mapping Context (IMC)**
> Le système d'entrées d'Unreal 5 sépare **le quoi** et **le comment** :
> - une **Input Action** (`IA_`) décrit une intention de jeu (« essuyer », « se déplacer ») et le **type de valeur** qu'elle produit : *Digital (bool)* pour un bouton, *Axis2D* pour un déplacement ou la souris ;
> - un **Input Mapping Context** (`IMC_`) associe des **touches** à ces actions (E → IA_Essuyer). On peut avoir plusieurs IMC actifs (ici IMC_Default + IMC_MouseLook) et changer de contexte selon la situation (à pied, dans un menu…).
>
> Un IMC ne fait rien tant qu'il n'est pas **ajouté** au joueur avec **Add Mapping Context** sur le **Enhanced Input Local Player Subsystem** (fait ici par le PlayerController au BeginPlay). Pour voir un IMC : double-clic dessus → liste **Mappings** ; chaque ligne = une action, en dessous ses touches, et pour chaque touche ses *Triggers* et *Modifiers*.

<a id="notion-evenements-input"></a>
> **Notion nouvelle — Les sorties d'un nœud d'Input Action (Started, Triggered, Completed…)**
> Le nœud rouge d'une Input Action dans un graphe a plusieurs broches exec :
> - **Started** : une fois, au moment où l'on commence à appuyer ;
> - **Triggered** : quand l'action est « déclenchée » — sans *Trigger* particulier, c'est **à chaque image** tant que la touche est tenue (d'où son usage pour Move/Look) ;
> - **Ongoing** : pendant qu'un Trigger est en cours d'évaluation (ex. un appui long pas encore validé) ;
> - **Completed** : quand l'action se termine normalement (touche relâchée) ;
> - **Canceled** : quand un Trigger abandonne (ex. appui long relâché trop tôt).
> Pour une action « une fois par appui » (essuyer, saisir) on utilise **Started** ; pour « tant que c'est enfoncé » on combine **Started** (début) et **Completed/Canceled** (fin), comme pour Pull.

<a id="notion-modifiers"></a>
> **Notion nouvelle — Modifiers Swizzle et Negate**
> Une touche du clavier ne produit qu'**une** valeur (1 quand elle est enfoncée), rangée dans l'axe **X**. Pour qu'une seule action *Axis2D* `IA_Move` serve aux 4 directions, on transforme cette valeur avec des **Modifiers** : **Negate** inverse le signe (1 → −1), **Swizzle Input Axis Values (YXZ)** échange X et Y (la valeur passe dans l'axe Y). Résultat : D = (+1, 0) droite, Q = (−1, 0) gauche, Z = (0, +1) avant, S = (0, −1) arrière. **Dead Zone** ignore les petits mouvements d'un stick (sous 20 % ici).

**Pour le vérifier toi-même :**
1. **Content Browser** → `Content/Input` → double-clic sur `IMC_Default`.
2. Dans la liste **Mappings**, déplie chaque action : la touche est affichée dans le sélecteur de touche, déplie la touche pour voir *Triggers* et *Modifiers* (et l'ordre du Swizzle).
3. Pour qui active l'IMC : `Content/FirstPerson/Blueprints/BP_FirstPersonPlayerController` → **Event Graph**.

---

#### Point 6 — Réglages des objets de test

##### `BP_PreuveNettoyable` (`Content/Nettoyeur/Preuves/`, parent `PreuveNettoyable` C++)
| Composant / niveau | Réglage | Valeur |
|---|---|---|
| `MeshPreuve` (racine, hérité C++) | Static Mesh | `SM_Cube` (`Content/LevelPrototyping/Meshes`) |
| | Matériau (élément 0) | **`M_Tache`** (`Content/Nettoyeur/Materiaux`) |
| | Échelle (Scale) | 0.8 × 0.8 × **0.02** (une plaque fine posée au sol / au mur) |
| | Mobilité | Movable |
| | **Simulate Physics** | **décoché** |
| | Collision Presets | **BlockAllDynamic** (Query and Physics, type WorldDynamic) |
| `ProfilInteractions` (hérité C++) | Allowed Interactions | **[Wipe]** |
| Class Defaults | `Progression Par Essuyage` | **0.25** (→ 4 essuyages) |

Placée dans `Lvl_FirstPerson` (position −40, 220, 210) et dans `L_Maison01`.

##### `BP_ObjetPull_Test` (`Content/Nettoyeur/Preuves/`, parent `Actor`)
| Composant | Réglage | Valeur |
|---|---|---|
| `StaticMesh` (racine, ajouté) | Static Mesh | **`Cube2`** — un mesh importé rangé dans `Content/Nettoyeur/Materiaux/` (dossier inattendu pour un mesh) |
| | Matériau | `M_Mur` |
| | Échelle | 1 × 1 × 1 |
| | **Simulate Physics** | **coché** |
| | Collision Presets | **PhysicsActor** (type PhysicsBody) |
| | Masse | non surchargée (calculée depuis le volume) |
| `InteractionProfile` (ajouté) | Allowed Interactions | **[Pull]** |

Placé dans `Lvl_FirstPerson` (position −20, 270, 260). Il remplit toutes les conditions du `Pull()` C++ (profil Pull + racine qui simule la physique).

##### `BP_ObjetGrab_Test1` (`Content/Nettoyeur/Preuves/`, parent `Actor`)
| Composant | Réglage | Valeur |
|---|---|---|
| `GeometryCollection` (**racine**, ajouté) | Rest Collection | **aucune (vide)** |
| | Simulate Physics | coché |
| `StaticMesh` (enfant de GeometryCollection) | Static Mesh | `SM_Cube` |
| | Simulate Physics | coché |
| | Collision Presets | PhysicsActor |
| `InteractionProfile` (ajouté) | Allowed Interactions | **[Pull]** — **pas Grab** |

**Écarts importants sur l'objet Grab :**
1. Son profil n'autorise **que Pull**. Le C++ `Grab()` vérifie `CanPerform(Grab)` → **un clic gauche dessus ne fait rien**.
2. Sa **racine est un Geometry Collection vide** (aucune *Rest Collection*). Or le C++ saisit le **composant racine** (`GetFocusPrimitive()` = racine de l'acteur), pas le cube visible. Même avec le bon profil, la saisie viserait un composant sans géométrie. (L'asset `GC_ObjectGrab_Test1` existe dans `Content/Nettoyeur/Materiaux/Cube2_Cube2/` mais n'est pas branché.)
3. Le cube enfant simule lui aussi la physique : en jeu il se détache de la racine et tombe seul.
4. **Il n'est placé dans aucun niveau** (aucune référence dans `Lvl_FirstPerson` ni `L_Maison01`).
→ Conclusion : **aucun objet du projet ne permet aujourd'hui de tester Grab.** La ligne « Saisie Grab — test à confirmer » de `00_etat-projet.md` ne peut pas être confirmée en l'état ; il faudra (tâche future, hors T000) un objet avec profil `[Grab]` et une racine Static Mesh qui simule la physique.

<a id="notion-collision-physique"></a>
> **Notion nouvelle — Simulate Physics et Collision Presets**
> **Simulate Physics** (Détails du composant → catégorie *Physique*) : si coché, c'est le moteur physique qui déplace l'objet (gravité, chocs) ; il faut que ce soit le cas pour qu'un **Physics Handle** puisse le tirer ou le porter. Une seule règle d'or : seul un composant qui simule peut être saisi, et s'il a un parent, il s'en **détache** en jeu.
> **Collision Presets** (catégorie *Collision*) : un réglage tout prêt qui dit « qui suis-je » (*Object Type* : WorldStatic, WorldDynamic, PhysicsBody…) et « comment je réagis à chaque canal » (bloquer, chevaucher, ignorer). **BlockAllDynamic** = objet qui bloque tout mais ne bouge pas tout seul (la preuve) ; **PhysicsActor** = objet physique qui bloque tout (les objets à tirer/saisir). Les traces (Line Trace, Sweep) ne « voient » que ce qui bloque leur canal.

**Pour le vérifier toi-même :**
1. Ouvre le Blueprint (ex. `BP_ObjetGrab_Test1`) → panneau **Composants** : la racine est en haut de l'arbre.
2. Clique sur un composant → **Détails** : catégories **Static Mesh**, **Matériaux**, **Physique** (*Simulate Physics*), **Collision** (*Collision Presets*), **Interactions** (*Allowed Interactions* sur `InteractionProfile`).
3. Pour `Progression Par Essuyage` : bouton **Class Defaults** de `BP_PreuveNettoyable` → **Détails**.

<a id="notion-class-defaults"></a>
> **Notion nouvelle — Class Defaults**
> Le bouton **Class Defaults** (Valeurs par défaut de la classe) de la barre d'outils d'un Blueprint affiche, dans le panneau **Détails**, les **valeurs de départ des variables de l'acteur lui-même** (ex. `Progression Par Essuyage` = 0.25). C'est différent de cliquer sur un composant, qui montre les réglages **de ce composant**. Toute copie placée dans un niveau part de ces valeurs ; on peut ensuite les changer pour **une seule instance** en la sélectionnant dans le niveau (le Détails du niveau), ce qui ne touche pas au Blueprint.

---

#### Point 7 — Game Mode, map par défaut, rôle de `L_Maison01`

- **Project Settings → Maps & Modes** :
  - *Editor Startup Map* = `Lvl_FirstPerson`, *Game Default Map* = `Lvl_FirstPerson`
  - *Default GameMode* = `BP_FirstPersonGameMode`
- **`BP_FirstPersonGameMode`** (Class Defaults, catégorie *Classes*) :
  - *Default Pawn Class* = **`BP_FirstPersonCharacter`** (donc le personnage C++ via son Blueprint enfant)
  - *Player Controller Class* = `BP_FirstPersonPlayerController` (qui utilise `BP_FirstPersonCameraManager`)
  - *HUD Class* = `HUD` (aucun HUD personnalisé), *Game State* = `GameStateBase`, *Player State* = `PlayerState`
  - Son Event Graph est vide.
- **`Lvl_FirstPerson`** (`Content/FirstPerson/`, carte du modèle + objets Nettoyeur) : **World Settings → Game Mode → GameMode Override** = `BP_FirstPersonGameMode` (identique au global). Acteurs Nettoyeur placés : `BP_PreuveNettoyable`, `BP_ObjetPull_Test`, un `PlayerStart` (0, 0, 302). Cette carte est en mode *One File Per Actor* (voir notion).
- **`L_Maison01`** (`Content/Nettoyeur/Maps/`) : niveau de test « première maison », créé le 2026-10-22 (commit « Nouveau niveaux de test de la première maison »), retouché le 2026-10-23, **plus modifié depuis**. Contenu : ~80 `StaticMeshActor` (cubes/cylindres moteur avec `M_Mur` et `M_Sol` : murs et sols), 1 `BP_PreuveNettoyable` (192, 113, 90), 1 `PlayerStart` (−530, −3280, 262), éclairage (DirectionalLight, SkyLight, SkyAtmosphere). *GameMode Override* = `BP_FirstPersonGameMode`. **Il n'est référencé par aucun réglage** (ni map par défaut ni startup) : on ne l'ouvre qu'à la main. Il ne contient **ni** objet Pull **ni** objet Grab.
  - Remarque : le `PlayerStart` est à plus de 3 km (en Y) de la preuve ; à vérifier en jeu que le joueur apparaît bien dans la maison.

<a id="notion-game-mode"></a>
> **Notion nouvelle — Game Mode (et Default Pawn, PlayerController)**
> Le **Game Mode** est l'acteur qui fixe les **règles** d'une partie et surtout **quelles classes utiliser** : *Default Pawn Class* (le corps que le joueur contrôle, ici `BP_FirstPersonCharacter`), *Player Controller Class* (le « cerveau » du joueur, qui reçoit les entrées et active les IMC), *HUD*, *Game State*… Au lancement, Unreal crée le Player Controller, puis fait apparaître le Pawn sur un **PlayerStart** et le donne au contrôleur. Changer de personnage ou de règles = changer de Game Mode, pas modifier la carte.

<a id="notion-maps-modes-world-settings"></a>
> **Notion nouvelle — Maps & Modes et World Settings (GameMode Override)**
> Deux endroits décident du Game Mode et de la carte :
> - **Project Settings → Projet → Maps & Modes** : réglages **globaux** du projet — la carte ouverte au démarrage de l'éditeur, la carte chargée au lancement du jeu, et le Game Mode **par défaut**.
> - **World Settings** d'un niveau (menu **Fenêtre (Window) → Paramètres du monde (World Settings)**, ou bouton de la barre d'outils) → catégorie **Game Mode** → **GameMode Override** : remplace le Game Mode global **pour ce niveau seulement**.
> Ordre de priorité : l'override du niveau gagne sur le réglage global. Ici les deux pointent vers le même `BP_FirstPersonGameMode`, donc pas d'ambiguïté.

<a id="notion-ofpa"></a>
> **Notion nouvelle — One File Per Actor (`__ExternalActors__`)**
> `Lvl_FirstPerson` utilise le mode **One File Per Actor** (activé par défaut sur les cartes World Partition) : chaque acteur placé est sauvegardé dans **son propre petit fichier** sous `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/…` au lieu d'être dans le `.umap`. Avantage : deux personnes peuvent modifier des acteurs différents sans conflit Git. Conséquence : ajouter ou supprimer un acteur dans ce niveau crée/supprime un fichier `.uasset` dans ce dossier, qu'il faut commiter avec le reste. `L_Maison01`, lui, garde tout dans son `.umap`.

**Pour le vérifier toi-même :**
1. **Modifier → Paramètres du projet** → colonne de gauche **Projet → Cartes et modes** : les trois valeurs.
2. Ouvre `BP_FirstPersonGameMode` → **Class Defaults** → catégorie **Classes**.
3. Ouvre `L_Maison01` (double-clic dans `Content/Nettoyeur/Maps` — *n'enregistre pas* si l'éditeur le propose pour `Lvl_FirstPerson` sans savoir pourquoi) → **Fenêtre → Paramètres du monde** → *GameMode Override* ; panneau **Organiseur (Outliner)** pour la liste des acteurs.

---

#### Point 8 — Rôle de `BP_FirstPersonCharacter_Backup`

- Parent : **`Character`** (pas `PersonnageNettoyeur`).
- Composants : CapsuleComponent, ArrowComponent, Mesh, FirstPersonMesh, FirstPersonCamera, CharacterMovement, **ComposantNettoyage** ; **pas** d'`InteractionComponent` ni de `PhysicsHandle`.
- Event Graph : identique à celui du personnage actuel (Move, Look, MouseLook, Jump, Essuyer → Tenter Nettoyage, création de `WBP_Interaction`, `RecevoirProgressionNettoyage`, mission terminée, même bloc Line Trace mort) **sans les blocs `IA_Pull` et `IA_Grab`**.
- Ajouté dans le commit `0b65c4e` (2026-11-10, « Ajout de l'action Pull et début du Grab »), le même commit que le Grab/Pull.
- **Référencé par rien** (aucun Game Mode, aucun niveau). Seul lien sortant : il dépend de `WBP_Interaction` et des IA.

→ **Interprétation :** c'est une **copie de sauvegarde du personnage faite juste avant le reparentage** vers `APersonnageNettoyeur` et l'ajout de Grab/Pull. Il ne sert pas en jeu. Il est probablement **inutile maintenant** que le personnage reparenté fonctionne, mais **je ne le supprime pas** (hors périmètre, décision à prendre par l'orchestrateur/le développeur). Inconvénient à connaître : il apparaît dans les recherches (« Find References » de `WBP_Interaction`, de `IA_Essuyer`…) et devra être mis à jour si on renomme ces assets.

**Pour le vérifier toi-même :** clic droit sur `BP_FirstPersonCharacter_Backup` dans le **Content Browser** → **Visualiseur de références (Reference Viewer)** : rien à gauche (aucun asset ne l'utilise).

---

### 5. Compilation et tests
- Compilation : aucune (pas de C++ ni d'asset modifié).
- Test en jeu : **non réalisé** (partie en lecture seule, pas de Play lancé). Les comportements déduits ci-dessus (Grab impossible sur `BP_ObjetGrab_Test1`, Grab non relâché par le clic) sont **déduits de la lecture** du graphe et du C++, **pas observés en jeu**. Procédure pour les confirmer (développeur ou QA) :
  1. Ouvre `Lvl_FirstPerson`, **Jouer (Play)**.
  2. Vise `BP_ObjetPull_Test`, maintiens **R** : il doit suivre au sol ; relâche **R** : il est lâché. *Attendu : fonctionne.*
  3. Place un `BP_ObjetGrab_Test1` dans le niveau (sans sauvegarder), vise-le, **clic gauche**. *Attendu d'après la lecture : rien ne se passe* (profil sans Grab).
  4. Vise `BP_PreuveNettoyable`, appuie 4 fois sur **E** : la barre monte par quart, des messages de debug bleus s'affichent, puis « MISSION TERMINÉE ! » et la preuve disparaît.

### 6. Git
- Branche : `tache/T000-verification-existant` (déjà active, non changée).
- Commits : aucun (l'orchestrateur s'en charge).
- **À signaler :** un fichier **non suivi** est apparu pendant la session, hors de mon action : `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/0/I6/M8RK6YKWGV6E3Q8C5UHZX3.uasset` (créé le 2026-11-11 à 23:41). D'après son contenu, c'est un **PointLight** ajouté à `Lvl_FirstPerson` dans l'éditeur. Il n'apparaît pas dans la liste des acteurs actuellement chargés (peut-être supprimé depuis sans sauvegarde). Je ne l'ai ni créé ni touché : au développeur de dire s'il doit être commité ou supprimé.

### 7. Résultat et points ouverts

**Écarts avec `doc/00_etat-projet.md` :**
1. ✅ Parent de `BP_FirstPersonCharacter` = `PersonnageNettoyeur` (la ligne ❓ peut passer à ✅).
2. ⚠️ **Grab non testable** : aucun objet n'a le profil `[Grab]` ; `BP_ObjetGrab_Test1` a le profil `[Pull]`, une racine Geometry Collection vide et n'est placé dans aucun niveau.
3. ⚠️ **Relâcher le clic gauche ne lâche pas l'objet** : le *Release Grab* du bloc Grab n'est pas relié. Seul relâcher R lâche (Release Grab de Pull).
4. ⚠️ La « mission terminée » est une logique **Blueprint** du personnage, déclenchée dès la **première** preuve nettoyée à 100 %.
5. ℹ️ `L_Maison01` est un niveau de test de maison, non utilisé par les réglages ; il ne contient que la preuve (pas de Pull/Grab).
6. ℹ️ `BP_FirstPersonCharacter_Backup` = sauvegarde d'avant reparentage, non utilisée — à garder ou supprimer sur décision.
7. ℹ️ La dette n° 4 (`TenterNettoyage` en double) : le Blueprint appelle bien la version du **composant** ; la version du personnage n'est appelée par aucun Blueprint.
8. ℹ️ Le prompt (`AfficherInteraction`) affiche un texte figé « Appuie sur E pour nettoyer » et montre la barre en même temps.

**Petites incohérences de rangement (à traiter plus tard, pas en T000) :** variable widget nommée `NewVar` ; bloc Line Trace + Print String mort dans l'Event Graph ; Print String de debug dans `MettreAJourProgression` ; mesh `Cube2` rangé dans `Materiaux/` ; `ComposantNettoyage` ajouté en Blueprint alors que les autres composants Nettoyeur sont créés en C++.

**Non vérifiable par script (à relever à la main si besoin) :**
- Le **socket** d'attache de `FirstPersonCamera` sur `FirstPersonMesh` (Détails → *Parent Socket*).
- La position exacte des nœuds à l'écran (sans importance fonctionnelle) ; les connexions, elles, ont été lues de façon fiable.
- Le comportement en jeu (aucun Play lancé) — voir la procédure du §5.
