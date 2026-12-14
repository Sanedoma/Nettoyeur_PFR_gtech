# T012 — Exécutable du sprint 1

**Statut :** ✅ Validé par le développeur (2026-12-14), après QA (validé du premier coup). Reste : merges dans `master` (D011), tag `sprint-01` et release GitHub (D041).
**Agents :** `editeur-contenu` (réglages de packaging, build), puis `qa` (test de l'exécutable) ; `gameplay-cpp` seulement si le build Shipping révèle un problème de code (à signaler à l'orchestrateur)
**Branche :** `tache/T012-executable`, depuis `tache/T011-maison` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Dépend de :** T011 (validée le 2026-12-14)

## Objectif
Livrer un **exécutable Windows jouable** du Sprint 1 :
- il démarre sur le menu principal ;
- on y joue une mission complète dans `L_Maison`, jusqu'au résultat (succès **et** échec) ;
- on revient au menu, puis on quitte, sans crash.

C'est la condition de fin de sprint (D023). On ne change aucun gameplay.

## Règles (orchestrateur)
- **Cartes incluses** : `L_MenuPrincipal` et `L_Maison` seulement. On les déclare dans *Project Settings → Packaging → List of maps to include in a packaged build*. *Game Default Map* reste `L_MenuPrincipal` (déjà fait en T007). `Lvl_FirstPerson` et `L_Maison01` sont des niveaux de test : on ne les inclut pas.
- **Deux builds** :
  1. **Development** pour les tests. Les commandes console `Nettoyeur.*` y fonctionnent, ce qui permet de tester vite.
  2. **Shipping** pour la livraison. Pas de console, pas de commandes de test. C'est le livrable du sprint.
- **Dossier de sortie** : `Builds/Sprint01/<Configuration>/` à la racine du projet. `Builds/` est **ajouté au `.gitignore`** : on ne versionne jamais un exécutable.
- **Méthode** : *Platforms → Windows → Package Project* dans l'éditeur, ou RunUAT `BuildCookRun` en ligne de commande, éditeur **fermé** pour éviter les conflits de fichiers. La commande exacte utilisée est documentée.
- **Pas de nouvelle fonctionnalité.** Si un problème n'apparaît qu'en exécutable (référence manquante, asset non cuit, chemin en dur, comportement différent en Shipping), on le corrige au plus petit, puis on le signale et on le documente.
- **Release GitHub (D041, demande du développeur)** : chaque fin de sprint donne une release. Pour le Sprint 1 :
  - zip de l'exécutable **Shipping** : `Nettoyeur-sprint-01-win64.zip`, contenu du dossier `Builds/Sprint01/Shipping/Windows/` ;
  - tag `sprint-01` sur `master`, posé **après** les merges des branches validées (ordre D011) ;
  - release « Sprint 1 — MVP la maison » créée avec `gh release create`, avec des notes en français : ce qu'on peut faire dans le jeu, les contrôles, les limites connues et la configuration requise ;
  - **publication seulement après l'accord explicite du développeur**, car c'est public.
- **Icône, nom, écran de démarrage** : valeurs par défaut, sauf si un réglage simple de *Project Settings → Description* suffit (nom du projet « Nettoyeur »).

## Travail attendu (`editeur-contenu`)
1. Régler le packaging : cartes à inclure, configuration de build, dossier de sortie. Ajouter `Builds/` au `.gitignore`.
2. Construire la version **Development** et la lancer une première fois : le menu s'affiche, Jouer charge la maison.
3. Construire la version **Shipping**.
4. Documenter dans le journal :
   - chaque réglage, avec le chemin du menu et la valeur ;
   - la commande ou les clics du packaging ;
   - la durée, la taille du dossier et les avertissements du cook ;
   - les notions nouvelles (cook, packaging, configurations Development et Shipping, pak) dans `doc/notions.md`.
5. Écrire une **procédure de test** de l'exécutable pour la QA et pour le développeur.

