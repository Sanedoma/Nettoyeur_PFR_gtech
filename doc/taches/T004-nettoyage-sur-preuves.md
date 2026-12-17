# T004 — Brancher le nettoyage existant sur l'intensité des preuves

**Statut :** ✅ Validé par le développeur (2026-12-08). Merge dans l'ordre D011.
**Agents :** `gameplay-cpp`, puis `editeur-contenu`
**Branche :** `tache/T004-nettoyage-preuves`
**Étape du GDD :** §11 étape 6, §6.3, §5.2 (séparer état et apparence)

## Objectif
Nettoyer une tache fait **réellement** baisser le score de détection, sans casser la mécanique de nettoyage qui fonctionne déjà.

## Travail attendu
### `gameplay-cpp`
1. `APreuveNettoyable` reçoit un `UEvidenceComponent` (type Sang par défaut, gravité réglable).
2. `Essuyer()` réduit l'intensité de la preuve de `ProgressionParEssuyage` ; `ProgressionNettoyage` devient une valeur dérivée (1 − intensité) pour rester compatible avec le widget actuel.
3. À intensité 0 : état **Neutralisée** (donnée), puis l'apparence suit (cacher le mesh) — l'ordre « donnée d'abord, visuel ensuite » est documenté.
4. Le delegate `OnProgressionNettoyageChanged` continue d'être émis avec les mêmes valeurs.

### `editeur-contenu`
1. Régler `BP_PreuveNettoyable` : gravité **2** (sang, GDD §5.4).
2. Placer dans `Lvl_FirstPerson` deux preuves de gravités différentes (ex. 2 et 7) pour tester le score.

## Fichiers / assets autorisés
`PreuveNettoyable.h/.cpp`, `ComposantNettoyage.h/.cpp` (si besoin), `BP_PreuveNettoyable`, `Lvl_FirstPerson`.

## Critères d'acceptation
- [x] Au lancement, le score de détection est de 100 % (toutes les preuves intactes). — QA : 100,0 % (2 sessions, 3 lancements)
- [x] Essuyer une preuve de gravité 2 une fois (sur deux preuves 2 et 7) fait baisser le score de la bonne valeur (calcul attendu écrit dans le rapport QA). — QA : 100 × (1,5 + 7) / 9 = 94,4 % ; avec 2 + 2 + 7 : 95,5 %
- [x] Une preuve totalement nettoyée est Neutralisée, ne compte plus, et disparaît visuellement. — QA : 77,8 %, Neutralisee, cachée et collision coupée après le fondu
- [x] Le widget affiche toujours la progression 0.25 → 1.0. — QA : barre 0,25 / 0,5 / 0,75, puis masquée au 4e (comportement voulu de la correction, la valeur 1.0 est écrite dans la barre masquée)
- [x] Nettoyer les deux preuves → score 0 %. — QA session 1 : 58,3 / 38,9 / 19,4 / 0,0 %
- [x] Grab, Pull, Lancer inchangés. — QA : Pull testé en jeu ; Grab et Lancer **non testables par MCP** (objet à 17,9 m du joueur), code `InteractionComponent.*` inchangé depuis T003 → à confirmer par le développeur (procédure du rapport)
- [x] Journal conforme. — QA : conforme ; mise à jour mineure demandée à l'orchestrateur (mentions « non compilé » périmées)

## Hérité de T001 et J001 (orchestrateur, 2026-12-08)
- Branche créée depuis `tache/T003-preuves-score` (D011).
- Remarques QA T001 : la barre du prompt n'est jamais remise à 0 en passant à une deuxième preuve ; un acteur [Wipe] qui n'est pas une `APreuveNettoyable` affiche le prompt sans effet ; la progression 1.0 peut être diffusée deux fois. À corriger ici.
- J001 : `Essuyer()` change l'état immédiatement puis anime l'apparence ; la preuve est cachée à la fin de l'animation. Garder cet ordre (donnée d'abord) en passant par `UEvidenceComponent` ; `BP_TacheSang` (enfant de `BP_PreuveNettoyable`) doit hériter du réglage gravité 2.
- Dette n° 15 restante : Clamp sur propriété non éditable de `PreuveNettoyable.h`, includes du `.h` du personnage.
- Le « Mission terminée » Blueprint reste jusqu'à T005, qui le retire : ne pas le corriger ici.

