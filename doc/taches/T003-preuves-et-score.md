# T003 — Composant de preuve, registre global et score de détection (debug)

**Statut :** ✅ Validé par le développeur (2026-12-08) — affichage jaune et `TestIntensite` vérifiés à l'écran. Merge après T002 et J001 (D011).
**Agent :** `gameplay-cpp`
**Branche :** `tache/T003-preuves-score`
**Étape du GDD :** §11 étapes 4 et 5, §5.1 à §5.5, §10.2 (`UEvidenceComponent`, `UEvidenceSubsystem`)

## Objectif
Le cœur du jeu : chaque preuve a des données (type, gravité, intensité, état), elles sont centralisées dans un registre, et un score de détection en % est recalculé automatiquement quand une preuve change.

## Travail attendu
1. **`UEvidenceComponent`** (Actor Component, dossier `Source/Nettoyeur/Evidence/`) :
   - `Type` (enum `EEvidenceType` minimal : Sang, Empreinte, ObjetDeplace, Corps, Ouverture), `Gravite` (float ≥ 0), `Intensite` (0..1), `Etat` (enum `EEvidenceState` : Active, Neutralisee, Masquee, Invalide) ;
   - fonctions `ReduireIntensite(float)`, `DefinirEtat(...)`, `GetContributionScore()` ;
   - s'enregistre au `BeginPlay` et se désenregistre à `EndPlay` auprès du Subsystem ;
   - notifie le Subsystem à chaque changement (pas de Tick).
2. **`UEvidenceSubsystem`** (`UWorldSubsystem`) :
   - registre des composants de la mission ;
   - score = 100 × Σ(gravité × intensité, preuves actives) / Σ(gravité × 1.0, toutes preuves enregistrées) — formule simple du GDD §5.5 ;
   - règle explicite pour Masquée : **contribue 0** en v1 (documenter que c'est provisoire) ;
   - delegate `OnScoreChanged(float)` ; score toujours borné 0..100, 0 si aucune preuve ;
   - affichage debug à l'écran (`GEngine->AddOnScreenDebugMessage`) derrière un booléen ou une commande console.
3. Pas de Data Asset de type de preuve dans cette tâche (`UEvidenceTypeDataAsset` viendra quand un 2e type concret le justifiera — GDD §10.2).

## Hors périmètre
Brancher le nettoyage (T004), objet déplacé par comparaison de transform (tâche ultérieure), UI finale.

## Critères d'acceptation (GDD §13.3)
- [x] Une preuve neuve a une intensité entre 0 et 1. — QA : `Intensite=1.00` au départ, bornage au BeginPlay ; `TestIntensite 1 5` → 1,00, `TestIntensite 0 -1` → 0,00.
- [x] Le score affiché change dès qu'on modifie l'intensité d'une preuve (test via une fonction appelable en console ou un acteur de test). — QA : 100 % → 88,9 % au `TestIntensite [S] 0.5` (log `LogPreuves`, même image). Texte à l'écran non capturé (voir rapport).
- [x] Une preuve neutralisée ne contribue plus au score. — QA : `TestReduire [S] 0.5` → Neutralisee, contribution 0/2, 77,8 %.
- [x] Score toujours entre 0 et 100 ; 0 % s'il n'y a aucune preuve ; pas de division par zéro. — QA : 0,0 % sans preuve (niveau seul) et après destruction de la dernière preuve ; aucune valeur hors 0..100 observée.
- [x] Un acteur détruit est retiré du registre et le score se met à jour. — QA : 61,1 % → `TestDetruire [S]` → 50,0 %, 1 preuve listée.
- [x] Tests : zéro preuve, une preuve complète, une partielle, une neutralisée, deux preuves de gravités différentes. — QA : scénarios a à k tous conformes (dont j : 22,2 %).
- [x] Compilation sans nouvel avertissement ; journal conforme (notions : World Subsystem, cycle de vie BeginPlay/EndPlay, `TArray`, `TWeakObjectPtr`, delegate, formule commentée). — QA : compilation de l'orchestrateur (0 avertissement) ; notions présentes et liées. Remarque : §5 du journal gameplay-cpp dit encore « non compilé » (à compléter par l'orchestrateur, non bloquant).

