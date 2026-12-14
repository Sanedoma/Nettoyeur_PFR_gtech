# T007 — Mission MVP, menus et écran de résultat

**Statut :** ✅ Validé par le développeur (2026-12-10), après QA (validé du premier coup, 2026-12-10). Merge dans l'ordre D011.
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
- [x] Compilation sans erreur ni avertissement. *(Build.bat `f3c2ad3` ; Blueprints compilés sans erreur, PIE « No blueprints needed recompiling »)*
- [ ] En jeu packagé ou en *Standalone*, le jeu démarre sur le menu principal. **Jouer** lance la mission, **Quitter** ferme le jeu. *(QA : vérifié en PIE — menu, Jouer, Quitter ; `GameDefaultMap` = `L_MenuPrincipal`. **Standalone à faire par le développeur**, M11.)*
- [x] Le chrono s'affiche et décompte. Le tableau des objectifs au spawn affiche la mission, les objectifs et le chrono.
- [x] **Fin du chrono** (ou `Nettoyeur.Mission.FinChrono`) → ronde simulée → écran de résultat avec des valeurs justes, calcul écrit dans le rapport QA.
- [x] **S'échapper** (E sur le bouton, prompt « E : S'échapper ») → même chemin, raison `Echappe`.
- [x] `Nettoyeur.Mission.Arreter` → **échec** (raison `Arrete`) quel que soit le score.
- [x] Succès si toutes les preuves visibles sont nettoyées. Échec si on part sans rien faire. Les preuves « UV seulement » ne comptent pas dans les preuves vues.
- [x] **Retour au menu** fonctionne. Relancer une mission repart à zéro (chrono, preuves, ceinture).
- [x] Le faux « Mission terminée » a disparu. *(aucune trace de `MissionTerminee` / `AfficherMissionTerminee` / `TexteObjectifMission` dans les assets ; contrôle visuel M12 au développeur)*
- [x] Nettoyage, outils, Grab, Pull et lancer inchangés. Le log ne contient aucun Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes. *(Fil pédagogique rempli à la validation ; M6/M7 corrigés pour D026 par l'orchestrateur)*

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou acteurs en PIE.
- Le fichier enregistré fait foi pour les graphes.
- Tester aussi les cas extrêmes : s'échapper à la 1re seconde, fin du chrono pendant qu'on porte un objet, retour au menu pendant le résultat.

---

## Réalisé par `gameplay-cpp` (2026-12-09) — code écrit, **non compilé**
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T007.

**Fichiers**
- Créés (`Source/Nettoyeur/Mission/`) : `MissionTypes.h` (`EPhaseMission`, `ERaisonFinMission`, `FResultatMission`), `MissionDataAsset.h`, `MissionSubsystem.h/.cpp` (+ `LogMission`, commandes `Nettoyeur.Mission.*`), `ConfigMission.h/.cpp`, `BoutonEchapper.h/.cpp`, `TableauObjectifs.h/.cpp`, `WidgetTableauObjectifs.h/.cpp`, `WidgetHudMission.h/.cpp`, `WidgetResultat.h/.cpp`, `WidgetMenuPrincipal.h/.cpp`, `ControleurMenu.h/.cpp`.
- Modifiés : `Evidence/EvidenceComponent.*` (`bVueParPolice`, `IntensiteVueParPolice`, `PeutEtreVueParPolice`, `MarquerVueParPolice`, `GetContributionVueParPolice`), `Evidence/EvidenceSubsystem.*` (`GetScoreVuParPolice`, `GetTotalMaximal`, `VuePolice=` en fin de ligne des logs), `InteractionTypes.h` (`Utiliser` à la fin), `WidgetInteraction.*` (ligne Utiliser), `PersonnageNettoyeur.*` (E → Utiliser, HUD, écran de résultat, pause, mode d'entrée).
- **Non modifiés :** `Nettoyeur.Build.cs` (UMG, Slate, SlateCore déjà présents), `InteractionComponent.*`, `ComposantNettoyage.*`, `Outils/*`.

**Choix (justifiés dans le journal)**
- **Démarrage** : un acteur `AConfigMission` posé dans le niveau (propriété `Mission` = le Data Asset) démarre la mission à son `BeginPlay`. Pas de GameMode C++ (le GameMode actuel est le Blueprint du modèle : le reparenter est risqué ; c'est au niveau de dire quelle mission il contient). Phase `Aucune` ajoutée pour un monde sans mission (menu).
- **Ronde** : `LancerRonde()` = `SimulerRonde(); TerminerRonde();` — T010 remplace ces deux lignes. Règle « la police peut voir » dans la preuve (`PeutEtreVueParPolice` : Active + Directe + pas déjà vue).
- **Indicateur** : `bVueParPolice` **distinct** de `bDecouverte` (repéré par le joueur ≠ vu par la police) ; l'intensité est figée au moment où la preuve est vue.
- **Touche E** : la même Input Action (`IA_Essuyer`) est liée une 2ᵉ fois en C++ (`ActionUtiliser` → `EntreeUtiliser`) ; le bloc Essuyer du graphe ne change pas. La cible décide : une preuve n'a pas `Utiliser`, le bouton n'a pas `Wipe`. Une seule visée (`UInteractionComponent`). Prompt : texte de la cible (« E : S'échapper »).
- **HUD et écran de résultat** : créés par le personnage (comme la ceinture) — le PlayerController de mission est le Blueprint du modèle. **Menu** : `AControleurMenu` (PlayerController C++ du niveau menu).
- **Fin** : objet tenu lâché (mode lancer coupé avant), écran de résultat, entrées UI seulement, curseur, pause. « Retour au menu » → `OpenLevel(NiveauMenu)` (si vide : Warning et relance du niveau). Relancer = nouveau monde = tout à zéro.
- **Chrono** : deux minuteries (fin + battement d'une seconde qui diffuse `OnChronoChange`) ; aucun Tick dans les widgets.

**Compilation** : à faire **éditeur fermé** (nouvelles classes, `UPROPERTY`, `UFUNCTION`, valeur d'enum). Commande : `CLAUDE.md` §7. Attendu : `Result: Succeeded`, 0 erreur, 0 avertissement.

---

## Procédure éditeur pour `editeur-contenu` (après compilation)
Ordre conseillé : A → J. Noms d'interface : éditeur en français, anglais entre parenthèses.

**A. Dossier** — *Content Browser* → `Content/Nettoyeur/` → clic droit → **Nouveau dossier** → `Mission`.

**B. Widgets** (dans `Content/Nettoyeur/Mission/`). Pour chacun : clic droit → **Interface utilisateur (User Interface)** → **Widget Blueprint** → dans la fenêtre *Choisir la classe parente*, **Toutes les classes** → chercher la classe C++ → **Sélectionner**. Dans le **Concepteur**, chaque élément nommé ci-dessous doit avoir **exactement** ce nom (renommer dans la *Hiérarchie*, F2) : c'est la liaison `BindWidget` ; un nom manquant = erreur de compilation du widget.
1. `WBP_HudMission` (parent **WidgetHudMission**) : *Canvas Panel* → *Text* **`TexteChrono`** ; ancre **haut-centre**, *Position* (0, 30), *Alignment* (0,5 ; 0), *Size To Content* ✓ ; police 40, *Justification* centrée, texte de prévisualisation « 08:00 ».
2. `WBP_Tableau` (parent **WidgetTableauObjectifs**) : en haut à droite du Concepteur, taille d'aperçu **Custom 1000 × 700** (c'est le *Draw Size* de l'écran). *Canvas Panel* → *Border* (ancre plein écran, *Offsets* 0, *Brush Color* gris foncé opaque) → *Vertical Box* (marges 40) contenant, dans l'ordre : *Text* **`TexteNomMission`** (police 48), *Text* **`TexteBriefing`** (police 24, *Auto Wrap Text* ✓), *Text* **`TexteObjectifs`** (police 28), *Text* **`TexteChrono`** (police 36). Espacer avec le *Padding* des slots (bas 20).
3. `WBP_Resultat` (parent **WidgetResultat**) : *Canvas Panel* → *Border* (ancre plein écran, *Offsets* 0, *Brush Color* noir, alpha 0,85) → *Vertical Box* centrée (slot du Border : *Horizontal/Vertical Alignment* = centre) contenant : *Text* **`TexteTitre`** (police 56, centré), *Text* **`TexteDetails`** (police 26), *Button* **`BoutonRetourMenu`** avec un *Text* enfant « Retour au menu ».
4. `WBP_MenuPrincipal` (parent **WidgetMenuPrincipal**) : *Canvas Panel* → *Vertical Box* (ancre centre, *Alignment* 0,5/0,5, *Size To Content* ✓) contenant : *Text* « NETTOYEUR » (police 72, non lié), *Button* **`BoutonJouer`** + *Text* enfant « Jouer », *Button* **`BoutonQuitter`** + *Text* enfant « Quitter » (police 32, *Padding* 10). **Class Defaults** → catégorie *Menu* → **Niveau Mission** = `Lvl_FirstPerson`.
Pour chacun : **Compiler** (aucune erreur `BindWidget`) puis **Enregistrer**.

**C. Menu : PlayerController et Game Mode** (dans `Content/Nettoyeur/Mission/`)
1. Clic droit → **Classe Blueprint** → *Toutes les classes* → `ControleurMenu` → nommer `BP_ControleurMenu`. Ouvrir → **Class Defaults** → *Menu* → **Classe Widget Menu** = `WBP_MenuPrincipal`. Compiler, enregistrer.
2. Clic droit → **Classe Blueprint** → **Game Mode Base** → `BP_GameModeMenu`. Class Defaults → *Classes* : **Player Controller Class** = `BP_ControleurMenu` ; **Default Pawn Class** = **Aucun (None)** ; *HUD Class* = `HUD` (défaut). Compiler, enregistrer.

**D. Niveau du menu** — **Fichier → Nouveau niveau (New Level)** → **Niveau vide (Empty Level)** ; **Fichier → Enregistrer le niveau sous** → `Content/Nettoyeur/Maps/L_MenuPrincipal`. Fenêtre **Paramètres du monde (World Settings)** → *Game Mode* → **GameMode Override** = `BP_GameModeMenu`. Enregistrer. (Pas de lumière nécessaire : seul le widget est visible.) Revenir ensuite sur `Lvl_FirstPerson`.

**E. Data Asset de mission** — `Content/Nettoyeur/Mission/` → clic droit → **Divers (Miscellaneous)** → **Data Asset** → classe `MissionDataAsset` → `DA_Mission_Maison` :
- *Nom Mission* = « Mission 1 — La maison » ;
- *Briefing* = « Un appel anonyme. Une maison, une victime, et pas beaucoup de temps avant que la police ne fasse sa ronde. Fais disparaître les traces. » ;
- *Objectifs* (4 éléments, bouton +) : « Nettoyer le sang », « Effacer les empreintes », « Ne rien laisser derrière soi », « Partir avant la police » ;
- *Regles* : **Duree Nettoyage** = 480, **Seuil Reussite** = 25 ;
- *Niveaux* : **Niveau Menu** = `L_MenuPrincipal`. Enregistrer.

**F. Project Settings** — **Modifier → Paramètres du projet → Cartes et modes (Maps & Modes)** → **Game Default Map** = `L_MenuPrincipal`. **Editor Startup Map : ne pas toucher** (reste `Lvl_FirstPerson`). Vérifier dans `Config/DefaultEngine.ini` : `GameDefaultMap=/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal`.

**G. Blueprints du tableau et du bouton** (dans `Content/Nettoyeur/Mission/`)
1. Classe Blueprint → *Toutes les classes* → `TableauObjectifs` → `BP_TableauObjectifs`. Panneau **Composants** → sélectionner **Ecran** → Détails → *Interface utilisateur (User Interface)* → **Widget Class** = `WBP_Tableau` (vérifier *Space* = World, *Draw Size* = 1000 × 700). Compiler, enregistrer.
2. Classe Blueprint → `BoutonEchapper` → `BP_BoutonEchapper`. Composant **MeshBouton** → *Transform* → *Scale* = (0,3 ; 0,3 ; 0,1) (bouton de 30 cm, 10 cm d'épaisseur) ; matériau au choix (ex. `BasicShapeMaterial` tel quel). Class Defaults → *Bouton* → **Texte Prompt** = « E : S'échapper » (valeur par défaut, vérifier). Vérifier *Profil Interactions* → *Allowed Interactions* = [Utiliser]. Compiler, enregistrer.

**H. `BP_FirstPersonCharacter`** → **Class Defaults** :
- *Mission | Entrees* → **Action Utiliser** = `IA_Essuyer` (la touche E ; **ne pas** créer d'autre Input Action) ;
- *Mission | Interface* → **Classe Widget Hud Mission** = `WBP_HudMission`, **Classe Widget Resultat** = `WBP_Resultat`.
Compiler, enregistrer. **Ne pas toucher au graphe** (le bloc « Mission terminée » est le geste du développeur, section K).

**I. `WBP_Interaction`** → **Class Defaults** → *Interaction | Prompt* → **Textes Interactions** → **+** → clé **Utiliser**, valeur « E : Utiliser ». (Recommandé ; le bouton affiche de toute façon son propre texte « E : S'échapper ».) Compiler, enregistrer.

**J. `Lvl_FirstPerson`**
1. **Placer des acteurs (Place Actors)** → chercher « Config Mission » → glisser dans le niveau près du *Player Start* (position sans importance). Détails → *Mission* → **Mission** = `DA_Mission_Maison`. **Un seul** dans le niveau.
2. Glisser `BP_TableauObjectifs` près du point de départ et des outils, à ~150 cm du sol (centre), la **flèche rouge (X) tournée vers le joueur** (si le texte n'apparaît pas, tourner l'acteur de 180° en Z).
3. Glisser `BP_BoutonEchapper` à côté, à ~100 cm du sol (sur un socle ou un mur), visible et visable depuis le départ.
4. **Enregistrer tout** (Ctrl+Maj+S).

---

## Réalisé par `editeur-contenu` (2026-12-09) — A à J faits, sauf les Concepteurs
Détail, valeurs et correspondance MCP → gestes : `doc/agents/editeur-contenu.md`, entrée T007.
- **Créés** dans `Content/Nettoyeur/Mission/` : `WBP_HudMission`, `WBP_Tableau`, `WBP_Resultat`, `WBP_MenuPrincipal` (bonnes classes parentes, **Concepteurs vides**, *Niveau Mission* du menu = `Lvl_FirstPerson`), `BP_ControleurMenu` (*Classe Widget Menu* = `WBP_MenuPrincipal`), `BP_GameModeMenu` (*Player Controller Class* = `BP_ControleurMenu`, *Default Pawn Class* = Aucun), `BP_TableauObjectifs` (*Ecran → Widget Class* = `WBP_Tableau`), `BP_BoutonEchapper` (disque 30 × 10 cm, `BasicShapeMaterial`, prompt « E : S'échapper », [Utiliser]), `DA_Mission_Maison` (« Mission 1 — La maison », briefing, 4 objectifs, 480 s, 25 %, *Niveau Menu* = `L_MenuPrincipal`).
- **Niveau** `Content/Nettoyeur/Maps/L_MenuPrincipal` (vide, *GameMode Override* = `BP_GameModeMenu`).
- **Project Settings** : *Game Default Map* = `L_MenuPrincipal` (`DefaultEngine.ini`) ; *Editor Startup Map* inchangée.
- **`BP_FirstPersonCharacter`** (Class Defaults seulement) : *Action Utiliser* = `IA_Essuyer`, *Classe Widget Hud Mission* = `WBP_HudMission`, *Classe Widget Resultat* = `WBP_Resultat`.
- **`WBP_Interaction`** : ligne *Utiliser* → « E : Utiliser » (déjà présente par défaut, enregistrée dans l'asset).
- **`Lvl_FirstPerson`** : `ConfigMission` (−100 ; 0 ; 260 ; *Mission* = `DA_Mission_Maison`), `BP_TableauObjectifs` (320 ; 0 ; 360, lacet 180 : droit devant au spawn, derrière les outils), `SM_SocleBouton` (cube 40 × 40 × 95 cm en 200 ; −180 ; 252,5 — ajout de l'agent pour que le bouton ne flotte pas), `BP_BoutonEchapper` (200 ; −180 ; 305, posé sur le socle).
- **Contrôle (PIE)** : `Lvl_FirstPerson` → `Mission demarree : DA_Mission_Maison (Mission 1 — La maison), chrono 480 s, seuil 25.0 %`, `Total = 11.00` ; `Nettoyeur.Mission.Duree 20` → fin du chrono → `ECHEC | Raison = RondeTerminee | Score final = 36.4 % | Vues = 2 | Restantes = 1 | Traitees = 0 | Traces du joueur = 0` ; `L_MenuPrincipal` → `BP_GameModeMenu_C`, `BP_ControleurMenu_C`, curseur visible, aucun pion, `WBP_MenuPrincipal_C` créé. **Aucun Warning ni Error du jeu.** Affichages non vérifiables (Concepteurs vides).

---

## Gestes du développeur (G1 à G5, puis K)
Ces gestes ne se scriptent pas proprement (arbre du Concepteur, nœuds d'un graphe). Ordre : G1 → G4, puis K, puis G5.

**Rappels pour G1 à G4** (éditeur en français, anglais entre parenthèses) :
- Ouvrir le WBP (double-clic dans `Content/Nettoyeur/Mission/`) → onglet **Concepteur (Designer)** en haut à droite.
- Ajouter un élément : panneau **Palette** (à gauche) → taper son nom dans la recherche → **glisser** l'élément sur son parent dans le panneau **Hiérarchie (Hierarchy)**. Le premier élément (*Canvas Panel*) se glisse sur la ligne du haut `[WBP_…]`.
- Renommer : sélectionner l'élément dans la Hiérarchie → **F2** → nom **exact** (majuscules comprises) → Entrée. C'est ce nom qui relie l'élément au C++ (`BindWidget`).
- Les réglages de placement sont dans **Détails → Emplacement (Slot)** ; police : **Détails → Apparence (Appearance) → Police (Font) → Taille (Size)** ; texte : **Détails → Contenu (Content) → Texte (Text)**.
- Fin de chaque WBP : **Compiler** → le *Journal de compilation* (en bas) ne doit plus afficher « Une association de widget requise … n'a pas été trouvée » → **Enregistrer**.
- Type « Text » de la Palette = *Text Block* ; « Button » = *Button*. Un nom correct sur un mauvais type = message d'erreur à la compilation.

**G1 — `WBP_HudMission`** (le chrono en haut de l'écran)
1. Palette → **Canvas Panel** → glisser sur `[WBP_HudMission]`.
2. Palette → **Text** → glisser sur *Canvas Panel* → F2 → **`TexteChrono`**.
3. *TexteChrono* → Détails → Emplacement : **Ancres (Anchors)** → choisir **haut-centre** (2ᵉ case de la 1ʳᵉ ligne) ; **Position X** = 0, **Position Y** = 30 ; **Alignement (Alignment)** X = 0,5, Y = 0 ; **Taille selon le contenu (Size To Content)** ✓.
4. Apparence → Police → **Taille** = 40 ; **Justification** = centrée (icône du milieu). Contenu → Texte = `08:00` (aperçu seulement : le C++ le réécrit).
5. Compiler (aucun message) → Enregistrer.

**G2 — `WBP_Tableau`** (le contenu de l'écran du tableau, 1000 × 700 pixels)

Principe : un **cadre** (*Border*) qui remplit tout l'écran du tableau, une **boîte verticale** dedans, et 4 textes empilés dans la boîte. **Seul le cadre se place** ; la boîte et les textes se rangent tout seuls (pas de position à saisir pour eux).

1. **Taille d'aperçu.** Barre en haut à droite du Concepteur : la liste déroulante qui affiche **Remplir l'écran (Fill Screen)** → choisir **Personnalisé (Custom)** → deux champs apparaissent à côté : **1000** et **700**. (Ne change que l'aperçu, pas le jeu.)
2. **Canvas Panel.** Palette → rechercher `Canvas Panel` → le glisser sur la ligne `[WBP_Tableau]` de la Hiérarchie.
3. **Le cadre (Border).** Palette → `Border` → le glisser **sur *Canvas Panel*** dans la Hiérarchie. Le sélectionner, puis dans **Détails** :
   - **Emplacement (Slot) → Ancres (Anchors)** : cliquer sur la liste → une grille de 16 petits schémas s'ouvre → cliquer **le dernier, en bas à droite** (le carré qui s'étire dans les deux sens = « plein écran »).
   - Juste en dessous, les champs deviennent **Décalage gauche / haut / droite / bas (Offset Left / Top / Right / Bottom)** → mettre **0** dans les quatre. Le cadre couvre maintenant tout l'aperçu.
   - **Apparence (Appearance) → Couleur du pinceau (Brush Color)** : cliquer sur le rectangle de couleur → la *pipette de couleur* s'ouvre → dans les champs **R, G, B** taper **0.03** chacun, **A** = **1** → **OK**. (Résultat : gris très foncé. La valeur exacte n'a pas d'importance, il faut juste un fond sombre pour lire du texte blanc.)
   - **Contenu (Content) → Remplissage (Padding)** : taper **40** dans le champ principal (les 4 côtés se remplissent). C'est la marge entre le bord du tableau et le texte.
4. **La boîte verticale.** Palette → `Vertical Box` → la glisser **sur *Border*** dans la Hiérarchie. Aucun réglage : elle prend tout l'intérieur du cadre.
5. **Les 4 textes.** Palette → `Text` → glisser **sur *Vertical Box***, quatre fois. Dans la Hiérarchie ils apparaissent l'un sous l'autre (l'ordre de la Hiérarchie = l'ordre à l'écran, de haut en bas). Les renommer avec **F2**, du haut vers le bas, puis régler chacun :

   | Ordre (haut → bas) | Nom (F2) | Apparence → Police → Taille | Emplacement → Remplissage (Padding) | Autre |
   |---|---|---|---|---|
   | 1 | **`TexteNomMission`** | 48 | déplier la flèche → **Bas (Bottom)** = 20, le reste 0 | — |
   | 2 | **`TexteBriefing`** | 24 | Bas = 20 | **Retour à la ligne automatique (Auto Wrap Text)** ✓ (catégorie *Retour à la ligne (Wrapping)*) |
   | 3 | **`TexteObjectifs`** | 28 | Bas = 20 | — |
   | 4 | **`TexteChrono`** | 36 | rien | — |

   - **Couleur des textes** : ne rien changer (blanc par défaut, lisible sur le fond sombre).
   - **Position** : rien à saisir ; le « Remplissage bas = 20 » crée simplement un espace sous le texte.
   - Le texte affiché dans l'aperçu (« Text Block ») n'a pas d'importance : le C++ le remplace en jeu.
6. **Compiler** → le Journal de compilation ne doit plus rien signaler → **Enregistrer**.

Si un des 4 textes est mal placé (par exemple à côté de la boîte au lieu de dedans) : dans la Hiérarchie, il doit être **décalé sous *Vertical Box*** ; sinon, le glisser sur *Vertical Box*.

**G3 — `WBP_Resultat`** (l'écran de fin)
1. Palette → **Canvas Panel** → sur `[WBP_Resultat]`.
2. Palette → **Border** → sur *Canvas Panel* : Ancres **plein écran**, décalages 0 / 0 / 0 / 0 ; **Couleur du pinceau** = noir (R = G = B = 0), **A = 0,85** ; Contenu → **Alignement horizontal (Horizontal Alignment)** = **centre**, **Alignement vertical (Vertical Alignment)** = **centre** (icônes « centrer »).
3. Palette → **Vertical Box** → sur *Border*.
4. Dans la *Vertical Box*, dans l'ordre :
   - **Text** → **`TexteTitre`** : police 56, Justification centrée ; Emplacement → **Alignement horizontal** = centre ; Remplissage bas = 20 ; texte d'aperçu « MISSION ÉCHOUÉE ».
   - **Text** → **`TexteDetails`** : police 26 ; Remplissage bas = 30 ; texte d'aperçu sur quelques lignes (Maj+Entrée pour aller à la ligne).
   - **Button** → **`BoutonRetourMenu`** : Emplacement → **Alignement horizontal** = centre.
   - **Text** glissé **sur `BoutonRetourMenu`** (il devient son enfant) : texte `Retour au menu`, police 32, **couleur** (Apparence → Couleur et opacité) noire pour être lisible sur le bouton clair. Nom sans importance (non lié).
5. Compiler (aucun message) → Enregistrer.

**G4 — `WBP_MenuPrincipal`** (le menu)
1. Palette → **Canvas Panel** → sur `[WBP_MenuPrincipal]`.
2. Palette → **Vertical Box** → sur *Canvas Panel* : Ancres **centre** (case du milieu) ; Position X = 0, Y = 0 ; **Alignement** X = 0,5, Y = 0,5 ; **Taille selon le contenu** ✓.
3. Dans la *Vertical Box*, dans l'ordre :
   - **Text** : texte `NETTOYEUR`, police 72, Justification centrée, Remplissage bas = 40 (nom libre, non lié).
   - **Button** → **`BoutonJouer`** : Emplacement → Remplissage = 10 (tous les côtés) ; Alignement horizontal = **remplir (Fill)**. Puis un **Text** glissé **sur** `BoutonJouer` : `Jouer`, police 32, couleur noire, Justification centrée.
   - **Button** → **`BoutonQuitter`** : mêmes réglages ; **Text** enfant `Quitter`, police 32, couleur noire.
4. Compiler (aucun message) → Enregistrer.
5. **Class Defaults** (barre d'outils) → catégorie *Menu* → vérifier **Niveau Mission** = `Lvl_FirstPerson` (déjà réglé par l'agent ; il doit avoir survécu à la compilation).

### Geste du développeur : retirer le faux « Mission terminée » (K)
À faire **à la main** dans `BP_FirstPersonCharacter` (graphe non scriptable de façon fiable). Le graphe est décrit dans `doc/agents/editeur-contenu.md` (T001, point 4.d) ; s'il diffère, garder le principe : l'événement ne doit plus que mettre la barre à jour.
1. Ouvrir `BP_FirstPersonCharacter` → onglet **Event Graph**. **Ctrl+F** → taper `RecevoirProgressionNettoyage` → double-clic sur le résultat : le graphe se centre sur l'événement rouge **RecevoirProgressionNettoyage** (sortie *Progression*).
2. Repérer, à sa droite, les nœuds de la « mission terminée » : **>=** (B = 1.0), **Branch** n° 1, **Get MissionTerminee**, **NOT Boolean**, **Branch** n° 2, **Set MissionTerminee**, **Afficher Mission Terminee**. Le nœud **Mettre A Jour Progression** (cible = le widget, entrée *Progression*) est à **garder**.
3. Sélectionner les 7 nœuds à retirer (Ctrl+clic sur chacun, ou cadre de sélection en évitant *Mettre A Jour Progression* et l'événement) → touche **Suppr**.
4. Relier la broche blanche **▶ (then)** de *RecevoirProgressionNettoyage* à la broche blanche d'entrée de **Mettre A Jour Progression**. Vérifier que **Progression** (vert) de l'événement est toujours relié à **Progression** de *Mettre A Jour Progression*, et que sa **Target** est toujours reliée au widget (`NewVar`) ; sinon : clic droit → **Get NewVar** → relier à *Target*.
5. Panneau **Mon Blueprint (My Blueprint)** → *Variables* → **MissionTerminee** → clic droit → **Rechercher les références (Find References)** : aucun résultat attendu → clic droit → **Supprimer**.
6. **Compiler** (aucune erreur, aucun avertissement) → **Enregistrer**.
7. Contrôle : **Ctrl+Maj+F** (*Find in Blueprints*) → `MissionTerminee` → seuls peuvent rester des résultats dans `WBP_Interaction` (fonction `AfficherMissionTerminee`). Nettoyage facultatif (développeur ou `editeur-contenu`) : dans `WBP_Interaction`, supprimer la fonction **AfficherMissionTerminee** puis le texte **TexteObjectifMission** du Concepteur (« Mission 1 — Première maison », remplacé par le tableau et le HUD) ; compiler, enregistrer.
8. En jeu : nettoyer complètement une tache → la barre se remplit, **aucun** « MISSION TERMINÉE ! » ne s'affiche.

**G5 — Contrôle rapide après G1 à G4 et K** (le reste est fait par la QA)
1. **Jouer** (PIE) sur `Lvl_FirstPerson` : en haut de l'écran, `08:00` puis `07:59`… ; droit devant, le tableau affiche « Mission 1 — La maison », le briefing, 4 lignes « - … » et `Temps restant : 07:5x`.
2. Viser le bouton sur le socle (à droite) → prompt `E : S'échapper` → **E** → écran « MISSION ÉCHOUÉE » sur fond noir transparent, bilan, bouton « Retour au menu » ; curseur visible.
3. Clic **Retour au menu** → menu « NETTOYEUR » avec **Jouer** et **Quitter** → **Jouer** → retour dans la mission, chrono à `08:00`.
4. Si un texte manque : vérifier son nom exact (F2) et que **Compiler** ne signale plus rien. Prévenir l'orchestrateur, qui passe la tâche à la QA.

---

## Procédure de test pour `qa`
Pré-requis : compilation OK, étapes A à J et K faites. Niveau réel (`Lvl_FirstPerson`) : **2 taches de sang** (gravité 2, Directe) + **cube Empreinte** (gravité 7, **UV seulement**) → total **11** ; les outils souillables (éponge, serpillière ; 0,25 de souillure par essuyage) deviennent des preuves de **gravité 3, Directe** ; serpillière = 0,5 de nettoyage par essuyage, éponge = 0,25. Score final = 100 × Σ(gravité × intensité des preuves vues) / total. Lire le log avec les filtres `LogMission` et `LogPreuves`.

- **M1 — Démarrage (PIE sur `Lvl_FirstPerson`)** : log `Mission demarree : DA_Mission_Maison (Mission 1 — La maison), chrono 480 s, seuil 25.0 %` puis `Phase de mission : Nettoyage`. HUD en haut : `08:00` puis `07:59`, `07:58`… (une fois par seconde). Tableau : nom, briefing, 4 lignes « - … », `Temps restant : 07:5x` qui décompte. `Nettoyeur.Mission.Etat` → `Phase = Nettoyage`, `Score de detection (risque, ...) = 100.0 %`, `Score vu par la police = 0.0 %`, `Total = 11.00`. Aucun Warning.
- **M2 — Prompt et E** : viser le bouton → `E : S'échapper` (et rien d'autre). Viser une tache avec l'éponge en main → `E : Nettoyer (Éponge)` comme avant. E sur une tache nettoie **sans** terminer la mission ; E sur le bouton n'appelle aucun nettoyage (`Nettoyeur.Score` inchangé avant la fin).
- **M3 — S'échapper à la 1ʳᵉ seconde, sans rien faire** : E sur le bouton tout de suite → log `Bouton S'echapper utilise par ...`, `Le joueur s'echappe`, `Phase de mission : Ronde`, `Ronde simulee : 2 preuve(s) vue(s)`, `Phase de mission : Resultat`, ligne `Resultat : ECHEC | Raison = Echappe | Score final = 36.4 % (seuil 25.0 %) | Vues = 2 | Restantes = 1 | Traitees = 0 | Traces du joueur = 0 | Temps utilise = 1.x s`. Calcul : 100 × (2×1 + 2×1) / 11 = 36,4 %. Écran : « MISSION ÉCHOUÉE », « Tu t'es échappé avant la fin. », mêmes nombres, `Temps utilisé : 00:01` (ou 00:02). Jeu en pause (un objet qui tombait reste figé), curseur visible, ZQSD / souris / E sans effet. `Nettoyeur.ListePreuves` : les 2 taches `VuePolice=oui (1.00)`, l'empreinte `VuePolice=non`.
- **M4 — Fin du chrono** (relancer) : `Nettoyeur.Mission.Duree 10` → HUD `00:10`, log `Chrono regle a 10 s.` ; attendre → même bilan que M3 mais `Raison = RondeTerminee`, texte « La police a terminé sa ronde. », temps ≈ durée réelle écoulée. Variante : `Nettoyeur.Mission.FinChrono` → idem immédiatement ; la 2ᵉ fois → Warning `pas de Nettoyage en cours` (attendu, test d'erreur).
- **M5 — Arrestation** (relancer) : `Nettoyeur.Mission.Arreter` → `ECHEC | Raison = Arrete | Score final = 0.0 % | Vues = 0 | Restantes = 3 | Traitees = 0 | Traces = 0` (pas de ronde) ; écran « Tu as été arrêté par la police. » — **échec bien que le score soit 0 %**.
- **M6 — Succès** (relancer) : ramasser la serpillière, essuyer chaque tache 2 fois (1 → 0,5 → 0, les deux neutralisées ; serpillière souillée 0,25 × 4 = 1,0). `Nettoyeur.Mission.Etat` → `Total = 14.00`. `Nettoyeur.Mission.FinChrono` (le joueur reste : la serpillière en ceinture est vue) → `SUCCES | Vues = 1 | Restantes = 1 | Traitees = 2 | Traces du joueur = 1`, score = 100 × 3×1 / 14 = **21,4 %** ≤ 25. **Variante D026** : s'échapper au lieu de FinChrono → la serpillière est emportée → `Vues = 0 | Restantes = 2`, **0,0 %**. Écran « MISSION RÉUSSIE ». (Avec l'éponge : 8 essuyages, souillure plafonnée à 1 → même résultat.) Les preuves « UV seulement » ne sont jamais comptées comme vues (empreinte toujours `VuePolice=non`).
- **M7 — Seuil exact** (relancer) : serpillière, essuyer **une** tache 2 fois (serpillière à 0,5), `Nettoyeur.Mission.FinChrono` → vues = tache 2 (2×1) + serpillière (3×0,5) = 3,5 / 14 = **25,0 %** → **SUCCES** (≤ seuil). Variante D026 (s'échapper avec la serpillière en ceinture) : 2 / 14 = **14,3 %**.
- **M8 — Fin du chrono en portant un objet** : `Nettoyeur.Mission.Duree 5`, porter une caisse (clic droit maintenu), armer le lancer (clic gauche) et attendre → la caisse est **lâchée, pas lancée** (pas de vitesse vers l'avant), l'arc disparaît, l'écran de résultat s'affiche.
- **M9 — Retour au menu et relance** : clic « Retour au menu » → `L_MenuPrincipal` : menu, curseur visible, aucune touche de jeu. **Jouer** → `Lvl_FirstPerson` : curseur caché, souris qui tourne la caméra, ZQSD, `Mission demarree`, HUD `08:00`, `Nettoyeur.Score` = taches intactes (intensité 1.00), `Nettoyeur.Inventaire` = `0/4`, `Nettoyeur.Mission.Etat` = Nettoyage. Double-clic rapide sur « Retour au menu » ou « Jouer » : un seul chargement.
- **M10 — Menu seul** : PIE directement sur `L_MenuPrincipal` : pas de personnage, pas de HUD, aucun Warning. **Quitter** → la partie s'arrête (PIE) / le jeu se ferme (Standalone).
- **M11 — Standalone** : *Play → Standalone Game* (ou clic droit sur `Nettoyeur.uproject` → *Launch Game*) : le jeu démarre sur le **menu principal** (Game Default Map). Jouer → mission ; Retour → menu ; Quitter → fermeture.
- **M12 — « Mission terminée » disparu** : nettoyer entièrement une tache → la barre se remplit, aucun texte « MISSION TERMINÉE ! ».
- **M13 — Non-régression** : nettoyage filtré par l'outil, souillure et teinte, ceinture (F, G, 1–4, molette), Grab / Pull / lancer D019 inchangés (rejouer T006 Q2, Q7, Q9, Q10 rapidement).
- **M14 — Bouton sans mission** : (facultatif) dans un niveau sans `ConfigMission`, E sur un `BP_BoutonEchapper` → log `Bouton S'echapper : aucune mission en cours.`, rien d'autre ; le HUD reste caché, le tableau affiche « Aucune mission dans ce niveau. ».
- **M15 — Log** : aucun Warning / Error du jeu (en particulier pas `ActionUtiliser n'est pas renseignee`, `ClasseWidgetResultat n'est pas reglee`, `NiveauMenu n'est pas regle`, `BindWidget`), hors tests d'erreur volontaires (M4 variante).

## Fil pédagogique
- **Ce que le joueur voit :** le jeu s'ouvre sur un menu (Jouer / Quitter). Dans la maison, un chrono décompte en haut de l'écran et un tableau rappelle la mission et les objectifs. Quand le temps est écoulé, ou si on appuie sur le bouton « S'échapper », la police passe, puis un écran dit « MISSION RÉUSSIE » ou « MISSION ÉCHOUÉE » avec le bilan. « Retour au menu » permet de rejouer.
- **L'idée en mots simples :** une partie, c'est comme un match : un coup d'envoi, un temps de jeu, un coup de sifflet final et un tableau des scores. Le jeu retient dans quelle « phase » il est (on nettoie, la police regarde, c'est fini), et chaque phase a ses règles. La police ne voit que ce qui se voit à l'œil nu, et ce que tu emportes en partant, elle ne le trouve pas.
- **Ce qu'on apprend :** machine à états (`enum` de phases) ; sous-système de monde qui vit le temps d'un niveau ; minuterie qui se répète au lieu d'un Tick ; structure de données (`USTRUCT`) pour le résultat ; événements (delegates) pour prévenir l'interface ; widget dans le monde (`UWidgetComponent`) ; pause et modes d'entrée UI / jeu ; changer de niveau (`OpenLevel`, `TSoftObjectPtr`) ; PlayerController de menu ; boutons UMG reliés au C++. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) `UMissionDataAsset` (durée, seuil, objectifs) ; 2) `UMissionSubsystem` (phases, chrono, fin, résultat) ; 3) `AConfigMission` posé dans le niveau ; 4) indicateur « vue par la police » sur la preuve et score final ; 5) interaction Utiliser + bouton S'échapper ; 6) widgets C++ (HUD, tableau, résultat, menu) et leurs WBP ; 7) niveau du menu et carte de démarrage ; 8) retirer l'ancien « Mission terminée ». Détail : journaux `gameplay-cpp.md`, `editeur-contenu.md`, entrée T007.
- **Pièges rencontrés :** le Concepteur d'un widget ne se remplit pas par script → le nom exact de chaque élément (`BindWidget`) fait le lien avec le code, une majuscule fausse suffit à le casser ; le mode « UI seulement » du menu survit au changement de niveau → il faut remettre le mode jeu au début de la mission ; si la mission se termine pendant qu'on vise un lancer, relâcher l'objet le lancerait → couper d'abord le mode lancer ; une règle oubliée (l'éponge sale qu'on emporte) se découvre en se demandant « et si… ? » avant d'écrire le code.
- **Pour aller plus loin :** affiche le chrono en rouge sous 1 minute ; ajoute une note en étoiles (3 étoiles sous 10 %, 2 sous 25 %) sur l'écran de résultat ; ou ajoute un bouton « Rejouer » qui relance directement la mission.
