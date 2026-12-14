# Sprint 1 — MVP « la maison »

**Statut :** En cours (démarré le 2026-12-09)
**Décisions :** D023 (organisation en sprints), D024 (règles du MVP)

## Objectif
**Jouer une mission complète à l'intérieur d'une maison, du menu principal à l'écran de résultat, dans un exécutable Windows.**

## Le jeu à la fin du sprint (règles du MVP, D024)
1. **Menu principal** : Jouer / Quitter.
2. **Une seule scène : l'intérieur de la maison.** Pas de van, pas de trajet, pas de QG, pas de boutique.
3. **Zone de départ (spawn)**. On y trouve :
   - **tous les outils** : éponge, serpillière, chiffon, pied-de-biche, **une seule housse mortuaire** ;
   - un **tableau des objectifs** ;
   - un **bouton « S'échapper »**, qui termine la mission et renvoie au menu principal après l'écran de résultat.
4. **Chrono de nettoyage.** Le joueur nettoie, déplace, porte et lance librement.
5. **Évacuer dehors.** Une preuve qu'on peut porter, lancer ou traîner, jetée **dehors par une fenêtre ou une porte**, disparaît et compte comme **traitée**.
6. **Le corps** : son état varie (poignardé, décapité, démembré, cloué / crucifié…) et des **parties peuvent être éparpillées** dans la maison.
   - **Sans housse**, porter ou traîner le corps **laisse couler du sang** : de nouvelles preuves créées par le joueur.
   - Le corps et ses parties ne sortent **que dans la housse**.
   - **Il n'y a qu'une housse** : une fois sortie, les restes oubliés ne peuvent plus sortir et restent des preuves.
   - Un corps **cloué** ne peut pas être mis en housse avant d'avoir été **décloué** (outil requis).
7. **Fin du chrono → ronde de police.** Des policiers entrent et suivent un **chemin prédéfini** entre les pièces. Ils **regardent à travers chaque pièce** avec des rayons :
   - une preuve **visible** touchée par un rayon est **vue**. Les preuves « UV seulement » échappent à la ronde ;
   - **si un rayon touche le joueur, la mission est perdue** (arrestation).
8. **Fin de partie :**
   - **automatique quand la ronde est finie** ;
   - ou plus tôt avec le bouton **S'échapper**. Dans ce cas, la ronde est jouée sans le joueur : toutes les preuves visibles restantes comptent comme vues.
   - **Écran de résultat** : preuves vues par la police, preuves restantes, traces créées par le joueur, note, succès ou échec. Puis retour au menu principal.

**Hors sprint** (dans le backlog produit) : van conduisible, QG, boutique, argent, piratage, caméras, disjoncteur, lampe UV, cachettes, options offensives, police au retour, missions express, contenants hors housse, objets cassables, recouvrir ou remplacer, VFX, son, art final.

## Définition de « terminé » du sprint
- [ ] Toutes les tâches du backlog sont **✅ validées** par le développeur et mergées dans `master` dans l'ordre D011.
- [ ] Un **exécutable Windows** (`Nettoyeur.exe`, configuration Development ou Shipping) se lance sur le menu principal. On peut y jouer une mission jusqu'au résultat (succès **et** échec) puis revenir au menu, sans crash.
- [ ] Le `00_etat-projet.md`, la feuille de route et les fiches sont à jour. Chaque fiche a son **Fil pédagogique**.
- [ ] Tag Git `sprint-01` sur le commit de l'exécutable. Rétrospective écrite.

## Backlog du sprint
Ordre de réalisation : une tâche code à la fois. Les tâches art peuvent avancer en parallèle (§4 de `CLAUDE.md`).

