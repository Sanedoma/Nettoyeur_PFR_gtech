# Décisions d'architecture

> Tenu par l'orchestrateur. Une décision n'est modifiée que par une nouvelle entrée qui la remplace (jamais effacée).

## D001 — Version du moteur figée : UE 5.7.4 — 2026-11-11
**Décision :** le projet reste sur Unreal Engine 5.7.4 jusqu'à la livraison.
**Raison :** GDD §2.3 ; une migration en cours de projet risque de casser assets et code.

## D002 — Interactions : composant de profil + enum, à la place d'une interface `IInteractable` — 2026-11-11 (constat, à confirmer)
**Constat :** le code existant utilise `UInteractionProfileComponent` (liste `AllowedInteractions` d'`EInteractionType`) attaché à chaque acteur interactif.
**Décision :** on conserve ce mécanisme comme « mécanisme équivalent validé » au sens du GDD §10.1. Les objets déclarent les interactions qu'ils acceptent dans leur profil ; le personnage ne contient aucune logique propre à un type d'objet.
**À revoir si :** une interaction a besoin d'un comportement propre à chaque objet que le profil ne peut pas exprimer — on ajoutera alors une interface en complément, pas en remplacement.

## D003 — Logique en C++, configuration en Blueprint — 2026-11-11
**Décision :** les systèmes (interaction, preuves, score, inspection) sont écrits en C++. Les Blueprints sont des classes enfants qui règlent des valeurs, des meshes et des références.
**Raison :** les agents écrivent et compilent le C++ de façon fiable ; les graphes Blueprint ne sont pas scriptables proprement. Quand un graphe est indispensable, il est décrit nœud par nœud et monté par le développeur.

## D004 — Organisation en agents et documentation systématique — 2026-11-11
**Décision :** orchestrateur + agents `gameplay-cpp`, `editeur-contenu`, `qa`, `rendu` (voir `CLAUDE.md`). Toute action est documentée selon `doc/CONVENTION.md`.

## D005 — Une branche Git par tâche, validation humaine avant merge — 2026-11-11
**Décision :** `tache/T00X-nom` → QA → validation du développeur → merge dans `main`.

## D006 — Plugin EngineWire activé et association moteur « 5.7 » — 2026-11-12
**Changement (`Nettoyeur.uproject`) :**
- `EngineAssociation` : `{527292F9-4D19-AC8B-211D-A39DB3EF0083}` → `"5.7"`. L'identifiant entre accolades désignait une installation précise du moteur enregistrée sur ce PC ; `"5.7"` désigne la version 5.7 installée par l'Epic Games Launcher, ce qui rend le projet ouvrable sur n'importe quel PC qui a UE 5.7. Ce n'est **pas** une migration de version (D001 reste valable : 5.7.4).
- Ajout du plugin **EngineWire** (activé, Win64/Mac/Linux) : il permet aux agents de piloter l'éditeur ouvert par MCP (inspection d'assets, Play, captures).
**Raison :** outillage du workflow agentique (D004) ; changement fait par le développeur.
**Équivalent manuel :** Edit → Plugins → chercher « EngineWire » → cocher *Enabled* → redémarrer l'éditeur. L'association moteur se change par clic droit sur `Nettoyeur.uproject` → *Switch Unreal Engine version…* → 5.7.

## D007 — Le prompt est un widget à parent C++ qui écoute la visée — 2026-11-16
**Décision :** `WBP_Interaction` a pour parent la classe C++ `UWidgetInteraction`. Le widget s'abonne lui-même à `UInteractionComponent::OnFocusChanged` et `OnHoldChanged` et affiche une ligne par interaction autorisée par le profil de la cible (textes dans la table `TextesInteractions`, réglable dans les Class Defaults). Aucun composant de gameplay ne pilote le prompt ; `UInteractionComponent` est la seule source de la visée.
**Raison :** supprime l'appel par nom (`FindFunction` + `ProcessEvent`, dette n° 5) ; un nouveau type d'interaction n'exige qu'une ligne dans la table, pas de code dans chaque composant.
**Conséquence :** les widgets liés (`BindWidget`) `TexteInteraction` et `BarProgression` ne doivent pas être renommés dans le Designer.

## D008 — Piste art Blender et pipeline Blender → Unreal — 2026-11-16
**Décision :** les visuels (objets, décors, rigs, animations) sont produits dans **Blender 5.3** par deux nouveaux agents, `blender-modelisation` et `blender-animation`, et exportés en FBX vers Unreal. `editeur-contenu` importe les FBX ; `rendu` construit les matériaux Unreal à partir des textures livrées ; `qa` vérifie aussi les assets. Complète D004.
**Règles :** sources `.blend` dans `Art/Sources/`, exports `.fbx` dans `Art/Export/`, textures dans `Art/Textures/` ; `.blend`, `.fbx` et textures en Git LFS ; `*.blend1` ignorés. Échelle, nommage, export et import : `doc/art/pipeline.md`. Style et budgets : `doc/art/charte.md`.
**Raison :** le GDD prévoit un appartement, des objets physiques, un proxy du corps et des bras FPS (étapes 9 à 11) ; un pipeline figé tôt évite de reprendre les assets plus tard.

## D009 — Squelette de référence : Mannequin UE5 — 2026-11-16
**Décision :** les bras FPS et le proxy du corps sont rigués sur le squelette du Mannequin UE5 (`SK_Mannequin`, déjà dans le projet). Les objets articulés simples (portes, tiroirs) n'ont pas d'os : leur mouvement est fait dans Unreal.
**Raison :** réutiliser l'Anim Blueprint et les animations du template, éviter le retargeting.

