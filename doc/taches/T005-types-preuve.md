# T005 — Types de preuve en données

**Statut :** ✅ Validé par le développeur (2026-12-09), étapes 1 à 9 de la procédure de validation (logs conformes : 100 → 81,8 → 63,6 → 0 %, total 14 avec la trace créée, découverte unique, filtres, DA Sang à 4 → total 15). Merge dans l'ordre D011.
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T005-types-preuve`, depuis `tache/T002b-lancer-vise` (D011)
**Étape du GDD :** §5.2 (état / apparence), §5.5 (visibilité), §5.6 (réactions en chaîne), §9.4 (traces du joueur dans le résultat) ; `doc/design/catalogue-preuves.md` §3 ; `doc/feuille-de-route.md` (T005)
**Dépend de :** T004 (validée)

## Objectif
Décrire chaque **famille de preuve** par une donnée réglable dans l'éditeur (Data Asset) au lieu de valeurs tapées acteur par acteur, et donner à la preuve les informations dont les tâches suivantes auront besoin :
- **visibilité** (lampe UV en T013, inspection en T014) ;
- **origine** : crime ou joueur (résultat en T007, traces du joueur en T011) ;
- **découverte** (tableau du van en T008) ;
- **emplacement** (contenants, fosse et van en T009 et T015) ;
- une **fonction unique pour créer une preuve en jeu** (débris, traces de pas et traînées en T010 et T011).

Le score ne change pas dans cette tâche. Les règles qui utiliseront ces informations arrivent dans leurs tâches respectives.

## Travail attendu

### `gameplay-cpp`
1. **`UEvidenceTypeDataAsset`** (`UPrimaryDataAsset`, dans `Source/Nettoyeur/Evidence/`) :
   - `Famille` (`EEvidenceType`, qu'on garde) ;
   - `NomAffiche` (FText) ;
   - `GraviteParDefaut` (ClampMin 0) ;
   - `Visibilite` (nouvel enum `EEvidenceVisibilite` : `Directe`, `UVSeulement`, `Invisible`) ;
   - `ClasseAApparaitre` (`TSubclassOf<AActor>`, utilisée par `CreerPreuve`) ;
   - une courte description pour le tableau du van.
   - Les **outils compatibles** viennent en T006, quand la classe outil existera. On ne met pas de champ vide en attendant.
2. **`UEvidenceComponent`** :
   - référence `TypePreuve` vers le Data Asset. Quand elle est renseignée, la famille, le nom, la gravité et la visibilité viennent du type ;
   - possibilité de surcharger la gravité par acteur (par exemple un booléen `bSurchargerGravite` et une valeur) ;
   - sans type, le composant garde ses valeurs propres comme aujourd'hui, ce qui assure la compatibilité avec T003 et T004 ;
   - nouveaux champs : `Visibilite`, `bCreeParJoueur`, `bDecouverte`, `Emplacement` (enum `EEvidenceEmplacement` : `Scene`, `Contenant`, `Van`, `Enterree`, `HorsZone`) ;
   - `MarquerDecouverte()` (sans effet si déjà découverte) et `DefinirEmplacement()`, qui diffusent l'événement existant `OnEvidenceChanged` (ou un nouveau si c'est plus clair : à justifier).
3. **`UEvidenceSubsystem`** :
   - `CreerPreuve(Type, Transform, AActor* Support = nullptr, bool bCreeParJoueur = true)` fait apparaître la `ClasseAApparaitre` du type. Elle ajoute un `UEvidenceComponent` si la classe n'en a pas, applique le type, attache à `Support` si fourni, enregistre et renvoie le composant. Elle doit échouer proprement (log et nullptr) si le type est absent ou n'a pas de classe ;
   - requêtes pour les tâches suivantes : preuves découvertes, preuves créées par le joueur, et les preuves d'un emplacement donné ;
   - événement `OnPreuveDecouverte` si nécessaire pour le tableau du van ;
   - l'affichage de debug à l'écran montre en plus l'origine, la découverte et la visibilité.
4. **Commandes console** (hors Shipping) :
   - `Nettoyeur.ListePreuves` : toutes les preuves avec tous leurs champs ;
   - `Nettoyeur.TestCreerPreuve <chemin du DA>` : fait apparaître la preuve devant le joueur ;
   - `Nettoyeur.TestDecouvrir <index|all>`.
5. **`APreuveNettoyable`** garde son fonctionnement actuel. Si c'est pertinent, son composant peut pointer vers un type par défaut réglé dans le Blueprint, pas en C++.
6. **Doc** : journal, notions nouvelles (Data Asset / `UPrimaryDataAsset`, `SpawnActor` différé ou non, `AddComponent` à l'exécution…) et procédure éditeur pour `editeur-contenu`.

### `editeur-contenu`
1. Créer `Content/Nettoyeur/Preuves/Types/` avec au moins les types suivants :

   | Data Asset | Famille | Gravité | Visibilité |
   |---|---|---|---|
   | `DA_TypePreuve_Sang` | Sang | 2 | Directe |
   | `DA_TypePreuve_Empreinte` | Empreinte | 7 | UVSeulement |
   | `DA_TypePreuve_TracePas` | Empreinte | 3 | Directe |

   `DA_TypePreuve_TracePas` utilise `BP_PreuveNettoyable` comme classe à faire apparaître, en attendant les decals de T011.
2. `BP_PreuveNettoyable` → `DA_TypePreuve_Sang`. Le cube « Empreinte (test) » du niveau → `DA_TypePreuve_Empreinte`, sans surcharge.
3. Vérifier que `BP_TacheSang` hérite bien du type Sang.

## Fichiers / assets autorisés
- `Source/Nettoyeur/Evidence/*`, `PreuveNettoyable.h/.cpp` (si besoin), `WidgetInteraction.*` (seulement si un nom affiché doit venir du type).
- `Content/Nettoyeur/Preuves/Types/*`, `BP_PreuveNettoyable`, `BP_TacheSang`, `Lvl_FirstPerson`.
- Doc : fiche, journaux, `doc/notions.md`.

## Hors périmètre
- Outils compatibles (T006).
- Règles de score selon la visibilité ou l'emplacement (T009, T014).
- Écran de résultat et retrait du « Mission terminée » Blueprint (T007).
- Découverte en jeu par la vue ou la lampe UV (T008, T013).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement.
- [x] Au lancement, le score vaut toujours 100 %. Le nettoyage d'une tache et d'un cube donne exactement les mêmes scores qu'en T004 (100 → 94,4 → … → 0 %).
- [x] La gravité, le nom et la visibilité d'une preuve viennent de son Data Asset. Changer `GraviteParDefaut` dans le DA change le score au lancement suivant, sans toucher aux acteurs.
- [x] La surcharge de gravité par acteur marche, et une preuve sans type garde ses valeurs propres.
- [x] `Nettoyeur.TestCreerPreuve` fait apparaître une preuve enregistrée (`bCreeParJoueur` = vrai) qui fait baisser le score (le total augmente) et qu'on peut nettoyer. Un type sans classe donne un log clair, sans crash.
- [x] `Nettoyeur.TestDecouvrir` passe `bDecouverte` à vrai, une seule diffusion par preuve, et `Nettoyeur.ListePreuves` le montre.
- [x] Les requêtes « découvertes », « créées par le joueur » et « par emplacement » renvoient les bonnes listes (vérifiées par la console ou par MCP).
- [x] Grab, Pull, Lancer (D019) et Essuyer sont inchangés. Le log ne contient aucun Warning ni Error du jeu.
- [x] Journaux et notions conformes à `doc/CONVENTION.md`.

**QA (2026-12-09)** : tous les critères vérifiés par MCP (niveau réel : 2 taches + cube, total 11 ; scores 100 → 95,5 → … → 81,8 → … → 63,6 → … → 0 %, identiques au calcul T004). Détail et preuves : `doc/agents/qa.md`, entrée QA T005.

## Consignes QA (rappel)
Pas de fonction Python branchée sur des delegates de jeu, pas de `set_editor_property` sur des composants ou acteurs en PIE (crash de l'éditeur en T004). Pendant le PIE, on utilise les commandes console et les appels de fonctions.

---

## Réalisé par `gameplay-cpp` (2026-12-09)
Détail dans `doc/agents/gameplay-cpp.md`, entrée T005.
- `Evidence/EvidenceTypeDataAsset.h` (créé) : `UEvidenceTypeDataAsset` — `Famille`, `NomAffiche`, `Description`, `GraviteParDefaut`, `Visibilite`, `ClasseAApparaitre`.
- `Evidence/EvidenceTypes.h` : enums `EEvidenceVisibilite` et `EEvidenceEmplacement`.
- `Evidence/EvidenceComponent.*` : `TypePreuve`, `bSurchargerGravite`, `Visibilite`, `bCreeParJoueur`, `bDecouverte`, `Emplacement` ; `DefinirTypePreuve`, `MarquerDecouverte`, `DefinirEmplacement`. Le type est recopié au **BeginPlay, avant l'enregistrement** (fait foi) et dans l'éditeur quand on change `TypePreuve` / `bSurchargerGravite` (affichage seulement). Sans type : valeurs propres, comme en T004.
- `Evidence/EvidenceSubsystem.*` : `CreerPreuve`, `GetPreuvesDecouvertes`, `GetPreuvesCreeesParJoueur`, `GetPreuvesParEmplacement`, événement `OnPreuveDecouverte` (une diffusion par preuve) ; debug enrichi (visibilité, origine, découverte) ; commandes `Nettoyeur.ListePreuves [filtre]`, `Nettoyeur.TestCreerPreuve <chemin>`, `Nettoyeur.TestDecouvrir <numero|nom|all>`, et `Nettoyeur.TestEmplacement <numero|nom> <Emplacement>` (ajoutée pour tester la requête par emplacement).
- `PreuveNettoyable.*`, `WidgetInteraction.*`, `Nettoyeur.Build.cs` : **non modifiés**.
- **Compilation à faire, éditeur fermé** (nouvelle classe, `UPROPERTY`, `UFUNCTION`, `UENUM` : Live Coding ne suffit pas).

## Procédure éditeur pour `editeur-contenu`
À faire **après** la compilation (éditeur relancé). Les noms des champs sont ceux que l'éditeur affiche (il ajoute des espaces et retire le `b` des booléens : `bSurchargerGravite` → « Surcharger Gravite »).

### A. Créer les trois types de preuve
1. **Content Browser** → dossier `Content/Nettoyeur/Preuves`. Clic droit dans le vide → **Nouveau dossier (New Folder)** → nomme-le `Types`, double-clique pour l'ouvrir.
2. Clic droit dans le vide → **Divers (Miscellaneous)** → **Data Asset**. Dans la fenêtre **Choisir une classe pour l'instance de Data Asset (Pick Class For Data Asset Instance)**, cherche `EvidenceTypeDataAsset`, sélectionne-la → **Sélectionner (Select)**. Nomme l'asset `DA_TypePreuve_Sang`.
3. Double-clique sur `DA_TypePreuve_Sang`. Dans **Détails (Details)**, catégorie **Type de preuve** :
   - **Famille** = Sang ;
   - **Nom Affiche** = `Tache de sang` ;
   - **Description** = `Sang au sol ou sur une surface. Se nettoie.` ;
   - **Gravite Par Defaut** = **2** ;
   - **Visibilite** = Directe ;
   - sous-catégorie **Creation en jeu** → **Classe A Apparaitre** = `BP_TacheSang`.
   **Enregistrer (Save)** (Ctrl+S).
4. Recommence les étapes 2–3 pour `DA_TypePreuve_Empreinte` :
   - Famille = Empreinte ; Nom Affiche = `Empreinte digitale` ; Description = `Empreinte laissée sur un objet. Visible à la lampe UV.` ; Gravite Par Defaut = **7** ; Visibilite = **UV seulement** ;
   - **Classe A Apparaitre : laisser vide** (aucun acteur « empreinte » n'existe encore ; ce type sert aussi au test « type sans classe »).
5. Puis `DA_TypePreuve_TracePas` :
   - Famille = Empreinte ; Nom Affiche = `Trace de pas` ; Description = `Trace de pas laissée par le nettoyeur.` ; Gravite Par Defaut = **3** ; Visibilite = Directe ;
   - Classe A Apparaitre = `BP_PreuveNettoyable` (en attendant les decals de T011).
6. **Fichier → Tout enregistrer (Save All)**.

### B. `BP_PreuveNettoyable` → type Sang
1. Ouvre `Content/Nettoyeur/Preuves/BP_PreuveNettoyable` (double-clic).
2. Panneau **Composants (Components)** → sélectionne **ComposantPreuve** (hérité).
3. **Détails** → catégorie **Preuve** → **Type Preuve** = `DA_TypePreuve_Sang`. Les champs **Type**, **Nom Affiche** et **Visibilite** deviennent gris et affichent les valeurs du DA (Sang, « Tache de sang », Directe) ; **Gravite** devient gris aussi et affiche 2. **Surcharger Gravite** reste décoché.
4. **Compiler (Compile)** puis **Enregistrer (Save)**.

### C. Vérifier `BP_TacheSang`
1. Ouvre `BP_TacheSang`. Panneau **Composants** → **ComposantPreuve** → **Détails** → **Preuve**.
2. **Type Preuve** doit afficher `DA_TypePreuve_Sang` **sans** flèche jaune « Réinitialiser à la valeur par défaut » à côté (valeur héritée de `BP_PreuveNettoyable`, voir [valeur héritée ou surchargée](../agents/editeur-contenu.md#notion-valeur-surchargee)). S'il y a une flèche (valeur surchargée dans l'enfant), clique-la pour revenir à la valeur héritée.
3. Si un champ **Gravite** ou **Type** porte une flèche jaune (ancienne surcharge), elle est sans effet maintenant (le type les remplace au lancement) ; on peut la réinitialiser pour la propreté. **Compiler**, **Enregistrer**.

### D. Le cube « Empreinte (test) » du niveau → type Empreinte
1. Ouvre `Lvl_FirstPerson`. Dans l'**Organiseur (Outliner)**, sélectionne le cube de test (instance de `BP_PreuveNettoyable`, réglée en T004 : Type Empreinte, Gravite 7, Nom « Empreinte (test) »).
2. **Détails** → composant **ComposantPreuve** → **Preuve** → **Type Preuve** = `DA_TypePreuve_Empreinte`. **Surcharger Gravite** : **décoché** (pas de surcharge). Les champs grisés affichent Empreinte, « Empreinte digitale », 7, UV seulement.
3. Les anciennes surcharges d'instance (Type, Gravite, Nom Affiche) peuvent être réinitialisées (flèche jaune) : elles sont remplacées par le type au lancement de toute façon.
4. **Ctrl+S** pour enregistrer le niveau.
5. Note : la preuve s'appellera désormais « Empreinte digitale » dans le debug et les commandes (nom du DA).

### E. Contrôle rapide
Lancer **Play** (PIE), ouvrir la console (`²` ou `` ` ``) et taper `Nettoyeur.ListePreuves` : chaque tache doit montrer `TypePreuve=DA_TypePreuve_Sang Famille=Sang Gravite=2.00`, le cube `TypePreuve=DA_TypePreuve_Empreinte Famille=Empreinte Gravite=7.00 Visibilite=UVSeulement`, toutes `Origine=Crime Decouverte=non Emplacement=Scene`.

## Procédure de test pour `qa`
Rappel des consignes : pas de Python branché sur des delegates, pas de `set_editor_property` en PIE ; utiliser les commandes console. Toutes les commandes écrivent dans l'Output Log, filtre **LogPreuves**. `Nettoyeur.AfficherScore 1` affiche la même chose en haut de l'écran.

Valeurs attendues ci-dessous pour un niveau avec **une tache de sang (2) et le cube empreinte (7)** comme en T004 ; s'il y a d'autres preuves dans le niveau, adapter le total (ou passer les autres `Invalide` par `Nettoyeur.TestEtat`).

1. **Compilation** : `Build.bat` éditeur fermé → 0 erreur, 0 avertissement.
2. **Lancement** : Play → `Nettoyeur.ListePreuves` → score 100 %, total 9 ; sang `Gravite=2.00 TypePreuve=DA_TypePreuve_Sang`, cube `Gravite=7.00 TypePreuve=DA_TypePreuve_Empreinte Visibilite=UVSeulement` ; toutes `Origine=Crime Decouverte=non Emplacement=Scene`.
3. **Mêmes scores qu'en T004** : essuyer la tache 4 fois (E) → 94,4 → 88,9 → 83,3 → 77,8 % ; puis le cube 4 fois → 58,3 → 38,9 → 19,4 → 0 %. Grab, Pull, lancer (D019) et Essuyer inchangés.
4. **Le DA fait foi** : arrêter Play, ouvrir `DA_TypePreuve_Sang`, `Gravite Par Defaut` = 4, enregistrer, relancer Play → `Nettoyeur.ListePreuves` : la tache a `Gravite=4.00`, total 11, sans avoir touché aux acteurs. Remettre 2 et enregistrer.
5. **Surcharge** : sur le cube du niveau, cocher **Surcharger Gravite** et mettre **Gravite** = 5 (éditeur, hors PIE) → Play → cube `Gravite=5.00 (surchargee)`, total 7. Décocher → Gravite revient à 7 dans les Détails. Ne pas enregistrer le niveau (ou annuler).
6. **Sans type** : sur une instance de tache, vider **Type Preuve** (hors PIE) et régler Gravite = 1,5 → Play → `TypePreuve=aucun Gravite=1.50` (valeurs propres). Annuler ensuite.
7. **Créer une preuve** : en PIE, `Nettoyeur.TestCreerPreuve /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas` → log `Preuve creee : … (type DA_TypePreuve_TracePas, origine Joueur)`, un cube apparaît ~1,5 m devant le joueur, posé au sol ; la liste montre une preuve de plus `Famille=Empreinte Gravite=3.00 Origine=Joueur`, total 9 → **12**. Score : au lancement (tout intact) 100 % → 100 % ; si les deux preuves d'origine sont déjà nettoyées (0 %), il passe à 100 × 3 / 12 = **25 %**. L'essuyer 4 fois → retour au score précédent, preuve `Neutralisee`.
   - Variante : la même commande avec le texte de **Copier la référence** du DA doit marcher aussi.
8. **Type sans classe** : `Nettoyeur.TestCreerPreuve /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_Empreinte` → `Warning` « CreerPreuve : le type DA_TypePreuve_Empreinte n'a pas de ClasseAApparaitre, rien n'est cree. », rien n'apparaît, pas de crash. Chemin faux (`…/DA_Inexistant`) → « Type de preuve introuvable ».
9. **Découverte** : `Nettoyeur.TestDecouvrir 0` → log `Preuve decouverte : …` **une fois**, « 1 nouvelle(s) », la preuve 0 a `Decouverte=oui`. Retaper `Nettoyeur.TestDecouvrir 0` → « 0 nouvelle(s) », **pas** de nouveau `Preuve decouverte`. `Nettoyeur.TestDecouvrir all` → une ligne `Preuve decouverte` par preuve **pas encore** découverte. Le score ne change pas.
10. **Requêtes** :
    - `Nettoyeur.ListePreuves decouvertes` → exactement les preuves découvertes à l'étape 9 ;
    - `Nettoyeur.ListePreuves joueur` → seulement la preuve créée à l'étape 7 ;
    - `Nettoyeur.TestEmplacement 1 Contenant` puis `Nettoyeur.ListePreuves Contenant` → seulement la preuve 1 ; `Nettoyeur.ListePreuves Scene` → toutes les autres. Le score ne change pas.
    - (Par MCP, possible aussi : appeler les fonctions `get_preuves_decouvertes`, `get_preuves_creees_par_joueur`, `get_preuves_par_emplacement` sur le subsystem, sans brancher de delegate.)
11. **Affichage à l'écran** : `Nettoyeur.AfficherScore 1` → chaque ligne finit par `Visibilite=… Origine=… Decouverte=…` et se met à jour après `TestDecouvrir`.
12. **Log** : aucun Warning ni Error du jeu pendant les étapes 2, 3, 7, 9, 10 (les Warnings des étapes 8 sont voulus).
13. **Éditeur** : dans les Détails de `ComposantPreuve`, avec un Type Preuve, `Type`, `Nom Affiche`, `Visibilite` sont grisés et `Gravite` aussi tant que Surcharger Gravite est décoché ; sans Type Preuve, tout est modifiable et Surcharger Gravite est grisé.

---

## Réalisé par `editeur-contenu` (2026-12-09)
Détail dans `doc/agents/editeur-contenu.md`, entrée T005 (procédure A à E suivie telle quelle).
- [x] `Content/Nettoyeur/Preuves/Types/` créé avec `DA_TypePreuve_Sang` (Sang, 2, Directe, classe `BP_TacheSang`), `DA_TypePreuve_Empreinte` (Empreinte, 7, UV seulement, **classe vide**), `DA_TypePreuve_TracePas` (Empreinte, 3, Directe, classe `BP_PreuveNettoyable`). Noms : « Tache de sang », « Empreinte digitale », « Trace de pas » ; descriptions courtes en français.
- [x] `BP_PreuveNettoyable` → `ComposantPreuve` → Type Preuve = `DA_TypePreuve_Sang` (compilé, enregistré).
- [x] `BP_TacheSang` hérite du type Sang, sans surcharge (aucune référence au DA dans son fichier).
- [x] Cube de test du niveau → `DA_TypePreuve_Empreinte`, Surcharger Gravite décoché ; taches contrôlées (aucune surcharge). Niveau enregistré.
- [x] Contrôle PIE : `Nettoyeur.ListePreuves` / `Nettoyeur.Score` → **100 %**, total 11, taches `TypePreuve=DA_TypePreuve_Sang Gravite=2.00`, cube `TypePreuve=DA_TypePreuve_Empreinte Gravite=7.00 Visibilite=UVSeulement`, toutes `Origine=Crime Decouverte=non Emplacement=Scene`. Aucun Warning/Error du jeu.

### À vérifier par `qa` (en plus de la procédure ci-dessus)
- Le niveau a **deux** taches + le cube : total de départ **11** (et non 9). Adapter : étape 3 → la première tache essuyée donne 100 × 10,5 / 11 = 95,5 % (pas 94,4 %) ; il faut **deux** taches + le cube pour arriver à 0 % ; étape 4 (Sang à 4) → total 15 ; étape 5 (cube à 5) → total 9 ; étape 7 → total 11 → 14 (25 % devient 3 / 14 = 21,4 % si tout le reste est nettoyé). Ou passer une tache `Invalide` par `Nettoyeur.TestEtat` pour retrouver les chiffres de T004.
- Dans les Détails : les trois DA ; `BP_TacheSang` sans flèche jaune sur Type Preuve ; le cube avec Type Preuve = Empreinte.
- `BP_TacheSang` et les deux taches du niveau ont été réenregistrés sans changement de réglage (propagation du défaut du parent) : diff binaire seulement.


> **Note orchestrateur (2026-12-09)** : la procédure de test ci-dessus suppose un total de 9 ; le niveau réel en a 11 (deux taches + le cube). Les valeurs qui font foi sont celles du rapport QA (`doc/agents/qa.md`, « QA T005 »). Remarque R2 (pivot de `BP_PreuveNettoyable` dans un coin, apparition décalée d'environ 40 cm) reportée à T011.

## Fil pédagogique
- **Ce que le joueur voit :** rien de neuf à l'écran : les scores sont les mêmes qu'avant. Mais dans l'éditeur, chaque preuve pointe vers une **fiche de type** (Sang, Empreinte, Trace de pas) : changer la gravité de la fiche Sang change toutes les taches au lancement suivant. En console, on peut faire apparaître une preuve devant soi, la marquer « découverte » et lister les preuves.
- **L'idée en mots simples :** c'est comme la fiche d'une espèce dans un livre d'animaux : « Chat : 4 pattes, miaule ». Chaque chat ne réécrit pas tout, il renvoie à la fiche. Pour un chat spécial, on note seulement l'exception (ici, une gravité différente). Et le jeu note aussi qui a fait la trace (le crime ou le joueur) et si elle a été découverte.
- **Ce qu'on apprend :** le Data Asset (`UPrimaryDataAsset`) pour décrire une famille d'objets sans code ; recopier les données du type au `BeginPlay` (D020) ; `TSubclassOf` et faire apparaître un acteur en jeu ; ajouter un composant pendant le jeu ; de nouveaux enums (visibilité, emplacement) ; interroger un registre (« toutes les preuves découvertes »). Voir `doc/notions.md`.
- **Étapes à refaire :** 1) `UEvidenceTypeDataAsset` ; 2) `TypePreuve` et surcharge de gravité dans le composant ; 3) champs visibilité, origine, découverte, emplacement ; 4) `CreerPreuve` et les requêtes du registre ; 5) commandes console ; 6) compiler ; 7) créer les 3 Data Assets dans `Preuves/Types` ; 8) `BP_PreuveNettoyable` → type Sang, cube du niveau → type Empreinte. Détail : journaux `gameplay-cpp.md` et `editeur-contenu.md`, entrée T005 ; `qa.md`, QA T005.
- **Pièges rencontrés :** en donnant le type Sang au Blueprint parent, l'éditeur a propagé la valeur aux instances et effacé les anciens réglages du cube (Empreinte, 7) (R1) → noté dans D020 : vérifier les instances après un réglage par défaut ; la procédure de test comptait 2 preuves (total 9) alors que le niveau en avait 3 (total 11) → les chiffres du rapport QA font foi ; une preuve créée apparaissait décalée de 40 cm parce que le pivot du cube est dans un coin (R2, reporté à T011). Leçon : un chiffre attendu se calcule à partir du niveau réel.
- **Pour aller plus loin :** crée un type « Trace de boue » (gravité 1, Directe) sans écrire de code, puis fais-le apparaître avec `Nettoyeur.TestCreerPreuve` et regarde le score changer.