## Hérité de T000 (ajouté par l'orchestrateur, 2026-11-12)
- Dette n° 3 (état/apparence mélangés) et n° 14 (progression par preuve et non totale → « mission terminée » à la première preuve, logique en Blueprint dans `BP_FirstPersonCharacter`).

## Reprise (orchestrateur, 2026-12-08)
- **Branche** `tache/T003-preuves-score` créée depuis `tache/J001-tache-de-sang` (128a24f) et non `master` : T002 (lancer) et J001 ne sont pas encore mergées (voir `decisions.md` D011). Ordre de merge : T002 → J001 → T003.
- Depuis J001, `APreuveNettoyable` anime son apparence (paramètre `Progression` du matériau, 0,4 s) : la séparation état / apparence a commencé côté preuve ; T003 ne touche **pas** à `APreuveNettoyable` (c'est T004).
- Ajouter une **commande console** (ex. `Nettoyeur.Score` via `UFUNCTION(Exec)` ou `FAutoConsoleCommand`) qui affiche le score et la liste des preuves : elle servira de test à T004–T007 et à QA par MCP.
- `UEvidenceComponent` porte aussi un `NomAffiche` (FText) : il sera listé par l'écran de résultat (T005).

## Livraison `gameplay-cpp` (2026-12-08)
- Fichiers créés : `Source/Nettoyeur/Evidence/EvidenceTypes.h`, `EvidenceComponent.h/.cpp`, `EvidenceSubsystem.h/.cpp`. Aucun autre fichier source modifié (`Nettoyeur.Build.cs` inchangé, `APreuveNettoyable` et `ComposantNettoyage` non touchés).
- Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T003.
- **Non compilé** : l'éditeur était ouvert pendant l'écriture. De nouvelles classes et `UPROPERTY`/`UFUNCTION` sont ajoutées → **fermer l'éditeur**, puis lancer `Build.bat` (commande de `CLAUDE.md` §7) ; Live Coding ne suffit pas.

## À vérifier par qa

### 0. Compilation
1. Fermer l'éditeur Unreal.
2. PowerShell : `& "C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat" NettoyeurEditor Win64 Development -Project="C:/Users/ouz_s/Documents/Unreal Projects/Nettoyeur_PFR_gtech/Nettoyeur.uproject" -WaitMutex`
3. Attendu : `Result: Succeeded`, **aucun** avertissement dans les fichiers `Evidence/*`. Rouvrir l'éditeur.

### 1. Poser des preuves de test (sans modifier d'asset)
T004 ajoutera le composant à `APreuveNettoyable` en C++ : **ne pas** l'ajouter à `BP_PreuveNettoyable` / `BP_TacheSang` (doublon). On pose des acteurs de test **temporaires** dans `Lvl_FirstPerson`, à supprimer après le test (ou ne pas sauvegarder le niveau) :
1. Ouvrir `Lvl_FirstPerson`. Barre d'outils → **Ajout rapide** (bouton cube +) → **Formes (Shapes)** → **Cube**. Le poser au sol. Dans l'**Organiseur (Outliner)**, le renommer `Test_Sang` (F2).
2. Cube sélectionné → panneau **Détails** → bouton **+ Ajouter (Add)** → taper `Evidence` → choisir **Evidence** (classe `UEvidenceComponent`).
3. Sélectionner le composant **Evidence** dans la liste des composants du panneau Détails → catégorie **Preuve** : `Type` = Sang, `Nom Affiche` = `Tache de sang`, `Gravite` = **2**, `Intensite` = **1**, `Etat` = Active.
4. Refaire 1 à 3 pour un second cube `Test_Empreinte` : `Type` = Empreinte, `Nom Affiche` = `Empreinte`, `Gravite` = **7**, `Intensite` = **1**.
5. Ne pas sauvegarder ces cubes dans le niveau (les supprimer après le test : clic droit → **Supprimer**, ou `Suppr`).

### 2. Commandes console (en PIE)
Lancer **Play** (Alt+P), puis ouvrir la console (touche `²` / `` ` ``) ou le champ **Cmd** de l'**Output Log** (Fenêtre → Output Log). Les résultats s'écrivent dans l'Output Log, catégorie **LogPreuves**.

| Commande | Effet |
|---|---|
| `Nettoyeur.Score` | écrit le score et la liste numérotée `[0] [1]…` des preuves |
| `Nettoyeur.AfficherScore 1` / `0` (sans argument : bascule) | affiche / retire le score et les preuves en jaune en haut de l'écran, mis à jour à chaque changement |
| `Nettoyeur.TestIntensite <numéro\|nom> <0..1>` | règle l'intensité (bornée 0..1), sans changer l'état |
| `Nettoyeur.TestReduire <numéro\|nom> <quantité>` | simule un nettoyage : intensité − quantité ; à 0 la preuve passe **Neutralisee** |
| `Nettoyeur.TestEtat <numéro\|nom> <Active\|Neutralisee\|Masquee\|Invalide>` | change l'état |
| `Nettoyeur.TestDetruire <numéro\|nom>` | détruit l'acteur porteur (test du retrait du registre) |

`<nom>` = numéro affiché par `Nettoyeur.Score`, nom de l'acteur dans l'Organiseur (`Test_Sang`) ou `Nom Affiche` (sans espace dans la console : préférer le numéro).
Par MCP : `ue_console_command` avec ces textes pendant que Play tourne. Si la commande est envoyée au monde de l'éditeur, elle cherche d'elle-même le monde PIE ouvert.

### 3. Scénarios et valeurs attendues
Ordre de la liste = ordre d'enregistrement (il peut varier) : relever les numéros avec `Nettoyeur.Score` avant de commencer. Ci-dessous `[S]` = sang (gravité 2), `[E]` = empreinte (gravité 7).

| # | Préparation / commande | Score attendu | Critère |
|---|---|---|---|
| a | Niveau **sans** aucune preuve (avant d'ajouter les cubes, ou après les avoir supprimés) → Play → `Nettoyeur.Score` | **0,0 %**, 0 preuve, aucun plantage | 0 preuve, pas de division par zéro |
| b | Les deux cubes, Play → `Nettoyeur.Score` | **100,0 %** ; chaque preuve `Intensite=1.00` (entre 0 et 1) | preuve neuve 0..1 ; preuves complètes |
| c | `Nettoyeur.AfficherScore 1` | ligne jaune en haut à gauche : score + 2 preuves | affichage debug |
| d | `Nettoyeur.TestIntensite [S] 0.5` | 100 × (2×0,5 + 7) / 9 = **88,9 %** ; l'affichage change tout de suite | score change dès qu'on modifie l'intensité ; preuve partielle |
| e | `Nettoyeur.TestReduire [S] 0.5` | sang Intensite 0, Etat **Neutralisee** → 100 × 7 / 9 = **77,8 %** | neutralisée ne contribue plus |
| f | `Nettoyeur.TestEtat [E] Masquee` | 0 / 9 = **0,0 %** (Masquée = 0 en v1, provisoire) | règle Masquée |
| g | `Nettoyeur.TestEtat [E] Active` puis `Nettoyeur.TestIntensite [E] 5` | intensité bornée à **1.00** → **77,8 %** | bornes |
| h | `Nettoyeur.TestEtat [S] Invalide` | Invalide sort aussi du total : 100 × 7 / 7 = **100,0 %** | règle Invalide (debug) |
| i | `Nettoyeur.TestEtat [S] Active`, `Nettoyeur.TestIntensite [S] 1`, `Nettoyeur.TestIntensite [E] 0.5` → 100 × (2 + 3,5) / 9 = **61,1 %** ; puis `Nettoyeur.TestDetruire [S]` | le cube sang disparaît, 1 preuve restante → 100 × 3,5 / 7 = **50,0 %** ; `Nettoyeur.Score` ne liste plus le sang | acteur détruit retiré du registre, score mis à jour |
| j | Deux preuves de gravités différentes (2 et 7), relancer Play, `Nettoyeur.TestReduire [E] 1` | 100 × 2 / 9 = **22,2 %** | gravités différentes |
| k | Arrêter Play (Échap) puis relancer | aucune erreur dans l'Output Log, score de départ 100 % ; le texte jaune ne reste pas affiché après l'arrêt | cycle de vie (EndPlay / Deinitialize) |

### 4. Relecture
- Pas de `Tick` dans `UEvidenceComponent` ni `UEvidenceSubsystem` ; affichage à l'écran seulement si `Nettoyeur.AfficherScore 1`.
- Comportement existant inchangé : nettoyage (E), Grab, Pull, Lancer et l'animation de la tache marchent comme avant (aucun fichier existant modifié).
- Journal `gameplay-cpp` (entrée T003) et `doc/notions.md` conformes à `CONVENTION.md`.

### Points ouverts pour l'orchestrateur
- Règle Masquée = 0 (provisoire) et règle Invalide = hors total : à confirmer, puis à inscrire dans `decisions.md` si validées.
- `ReduireIntensite` neutralise à 0 ; `DefinirIntensite` ne change jamais l'état (outil de test / initialisation). T004 doit passer par `ReduireIntensite`.
- Les preuves de test sont des cubes temporaires : rien à intégrer pour `editeur-contenu` dans T003 ; le placement définitif des preuves est prévu en T004.

## Fil pédagogique
- **Ce que le joueur voit :** presque rien en jeu pour l'instant. Avec la commande console `Nettoyeur.AfficherScore 1`, une ligne jaune en haut de l'écran montre le **score de détection** (100 % au départ) et la liste des preuves ; des commandes de test font bouger ce score tout de suite.
- **L'idée en mots simples :** chaque preuve est comme une note sur un bulletin, avec un coefficient : une empreinte (coefficient 7) pèse plus lourd qu'une tache (coefficient 2). Le registre est le carnet du professeur : dès qu'une note change, il recalcule la moyenne. 100 % = toutes les preuves sont encore là ; 0 % = tout est effacé.
- **Ce qu'on apprend :** un composant qui porte des données (`UEvidenceComponent`) ; un World Subsystem qui sert de registre unique ; s'inscrire au `BeginPlay`, se retirer au `EndPlay` ; `TArray` et `TWeakObjectPtr` ; un delegate `OnScoreChanged` ; des commandes console et un message de debug à l'écran ; une formule commentée et bornée (pas de division par zéro). Voir `doc/notions.md`.
- **Étapes à refaire :** 1) les enums Type et État de preuve ; 2) `UEvidenceComponent` (gravité, intensité, état, fonctions qui préviennent le registre) ; 3) `UEvidenceSubsystem` (liste des preuves + formule) ; 4) commandes `Nettoyeur.Score`, `Nettoyeur.Test*` ; 5) compiler éditeur fermé ; 6) poser deux cubes de test avec un composant Evidence et dérouler les scénarios a à k de la fiche. Détail : journal `gameplay-cpp.md`, entrée T003.
- **Pièges rencontrés :** le code a été écrit éditeur ouvert : de nouvelles classes demandent de fermer l'éditeur et de compiler avec `Build.bat` ; la QA a trouvé que **détruire** une preuve déjà nettoyée faisait **monter** le score (38,9 % → 50 %), parce qu'elle sortait aussi du total → D014 : une preuve détruite garde sa gravité dans le total (fait en T004) ; remettre « Active » une preuve neutralisée donnait un état incohérent (active à intensité 0) → évité en T004. Leçon : tester aussi ce qui se passe quand une chose disparaît.
- **Pour aller plus loin :** calcule à la main le score de trois preuves (gravités 2, 3 et 7) dont une à moitié nettoyée, puis vérifie avec les commandes `Nettoyeur.Test*`.