## D010 — Deux pistes en parallèle (code T, art A), intégration Unreal en série — 2026-11-16
**Décision :** une tâche T (code) et une tâche A (art) peuvent avancer en même temps, au maximum une par piste. L'import et le travail dans `Content/` / l'éditeur Unreal restent faits par un seul agent à la fois. Branches `tache/T00X-nom` et `art/A00X-nom` ; un git worktree par piste active. Remplace la règle « un seul module à la fois » de la première version de `CLAUDE.md` pour ce qui concerne la piste art.
**Raison :** les deux pistes ne touchent pas les mêmes fichiers ; le développeur a demandé d'accélérer (2026-11-16).
**Correction de D005 :** la branche principale du dépôt s'appelle `master` (et non `main`).

## D011 — Branches chaînées tant que T002 est en pause — 2026-12-08
**Décision :** tant que T002 (lancer) n'est pas mergée, chaque nouvelle tâche code part de la branche de la tâche précédente (`T002` → `J001` → `T003` → `T004` → …) au lieu de `master`. Les merges dans `master` se font ensuite **dans cet ordre**, chacun après validation du développeur.
**Raison :** J001 et les tâches suivantes s'appuient sur le code de T002 déjà compilé dans l'éditeur ; repartir de `master` ferait perdre Launch et la tache de sang. Exception temporaire à D005 (« depuis `master` à jour »).

## D012 — Feuille de route de la Version A (première boucle) — 2026-12-08
**Décision :** la Version A du GDD (§2.1) est atteinte par les tâches T003 (preuves + registre + score), T004 (nettoyage → intensité), T005 (inspection, résultat, recommencer), T006 (objet déplacé), T007 (corps proxy + contenant), T008 (accroupissement), T009 (niveau de la première mission). La boucle est fermée dès T005 ; T006–T007 ajoutent les décisions (nettoyer / remettre / cacher) ; T009 assemble. La lampe UV, les decals et l'inspection mise en scène restent en Version B.
**Raison :** fermer la boucle le plus tôt possible (GDD §11 : « une boucle complète, même avec des graphismes temporaires ») puis l'enrichir sans casser le socle.

## D013 — Règles de score des preuves Masquée et Invalide (v1) — 2026-12-08
**Décision :** une preuve **Masquée** contribue 0 au score mais sa gravité reste dans le total (cacher fait baisser le score, comme nettoyer) ; une preuve **Invalide** sort complètement du calcul (numérateur et total). Règle provisoire, à revoir quand T007 (contenant) sera testé.
**Raison :** GDD §5.5 (« une trace masquée utilise une règle explicitement définie ») ; Invalide est un état de debug (§5.2) qui ne doit pas fausser le score.

## D014 — Une preuve détruite reste dans le total du score — 2026-12-08
**Décision (validée par le développeur) :** quand l'acteur d'une preuve est détruit, sa gravité reste dans le total maximal ; elle compte 0 au numérateur (retirée de la scène). Seule une preuve **Invalide** sort du total (D013). Implémenté en T004.
**Raison :** sinon détruire une preuve déjà nettoyée fait monter le score (QA T003 : 38,9 % → 50 %) ; GDD §5.5 « total calculé à partir des traces attendues dans la mission ».

## D015 — Vision de mission validée et feuille de route « code complet » — 2026-12-08
**Décision (développeur) :** le déroulement d'une mission est celui de `doc/design/deroulement-mission.md` (QG = menu et boutique ; outils dans le van, gérés en mission ; tableau du van avec preuves découvertes, sans score ; van conduisible pouvant contenir des preuves ; action proposée seulement avec l'outil adéquat ; corps caché / enterré / embarqué ; fin de chrono → rester caché ou fuir sans être vu ; police au retour avec jauge de méfiance ; options offensives non létales ; rapport au QG ; missions express plus tard). L'objectif est de terminer **tout le code de la boucle** avant l'art, les VFX, le son et l'optimisation. La feuille de route `doc/feuille-de-route.md` (T004–T020) **remplace D012** ; les fiches T005–T009 de D012 sont supprimées (jamais commencées). Le GDD reçoit un §4.6.
**Raison :** demande du développeur du 2026-12-08.

## D016 — Le lancer visé est une tâche à part (T002b) sur la chaîne de branches — 2026-12-08
**Décision :** T002 (lancer simple) est validée en l'état. La suite demandée (mode lancer, trajectoire transparente, puissance à la molette, lancer au relâchement du clic gauche) devient **T002b**, branche `tache/T002b-lancer-vise` créée depuis `tache/T004-nettoyage-preuves`, et non sur la branche T002.
**Raison :** revenir sur la branche T002 imposerait un checkout de nombreux `.uasset` (éditeur à fermer) et des merges vers l'avant de T002 dans J001, T003 et T004 ; la chaîne D011 reste linéaire. Ordre de merge dans `master` : T002 → J001 → T003 → T004 → T002b.

