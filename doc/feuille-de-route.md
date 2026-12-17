# Feuille de route — code complet de la boucle de jeu

> Tenue par l'orchestrateur. Remplace la feuille de route « Version A » (D012) depuis le 2026-12-08 (D015). Vision de référence : `doc/design/deroulement-mission.md` et `doc/design/catalogue-preuves.md`.
>
> **But :** toute la logique, l'architecture et les possibilités de la boucle existent en C++ (+ Blueprints de configuration), testables avec des formes grises. Ensuite seulement : art, VFX, son, design de niveaux, optimisation.
>
> **Règle :** une tâche code à la fois ; la fiche détaillée (`doc/taches/T0XX-*.md`) est écrite **au moment où la tâche démarre**, d'après l'état réel du code. Chaque tâche finit par QA + validation du développeur.

> **2026-12-09 — passage aux sprints (D023).** Ce fichier devient le **backlog produit** : tout ce que le jeu fera un jour. L'ordre de travail est donné par les sprints (`doc/sprints/`). Le **Sprint 1** (MVP « maison », D024) prend les numéros **T006 à T012** : voir `doc/sprints/sprint-01-mvp-maison.md`. Pour éviter les doublons de numéros, les anciennes entrées T007 à T020 ci-dessous sont renommées **B07 à B20** (B = backlog). Elles recevront un vrai numéro de tâche quand un sprint les prendra. Ce que le Sprint 1 en couvre déjà en version simplifiée est indiqué entre crochets.

> **2026-12-17 — Sprint 2 (D042).** Il prend, en version maison : B09 (contenants armoire et sacs, T016), B10 (cassables, T018), B11 (traces du joueur, T015), B12 (recouvrir tapis et tableau, T018), B13 (lampe UV, T014), B14 (s'accroupir et se cacher dans l'armoire, T017). Voir `doc/sprints/sprint-02-dissimuler.md`.

## Principes d'architecture qui tiennent toute la feuille de route
1. **Preuve = étiquette** (`UEvidenceComponent`) posée sur n'importe quel acteur ; des **composants de règle** font varier son intensité / état ; le **registre** (`UEvidenceSubsystem`) calcule le score. Personne d'autre ne calcule de score.
2. **Interaction = visée unique + profil** (`UInteractionComponent`, `UInteractionProfileComponent`) ; une action n'est proposée que si la cible l'accepte **et** si l'outil tenu la permet.
3. **Contenant générique** : armoire, sac poubelle, fosse, **van** sont le même composant ; « où est la preuve » (maison, van, enterrée, hors zone) est une donnée de la preuve.
4. **Mission = machine à états** dans un `UMissionSubsystem` (ou GameState) piloté par un `UMissionDataAsset` : phases, chrono, zones, seuil, objectifs. Le type « mission express » est une autre configuration des mêmes phases.
5. **Perception unique** pour les inspecteurs et la police : « qu'est-ce qui est visible depuis ce point de vue » — utilisée pour les preuves **et** pour le joueur.
6. **Données dans des Data Assets** (types de preuve, outils, missions), réglables sans code.