| # | Tâche | Contenu | Agents | Dépend de | Statut |
|---|---|---|---|---|---|
| T006 | Outils et ceinture | Outils ramassables, ceinture de 4 emplacements, poids → vitesse, nettoyage filtré par l'outil, outil souillé = preuve (+ teinte). Les outils sont posés **au spawn** | gameplay-cpp, editeur-contenu | T005 ✅ | ✅ Validé (2026-12-09) |
| T007 | Mission MVP et menus | `UMissionDataAsset` + `UMissionSubsystem` (phases : Nettoyage avec chrono → Ronde → Résultat) ; menu principal (niveau + widget) ; tableau des objectifs ; bouton S'échapper ; écran de résultat (succès / échec) ; retour au menu ; retrait du faux « Mission terminée » Blueprint | gameplay-cpp, editeur-contenu | T006 | ✅ Validé (2026-12-10) |
| T008 | Évacuer dehors | Volume « Dehors » derrière les portes et fenêtres : une preuve portable qui y entre devient **traitée** (emplacement HorsZone, ne compte plus) puis disparaît. Règle par type : le corps et ses parties sont refusés hors housse. Comptage pour le résultat | gameplay-cpp, editeur-contenu | T007 | ✅ Validé (2026-12-10) |
| T009 | Corps et housse | Corps proxy lourd (traîné avec R) ; états du corps en données (poignardé, décapité, démembré, cloué…) ; parties éparpillées saisissables (= preuves) ; sang qui coule sans housse (`CreerPreuve`, origine Joueur) ; housse unique : y mettre le corps et les parties, la fermer, la traîner dehors ; décrocher un corps cloué avec le pied-de-biche | gameplay-cpp, editeur-contenu | T008 | ✅ Validé (2026-12-10) |
| T010 | Ronde de police | Policiers (pion simple) qui suivent un chemin de points entre les pièces ; regard par rayons (cône) ; preuve visible vue = **vue par la police** (compte dans le résultat) ; joueur vu = échec ; démarrage à la fin du chrono ; fin de ronde = fin de mission ; ronde simulée si le joueur s'échappe | gameplay-cpp, editeur-contenu | T007, T009 | ✅ Validé (2026-12-11) |
| T011 | La maison (greybox) | Niveau `L_Maison` : intérieur de quelques pièces en formes grises, portes et fenêtres avec volumes Dehors, zone de spawn (outils, tableau, bouton), chemin de ronde, preuves de crime placées (taches, empreintes, arme, objets déplacés, corps et parties) ; réglage du chrono | editeur-contenu (+ A003 si livrée) | T010 | ✅ Validé (2026-12-14) |
| T012 | Exécutable du sprint | Réglages de packaging (carte par défaut = menu, cartes à inclure), build Windows, test de bout en bout, tag `sprint-01` | editeur-contenu, qa | T011 | ✅ Validé (2026-12-14) |
| — | Fil pédagogique des tâches déjà validées | Rédiger la section « Fil pédagogique » de T000–T005, T002b, J001 (rattrapage, pour le cours) | orchestrateur | — | À faire (fin de sprint) |
| A003 | Kit et blockout de la maison (art, facultatif) | Kit modulaire murs / portes / fenêtres pour remplacer la greybox de T011 | blender-modelisation | A001 | À faire (facultatif) |