## Fichiers autorisés
- `Config/DefaultGame.ini` et `Config/DefaultEngine.ini` (réglages de packaging et de description) ;
- `.gitignore` ;
- doc : la fiche T012, `doc/agents/editeur-contenu.md`, `doc/notions.md`.

## Hors périmètre
- Tout changement de gameplay ou de niveau, sauf un correctif minimal qui bloque l'exécutable (à signaler).
- Installeur, signature, publication ailleurs que dans les releases GitHub du dépôt.
- Optimisation.

## Critères d'acceptation
- [x] Les builds Development et Shipping réussissent, sans erreur de cook ni de build ; les avertissements sont listés.
- [ ] `Nettoyeur.exe` (Shipping) démarre sur le menu principal. Jouer charge `L_Maison`, avec HUD, chrono, réticule et tableau.
- [ ] Une mission complète se joue jusqu'au résultat :
  - **échec** (arrêté, ou trop de preuves vues) ;
  - **réussite** (scénario de la fiche T011) ;
  - **fuite** avec la ronde en 3e personne.
  - Dans chaque cas, retour au menu puis Quitter.
- [x] Le champ de vision est visible dans l'exécutable (D038). Les matériaux et les textes sont corrects : aucun matériau gris par défaut, aucun texte manquant.
- [x] Aucun crash. Le log de l'exécutable (`Builds/.../Saved/Logs/`) ne contient aucune Error du jeu.
- [x] `Builds/` est ignoré par Git.
- [ ] Journal, notions et **Fil pédagogique** conformes.
- [ ] Après validation et merges dans `master` : tag `sprint-01` et **release GitHub** « Sprint 1 » avec le zip Shipping et les notes de version (D041), publiée avec l'accord du développeur.

## Réalisation editeur-contenu (2026-12-14)
Détail complet (réglages avec leur chemin dans *Project Settings*, commande, options, durées, tailles, pièges, notions) : [journal editeur-contenu, entrée T012](../agents/editeur-contenu.md).
- **Réglages** (`Config/DefaultGame.ini`) : *Description → Project Name* = `Nettoyeur`, *Description* renseignée ; *Packaging → Build Configuration* = **Shipping** ; *Packaging → List of maps to include in a packaged build* = `L_MenuPrincipal`, `L_Maison`. *Game Default Map* = `L_MenuPrincipal` (inchangé, `DefaultEngine.ini`). `.gitignore` : `Builds/` et `Build/*/FileOpenOrder/` (journaux du cook).
- **Commande** (PowerShell, éditeur fermé) : `RunUAT.bat BuildCookRun -project=… -target=Nettoyeur -platform=Win64 -clientconfig=Development|Shipping -build -cook -stage -pak -stagingdirectory=<projet>/Builds/Sprint01/<Config> -noP4 -utf8output -unattended -nocompileeditor`. Écart : `-stagingdirectory` au lieu de `-archive` (même résultat, sans copie en double : disque presque plein).
- **Résultats** : Development 6 min 03 s, **1,05 Go** ; Shipping 1 min 04 s, **723 Mo**. Cook : 593 paquets, **0 erreur, 0 avertissement** (les deux fois). Cartes cuites : `L_MenuPrincipal`, `L_Maison` (+ `Entry` du moteur) ; pas `Lvl_FirstPerson` ni `L_Maison01`.
- **Premier contrôle (automatisé)** — Development : menu chargé ; directement sur `L_Maison` avec `-ExecCmds` : `Mission demarree`, 13 preuves / 53,00, S'échapper → ronde en 3e personne → `ECHEC | Echappe | 75.5 % | Vues = 11 | Restantes = 2` ; chrono à 3 s → `ECHEC | Arrete` ; journaux sans Warning ni Error ; captures : matériaux corrects, tableau, HUD, champ de vision jaune visible. Shipping : démarre sur le menu, processus stable, pas de journal (normal en Shipping).
- **Pas testé par `editeur-contenu`** : les clics Jouer / Retour au menu / Quitter et une partie jouée à la main → procédure ci-dessous.
- **Point d'attention** : il ne reste que **≈ 2,3 Go** libres sur `C:`.

