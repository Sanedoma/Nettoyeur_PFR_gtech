# T010 — Ronde de police

**Statut :** ✅ Validé par le développeur (2026-12-11), après QA (3 re-vérifications : D033, R2, R4, R5, D034). Merge dans l'ordre D011.
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T010-ronde-police`, depuis `tache/T009-corps-housse` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §9 (inspection) ; D024, D025, D026, D031
**Dépend de :** T007 (point d'accroche `LancerRonde` / `TerminerRonde` / `SignalerArrestation`), T009

## Objectif
Remplacer la ronde **simulée** de T007 par de **vrais policiers** qui marchent dans la maison et regardent autour d'eux :
- une preuve qu'ils **voient** compte dans le score final ;
- s'ils **voient le joueur**, c'est l'échec (arrestation) ;
- quand ils ont fini leur chemin, la mission se termine.

## Règles (D031, orchestrateur)

### Déroulement
- **Arrivée de la police.**
  - Fin du chrono → phase `Ronde` → les policiers du niveau **apparaissent** à leur point de départ (l'entrée de la maison) et commencent leur chemin.
  - Le joueur est **toujours dans la maison** pendant la ronde. Il peut :
    - continuer à nettoyer ;
    - se cacher derrière les murs ;
    - ou appuyer sur le bouton **S'échapper**.
- **S'échapper pendant la ronde.** Le reste de la ronde est **simulé** (règle T007) : chaque preuve Active, visible et non emportée est vue. La raison de fin est `Echappe`.
  - S'échapper **avant** la ronde : ronde simulée entière, comme en T007.
- **Fin de la ronde.** Quand **tous** les policiers ont fini leur chemin, `TerminerRonde()` est appelé et la raison de fin est `RondeTerminee`.
- **Niveau sans policiers.** Si le niveau n'a **aucun** policier, la ronde reste simulée (comportement T007). Les tests existants continuent de marcher.

### Les policiers
- **Acteur.** `APolicier` est un pion simple.
  - L'apparence est faite de formes de base bleues réglées dans le Blueprint : corps, tête, « casquette » qui montre la direction du regard.
  - Le pion n'a **pas d'IA ni de NavMesh** au MVP.
- **Chemin.** Le policier suit un chemin de points placés à la main : `ACheminRonde`, une liste de points modifiables dans le viewport ou une spline (à choisir et justifier). Il se déplace en ligne droite d'un point à l'autre, à vitesse constante :
  - `VitesseMarche`, défaut 150 cm/s ;
  - au sol, sans traverser les objets : un simple balayage (*sweep*) suffit. Si quelque chose bloque, il attend puis repart ; pas de pathfinding.
- **Arrêt aux points.** À chaque point marqué « arrêt », il s'arrête `DureeArret` secondes (défaut 3) et **balaie la pièce du regard** : rotation gauche-droite de ±`AngleBalayage`, défaut 60°.
- **Plusieurs policiers.** Chaque policier a son propre chemin (1 ou 2 policiers au MVP).

### Le regard (les rayons)
- **Rythme.** Toutes les `IntervalleRegard` secondes (défaut 0,2), le policier regarde dans un **cône** : demi-angle `DemiAngleVision` défaut 45°, portée `PorteeVision` défaut 1500 cm, depuis ses yeux.
- **Preuves.** Pour chaque preuve qui `PeutEtreVueParPolice()` (Active, visibilité Directe, ni évacuée ni emportée) et qui est dans le cône, il lance **des rayons** (*line traces*) vers elle. Si **un** rayon arrive sans obstacle, elle est **vue** : `MarquerVueParPolice()`, avec l'intensité figée (T007).
  - Pour une tache plate au sol, viser un point légèrement au-dessus de la surface, pour que le sol ne bloque pas le rayon.
  - Pour une preuve **dans la housse** : on vise la **housse**, son acteur parent (D029 : la housse pleine dans la maison est vue).
  - Les preuves en UV seulement ne sont **jamais** vues (règle existante).
- **Joueur.** Le même test se fait sur le **joueur** : deux rayons, vers la tête et vers le centre. Joueur vu → `SignalerArrestation()` → échec, raison `Arrete`, et la mission se termine **tout de suite**.
  - Petite tolérance réglable : il faut être vu pendant `TempsAvantArrestation` secondes d'affilée (défaut 0,5 s), pour qu'un simple coin d'écran ne suffise pas.
- **Ce qui n'est pas géré au MVP.** Pas de lumière ni d'ombre : on voit tout ce qui n'est pas masqué, la lampe UV restant à part. Pas de bruit, pas de poursuite.
- **Debug.** Commande et option `bAfficherDebugVision` qui dessinent le cône et les rayons (vert : libre, rouge : bloqué).

### Bilan
Aucun changement de formule : le score final reste celui de T007, calculé sur les preuves vues par la police. Une preuve que les policiers **ne voient pas** pendant leur ronde, parce qu'elle est cachée derrière un mur ou hors de leur chemin, **n'est pas vue** : c'est tout l'intérêt de la vraie ronde. Elle compte dans « Restantes », c'est-à-dire laissée dans la maison mais non vue.

## Travail attendu

### `gameplay-cpp`
1. `APolicier`, `ACheminRonde`, et la vision (rayons, cône, tolérance joueur).
2. **Brancher sur `UMissionSubsystem`.**
   - `LancerRonde()` fait apparaître ou active les policiers du niveau ; s'il n'y en a pas, il garde la ronde simulée.
   - Les policiers terminent la ronde avec `TerminerRonde()`. Un joueur vu déclenche `SignalerArrestation()`. S'échapper pendant la ronde simule le reste.
   - Utiliser une **source unique** pour la règle « porté par le joueur » (`EstPorteParJoueur`, D028/D030) : ce que le joueur porte pendant la ronde n'est **pas** vu à part. Le joueur lui-même peut être vu, et cela suffit.
3. **Policiers placés dans le niveau, cachés jusqu'à la ronde**, ou **apparaissant** à la ronde : choisir le plus simple et le justifier. Le level designer doit pouvoir placer chemin et départ dans le viewport.
4. **Commandes console** (hors Shipping) :
   - `Nettoyeur.Ronde.Etat` (policiers, point courant, preuves vues) ;
   - `Nettoyeur.Ronde.Debug 0|1` ;
   - `Nettoyeur.Ronde.Vitesse <x>` (accélérer les tests).
5. **HUD.** Pendant la ronde, le HUD de mission affiche « La police inspecte… » à la place du chrono : un texte par le C++, sans nouveau widget si possible.
6. **Documentation.**
   - Journal avec « Pièges / gestes clés ».
   - Notions : *line trace* et canaux, produit scalaire pour le cône, interpolation de rotation, *sweep*… si elles sont nouvelles.
   - **Procédure éditeur** pas à pas pour `editeur-contenu`. Les gestes non scriptables vont clic par clic pour le **développeur**.
   - **Procédure de test QA** avec valeurs attendues.
   - Statut : « Code écrit, à compiler ».

### `editeur-contenu`
- **`BP_Policier`** : formes bleues, avec la direction du regard visible.
- **Dans `Lvl_FirstPerson`**, niveau de mission jusqu'à T011 :
  - **un** policier avec un chemin qui fait le tour de la plate-forme et passe près des preuves ;
  - au moins **une preuve masquée** derrière un obstacle (mur ou caisse) qu'il ne doit pas voir ;
  - un endroit où le joueur peut se cacher.
- **Durée de la ronde de test** : environ 30 à 60 s, avec `DA_Mission_Maison` inchangé.

## Fichiers et assets autorisés
- **Code :** `Source/Nettoyeur/Police/*` (nouveau), `Source/Nettoyeur/Mission/*`, `Source/Nettoyeur/Evidence/*` (si une aide à la visée des preuves est nécessaire), `PersonnageNettoyeur.*` (si besoin pour la cible « joueur »).
- **Contenu :** `Content/Nettoyeur/Police/*` (nouveau), `Content/Nettoyeur/Mission/*`, `Lvl_FirstPerson`.

## Hors périmètre
- IA, NavMesh, poursuite, bruit, lumière et ombres.
- Animations et modèles Blender du policier (piste art).
- La maison (T011) et le packaging (T012).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement.
- [x] Fin du chrono : le policier apparaît, suit son chemin, s'arrête et balaie aux points d'arrêt. Le HUD affiche « La police inspecte… ».
- [x] Une preuve visible sur son chemin est **vue** (log + `Ronde.Etat`). Une preuve **masquée** par un obstacle ne l'est **pas**. Une preuve UV n'est jamais vue. La housse pleine dans la maison est vue.
- [x] Joueur dans le cône sans obstacle pendant au moins 0,5 s → **échec** `Arrete` immédiat. Joueur caché derrière un obstacle → pas d'échec.
- [x] Fin du chemin → écran de résultat, raison `RondeTerminee`. Le bilan correspond à ce que le policier a réellement vu (calcul dans le rapport QA).
- [x] S'échapper pendant la ronde → reste simulé, raison `Echappe`. Niveau sans policier → ronde simulée comme en T007.
- [x] Debug : cône et rayons visibles.
- [x] Aucune régression : nettoyage, outils, Grab, Pull, lancer, mission, zone Dehors, corps, housse. Le log ne contient aucun Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- **Cas extrêmes à tester** :
  - joueur qui traverse le cône très vite (moins de 0,5 s) ;
  - preuve nettoyée **pendant** la ronde, avant ou après que le policier l'a vue ;
  - housse évacuée pendant la ronde (rien ne doit s'évacuer : phase Ronde, T008) ;
  - policier bloqué par un objet sur son chemin.

## Réalisation `gameplay-cpp` (code écrit, à compiler)
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T010.
- **Nouveaux :** `Source/Nettoyeur/Police/CheminRonde.h/.cpp` (`ACheminRonde`, `FPointRonde`), `Source/Nettoyeur/Police/Policier.h/.cpp` (`APolicier`, `EEtatPolicier`, `LogPolice`, commandes `Nettoyeur.Ronde.*`).
- **Modifiés :** `Mission/MissionSubsystem.h/.cpp` (départ des policiers, `SignalerFinChemin`, arrêt à la fin), `Mission/WidgetHudMission.h/.cpp` (`TexteRonde`), `Evidence/EvidenceComponent.h/.cpp` (`GetActeurVisible`).
- **Compilation :** éditeur **fermé** puis `Build.bat` (nouvelles classes et `UPROPERTY` : Live Coding ne suffit pas).
- **Correctifs après QA (D033, R2, R4, R5)** : `Police/Policier.cpp` seulement (Live Coding) — le policier traverse les objets qui simulent la physique **sans les pousser** (capsule en *QueryOnly*, R5) ; policier détruit pendant la ronde → la mission est prévenue ; `Joueur vu` remis à non à la fin.
- **Correctif « texte du verdict »** : `Mission/WidgetResultat.h/.cpp` (un `.h` change : éditeur fermé + `Build.bat`) — phrase de verdict (arrêté / trop de preuves, non vu / réussite) et libellé « Score des preuves vues par la police ».
- **Ajout « réticule »** : `WidgetReticule.h/.cpp` (nouveau, dessiné en C++ par `NativePaint`) et `PersonnageNettoyeur.h/.cpp` (création, masquage à l'écran de résultat) ; aucun geste dans le Concepteur ; éditeur fermé + `Build.bat`.
- **Choix à valider par l'orchestrateur :** chemin = liste de points (pas de spline) ; policiers posés dans le niveau et cachés jusqu'à la ronde ; regard penché de `InclinaisonRegard` = 15° ; `HauteurMarche` = 20 cm (plus bas = enjambé) ; bloqué → attend 1 s et réessaie, renonce au point après `DureeMaxBloque` = 8 s (la ronde finit toujours).

### Réglages (Détails de `BP_Policier` ou de l'instance)
| Catégorie | Propriété | Défaut |
|---|---|---|
| Policier \| Chemin | *Chemin* (instance seulement) | — (obligatoire) |
| | *Vitesse Marche* | 150 cm/s |
| | *Vitesse Rotation* | 360 °/s |
| | *Duree Arret* | 3 s |
| | *Angle Balayage* | 60° |
| | *Hauteur Marche* | 20 cm |
| | *Duree Attente Bloque* / *Duree Max Bloque* | 1 s / 8 s |
| Policier \| Regard | *Intervalle Regard* | 0,2 s |
| | *Demi Angle Vision* / *Portee Vision* | 45° / 1500 cm |
| | *Inclinaison Regard* | 15° vers le bas |
| | *Marge Au Dessus Preuve* | 3 cm |
| | *Temps Avant Arrestation* | 0,5 s |
| Policier \| Debug | *Afficher Debug Vision* | non |

## Procédure éditeur pour `editeur-contenu`
Pré-requis : C++ compilé (éditeur fermé, `Build.bat`), puis éditeur rouvert ; `Lvl_FirstPerson` ouvert ; aucun PIE ; `git status` propre. Repères du niveau : entrées T008 / T009 de `doc/agents/editeur-contenu.md` (spawn (0 ; 0 ; 302) regard +X ; disque central z = 210, rayon 350 ; blocs z = 200 jusqu'à ~500 cm ; rampe `SM_Ramp11` x 500 → 900, y −200 → 200, de z 200 à 0 ; tableau des objectifs (320 ; 0 ; 360), bas à z 285 ; socle du bouton (200 ; −180), 40 × 40 × 95 cm ; zone Dehors x 520 → 720, y −530 → −230 ; housse (−60 ; 130)).

### P1. Matériaux bleus
1. **Navigateur de contenu** → créer le dossier `Content/Nettoyeur/Police/`.
2. Clic droit → **Matériau** → **Instance de matériau** → `MI_Policier_Bleu` ; double-clic → *Parent* = `BasicShapeMaterial` (moteur) → *Vector Parameter Values* → cocher **Color** = **(0,05 ; 0,15 ; 0,6)** → **Enregistrer**.
3. Même chose : `MI_Policier_BleuFonce`, *Color* = **(0,02 ; 0,04 ; 0,15)** (casquette, pour que le regard se lise).

### P2. `BP_Policier`
1. `Content/Nettoyeur/Police/` → clic droit → **Classe Blueprint** → **Toutes les classes** → chercher `Policier` → **Sélectionner** → nommer `BP_Policier`. Double-clic.
2. Panneau **Composants** : constater `Capsule` (racine), `MeshCorps`, `PivotRegard` → `MeshTete`, `MeshCasquette` (tous hérités du C++, déjà à la bonne taille : corps cylindre Ø 60 × 145 cm, tête sphère Ø 30 à 160 cm du sol, casquette 40 × 32 × 8 cm qui dépasse vers l'avant).
3. **MeshCorps** et **MeshTete** → *Matériaux* → *Élément 0* = `MI_Policier_Bleu`. **MeshCasquette** → `MI_Policier_BleuFonce`.
4. Vérifier dans le viewport du Blueprint : la visière de la casquette pointe vers la **flèche X** (avant), la tête est légèrement penchée vers le bas (15°, inclinaison du regard).
5. Ne rien changer d'autre (valeurs du C++). **Compiler** → **Enregistrer**.

### P3. Chemin et policier dans `Lvl_FirstPerson`
1. **Placer des acteurs** → chercher « Chemin Ronde » → glisser dans le niveau → *Emplacement* = **(0 ; 0 ; 210)**, rotation 0, échelle 1 → Organiseur → **F2** → `Chemin_Ronde1`. (Origine au centre de la plate-forme : les points sont relatifs à elle.)
2. **Détails** → *Ronde* → *Points* → **+** six fois, puis remplir (X ; Y ; Z relatifs ; Z sans importance, le policier reste au sol) :

| Index | Position (X ; Y ; Z) | Arrêt | Rôle |
|---|---|---|---|
| 0 | (950 ; 0 ; −210) | non | pied de la rampe (sol de l'arène) |
| 1 | (430 ; −120 ; −10) | **oui** | haut de la rampe : regarde vers −X (tache 2, couteau) |
| 2 | (330 ; −280 ; −10) | non | contourne le socle du bouton par le bas (−Y) |
| 3 | (−150 ; −280 ; 0) | **oui** | côté gauche : corps cloué (balayage) |
| 4 | (−280 ; 250 ; −10) | **oui** | côté droit, devant le mur-cachette |
| 5 | (150 ; 220 ; 0) | **oui** | fin : tache 1, corps décapité |

   Les losanges apparaissent dans le viewport quand `Chemin_Ronde1` est sélectionné ; on peut aussi les déplacer à la souris (W).
3. Glisser `BP_Policier` → *Emplacement* = **(1400 ; 0 ; 92)** (sol de l'arène + 92 : la capsule fait 180 cm), *Rotation* Z = **180** (face à la maison) → Organiseur → **F2** → `Policier_1` → **Détails** → *Policier \| Chemin* → *Chemin* = `Chemin_Ronde1` (liste déroulante ou pipette).
4. Contrôles (traces ou à l'œil) : aucun segment ne passe à moins de 35 cm (rayon de la capsule) d'un obstacle plus haut que 20 cm — en particulier le **socle du bouton** (x 180 → 220, y −200 → −160), le **tableau** (x ≈ 320, y −105 → 105, de z 285 à 435 : la tête du policier monte à 380), la **housse** (x −155 → 35, y 95 → 165), le **corps cloué** et le **corps décapité** ; tous les points sont sur la plate-forme ou l'arène (pas dans le vide). Si un point est mal placé, le déplacer et le noter dans le journal.
   Longueur ≈ 26 m à 150 cm/s + 4 arrêts de 3 s ≈ **30 s** de ronde.

### P4. Mur-cachette (preuve masquée + cachette du joueur)
1. **Placer des acteurs** → *Formes de base* → **Cube** → libellé `Mur_Cachette` ; *Emplacement* = **(−100 ; 360 ; 300)**, *Échelle* = **(3 ; 0,2 ; 2)** → mur de 300 × 20 × 200 cm, de x −250 à 50, posé sur les blocs (z 200 → 400) ; matériau `BasicShapeMaterial`. Collision par défaut du cube (*BlockAll* : bloque le canal Visibility et le policier).
2. Il cache `Bras_Corps` (−100 ; 420 ; 205,5), qui est derrière lui vu de tout le chemin : c'est la **preuve masquée**. Ne pas déplacer `Bras_Corps`.
3. Il sert de **cachette** : le joueur debout derrière (y ≈ 420 à 470, x −200 → 0) n'est vu d'aucun point du chemin (la tête du policier, à z 360, est sous le haut du mur, z 400).
4. **Fichier → Enregistrer tout (Ctrl+Maj+S)**. `DA_Mission_Maison` inchangé.

### P5. Contrôle rapide (PIE)
`Nettoyeur.Ronde.Etat` → `1 policier(s)`, `Policier_1 | Etat = Cache | Point 1/6`. `Nettoyeur.Ronde.Debug 1`, `Nettoyeur.Mission.FinChrono` → le policier apparaît, cône jaune, chemin cyan ; vérifier qu'il ne reste bloqué nulle part (log `passage bloque`) et que `Bras_Corps` n'est **pas** vu, `Tete_Corps` (en contrebas dans l'arène) non plus. Noter le résultat dans le journal.

## Gestes pour le développeur
Aucun geste non scriptable : pas de graphe Blueprint, pas de Concepteur de widget (`WBP_HudMission` garde son texte `TexteChrono`, rempli par le C++). Seule action : **fermer l'éditeur** pour la compilation `Build.bat`.

## Réalisation `editeur-contenu` (2026-12-11) — Prêt pour QA
Détail, gestes et correspondance MCP → clics : `doc/agents/editeur-contenu.md`, entrée T010.
- **Assets :** `Content/Nettoyeur/Police/MI_Policier_Bleu` (Color 0,05 ; 0,15 ; 0,6), `MI_Policier_BleuFonce` (0,02 ; 0,04 ; 0,15), `BP_Policier` (corps et tête bleus, casquette bleu nuit vers +X ; valeurs C++ inchangées).
- **Niveau :** `Chemin_Ronde1` (0 ; 0 ; 210), `Policier_1`, `Mur_Cachette`. Rien d'autre déplacé ; `DA_Mission_Maison` inchangé.
- **Écarts à P3 / P4, après contrôle par traces** (la procédure ci-dessus garde les valeurs d'origine ; les valeurs **retenues** sont celles-ci) :

| | Procédure | Retenu | Raison |
|---|---|---|---|
| `Policier_1` | (1400 ; 0 ; 92) | **(1000 ; 0 ; 92)**, rotation Z 180 | depuis 1400, `Tete_Corps` (arène, à découvert) est dans le cône (41° < 45°) : elle aurait été vue |
| Points | 6 ; arrêts 1, 3, 4, 5 | **7** ; arrêts **1, 3, 4, 5, 6** | segment (−280 ; 250) → (150 ; 220) traversait `BP_ObjetPull_Test` (cube de 1 m en (−20 ; 270), absent des repères) |
| Point 5 | (150 ; 220 ; 0) | **(−230 ; 30 ; 0)**, arrêt | contourne housse et cube par le bas ; l'arrêt porte la ronde à ≥ 30 s |
| Point 6 | — | **(100 ; 30 ; 0)**, arrêt | fin de ronde (tache 1, corps décapité) |
| `Mur_Cachette` | (−100 ; 360 ; 300), échelle (3 ; 0,2 ; 2) | **(−50 ; 360 ; 300)**, échelle **(4 ; 0,2 ; 2)** (x −250 → 150) | avec 3 m, le joueur caché vers x ≥ −50 était visible depuis l'arène au début de la ronde |

  Points 0 à 4 inchangés : (950 ; 0 ; −210), (430 ; −120 ; −10) arrêt, (330 ; −280 ; −10), (−150 ; −280 ; 0) arrêt, (−280 ; 250 ; −10) arrêt.
- **Contrôles faits :** sol sous tous les points et segments ; capsule glissée (profil Pawn) sans blocage ; simulation de la ronde dans l'éditeur (rayons comme le C++) → 82 rayons vers `Bras_Corps` dans le cône, **tous bloqués** ; cachette x −250 → −50, y 400 → 470 invisible depuis **tout** le chemin (sans même tenir compte du cône).
- **PIE (vitesse 1, joueur dans la cachette, Debug 1) :** 8 preuves / 45 ; vues `Corps_Decapite`, `BP_TacheSang_1`, `BP_TacheSang_2`, `Couteau_Test`, `Corps_Cloue` ; jamais `Bras_Corps`, `Tete_Corps`, empreinte UV ; arrêts 1, 3, 4, 5, 6 ; aucun `passage bloque` ; joueur jamais vu ; **ECHEC, `RondeTerminee`, Vues = 5, 66,7 %, Restantes = 3**. **Durée de la ronde : 33,7 s.** Log sans Warning ni Error du jeu.
- **À vérifier par la QA :** Q1 à Q15 ci-dessous (Q4 déjà obtenu une fois) ; en plus : aspect du policier en jeu (bleu, casquette qui montre le regard, tête qui balaie aux arrêts), HUD « La police inspecte… », et que la cachette tient avec un vrai déplacement à la souris (pas seulement `BugItGo`).
- **Note pour l'orchestrateur :** marge faible pour la tête au départ (48° contre 45°) : reculer le départ ou élargir le cône la rendrait visible (6 vues, 75,6 %).

## Procédure de test QA
Préparation : PIE dans `Lvl_FirstPerson` ; `Nettoyeur.ListePreuves` → **8 preuves, total 45,00** ; `Nettoyeur.Ronde.Debug 1`. Sauf mention, le joueur reste caché derrière `Mur_Cachette` pendant la ronde : zone **x −250 → −50, y 400 → 470** (vérifiée), le plus simple : console `BugItGo -150 440 300 0 -90 0`. `Nettoyeur.Ronde.Vitesse 3` permet d'accélérer (les arrêts durent alors 1 s).

| # | Procédure | Attendu |
|---|---|---|
| Q1 | `Nettoyeur.Ronde.Etat` avant la ronde | `phase = Nettoyage`, `Policier_1 | Etat = Cache | Point 1/7`, policier invisible, on traverse sa position sans le heurter |
| Q2 | Se cacher derrière le mur, `Nettoyeur.Mission.FinChrono` | log `Ronde de police : 1 policier(s) en route.` ; le policier apparaît en (1000 ; 0), monte la rampe ; HUD : **« La police inspecte… »** à la place du chrono ; aux points 1, 3, 4, 5, 6 : log `arret au point N (3.0 s)`, la tête tourne à gauche puis à droite |
| Q3 | Pendant la ronde, `Nettoyeur.Ronde.Etat` | état Marche / Arret, point courant, lignes `Vue : ...` |
| Q4 | Laisser finir | log `voit la preuve` pour **`BP_TacheSang_1` (2), `BP_TacheSang_2` (2), `Couteau_Test` (6), `Corps_Decapite` (10), `Corps_Cloue` (10)** ; **jamais** `Bras_Corps` (masqué), ni `BP_PreuveNettoyable` (UV), ni `Tete_Corps` (sous la plate-forme, hors vue) ; puis `Tous les policiers ont fini leur chemin.` ; résultat **ECHEC**, raison `RondeTerminee`, **Vues = 5**, score final **66,7 %** (100 × 30 / 45), **Restantes = 3**, Évacuées 0, Emportées 0 |
| Q5 | Rejouer : nettoyer `BP_TacheSang_1` et `BP_TacheSang_2`, ranger `Tete_Corps` dans la housse fermée laissée à sa place (ou `Nettoyeur.Housse ouvrir`, `Nettoyeur.TestRanger Tete_Corps`, `Nettoyeur.Housse fermer`), se cacher, FinChrono | taches non vues (Neutralisées) ; `voit la preuve Tete_Corps (...) , dans Housse` (la housse pleine est vue) ; Vues = 4 (Couteau, deux corps, Tête), score **66,7 %** (100 × (6 + 10 + 10 + 4) / 45), Restantes 2 (Bras, Empreinte), Traitées 2 |
| Q6 | Rester **à découvert** sur le chemin (ex. au centre du disque) | `voit le joueur` puis, ≥ 0,5 s après, `joueur vu depuis 0.6x s, arrestation` ; **ECHEC**, raison `Arrete`, tout de suite ; le policier s'immobilise |
| Q7 | Traverser le cône en courant (< 0,5 s visible) puis se cacher | `voit le joueur` puis `le joueur est sorti de sa vue`, **pas** d'arrestation |
| Q8 | Pendant la ronde, appuyer sur **S'échapper** (E sur le bouton) | log `le reste de la ronde est simule` ; raison `Echappe` ; Vues = tout ce qui restait visible (comme T007, sans ce que le joueur porte) ; le policier s'immobilise |
| Q9 | S'échapper **avant** la fin du chrono (sans rien porter) | policier jamais visible ; ronde simulée immédiate comme en T007 : Vues = 7 − ce qui a été traité, raison `Echappe` (rien touché : 38/45 = 84,4 %) |
| Q10 | Niveau sans policier : dans l'éditeur, sélectionner `Policier_1` → **Suppr** (sans enregistrer), PIE, `Nettoyeur.Ronde.Etat` puis FinChrono ; ensuite **Ctrl+Z** et ne pas enregistrer | `0 policier(s) dans le niveau (ronde simulee, T007)` ; `Ronde simulee : N preuve(s) vue(s)` et résultat immédiat, identiques à T007 (tout le visible vu, si rien n'a été touché : Vues = 7, 38/45 = 84,4 %, Restantes = 1, l'empreinte UV) |
| Q11 (révisé, D033 + R5) | Pendant le Nettoyage, poser sur le chemin une caisse (`BP_ObjetPull_Test` ou `BP_ObjetGrab_Test1`, ex. en (100 ; −290)), la housse (ex. (−215 ; −15)) et `Corps_Decapite` (ex. (−60 ; 30)) ; attendre qu'ils soient immobiles, **relever leurs positions et rotations** (`Nettoyeur.ListePreuves` / Détails en F8) ; FinChrono ; relever à nouveau à la fin de la ronde | le policier **passe à travers** : aucun log `passage bloque` ni `renonce au point` ; arrêts, preuves vues et durée (~34 s) comme Q4 ; `RondeTerminee`. **Positions et rotations identiques avant / après (écart < 1 cm, caisse non basculée)** : la police ne déplace rien. Il reste au sol (ne monte pas dessus). Le corps cloué sur le chemin est enjambé. Contre-test : le joueur debout sur le chemin bloque toujours le policier, et il bute sur lui (`passage bloque`, puis il réessaie) |
| Q16 (R2, R4) | Pendant la ronde, détruire `Policier_1` dans le monde du PIE ; puis, dans une autre ronde, se faire arrêter et lancer `Nettoyeur.Ronde.Etat` | log `detruit pendant la ronde : il ne compte plus` puis `Tous les policiers ont fini leur chemin.` et résultat `RondeTerminee` tout de suite ; après l'arrestation : `Joueur vu = non`, `Etat = Fini` |
| Q12 | Nettoyer une tache **après** que le policier l'a vue (pendant la ronde) | reste vue, intensité figée (`Ronde.Etat` : intensite 1.00) ; nettoyée **avant** son passage : jamais vue |
| Q13 | Housse fermée et pleine jetée dans la zone Dehors **pendant** la ronde | rien ne s'évacue (phase Ronde, T008) ; si le policier la voit, son contenu est vu |
| Q14 | `Nettoyeur.Ronde.Debug 0` | plus de cône ni de rayons |
| Q15 | Non-régression | nettoyage, outils, Grab / Pull / lancer, zone Dehors, corps, housse comme en T009 ; log sans Warning ni Error du jeu |
| Q17 (verdict) | Écran de résultat dans trois cas : (a) caché toute la ronde, fin du chemin (Q4) ; (b) arrêté (Q6) ; (c) réussite : `Nettoyeur.Mission.Duree 5` après avoir neutralisé assez de preuves (ex. `Nettoyeur.TestEtat` → Neutralisee sur les deux corps et le couteau : score ≤ 25 %), caché, fin du chemin | (a) titre ÉCHOUÉE, sous « La police a terminé sa ronde. » : « Échec : la police a trouvé trop de preuves (66,7 % > seuil 25,0 %). » puis « Toi, elle ne t'a pas vu. » ; ligne « Score des preuves vues par la police : 66,7 % (seuil : 25,0 %) » ; (b) « Tu as été arrêté par la police. » puis « Échec : la police t'a vu. » ; (c) titre RÉUSSIE, « Réussite : la police n'a pas trouvé assez de preuves (x % ≤ seuil 25,0 %). » ; aucune ligne coupée ni hors écran |
| Q18 (réticule) | PIE dans `Lvl_FirstPerson` (mission) puis dans un niveau sans `ConfigMission` ; viser des objets ; aller jusqu'à l'écran de résultat ; revenir au menu | petit carré blanc (≈ 5 px, contour sombre) au centre, visible pendant le Nettoyage **et** la Ronde, et dans le niveau sans mission ; la cible du prompt est bien celle sous le réticule ; **caché** sur l'écran de résultat et absent du menu principal ; le bouton « Retour au menu » reste cliquable ; log sans Warning |

Calcul du score : total 45 = 2 + 2 + 7 + 6 + 10 + 10 + 4 + 4 (inchangé depuis T009) ; score final = 100 × Σ(gravité × intensité au moment vu) / 45.

## Fil pédagogique
- **Ce que le joueur voit :** quand le chrono tombe à zéro, un policier bleu entre dans la maison et suit un chemin, s'arrête à certains endroits et tourne la tête. Le HUD affiche « La police inspecte… ». S'il voit une tache, le couteau ou le corps, la preuve est notée. S'il te voit, c'est fini : arrêté. Caché derrière le mur blanc, tu peux le laisser passer ; l'écran de fin explique ensuite clairement pourquoi on a gagné ou perdu. Un petit carré au centre de l'écran montre où l'on vise.
- **L'idée en mots simples :** le policier, c'est un enfant qui joue à cache-cache les yeux ouverts : il marche d'un point à l'autre (comme sur une piste de petit train), et il « regarde » en lançant des fils invisibles vers chaque objet. Si le fil touche l'objet sans rencontrer de mur, il l'a vu. Pour le joueur, il faut en plus qu'il le voie un petit moment de suite (un coup d'œil ne suffit pas).
- **Ce qu'on apprend :** un chemin de points modifiable dans l'éditeur (`MakeEditWidget`) ; une petite machine à états (marche / arrêt / fin) ; le test « est-ce dans mon cône ? » avec le produit scalaire ; les rayons (line traces) et le canal Visibility ; le Tick qu'on n'active que quand c'est utile ; une capsule `QueryOnly` qui détecte sans pousser ; prévenir la mission quand un acteur disparaît (`EndPlay`) ; dessiner un widget à la main (`NativePaint`) pour le réticule. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) `ACheminRonde` (liste de points, arrêts) ; 2) `APolicier` : marche, arrêts, regard ; 3) brancher `LancerRonde` / fin de chemin / arrestation dans la mission ; 4) `BP_Policier` bleu, chemin et policier dans le niveau, mur-cachette ; 5) verdict sur l'écran de résultat ; 6) réticule. Détail : journaux `gameplay-cpp.md`, `editeur-contenu.md`, entrée T010.
- **Pièges rencontrés :** le policier se bloquait sur une caisse → il traverse les objets qu'on peut déplacer (D033) ; puis il poussait les objets en passant → sa capsule ne fait plus que « détecter » (QueryOnly) ; l'écran de fin disait « vu par la police » alors que c'étaient les *preuves* qui avaient été vues, pas le joueur → une phrase de verdict explicite (D034). Leçon : un texte de jeu doit dire *qui* a été vu, sinon le joueur comprend l'inverse.
- **Pour aller plus loin :** ajoute un deuxième policier sur un autre chemin (sans écrire de code : un deuxième `ACheminRonde` et un deuxième `BP_Policier`) ; ou rends le cône plus étroit mais plus long et observe si la cachette marche encore.
