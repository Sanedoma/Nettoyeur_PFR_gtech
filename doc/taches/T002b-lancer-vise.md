# T002b — Lancer visé : trajectoire transparente et puissance à la molette

**Statut :** Validé QA — en attente du développeur (2026-12-08, recontrôle après correction R1, `0b2fd89` : R1 levée, R3 levée, R2 à finir par le développeur avec `stat unit`, test w à faire par le développeur ; rapport `doc/agents/qa.md`, section « Correction R1 »). Code compilé (`aeff390`, puis `0b2fd89`).
**Agents :** `gameplay-cpp` (code), puis `editeur-contenu` (+ `rendu` pour le matériau si besoin), puis `qa`
**Branche :** `tache/T002b-lancer-vise`, depuis `tache/T004-nettoyage-preuves` (D016)
**Étape du GDD :** §6.2 (« Lancer : impulsion limitée et prévisible »), §11 étape 3

## Demande du développeur (2026-12-08)
- **Maintenir clic gauche** : porter l'objet (inchangé).
- **Clic droit** pendant qu'on porte : entrer en **mode lancer** (un second clic droit l'annule).
- En mode lancer : une **trajectoire transparente** montre où l'objet va retomber (arc + point d'impact) ; la **molette** règle la puissance entre un minimum et `MaxLaunchSpeed`.
- **Relâcher clic gauche** en mode lancer = lancer ; hors mode lancer = simple lâcher (inchangé).

## Travail attendu
Voir la section « Reprise : lancer visé » de `doc/taches/T002-lancer-objet.md` (travail `gameplay-cpp` et `editeur-contenu` détaillé).