## Procédure de test de l'exécutable (QA et développeur)
**Où est le jeu**
- **Shipping (le livrable)** : `Builds/Sprint01/Shipping/Windows/Nettoyeur.exe` — double-clic. Pas de console, pas de commandes, pas de journal : on joue « pour de vrai ».
- **Development (pour tester vite)** : `Builds/Sprint01/Development/Windows/Nettoyeur.exe` — la console s'ouvre avec la touche **`²`** (ou `~`, sous Échap) et accepte les commandes `Nettoyeur.*`. Journal : `Builds/Sprint01/Development/Windows/Nettoyeur/Saved/Logs/Nettoyeur.log`.
- Fenêtré pour les tests : raccourci ou PowerShell `& ".../Windows/Nettoyeur.exe" -windowed -ResX=1280 -ResY=720` (ajouter `-log` en Development pour voir le journal en direct). **Alt+Entrée** bascule plein écran / fenêtre.
- **Quitter** : bouton *Quitter* du menu. En cas de blocage : Alt+F4, ou Gestionnaire des tâches → `Nettoyeur-Win64-Shipping` / `Nettoyeur` → Fin de tâche (et le noter comme défaut).
- Touches : les mêmes que dans l'éditeur (fiche T011, « Tests du développeur ») — clic droit maintenu = porter, clic gauche = armer le lancer, R = tirer (corps), E = utiliser/ouvrir, molette = changer d'outil (sans objet) ou tourner l'objet porté.
- Positions utiles (Development, console) : cachette 1 `BugItGo 460 1320 100 0 90 0`, cachette 2 `BugItGo 1795 900 100 0 180 0` (taper `Walk` après). En Shipping il faut y aller à pied (plan de la maison dans la fiche T011).