## D017 — Lancer visé : vitesse unique, imposée, affichée par instances — 2026-12-08
**Décision :** la vitesse du lancer visé = `Lerp(PuissanceMinimale × Vmax, Vmax, PuissanceLancer)` avec `Vmax = Min(LaunchImpulse / masse, MaxLaunchSpeed)` (la masse compte toujours ; puissance 1 = lancer direct T002). Une seule fonction calcule cette vitesse pour la prédiction et pour le lancer ; au lancer, la vitesse est **imposée** (`SetPhysicsLinearVelocity`) pour que l'objet suive l'arc montré. L'arc est affiché par un composant `UTrajectoireLancerComponent` (Instanced Static Mesh : un seul composant, un seul appel de dessin). `Launch()` reste disponible comme lancer direct.
**Raison :** l'arc doit dire vrai (critère « retombe près du point montré ») ; simplicité et coût d'affichage minimal.
**Correction R1 (2026-12-08, choix du développeur) :** en mode lancer, l'objet tenu est décalé dans le repère de la caméra (`DecalageModeLancer`, (−40, 35, −35) par défaut) pour dégager l'arc. L'arc et le lancer partent tous deux de la position réelle de l'objet, dans la direction de la caméra, sans convergence vers le réticule : l'arc est décalé d'environ 38 cm, parallèlement et de façon constante, et reste exact.

## D018 — Contrôles du lancer : armer au clic droit maintenu, porter sans maintenir — 2026-12-08
**Constat :** sur la machine du développeur (souris et pavé tactile), « clic droit » n'est jamais transmis quand le clic gauche est déjà enfoncé (le jeu voit « gauche relâché » à la place) ; l'ordre droit puis gauche fonctionne. Vérifié en jeu (espion de l'état des touches) et hors Unreal (page de test dans le navigateur).
**Décision (développeur) :** clic gauche (appui) = prendre l'objet, qui reste tenu sans maintenir ; **maintenir clic droit** = mode lancer (arc + molette) ; **clic gauche pendant le clic droit** = lancer ; relâcher le clic droit sans lancer = annuler le mode (l'objet reste tenu) ; clic gauche hors mode lancer = lâcher. Plus aucun geste n'exige « gauche maintenu puis droit ». Remplace les contrôles de T002b (D016/D017 inchangés pour la vitesse et l'arc).

