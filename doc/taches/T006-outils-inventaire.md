# T006 — Outils en main et inventaire (ceinture)

**Statut :** ✅ Validé par le développeur (2026-12-09), après QA (3 re-vérifications : molette double, outil qui traverse le sol, lâcher vers le bas, outils projetés par le joueur). Merge dans l'ordre D011.
- **P3 corrigé** : outils au sol avec canal Pawn = Ignore, *Can Character Step Up On* = No, amortissement 0,5 / 2,0 (lus en jeu au départ et après un lâcher). Pile de 3 outils écroulée sous le joueur, pile traversée en marchant, joueur arrêté sur la serpillière et sur l'éponge : vitesse d'outil max 47 cm/s, joueur jamais déplacé, tout s'immobilise (~15 s pour la pile), outils re-ramassés par F.
- **P2-bis et non-régression** conformes (lâcher −89/0/+60, mur collé → refus, Grab/lancer/molette/Pull, ceinture, nettoyage filtré, souillure + teinte, score 80,4 %, log propre).
- **D5 corrigé** (notion + ancre). Remarques mineures non bloquantes : C7 (valeurs d'amortissement en dur), D6 (2e notion qui recoupe les lignes 25 et 98 de `notions.md`, sans ancre), O1/O2 (micro-dérive du chiffon, pile qui roule ~15 s).
- Détail : `doc/agents/qa.md`, « QA T006 », section « 3e re-vérification ».

_(Statut précédent : **Renvoyé à `gameplay-cpp`** (2e re-vérification QA, 2026-12-09, HEAD `c45aa7a` + Live Coding + graphe enregistré à 16:54).)_
- **R1 corrigé** : le `BP_FirstPersonCharacter.uasset` enregistré ne contient plus `AjusterPuissanceLancer`.
- **P2-bis corrigé** : 15 lâchers (3 outils × pitch −89, −70, −45, 0, +60) posés à 70 cm, sur le sol, immobiles, re-ramassables, joueur jamais déplacé ; mur à 30 cm et 80 cm conformes ; collé au mur → refus propre (outil en main + log).
- **P3 (nouveau, bloquant)** : un outil qui se retrouve **sous le bord de la capsule** du joueur (pile de 3 outils qui s'écroule, ou joueur qui s'arrête sur une serpillière ou une éponge posée) entre en conflit physique avec le joueur : outil à 20–80 m/s, joueur secoué ou déplacé (5,4 m une fois), serpillière projetée à 6 m hors de la maison. Reproduit 4 fois. Les outils ont un amortissement angulaire de 0 : la serpillière et le chiffon tournent sans fin et dérivent vers le joueur.
- **Doc** : D2 et D3 réglés ; **D5** : la notion « test de chevauchement » n'est pas dans `doc/notions.md`.
- Détail : `doc/agents/qa.md`, « QA T006 », section « 2e re-vérification ».

_(Statut précédent : **Renvoyé à `gameplay-cpp`** (re-vérification QA, 2026-12-09, HEAD `c644485`).)_
- **P1 corrigé** : un cran de molette en lancer armé donne bien +0,1 / −0,1. Il reste deux nœuds orphelins sans effet dans le graphe (`AjusterPuissanceLancer` et son *Get Interaction Component*), à supprimer : remarque R1.
- **P2-bis à corriger** : lâcher un outil en regardant **vers le bas** (pitch −70) le pose contre la capsule du joueur.
  - L'éponge est éjectée à 35 m/s hors de la maison et perdue.
  - La serpillière se coince dans la dalle du sol, plus ramassable, et pousse le joueur.
  - Regard horizontal, vers le haut, à −45/−60, près d'un mur, ou empilé : conformes.
- **Doc** : D2 non corrigé ; D3 partiel.
- Détail : `doc/agents/qa.md`, « QA T006 », section « Re-vérification ».

_(Statut précédent : **Renvoyé** (QA, 2026-12-09) — P1 au **développeur / `editeur-contenu`** : le bloc molette est **toujours présent et branché** dans le graphe de `BP_FirstPersonCharacter` (geste E.3 non effectif), donc un cran de molette en lancer armé donne **deux** pas de puissance (0,6 → 0,8). P2 à **`gameplay-cpp`** : un outil lâché peut traverser le sol et se perdre dedans (éponge reproduite 2 fois, à 3 images/s). Détail et preuves : `doc/agents/qa.md`, « QA T006 ».)_
_(Ancien statut : Prêt pour QA (editeur-contenu, 2026-12-09) — après deux gestes manuels du développeur : E.3 et G.2–G.6.)_
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T006-outils-inventaire`, depuis `tache/T005-types-preuve` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024) ; les outils sont posés à la zone de départ.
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
- [x] Compilation sans erreur ni avertissement. *(QA : Build.bat de l'orchestrateur sur `199bdda`, Succeeded 0/0 ; l'éditeur charge les classes.)*
- [x] Ramasser (F) range l'outil dans un emplacement libre. Les touches 1 à 4 et la molette (hors lancer armé) changent l'outil en main, et l'outil choisi est visible devant la caméra. G le lâche par terre avec sa physique. Ceinture pleine → message, l'outil reste au sol. *(QA : tout est conforme, sauf P2 : l'éponge lâchée a traversé le sol 2 fois sur 3 et reste prise dedans, perdue.)* *(Re-vérification `c644485` : 7 lâchers conformes — horizontal, haut, −45, −60, mur, empilé, serpillière couchée. **P2-bis** : en regardant vers le bas (pitch −70), l'éponge est éjectée hors du niveau et la serpillière se coince dans la dalle.)* *(2e re-vérification `c45aa7a` : **P2-bis corrigé** — 15 lâchers à 5 pitchs, mur 30/80 cm, refus propre collé au mur. **P3** : un outil coincé sous le bord de la capsule (pile écroulée, joueur arrêté sur l'outil) part à 20–80 m/s et secoue ou déplace le joueur ; serpillière perdue hors de la maison.)* *(3e re-vérification `b4981b6` : **P3 corrigé** — pile écroulée sous le joueur, pile traversée, joueur arrêté sur serpillière/éponge : outil ≤ 47 cm/s, joueur jamais déplacé, tout s'arrête, F reprend les outils ; P2-bis rejoué conforme.)*
- [x] La barre de 4 cases affiche les outils et surligne la case active.
- [x] La vitesse de marche baisse avec le poids porté (valeurs lues par `Nettoyeur.Inventaire`) et revient à la normale après avoir tout lâché.
- [x] Mains vides ou mauvais outil → le prompt indique l'outil requis et E ne nettoie pas. Outil compatible → nettoyage avec la progression de l'outil. Le score suit. *(Empreinte : règle vérifiée par appel de fonction ; la touche E n'a pas pu viser le patch, caché sous le cube Pull de T002.)*
- [x] Éponge utilisée sur du sang → l'éponge devient une preuve (origine Joueur) que `Nettoyeur.ListePreuves joueur` liste, et le score en tient compte. Le chiffon ne se souille pas.
- [x] *(Ajouté par le développeur)* Teinte : l'éponge passe progressivement au rouge foncé à chaque essuyage de sang ; le chiffon et les autres objets en `BasicShapeMaterial` ne changent pas.
- [x] Saisir une caisse range l'outil en main. Lancer (D019), Pull et la molette en lancer armé sont inchangés. *(QA : **P1** — molette en lancer armé = 2 pas par cran, 0,6 → 0,8.)* *(Re-vérification `c644485` : 0,6 → 0,7 → 0,8 → 0,7, un pas par cran ; Grab et Pull rangent l'outil ; lancer OK. Reste R1 : nœuds orphelins sans effet dans le graphe.)* *(2e re-vérification : R1 fait (asset enregistré sans `AjusterPuissanceLancer`) ; molette 0,6 → 0,7 → 0,8 → 0,7 ; Grab et Pull rangent l'outil ; lancer OK.)*
- [x] Le log ne contient aucun Warning ni Error du jeu. *(Seuls les 2 Warnings attendus des tests d'erreur Q11.)*
- [x] Journaux et notions conformes à `doc/CONVENTION.md`. *(Remarques mineures D1–D4 dans le rapport QA.)* *(Re-vérification : D1 et D4 faits ; D2 non corrigé, journal gameplay-cpp ligne 95 ; D3 partiel, « du blanc » reste dans la phrase.)* *(2e re-vérification : D2 retiré — le test existe bien, ma remarque était fausse ; D3 réglé. **D5** : notion « test de chevauchement » absente de `doc/notions.md`.)* *(3e re-vérification : D5 fait, notion + ancre `notion-overlap-test`. Remarque mineure D6 non bloquante.)*

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou acteurs en PIE.
- PIE : lancer avec `editor_request_begin_play`, arrêter avec `editor_request_end_play`.
- Entrées injectées sur des images consécutives.

---

## Réalisé par `gameplay-cpp` (2026-12-09) — code écrit, **non compilé**
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T006.

**Fichiers**
- Créés (`Source/Nettoyeur/Outils/`) : `ToolDataAsset.h` (`UToolDataAsset`), `Outil.h/.cpp` (`AOutil`, `EEtatOutil`), `InventaireComponent.h/.cpp` (`UInventaireComponent`, catégorie de log `LogOutils`, commandes `Nettoyeur.Inventaire` et `Nettoyeur.TestDonnerOutil`), `WidgetCeinture.h/.cpp` (`UWidgetCeinture`).
- Modifiés : `Evidence/EvidenceTypeDataAsset.h` (`OutilsCompatibles`), `ComposantNettoyage.*` (`EstOutilCompatible`, `DecrireOutilsRequis`, nettoyage filtré, souillure), `PreuveNettoyable.*` (`EssuyerAvecProgression`), `PersonnageNettoyeur.*` (composant `Inventaire`, entrées F / G / 1–4 / molette liées en C++, `UtiliserMolette`, création de la barre), `WidgetInteraction.*` (lignes Wipe et Ramasser), `Nettoyeur.Build.cs` (+ `Slate`, `SlateCore`).
- **Hors liste de la fiche, à valider par l'orchestrateur :** `InteractionTypes.h` — une valeur ajoutée à la fin de l'enum : `Ramasser` (le « nouveau type d'interaction » du point 3 vit dans ce fichier).
- **Asset hors liste pour `editeur-contenu`, à valider :** `WBP_Interaction` (ajouter la ligne *Ramasser* à sa table de textes, étape F) ; sans elle, le prompt n'affiche pas « F : Ramasser ».
- **Non modifiés :** `InteractionComponent.*` (Grab / Pull rangent l'outil par l'événement `OnHoldChanged` déjà diffusé), `EvidenceSubsystem.*`, `EvidenceComponent.*`, `Carry/*`.

**Choix (justifiés dans le journal)**
- Ramassage = **nouvelle valeur `Ramasser` de `EInteractionType`**, autorisée par le profil de `AOutil` : la visée unique et le prompt existants servent tels quels (pas de 2ᵉ trace, pas de 2ᵉ système de prompt).
- Entrées F, G, 1–4, molette **liées en C++** (`SetupPlayerInputComponent`) : aucun nouveau graphe à monter ; seulement des réglages de Class Defaults et **la suppression du bloc molette** du graphe.
- Souillure = **composant de preuve ajouté à l'outil lui-même** au premier essuyage de sang (pas `CreerPreuve`, qui ferait apparaître un autre acteur). Famille proposée pour `DA_TypePreuve_OutilSouille` : **Sang**.
- Molette : `APersonnageNettoyeur::UtiliserMolette` — lancer armé → `AjusterPuissanceLancer` (inchangée) ; sinon cran vers le haut = outil précédent, vers le bas = suivant.
- Vitesse : `VitesseBase` lue sur le Character Movement au BeginPlay, formule de la fiche, réglages par défaut −30 % max à 5 kg.
- La barre est créée **par le C++** (`ClasseWidgetCeinture` dans les Class Defaults du personnage), pas par un graphe.

**Compilation** : à faire **éditeur fermé** (nouvelles classes, `UPROPERTY`, `UFUNCTION`, enum modifié, `Build.cs` modifié : Live Coding ne suffit pas). Commande : `CLAUDE.md` §7. Attendu : `Result: Succeeded`, 0 erreur, 0 avertissement.

---

## Réalisé par `editeur-contenu` (2026-12-09) — MCP Unreal, éditeur ouvert, aucun commit
Détail pas à pas : `doc/agents/editeur-contenu.md`, entrée T006.

- [x] **A** — `DA_Outil_Eponge` (Éponge, 0,3 kg, 0,25, souillable), `DA_Outil_Serpillere` (Serpillière, 2 kg, 0,5, souillable), `DA_Outil_Chiffon` (Chiffon, 0,2 kg, 0,25, non souillable) ; souillure 0,25 / essuyage ; `Content/Nettoyeur/Outils/`.
- [x] **B** — `BP_Outil_Eponge` (Cube 12×8×5 cm), `BP_Outil_Serpillere` (Cylinder Ø4×100 cm, en main (70, 35, −45), Pitch −60), `BP_Outil_Chiffon` (Cube 20×20×2 cm) ; `BasicShapeMaterial` ; *Allowed Interactions* = [Ramasser] vérifié.
- [x] **C** — `DA_TypePreuve_OutilSouille` (Sang, gravité 3, Directe, classe vide, outils vides) ; compatibilités Sang = Éponge, Serpillière ; TracePas = Serpillière, Éponge ; Empreinte = Chiffon.
- [x] **D** — `IA_RamasserOutil`, `IA_LacherOutil`, `IA_Emplacement1..4` (Digital, sans trigger) ; `IMC_Default` : F, G, `One`/`Ampersand`, `Two`/`E_AccentAigu`, `Three`/`Quote`, `Four`/`Apostrophe` (10 lignes). Ligne molette inchangée.
- [x] **E.1–E.2** — Class Defaults de `BP_FirstPersonCharacter` (4 entrées d'outils, *Action Molette* = `IA_PuissanceLancer`, *Classe Widget Ceinture* = `WBP_Ceinture`) ; Inventaire aux valeurs C++.
- [x] **E.3 — fait par le développeur** (`c644485` + nœuds orphelins `b4981b6`, vérifié par la QA) : supprimer le bloc *IA_PuissanceLancer → Ajuster Puissance Lancer* du graphe (non scriptable proprement). Sans ça : double pas de puissance par cran en lancer armé (Q10 échoue).
- [x] **F** — `WBP_Interaction` : ligne Ramasser = `F : Ramasser` écrite dans l'asset (elle était déjà héritée du C++) ; *Texte Outil Requis* inchangé.
- [x] **G.1** — `WBP_Ceinture` créé, parent `WidgetCeinture`, compilé, enregistré.
- [x] **G.2–G.6 — fait par le développeur** (`403d75b` ; liaisons `BoiteCases`/`TextePoids`/`TexteMessage` vues actives en PIE par la QA) : Canvas Panel + `BoiteCases` (Horizontal Box) + `TextePoids` + `TexteMessage` dans le Concepteur (arbre de widgets non scriptable). Sans ça : barre invisible, aucun message d'erreur.
- [x] **H** — 3 outils dans `Lvl_FirstPerson` à 2,5 m devant le Player Start : éponge (250, −50, 213), serpillière couchée (250, 0, 212,5, Pitch 90), chiffon (250, 50, 211,5). Niveau enregistré.
- [x] **Contrôle PIE** : `Nettoyeur.Inventaire` → 0/4, 0 kg, 600 cm/s ; `Nettoyeur.TestDonnerOutil /Game/Nettoyeur/Outils/BP_Outil_Eponge` → ramassée dans l'emplacement 1 ; `Nettoyeur.Inventaire` → 1/4, 0,30 kg, 589,2 cm/s (−1,8 %, conforme à la formule). Outils posés au sol avec le bon DA. Log : aucun Warning ni Error.

**À vérifier par la QA (en plus de Q1–Q12)** : touches AZERTY `&é"'` ; position en main de la serpillière ; le bloc molette retiré (Q10, un seul pas) ; la barre visible (Q1).

---

## Procédure éditeur pour `editeur-contenu` (après compilation)

> Ordre conseillé : A (données) → B (Blueprints d'outils) → C (types de preuve) → D (entrées) → E (personnage, dont le graphe) → F (prompt) → G (barre) → H (niveau). Enregistrer chaque asset (**Ctrl+S**) après modification.

### A. Data Assets des outils
1. **Content Browser** → `Content/Nettoyeur/` → clic droit dans le vide → **Nouveau dossier (New Folder)** → `Outils`. Double-clic pour l'ouvrir.
2. Clic droit → **Divers (Miscellaneous)** → **Data Asset** → dans la liste, choisis **ToolDataAsset** → nomme `DA_Outil_Eponge`. Double-clic, puis dans **Détails** :
   - **Outil** : *Nom Affiche* = `Éponge` ; *Icone* = vide (la case affichera le nom) ; *Poids* = **0,3**.
   - **Outil | Nettoyage** : *Progression Par Essuyage* = **0,25**.
   - **Outil | Souillure** : *Devient Souille* ✓ ; *Type Preuve Souillure* = `DA_TypePreuve_OutilSouille` (à créer en C.1, revenir ensuite) ; *Intensite Souillure Par Essuyage* = **0,25**.
3. Même méthode : `DA_Outil_Serpillere` — *Nom Affiche* `Serpillière`, *Poids* **2**, *Progression Par Essuyage* **0,5**, *Devient Souille* ✓, *Type Preuve Souillure* `DA_TypePreuve_OutilSouille`, *Intensite Souillure Par Essuyage* **0,25**.
4. `DA_Outil_Chiffon` — *Nom Affiche* `Chiffon`, *Poids* **0,2**, *Progression Par Essuyage* **0,25**, *Devient Souille* **décoché**.

### B. Blueprints des outils (`Content/Nettoyeur/Outils/`)
1. Clic droit → **Classe Blueprint (Blueprint Class)** → **Toutes les classes (All Classes)** → cherche `Outil` → **Sélectionner** → nomme `BP_Outil_Eponge`. Ouvre-le.
2. Panneau **Composants** → sélectionne **MeshOutil** (racine héritée) → **Détails** :
   - **Static Mesh** = `Cube` (moteur : `/Engine/BasicShapes/Cube`) ; **Transform → Échelle** = (0,12 ; 0,08 ; 0,05) → une éponge de 12 × 8 × 5 cm. Choisir un matériau simple (ex. `BasicShapeMaterial`) si tu veux.
   - **Physique** : *Simulate Physics* ✓ (déjà coché par le C++) ; **Collision** : préréglage *PhysicsActor* (déjà réglé par le C++). Ne rien changer.
3. Bouton **Class Defaults** → **Outil** → *Donnees Outil* = `DA_Outil_Eponge`. **Outil | En main** : *Decalage En Main* = (45, 25, −25), *Rotation En Main* = (0, 0, 0).
4. **Compiler**, **Enregistrer**.
5. `BP_Outil_Serpillere` (même méthode) : mesh `Cylinder`, échelle (0,04 ; 0,04 ; 1,0) → manche de 4 cm × 100 cm ; *Donnees Outil* = `DA_Outil_Serpillere` ; *Decalage En Main* = (70, 35, −45), *Rotation En Main* : Pitch (Y) = **−60** (manche penché vers l'avant, pour ne pas barrer l'écran). Ajuster à l'œil en PIE si besoin (valeurs de départ).
6. `BP_Outil_Chiffon` : mesh `Cube`, échelle (0,2 ; 0,2 ; 0,02) → 20 × 20 × 2 cm ; *Donnees Outil* = `DA_Outil_Chiffon` ; décalage (45, 25, −25).
7. Vérifier dans chaque BP : composant **ProfilInteractions** → *Allowed Interactions* contient **Ramasser** (ajouté par le C++, ne pas l'enlever).

### C. Types de preuve (`Content/Nettoyeur/Preuves/Types/`)
1. Clic droit → **Divers** → **Data Asset** → **EvidenceTypeDataAsset** → `DA_TypePreuve_OutilSouille` :
   - *Famille* = **Sang** (choix gameplay-cpp : c'est du sang sur l'outil ; la lampe UV et le rinçage de T012/T013 testeront la famille Sang) ;
   - *Nom Affiche* = `Outil souillé` ; *Description* = `Un outil de nettoyage taché de sang.` ;
   - *Gravite Par Defaut* = **3** ; *Visibilite* = **Directe** ;
   - *Classe A Apparaitre* = **vide** (cette preuve n'apparaît jamais seule : elle est ajoutée à l'outil) ;
   - *Outils Compatibles* = **vide**.
2. Revenir dans `DA_Outil_Eponge` et `DA_Outil_Serpillere` → *Type Preuve Souillure* = `DA_TypePreuve_OutilSouille`.
3. Compatibilités — ouvrir chaque DA → catégorie **Type de preuve | Outils** → *Outils Compatibles* → **+** pour ajouter une case, puis choisir le DA :
   | Type de preuve | Outils Compatibles |
   |---|---|
   | `DA_TypePreuve_Sang` | `DA_Outil_Eponge`, `DA_Outil_Serpillere` |
   | `DA_TypePreuve_TracePas` | `DA_Outil_Serpillere`, `DA_Outil_Eponge` |
   | `DA_TypePreuve_Empreinte` | `DA_Outil_Chiffon` |
   L'ordre de la liste est l'ordre des noms dans le prompt (« Il faut : Éponge ou Serpillière »).

### D. Entrées (dossier `Content/Input/Actions/`, comme `IA_PuissanceLancer`)
1. Clic droit → **Entrée (Input)** → **Action d'entrée (Input Action)** → `IA_RamasserOutil`. Ouvrir : *Value Type* = **Digital (bool)** (valeur par défaut), **aucun** Trigger, aucun Modifier. Enregistrer.
2. Même chose : `IA_LacherOutil`, `IA_Emplacement1`, `IA_Emplacement2`, `IA_Emplacement3`, `IA_Emplacement4` (tous *Digital (bool)*, sans Trigger).
3. Ouvrir `Content/Input/IMC_Default` → **Mappings** → **+** pour chaque ligne ; choisir l'action dans la liste, puis cliquer l'icône clavier et appuyer sur la touche (ou choisir la touche dans la liste) :
   | Action | Touche(s) |
   |---|---|
   | `IA_RamasserOutil` | **F** |
   | `IA_LacherOutil` | **G** |
   | `IA_Emplacement1` | **1** *et* **&** (`Ampersand`) |
   | `IA_Emplacement2` | **2** *et* **é** (`E_AccentAigu`) |
   | `IA_Emplacement3` | **3** *et* **"** (`Quote`) |
   | `IA_Emplacement4` | **4** *et* **'** (`Apostrophe`) |
   Deux lignes par emplacement : sur un clavier **AZERTY** (le projet utilise ZQSD), Unreal reçoit la touche du haut sans Maj comme le caractère imprimé (`&`, `é`, `"`, `'`) et non comme `1`…`4`. La ligne `1`…`4` sert au pavé du haut en QWERTY et avec Maj. **À vérifier en jeu** (voir test Q2). Vérifier d'abord que F et G ne sont pas déjà utilisées dans `IMC_Default`.
4. `IA_PuissanceLancer` (molette) : **ne rien changer** dans l'IMC.

### E. `BP_FirstPersonCharacter` (`Content/FirstPerson/Blueprints/`)
1. Ouvrir le Blueprint → bouton **Class Defaults** → **Détails** :
   - **Outils | Entrees** : *Action Ramasser Outil* = `IA_RamasserOutil` ; *Action Lacher Outil* = `IA_LacherOutil` ; *Actions Emplacements* → **+** quatre fois → cases 0 à 3 = `IA_Emplacement1`, `IA_Emplacement2`, `IA_Emplacement3`, `IA_Emplacement4` (dans cet ordre) ; *Action Molette* = `IA_PuissanceLancer`.
   - **Outils | Interface** : *Classe Widget Ceinture* = `WBP_Ceinture` (après G ; revenir ici).
2. Panneau **Composants** : un composant hérité **Inventaire** est apparu (créé par le C++). Réglages par défaut : *Nombre Emplacements* 4, *Reduction Vitesse Max* 0,3, *Poids De Reference* 5, *Distance Lacher* 70. Ne rien changer.
3. **Graphe — une seule modification (supprimer le bloc molette).** La molette est maintenant liée en C++ à `Utiliser Molette`, qui fait l'aiguillage. Si l'ancien bloc restait, la puissance changerait de **deux** crans par cran de molette.
   1. Onglet **Event Graph** → `Ctrl+F` → tape `IA_PuissanceLancer` → double-clic sur le résultat : la vue se centre sur le nœud rouge **EnhancedInputAction IA_PuissanceLancer**.
   2. Clique ce nœud, puis `Ctrl`+clic sur le nœud **Ajuster Puissance Lancer** qui lui est relié (et sur son nœud **Get InteractionComponent** / variable *Interaction Component* s'il ne sert qu'à ce bloc — s'il est relié à d'autres nœuds, le laisser).
   3. **Suppr**. Les fils partent avec les nœuds.
   4. Ne toucher à **aucun** autre bloc (Grab, Lancer, Pull, Essuyer, déplacement, caméra).
   5. **Compiler** (0 erreur, 0 avertissement), **Enregistrer**. Faire une capture de la zone pour `qa`.
   - *Aucun nœud à ajouter* : F, G, 1–4 et la molette sont branchés par `APersonnageNettoyeur::SetupPlayerInputComponent` (sortie **Started** pour les touches, **Triggered** pour l'axe de la molette).

### F. `WBP_Interaction` (`Content/Nettoyeur/`)
1. Ouvrir → **Graphe** → bouton **Class Defaults** → **Interaction | Prompt** → *Textes Interactions* → **+** → clé **Ramasser**, valeur `F : Ramasser`. (La table du Blueprint remplace celle du C++ : la nouvelle ligne n'y arrive pas toute seule.)
2. Vérifier la nouvelle propriété *Texte Outil Requis* = `Il faut : {Outils}` (valeur C++ ; `{Outils}` doit rester tel quel).
3. **Compiler**, **Enregistrer**.

### G. `WBP_Ceinture` (`Content/Nettoyeur/Outils/`)
1. Clic droit → **Interface utilisateur (User Interface)** → **Widget Blueprint** → dans la fenêtre, **Toutes les classes** → choisis **WidgetCeinture** → nomme `WBP_Ceinture`. (Ou : créer un *User Widget* puis **Graphe → Paramètres de classe (Class Settings) → Classe parente** = `WidgetCeinture`.)
2. **Concepteur** : depuis la **Palette**, glisse un **Canvas Panel** (racine). Sélectionne-le → *Visibility* = **Not Hit-Testable (Self & All Children)**.
3. Glisse un **Horizontal Box** dans le Canvas → renomme-le **`BoiteCases`** (nom exact) → *Anchors* = **en bas au centre** ; *Position X* = 0, *Position Y* = −20 ; *Alignment* = (0,5 ; 1,0) ; *Size To Content* ✓. Le laisser **vide** : le C++ y crée une case par emplacement.
4. Glisse un **Text** → renomme **`TextePoids`** → mêmes ancres, *Position Y* = −100, *Alignment* (0,5 ; 1,0), *Size To Content* ✓, taille de police 14.
5. Glisse un **Text** → renomme **`TexteMessage`** → mêmes ancres, *Position Y* = −130, *Alignment* (0,5 ; 1,0), *Size To Content* ✓, couleur orange, police 16. (Il est caché par le C++ au démarrage.)
6. Vérifier que les trois éléments ont **Is Variable** ✓ (case en haut des Détails).
7. **Graphe → Class Defaults → Ceinture** : valeurs par défaut (*Taille Case* 64, *Ecart Cases* 6, *Taille Police* 10, *Format Poids* `Poids : {Poids} kg`, *Duree Message* 2,5). Ne rien changer.
8. **Compiler** (le journal du compilateur ne doit pas dire « BindWidget »), **Enregistrer**. Puis retour en E.1 pour *Classe Widget Ceinture*.

### H. `Lvl_FirstPerson`
1. Glisser `BP_Outil_Eponge`, `BP_Outil_Serpillere` et `BP_Outil_Chiffon` du Content Browser dans le viewport, posés au sol à 2–3 m du **Player Start**, espacés de 50 cm, dans le champ de vision de départ.
2. **Enregistrer** le niveau (**Ctrl+S**).

---

## Procédure de test pour `qa`

Pré-requis : compilation OK, étapes A à H faites. Niveau réel : **2 taches (Sang, gravité 2) + cube Empreinte (7)** → total 11 au départ. `V0` = vitesse de marche de base (ligne `Vitesse ... base` de `Nettoyeur.Inventaire` ; 600 attendu si le réglage du template n'a pas changé).

- **Q1 — Lancement** : Play. Log sans Warning/Error de `LogOutils`, `LogPreuves`, `LogTemp` du jeu. `Nettoyeur.Inventaire` → `0/4 emplacement(s) | En main = rien | Poids = 0.00 kg | Vitesse = V0 (reduction 0.0 %)`. La barre montre 4 cases vides numérotées 1–4 et `Poids : 0,0 kg`.
- **Q2 — Ramasser (F)** : viser l'éponge → prompt `F : Ramasser (Éponge)` → F → l'éponge disparaît du sol ; log `Outil ramasse : ... dans l'emplacement 1.` ; case 1 = « Éponge ». Idem serpillière (case 2) et chiffon (case 3). `Nettoyeur.Inventaire` → `3/4`, `Poids = 2.50 kg`, `Vitesse = 0,85 × V0` (510,0 si V0 = 600 ; réduction 15,0 %).
- **Q3 — Choisir** : touche 1 (ou `&`) → l'éponge apparaît devant la caméra, case 1 surlignée ; 2 → serpillière en main, éponge cachée ; 2 encore → mains vides (aucune case surlignée) ; 3 → chiffon. Molette vers le bas → emplacement suivant occupé (en boucle : 3 → 1), vers le haut → précédent. Emplacement 4 (vide) → mains vides.
- **Q4 — Lâcher (G)** : chiffon en main → G → il tombe ~70 cm devant, avec sa physique ; case 3 vidée ; `Poids = 2.30 kg`, `Vitesse = V0 × (1 − 0,3 × 0,46)` = 517,2 si V0 = 600. Contre un mur : l'outil tombe devant le mur, pas derrière.
- **Q5 — Ceinture pleine** : après Q4 (2/4), `Nettoyeur.TestDonnerOutil /Game/Nettoyeur/Outils/BP_Outil_Chiffon` deux fois → 4/4 ; viser le chiffon lâché en Q4 → prompt `Ceinture pleine : G pour lâcher l'outil en main` ; F → message orange au-dessus de la barre ~2,5 s, log `Ramassage refuse : ceinture pleine`, l'outil reste au sol.
- **Q6 — Vitesse** : tout lâcher (G sur chaque outil) → `Poids = 0.00 kg`, `Vitesse = V0`.
- **Q7 — Nettoyage filtré** : mains vides, viser une tache de sang → prompt `Il faut : Éponge ou Serpillière`, barre visible ; E → aucun changement (`Nettoyeur.Score` identique). Chiffon en main → même prompt, E sans effet. Éponge en main → `E : Nettoyer (Éponge)` ; E → la tache passe de 1 à 0,75. Serpillière sur l'autre tache → 1 → 0,5 → 0 (2 appuis). Cube Empreinte : éponge → `Il faut : Chiffon` ; chiffon → `E : Nettoyer (Chiffon)`, 4 appuis pour 0.
- **Q8 — Outil souillé** (relancer Play : total 11, tout intact ; ramasser l'éponge) : éponge en main, essuyer une tache 1 fois → log `Outil souille : ... devient une preuve (type DA_TypePreuve_OutilSouille, origine Joueur, intensite 0.25)` ; `Nettoyeur.ListePreuves joueur` → 1 preuve, propriétaire = l'éponge, `Famille=Sang Gravite=3.00 Intensite=0.25 Origine=Joueur` ; score = 100 × (9 + 2×0,75 + 3×0,25) / 14 = **80,4 %**. 2ᵉ essuyage → 82,1 % ; 3ᵉ → 83,9 % ; 4ᵉ (tache neutralisée, éponge à 1,0) → 100 × 12 / 14 = **85,7 %**. `Nettoyeur.Inventaire` → `Souillure=1.00` sur l'éponge. Le **chiffon** sur le cube : aucune ligne `Outil souille`, `ListePreuves joueur` inchangée. Lâcher puis ramasser l'éponge souillée : la preuve la suit (même intensité).
- **Q9 — Mains et objets** : éponge en main, maintenir clic droit sur une caisse → caisse portée, éponge rangée (case 1 plus surlignée, éponge invisible). Pendant le port : 1 / molette / F → sans effet. Relâcher → caisse lâchée, mains vides ; 1 → éponge reprise. Même chose avec R (Pull).
- **Q10 — Non-régression D019 / T002b** : porter une caisse, clic gauche = armer → molette : `PuissanceLancer` 0,6 → 0,7 par cran (**un seul** pas : vérifie que le bloc molette du graphe a bien été supprimé) ; l'outil ne change pas ; relâcher = lancer. Pull, Grab, Essuyer à mains nues d'une preuve **sans type** (si présente, ou `TypePreuve` vidé sur une instance en éditeur) inchangés.
- **Q11 — Commandes** : `Nettoyeur.TestDonnerOutil /Game/Nettoyeur/Outils/BP_Outil_Eponge` → un nouvel exemplaire ramassé ; avec un mauvais chemin → `Classe d'outil introuvable`. Accepte aussi le texte de « Copier la référence ».
- **Q12 — Log** : aucun Warning/Error du jeu sur toute la session (en particulier pas `aucun DonneesOutil`, `actions d'outils ne sont pas renseignees`, `BindWidget`).


## Fil pédagogique
- **Ce que le joueur voit :** des outils posés près du départ (éponge, serpillière, chiffon). On les ramasse avec F, ils vont dans une ceinture de 4 cases en bas de l'écran ; 1 à 4 ou la molette choisissent l'outil en main, G le pose. Plus on porte lourd, plus on marche lentement. Une tache de sang ne se nettoie qu'avec le bon outil, et l'éponge rougit en se salissant : elle devient elle-même une preuve.
- **L'idée en mots simples :** c'est comme une trousse d'école. Chaque outil est une vraie chose qu'on prend et qu'on pose ; la ceinture est la trousse (4 places) ; chaque type de tache a sa liste d'outils qui marchent, comme une gomme pour le crayon mais pas pour le stylo. Une éponge pleine de sang, si tu l'oublies, c'est un indice contre toi.
- **Ce qu'on apprend :** Data Asset pour décrire un objet sans code ; acteur physique qu'on attache à la caméra puis qu'on repose ; composant d'inventaire et événement pour mettre à jour l'interface ; widget C++ + Widget Blueprint liés par le nom (`BindWidget`) ; entrées Enhanced Input liées en C++, plusieurs touches pour une action (AZERTY) ; matériau dynamique (MID) et `Lerp` pour une couleur qui change ; physique : CCD, test de chevauchement, réponse de collision par canal, amortissement. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) `UToolDataAsset` + DA d'outils ; 2) `AOutil` (mesh physique + profil Ramasser) ; 3) `UInventaireComponent` (emplacements, ramasser, choisir, lâcher, vitesse) ; 4) compatibilité sur le type de preuve et filtre dans le nettoyage ; 5) souillure = preuve ajoutée à l'outil + teinte ; 6) widget ceinture ; 7) entrées. Détail : journaux `gameplay-cpp.md` et `editeur-contenu.md`, entrée T006.
- **Pièges rencontrés :** un ancien bloc Blueprint encore branché faisait compter la molette deux fois (et un nœud supprimé reste visible en mémoire tant que l'historique d'annulation le garde : c'est le fichier enregistré qui fait foi) ; un petit objet lâché de haut traversait le sol (physique image par image → CCD et poser au lieu de lâcher) ; lâcher en regardant ses pieds mettait l'outil dans le joueur, qui l'éjectait ; un objet léger coincé sous le personnage était projeté à 80 m/s (→ le joueur ignore les outils, amortissement). Leçon : tester aussi les cas extrêmes.
- **Pour aller plus loin :** ajoute un 4ᵉ outil (une brosse) qui nettoie les traces de pas deux fois plus vite mais pèse 3 kg ; ou fais clignoter la case de la ceinture quand l'outil en main est sale.

## Test du développeur (2026-12-09)
Gestes manuels : Concepteur de `WBP_Ceinture` rempli. **Correction (QA T006, P1) :** le bloc molette n'a **pas** été retiré du graphe de `BP_FirstPersonCharacter` (le message du commit `403d75b` le dit à tort) — refait par le développeur (`c644485`), vérifié par la re-QA ; restent 2 nœuds orphelins (R1) à supprimer.
- ✅ Ramasser, choisir, lâcher un outil.
- ✅ Barre de la ceinture.
- ✅ Ralentissement avec le poids.
- ✅ Nettoyage refusé avec le mauvais outil.
- ✅ Éponge : nettoie bien. **Souillure confirmée par le log** (`Saved/Logs/Nettoyeur.log`, 14:40–14:41 : éponge 0,25 → 1,00, serpillière 0,25 → 0,50, type `DA_TypePreuve_OutilSouille`, origine Joueur), mais **aucun retour visuel** sur l'outil : le joueur ne peut pas savoir qu'il est sale.
- ✅ Grab, lancer (D019) et Pull inchangés.

**Correction demandée par le développeur (2026-12-09) :** teinte de souillure sur l'outil (`AOutil::MettreAJourTeinte`, voir le journal gameplay-cpp). Critère ajouté : l'éponge passe progressivement de son gris clair d'origine au rouge foncé à chaque essuyage de sang ; le chiffon garde sa couleur (gris clair) ; les autres objets en `BasicShapeMaterial` ne changent pas de couleur.

**Corrections après QA (2026-12-09) :** P1 (bloc molette encore dans le graphe → deux pas par cran) : geste E.3 à refaire par le développeur. P2 (outil lâché qui traverse le sol) : CCD + pose au sol, voir le journal gameplay-cpp. Remarques D1–D4 traitées dans les journaux.

**Correction P2-bis (2026-12-09) :** lâcher posé devant le joueur selon le cap seulement, distance minimale, serpillière en travers, test de place libre (sinon l'outil reste en main avec un message). Voir le journal gameplay-cpp. À compiler par Live Coding (corps de fonction seulement, aucun `.h` modifié).

**Correction P3 + D5 (2026-12-09) :** le joueur traverse les outils au sol (canal Pawn ignoré), pas de montée dessus, amortissement linéaire 0,5 / angulaire 2. Notion « test de chevauchement » ajoutée à `doc/notions.md`. Compilation par Live Coding (aucun `.h` modifié).
