# T007 — Mission MVP, menus et écran de résultat

**Statut :** En cours (gameplay-cpp)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T007-mission-menus`, depuis `tache/T006-outils-inventaire` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §4.6, §9 (résultat), §10.5 ; `doc/sprints/sprint-01-mvp-maison.md` (règles du MVP)
**Dépend de :** T006 (validée)

## Objectif
Donner au jeu **un début et une fin** : on part du menu principal, on lance la mission, un chrono tourne, la mission se termine (fin du chrono, bouton « S'échapper » ou arrestation), un écran de résultat s'affiche, puis on revient au menu. On retire le faux « Mission terminée » Blueprint (dette n° 14).

## Règles (D024 et choix de l'orchestrateur, D025)
- **Phases** : `Nettoyage` (le chrono tourne) → `Ronde` (la police inspecte) → `Resultat`.
  - La vraie ronde arrive en **T010**. En T007, la phase Ronde est **simulée et instantanée** : toutes les preuves **Actives** et de visibilité **Directe** sont marquées « vues par la police ». Le point d'accroche de T010 doit rester simple, par exemple une fonction `TerminerRonde()` qu'appellera la vraie ronde.
- **Fin de mission** : la raison est l'une de `RondeTerminee`, `Echappe` (bouton) ou `Arrete` (réservé à T010, testable par une commande console).
  - S'échapper pendant le Nettoyage passe par la ronde simulée, sans le joueur.
- **Score final** = Σ (gravité × intensité des preuves **vues par la police**) / total. Le total est le même qu'aujourd'hui (`UEvidenceSubsystem`).
  - Le score de détection actuel, qui compte toutes les preuves actives, reste disponible : c'est le « risque » affiché pendant le jeu par les commandes de debug.
- **Succès** si le score final ≤ `SeuilReussite` (défaut **25 %**, réglable) **et** que le joueur n'a pas été arrêté. Sinon, **échec**.
- **Chrono** : `DureeNettoyage` par défaut **8 min**, réglable. Il est affiché en haut de l'écran et sur le tableau.

## Travail attendu

### `gameplay-cpp`
1. **`UMissionDataAsset`** (`Source/Nettoyeur/Mission/`) :
   - `NomMission` et `Briefing` ;
   - `Objectifs` (liste de textes affichés sur le tableau) ;
   - `DureeNettoyage` ;
   - `SeuilReussite` ;
   - `NiveauMenu` (nom ou soft reference du niveau du menu principal).
2. **`UMissionSubsystem`** (`UWorldSubsystem`) :
   - **Démarrage** : la mission démarre au `BeginPlay` du niveau de mission s'il y trouve sa configuration. Il peut s'agir d'un acteur `AConfigMission` posé dans le niveau, ou des réglages du GameMode. Choisis et justifie.
   - **Machine à états** : `EPhaseMission` et `GetPhase()`.
   - **Chrono** : `GetTempsRestant()`, avec un timer et non un Tick si possible.
   - **Fin** : `TerminerNettoyage()` (fin du chrono), `Echapper()`, `TerminerRonde()`, `SignalerArrestation()`.
   - **Résultat** : `FResultatMission`, avec :
     - la raison de fin et le succès ou l'échec ;
     - le score final et le seuil ;
     - le nombre de preuves vues, de preuves restantes (actives non vues), de preuves traitées (neutralisées ou évacuées) et de traces créées par le joueur ;
     - le temps utilisé.
   - **Événements** : `OnPhaseChange` et `OnMissionTerminee`.
   - **Données de preuve** : ajouter à `UEvidenceComponent` un indicateur « vue par la police » distinct de `bDecouverte`, ou réutiliser `bDecouverte` en le justifiant. T008 (tableau) et T010 (ronde) s'en serviront.
3. **Bouton « S'échapper »** : acteur `ABoutonEchapper`, utilisé par le système d'interaction existant. Ajoute une interaction **`Utiliser`** (touche **E**, prompt « E : S'échapper ») dont le profil est porté par l'acteur. E reste « Nettoyer » sur une preuve : c'est la cible visée qui décide. Il appelle `Echapper()`.
4. **Tableau des objectifs** : acteur `ATableauObjectifs` avec un `UWidgetComponent`. Il affiche le nom de la mission, le briefing, les objectifs et le chrono. La classe C++ du widget s'appelle `UWidgetTableauObjectifs`.
5. **HUD de mission** : chrono en haut de l'écran (`UWidgetHudMission`), créé par le personnage ou le PlayerController ; justifie le choix.
6. **Écran de résultat** (`UWidgetResultat`) :
   - affiché à `OnMissionTerminee`, avec toutes les lignes du `FResultatMission`, le succès ou l'échec, et un bouton **« Retour au menu »** qui ouvre le `NiveauMenu` ;
   - jeu en pause, curseur visible, entrées de jeu coupées.
7. **Menu principal** (`UWidgetMenuPrincipal`) :
   - boutons **Jouer**, qui ouvre le niveau de mission (réglable), et **Quitter** ;
   - un GameMode ou PlayerController de menu (curseur visible, entrées UI seulement), si c'est nécessaire.
8. **Commandes console** (hors Shipping) :
   - `Nettoyeur.Mission.Etat` ;
   - `Nettoyeur.Mission.FinChrono` ;
   - `Nettoyeur.Mission.Echapper` ;
   - `Nettoyeur.Mission.Arreter` ;
   - `Nettoyeur.Mission.Duree <secondes>`.
9. **Doc** :
   - journal et notions (`UWorldSubsystem` déjà vu ? Timer, `UWidgetComponent`, `OpenLevel`, `SetPause`, modes d'entrée UI / jeu…) ;
   - **procédure éditeur pas à pas** pour `editeur-contenu` ;
   - **procédure nœud par nœud** pour retirer le bloc « Mission terminée » (`RecevoirProgressionNettoyage`) du graphe de `BP_FirstPersonCharacter`. C'est un geste du développeur : ne le scripte pas.

### `editeur-contenu`
1. `Content/Nettoyeur/Mission/` :
   - `DA_Mission_Maison` (8 min, seuil 25 %, 3 à 5 objectifs simples : « Nettoyer le sang », « Effacer les empreintes », « Ne rien laisser derrière soi », « Partir avant la police ») ;
   - les Widget Blueprints enfants : `WBP_Tableau`, `WBP_HudMission`, `WBP_Resultat`, `WBP_MenuPrincipal`.
2. Niveau **`L_MenuPrincipal`**, avec son GameMode si besoin. **Project Settings → Maps & Modes → Game Default Map = `L_MenuPrincipal`**. L'Editor Startup Map ne change pas.
3. Dans `Lvl_FirstPerson` (niveau de mission jusqu'à T011) : configuration de mission, `BP_TableauObjectifs` et `BP_BoutonEchapper` près du point de départ et des outils.
4. Signaler au développeur le geste du graphe (« Mission terminée »).

## Fichiers / assets autorisés
- `Source/Nettoyeur/Mission/*` (nouveau), `InteractionTypes.h`, `WidgetInteraction.*`, `PersonnageNettoyeur.*`, `Evidence/*` (indicateur « vue »), `Nettoyeur.Build.cs` si un module manque.
- `Content/Nettoyeur/Mission/*`, `Content/Nettoyeur/Maps/L_MenuPrincipal`, `Lvl_FirstPerson`, `BP_FirstPersonCharacter`, `WBP_Interaction` (ligne Utiliser), `Config/DefaultEngine.ini` (Game Default Map).

## Hors périmètre
- La vraie ronde de police et l'arrestation réelle (T010).
- L'évacuation dehors (T008).
- Le corps (T009).
- La maison (T011).
- Le packaging (T012).
- Les options, la sauvegarde, le QG.

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] En jeu packagé ou en *Standalone*, le jeu démarre sur le menu principal. **Jouer** lance la mission, **Quitter** ferme le jeu.
- [ ] Le chrono s'affiche et décompte. Le tableau des objectifs au spawn affiche la mission, les objectifs et le chrono.
- [ ] **Fin du chrono** (ou `Nettoyeur.Mission.FinChrono`) → ronde simulée → écran de résultat avec des valeurs justes, calcul écrit dans le rapport QA.
- [ ] **S'échapper** (E sur le bouton, prompt « E : S'échapper ») → même chemin, raison `Echappe`.
- [ ] `Nettoyeur.Mission.Arreter` → **échec** (raison `Arrete`) quel que soit le score.
- [ ] Succès si toutes les preuves visibles sont nettoyées. Échec si on part sans rien faire. Les preuves « UV seulement » ne comptent pas dans les preuves vues.
- [ ] **Retour au menu** fonctionne. Relancer une mission repart à zéro (chrono, preuves, ceinture).
- [ ] Le faux « Mission terminée » a disparu.
- [ ] Nettoyage, outils, Grab, Pull et lancer inchangés. Le log ne contient aucun Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou acteurs en PIE.
- Le fichier enregistré fait foi pour les graphes.
- Tester aussi les cas extrêmes : s'échapper à la 1re seconde, fin du chrono pendant qu'on porte un objet, retour au menu pendant le résultat.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
