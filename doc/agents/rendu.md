# Journal — rendu

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

## J001 — Matériau de la tache de sang — 2026-11-16

**Objectif :** donner à `BP_TacheSang` un matériau dont l'effacement suit la progression du nettoyage : à chaque essuyage, la tache disparaît des bords vers le centre, avec une fine bande plus sombre et plus mate au front d'effacement (sang étalé par le chiffon), et plus aucun pixel visible à 100 %.
**Étape du GDD :** §5.3 « Sang statique — flaque sur carrelage — nettoyage », §6 nettoyage partiel, étape 6 du plan. Lancement de `rendu` avant le Bloc 2 : décision du développeur pour ce jalon.
**Branche :** `tache/J001-tache-de-sang` (non changée, **aucun commit**, consigne de l'orchestrateur).

> Tout a été fait dans l'éditeur **ouvert**, par le MCP Unreal (`ue_python` = Python exécuté dans l'éditeur, `ue_set_camera`, `ue_screenshot`, `ue_play`). Chaque action est retraduite en clics au §4. Le tableau du §8 résume « demande MCP → résultat → équivalent manuel » pour le compte rendu.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Materiaux/M_TacheSang.uasset` — **créé** — matériau parent (Masked) : couleur, rugosité, AO et masque d'effacement piloté par le paramètre `Progression`.
- `Content/Nettoyeur/Materiaux/MI_TacheSang.uasset` — **créé** — instance de `M_TacheSang`, **aucun paramètre surchargé** (toutes les valeurs = défauts du parent). C'est elle qu'on pose sur le mesh.
- `Content/Nettoyeur/Preuves/BP_TacheSang.uasset` — **modifié** — `MeshPreuve` → Matériaux → Élément 0 : `M_Tache` (provisoire) → **`MI_TacheSang`**.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/O5/…` et `…/B/NR/…` (acteurs `BP_TacheSang_1` / `_2`) — **réenregistrés sans modification de ma part** : la compilation de `BP_TacheSang` les a « ré-instanciés » (Unreal reconstruit les acteurs placés d'un Blueprint recompilé et les marque modifiés). Je les ai enregistrés pour qu'aucune fenêtre « fichiers non enregistrés » ne t'attende ; leurs propriétés n'ont pas changé (pas de surcharge de matériau sur les acteurs, ils suivent le Blueprint).
- `doc/jalons/J001/captures/unreal/11_… à 27_….png` — **créés** — captures (liste au §5).
- `doc/agents/rendu.md` (cette entrée), `doc/notions.md` (4 notions), `doc/taches/J001-jalon-tache-de-sang.md` (critères cochés + état).
- **Non touchés :** le C++, `Art/`, `M_Tache`, `BP_PreuveNettoyable` (le cube), les textures, `SM_TacheSang`, `PointLight_Orange` et tout l'éclairage du niveau, les réglages du projet.

### 2. Implémentation du code
Aucun C++. Le matériau respecte le contrat de `gameplay-cpp` (entrée J001 §4) : Scalar Parameter nommé exactement **`Progression`**, défaut **0**, 0 = sale → 1 = propre, matériau sur le **slot 0**. Le C++ crée un MID (voir [MID](gameplay-cpp.md#notion-mid)) au `BeginPlay` et anime ce paramètre.

#### La logique du graphe (reprise du matériau d'aperçu Blender, journal `blender-modelisation` §4.7)
Pour chaque pixel :
- `écart = Masque − Progression` (Masque = `T_TacheSang_Masque`, 0 hors tache, 0,02 aux gouttes/bords, 0,99 au cœur).
- **Visible si `écart > 0`.** Unreal ne sait pas faire « supérieur à » directement sur l'Opacity Mask ; on écrit `Opacity Mask = saturate(écart × 1000)` avec **Opacity Mask Clip Value = 0,5** : le pixel est gardé si `écart × 1000 > 0,5`, c'est-à-dire si `écart > 0,0005`. C'est la comparaison stricte demandée, avec une marge minuscule.
  - À **Progression = 1** : `écart ≤ 0,99 − 1 < 0` partout → **0 pixel** (vérifié, capture 18). Même si une valeur de masque valait exactement 1 (compression), `1 − 1 = 0` n'est pas `> 0,0005` → masqué aussi.
  - À **Progression = 0** : hors de la tache, `0 − 0 = 0` → masqué (le carré UV autour de la flaque reste invisible) ; dans la tache, `≥ 0,02` → visible.
- **Bande de bord** = `(1 − smoothstep(0 ; LargeurBande ; écart)) × saturate(Progression / 0,02)`, avec `LargeurBande = 0,04` (voir la notion [Smoothstep et bande de bord](#notion-smoothstep-bande)). Elle vaut 1 juste au front d'effacement, 0 au-delà de 0,04 ; le second facteur l'**éteint** tant que Progression < 0,02 (sinon le bord d'une tache intacte serait assombri dès le départ).
- **Couleur de base** = `lerp(BC × TeinteSang ; BC × TeinteSang × 0,35 ; Bande)` → plus sombre dans la bande.
- **Rugosité** = `lerp(ORM.G × RugositeMultiplicateur ; 0,85 ; Bande)` → plus mate dans la bande.
- **Occlusion ambiante** = `ORM.R` ; **Spéculaire** = paramètre `Speculaire` 0,5 (valeur par défaut d'Unreal, exposée pour pouvoir réduire un reflet trop fort sans toucher au parent) ; **Métallique** = 0 (non branché).

Paramètres exposés (tous réglables dans `MI_TacheSang` sans recompiler) :
| Paramètre | Type | Groupe | Défaut | Rôle |
|---|---|---|---|---|
| `Progression` | Scalaire (curseur 0–1) | Nettoyage | 0 | piloté par le C++ ; 0 = sale, 1 = propre |
| `LargeurBande` | Scalaire | Nettoyage | 0,04 | largeur du front assombri (en unités de masque) |
| `AssombrissementBande` | Scalaire | Aspect | 0,35 | multiplicateur de couleur dans la bande |
| `RugositeBande` | Scalaire | Aspect | 0,85 | rugosité dans la bande |
| `RugositeMultiplicateur` | Scalaire | Aspect | 1 | ajuste la rugosité de l'ORM (< 1 = plus brillant) |
| `Speculaire` | Scalaire | Aspect | 0,5 | intensité du reflet spéculaire |
| `TeinteSang` | Vecteur (couleur) | Aspect | blanc (1,1,1,1) | teinte multipliée à la BC (blanc = BC telle quelle) |

**Pourquoi un nouveau matériau parent et pas une instance de `M_Standard` :** `M_Standard` (BC + N + ORM, opaque) n'existe pas encore dans le projet, et la tache a besoin d'un mode de fusion différent (**Masked**) et d'une logique propre (masque d'effacement + bande). Le mode de fusion ne se change pas dans une instance : un parent dédié est donc nécessaire. Il servira de base aux autres traces de sang au sol (Bloc 2) via d'autres instances.

> <a id="notion-masked-opacity-mask"></a>**Notion nouvelle — Blend Mode Masked et Opacity Mask**
> Le **Blend Mode** (mode de fusion) d'un matériau dit comment ses pixels se mélangent à ce qui est derrière. **Opaque** : tout est dessiné. **Translucent** : transparence progressive (coûteuse, tri, pas d'ombres propres). **Masked** : chaque pixel est **soit dessiné, soit jeté**, sans demi-mesure. On branche une valeur sur l'entrée **Masque d'opacité (Opacity Mask)** ; si elle est **supérieure à l'Opacity Mask Clip Value** (0,333 par défaut, ici 0,5), le pixel est gardé, sinon il est jeté. C'est aussi bon marché qu'un opaque et le pixel jeté laisse voir le sol. Exemple : un grillage, des feuilles, ou ici une tache qui « recule » quand on augmente `Progression`. Équivalent Blender : méthode de rendu **Tramé/Clip** avec l'Alpha 0/1.

> <a id="notion-material-instance"></a>**Notion nouvelle — Material vs Material Instance**
> Un **Material** (`M_`) contient le **graphe** : il est compilé en shaders (lent, quelques secondes à chaque modification). Une **Material Instance Constant** (`MI_`) n'a pas de graphe : elle pointe vers un **parent** et ne fait que changer la valeur des **paramètres** que le parent expose (nœuds *Scalar Parameter*, *Vector Parameter*, *Texture Parameter*). Changer une valeur dans une instance est immédiat, sans recompilation. Règle du projet : peu de parents, beaucoup d'instances. En jeu, le C++ fait une copie modifiable de l'instance, un **MID** (voir [MID](gameplay-cpp.md#notion-mid)), pour animer `Progression` tache par tache. Dans l'éditeur d'instance, la **case à cocher** devant un paramètre indique qu'il est surchargé ; décochée, c'est la valeur du parent qui s'applique.

> <a id="notion-smoothstep-bande"></a>**Notion nouvelle — Smoothstep et bande de bord**
> `smoothstep(min ; max ; x)` vaut 0 si `x ≤ min`, 1 si `x ≥ max`, et passe de 0 à 1 **en douceur** (courbe en S) entre les deux. En faisant `1 − smoothstep(0 ; 0,04 ; écart)`, on obtient une valeur qui vaut 1 là où l'écart au seuil est presque nul (le **front** d'effacement) et 0 dès que l'écart dépasse 0,04 : une **bande** qui suit le bord de la tache pendant qu'il recule. On s'en sert comme **Alpha d'un Lerp** pour assombrir la couleur et matifier la rugosité uniquement dans cette bande. Dans Unreal, nœud **SmoothStep** ; dans Blender, **Plage de valeurs** en interpolation **Pas lissé**.

> <a id="notion-sampler-type"></a>**Notion nouvelle — Sampler Type d'un Texture Sample**
> Le nœud **Texture Sample** a un réglage **Sampler Type** qui doit correspondre aux réglages de la texture (sRGB, compression) : `Color` pour une couleur sRGB, `Masks` pour une ORM « Masks (no sRGB) », `Linear Grayscale` pour une texture **Grayscale sans sRGB**. S'il ne correspond pas, le matériau **ne compile pas** et Unreal affiche le matériau par défaut (damier gris). C'est ce qui m'est arrivé avec le masque (§5) : `Grayscale` (réservé aux niveaux de gris **en sRGB**) au lieu de `Linear Grayscale`. Quand tu glisses une texture dans le graphe, Unreal choisit normalement le bon Sampler Type tout seul.

### 3. Configuration
Aucune (pas de Project Settings, pas de `.ini`, pas de post-process ni de lumière modifiés).

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- `ue_status` : un seul éditeur, projet *Nettoyeur*, 5.7.4. Seul agent dans l'éditeur.
- `Content/Nettoyeur/Materiaux/` : `M_Tache`, `M_Mur`, `M_Sol`, `Cube2`, les 3 textures `T_TacheSang_*` ; pas de `M_TacheSang` ni de `M_Standard`.
- `BP_TacheSang` → `MeshPreuve` → Élément 0 = `M_Tache` (surcharge héritée de `BP_PreuveNettoyable`) ; les 2 acteurs placés n'ont pas de surcharge.

#### 4.1 Créer `M_TacheSang`
1. **Navigateur de contenu** → `Contenu/Nettoyeur/Materiaux` → clic droit dans le vide → **Matériau (Material)** → nomme-le `M_TacheSang` → double-clic pour l'ouvrir.
2. Clique dans le vide du graphe (rien de sélectionné) → panneau **Détails** → catégorie **Matériau** :
   - **Blend Mode** = **Masked** ;
   - **Shading Model** = **Default Lit** (laisser) ;
   - **Opacity Mask Clip Value** = **0,5** (dans la même catégorie, sous *Avancé* selon l'affichage) ;
   - *Two Sided* : décoché (laisser, la tache n'est vue que de dessus).
3. Pose les nœuds (clic droit dans le graphe → tape le nom, ou raccourcis : `T` + clic = Texture Sample, `S` + clic = Scalar Parameter, `V` + clic = Vector Parameter, `M` + clic = Multiply, `L` + clic = Lerp, `1` + clic = Constant). Positions indicatives (X, Y) pour retrouver la mise en page de la capture 11 :

| Nœud (nom exact) | Réglages (panneau Détails du nœud) | Position |
|---|---|---|
| **Texture Sample** « BC » | Texture = `T_TacheSang_BC` ; Sampler Type = **Color** | (−1800, −700) |
| **Vector Parameter** | Parameter Name = `TeinteSang` ; Default Value = blanc (1, 1, 1, 1) ; Group = `Aspect` | (−1800, −420) |
| **Multiply** « BC×Teinte » | — | (−1450, −650) |
| **Scalar Parameter** | `AssombrissementBande`, Default Value 0,35, Group `Aspect` | (−1450, −480) |
| **Multiply** « assombri » | — | (−1100, −560) |
| **Lerp** « couleur » (*LinearInterpolate*) | — | (−500, −650) |
| **Texture Sample** « ORM » | Texture = `T_TacheSang_ORM` ; Sampler Type = **Masks** | (−1800, −150) |
| **Scalar Parameter** | `RugositeMultiplicateur`, 1, Group `Aspect` | (−1450, −20) |
| **Multiply** « rugosité » | — | (−1100, −130) |
| **Scalar Parameter** | `RugositeBande`, 0,85, Group `Aspect` | (−1100, 20) |
| **Lerp** « rugosité » | — | (−500, −150) |
| **Scalar Parameter** | `Speculaire`, 0,5, Group `Aspect` | (−500, 60) |
| **Texture Sample** « Masque » | Texture = `T_TacheSang_Masque` ; Sampler Type = **Linear Grayscale** | (−1800, 320) |
| **Scalar Parameter** | `Progression`, Default Value **0**, Slider Min 0, Slider Max 1, Group `Nettoyage` | (−1800, 620) |
| **Subtract** « écart » | — | (−1450, 400) |
| **Multiply** « ×1000 » | B (constante du nœud) = **1000** | (−1100, 280) |
| **Saturate** « opacité » | — | (−800, 280) |
| **Scalar Parameter** | `LargeurBande`, 0,04, Group `Nettoyage` | (−1450, 560) |
| **SmoothStep** | Min (constante) = **0** | (−1100, 460) |
| **OneMinus** (s'affiche `1-x`) | — | (−800, 460) |
| **Divide** « interrupteur » | B (constante) = **0,02** | (−1450, 720) |
| **Saturate** « interrupteur » | — | (−1100, 720) |
| **Multiply** « Bande » | — | (−800, 600) |

   (Les positions sont celles de la capture **avant** un décalage global de −150/−150 fait pour le cadrage ; seule la disposition relative compte.)
4. Câble (glisser d'une sortie vers une entrée) :
   - *Couleur* : BC **RGB** → Multiply BC×Teinte **A** ; TeinteSang (sortie du haut, RGBA) → Multiply BC×Teinte **B** ; Multiply BC×Teinte → Multiply assombri **A** ; AssombrissementBande → Multiply assombri **B** ; Multiply BC×Teinte → Lerp couleur **A** ; Multiply assombri → Lerp couleur **B** ; Multiply Bande → Lerp couleur **Alpha** ; Lerp couleur → **Couleur de base** du nœud résultat.
   - *Rugosité* : ORM **G** (vert) → Multiply rugosité **A** ; RugositeMultiplicateur → Multiply rugosité **B** ; Multiply rugosité → Lerp rugosité **A** ; RugositeBande → Lerp rugosité **B** ; Multiply Bande → Lerp rugosité **Alpha** ; Lerp rugosité → **Rugosité**.
   - *AO / Spéculaire* : ORM **R** (rouge) → **Occlusion ambiante** ; Speculaire → **Spéculaire**.
   - *Effacement* : Masque **R** → Subtract **A** ; Progression → Subtract **B** ; Subtract → Multiply ×1000 **A** ; Multiply ×1000 → Saturate opacité ; Saturate opacité → **Masque d'opacité**.
   - *Bande* : Subtract → SmoothStep **Value** ; LargeurBande → SmoothStep **Max** ; SmoothStep → OneMinus ; OneMinus → Multiply Bande **A** ; Progression → Divide **A** ; Divide → Saturate interrupteur ; Saturate interrupteur → Multiply Bande **B**.
5. **Appliquer (Apply)** dans la barre d'outils (compile le matériau), puis **Enregistrer** (`Ctrl+S`). Vérifie qu'il n'y a pas de message rouge dans **Statistiques (Stats)** en bas.

Contrôle fait par MCP après construction : 23 nœuds ; entrées du nœud résultat = Lerp (couleur), Lerp (rugosité), Saturate (masque d'opacité), Texture Sample ORM canal R (AO), Speculaire ; Blend Mode = Masked, Clip = 0,5 ; paramètres = `Progression, LargeurBande, AssombrissementBande, RugositeMultiplicateur, RugositeBande, Speculaire` + `TeinteSang`.

#### 4.2 Créer `MI_TacheSang`
1. **Navigateur de contenu** → clic droit sur `M_TacheSang` → **Créer une instance de matériau (Create Material Instance)** → nomme-la `MI_TacheSang`.
2. Double-clic : panneau **Détails** → **Général → Parent** = `M_TacheSang` (déjà rempli). Les groupes **Aspect** et **Nettoyage** listent les 7 paramètres, **tous décochés** (valeurs du parent). **Rien à modifier** (§4.4).
3. **Enregistrer**.

#### 4.3 Poser `MI_TacheSang` sur `BP_TacheSang`
1. Double-clic sur `Content/Nettoyeur/Preuves/BP_TacheSang`. Comme c'est un Blueprint « de données uniquement », l'éditeur s'ouvre sur **Valeurs par défaut de classe** (capture 13). (Dans l'éditeur complet : panneau **Composants** → **MeshPreuve** → **Détails**.)
2. Catégorie **Matériaux** → **Élément 0** : liste déroulante → choisis **`MI_TacheSang`** (à la place de `M_Tache`). La flèche jaune « réinitialiser » apparaît : c'est une **surcharge** par rapport au parent `BP_PreuveNettoyable`, qui garde `M_Tache` pour le cube.
3. **Compiler** → **Enregistrer**.
4. Vérifié par MCP : `BP_TacheSang_1` et `BP_TacheSang_2` affichent `MI_TacheSang` (ils suivent le Blueprint) ; `BP_PreuveNettoyable` (le cube placé) affiche toujours `M_Tache`.

Pourquoi le Blueprint et pas le mesh : la surcharge du Blueprint passe **devant** le matériau du slot du mesh `SM_TacheSang` (voir journal `editeur-contenu` §7). Je n'ai pas modifié le slot de `SM_TacheSang` (WorldGridMaterial) : c'est seulement l'aperçu du Content Browser, sans effet en jeu ; à faire si on veut une vignette propre (point ouvert).

#### 4.4 Aspect sous l'éclairage du niveau
Vue rapprochée depuis la hauteur des yeux du joueur (370 cm, tache à 1,6 m) et de dessus. Constat : sang **rouge très sombre**, bien lisible sur le sol éclairé en orange par `PointLight_Orange` (non suivi, non touché) ; cœur légèrement plus clair et brillant, pas de reflet bleu du ciel visible à cet angle. **Aucun paramètre d'instance modifié** : les valeurs par défaut conviennent. Les leviers, si l'éclairage final change : `RugositeMultiplicateur` < 1 pour un cœur plus « mouillé », `Speculaire` < 0,5 si un reflet bleuté du ciel apparaît, `TeinteSang` pour corriger la couleur. La lumière orange très forte du niveau empêche de juger la couleur « vraie » : à revoir sous l'éclairage définitif de l'appartement (A003).

#### 4.5 Test visuel de la progression dans l'éditeur (sans Play)
1. Ouvre `MI_TacheSang` → groupe **Nettoyage** → coche **Progression** et mets **0**, puis **0,25**, **0,5**, **0,75**, **1** : le viewport du niveau se met à jour immédiatement.
2. Captures 14 à 18 (caméra en (110, 0, 320), tangage −72°, au-dessus de `BP_TacheSang_1`).
3. **Décoche** Progression (retour à la valeur du parent, 0) → **Enregistrer** : l'instance est revenue exactement à son état de création (vérifié : 0 paramètre surchargé, Progression lue = 0).

Observé : 0 → tache entière + 6 gouttes ; 0,25 → les gouttes ont disparu, le bord a reculé ; 0,5 → environ la moitié, bord irrégulier ; 0,75 → un petit îlot central ; 1 → **plus aucun pixel**.

### 5. Compilation et tests
- **Compilation du matériau.** Premier essai : *« Failed to compile Material … Sampler type is Grayscale, should be Linear Grayscale for T_TacheSang_Masque »* dans l'Output Log → le matériau s'affichait en **damier gris** (matériau par défaut). Correction : Texture Sample du masque → **Sampler Type = Linear Grayscale** (la texture est Grayscale **sans sRGB**). Après correction : compilation sans avertissement, tache rouge sombre affichée. Voir la notion [Sampler Type](#notion-sampler-type).
- `BP_TacheSang` : compilé sans erreur.
- **Test 1 — éditeur** (MI à 0 / 0,25 / 0,5 / 0,75 / 1) : conforme (§4.5).
- **Test 2 — Simuler (Simulate)** : `ue_play` lance en fait le mode **Simuler** (pas de joueur). Au démarrage : chaque tache a un `MID_MI_TacheSang_0` sur son slot 0 (le C++ l'a créé), `ProgressionNettoyage` = 0, Tick désactivé. J'ai appelé `Essuyer()` sur `BP_TacheSang_1` (équivalent : 4 appuis sur E). Mesures image par image (rappel Python à chaque frame) :
  | Essuyage | Valeur `Progression` du MID au fil du temps | Fin | Tick après |
  |---|---|---|---|
  | 2e (0,25 → 0,5) | 0,294 à 0,07 s · 0,363 à 0,18 s · 0,422 à 0,28 s · 0,483 à 0,37 s | **0,5 à 0,41 s** | désactivé |
  | 4e (0,75 → 1) | 0,772 à 0,04 s · 0,858 à 0,17 s · 0,924 à 0,28 s · 0,977 à 0,36 s | **1,0 à 0,42 s** | — |
  Au 4e : jusqu'à 0,36 s l'acteur est visible avec collision *Query Only* ; à 0,42 s, `hidden` = vrai et collision = **No Collision** ; un rayon vertical sur la tache touche le **sol** (`StaticMeshActor_59`). Captures 19–22 (la 20 a été prise **pendant** le fondu du 3e essuyage).
- **Test 3 — Jouer (PIE)** : lancé par `LevelEditorSubsystem → editor_request_begin_play` (= bouton **Jouer**). Le personnage apparaît en (0, 0, 308). J'ai orienté la vue du joueur vers `BP_TacheSang_1` (rotation de contrôle : tangage −45,5°) — la visée réelle (sweep du `InteractionComponent`) donne `GetCurrentFocus() = BP_TacheSang_1` et le prompt **« E : Nettoyer »** s'affiche (capture 23). Puis 4 appels à `ComposantNettoyage.TenterNettoyage()` (la fonction que déclenche la touche E ; **la touche elle-même n'a pas été simulée**) : la barre en haut à gauche avance d'un quart à chaque fois, la tache s'efface en 0,4 s (mesuré au 1er : 0,041 → 0,243 en 0,39 s, 0,25 à 0,44 s), au 4e elle disparaît, la collision est coupée et le focus passe au sol (`SM_Cylinder`) ; captures 24–27.
- **Non testé** : la vraie touche E au clavier, les appuis rapides, le cube `BP_PreuveNettoyable` après mes changements (non modifié), le coût GPU (`stat GPU` non relevé : un seul petit mesh Masked, coût négligeable attendu — à mesurer quand il y aura plusieurs taches).
- Après les tests : Play arrêté, `MI_TacheSang` remis à son état enregistré, **aucun asset modifié pendant les tests n'a été enregistré** (les valeurs du MID et l'état des acteurs en jeu n'existent que pendant le Play).

Captures (`doc/jalons/J001/captures/unreal/`, toutes relues) :
| Fichier | Contenu | Outil |
|---|---|---|
| `11_M_TacheSang_graphe_materiau.png` | Éditeur de matériau : graphe complet (23 nœuds), Blend Mode Masked | `ue_python` (ouvrir l'éditeur) + capture de fenêtre (PrintWindow) |
| `12_MI_TacheSang_parametres.png` | Éditeur d'instance : parent `M_TacheSang`, groupes Aspect / Nettoyage, `Progression` 0 | idem |
| `13_BP_TacheSang_materiau_element0_MI_TacheSang.png` | Valeurs par défaut de `BP_TacheSang` : `SM_TacheSang`, Élément 0 = `MI_TacheSang` (surcharge) | idem |
| `14_` à `18_niveau_progression_000 / 025 / 050 / 075 / 100.png` | Tache 1 vue de dessus, Progression de l'instance à 0 → 1 | `ue_set_camera` + `ue_screenshot` |
| `19_simulate_apres_essuyage_1_sur_4.png` | Mode Simuler, après `Essuyer()` n° 1 (MID à 0,25) | `ue_play` + `ue_screenshot` |
| `20_simulate_essuyage_3_pendant_le_fondu.png` | Pendant le fondu 0,5 → 0,75 | idem |
| `21_simulate_apres_essuyage_3_sur_4.png` | Fin du 3e (0,75) | idem |
| `22_simulate_apres_essuyage_4_sur_4_masquee.png` | Après le 4e : plus rien | idem |
| `23_pie_visee_prompt_E_Nettoyer.png` | En jeu : tache visée, prompt « E : Nettoyer » | Play + capture de fenêtre |
| `24_` à `26_pie_apres_E_1 / 2 / 3_sur_4.png` | En jeu après 1, 2, 3 nettoyages : tache réduite, barre 25 / 50 / 75 % | idem |
| `27_pie_apres_E_4_sur_4_tache_disparue.png` | En jeu après le 4e : tache disparue, plus de prompt, « MISSION TERMINÉE ! » | idem |

Comment les captures ont été faites : `ue_screenshot` ne capture que le viewport de l'éditeur (il ne voit pas l'image du joueur en PIE ni les éditeurs d'assets) et a besoin que la fenêtre d'Unreal soit **au premier plan**. Pour le PIE et les éditeurs, capture de la **fenêtre Windows** (PowerShell `PrintWindow`, l'équivalent de `Win+Maj+S` → Fenêtre). Dans l'éditeur de matériau, le panneau **Substrat** a été fermé (croix de l'onglet ; on le rouvre par **Fenêtre → Substrat**) et le graphe cadré à la molette (zoom −5). Le texte rouge « Video memory has been exhausted » est un avertissement de la carte graphique, sans rapport.

### 6. Git
- Branche `tache/J001-tache-de-sang` (active, non changée). **Aucun commit** (consigne).
- À committer par l'orchestrateur : `M_TacheSang.uasset`, `MI_TacheSang.uasset`, `BP_TacheSang.uasset` (avec les autres fichiers J001), les captures 11–27, ce journal, `doc/notions.md`, la fiche J001. Message proposé : `J001: creer M_TacheSang / MI_TacheSang et les poser sur BP_TacheSang`.

### 7. Résultat et points ouverts
- **Fonctionne (observé)** : effacement des bords vers le centre piloté par `Progression` ; 0 pixel à 1 ; animation 0,4 s par le C++ via le MID ; masquage + collision coupée à la fin du 4e nettoyage ; prompt et barre en jeu.
- **Bande de bord** : présente dans le graphe, mais **peu visible** sur les captures : le sang est déjà très sombre (×0,35 d'un rouge sombre) et la lumière orange écrase les nuances. Sous un éclairage neutre, elle devrait ressortir ; sinon, augmenter `LargeurBande` (0,06) ou remonter `AssombrissementBande` (0,5) dans l'instance.
- **« MISSION TERMINÉE ! » après une seule tache nettoyée** (capture 27) alors que `BP_TacheSang_2` et le cube restent : la logique de mission (hors de mon périmètre) semble se terminer dès qu'une preuve est nettoyée. À signaler à `gameplay-cpp` / l'orchestrateur.
- Le slot de `SM_TacheSang` garde `WorldGridMaterial` (seulement la vignette du Content Browser) : y poser `MI_TacheSang` est un plus facultatif (`editeur-contenu` ou moi, sur demande).
- Les 4 notions ci-dessus ont été ajoutées à `doc/notions.md` (consigne de l'orchestrateur pour ce jalon).

### 8. Tableau pour le compte rendu : demande MCP → résultat → équivalent manuel
| # | Demande MCP (outil + paramètres essentiels) | Résultat | Équivalent manuel |
|---|---|---|---|
| 1 | `ue_status` | 1 éditeur, *Nettoyeur*, 5.7.4 | — |
| 2 | `ue_python` : `AssetTools.create_asset('M_TacheSang', '/Game/Nettoyeur/Materiaux', Material, MaterialFactoryNew)` ; `blend_mode = BLEND_MASKED`, `opacity_mask_clip_value = 0.5` | Matériau vide créé, Masked | Content Browser → clic droit → Matériau ; Détails → Blend Mode Masked, Clip 0,5 |
| 3 | `ue_python` : 23 × `MaterialEditingLibrary.create_material_expression`, `connect_material_expressions`, `connect_material_property` ; `recompile_material` | Graphe complet ; **1re compilation en échec** (Sampler Type) | Poser et câbler les nœuds (§4.1), Appliquer |
| 4 | `ue_python` : Texture Sample du masque `sampler_type = SAMPLERTYPE_LINEAR_GRAYSCALE` + recompilation | Compilation OK, tache rouge | Détails du Texture Sample → Sampler Type → Linear Grayscale |
| 5 | `ue_python` : `create_asset('MI_TacheSang', …, MaterialInstanceConstant)` + `set_material_instance_parent` | Instance créée | Clic droit sur M_TacheSang → Créer une instance de matériau |
| 6 | `ue_python` : composant gabarit `…Default__BP_TacheSang_C:MeshPreuve` → `override_materials = [MI_TacheSang]`, `compile_blueprint`, `save_loaded_asset` | Élément 0 = MI_TacheSang ; les 2 acteurs suivent | BP_TacheSang → MeshPreuve → Matériaux → Élément 0 → MI_TacheSang ; Compiler, Enregistrer |
| 7 | `ue_set_camera` (110, 0, 320 ; tangage −72) + `ue_python` `set_material_instance_scalar_parameter_value('Progression', x)` + `ue_screenshot` ×5 | Captures 14–18 ; 0 pixel à 1 | Ouvrir MI → cocher Progression → 0…1 ; `Win+Maj+S` |
| 8 | `ue_python` `clear_all_material_instance_parameters` + save | MI revenue à l'état de création | Décocher Progression, Enregistrer |
| 9 | `ue_play` (→ mode Simuler) + `ue_python` `actor.call_method('Essuyer')` + rappel par frame (`register_slate_post_tick_callback`) | MID animé 0,4 s ; masquage et collision coupée au 4e | Simuler (`Alt+S`) — à la main on teste plutôt en Play avec E |
| 10 | `ue_python` `LevelEditorSubsystem.editor_request_begin_play()` ; `PlayerController.set_control_rotation` ; `ComposantNettoyage.tenter_nettoyage()` ×4 ; capture de fenêtre | Prompt, barre, effacement, disparition en jeu | Jouer (`Alt+P`), viser la tache, appuyer 4 fois sur E |
| 11 | `ue_python` `editor_request_end_play()` (l'outil `ue_stop_play` a échoué : fonction absente en 5.7) | Play arrêté | Bouton **Arrêter** (`Échap`) |
| 12 | `ue_python` `AssetEditorSubsystem.open_editor_for_assets` + molette/clics simulés + PrintWindow | Captures 11–13 | Double-clic sur l'asset, cadrer, `Win+Maj+S` |

Extraits de code `ue_python` réellement exécutés (raccourcis aux lignes essentielles) :

```python
# (a) Effacement : écart = Masque - Progression ; Opacity Mask = saturate(écart x 1000), Clip 0,5
sub = n(E.MaterialExpressionSubtract, -1000, 500)
MEL.connect_material_expressions(msk, 'R', sub, 'A')
MEL.connect_material_expressions(prog, '', sub, 'B')
mulO = n(E.MaterialExpressionMultiply, -700, 650); mulO.set_editor_property('const_b', 1000.0)
MEL.connect_material_expressions(sub, '', mulO, 'A')
satO = n(E.MaterialExpressionSaturate, -500, 650); MEL.connect_material_expressions(mulO, '', satO, '')
MEL.connect_material_property(satO, '', P.MP_OPACITY_MASK)
```

```python
# (b) Surcharge du slot 0 dans le Blueprint (composant gabarit hérité du C++)
c = unreal.find_object(None, '/Game/Nettoyeur/Preuves/BP_TacheSang.Default__BP_TacheSang_C:MeshPreuve')
c.modify()
c.set_editor_property('override_materials', [mi])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_loaded_asset(bp)
```

```python
# (c) Mesure de l'animation en jeu : une ligne par image pendant 0,7 s après l'essuyage
def cb(dt):
    t = unreal.GameplayStatics.get_time_seconds(w) - t0
    unreal.J001_LOG.append((round(t, 3), round(mid.get_scalar_parameter_value('Progression'), 3),
                            a.get_editor_property('hidden'), str(c.get_collision_enabled())))
    if t > 0.7:
        unreal.unregister_slate_post_tick_callback(unreal.J001_H)
unreal.J001_H = unreal.register_slate_post_tick_callback(cb)
a.call_method('Essuyer')
```