## Fichiers / assets autorisés
`InteractionComponent.h/.cpp` (et un nouveau composant d'affichage de trajectoire si c'est plus propre, ex. `Source/Nettoyeur/Carry/TrajectoireLancerComponent.*`), `WidgetInteraction.*` (seulement si le prompt doit montrer la puissance), `PersonnageNettoyeur.*` (création du composant), `IA_Lancer`, nouvel `IA_PuissanceLancer`, `IMC_Default`, `BP_FirstPersonCharacter` (graphe d'entrée), nouveau `M_TrajectoireLancer`.

## Critères d'acceptation
- [x] Clic droit en portant affiche l'arc transparent ; il suit la caméra en direct. — QA : 8 → 44 → 40 instances selon la visée, le disque suit. **R1 levée (`0b2fd89`)** : l'objet se décale en bas à droite, et l'arc et le disque sont visibles à −25° et −8° (captures dans le rapport QA)
- [x] La molette allonge / raccourcit l'arc ; la puissance reste entre min et max. — QA : 0,6 → 0,5 par cran injecté ; butées 0,0 et 1,0 ; 20 / 40 / 58 points pour P 0 / 0,5 / 1
- [x] Relâcher clic gauche lance l'objet ; il retombe près du point montré (sol plat, écart < 50 cm). — QA : écart de 21 / 12 / 14 cm pour P 0,5 / 0,3 / 0,8 ; vitesses 900 / 660 / 1260 cm/s comme la formule ; recontrôle après R1 : 15,5 / ≈ 10 / 24,9 cm pour P 0,6 / 0,3 / 0,9, et 34,1 cm si l'on relâche pendant la glissade
- [x] Hors mode lancer, relâcher clic gauche lâche simplement l'objet ; un 2e clic droit annule le mode. — QA : 2e IA_Lancer → mode faux, objet tenu ; relâcher → vitesse inchangée
- [x] L'arc disparaît après le lancer, au lâcher et si l'objet est perdu. — QA : 0 instance après lancer, lâcher, annulation, Launch() ; objet perdu vérifié par relecture
- [x] Un objet sans `Launch` dans son profil n'entre pas en mode lancer. — QA : `BP_ObjetGrab_SansLancer` [Grab], Pull et sans rien tenir : mode faux, 0 instance
- [ ] Pas de baisse de FPS visible (`stat unit`). — QA : `stat unit` n'est pas lisible par MCP. Mesure de remplacement, éditeur au premier plan : **22,5 ms/image** hors mode lancer contre **21,3 ms/image** en mode lancer avec 56 instances, donc pas de différence mesurable. **Relevé de Game, Draw et GPU à faire par le développeur (R2)**
- [x] Nettoyage, Pull, preuves et score inchangés ; journaux conformes. — QA : empreinte neutralisée et cachée, score 100 → 36,4 % ; Pull et prompt OK ; journal gameplay-cpp §5/§7 à mettre à jour (« non compilé »)

## Réalisé par `gameplay-cpp` (2026-12-08)
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T002b.
- `UInteractionComponent` : mode lancer (`BasculerModeLancer`, `AjusterPuissanceLancer`, `IsModeLancer`), réglages *Interaction | Lancer vise* (`PuissanceLancer` 0,6, `PuissanceMinimale` 0,2, `PasMolette` 0,1, `TempsMaxPrediction` 3 s, `RayonPredictionMax` 15 cm), delegates `OnModeLancerChanged(bool)` / `OnPuissanceLancerChanged(float)`. `ReleaseGrab` lance en mode lancer, lâche sinon. `Launch()` inchangé (lancer direct pleine vitesse).
- Vitesse visée = `Lerp(PuissanceMinimale × Vmax, Vmax, PuissanceLancer)`, `Vmax` = `Min(LaunchImpulse / masse, MaxLaunchSpeed)` (formule T002) ; même fonction pour la prédiction et le lancer ; le lancer **impose** la vitesse (`SetPhysicsLinearVelocity`).
- Prédiction `PredictProjectilePath` dans `UpdateHold` (mode lancer seulement), depuis le centre de l'objet, canal de collision de l'objet, joueur et objet ignorés.
- Nouveau `UTrajectoireLancerComponent` (`Source/Nettoyeur/Carry/`, enfant d'Instanced Static Mesh) créé par `APersonnageNettoyeur` sous le nom **TrajectoireLancer** : points de l'arc + marqueur d'impact aplati ; mesh par défaut `/Engine/BasicShapes/Sphere` ; pas de collision, pas d'ombre ; vide hors mode lancer.
- `WidgetInteraction.*` non modifié (prompt masqué pendant la tenue).

## Compilation (à faire en premier)
Nouvelle classe + nouvelles `UPROPERTY`/`UFUNCTION` : **fermer l'éditeur**, puis Build.bat depuis PowerShell (commande `CLAUDE.md` §7). Live Coding ne suffit pas. Attendu : `Result: Succeeded`, 0 erreur, 0 avertissement. Rouvrir l'éditeur : `BP_FirstPersonCharacter` doit compiler sans erreur et montrer un composant hérité **TrajectoireLancer**.

## À faire par `editeur-contenu` (après compilation)
### 1. Input Action `IA_PuissanceLancer`
1. **Content Browser** → `Content/Input/Actions/` → clic droit dans le vide → **Input** → **Input Action**. Nomme-la **`IA_PuissanceLancer`**.
2. Double-clic → **Détails** → **Action** → **Type de valeur (Value Type)** = **Axis1D (float)**. Aucun *Trigger*, aucun *Modifier*. Enregistre.
3. Ouvre `Content/Input/IMC_Default` → bouton **+** à côté de **Mappings** → dans la nouvelle ligne, choisis **`IA_PuissanceLancer`** → clique l'icône clavier de la ligne puis tourne la molette, ou choisis dans la liste **Mouse Wheel Axis** (*Axe de la molette de la souris*). Aucun *Trigger* ni *Modifier*. Enregistre.
4. `IA_Lancer` reste sur le **clic droit** (rien à changer dans l'IMC).

### 2. Graphe de `BP_FirstPersonCharacter` (à décrire au développeur, nœud par nœud)
Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → **Event Graph**.
- **Bloc Lancer** (`Ctrl+F` → « IA_Lancer ») : supprime le fil **Started → Launch** (clic sur le fil + `Suppr`, ou `Alt+clic` sur la broche). Clic droit dans le vide → tape « Basculer Mode Lancer » → nœud **Basculer Mode Lancer** (catégorie *Interaction | Lancer vise*, cible *Interaction Component*). Relie :
  - **Started** de *EnhancedInputAction IA_Lancer* → **exec (entrée)** de *Basculer Mode Lancer* ;
  - **Interaction Component** (nœud *Get InteractionComponent* du bloc) → **Target** de *Basculer Mode Lancer*.
  Le nœud *Launch* peut être supprimé du graphe (la fonction C++ reste disponible).
- **Bloc Puissance** (nouveau) : clic droit → **EnhancedInputAction IA_PuissanceLancer** ; clic droit → **Get InteractionComponent** (variable héritée) ; clic droit → **Ajuster Puissance Lancer**. Relie :
  - **Triggered** de *IA_PuissanceLancer* → **exec (entrée)** de *Ajuster Puissance Lancer* ;
  - **Action Value** (float) de *IA_PuissanceLancer* → **Valeur Molette** de *Ajuster Puissance Lancer* ;
  - **Interaction Component** → **Target**.
  (Triggered, pas Started : chaque cran de molette est un nouveau déclenchement ; avec Started, deux crans rapides pourraient n'en compter qu'un.)
- **Bloc Grab** : vérifier que **Completed** (et **Canceled**) de *IA_Grab* → **Release Grab** est toujours branché (T002). C'est lui qui lance en mode lancer : rien à ajouter.
- **Compile** (0 erreur, 0 avertissement) puis **Save**.

### 3. Matériau `M_TrajectoireLancer` (`editeur-contenu`, ou à confier à `rendu`)
1. `Content/Nettoyeur/Materiaux/` (ou le dossier matériaux du projet) → clic droit → **Material** → **`M_TrajectoireLancer`**.
2. Nœud principal → **Détails** : **Blend Mode** = **Translucent** ; **Shading Model** = **Unlit** ; **Utilisation (Usage)** → cocher **Used with Instanced Static Meshes**.
3. Graphe : un **Constant3Vector** blanc cassé ou bleu clair (ex. 0,8 / 0,9 / 1) → **Emissive Color** ; un **Constant** **0,35** → **Opacity**. Paramètres facultatifs (couleur, opacité) si `rendu` veut une instance.
4. Enregistre. Dans `BP_FirstPersonCharacter` → panneau **Composants** → **TrajectoireLancer** (hérité) → **Détails** → **Materials** → **Element 0** = `M_TrajectoireLancer`. **Static Mesh** = laisser **Sphere** (`/Engine/BasicShapes/Sphere`, mis par le C++). Compile, Save.
5. Réglages d'apparence facultatifs sur le même composant, catégorie **Trajectoire** : `Espacement Points` (25 cm), `Taille Point` (4 cm), `Taille Marqueur` (30 cm), `Epaisseur Marqueur` (1 cm), `Nombre Points Max` (64). Réglages de jeu sur **InteractionComponent** → *Interaction | Lancer vise*.

### 4. Objet de test
`BP_ObjetGrab_Test1` (profil Grab + Launch, 25 kg) suffit. Pour vérifier « un objet sans Launch n'entre pas en mode lancer », il faut un objet Grab **sans** Launch : `BP_ObjetPull_Test` n'a que Pull ; si aucun objet Grab-sans-Launch n'existe, placer une 2e instance de `BP_ObjetGrab_Test1` et retirer **Lancer** de son profil **sur l'instance** (Détails de l'instance → ProfilInteractions → Allowed Interactions).

## Réalisé par `editeur-contenu` (2026-12-08)
Détail et gestes manuels : `doc/agents/editeur-contenu.md`, entrée T002b. Aucun commit.
- [x] `BP_FirstPersonCharacter` compile sans erreur ni avertissement avec la DLL de `aeff390` ; composant hérité **TrajectoireLancer** présent (Sphere, NoCollision, Cast Shadow décoché).
- [x] `Content/Input/Actions/IA_PuissanceLancer` (Axis1D, sans trigger ni modifier) ; `IMC_Default` ligne 16 = `IA_PuissanceLancer` ← **Mouse Wheel Axis** (molette libre auparavant ; lignes 0-15 inchangées).
- [x] `Content/Nettoyeur/Materiaux/M_TrajectoireLancer` : Translucent, Unlit, Used with Instanced Static Meshes, Emissive (0,8 ; 0,9 ; 1), Opacity 0,35 ; assigné à **TrajectoireLancer → Materials → Element 0** dans `BP_FirstPersonCharacter`.
- [x] `BP_ObjetGrab_Test1` (instance) déplacé de (−600, 1650, 1) à **(200, −150, 211)**, sur la plateforme de départ, ~2,5 m devant-droite du joueur.
- [ ] **Graphe à monter par le développeur** (procédure ci-dessous, aussi dans le journal §4.7).
- [ ] **Objet Grab sans Launch : aucun dans le niveau** → test **g** impossible en l'état. Proposition (décision orchestrateur) : 2e instance de `BP_ObjetGrab_Test1` en (200, 150, 211), libellé `BP_ObjetGrab_SansLancer`, *InteractionProfile → Allowed Interactions* = [Grab] **sur l'instance**.

### Procédure du graphe (développeur)
Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → **Event Graph**.
- **Bloc Lancer** (`Ctrl+F` → « IA_Lancer » ; nœud vers (3632, −1296), sous le bloc *IA_Essuyer*, à droite du cadre « Jump Input ») : sélectionne **Launch** (à droite) → **Suppr**. Depuis la broche **Interaction Component** du *Get InteractionComponent* du bloc → lâche dans le vide → **Basculer Mode Lancer**. Relie **Started** de *IA_Lancer* → **exec** de *Basculer Mode Lancer*.
- **Bloc Puissance** (nouveau, à poser vers (4500, −1300)) : clic droit → **EnhancedInputAction IA_PuissanceLancer** ; **Get InteractionComponent** (glisser depuis *Mon Blueprint → Composants*, ou réutiliser celui du bloc Lancer) ; depuis sa broche → **Ajuster Puissance Lancer**. Relie **Triggered** → **exec** ; **Action Value** → **Valeur Molette** ; **Interaction Component** → **Target**.
- **Bloc Grab** (`Ctrl+F` → « IA_Grab », vers (2864, −368)) : **vérifier seulement** — Completed **et** Canceled → *Release Grab* (déjà en place, relevé le 2026-12-08).
- **Compiler** (0 erreur, 0 avertissement) → **Enregistrer**. Capture des blocs Lancer et Puissance pour `qa`.

## À vérifier par `qa`
### Consignes (rappel T004)
- **Pas de fonctions Python branchées sur des delegates en PIE** (`OnModeLancerChanged`, `OnPuissanceLancerChanged`, `OnHoldChanged`…).
- **Pas de `set_editor_property` sur des composants en PIE** (ex. `PuissanceLancer`, `bModeLancer`) : régler les valeurs **avant** Play dans les Détails, ou passer par les fonctions (`AjusterPuissanceLancer`).
- Lecture par MCP autorisée : `ue_screenshot`, positions d'acteurs (`ue_get_actor`), log.

### 0. Compilation et chargement
- Build.bat éditeur fermé : Succeeded, 0 erreur, 0 avertissement. `BP_FirstPersonCharacter` et les assets de T002/T004 compilent sans avertissement ; le composant **TrajectoireLancer** apparaît (hérité) avec Static Mesh = Sphere, collision *NoCollision*, *Cast Shadow* décoché.

### 1. Tests au clavier / souris (développeur ou qa)
| # | Action | Attendu |
|---|---|---|
| a | Tenir `BP_ObjetGrab_Test1` (clic gauche maintenu), clic droit | arc de points transparents + disque au point d'impact ; ils suivent la caméra en direct, l'objet reste tenu |
| b | En mode lancer, molette avant / arrière | l'arc s'allonge / raccourcit d'un pas par cran ; en butée (10 crans), il ne bouge plus |
| c | Molette hors mode lancer (objet tenu ou non) | aucun effet, pas d'erreur |
| d | En mode lancer, relâcher clic gauche face à un sol plat dégagé | l'objet part et touche le sol **à moins de 50 cm** du disque (mesure : capture au moment du relâchement, puis position de l'acteur après l'impact via `ue_get_actor` ; distance horizontale centre-objet / centre-disque) ; arc et disque disparaissent au relâchement |
| e | Tenir, clic droit, clic droit | 2e clic droit = arc caché, objet toujours tenu ; relâcher clic gauche = **simple lâcher** (l'objet tombe devant) |
| f | Tenir sans clic droit, relâcher clic gauche | simple lâcher, comme avant (aucun arc vu) |
| g | Tenir un objet Grab **sans** Launch, clic droit | rien : pas d'arc, l'objet reste tenu ; relâcher = simple lâcher |
| h | Tirer un objet en Pull (R), clic droit | rien (pas d'arc) |
| i | Clic droit sans rien tenir | rien |
| j | Mode lancer actif, viser près d'un mur proche (< 1 m) | disque sur le mur, orienté selon le mur ; relâcher = l'objet tape le mur, ne le traverse pas |
| k | Mode lancer, lancer très loin (puissance max, viser haut, grand espace) | l'arc peut s'arrêter en l'air (64 points × 25 cm) ou au bout de 3 s ; le disque, s'il y a impact, reste au bon endroit ; pas d'erreur |
| l | Mode lancer actif, puis **Stop** (fin de Play) sans relâcher | pas de plantage, pas d'erreur ni d'avertissement dans le log. (La perte d'objet par destruction n'a pas de moyen de test propre en PIE : relecture de `UpdateHold` / `MettreAJourTrajectoire`, qui coupent le mode si l'objet n'est plus tenu ou plus lançable.) |
| m | Mode lancer, regarder le plafond / ses pieds | arc cohérent (vers le haut il retombe derrière/devant ; vers le bas, impact au sol tout près) ; pas de disque à l'intérieur du joueur |
| n | `stat unit` avant / pendant le mode lancer | pas de hausse visible de *Game* ni *Draw* (quelques dixièmes de ms au plus) |

### 1 bis. Correction R1 — objet décalé en mode lancer (`gameplay-cpp`, 2026-12-08, à recompiler éditeur fermé)
Nouveau réglage : **InteractionComponent → Interaction | Lancer vise → Decalage Mode Lancer** = (−40, 35, −35), repère caméra (X avant, Y droite, Z haut). Détail : `doc/agents/gameplay-cpp.md`, T002b, « Correction après QA (R1) ».
| # | Action | Attendu | Résultat QA |
|---|---|---|---|
| o | Tenir `BP_ObjetGrab_Test1`, clic droit | l'objet **glisse** (sans saut) vers le bas à droite de l'écran en ≈ 0,5 s ; le réticule est dégagé | ✅ QA : glissade progressive (146,5 ; 3,6 ; −8,7) à 54 ms, puis (110,7 ; 35 ; −40), réticule dégagé |
| p | Mode lancer, visée vers le sol à 2–3 m (pitch ≈ −25°) puis ≈ −8°, objet stabilisé | arc **et** disque visibles (à gauche de l'objet, sous le réticule) — c'est le cas qui échouait en R1 | ✅ QA : à −25° (8 instances) et à −8° (17), arc et disque visibles à gauche du cube ; contraste faible sur le sol jaune (à juger) |
| q | Mode lancer, lancer long (pitch ≈ +10°) | arc lisible depuis le coin haut-gauche de l'objet jusqu'au disque | ✅ QA : l'arc part du coin haut-gauche du cube ; disque hors champ (en contrebas) |
| r | Mode lancer, 2e clic droit (annulation) | l'objet revient **en douceur** au centre, à 150 cm ; arc caché ; relâcher = simple lâcher | ✅ QA : 0 instance, objet tenu, retour progressif (118 ; 28,6 ; −33,5) à 67 ms, puis (149,8 ; 0,4 ; −4,2) |
| s | Mode lancer, relâcher clic gauche face à un sol plat (3 puissances) | point de chute à **moins de 50 cm** du disque (comme le test d) ; l'objet part de sa position décalée | ✅ QA : écarts de 15,5 / ≈ 10 / 24,9 cm pour P 0,6 / 0,3 / 0,9 ; départ depuis la position décalée |
| t | Clic droit puis relâcher le clic gauche **pendant** la glissade (< 0,3 s) | lancer normal, pas d'erreur ; point de chute proche du disque affiché | ✅ QA : relâché à 51 ms, lancer normal, écart de 34,1 cm |
| u | Mode lancer, regarder tout droit ses pieds | pas de plantage ni de tremblement violent ; l'objet peut buter contre le sol ou le joueur (le Physics Handle n'atteint pas sa cible) | ✅ QA : objet immobile contre le sol, disque à ≈ 60 cm du pawn, aucune erreur |
| v | Mode lancer, mur juste à droite (< 50 cm) | l'objet bute contre le mur sans le traverser ; l'arc part de sa position réelle | ✅ QA : l'objet bute (y max 1795 < face du mur 1799,8), l'arc part de la position réelle, le disque est sur le mur |
| w | Régler *Decalage Mode Lancer* à (0, 0, 0) avant Play | comportement identique à avant la correction (objet au centre) | ⏳ non testé par MCP (il faudrait modifier un asset) ; relecture : un vecteur nul donne le code d'avant → **développeur** |

Relecture : décalage appliqué **uniquement** dans `UpdateHold`, branche Grab, si `bModeLancer` ; aucun Tick ni `DrawDebug` ajouté ; prédiction et lancer partent toujours de la position réelle de l'objet avec `CalculerVitesseLancerVise` et `ViewRotation.Vector()` (D017).

### 2. Non-régression
- Lancer direct `Launch()` : seulement si le graphe l'appelle encore (sinon sans objet).
- Grab, Pull (sol, bord de vide), nettoyage (E), prompt, preuves et `Nettoyeur.Score` : comme validés en T002 / T004.
- Saut toujours interdit pendant la tenue.

### 3. Relecture
- Aucun `DrawDebug` actif ; aucun nouveau `Tick` (la prédiction est dans `UpdateHold`, seulement si `bModeLancer`).
- `CalculerVitesseLancerVise` est la seule source de la vitesse visée (prédiction + `ReleaseGrab`).
- `bModeLancer` ne change que dans `DefinirModeLancer` ; l'arc est effacé à chaque sortie du mode.
- Journal `doc/agents/gameplay-cpp.md` (T002b) et `doc/notions.md` (6 notions) conformes à `doc/CONVENTION.md`.

## Ajout de l'orchestrateur (2026-12-08) — objet de test sans Lancer
Pour le test « un objet sans Launch n'entre pas en mode lancer » : une 2e instance de `BP_ObjetGrab_Test1` est placée dans `Lvl_FirstPerson` en **(200, 150, 211)**, libellée `BP_ObjetGrab_SansLancer`, avec **InteractionProfile → Allowed Interactions = [Grab]** (Launch retiré sur l'instance, pas de nouvel asset). Geste manuel équivalent : glisser `BP_ObjetGrab_Test1` du Content Browser dans le niveau, régler Location à (200, 150, 211), renommer l'acteur dans l'Outliner (F2), sélectionner le composant InteractionProfile et supprimer l'élément *Launch* du tableau Allowed Interactions, puis Ctrl+S.