## Ajout de l'orchestrateur après T003 (2026-12-08)
- **D014** : une preuve détruite garde sa gravité dans le total maximal (elle compte 0 au numérateur). Modifier `UEvidenceSubsystem` en conséquence (ex. cumul `TotalGraviteRetiree` des preuves détruites hors Invalide, ou total figé à l'enregistrement) et ajouter le test « sang neutralisé + empreinte à 0,5 → 38,9 % ; détruire le sang → toujours 38,9 % ».
- Remarque QA T003 : remettre en Active une preuve neutralisée donne Active à intensité 0 ; `Essuyer()` ne doit pas produire ce cas.

## Réalisé par `gameplay-cpp` (2026-12-08)
Détail et explications : `doc/agents/gameplay-cpp.md`, entrée T004.

**Fichiers modifiés** (périmètre de la fiche + corrections héritées demandées par l'orchestrateur) : `PreuveNettoyable.h/.cpp`, `ComposantNettoyage.h/.cpp`, `WidgetInteraction.h/.cpp` (corrections QA T001), `Evidence/EvidenceComponent.h/.cpp` et `Evidence/EvidenceSubsystem.h/.cpp` (D014), `PersonnageNettoyeur.h` (dette n° 15). Aucun `.uasset` modifié. `Nettoyeur.Build.cs` inchangé.

**Résumé des choix :**
1. `APreuveNettoyable` crée en C++ un composant `ComposantPreuve` (`UEvidenceComponent`) : Type **Sang**, Gravite **2**, NomAffiche « Tache de sang » (tout réglable). `ProgressionNettoyage` (variable) est **supprimée** et remplacée par `GetProgressionNettoyage()` = 1 − intensité (BlueprintPure) : une seule source de vérité. Aucun Blueprint ne lisait la variable (vérifié dans les assets).
2. `Essuyer()` = `ComposantPreuve->ReduireIntensite(ProgressionParEssuyage)` seulement. L'apparence s'abonne à `OnEvidenceChanged` : **toute** modification de la preuve (E, commandes `Nettoyeur.Test*`, Blueprint) anime le paramètre `Progression` (0,4 s) ; à la fin de l'animation, si la preuve est **Neutralisée**, l'acteur est caché et sa collision coupée ; si elle redevient non neutralisée (commande de test), il réapparaît.
3. Règle unique `UComposantNettoyage::TrouverPreuveEssuyable(Cible)` : profil Wipe **et** `APreuveNettoyable` **et** `PeutEtreEssuyee()` (état Active et intensité > 0). Utilisée par l'appui sur E **et** par le prompt : « E : Nettoyer » et la barre ne s'affichent que si l'appui aura un effet. Un acteur [Wipe] non nettoyable, une preuve neutralisée / masquée / invalide ou Active à intensité 0 ne proposent plus « Nettoyer ».
4. La barre du prompt est remise, à chaque changement de visée, à la progression de la nouvelle cible (0 si aucune).
5. `OnProgressionNettoyageChanged` n'est diffusé que si la progression a changé : mêmes valeurs 0.25 / 0.5 / 0.75 / 1.0, plus de 1.0 en double.
6. D014 : `UEvidenceSubsystem` cumule `GraviteRetiree` (gravité des preuves détruites en cours de partie, `EEndPlayReason::Destroyed`, Invalide exclue) et l'ajoute au total. `Nettoyeur.Score` affiche « Total maximal = … dont gravite retiree = … (n preuve(s) detruite(s)) ».
7. Petite tolérance dans `ReduireIntensite` : un reste ≤ 0,0001 compte comme 0 (sinon un pas de 0,1 laisserait un 11e essuyage nécessaire).
8. Dette n° 15 : le Clamp de `ProgressionNettoyage` était déjà retiré (J001) et la variable n'existe plus ; `PersonnageNettoyeur.h` utilise des déclarations anticipées au lieu de deux `#include`.
9. « Mission terminée » (Blueprint du personnage) : non corrigé (T007). Il reçoit toujours les mêmes valeurs ; il s'affiche donc toujours au 4e essuyage de la **première** preuve (comportement connu, dette n° 14) — il ne casse pas.

## À faire par `editeur-contenu` (après compilation, éditeur rouvert)
Aucun conflit de nom : ni `BP_PreuveNettoyable` ni `BP_TacheSang` n'ont de composant Evidence ajouté à la main (vérifié dans les assets : seuls `MeshPreuve` et `ProfilInteractions`). Le nouveau composant s'appelle **`ComposantPreuve`** et apparaît comme composant **hérité** (non supprimable) dans les deux Blueprints.

1. **`BP_PreuveNettoyable`** (`Content/Nettoyeur/Preuves`) : ouvrir, panneau **Composants** → sélectionner **ComposantPreuve** → **Détails** → catégorie **Preuve** : vérifier `Type` = Sang, `Gravite` = **2**, `Intensite` = 1, `Etat` = Active (valeurs venues du C++, rien à changer normalement). **Compiler**, **Enregistrer** (pour que l'asset soit resauvé avec le nouveau composant).
2. **`BP_TacheSang`** : même vérification ; `Gravite` doit afficher **2** **sans** flèche jaune « réinitialiser » (= hérité, pas surchargé). Compiler, enregistrer.
3. **Instances dans `Lvl_FirstPerson`** (il y a aujourd'hui `BP_PreuveNettoyable` (cube), `BP_TacheSang_1`, `BP_TacheSang_2`) : facultatif, `Nom Affiche` par instance (ex. « Tache salon », « Tache couloir ») en sélectionnant l'acteur dans l'Organiseur → Détails → composant **ComposantPreuve** → `Nom Affiche`.
4. **Preuve de gravité 7 pour le test** : sur l'instance du **cube** `BP_PreuveNettoyable` placée dans `Lvl_FirstPerson` → composant **ComposantPreuve** → `Type` = **Empreinte**, `Nom Affiche` = « Empreinte (test) », `Gravite` = **7**. Avantage : le cube est déjà essuyable (E, disparition immédiate au 4e appui car son matériau n'a pas `Progression`), ce qui permet le critère « nettoyer les deux preuves → 0 % ». Sauvegarder le niveau.
5. **Ne pas** ajouter de composant Evidence à la main dans un Blueprint enfant de `PreuveNettoyable` (doublon → la preuve compterait deux fois).
6. Si l'on veut **exactement** deux preuves (2 et 7) dans le niveau : déplacer `BP_TacheSang_2` dans un autre niveau de test ou la supprimer du niveau **après accord du développeur** ; sinon `qa` l'exclut en PIE avec `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` (voir ci-dessous).

## Réalisé par `editeur-contenu` (2026-12-08)
Détail : `doc/agents/editeur-contenu.md`, entrée T004.
- [x] Étape 0 : `BP_FirstPersonCharacter`, `WBP_Interaction`, `BP_PreuveNettoyable`, `BP_TacheSang` compilent sans erreur ni avertissement avec la nouvelle DLL. Aucun Blueprint ne lisait la variable supprimée `ProgressionNettoyage` (seuls le delegate `OnProgressionNettoyageChanged` et l'événement `RecevoirProgressionNettoyage` de `BP_FirstPersonCharacter` portent ce nom).
- [x] 1. `BP_PreuveNettoyable` → `ComposantPreuve` : Sang / « Tache de sang » / Gravite 2 / Intensite 1 / Active (valeurs C++, rien changé). Asset **non resauvé** (inchangé : un composant C++ sans surcharge n'a rien à stocker dans le Blueprint).
- [x] 2. `BP_TacheSang` : mêmes valeurs, **héritées** (aucune surcharge). Non resauvé.
- [x] 3. `Nom Affiche` par tache : non fait (facultatif, inutile : `Nettoyeur.Score` et les commandes de test utilisent le nom d'acteur `BP_TacheSang_1` / `_2`).
- [x] 4. Cube `BP_PreuveNettoyable` placé (−40, 220, 210) : surcharges d'instance Type **Empreinte**, Nom Affiche **« Empreinte (test) »**, Gravite **7** (Intensite 1, Active). Enregistré.
- [x] 5. Aucun composant Evidence ajouté à la main.
- [x] 6. `BP_TacheSang_2` laissée dans le niveau (Sang, 2) : configuration au lancement 2 + 2 + 7 = **11** ; pour 2 + 7 = 9, `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` en PIE.

**Fichier modifié :** `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/4K/88L837GP1UXR8WCQRFDYHE.uasset` (acteur du cube, LFS). Aucun autre `.uasset`.

## À vérifier par qa

### 0. Compilation
1. Fermer l'éditeur Unreal (ajout/retrait d'`UPROPERTY`/`UFUNCTION` : Live Coding ne suffit pas).
2. PowerShell : `& "C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat" NettoyeurEditor Win64 Development -Project="C:/Users/ouz_s/Documents/Unreal Projects/Nettoyeur_PFR_gtech/Nettoyeur.uproject" -WaitMutex`
3. Attendu : `Result: Succeeded`, 0 erreur, **aucun nouvel avertissement**. Rouvrir l'éditeur ; vérifier qu'aucun Blueprint n'est en erreur à l'ouverture (`BP_FirstPersonCharacter`, `WBP_Interaction`, `BP_PreuveNettoyable`, `BP_TacheSang`).
4. Puis `editeur-contenu` fait les réglages ci-dessus.

### 1. Préparation
Play (Alt+P) dans `Lvl_FirstPerson`, puis `Nettoyeur.AfficherScore 1` et `Nettoyeur.Score` (par MCP : `ue_console_command`). Relever les numéros. Notation : **[S]** = une tache de sang (gravité 2), **[E]** = le cube Empreinte (gravité 7).
Configuration de référence **2 et 7** (total 9) : si `BP_TacheSang_2` est encore dans le niveau, taper d'abord `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` (elle sort du total, n'est plus essuyable, ne propose plus « Nettoyer »).

### 2. Scénarios et valeurs attendues
| # | Action | Attendu |
|---|---|---|
| a | Lancement (+ Invalide ci-dessus) | **100,0 %** ; `Total maximal = 9.00 dont gravite retiree = 0.00` ; [S] `Gravite=2.00 Type=Sang`, [E] `Gravite=7.00 Type=Empreinte` |
| b | Viser [S] | prompt « E : Nettoyer », barre à **0** |
| c | E sur [S] (×1) | 100 × (2×0,75 + 7) / 9 = **94,4 %** ; barre 25 % ; tache effacée d'un quart en ~0,4 s |
| d | E ×2, ×3 | **88,9 %** puis **83,3 %** ; barre 50 %, 75 % |
| e | Regarder ailleurs puis viser [E] | barre remise à **0** (ne garde pas 75 %) ; revenir sur [S] → barre **75 %** |
| f | E sur [S] (4e) | **77,8 %** ; [S] `Intensite=0.00 Etat=Neutralisee` ; « E : Nettoyer » **et** la barre disparaissent **tout de suite** (correction après QA, voir §2 bis) ; la tache finit de s'effacer puis disparaît, la visée la traverse |
| g | 5e E pendant les 0,4 s du dernier fondu | rien : score inchangé, **un seul** `Progression nettoyage : 1.000000` dans le log si `bAfficherDebug` du ComposantNettoyage est coché (personnage → ComposantNettoyage → Debug) |
| h | E ×1, ×2, ×3, ×4 sur [E] (cube) | **58,3 %**, **38,9 %**, **19,4 %**, **0,0 %** ; disparition immédiate du cube au 4e |
| i | D014 (nouvelle partie, avec l'Invalide) : `Nettoyeur.TestReduire [S] 1` puis `Nettoyeur.TestIntensite [E] 0.5` | 100 × 3,5 / 9 = **38,9 %** |
| j | `Nettoyeur.TestDetruire [S]` | toujours **38,9 %** (avant T004 : 50 %) ; [S] n'est plus listée ; ligne : `Total maximal = 9.00 dont gravite retiree = 2.00 (1 preuve(s) detruite(s))` (le nombre de preuves listées inclut la tache Invalide) |
| k | Invalide détruite (nouvelle partie) : `Nettoyeur.TestEtat [E] Invalide` puis `Nettoyeur.TestDetruire [E]` | 100 % avant et après ; `gravite retiree = 0.00` mais `1 preuve(s) detruite(s)` (Invalide ne garde rien) |
| l | Arrêt de Play puis Play | compteur remis à zéro : `gravite retiree = 0.00 (0 preuve(s) detruite(s))` |
| m | Apparence suit la donnée : `Nettoyeur.TestIntensite <tache> 0.5` puis `... 1` | la tache s'efface à moitié en ~0,4 s, puis réapparaît entière en ~0,4 s |
| n | `Nettoyeur.TestEtat <tache intacte> Neutralisee` | tache cachée tout de suite, plus visable ; `Nettoyeur.TestEtat <même> Active` → réapparaît, de nouveau visable et essuyable |
| o | Preuve neutralisée par E puis `Nettoyeur.TestEtat [S] Active` (Active à intensité 0) | l'acteur redevient visable (cube visible ; tache invisible car matériau à 1) mais **pas** de « E : Nettoyer » ni de barre ; E ne fait rien |
| p | Acteur avec Wipe dans son profil mais qui n'est pas une `APreuveNettoyable` (ex. ajouter temporairement un `InteractionProfileComponent` avec Wipe à un cube du niveau, sans sauvegarder) | **pas** de ligne « E : Nettoyer » ni de barre ; les autres lignes (Saisir…) inchangées |
| q | 3 preuves (sans l'Invalide : 2, 2, 7 → total 11), 1 E sur une tache | 100 × (1,5 + 2 + 7) / 11 = **95,5 %** |
| r | Grab, Pull, Lancer sur les caisses | inchangés (régression) |
| s | « Mission terminée » (Blueprint du personnage, T007) | apparaît toujours au 4e E de la première preuve nettoyée ; pas d'erreur Blueprint (comportement connu, non corrigé ici) |

### 2 bis. Correction après QA (remarque 1) — le prompt suit la preuve visée sans bouger la visée
`UWidgetInteraction` s'abonne à `OnEvidenceChanged` de la preuve visée (et se désabonne de l'ancienne, et au `NativeDestruct`). Détail : `doc/agents/gameplay-cpp.md`, T004, « Correction après QA ». Pour chaque cas, **ne pas bouger la souris** après avoir visé.

| # | Action (visée immobile) | Attendu |
|---|---|---|
| t | Viser [S] à 75 %, E (4e) puis E de nouveau pendant le fondu | prompt « E : Nettoyer » **et** barre masqués dès le 4e appui (pas seulement à la fin du fondu) ; le 5e E ne fait rien, un seul `1.000000` dans le log (si `bAfficherDebug`) |
| u | Viser `BP_TacheSang_2` passée Invalide, puis `Nettoyeur.TestEtat BP_TacheSang_2 Active` | prompt « E : Nettoyer » et barre (à 0) **apparaissent** sans bouger ; `TestEtat … Invalide` → ils disparaissent |
| v | Viser une tache intacte, `Nettoyeur.TestIntensite <tache> 0.5` | barre à **50 %** tout de suite ; `… 1` → barre à **0** ; `… 0` → Active à intensité 0 : prompt et barre **masqués** |
| w | Viser une tache, `Nettoyeur.TestEtat <tache> Neutralisee` | prompt et barre masqués (la tache est cachée et la visée change aussi) ; `… Active` en revisant → prompt de retour |
| x | Viser [S], E ×1 (barre 25 %), regarder [E], revenir sur [S] | barre 0 sur [E], **25 %** sur [S] (comportement e inchangé) ; un E sur [S] ne fait **pas** bouger la barre quand on vise [E] ensuite (l'ancienne preuve est bien désabonnée) |
| y | Tenir une caisse (clic gauche ou R) en visant une tache, puis `Nettoyeur.TestIntensite <tache> 0.5` | prompt et barre **restent masqués** pendant la tenue ; au relâchement, barre à 50 % |
| z | Viser une tache, `Nettoyeur.TestDetruire <tache>` | pas de plantage ni d'erreur dans le log ; le prompt se recalcule au changement de visée |

**Qui écrit la barre :** le C++ du widget (remplissage + visibilité, à chaque changement de visée, de tenue ou de preuve) ; puis, après un essuyage, la fonction Blueprint `MettreAJourProgression` réécrit la **même** valeur (lue sur la même preuve). Relecture : vérifier qu'aucune autre source n'écrit `BarProgression`.

### Consignes QA (après le crash de l'éditeur du 2026-12-08)
- **Ne pas brancher de fonctions Python sur des delegates en PIE** (ex. `OnEvidenceChanged.add_callable(...)`, `OnProgressionNettoyageChanged`…) : le callable Python survit mal à l'arrêt de Play et au GC, cause probable du crash.
- **Ne pas faire de `set_editor_property` sur des composants en PIE** (ex. modifier `Intensite`/`Etat` d'un `ComposantPreuve` par Python pendant Play) : cela contourne `DefinirIntensite`/`DefinirEtat` (pas de `OnEvidenceChanged`, registre non prévenu) et touche des objets du monde PIE depuis l'éditeur.
- Pour changer une preuve en PIE, utiliser **uniquement** les commandes console `Nettoyeur.Test*` (par `ue_console_command`) ; pour lire, `Nettoyeur.Score` et le log.

### 3. Relecture
- `Essuyer()` ne produit jamais « Active à intensité 0 » (`ReduireIntensite` neutralise à ≤ 0,0001).
- Aucun Tick hors animation (`Start with Tick Enabled` décoché ; Tick éteint en fin d'animation).
- Journal `doc/agents/gameplay-cpp.md` (entrée T004) et `doc/notions.md` (3 notions ajoutées).

## Fil pédagogique
- **Ce que le joueur voit :** chaque appui sur E efface un quart de la tache **et** fait baisser le score (100 → 94,4 → 88,9 → 83,3 → 77,8 %). Au 4e appui, « E : Nettoyer » disparaît tout de suite et la tache finit de s'effacer. Quand tout est nettoyé, le score est à 0 %. La barre montre la bonne valeur quand on passe d'une tache à l'autre.
- **L'idée en mots simples :** une tache a deux faces : sa **fiche** (combien il en reste, notée dans le carnet du score) et son **dessin** à l'écran. On change d'abord la fiche, puis le dessin suit, comme le tableau d'un stade qui se met à jour après que l'arbitre a validé le but.
- **Ce qu'on apprend :** séparer l'état et l'apparence ; une valeur calculée au lieu d'une variable en double (progression = 1 − intensité) ; s'abonner aux changements d'une donnée ; une seule règle « peut-on essuyer ? » pour la touche **et** pour le prompt ; une petite tolérance pour les nombres à virgule ; un composant hérité dans un Blueprint enfant ; les surcharges d'une instance. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) ajouter `ComposantPreuve` à `APreuveNettoyable` ; 2) `Essuyer()` réduit l'intensité ; 3) l'apparence écoute `OnEvidenceChanged` ; 4) `TrouverPreuveEssuyable` pour la touche et le prompt ; 5) barre remise à la bonne valeur ; 6) D014 dans le registre ; 7) le cube du niveau devient une empreinte de gravité 7 ; 8) vérifier les scores avec `Nettoyeur.Score`. Détail : journaux `gameplay-cpp.md` et `editeur-contenu.md`, entrée T004 ; `qa.md`, QA T004.
- **Pièges rencontrés :** le prompt ne se mettait à jour qu'en bougeant la visée (pendant le dernier fondu, « E : Nettoyer » restait affiché) → le widget écoute aussi la preuve visée ; l'éditeur a planté pendant la QA à cause de fonctions Python branchées sur des événements du jeu et de valeurs modifiées directement pendant Play → on ne passe plus que par les commandes console ; à cause des arrondis, un pas de 0,1 aurait demandé 11 essuyages → tolérance de 0,0001 ; ajouter à la main un 2e composant preuve dans un Blueprint enfant ferait compter la preuve deux fois.
- **Pour aller plus loin :** règle `Progression Par Essuyage` à 0,34 pour nettoyer en 3 coups, et calcule le score attendu après chaque appui avant de tester.
