# Feuille de route — code complet de la boucle de jeu

> Tenue par l'orchestrateur. Remplace la feuille de route « Version A » (D012) depuis le 2026-12-08 (D015). Vision de référence : `doc/design/deroulement-mission.md` et `doc/design/catalogue-preuves.md`.
>
> **But :** toute la logique, l'architecture et les possibilités de la boucle existent en C++ (+ Blueprints de configuration), testables avec des formes grises. Ensuite seulement : art, VFX, son, design de niveaux, optimisation.
>
> **Règle :** une tâche code à la fois ; la fiche détaillée (`doc/taches/T0XX-*.md`) est écrite **au moment où la tâche démarre**, d'après l'état réel du code. Chaque tâche finit par QA + validation du développeur.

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
| T007 | Cadre de mission | `UMissionDataAsset`, `UMissionSubsystem` : phases (QG → trajet → sur place → inspection → retour → résultat), chrono, volume « scène de crime », zone d'évacuation, résultat (`FResultatMission`), **recommencer** ; retrait du faux « Mission terminée » | T005 |
| T008 | Tableau du van et découverte | Découverte des preuves (vue à portée / lampe UV / interaction « examiner ») ; widget du tableau : briefing, objectifs, chrono, preuves découvertes (sans score ni traces du joueur) | T007 |
| T009 | Contenants et corps | Composant contenant générique (armoire, sac poubelle portable, van, **fosse pour enterrer**) ; fermeture refusée si ça dépasse ; corps proxy traînable et chargeable ; règles de score selon l'emplacement | T007 |
| T010 | Familles physiques | Objet déplacé (position de référence), objet **cassable** (lancer → débris = preuves), **ouvrable** (portes, fenêtres) | T005 |
| T011 | Traces créées par le joueur | Pas dans le sang (semelles contaminées), traînée du corps, empreintes sans gants, éponge / serpillière souillée, bruit (événement pour la perception) | T006, T009 |
| T012 | Recouvrir et remplacer | Masquage par recouvrement (tapis, tableau, plante, peinture) ; textiles (détacher, retirer, déteindre) ; vitres (nettoyer, changer) ; déodorant (odeur) | T006 |
| T013 | Lampe UV / détection | Outil lampe UV : révèle les preuves visibles « UV seulement », marque la découverte ; aucun effet sur le score | T006, T008 |
| T014 | Inspection et cachette | Fin du chrono : inspecteurs (IA simple : parcours + cône de vision + lumière) qui notent les preuves vues ; changement d'objectifs si le joueur est dans la zone ; accroupissement ; se cacher (armoire) ; détection du joueur = échec ; s'échapper sans être vu | T007, T009 |
| T015 | Van conduisible et trajet | Van Chaos Vehicle conduit par le joueur, monter / descendre, zone d'évacuation, preuves transportées dans le van | T009 |
| T016 | Police et méfiance | Jauge de méfiance ; contrôle au retour (contenu du van) ; renforts / bouclage ; tentative d'arrestation ; échec si arrêté | T014, T015 |
| T017 | QG, boutique et rapport | Menu principal = QG ; argent ; boutique d'outils (achetés → présents dans le van) ; rapport de mission au QG ; sauvegarde de la progression | T007, T006 |
| T018 | Systèmes de la maison | Disjoncteur (courant → lumière → perception) ; caméras de surveillance et piratage par clé depuis le van | T014 |
| T019 | Options non létales | Pièges (sol glissant), gaz somnifère, distractions ; effet sur inspecteurs / police | T014 |
| T020 | Mission de démonstration | Une mission complète jouable de bout en bout avec toutes les possibilités (greybox) ; équilibrage des gravités et du seuil | toutes |
| (plus tard) | Missions express | Nouveau `UMissionDataAsset` sur le même cadre : police sur place, arme du crime | T016, T020 |

## Piste art (en parallèle, sans bloquer le code)
A001 (pipeline seau), A002 (charte), A003 (blockout appartement), puis van, outils, proxy du corps — lancées quand le développeur le décide.
