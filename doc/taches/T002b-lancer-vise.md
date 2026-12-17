# T002b — Lancer visé : trajectoire transparente et puissance à la molette

**Statut :** ✅ Validé par le développeur (2026-12-09), contrôles D019. Merge dans l'ordre D011/D016. Réserve RD19-1 (nœuds orphelins) et observation O1 (clic droit bref pendant un Pull lâche l'objet) laissées au développeur.
**Agents :** `gameplay-cpp` (code), puis `editeur-contenu` (+ `rendu` pour le matériau si besoin), puis `qa`
**Branche :** `tache/T002b-lancer-vise`, depuis `tache/T004-nettoyage-preuves` (D016)
**Étape du GDD :** §6.2 (« Lancer : impulsion limitée et prévisible »), §11 étape 3

## Demande du développeur (2026-12-08)
> **Contrôles en vigueur : D019** (section « Contrôles D019 » en fin de fiche). La demande ci-dessous et D018 sont historiques.

- **Maintenir clic gauche** : porter l'objet (inchangé).
- **Clic droit** pendant qu'on porte : entrer en **mode lancer** (un second clic droit l'annule).
- En mode lancer : une **trajectoire transparente** montre où l'objet va retomber (arc + point d'impact) ; la **molette** règle la puissance entre un minimum et `MaxLaunchSpeed`.
- **Relâcher clic gauche** en mode lancer = lancer ; hors mode lancer = simple lâcher (inchangé).

> **Remplacé par D018 (2026-12-09).** Le clic droit n'est pas transmis quand le clic gauche est enfoncé sur la machine du développeur. Contrôles en vigueur :
> - **Clic gauche (appui)** sans rien tenir : saisir ; l'objet **reste tenu sans maintenir** le bouton.
> - **Maintenir clic droit** en portant (objet Grab avec Launch) : mode lancer (arc + molette).
> - **Clic gauche pendant le clic droit** : lancer. **Clic gauche hors mode lancer** : lâcher.
> - **Relâcher le clic droit** sans lancer : sortie du mode, l'objet reste tenu.
> - **Relâcher le clic gauche** : plus rien. **Molette** : inchangée. **Clic gauche pendant un Pull (R)** : ignoré.
> Les tests a, d, e, f et la procédure de graphe §2 ci-dessous décrivent les anciens contrôles ; les nouveaux sont dans « Changement de contrôles (D018) » et au §1 ter des tests.

## Changement de contrôles (D018) — `gameplay-cpp`, 2026-12-09
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T002b, « Changement de contrôles (D018) ».
- `UInteractionComponent` : trois nouvelles fonctions *BlueprintCallable* : **`ActionPrincipale()`** (*Interaction | Tenir* : rien en main → Grab ; Grab → `ReleaseGrab`, qui lance en mode lancer et lâche sinon ; Pull → ignoré), **`EntrerModeLancer()`** et **`QuitterModeLancer()`** (*Interaction | Lancer vise*). Formule, prédiction, décalage R1, prompt : inchangés.
- Conservées sans être branchées : `BasculerModeLancer()`, `Launch()`. `Grab()` et `ReleaseGrab()` restent utilisées (par `ActionPrincipale`, et `ReleaseGrab` par le bloc *IA_Pull*).
- **Compilation :** trois `UFUNCTION` ajoutées ⇒ **fermer l'éditeur**, Build.bat (`CLAUDE.md` §7), attendu `Result: Succeeded`, 0 erreur, 0 avertissement. Live Coding ne suffit pas.

### À faire par le développeur (après compilation) — nouveau graphe de `BP_FirstPersonCharacter`
Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → onglet **Event Graph**. Aucun changement dans `IMC_Default` ni dans les Input Actions.