## Suivi
| Date | Événement |
|---|---|
| 2026-12-14 | T012 validée : exécutables Development et Shipping (`Builds/Sprint01/`, ignorés par Git), QA validée du premier coup, test à la souris par le développeur. Ajout de la release GitHub de fin de sprint (D041). |
| 2026-12-14 | T011 validée (`L_Maison` 20 × 14 m ; 2 renvois QA ; ajouts du développeur D036–D040 : rotation à la molette, housse portée et intangible, champ de vision visible, fuite en 3e personne, maison agrandie). T012 démarrée. |
| 2026-12-11 | T010 validée (3 re-vérifications QA : D033 traverser les objets, R2, R4, R5 capsule QueryOnly ; D034 verdict et réticule à la demande du développeur). 4 remarques notées pour plus tard (housse, score de la police). T011 démarrée (nouveau niveau `L_Maison` ; `L_Maison01` et `Lvl_FirstPerson` inchangés). |
| 2026-12-10 | T009 validée (QA : R1 « housse fermée sur place » corrigé par Live Coding). T010 démarrée. |
| 2026-12-10 | T008 validée (QA du premier coup, lancers réels). T009 démarrée. |
| 2026-12-10 | T007 validée (QA du premier coup ; règle D026 « on emporte ce qu'on porte »). T008 démarrée. |
| 2026-12-09 | T006 validée (après 3 re-vérifications QA). T007 démarrée. |
| 2026-12-09 | Sprint ouvert : passage au MVP « maison » (D023, D024). T002b et T005 validées. T006 compilée (`c1cb991`) ; reste à créer les assets, QA, validation. |

## Journal du sprint
### 2026-12-14
- T012 : cartes incluses (menu, maison), Shipping par défaut, `Builds/` ignoré ; Development 1,05 Go, Shipping 723 Mo, 0 erreur / 0 avertissement ; QA automatisée sur la Development (mêmes scores que l'éditeur) ; disque presque plein (≈ 2 Go libres) signalé. Le développeur demande une **release GitHub à chaque fin de sprint** (D041). **Validée.** Fil pédagogique rempli.

### 2026-12-11 → 2026-12-14
- T011 : nouvelle maison `L_Maison` (sans code au départ). QA n° 1 : objet tiré posé sur le toit (D035), couteau impossible à ramasser. QA n° 1 bis : housse bloquée aux portes → l'objet tiré suit le joueur, puis molette pour tourner (D036, à la demande du développeur). Pendant ses tests, le développeur a demandé : housse portée et intangible, poids selon le contenu (D037) ; champ de vision visible (D038) ; fuite vue en 3e personne avec la vraie ronde (D039, fin de la ronde simulée quand il y a des policiers) ; maison agrandie (D040). QA n° 2 : code OK, doc des touches et scénario de réussite corrigés. Deux interruptions par la limite d'usage (reprises sans perte). **Validée.** Fil pédagogique rempli.

### 2026-12-11
- T010 : chemin de ronde, policier (marche, arrêts, regard par rayons, arrestation après un court temps de vue), ronde simulée gardée si le joueur s'est échappé. Le policier bloqué par une caisse → il traverse les objets mobiles (D033, choix du développeur) ; il les poussait → capsule QueryOnly. Le développeur a trouvé l'écran de fin trompeur (« vu par la police ») → ligne de verdict explicite ; réticule ajouté à sa demande (D034). **Validée.** Fil pédagogique rempli.
- Remarques du développeur pour plus tard (housse intangible, sang / éléments qui ressortent d'une housse ouverte, housse portée avec Grab et poids selon le contenu, police qui ne compte que les preuves touchées) : voir `doc/00_etat-projet.md`.

### 2026-12-10 (soir)
- T009 : corps proxy (4 états), parties, saignement, housse unique, pied-de-biche ; mécanisme de dépôt extrait et partagé avec la zone Dehors. Interrompue deux fois par la limite d'usage (reprise sans perte). Housse vide refusée (décision orchestrateur). QA validée ; R1 corrigé et revérifié. **Validée.** Fil pédagogique rempli.
- T010 démarrée (ronde de police : D031).

### 2026-12-10 (suite)
- T008 : zone Dehors, refus du corps hors housse, bilan Évacuées / Emportées. Compilée du premier coup (éditeur fermé d'avance par le développeur). QA validée du premier coup avec de vrais lancers ; 3 remarques de doc corrigées. **Validée.** Fil pédagogique rempli.
- T009 démarrée (règles du corps et de la housse : D029).

### 2026-12-10
- T007 : code (mission, chrono, ronde simulée, résultat, menu) compilé du premier coup ; assets par editeur-contenu ; Concepteurs des 4 widgets et retrait du faux « Mission terminée » par le développeur (G2 réécrit plus clairement à sa demande : ancres, couleurs, positions). QA validée du premier coup. **Validée.** Fil pédagogique rempli.
- Question de règle tranchée (D026) : le joueur qui s'échappe emporte ce qu'il porte.
- T008 démarrée.

### 2026-12-09 (suite)
- T006 : 3 renvois QA (molette comptée deux fois — bloc Blueprint resté branché ; outil qui traverse le sol ; lâcher vers le bas dans la capsule ; outils projetés par le joueur), tous corrigés ; teinte de souillure ajoutée à la demande du développeur. **Validée.** Fil pédagogique rempli.
- T007 démarrée.

### 2026-12-09
- Le développeur réduit le premier rendu à l'intérieur de la maison et demande une organisation en sprints, chacun finissant par un exécutable jouable.
- Règles du MVP fixées (D024) d'après ses réponses :
  - police après le chrono ;
  - joueur repéré = échec ;
  - fin automatique à la fin de la ronde ;
  - housse obligatoire et unique pour le corps et ses parties ;
  - corps cloué : impossible à mettre en housse avant d'être décloué.
- La feuille de route T007–T020 devient le backlog produit. Les tâches du sprint sont renumérotées T007–T012 ; les anciennes T007–T020 sont renommées dans la feuille de route.

## Leçon du sprint
*(À écrire à la fin du sprint.)*

## Rétrospective
*(À écrire à la fin du sprint.)*
