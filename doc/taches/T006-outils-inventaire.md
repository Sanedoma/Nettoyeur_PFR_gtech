# T006 — Outils en main et inventaire (ceinture)

**Statut :** En cours (gameplay-cpp)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T006-outils-inventaire`, depuis `tache/T005-types-preuve` (D011)
**Étape du GDD :** §6 (outils), §4.6 ; `doc/design/deroulement-mission.md` (« une action n'est proposée qu'avec le bon outil en main ») ; `doc/feuille-de-route.md` (T006)
**Dépend de :** T005 (validée)

## Décisions du développeur (2026-12-09)
- **Ceinture à emplacements** : une barre de **4 emplacements** en bas de l'écran.
  - **Touches 1 à 4** ou **molette** pour choisir l'outil en main.
  - Les autres outils sont rangés sur soi, invisibles.
  - Ramasser un outil le range dans un emplacement libre ; **G** lâche l'outil en main par terre.
- **Poids** : le poids total des outils portés ralentit légèrement la marche, jusqu'à −30 % environ, réglable.
- **Mains** : saisir un objet (Grab) ou tirer (Pull) **range automatiquement** l'outil en main. On le reprend avec sa touche après avoir lâché l'objet.

## Objectif
Les outils deviennent de vrais objets physiques qu'on ramasse, choisit, tient en main et lâche. **Nettoyer exige l'outil compatible avec la preuve**. Un outil utilisé sur du sang devient lui-même une **preuve** (outil souillé), créée par le joueur.

## Travail attendu

### `gameplay-cpp`
1. **`UToolDataAsset`** (`UPrimaryDataAsset`, dossier `Source/Nettoyeur/Outils/`) :
   - `NomAffiche` ;
   - `Icone` (`UTexture2D`, pour la ceinture) ;
   - `Poids` (kg, ClampMin 0) ;
   - `ProgressionParEssuyage` : efficacité du nettoyage, qui remplace pour cet outil la valeur fixe de la preuve ;
   - `bDevientSouille` et `TypePreuveSouillure` (`UEvidenceTypeDataAsset`).
2. **Compatibilité** : `UEvidenceTypeDataAsset` reçoit `OutilsCompatibles` (liste de `UToolDataAsset`). C'est le champ reporté par T005.
   - **Liste vide = aucun outil requis**, mains nues. Ça garde la compatibilité avec les preuves sans type.
   - Une preuve **sans type** se nettoie à mains nues, comme aujourd'hui.
3. **`AOutil`** (acteur) : mesh avec physique quand il est posé ; référence `DonneesOutil` ; ramassable.
   - Le ramassage passe par le système d'interaction existant : un nouveau profil ou type d'interaction « Ramasser », affiché par le prompt. Lis le système en entier avant de choisir et justifie le choix.
   - En main, l'outil est attaché devant la caméra (décalage réglable), sans collision ni physique.
   - Rangé, il est caché.
   - Lâché, il retrouve sa physique devant le joueur.
4. **`UInventaireComponent`** (sur le personnage) :
   - 4 emplacements (réglable) et un index de l'outil en main (aucun = −1) ;
   - `Ramasser(AOutil*)` (refusé si la ceinture est pleine, avec un message), `LacherOutilEnMain()`, `SelectionnerEmplacement(int)`, `SelectionSuivante/Precedente` (molette), `RangerOutilEnMain()` ;
   - `GetOutilEnMain()` et `GetPoidsTotal()` ;
   - événement `OnInventaireChange` pour la barre ;
   - **vitesse** : `MaxWalkSpeed = VitesseBase × (1 − ReductionMax × Min(PoidsTotal / PoidsDeReference, 1))`, avec des paramètres réglables.
5. **Nettoyage filtré par l'outil** : `UComposantNettoyage` / `APreuveNettoyable` ne proposent et n'exécutent l'essuyage que si l'outil en main est compatible.
   - Le prompt montre alors « E : Nettoyer (Éponge) ».
   - Avec un mauvais outil ou les mains vides, le prompt dit l'outil requis, par exemple « Il faut : Éponge ou Serpillière », et E ne fait rien.
   - L'essuyage utilise la `ProgressionParEssuyage` de l'outil.
6. **Outil souillé** : au premier essuyage d'une preuve de famille Sang avec un outil dont `bDevientSouille` est vrai, l'outil reçoit une preuve, ajoutée par `CreerPreuve` ou un composant prévu sur `AOutil` ; justifie le choix.
   - Valeurs : type `TypePreuveSouillure`, origine Joueur, et une intensité qui augmente avec chaque essuyage de sang, jusqu'à 1.
   - Rincer l'outil est **hors périmètre** (T012).
7. **Molette** : elle règle la **puissance** quand le lancer est armé et **change d'outil** sinon. Une seule fonction C++ fait l'aiguillage. La fonction actuelle `AjusterPuissanceLancer` reste disponible.
8. **Mains et objets** :
   - `Grab()` et `Pull()` rangent l'outil en main (`RangerOutilEnMain`) quand la saisie réussit ;
   - on ne peut pas ramasser un outil en portant un objet.
9. **Widget** : une classe C++ `UWidgetCeinture` (`UUserWidget`, `BindWidget` facultatifs) qui écoute `OnInventaireChange` et affiche 4 cases : icône ou nom, case active surlignée, poids total.
10. **Commandes console** (hors Shipping) :
    - `Nettoyeur.Inventaire` : liste, outil en main, poids, vitesse ;
    - `Nettoyeur.TestDonnerOutil <chemin du BP outil>` : fait apparaître l'outil et le ramasse.
11. **Doc** :
    - journal ;
    - notions nouvelles ;
    - **procédure éditeur pas à pas** pour `editeur-contenu` : assets, inputs et **graphe nœud par nœud** si des entrées passent par `BP_FirstPersonCharacter`. Toujours brancher la sortie **Started** (2e broche), jamais Triggered, pour les appuis.

### `editeur-contenu`
1. Dans `Content/Nettoyeur/Outils/`, créer :
   - `DA_Outil_Eponge` (0,3 kg, souillable) ;
   - `DA_Outil_Serpillere` (2 kg, souillable) ;
   - `DA_Outil_Chiffon` (0,2 kg, non souillable) ;
   - leurs Blueprints `BP_Outil_*`, avec des meshes simples (formes de base du moteur, tant que la piste art n'a rien livré).
   - Créer aussi `DA_TypePreuve_OutilSouille` (famille à choisir avec gameplay-cpp, gravité 3, Directe).
2. Compatibilités :

   | Type de preuve | Outils compatibles |
   |---|---|
   | Sang | Éponge, Serpillière |
   | TracePas | Serpillière, Éponge |
   | Empreinte | Chiffon |

3. Inputs (`IMC_Default`) : **F** = ramasser l'outil visé, **G** = lâcher l'outil en main, **1 à 4** = emplacements. La molette passe par l'aiguillage décrit au point 7 de `gameplay-cpp`.
4. `WBP_Ceinture` (enfant de `UWidgetCeinture`) ajouté à l'écran.
5. Poser un exemplaire de chaque outil près du point de départ dans `Lvl_FirstPerson`.

## Fichiers / assets autorisés
- `Source/Nettoyeur/Outils/*` (nouveau), `Evidence/EvidenceTypeDataAsset.h`, `ComposantNettoyage.*`, `PreuveNettoyable.*`, `InteractionComponent.*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`.
- `Content/Nettoyeur/Outils/*`, `Content/Nettoyeur/Preuves/Types/*`, `IMC_Default` et les nouvelles IA, `BP_FirstPersonCharacter`, `WBP_Ceinture`, `Lvl_FirstPerson`.
- Doc : fiche, journaux, `doc/notions.md`.

## Hors périmètre
- Le van comme réserve d'outils (T015) et la boutique (T017).
- Les gants et les empreintes sans gants (T011).
- Rincer un outil souillé (T012).
- La lampe UV (T013).
- Les animations de bras (piste art).

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] Ramasser (F) range l'outil dans un emplacement libre. Les touches 1 à 4 et la molette (hors lancer armé) changent l'outil en main, et l'outil choisi est visible devant la caméra. G le lâche par terre avec sa physique. Ceinture pleine → message, l'outil reste au sol.
- [ ] La barre de 4 cases affiche les outils et surligne la case active.
- [ ] La vitesse de marche baisse avec le poids porté (valeurs lues par `Nettoyeur.Inventaire`) et revient à la normale après avoir tout lâché.
- [ ] Mains vides ou mauvais outil → le prompt indique l'outil requis et E ne nettoie pas. Outil compatible → nettoyage avec la progression de l'outil. Le score suit.
- [ ] Éponge utilisée sur du sang → l'éponge devient une preuve (origine Joueur) que `Nettoyeur.ListePreuves joueur` liste, et le score en tient compte. Le chiffon ne se souille pas.
- [ ] Saisir une caisse range l'outil en main. Lancer (D019), Pull et la molette en lancer armé sont inchangés.
- [ ] Le log ne contient aucun Warning ni Error du jeu.
- [ ] Journaux et notions conformes à `doc/CONVENTION.md`.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou acteurs en PIE.
- PIE : lancer avec `editor_request_begin_play`, arrêter avec `editor_request_end_play`.
- Entrées injectées sur des images consécutives.