**1. Bloc Grab** (`Ctrl+F` → « IA_Grab », vers (2864, −368)) :
1. Sélectionne le nœud **Release Grab** de ce bloc (celui relié à *Completed* et *Canceled* d'*IA_Grab*) → **Suppr**. Ses fils partent avec lui. (Ne touche pas au *Release Grab* du bloc *IA_Pull*.)
2. Sélectionne le nœud **Grab** → **Suppr**.
3. Depuis la broche bleue **Interaction Component** du nœud *Get InteractionComponent* du bloc, tire un fil et lâche dans le vide → tape « Action Principale » → choisis **Action Principale** (catégorie *Interaction | Tenir*). Le fil **Target** est créé automatiquement.
4. Relie **Started** de *EnhancedInputAction IA_Grab* → **exec (entrée)** d'*Action Principale*.
5. Vérifie : **Triggered**, **Ongoing**, **Completed** et **Canceled** d'*IA_Grab* ne sont reliés à rien.

**2. Bloc Lancer** (`Ctrl+F` → « IA_Lancer », vers (3632, −1296)) :
1. Sélectionne le nœud **Basculer Mode Lancer** → **Suppr**.
2. Depuis la broche **Interaction Component** du *Get InteractionComponent* du bloc → lâche dans le vide → **Entrer Mode Lancer** (catégorie *Interaction | Lancer vise*).
3. Depuis la même broche **Interaction Component** → lâche dans le vide → **Quitter Mode Lancer**. (Une broche de sortie de donnée accepte plusieurs fils.)
4. Relie **Started** d'*IA_Lancer* → **exec** d'*Entrer Mode Lancer*.
5. Relie **Completed** d'*IA_Lancer* → **exec** de *Quitter Mode Lancer*, puis **Canceled** d'*IA_Lancer* → **même** broche exec de *Quitter Mode Lancer* (une broche exec d'entrée accepte plusieurs fils).

**3. Bloc Puissance** (*IA_PuissanceLancer* → *Ajuster Puissance Lancer*) : **inchangé**.

**4. Bloc Pull** (*IA_Pull* Started → *Pull* ; Completed + Canceled → *Release Grab*) : **inchangé**.

**5.** **Compile** (0 erreur, 0 avertissement) → **Save**. Capture des blocs Grab et Lancer pour `qa`.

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

### 1 ter. Changement de contrôles D018 (`gameplay-cpp`, 2026-12-09, après Build.bat et graphe du développeur)
Consignes inchangées : **pas de fonctions Python sur les delegates en PIE**, **pas de `set_editor_property` en PIE** ; pour un test par MCP, appeler les fonctions (`ActionPrincipale`, `EntrerModeLancer`, `QuitterModeLancer`, `AjusterPuissanceLancer`) et lire l'état (`IsHoldingObject`, `IsModeLancer`), positions d'acteurs, captures et log. Le geste réel (souris) reste à faire par le développeur : c'est le matériel qui a motivé D018.
| # | Action | Attendu | Résultat QA (2026-12-09) |
|---|---|---|---|
| D1 | Viser `BP_ObjetGrab_Test1`, clic gauche bref (appui + relâchement immédiat) | objet saisi et **toujours tenu** après le relâchement ; prompt masqué | ❌ graphe : lâché à l'image suivant le relâchement (C++ seul : ✅ tenu) |
| D2 | Objet tenu, bouton relâché, se déplacer / tourner la caméra quelques secondes | l'objet suit devant la caméra ; pas de lâcher spontané | ❌ graphe (dépend de D1) ; C++ seul : ✅ suit pendant déplacement + rotation |
| D3 | Objet tenu, clic gauche | simple lâcher (vitesse quasi nulle, l'objet tombe devant) ; prompt réapparaît si la cible est visée | ❌ graphe (dépend de D1) ; C++ seul : ✅ lâcher, vitesse ≈ 0 |
| D4 | Objet tenu, **maintenir** clic droit | arc + disque ; l'objet glisse en bas à droite (R1) ; molette = arc plus long / plus court | ✅ QA : 28 à 34 instances, molette OK, glissade R1 |
| D5 | D4, puis clic gauche (clic droit toujours maintenu) | lancer ; point de chute à < 50 cm du disque ; arc effacé ; `IsHoldingObject` faux ; prompt réapparaît | ✅ QA (C++ + bloc IA_Lancer) : écart 3 à 7 cm à P 0,7 ; arc effacé ; non atteignable à la souris tant que D1 échoue |
| D6 | D5, puis relâcher le clic droit | rien (pas d'erreur, pas de mode lancer rallumé) | ✅ QA |
| D7 | D4, puis relâcher le clic droit sans lancer | arc effacé, l'objet **reste tenu** et revient en douceur au centre ; un clic gauche ensuite = simple lâcher | ✅ QA : mode coupé, objet tenu, clic = lâcher |
| D8 | Clic gauche en visant le vide ou un objet sans Grab (tache, `BP_ObjetPull_Test`) sans rien tenir | rien | ✅ QA |
| D9 | Tirer `BP_ObjetPull_Test` (R maintenue), clic gauche | **ignoré** : le Pull continue ; relâcher R lâche l'objet comme avant | ❌ graphe : un clic gauche bref lâche l'objet tiré (IA_Grab Completed → Release Grab) ; C++ seul : ✅ ignoré |
| D10 | Maintenir clic droit sans rien tenir, puis relâcher | rien, pas d'erreur | ✅ QA |
| D11 | Tenir `BP_ObjetGrab_SansLancer` (profil [Grab]), maintenir clic droit | pas d'arc ; clic gauche = simple lâcher | ✅ QA |
| D12 | Maintenir clic droit **avant** de saisir, puis clic gauche sur `BP_ObjetGrab_Test1` | objet saisi, **mode lancer non actif** (comportement documenté) ; relâcher puis réappuyer le clic droit arme le mode | ✅ QA |
| D13 | Mode lancer actif (clic droit maintenu), **Alt+Tab** hors de la fenêtre puis retour | pas de mode lancer « coincé » une fois le bouton relâché (Canceled ou Completed → Quitter Mode Lancer) | ⏳ développeur (Canceled bien relié) |
| D14 | Mode lancer actif, **Stop** (fin de Play) | pas de plantage, log propre | ✅ QA : arrêt propre |
| D15 | Saut pendant la tenue (bouton relâché) | toujours interdit (objet tenu) | ✅ QA : saut bloqué tenu, témoin sans objet OK |
| D16 | Relecture du graphe | *IA_Grab* : seul **Started → Action Principale** ; *IA_Lancer* : Started → Entrer Mode Lancer, Completed + Canceled → Quitter Mode Lancer ; *IA_PuissanceLancer* et *IA_Pull* inchangés ; compilation BP 0 / 0 | ❌ QA : IA_Grab non conforme (Triggered, Release Grab restant) + 3 nœuds orphelins ; IA_Lancer, IA_Pull (Relacher Pull), IA_PuissanceLancer conformes |

Point connu, non corrigé (décision orchestrateur, voir journal) : appuyer puis relâcher **R** pendant qu'on porte en Grab **lâche** l'objet (bloc *IA_Pull* → *Release Grab*). À constater, pas à compter comme échec de D018.

Relecture code : trois fonctions sans Tick ni `DrawDebug` ; `bModeLancer` ne change toujours que dans `DefinirModeLancer` ; le lancer passe toujours par `ReleaseGrab` (une seule implémentation, D017) ; `OnHoldChanged` toujours diffusé par `Grab` / `RelacherObjet` seulement.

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

## Ajout de l'orchestrateur (2026-12-09) — relâcher R ne lâche plus un objet porté
Avec D018, on porte sans maintenir de bouton : un appui bref sur R pendant le port lâchait l'objet (*IA_Pull* Completed/Canceled → *Release Grab*). Ajout de `UInteractionComponent::RelacherPull()` (lâche seulement si l'objet est tiré en Pull, `!bIsGrabbing`).
**Graphe, étape 4 bis (développeur) :** dans le bloc *IA_Pull*, remplacer le nœud *Release Grab* par **Relacher Pull** (catégorie *Interaction | Pull*), relié à **Completed** et **Canceled** d'*IA_Pull*, Target ← *Get InteractionComponent*.
**Test QA D17 :** porter une caisse en Grab, appuyer puis relâcher R → la caisse reste en main ; tirer la caisse Pull avec R, relâcher R → elle est lâchée (inchangé). — ✅ QA 2026-12-09 : caisse portée restée en main (images 18264-18266) ; cube Pull lâché au relâchement de R (image 18346). Bloc *IA_Pull* conforme (*Relacher Pull* sur Completed + Canceled).

## Contrôles D019 (2026-12-09) — remplacent D018
Schéma d'origine, boutons inversés : **maintenir clic droit** = porter ; **clic gauche** pendant le port = armer / désarmer (arc + molette) ; **relâcher clic droit** = lancer si armé, sinon lâcher.
**Fait par l'orchestrateur (MCP)** — gestes manuels équivalents : ouvrir `Content/Input/IMC_Default`, mapping *IA_Grab* → cliquer l'icône clavier et appuyer sur le clic droit ; mapping *IA_Lancer* → clic gauche ; Enregistrer. Ouvrir `Content/Nettoyeur/WBP_Interaction` → Class Defaults → *Textes Interactions* → entrée *Grab* = « Clic droit (maintenir) : Porter » → Compiler, Enregistrer.
**Graphe de `BP_FirstPersonCharacter` (développeur)** — relier la sortie **Started** (2e broche), jamais *Triggered* (1re broche, répétée à chaque image) :
1. Bloc *IA_Grab* : supprimer *Action Principale* ; créer **Grab** et **Release Grab** (depuis la broche *Interaction Component*) ; **Started** → *Grab* ; **Completed** et **Canceled** → *Release Grab*.
2. Bloc *IA_Lancer* : supprimer *Entrer Mode Lancer* et *Quitter Mode Lancer* ; créer **Basculer Mode Lancer** ; **Started** → *Basculer Mode Lancer* ; rien sur Completed / Canceled.
3. Blocs *IA_Pull* (Started → Pull ; Completed + Canceled → Relacher Pull) et molette : inchangés.
4. Supprimer tout nœud orphelin ; Compiler (0 erreur), Enregistrer.
**Tests QA (E1 à E8) :** — ✅ QA 2026-12-09, vrai graphe et entrées injectées, images consécutives (preuves dans `doc/agents/qa.md`, « Contrôles D019 ») :
- [x] E1 maintenir clic droit sur la caisse de gauche → portée, prompt masqué (images 35897 à 35909 portée sans interruption ; prompt Hidden de 36834 à 36837)
- [x] E2 relâcher sans armer → lâchée (36246 → 36248, vitesse < 100 cm/s)
- [x] E3 maintenir droit + clic gauche → arc, molette agit (armé à 35899 ; P 0,60 → 0,70 à 35904)
- [x] E4 relâcher droit en mode armé → lancée, retombe sur le disque (≤ 50 cm) (écart ≈ 32 cm à P 0,6 ; arc effacé dès 36121)
- [x] E5 2e clic gauche → désarme, l'objet reste porté (35901 : lancer=False, hold=True)
- [x] E6 caisse de droite (sans Launch) → clic gauche sans effet (36242)
- [x] E7 R pendant le port → l'objet reste porté (36244 à 36246)
- [x] E8 prompt « Clic droit (maintenir) : Porter » en visant une caisse (35344, 36807)

## Fil pédagogique
- **Ce que le joueur voit :** on porte la caisse en maintenant le clic droit. Un clic gauche « arme » le lancer : un arc de petits points transparents et un disque montrent où elle va tomber, et la caisse glisse en bas à droite pour ne pas cacher l'arc. La molette rend le lancer plus fort ou plus faible. Relâcher le clic droit lance la caisse, qui tombe près du disque.
- **L'idée en mots simples :** au basket, on imagine la courbe du ballon avant de tirer. Le jeu dessine cette courbe avec **le même calcul** que celui du vrai lancer : c'est comme suivre deux fois la même recette, on obtient deux fois le même gâteau. Si les deux calculs étaient différents, l'arc mentirait.
- **Ce qu'on apprend :** prédire une trajectoire (`PredictProjectilePath`) ; imposer une vitesse plutôt que pousser (`SetPhysicsLinearVelocity`) ; une seule fonction pour la prédiction et le lancer ; afficher beaucoup de points en un seul dessin (Instanced Static Mesh) ; un matériau transparent non éclairé ; la molette en Input Action Axis1D ; Started contre Triggered ; décaler un objet dans le repère de la caméra. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) mode lancer et puissance dans `UInteractionComponent` ; 2) une seule fonction de vitesse (`CalculerVitesseLancerVise`) ; 3) prédiction seulement en mode lancer ; 4) composant `UTrajectoireLancerComponent` ; 5) `IA_PuissanceLancer` sur la molette ; 6) matériau `M_TrajectoireLancer` ; 7) graphe des contrôles D019 ; 8) décalage de l'objet. Détail : journaux `gameplay-cpp.md` et `editeur-contenu.md`, entrée T002b ; `qa.md`, QA T002b.
- **Pièges rencontrés :** en visant le sol, l'objet tenu cachait l'arc (R1) → on le décale en bas à droite pendant la visée ; sur la souris du développeur, le clic droit n'est pas transmis quand le gauche est déjà enfoncé → contrôles changés deux fois (D018, puis D019 : droit maintenu, puis gauche) ; une entrée reliée à Triggered (répété à chaque image) au lieu de Started saisissait et lâchait l'objet sans arrêt ; des nœuds orphelins étaient cachés sous d'autres nœuds. Leçon : tester avec le vrai matériel et relire quelle broche est branchée.
- **Pour aller plus loin :** fais changer la couleur des points selon la puissance (bleu = faible, rouge = fort) ; ou affiche la puissance en pourcentage à l'écran pendant la visée.