## D019 — Contrôles du lancer : schéma d'origine avec les boutons de la souris inversés — 2026-12-09
**Décision (développeur) :** remplace D018. **Maintenir clic droit** = porter (IA_Grab) ; **clic gauche** pendant le port = armer / désarmer le mode lancer (IA_Lancer : arc + molette) ; **relâcher clic droit** = lancer si le mode est armé, sinon lâcher. R (Pull) et E (Essuyer) inchangés ; relâcher R ne lâche qu'un objet tiré (`RelacherPull`, conservé de D018).
**Raison :** même contrainte matérielle que D018 (l'ordre « gauche maintenu puis droit » n'est pas transmis ; « droit maintenu puis gauche » l'est), en gardant le geste « maintenir pour porter, relâcher pour lancer » voulu au départ. Aucun changement de C++ : `Grab`, `ReleaseGrab`, `BasculerModeLancer` existent ; `ActionPrincipale`, `EntrerModeLancer`, `QuitterModeLancer` (D018) ne sont plus branchés.
**Fait par l'orchestrateur (MCP, 2026-12-09) :** `IMC_Default` : IA_Grab ← Right Mouse Button, IA_Lancer ← Left Mouse Button ; `WBP_Interaction` (Class Defaults → *Textes Interactions*) : Grab = « Clic droit (maintenir) : Porter ».

## D020 — Types de preuve en données : recopie au BeginPlay — 2026-12-09
**Décision :** une preuve peut pointer vers un `UEvidenceTypeDataAsset` (famille, nom, gravité par défaut, visibilité, classe à faire apparaître). Le type est **recopié dans le composant au BeginPlay** (avant l'enregistrement au registre) et par `DefinirTypePreuve` ; pas en `OnRegister`. La surcharge par acteur réutilise le champ `Gravite` (`bSurchargerGravite` coché = la recopie ne le touche pas). Sans type, le composant garde ses valeurs (compatibilité T003/T004). Découverte et emplacement réutilisent `OnEvidenceChanged` ; le registre ajoute `OnPreuveDecouverte` (signal global pour le tableau du van). Toute preuve créée en jeu passe par `UEvidenceSubsystem::CreerPreuve`.
**Raison :** changer un Data Asset doit changer toutes les preuves au lancement suivant sans réécrire en silence les acteurs du niveau ; le score lit toujours `Gravite`, son calcul ne change pas.
**Nuance (QA T005, R1) :** dans l'éditeur, quand un défaut de Blueprint est propagé aux instances, `PostEditChangeProperty` recopie aussi le type dans leurs champs (affichage) ; sans effet en jeu, mais les anciennes valeurs propres d'une instance sont perdues si on vide ensuite son `TypePreuve`. Régler un type par défaut sur un Blueprint = vérifier les instances qui avaient des valeurs propres.

## D021 — Outils : ceinture à 4 emplacements, poids, mains libérées à la saisie — 2026-12-09
**Décision (développeur) :** les outils sont des objets physiques ramassés (F) dans une **ceinture de 4 emplacements** (touches 1–4 ou molette hors lancer armé ; G lâche) ; le poids porté ralentit légèrement la marche (réglable, ~−30 % max) ; saisir ou tirer un objet **range automatiquement** l'outil en main. Une action de nettoyage n'est proposée qu'avec un outil compatible (liste `OutilsCompatibles` sur le type de preuve ; vide = mains nues). Un outil souillable utilisé sur du sang devient une preuve créée par le joueur.
**Raison :** réponses du développeur (2026-12-09) ; vision D015 (« action proposée seulement avec l'outil adéquat », « outil souillé = preuve »).

## D022 — T006 : choix d'implémentation des outils — 2026-12-09
**Décision (orchestrateur, sur proposition de gameplay-cpp) :**
- Les entrées des nouvelles mécaniques (F, G, 1–4, molette) sont liées **en C++** dans `APersonnageNettoyeur::SetupPlayerInputComponent` ; le graphe de `BP_FirstPersonCharacter` ne garde que les entrées déjà validées (D019). La molette passe par une seule fonction d'aiguillage `UtiliserMolette` (lancer armé → puissance, sinon → outil), donc le bloc Blueprint *IA_PuissanceLancer* est retiré.
- Une preuve qui **est** un objet existant (outil souillé) reçoit son `UEvidenceComponent` à l'exécution au lieu de passer par `CreerPreuve` (qui fait apparaître un autre acteur). Nuance de D020 ; à factoriser plus tard en `UEvidenceSubsystem::AjouterPreuveA` si un 2e cas apparaît.
- `DA_TypePreuve_OutilSouille` : famille Sang, gravité 3, Directe.
- Ajouts hors liste acceptés : valeur `Ramasser` dans `EInteractionType` (`InteractionTypes.h`) ; ligne « F : Ramasser » dans `WBP_Interaction` ; `Slate`/`SlateCore` dans `Nettoyeur.Build.cs`.
**Raison :** pas de doublon avec le système d'interaction, pas de graphe à remonter à la main, la preuve suit l'outil (ceinture, sol, van).

## D023 — Organisation en sprints, chacun livrant un exécutable — 2026-12-09
**Décision (développeur) :** le projet avance par **sprints** (`doc/sprints/`), chacun avec un objectif, un backlog, un suivi, un journal, une rétrospective et un **exécutable Windows jouable** à la fin (tag `sprint-XX`). `doc/feuille-de-route.md` devient le **backlog produit** (anciennes T007–T020 renommées B07–B20). Chaque fiche de tâche se termine par un **Fil pédagogique** (voir `doc/sprints/README.md`) pour écrire plus tard une série de tutoriels pour un enfant de 12 ans ; le cours lui-même reste hors GitHub (brouillons dans `cours/`, ignoré par Git).
**Raison :** demande du développeur ; livrer du jouable régulièrement, et garder la trace pédagogique au fil de l'eau.

## D024 — Règles du MVP « maison » (Sprint 1) — 2026-12-09
**Décision (développeur) :** une seule scène, l'intérieur de la maison ; pas de van ni de QG ; au spawn : tous les outils, une seule housse mortuaire, le tableau des objectifs, un bouton « S'échapper » (fin de mission → résultat → menu principal). Une preuve portable jetée **dehors** (porte, fenêtre) est **traitée**. Corps : états variés (poignardé, décapité, démembré, cloué…), parties éparpillées ; sans housse il fait couler du sang ; corps et parties ne sortent **que dans la housse, unique** (housse sortie = restes oubliés bloqués dedans la maison) ; corps cloué : décrocher avant la housse. Fin du chrono → **ronde de police** sur un chemin prédéfini, regard par rayons : preuve visible touchée = vue ; joueur touché = échec. Fin **automatique à la fin de la ronde** (ou plus tôt par S'échapper : ronde simulée sans le joueur). Les preuves « UV seulement » échappent à la ronde.
**Raison :** réponses du développeur du 2026-12-09 ; premier rendu jouable réduit.

## D025 — Mission MVP : phases, score final et réussite — 2026-12-09
**Décision (orchestrateur, dans le cadre de D024) :** la mission a trois phases, `Nettoyage` (chrono, 8 min par défaut) → `Ronde` → `Resultat`. Le **score final** ne compte que les preuves **vues par la police** (gravité × intensité au moment où elles sont vues) rapportées au total habituel ; le score de détection actuel (toutes les preuves actives) reste l'indicateur de risque en cours de partie. **Succès** si score final ≤ `SeuilReussite` (25 % par défaut) et joueur non arrêté. Tant que T010 n'existe pas, la ronde est **simulée** : toute preuve Active de visibilité Directe est vue. Le bouton « S'échapper » utilise une nouvelle interaction **Utiliser** (touche E, décidée par la cible visée).
**Raison :** règles du MVP (D024) ; la visibilité (T005) prend enfin un sens de jeu (les preuves UV échappent à la ronde) ; valeurs réglables dans `DA_Mission_*`.

## D026 — T007 : choix d'implémentation de la mission — 2026-12-09
**Décision (orchestrateur, sur proposition de gameplay-cpp) :**
- La mission démarre par un acteur **`AConfigMission`** posé dans le niveau (référence au `DA_Mission_*`) ; phase `Aucune` pour un niveau sans mission (menu). Le GameMode du modèle n'est pas reparenté.
- **E** : `IA_Essuyer` est liée une seconde fois en C++ vers l'interaction **Utiliser** ; la cible visée décide (preuve → nettoyer, bouton → s'échapper).
- **`bVueParPolice`** est distinct de `bDecouverte` (découverte par le joueur) ; l'intensité est figée au moment où la police voit la preuve ; règle « visible par la police » portée par la preuve (`PeutEtreVueParPolice`).
- HUD de mission et écran de résultat sont créés par le personnage (comme la ceinture) ; le menu par un PlayerController C++ `AControleurMenu`.
- **Le joueur qui s'échappe emporte ce qu'il porte** (outils de la ceinture, objet en main) : ces preuves ne sont pas vues par la ronde. *(Réponse à la question de gameplay-cpp ; cohérent avec « évacuer dehors » de D024.)*
**Raison :** pas de reparentage risqué de Blueprints du modèle ; pas de seconde visée ; règles simples réutilisées par T010.

## D027 — Évacuer dehors : règles — 2026-12-10
**Décision (orchestrateur, dans le cadre de D024) :** un volume `AZoneDehors` derrière les ouvertures. Une preuve Active, **ni tenue ni attachée au joueur**, qui s'y trouve (entrée, ou relâchée / lancée dedans) est **évacuée** : emplacement HorsZone, ne compte plus dans le score ni pour la ronde, mais **garde sa gravité dans le total** (comme D014), et l'acteur disparaît en restant compté. Un type avec `bEvacuableSeul = false` (corps, parties — T009) est **refusé** avec un message. Le résultat gagne les lignes **Évacuées** et **Emportées** (D026) ; « Restantes » = laissées dans la maison.
**Raison :** troisième manière de traiter une preuve (nettoyer, emporter, évacuer) ; garder la gravité au total empêche qu'évacuer fasse monter le score des preuves restantes.

## D028 — T008 : choix d'implémentation de l'évacuation — 2026-12-10
**Décision (orchestrateur, sur proposition de gameplay-cpp) :**
- Évacuée = **emplacement HorsZone** (pas de nouvel état) ; l'acteur est **caché, pas détruit** : sa preuve reste dans le registre et le bilan reste juste.
- Une seule règle « **porté par le joueur** » (`UMissionSubsystem::EstPorteParJoueur`) : attaché au joueur **ou tenu** par le Physics Handle. Lue par la zone, la ronde simulée et le bilan ; un objet tenu en Grab quand on s'échappe est donc **emporté** (complète D026).
- Bilan exclusif : Vue > Évacuée > Emportée (si Echappe) > Restante. Traitées = Neutralisées + Évacuées.
- Outil propre jeté dehors : disparaît et sort de la ceinture, sans compter comme preuve. Message de refus via le message de la ceinture (`OnMessageInventaire`).
- Le couteau de test est de la famille **ObjetDeplace** (pas de famille Arme) ; **Corps** est réservé au corps et à ses parties (T009).
- **Reporté :** rendre les outils lançables (profil Grab/Launch) — aujourd'hui on les pose dehors avec G ; à revoir avec T011 si le jeu le demande.

## D029 — Corps et housse : règles du MVP — 2026-12-10
**Décision (orchestrateur, dans le cadre de D024) :**
- **Corps** = proxy simple (formes de base, un seul corps physique, pas de ragdoll — GDD §8), traîné avec R (Pull), preuve famille Corps gravité 10, non évacuable seul. **État en données** (`DA_EtatCorps_*` : poignardé, décapité, démembré, cloué) : apparence du proxy, cloué, gravité supplémentaire. La crucifixion est représentée par « cloué ».
- **Parties du corps** = acteurs saisissables et lançables, gravité 4, non évacuables seuls, **placées à la main** par le level design (l'état du corps ne les fait pas apparaître).
- **Sang** : un corps ou une partie hors housse qu'on déplace crée une tache de sang (preuve créée par le joueur, nettoyable) tous les 150 cm, plafonnée ; comportement écrit une seule fois (composant).
- **Housse unique** au spawn : E l'ouvre / la ferme ; ouverte, elle range un corps (non cloué) ou une partie relâché dedans (caché, emplacement Contenant, ne saigne plus) ; fermée et pleine, elle se traîne plus lentement ; fermée dans la zone Dehors, elle **évacue tout son contenu** ; ouverte, elle est refusée. Une housse pleine **dans la maison reste vue** par la police (pas de cachette au MVP). Une fois sortie, les restes ne peuvent plus sortir (règle du développeur).
- **Corps cloué** : immobile, refusé par la housse ; se décroche avec un nouvel outil **pied-de-biche** (≈ 3 kg) en 3 appuis sur E.
**Raison :** règles données par le développeur (D024) ; proxy simple conforme au GDD ; données réglables ; réutilisation de la zone Dehors et de `CreerPreuve`.

## D030 — T009 : choix d'implémentation du corps et de la housse — 2026-12-10
**Décision (orchestrateur, sur proposition de gameplay-cpp) :**
- **Proxy du corps** : racine = boîte physique invisible (≈ 162 × 60 × 22 cm, 70 kg), seul corps physique ; formes de base décoratives sans collision attachées (tronc, tête, bras, jambes, clous), cachées selon l'état.
- **`UComposantDepot`** : mécanisme de dépôt extrait de `AZoneDehors` (2 cas concrets : zone et housse) ; la zone Dehors ne prend plus que les preuves **transportables** (profil Grab ou Pull), pour ne pas « évacuer » une tache.
- Interaction **`Decrocher`** (nouvelle valeur, ligne de prompt propre) ; refus du Pull signalé par le délégué `OnPullRefuse` (« Il est cloué au sol »).
- « Porté par le joueur » inclut ce qui est **attaché à l'objet tenu** (contenu de la housse traînée = emporté si on s'échappe).
- **Housse vide fermée dans la zone Dehors : refusée** (« La housse est vide ») — elle est unique.
- **Limite connue (MVP) :** « R : Tirer » reste affiché sur un corps cloué.

## D031 — Ronde de police : règles du MVP — 2026-12-10
**Décision (orchestrateur, dans le cadre de D024) :** à la fin du chrono, les policiers du niveau partent de l'entrée et suivent chacun un **chemin de points** placé à la main (déplacement en ligne droite, sans IA ni NavMesh), s'arrêtent aux points marqués et balaient la pièce du regard. Leur **regard** est un cône (45°, 15 m) testé toutes les 0,2 s par des **rayons** vers chaque preuve visible (Active, Directe, non évacuée, non emportée ; la housse pour son contenu) et vers le joueur. Preuve touchée = **vue** ; joueur vu ≥ 0,5 s d'affilée = **arrestation** (échec immédiat). Fin de tous les chemins = fin de mission. S'échapper pendant la ronde → reste simulé. Niveau sans policier → ronde simulée (T007). Pas de lumière, bruit ni poursuite au MVP.
**Raison :** règles du développeur (D024) ; une vraie ronde donne un sens à cacher et masquer les preuves ; rester simple et déterministe pour le MVP.

## D032 — T010 : choix d'implémentation de la ronde — 2026-12-11
**Décision (orchestrateur, sur proposition de gameplay-cpp) :**
- Chemin = **liste de points** (`ACheminRonde`, `FPointRonde` : position déplaçable dans le viewport + case *Arrêt*), pas de spline (le policier marche en ligne droite).
- Policiers **posés dans le niveau** à l'entrée, cachés jusqu'à la ronde (`DemarrerRonde`) ; aucun policier prêt → ronde simulée T007.
- Déplacement par **Tick** (éteint hors marche) : capsule soulevée de `HauteurMarche` (20 cm), balayée, reposée au sol (suit rampes et marches, enjambe les petits objets) ; bloqué → attente 1 s, abandon du point après `DureeMaxBloque` (8 s) pour que la ronde finisse toujours.
- Regard incliné de `InclinaisonRegard` (15°) vers le bas, pour voir les taches proches ; deux points visés par preuve ; contenu caché → on vise le premier parent visible (`GetActeurVisible`, la housse).
- Arrestation après ≈ 0,6 s de vue (tolérance 0,5 s mesurée à chaque regard de 0,2 s).

## D033 — T010 : obstacles de la ronde et objet tenu — 2026-12-11
**Décision (développeur, sur la remarque QA R1/R3) :**
- **Le policier traverse les objets déplaçables** (objets physiques simulés : caisses, corps, housse, outils, preuves portables) : seuls les murs et le décor fixe l'arrêtent. Une caisse posée sur son chemin ne peut plus saboter la ronde.
- **Se cacher derrière l'objet qu'on tient est voulu** : les rayons vers le joueur restent bloqués par un objet porté (Grab / Pull). Pas de correction.

## D034 — Verdict explicite et réticule — 2026-12-11
**Décision (développeur, pendant la validation de T010) :** l'écran de résultat affiche une ligne de **verdict** qui donne la cause (arrêté / trop de preuves vues avec score et seuil / réussite) ; « Score final (vu par la police) » devient « Score des preuves vues par la police ». Un **réticule** (petit carré blanc au centre, `UWidgetReticule`, créé par le personnage) indique où l'on vise ; caché sur l'écran de résultat.
**Raison :** le développeur, resté caché, a cru avoir été vu (texte ambigu) ; la visée manquait de repère.

## D035 — Pull : le sol se cherche depuis le bas de l'objet — 2026-12-11
**Décision (orchestrateur, sur le renvoi QA T011 R1) :** le rayon qui cherche le sol pendant le Pull part du **bas de l'objet tenu + une hauteur de marche** (constante dans `InteractionComponent.cpp`), et non plus de 500 cm au-dessus de la position voulue. Correctif de code accepté dans T011 (tâche de niveau) parce qu'il bloque la mission dans la maison ; le reste de T011 reste sans code.
**Raison :** dans `L_Maison`, le rayon touchait d'abord le dessus du plafond (et toucherait un plateau de table) : la housse et le corps tirés montaient au plafond, rendant la mission injouable. Le défaut n'apparaissait pas dans `Lvl_FirstPerson` (pas de plafond).

## D036 — L'objet tiré tourne avec le joueur, et la molette fait tourner l'objet tenu — 2026-12-11
**Décision (orchestrateur puis développeur, sur le renvoi QA T011 R5) :**
- En **Pull**, l'objet tourne avec le joueur autour de la verticale : à la saisie on mémorise l'écart de lacet objet / vue, réappliqué à chaque image (inclinaison et roulis inchangés).
- **En plus** (demande du développeur) : pendant qu'on tient un objet (Pull, ou Grab hors mode lancer), **chaque cran de molette le fait tourner** d'un pas réglable (`PasRotationMolette`, 15° par défaut). En Pull la molette modifie l'écart mémorisé ; en Grab elle tourne l'orientation tenue.
- Aiguillage unique de la molette (`UtiliserMolette`) : lancer armé → puissance ; objet tenu → rotation ; sinon → outil suivant. Correctif de code accepté dans T011 comme D035.
**Raison :** la housse (190 × 70 cm) et le corps (162 cm) ne passaient que les portes de 100 cm alignées avec leur orientation de départ ; le développeur veut aussi un contrôle explicite de l'orientation.

## D037 — Housse portée (Grab), intangible pour le joueur, poids selon le contenu — 2026-12-13
**Décision (développeur, pendant ses tests de T011) :** reprise immédiate des remarques 1 et 3 du 2026-12-11 :
- la housse est **intangible pour le joueur** (comme les outils) : on ne peut plus la cogner, la pousser ni la faire « disparaître » en marchant dedans ; elle bloque toujours le décor et les objets ;
- elle se **porte avec Grab** (clic droit maintenu) au lieu d'être tirée avec R (le corps seul reste tiré) ; elle ne se lance pas ;
- son **poids dépend de son contenu** (masse / envergure des corps et parties rangés) : plus elle est chargée, plus le joueur ralentit.
Correctif de code accepté dans T011 (comme D035, D036). Les remarques 2 (housse ouverte déplacée → sang ou éléments qui ressortent) et 4 (score de la police) restent pour plus tard.
**Raison :** en test, la housse cognée partait et disparaissait ; la porter est plus naturel que la tirer.

## D038 — Champ de vision des policiers visible en jeu — 2026-12-13
**Décision (développeur, orchestrateur pour la forme) :** pendant la ronde, le champ de vision de chaque policier est **dessiné au sol** : une zone translucide (éventail de rayons horizontaux depuis les yeux, coupé par les murs et les meubles), recalculée quelques fois par seconde, aux mêmes réglages que le vrai regard (demi-angle, portée). Visible par le joueur ; cachée avant et après la ronde. Mise en œuvre : `UProceduralMeshComponent` (module `ProceduralMeshComponent`) + matériau translucide non éclairé.
**Raison :** le joueur doit pouvoir lire où la police regarde pour se cacher (convention des jeux d'infiltration) ; le dessin de debug (`Ronde.Debug`) n'existe pas dans un exécutable Shipping.

## D039 — S'échapper : la vraie ronde, vue en troisième personne — 2026-12-13
**Décision (développeur) :** remplace la ronde **simulée** de D024/D025 quand le niveau a des policiers. Quand le joueur s'échappe (avant ou pendant la ronde), son personnage quitte la maison (caché, sans collision, ce qu'il porte est **emporté**, D026/D028) et la **vraie ronde** se joue : la caméra suit le policier **en troisième personne** (caméra derrière et au-dessus de lui) jusqu'à la fin du chemin, puis l'écran de résultat. Le joueur ne peut plus être arrêté. Niveau sans policier → ronde simulée comme avant.
**Raison :** le développeur veut voir la phase de recherche ; corrige aussi la limite connue « fuir compte comme vues les preuves cachées » (seules les preuves réellement touchées par les rayons comptent).

## D040 — Maison agrandie — 2026-12-13
**Décision (développeur, mesures par l'orchestrateur) :** `L_Maison` est agrandie d'environ **25 %** (≈ 20 × 14 m au lieu de 16 × 11), portes intérieures à **120 cm** de large ; même organisation des pièces, mêmes ouvertures extérieures, même contenu. Chemin de ronde, cachettes, zones Dehors, murs invisibles et équilibrage sont refaits et revérifiés.
**Raison :** pièces jugées étroites en test, surtout pour porter la housse.

## D041 — Une release GitHub à chaque fin de sprint — 2026-12-14
**Décision (développeur) :** chaque sprint se termine par une **release GitHub** du dépôt :
- tag `sprint-XX` posé sur `master` une fois les branches validées mergées ;
- notes de version en français : contenu du sprint, contrôles, limites connues ;
- l'exécutable **Shipping** zippé en pièce jointe (`Nettoyeur-sprint-XX-win64.zip`).

Créée avec `gh release create` par l'orchestrateur, **après l'accord explicite du développeur** (publication). Complète D023 et `doc/sprints/README.md`.
**Raison :** garder une trace jouable et téléchargeable de chaque étape du projet.

## D042 — Sprint 2 : « Plus de façons de dissimuler » — 2026-12-17
**Décision (développeur) :** le Sprint 2 reste dans la maison et enrichit la dissimulation :
- lampe UV ;
- traces du joueur (pas dans le sang, empreintes sans gants) ;
- contenants (armoire, sacs poubelle, housse sur un même composant) ;
- se cacher (accroupi, armoire) ;
- recouvrir (tapis, tableau) et casser (débris) ;
- ajustements du Sprint 1.

La **piste art** avance en parallèle : A001, puis A002, puis A003, adaptée au kit de `L_Maison`. Le van, le QG et la boutique restent pour un sprint suivant. Backlog : `doc/sprints/sprint-02-dissimuler.md` (T013–T020).

Règles à trancher au démarrage des tâches, avec une proposition :
- la police a une lampe UV à ses arrêts (proposé : oui) ;
- les morceaux de corps vont dans un sac (proposé : oui, sauf le tronc) ;
- la police n'ouvre pas l'armoire (proposé : non au Sprint 2) ;
- ce que compte le total du score de la police (T013).

**Raison :** choix du développeur entre trois directions (dissimuler, van, art) ; c'est la suite la plus directe des systèmes du Sprint 1.

## D043 — Score de la police en points de suspicion — 2026-12-22
**Décision (développeur) :** remplace la formule de D025. La **suspicion** est la somme de gravité × intensité des preuves **vues** par la police, sans division. Réussite si elle ne dépasse pas un **seuil en points** réglé dans `UMissionDataAsset` (13 pour la maison, l'équivalent des 25 % de 53) et si le joueur n'est pas arrêté. Le score de détection en pourcentage, indicateur de risque en cours de partie, ne change pas.
**Raison :** avec l'ancien pourcentage, les preuves jamais vues comptaient au dénominateur : laisser des traces non vues faisait baisser le score. Seul ce que la police voit doit compter.

## D044 — Import des Static Meshes : avant sur +X, pas de Nanite pour les petits objets — 2026-12-22
**Décision (orchestrateur, d'après les mesures d'A001) :**
- *Offset Rotation* reçoit un lacet de −90° à l'import de tous les Static Meshes : l'avant modélisé vers −Y dans Blender arrive sur +X dans Unreal. Sans ce réglage, il arrive sur +Y.
- *Force Front X Axis*, qui a le même effet, est écarté : l'asset ne le mémorise pas, et un réimport simple remet l'avant sur +Y.
- *Recompute Normals* est décoché, pour garder les arêtes nettes de Blender.
- Nanite est désactivé pour les petits objets.

**Raison :** +X est l'avant d'un acteur Unreal ; une seule convention évite une rotation à corriger dans chaque Blueprint. Le seau a 1 480 triangles : le gain attendu de Nanite est négligeable (raisonnement, sans mesure). Les meshes à os demanderont leur propre essai.

## D045 — Les petits objets physiques n'arrêtent pas le joueur — 2026-12-22
**Décision (orchestrateur) :** tout petit objet physique que le joueur porte ou tire reçoit la réponse de collision **Pawn = Ignore**, comme les outils (T006) et la housse (D037). Le joueur et le policier passent à travers au lieu de le pousser ; les murs, le sol et la visée ne changent pas. Les meubles lourds ne sont pas concernés.
**Raison :** la QA d'A001 a mesuré que le joueur fait passer un seau de 1,2 kg à travers un mur ou sous le sol. Avec Pawn = Ignore, aucune traversée sur 63 essais ; *CCD* ou une masse de 10 kg ne suffisent pas.
**À vérifier en T019 :** la lampe de `L_Maison`, qui passe parfois sous le sol quand on marche dessus (QA de T013), a peut-être la même cause.

## D046 — Lampe UV du joueur et de la police — 2026-12-23
**Décision :**
- La police a une lampe UV **à ses arrêts** : une preuve « UV seulement » à portée y est vue et compte dans la suspicion. En marchant, elle ne la voit pas. (Proposée dans le plan du Sprint 2, accepté par le développeur le 2026-12-22.)
- Clic gauche allume et éteint la lampe du joueur quand il ne porte rien ; quand il porte un objet, il arme toujours le lancer (D019). (Orchestrateur.)
- Une preuve UV découverte garde une marque discrète hors du faisceau, et reste nettoyable. (Orchestrateur.)

**Raison :** sans la police, une preuve UV n'aurait aucun effet. Et comme le joueur ne tient qu'un outil à la fois, il doit pouvoir ranger la lampe puis prendre le chiffon sans perdre l'endroit.

## D047 — Traces du joueur : pas dans le sang, empreintes sans gants — 2026-12-23
**Décision :**
- **Le sang nettoyé ne laisse aucune trace**, même à la lampe UV. (Développeur.)
- Les pas laissés après avoir marché dans le sang sont visibles à l'œil nu, et de plus en plus pâles. (Orchestrateur.)
- Une empreinte de main au plus par objet, sur les objets portés ou tirés. Les outils, la housse, le corps et ses parties n'en reçoivent pas. (Orchestrateur.)
- Les gants se mettent une fois pour toutes, hors de la ceinture. Une mission peut faire commencer le joueur déjà ganté : c'est le cas de `L_Maison` jusqu'à T019, car elle n'a encore ni gants ni lampe UV. (Orchestrateur.)

**Raison :** ce qui est nettoyé ne compte plus, la règle reste claire. Deux nouvelles façons de se trahir suffisent pour ce sprint. Limiter les empreintes évite qu'une partie sans gants soit perdue d'avance.

## D048 — Contenants : housse, sacs poubelle, armoire — 2026-12-28
**Décision (orchestrateur, dans le cadre de D042 et du plan du Sprint 2 accepté par le développeur) :**
- Un seul composant de contenant pour la housse, le sac poubelle et l'armoire.
- Le corps ne va que dans la housse. Ses parties vont aussi dans un sac ou dans l'armoire.
- Le contenu d'un sac ou d'une armoire **fermé** n'est pas vu par la police. La housse garde la règle de D029 : pleine, elle est toujours vue.
- Un sac fermé jeté dehors évacue son contenu. F reprend le dernier objet d'un sac ou d'une armoire ouvert.
- Une preuve visible laissée dans une zone Dehors est **vue d'office au début de la ronde**. Lancer un bras par la fenêtre ne permet plus de le cacher.
- Ajouts acceptés après l'écriture du code : le sac accepte jusqu'à 88 cm (une jambe en mesure 85) ; **G** range l'outil en main dans le contenant ouvert qu'on vise ; un objet refusé dehors tombe dans la zone, au lieu de la traverser.
- La mention « jusqu'à T019 » de D047 ne vaut plus : `L_Maison` contient gants et lampe UV depuis la fin de T015, et le joueur commence sans gants.

**Raison :** une housse mortuaire est suspecte par elle-même, un sac poubelle non. Si les restes jetés dehors n'étaient jamais vus, la housse et les sacs seraient inutiles.
