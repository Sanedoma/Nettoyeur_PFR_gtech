# État réel du projet — NETTOYEUR

> Tenu par l'orchestrateur. Seul ce fichier fait foi sur ce qui est **réellement** implémenté.
> Dernière mise à jour : 2026-12-28 — T016 validée (contenants).

## Position dans le plan du GDD

Entre les **étapes 2 et 3** (§11 : interaction générique + manipulation physique), avec une partie de l'**étape 6** (nettoyage) déjà réalisée en avance.

## Ce qui existe

| Élément | Fichiers | État |
|---|---|---|
| Lancer visé (arc, molette) | `InteractionComponent`, `Carry/TrajectoireLancerComponent` ; contrôles D019 (clic droit maintenu = porter, clic gauche = armer, relâcher = lancer) | ✅ Validé (T002b, 2026-12-09) |
| Types de preuve en données | `Evidence/EvidenceTypeDataAsset.h`, `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_*` (Sang, Empreinte, TracePas) ; visibilité, origine, découverte, emplacement, `CreerPreuve` ; commandes `Nettoyeur.ListePreuves`, `TestCreerPreuve`, `TestDecouvrir`, `TestEmplacement` | ✅ Validé (T005, 2026-12-09) |
| Outils et ceinture | `Source/Nettoyeur/Outils/` (`UToolDataAsset`, `AOutil`, `UInventaireComponent`, `UWidgetCeinture`), `Content/Nettoyeur/Outils/` (éponge, serpillière, chiffon, `WBP_Ceinture`) ; F ramasser, G lâcher, 1–4 / molette ; poids → vitesse ; nettoyage filtré par l'outil (`OutilsCompatibles`) ; outil souillé = preuve + teinte ; commandes `Nettoyeur.Inventaire`, `TestDonnerOutil` | ✅ Validé (T006, 2026-12-09) |
| Preuves + registre + score de détection | `Source/Nettoyeur/Evidence/` (`UEvidenceComponent`, `UEvidenceSubsystem`), commandes console `Nettoyeur.Score`, `Nettoyeur.AfficherScore`, `Nettoyeur.Test*` | ✅ Validé (T003, T004) ; les taches (`APreuveNettoyable`) portent une preuve, essuyer baisse l'intensité, l'apparence suit ; preuve détruite gardée au total (D014) |
| Projet UE 5.7.4, module C++ `Nettoyeur` | `Nettoyeur.uproject`, `Source/Nettoyeur/Nettoyeur.Build.cs` | ✅ Compile (Build.bat, 0 erreur / 0 warning — QA 2026-11-12) |
| Nettoyage progressif (4 essuyages → la preuve disparaît) | `ComposantNettoyage.h/.cpp`, `PreuveNettoyable.h/.cpp`, `BP_PreuveNettoyable` (profil [Wipe], 0.25 par essuyage) | ✅ Validé en jeu (2026-11-16) ; décidé par le profil (`CanFocusPerform(Wipe)`), utilise la visée de `UInteractionComponent` (plus de trace propre) |
| Prompt d'interaction (une ligne par interaction autorisée) | `WidgetInteraction.h/.cpp` (parent C++ de `WBP_Interaction`, écoute `OnFocusChanged` / `OnHoldChanged`), textes dans les Class Defaults (*Interaction \| Prompt*) ; `WBP_Interaction` créé au BeginPlay de `BP_FirstPersonCharacter` | ✅ Validé en jeu (2026-11-16) : « E : Nettoyer » + barre sur la preuve, « R (maintenir) : Tirer » sur l'objet Pull, masqué pendant qu'on tient un objet |
| Corps et housse | `Source/Nettoyeur/Corps/` (`ACorps`, `APartieCorps`, `UEtatCorpsDataAsset`, `UComposantSaignement`, `AHousse`), `Mission/ComposantDepot.*` (dépôt partagé zone / housse), interaction `Decrocher` + pied-de-biche ; `Content/Nettoyeur/Corps/` (4 états, corps, parties, housse) ; commandes `Nettoyeur.Corps`, `Nettoyeur.Housse`, `TestRanger`, `TestDecrocher` (D029, D030). Total du niveau de test : 45 | ✅ Validé (T009, 2026-12-10) |
| Évacuer dehors | `Mission/ZoneDehors.*` (`AZoneDehors`, commande `Nettoyeur.TestEvacuer`), `bEvacuableSeul` dans le type de preuve ; preuve évacuée = HorsZone, contribution 0, gravité gardée au total, acteur caché ; refus « il faut la housse » ; bilan Évacuées / Emportées (D027, D028). Niveau de test : `ZoneDehors_Test` + couteau et partie de corps de test | ✅ Validé (T008, 2026-12-10) |
| Mission, menus et résultat | `Source/Nettoyeur/Mission/` (`UMissionDataAsset`, `UMissionSubsystem`, `AConfigMission`, `ABoutonEchapper`, `ATableauObjectifs`, widgets HUD / tableau / résultat / menu, `AControleurMenu`), `Content/Nettoyeur/Mission/` (`DA_Mission_Maison` 8 min / 25 %), `L_MenuPrincipal` = Game Default Map ; phases Nettoyage → Ronde (**simulée** jusqu'à T010) → Résultat ; score final = preuves vues par la police (D025, D026) ; commandes `Nettoyeur.Mission.*` | ✅ Validé (T007, 2026-12-10) ; le faux « Mission terminée » est retiré |
| Pull (R maintenu → l'objet glisse au sol, relâcher R → lâché) | `InteractionComponent.h/.cpp`, `BP_ObjetPull_Test` (profil [Pull]) | ✅ Validé en jeu (2026-11-12) |
| Grab (clic droit maintenu, D019) | `InteractionComponent.h/.cpp` | 🟡 Codé mais **non testable** : aucun objet n'a le profil [Grab] ; relâcher le clic gauche ne lâche pas l'objet (le nœud `ReleaseGrab` n'est pas branché) |
| Profil d'interactions par objet | `InteractionProfileComponent.h/.cpp`, `InteractionTypes.h` | ✅ Utilisé par Grab, Pull, le nettoyage et le prompt |
| Personnage C++ | `PersonnageNettoyeur.h/.cpp` ; `BP_FirstPersonCharacter` en hérite. Composants : `InteractionComponent` (seule visée : sweep sphère, portée `TraceDistance` 300, debug `bAfficherDebug`) + `PhysicsHandle` (C++), `ComposantNettoyage` (ajouté **en Blueprint**) | ✅ |
| Inputs | `IMC_Default` : ZQSD + flèches, Espace, E → `IA_Essuyer`, R → `IA_Pull`, clic droit → `IA_Grab`, clic gauche → `IA_Lancer` (D019), manette ; `IMC_MouseLook`. Les deux IMC sont ajoutés par `BP_FirstPersonPlayerController` | ✅ |
| Game Mode / maps | `BP_FirstPersonGameMode` ; Startup et Game Default = `Lvl_FirstPerson` | ✅ |
| `L_Maison01` | Niveau de test « première maison » (1 preuve, pas d'objet Pull/Grab), référencé par rien | 🟡 Inutilisé pour l'instant |
| `BP_ObjetGrab_Test1` | Profil [Pull] (pas Grab), racine Geometry Collection vide, placé dans aucun niveau | ❌ Mal configuré |
| Plugin EngineWire (pilotage de l'éditeur par MCP) | `Nettoyeur.uproject` (voir `decisions.md` D006) | ✅ Actif |

Détail complet : `doc/agents/editeur-contenu.md` (T000 partie A) et `doc/agents/gameplay-cpp.md` (T000 partie B).

## Ce qui n'existe pas encore
Lancer visé, accroupissement, preuves branchées sur le nettoyage, contenant, mission, inspection, écran de résultat.

## Dette technique connue (numérotation de `gameplay-cpp.md` §2.9)
| # | Problème | Traité dans |
|---|---|---|
| 1 | Deux systèmes de visée : `UComposantNettoyage` refait son Line Trace (Tick **et** `TenterNettoyage`, portée 300 en dur, caméra via `FindComponentByClass`) + `DrawDebugLine` permanent | T001 ✅ |
| 2 | Le nettoyage contourne le profil (`Cast<APreuveNettoyable>` au lieu de `CanPerform(Wipe)`) | T001 ✅ |
| 3 | État et apparence mélangés dans la preuve | T003 / T004 |
| 4 | `APersonnageNettoyeur::TenterNettoyage()` vide, `BlueprintCallable` — **confirmé non appelé** par les Blueprints (T000) | T001 ✅ |
| 5 | Prompt fragile : `FindFunction` + `ProcessEvent` à chaque frame (risque mémoire si la signature change) | T001 ✅ (plus de `ProcessEvent` : le prompt est un widget à parent C++) |
| 6 | ~~Encodage de `InteractionTypes.h`~~ | ✅ Corrigé en T000 |
| 7 | `GetAimDirection()` inutilisé ; calcul du point de vue réécrit 4 fois | T001 ✅ |
| 8 | Pull/Grab saisissent le composant **racine**, pas le composant touché | T002 |
| 9 | Recherche du sol en Pull : `LineTraceMulti` s'arrête au premier bloquant → l'objet est lâché au-dessus d'un autre objet physique | T002 |
| 10 | Hauteur lissée deux fois en Pull (`VInterpTo` puis `FInterpTo`) | T002 |
| 11 | Hauteur de pose calculée sur la boîte englobante monde (objet tourné : flotte ou frotte) | T002 |
| 12 | Le Physics Handle n'est fourni à `UInteractionComponent` que par le constructeur du personnage | T002 |
| 13 | `UComposantNettoyage` recalcule `Personnage`/`CameraJoueur` à chaque frame, exige un `ACharacter` | T001 ✅ |
| 14 | ~~La progression diffusée est celle de la preuve essuyée → « mission terminée » à la 1ʳᵉ preuve~~ | T007 ✅ (bloc retiré, fin de mission par `UMissionSubsystem`) |
| 15 | Restes de template (includes, Tick/Setup vides, Clamp sur propriété non éditable, catégorie `Interaction|Pull` partagée, `WidgetInteraction` modifiable deux fois) | T001 🟡 partiel (reste : Clamp de `PreuveNettoyable.h`, includes du `.h` du personnage) |
| 16 | `UE_LOG(LogTemp, Warning)` à chaque essuyage ; `GetWorld()` non testé | T001 ✅ |
| B1 | Graphe de `BP_FirstPersonCharacter` : bloc mort Line Trace + Print String, variable widget `NewVar`, Print String de debug dans `MettreAJourProgression` | T001 ✅ (fait par le développeur) |
| B2 | Grab : aucun objet [Grab], `BP_ObjetGrab_Test1` mal configuré, relâcher le clic gauche ne lâche pas | T002 |

## Remarques du développeur à reprendre (2026-12-11, après T010)
Notées à la validation de T010, **pas encore planifiées** (à reprendre après le Sprint 1 ou dans une tâche dédiée) :
1. *(Repris dans T011, D037)* **Housse intangible comme les outils** : le joueur ne doit pas la bousculer / la pousser en marchant.
2. **Housse ouverte déplacée maladroitement** : du sang coule, ou certains éléments rangés en ressortent.
3. *(Repris dans T011, D037)* **Porter la housse avec Grab, pas Pull** ; son poids augmente selon l'envergure des corps qu'elle contient.
4. **La police ne compte que les preuves touchées par ses rayons**, pas les preuves encore dans la scène. État actuel à clarifier : le numérateur du score final ne contient déjà que les preuves vues (D025), mais le dénominateur est le total de **toutes** les preuves du niveau (45), et l'écran de résultat liste aussi les preuves restantes ; à revoir (formule et/ou présentation) avant de trancher par une décision.

## Points en attente du développeur
- Nouvelles remarques QA T001 pour T003/T004 : la barre n'est jamais remise à 0 (deuxième preuve) ; un acteur [Wipe] qui n'est pas une `APreuveNettoyable` affiche le prompt sans effet ; la progression 1.0 peut être diffusée deux fois.
- ~~`Nettoyeur.uproject`~~ : commité séparément le 2026-11-12, voir `decisions.md` D006.
- ~~`PointLight_Orange` dans `Lvl_FirstPerson`~~ : gardé et suivi par Git ; baissé de 8 000 à 60 cd en T014.
- ~~`BP_FirstPersonCharacter_Backup`~~ : supprimé le 2026-12-08 (aucun référenceur, décision du développeur).

## Branches (D011)
**Tout est mergé dans `master` le 2026-12-14** (commit `85894df`, poussé) : `organisation/retirer-blend1`, puis T002, J001, T003, T004, T002b, T005, T006, T007, T008, T009, T010, T011, T012, chacune par un commit de merge (`--no-ff`). Les branches de tâche restent pour l'historique. La clôture du sprint (doc) se fait sur `organisation/cloture-sprint-01`.

## Tâche en cours
**T016b** — Liste des preuves trouvées sur l'écran de résultat, demandée par le développeur ; puis **T017** — Se cacher. Piste art : **A002** (charte visuelle), à faire avec le développeur.

**T016 (2026-12-28)**, ce qui existe en plus :
- **`UComposantContenant`** (`Source/Nettoyeur/Contenants/`) : même composant pour la housse, le sac poubelle et l'armoire. Commande `Nettoyeur.Contenant`.
- **Sac poubelle** (`BP_SacPoubelle`) : 15 kg, 4 objets, 88 cm au plus. Fermé, il cache son contenu ; jeté dehors fermé, il l'évacue.
- **Armoire** (`BP_Armoire`) : fixe, deux portes, 40 kg, 8 objets.
- **Touches** : E ouvre ou ferme, F reprend le dernier objet, G range l'outil en main dans le contenant visé.
- **Restes dehors** : une preuve visible dans une zone Dehors est vue d'office au début de la ronde.
- **`L_Maison`** : `Sac_1`, `Sac_2`, `Armoire_Chambre`. Sans rien faire : toujours 47 points.

**T015 (2026-12-28)**, ce qui existe en plus :
- **Traces de pas** (`UComposantTracesJoueur`, `BP_Preuve_TracePas`) : 6 pas de plus en plus pâles après avoir marché dans le sang.
- **Empreintes du joueur** : porter ou tirer un objet sans gants y laisse une preuve UV de 7 points, dessinée sur chaque face assez grande.
- **Gants** (`BP_Gants`, touche F) : plus d'empreinte une fois mis.
- **Écran de résultat** : une ligne détaille les traces du joueur.
- **`L_Maison`** contient la lampe UV, les gants, le seau et `Empreinte_TableCuisine`. Sans rien faire : **47 points**. `Lvl_FirstPerson` utilise sa propre fiche, `DA_Mission_Test`.
- Un clic droit très bref ne projette plus l'objet.

**T014 (2026-12-23)**, ce qui existe en plus :
- **Lampe UV** (`AOutilLampeUV`, `BP_Outil_LampeUV`) : clic gauche, trouve les preuves « UV seulement » à 400 cm et 20° au plus. Commande `Nettoyeur.LampeUV`.
- **Empreintes** (`BP_Preuve_Empreinte`, `M_Empreinte`) : invisibles et non visables avant d'être découvertes.
- **Police** : voit les preuves UV à ses arrêts, à 500 cm au plus. Lampe blanche en marche, violette à l'arrêt.
- **Seau** : se porte, se lance et se redresse en main (*Redresser En Main*, réglage par objet).
- **Interface** : nouveau réticule, chronomètre en haut, contour noir sur les textes.

**A001 (2026-12-23)** : `SM_Seau` et `BP_Seau` existent (le seau est placé dans `Lvl_FirstPerson`), et `doc/art/pipeline.md` est en version 1 pour les meshes statiques sans texture.

**T013 (2026-12-22)**, ce qui existe en plus :
- Score de la police en **points de suspicion** (D043), seuil de 13 dans `DA_Mission_Maison`.
- Housse ouverte, non vide et portée : elle laisse des taches, et une secousse en fait sortir un élément, toujours dans la maison. Cette règle demande une `ZoneDehors` derrière chaque ouverture extérieure.
- Objets repris puis reposés sans quitter une zone Dehors : réexaminés. Corps tiré : il entre dans la housse ouverte sans la pousser. Corps cloué : pas de prompt « Tirer ».

Limites connues :
- une empreinte UV à moins de 5 cm sous un sol peut être trouvée (à corriger au début de T018) ;
- défauts mineurs D2, D5 et D6 de T015 (empreinte vue à travers un petit objet, main et saut du couteau) : T018 ;
- images par seconde basses par moments dans `L_Maison` ; mémoire vidéo saturée sur des captures avec Blender ouvert : à mesurer en T019 ;
- marcher vite sur la lampe peut la faire passer sous le sol (T019) ;
- à 15 images/s ou moins, la housse portée peut s'enfoncer dans un mur, et l'a traversé 2 fois sur 10 à 9 images/s ;

## Sprint en cours
**Sprint 2 — Plus de façons de dissimuler** (`doc/sprints/sprint-02-dissimuler.md`, D042) : T013 → T020 + piste art A001–A003. Sprint 1 terminé (release `sprint-01`).

## Feuille de route
Voir `doc/feuille-de-route.md` (D015) : code complet de la boucle (T004 à T020), vision validée dans `doc/design/deroulement-mission.md`.

## Backlog
| Tâche | Titre | Statut |
|---|---|---|
| T000 | Vérifier la config éditeur + documenter l'existant | ✅ Terminé (2026-11-12) |
| T001 | Unifier la visée, nettoyage par profil, prompt par interaction | ✅ Terminé, mergé (2026-11-16) |
| T002 | Lancer un objet | ✅ Validé (2026-12-08), mergé (2026-12-14) |
| T002b | Lancer visé (trajectoire, molette), contrôles D019 | ✅ Validé (2026-12-09), mergé (2026-12-14) |
| J001 | Jalon tache de sang animée | ✅ Validé (confirmé le 2026-12-14) |
| T003 | Preuves + registre + score | ✅ Validé (2026-12-08), mergé (2026-12-14) |
| T004 | Nettoyage → preuves | ✅ Validé (2026-12-08), mergé (2026-12-14) |
| T005 | Types de preuve en données | ✅ Validé (2026-12-09), mergé (2026-12-14) |
| T006 | Outils en main et inventaire (ceinture) | ✅ Validé (2026-12-09), mergé (2026-12-14) |
| T007 | Mission MVP et menus | ✅ Validé (2026-12-10), mergé (2026-12-14) |
| T008 | Évacuer dehors | ✅ Validé (2026-12-10), mergé (2026-12-14) |
| T009 | Corps et housse | ✅ Validé (2026-12-10), mergé (2026-12-14) |
| T010 | Ronde de police | ✅ Validé (2026-12-11), mergé (2026-12-14) |
| T011 | La maison (greybox) + D035–D040 | ✅ Validé (2026-12-14), mergé (2026-12-14) |
| T012 | Exécutable du sprint | ✅ Validé (2026-12-14), mergé (2026-12-14) |
| T013 | Ajustements du Sprint 1 | ✅ Validée et mergée |
| T014 | Lampe UV et découverte | ✅ Validée et mergée |
| T015 | Traces du joueur | ✅ Validée et mergée |
| T016 | Contenants | ✅ Validée et mergée |
| T017–T020 | Sprint 2 (voir `doc/sprints/sprint-02-dissimuler.md`) | À faire |
| B07–B20 | Backlog produit (`doc/feuille-de-route.md`) | Plus tard |
| A001 | Pipeline Blender → Unreal (seau) | ✅ Validée et mergée |
| A002–A003 | Piste art | À faire |