**Tests** (faire d'abord en **Shipping** ; si quelque chose cloche, refaire en Development pour avoir le journal)

| # | Ce que tu fais | Ce que tu dois voir |
|---|---|---|
| E1 | Lance `Nettoyeur.exe` | fenêtre « Nettoyeur », écran noir avec **NETTOYEUR**, boutons **Jouer** et **Quitter** ; pas de message d'erreur |
| E2 | Clique **Jouer** | `L_Maison` se charge : HUD, **chrono 08:00** qui descend, réticule au centre, ceinture 1–4 et « Poids », **tableau** lisible dans l'entrée (accents corrects) |
| E3 | Fais le tour des 6 pièces | murs, sol, meubles, sang, corps **avec leurs couleurs** (aucun matériau gris à damier), pièces éclairées, ciel par les fenêtres, rien ne flotte |
| E4 | **Échec par arrestation** : ne fais rien, reste au milieu de la chambre ; en Development `Nettoyeur.Mission.FinChrono` (en Shipping, attends la fin du chrono, 8 min) | le policier arrive, **zone jaune-orangé translucide au sol** devant lui (D038) ; il te voit en arrivant à la chambre → écran de résultat **ÉCHEC — arrêté** |
| E5 | Sur l'écran de résultat : **Retour au menu** | le menu revient ; **Jouer** relance une partie neuve (chrono 08:00, tout remis en place) |
| E6 | **Fuite** : partie neuve, bouton **S'échapper** tout de suite | fondu, vue **derrière le policier en 3e personne**, zone jaune visible, ronde complète ; résultat **ÉCHEC — échappé, 75,5 %** ; Retour au menu |
| E7 | **Échec par score** : partie neuve, ne touche à rien, va en **cachette 1** (derrière l'armoire de la chambre, contre le mur sud), fin du chrono | jamais vu ; **ÉCHEC, 75,5 %** (trop de preuves vues) |
| E8 | **Réussite** (scénario T011, Q14) : housse (entrée) → porter au salon, ouvrir (E), y mettre le corps (R) et les 3 morceaux (bras cuisine, jambe chambre, bras salle de bain), fermer (E), la porter dehors par P3 puis P2 ; lampe dehors par F1, chaise par F2, couteau (derrière le canapé, par le nord) par une fenêtre ; **nettoyer au moins 2 traces de sang** laissées en traînant le corps et en portant les morceaux (éponge) ; aller en **cachette 1** ; fin du chrono (Development : `Nettoyeur.Mission.FinChrono`) | messages « … évacué(e) dehors » ; vitesse réduite en portant la housse pleine ; ronde sans te voir ; **RÉUSSITE**, score **< 25 %** (QA T011 : 20,3 % avec 2 traces nettoyées) |
| E9 | Après chaque fin (E4, E6, E7, E8) : **Retour au menu** puis **Quitter** | le jeu se ferme proprement, **aucune fenêtre de crash** (« Unreal Engine has crashed »), le processus disparaît du Gestionnaire des tâches |
| E10 | (Development) ouvre `Windows/Nettoyeur/Saved/Logs/Nettoyeur.log` après une partie | `Mission demarree : DA_Mission_Maison … 480 s` ; `Nettoyeur.ListePreuves` → **13 preuves, Total maximal = 53.00** ; **aucune ligne `Error`** et aucun Warning de `LogMission`, `LogPolice`, `LogPreuves`, `LogCorps`, `LogOutils` (les lignes `Failed to load 'aqProf.dll'`, `VtuneApi`, `WinPixGpuCapturer` sont normales) |
| E11 | `git status` à la racine du projet | `Builds/` n'apparaît pas (ignoré) |

**Échec du test** si : crash ou fenêtre d'erreur, matériau gris/damier, texte manquant ou carré à la place d'un accent, champ de vision invisible, score ou résultat différent de l'éditeur, Jouer/Retour/Quitter sans effet. Noter alors la version (Shipping/Development), le numéro du test, et joindre le journal de la Development.

## Fil pédagogique
- **Ce que le joueur voit :** un vrai jeu qu'on lance en double-cliquant sur `Nettoyeur.exe`, sans ouvrir Unreal : le menu, la maison, la police, l'écran de fin, et Quitter.
- **L'idée en mots simples :** dans l'éditeur, le jeu est comme une recette en train d'être cuisinée, avec tous les ustensiles sur la table. Faire l'exécutable, c'est « mettre en boîte » : on cuit seulement les plats utiles (le menu et la maison), on les range dans de grosses boîtes (les fichiers `.pak`), et on ajoute le programme qui sait les ouvrir. La version **Development** garde une petite porte pour le cuisinier (la console) ; la version **Shipping** est celle qu'on donne aux joueurs, sans porte.
- **Ce qu'on apprend :** la liste des cartes à inclure et la carte de démarrage ; le *cook* (convertir les assets pour Windows) ; le packaging en ligne de commande (`RunUAT BuildCookRun`) et son équivalent dans le menu *Platforms → Windows → Package Project* ; Development contre Shipping ; lire le journal d'un exécutable et lui passer des commandes au lancement (`-ExecCmds`) ; ne jamais versionner un exécutable (`.gitignore`). Voir `doc/notions.md`.
- **Étapes à refaire :** 1) régler les cartes à inclure et la configuration ; 2) ignorer `Builds/` dans Git ; 3) construire la Development et la tester avec la console ; 4) construire la Shipping ; 5) jouer une partie complète à la souris (réussite, échec, fuite), revenir au menu, quitter. Détail : journal `editeur-contenu.md`, entrée T012.
- **Pièges rencontrés :** le disque presque plein (un build prend 0,7 à 1 Go, sans compter les copies intermédiaires) → construire directement dans le dossier final ; la Shipping n'écrit pas de journal et ignore la carte passée en argument → tester d'abord en Development ; un build lancé depuis l'éditeur suit la configuration réglée dans les Project Settings.
- **Pour aller plus loin :** donne une icône au jeu (*Project Settings → Platforms → Windows → Game Icon*) et refais la Shipping ; ou mesure combien pèse le jeu si on ajoute `Lvl_FirstPerson` aux cartes incluses.
