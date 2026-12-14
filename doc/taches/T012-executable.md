# T012 — Exécutable du sprint 1

**Statut :** En cours (démarrée le 2026-12-14)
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
- [ ] Les builds Development et Shipping réussissent, sans erreur de cook ni de build ; les avertissements sont listés.
- [ ] `Nettoyeur.exe` (Shipping) démarre sur le menu principal. Jouer charge `L_Maison`, avec HUD, chrono, réticule et tableau.
- [ ] Une mission complète se joue jusqu'au résultat :
  - **échec** (arrêté, ou trop de preuves vues) ;
  - **réussite** (scénario de la fiche T011) ;
  - **fuite** avec la ronde en 3e personne.
  - Dans chaque cas, retour au menu puis Quitter.
- [ ] Le champ de vision est visible dans l'exécutable (D038). Les matériaux et les textes sont corrects : aucun matériau gris par défaut, aucun texte manquant.
- [ ] Aucun crash. Le log de l'exécutable (`Builds/.../Saved/Logs/`) ne contient aucune Error du jeu.
- [ ] `Builds/` est ignoré par Git.
- [ ] Journal, notions et **Fil pédagogique** conformes.
- [ ] Après validation et merges dans `master` : tag `sprint-01` et **release GitHub** « Sprint 1 » avec le zip Shipping et les notes de version (D041), publiée avec l'accord du développeur.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