## Tâches
| # | Tâche | Contenu | Dépend de |
|---|---|---|---|
| T004 | Nettoyage → preuves | `APreuveNettoyable` porte une preuve ; essuyer baisse l'intensité ; apparence suit ; D014 (preuve détruite reste au total) ; corrections QA T001 | T003 ✅ |
| T002 (suite) | Lancer visé | Mode lancer (clic droit), trajectoire transparente, puissance à la molette, lancer au relâchement du clic gauche | — |
| T005 | Types de preuve en données | `UEvidenceTypeDataAsset` (nom, gravité, visibilité Directe/UV, outils compatibles), `bCreeParJoueur`, `bDecouverte`, emplacement (maison / van / enterrée / hors zone), `UEvidenceSubsystem::CreerPreuve()` | T004 |
| T006 | Outils en main et inventaire | Outils = objets physiques (`AOutil` + `UToolDataAsset`) ; prendre, sélectionner (barre d'inventaire, molette / 1-2-3), lâcher ; poids → vitesse ; **actions filtrées par l'outil tenu** ; nettoyage exige l'outil compatible ; outil souillé = preuve | T005 |
| B07 | Cadre de mission [S1 : T007, version MVP sans QG ni trajet] | `UMissionDataAsset`, `UMissionSubsystem` : phases (QG → trajet → sur place → inspection → retour → résultat), chrono, volume « scène de crime », zone d'évacuation, résultat (`FResultatMission`), **recommencer** ; retrait du faux « Mission terminée » | T005 |
| B08 | Tableau du van et découverte [S1 : tableau des objectifs en T007 ; découverte par la police en T010] | Découverte des preuves (vue à portée / lampe UV / interaction « examiner ») ; widget du tableau : briefing, objectifs, chrono, preuves découvertes (sans score ni traces du joueur) | B07 |
| B09 | Contenants et corps [S1 : housse unique en T009 ; évacuer dehors en T008] | Composant contenant générique (armoire, sac poubelle portable, van, **fosse pour enterrer**) ; fermeture refusée si ça dépasse ; corps proxy traînable et chargeable ; règles de score selon l'emplacement | B07 |
| B10 | Familles physiques | Objet déplacé (position de référence), objet **cassable** (lancer → débris = preuves), **ouvrable** (portes, fenêtres) | T005 |
| B11 | Traces créées par le joueur [S1 : sang qui coule du corps sans housse en T009] | Pas dans le sang (semelles contaminées), traînée du corps, empreintes sans gants, éponge / serpillière souillée, bruit (événement pour la perception) | T006, B09 |
| B12 | Recouvrir et remplacer | Masquage par recouvrement (tapis, tableau, plante, peinture) ; textiles (détacher, retirer, déteindre) ; vitres (nettoyer, changer) ; déodorant (odeur) | T006 |
| B13 | Lampe UV / détection | Outil lampe UV : révèle les preuves visibles « UV seulement », marque la découverte ; aucun effet sur le score | T006, B08 |
| B14 | Inspection et cachette [S1 : ronde de police en T010, sans cachette] | Fin du chrono : inspecteurs (IA simple : parcours + cône de vision + lumière) qui notent les preuves vues ; changement d'objectifs si le joueur est dans la zone ; accroupissement ; se cacher (armoire) ; détection du joueur = échec ; s'échapper sans être vu | B07, B09 |
| B15 | Van conduisible et trajet | Van Chaos Vehicle conduit par le joueur, monter / descendre, zone d'évacuation, preuves transportées dans le van | B09 |
| B16 | Police et méfiance | Jauge de méfiance ; contrôle au retour (contenu du van) ; renforts / bouclage ; tentative d'arrestation ; échec si arrêté | B14, B15 |
| B17 | QG, boutique et rapport | Menu principal = QG ; argent ; boutique d'outils (achetés → présents dans le van) ; rapport de mission au QG ; sauvegarde de la progression | B07, T006 |
| B18 | Systèmes de la maison | Disjoncteur (courant → lumière → perception) ; caméras de surveillance et piratage par clé depuis le van | B14 |
| B19 | Options non létales | Pièges (sol glissant), gaz somnifère, distractions ; effet sur inspecteurs / police | B14 |
| B20 | Mission de démonstration [S1 : maison greybox T011 + exécutable T012] | Une mission complète jouable de bout en bout avec toutes les possibilités (greybox) ; équilibrage des gravités et du seuil | toutes |
| (plus tard) | Missions express | Nouveau `UMissionDataAsset` sur le même cadre : police sur place, arme du crime | B16, B20 |

## Piste art (en parallèle, sans bloquer le code)
A001 (pipeline seau), A002 (charte), A003 (blockout appartement), puis van, outils, proxy du corps — lancées quand le développeur le décide.
