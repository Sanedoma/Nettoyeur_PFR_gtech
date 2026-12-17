# J001 — Jalon : tache de sang animée, nettoyable (Blender → Unreal par MCP)

**Statut :** ✅ Validé par le développeur (confirmé le 2026-12-14, à la clôture du Sprint 1), après QA (2026-11-16, voir `doc/agents/qa.md` § QA J001). Mergé avec la chaîne D011.
**Pistes :** Art + Code + Intégration
**Agents :** `blender-modelisation` (mesh + textures + aperçu animé dans Blender) ‖ `gameplay-cpp` (animation de la progression) → `editeur-contenu` + `rendu` (import, matériau, Blueprint, niveau, **par MCP Unreal**) → `qa` → orchestrateur (compte rendu)
**Branche :** `tache/J001-tache-de-sang`, créée depuis `tache/T002-lancer-objet` (et non `master`) : l'éditeur ouvert et la DLL compilée correspondent à T002 ; T002 est en pause et sera mergée avant J001.
**Étape du GDD :** §5.3 « Sang statique — flaque sur carrelage — nettoyage », §6 nettoyage partiel (§ « Un nettoyage partiel doit être possible »), étape 6 du plan (diminuer l'intensité progressivement, neutraliser à zéro).

## Objectif
1. Remplacer le cube de test de `BP_PreuveNettoyable` par une **vraie tache de sang** modélisée et texturée dans Blender.
2. Rendre la **progression du nettoyage visible et animée** : à chaque essuyage (E), la tache s'efface progressivement (fondu animé sur ~0,4 s), des bords vers le centre, au lieu de rester identique puis disparaître d'un coup.
3. Produire le **compte rendu du jalon** : présentation de la feature (lien GDD), captures des prompts et de Blender, captures de l'intégration Unreal par MCP.

## Principe technique (décidé par l'orchestrateur)
- **Blender** fournit : le mesh `SM_TacheSang` (flaque + gouttes satellites, quasi plate), `T_TacheSang_BC`, `T_TacheSang_ORM` (sang humide = rugosité faible) et un **masque d'effacement** `T_TacheSang_Masque` (niveaux de gris : 0 = s'efface en premier — gouttes et bords —, 1 = s'efface en dernier — cœur de la flaque — avec du bruit pour un bord irrégulier). Dans Blender, un matériau d'aperçu utilise ce masque avec une valeur « Progression » **animée 0 → 1 sur la timeline** pour montrer l'effet (captures).
- **Unreal** : matériau `M_TacheSang` (Masked) avec un paramètre scalaire `Progression` : pixel visible si `Masque > Progression` (avec une petite bande assombrie/plus mate au bord = sang en cours d'essuyage). `MI_TacheSang` en instance.
- **C++** : `APreuveNettoyable` anime ce paramètre : la valeur affichée rejoint `ProgressionNettoyage` en douceur (durée réglable), via un `UMaterialInstanceDynamic`. La preuve n'est masquée qu'**à la fin** de l'animation du dernier essuyage. État (`ProgressionNettoyage`) et apparence (paramètre matériau) restent séparés (GDD §5.2).

## Travail attendu
### `blender-modelisation` (piste art, en parallèle du C++)
1. Arborescence `Art/` du pipeline si absente (`doc/art/pipeline.md` §2).
2. `Art/Sources/Props/SM_TacheSang.blend` : flaque ~0,60 × 0,45 m + 4 à 8 gouttes satellites, épaisseur ≤ 3 mm, pivot au centre de la base (Z = 0), avant −Y, ≤ 2 000 triangles, UV0 propre couvrant la tache. Pas de collision `UCX_` (la preuve n'est pas physique) — à justifier.
3. Textures 1024² dans `Art/Textures/` : `T_TacheSang_BC.png`, `T_TacheSang_ORM.png`, `T_TacheSang_Masque.png` (8 bits, niveaux de gris).
4. Matériau d'aperçu Blender `MI_TacheSang` + valeur Progression animée (images 1 → 60 à 30 i/s) ; captures du viewport aux étapes 0 / 0,25 / 0,5 / 0,75 / 1.
5. Export `Art/Export/Props/SM_TacheSang.fbx` (préréglage `Nettoyeur_SM`).
6. **Captures** (PNG) dans `doc/jalons/J001/captures/blender/`, numérotées dans l'ordre du travail (forme de base, gouttes, UV, textures, matériau, animation, export).

### `gameplay-cpp`
1. `APreuveNettoyable` : `NomParametreProgression` (FName, défaut `Progression`), `DureeAnimationEssuyage` (défaut 0,4 s, ClampMin 0), `ProgressionAffichee` ; MID créé au BeginPlay sur `MeshPreuve` (slot 0) ; Tick activé seulement pendant l'animation ; masquage + collision coupée à la fin de l'animation quand la preuve est nettoyée. Sans paramètre dans le matériau (cube actuel) : comportement identique à aujourd'hui, sans erreur.
2. Ne pas casser : +0.25 par essuyage, `EstNettoyee()`, delegate du composant de nettoyage, prompt.
3. **État (2026-11-16) :** code + doc faits (`doc/agents/gameplay-cpp.md` § J001, contrat matériau en §4) ; **compilation en attente** (éditeur ouvert, `UPROPERTY` ajoutées → fermer l'éditeur puis Build.bat) ; non testé en jeu.

### `editeur-contenu` + `rendu` (par MCP Unreal, après la compilation)
1. Importer le FBX et les 3 textures (`Content/Nettoyeur/Props/`, `Content/Nettoyeur/Materiaux/`), réglages du pipeline §8 (ORM et Masque : sRGB décoché, compression Masks / Grayscale).
2. `M_TacheSang` + `MI_TacheSang` (agent `rendu`).
3. `BP_TacheSang` : enfant de `BP_PreuveNettoyable` (ou d'`APreuveNettoyable`), mesh `SM_TacheSang`, matériau `MI_TacheSang`, collision réglée pour être visée par le sweep (canal Visibility).
4. Placer 1 à 2 taches dans `Lvl_FirstPerson`, au sol, à portée.
5. **Captures** Unreal (`ue_screenshot` + captures de l'éditeur) dans `doc/jalons/J001/captures/unreal/` : import, textures, graphe du matériau, Blueprint, placement, puis en jeu 0 / 25 / 50 / 75 / 100 %.
6. Chaque action MCP retraduite en clics humains (CONVENTION).
7. **État `editeur-contenu` (2026-11-16) :** points 1, 3 (sauf le matériau), 4 et les captures d'intégration faits par MCP et enregistrés (aucun commit) — `SM_TacheSang`, 3 textures, `BP_TacheSang` (enfant de `BP_PreuveNettoyable`, échelle 1, collision *Custom* Query Only / Visibility = Block, matériau **provisoire `M_Tache`**), `BP_TacheSang_1` (150, 0, 210,1) et `BP_TacheSang_2` (−60, −150, 210,1, lacet 35°) ; 10 captures `captures/unreal/01–10`. Détail et tableau MCP → manuel : `doc/agents/editeur-contenu.md` § J001. **Reste pour `rendu`** : `M_TacheSang` / `MI_TacheSang`, à poser sur **`BP_TacheSang` → MeshPreuve → Élément 0** (surcharge du Blueprint) ; captures du graphe matériau et en jeu 0/25/50/75/100 % (après `rendu`). Non testé en jeu.

8. **État `rendu` (2026-11-16) :** `M_TacheSang` (Masked, Clip 0,5, `Progression` défaut 0, bande de bord 0,04 assombrie ×0,35 / rugosité 0,85) et `MI_TacheSang` (aucune surcharge) créés par MCP et enregistrés ; `BP_TacheSang` → MeshPreuve → Élément 0 = **`MI_TacheSang`** ; les 2 acteurs l'affichent. Testé dans l'éditeur (MI à 0/0,25/0,5/0,75/1 : 0 pixel à 1), en Simuler (`Essuyer()` : MID animé en 0,41 s, masquage + collision coupée à la fin) et en PIE (visée réelle → prompt, 4 × `TenterNettoyage()` → barre, effacement, disparition). Captures `captures/unreal/11–27`. Détail : `doc/agents/rendu.md` § J001. **Prêt pour QA.** Points ouverts : touche E réelle non simulée ; « MISSION TERMINÉE ! » s'affiche dès la 1re tache nettoyée (hors périmètre) ; bande de bord peu visible sous la lumière orange.

## Fichiers autorisés
`Art/**` (TacheSang uniquement + `.gitkeep`), `Source/Nettoyeur/PreuveNettoyable.h/.cpp`, `Content/Nettoyeur/Props/SM_TacheSang*`, `Content/Nettoyeur/Materiaux/{M_TacheSang,MI_TacheSang,T_TacheSang_*}`, `Content/Nettoyeur/Preuves/BP_TacheSang`, acteurs ajoutés dans `Lvl_FirstPerson`, `doc/jalons/J001/**`, journaux des agents, `doc/notions.md` (**seul `gameplay-cpp` l'édite pendant la phase parallèle** ; les autres listent leurs notions dans leur journal, l'orchestrateur les reporte).

## Critères d'acceptation
- [x] Dans Blender : mesh, UV, textures et aperçu animé conformes ; budgets respectés (valeurs notées). — `blender-modelisation`, 2026-11-16 : 0,600 × 0,450 × 0,0028 m, 1 488 triangles, 3 textures 1024², 1 matériau ; piste Blender **Prête pour import** (détail : `doc/agents/blender-modelisation.md`).
- [x] Le FBX s'importe à la bonne taille (≈ 60 × 45 cm), à plat, orientée correctement. — `editeur-contenu`, 2026-11-16 : Approx Size 60,0 × 45,0 × 0,28 cm, 1 488 triangles, 1 UV, Nanite non, pivot au centre de la base (Z 0 → 0,28) ; collision simple = boîte 60 × 45 × 2 cm (visée simulée 93/93) ; captures `captures/unreal/01–03`.
- [x] En jeu, viser la tache affiche « E : Nettoyer » + barre. — `rendu`, 2026-11-16 : PIE, visée réelle (sweep) orientée par MCP → focus `BP_TacheSang_1`, prompt affiché (capture 23) ; la barre avance à chaque nettoyage (24–26).
- [x] Chaque E fait s'effacer visiblement la tache en ~0,4 s (25 %, 50 %, 75 %), des bords vers le centre ; au 4e, elle disparaît totalement à la fin de l'animation et ne bloque plus la visée. — `rendu`, 2026-11-16 : vérifié par `TenterNettoyage()` (la fonction de E) et `Essuyer()`, **pas avec la touche E au clavier** ; fondu mesuré 0,41–0,44 s ; au 4e : caché, No Collision, focus/rayon passent au sol (19–22, 24–27). À confirmer au clavier par `qa`.
  - `qa`, 2026-11-16 : confirmé en PIE (relevé image par image) : fondu à vitesse constante 0,4 s (0,2083 à +0,333 s), 2 appuis rapides sans saut (fin ≤ 0,4 s après le dernier), 5e appui pendant le dernier fondu sans effet, masquage + collision coupée à la fin, focus → sol, l'autre tache n'est pas affectée. **Touche E au clavier : à faire par le développeur.**
- [x] `BP_PreuveNettoyable` (cube) se comporte comme avant. — `qa`, 2026-11-16 : PIE, focus réel sur le cube, 4 × `TenterNettoyage()` → 0,25/0,5/0,75 sans changement d'aspect, au 4e caché + collision coupée **immédiatement** ; pas de MID créé (matériau `M_Tache` conservé), Tick jamais allumé ; 5e appui sans effet.
- [x] Compilation sans avertissement. — `qa`, 2026-11-16 : compilation de l'orchestrateur (éditeur fermé, Build.bat) relue dans le log UBT : `Result: Succeeded`, UHT `-WarningsAsErrors` OK, 0 ligne `warning`/`error` ; aucun message `PreuveNettoyable` dans l'Output Log pendant le PIE.
- [ ] Captures présentes et légendées ; compte rendu `doc/jalons/J001/compte-rendu.md` complet (feature + lien GDD, prompts, Blender, intégration MCP Unreal, résultat en jeu, difficultés).

## Fil pédagogique
- **Ce que le joueur voit :** à la place du carré gris, une vraie flaque de sang rouge sombre avec des gouttes autour. À chaque appui sur E, elle s'efface en un peu moins d'une demi-seconde, des gouttes et des bords vers le centre ; au 4e appui, elle disparaît complètement.
- **L'idée en mots simples :** imagine une carte à gratter à l'envers. Une image en noir et blanc (le masque) dit à chaque point de la tache « à quel moment tu disparais » : les bords tôt, le centre tard. Le jeu fait monter un curseur de 0 à 1 et efface tout ce qui est en dessous. Le curseur glisse doucement au lieu de sauter, comme dans un dessin animé.
- **Ce qu'on apprend :** modéliser un objet plat dans Blender, déplier ses UV, fabriquer des textures (couleur, ORM, masque) ; couleur (sRGB) contre donnée (Non-couleur) ; exporter en FBX et importer dans Unreal ; un matériau Masked avec un paramètre ; le Sampler Type ; Material Instance et matériau dynamique (MID) ; un Tick allumé seulement pendant l'animation ; le z-fighting ; Git LFS pour les gros fichiers. Voir `doc/notions.md` (sections Blender et 3D, Rendu, Outils).
- **Étapes à refaire :** 1) Blender : flaque + gouttes, UV, 3 textures, aperçu animé, export FBX ; 2) Unreal : import (ORM et masque avec sRGB décoché) ; 3) `M_TacheSang` (paramètre `Progression`) et `MI_TacheSang` ; 4) `BP_TacheSang`, enfant de `BP_PreuveNettoyable` ; 5) C++ : le MID et l'animation dans `APreuveNettoyable` ; 6) poser deux taches 1 mm au-dessus du sol. Détail : journaux `blender-modelisation.md`, `editeur-contenu.md`, `rendu.md`, `gameplay-cpp.md`, entrée J001.
- **Pièges rencontrés :** la première compilation du matériau a échoué (tache en damier gris) : le Sampler Type du masque était « Grayscale » au lieu de « Linear Grayscale » → corriger le réglage ; le premier masque effaçait la moitié de la tache dès le premier coup, et la couleur était trop sombre → textures refaites après contrôle à l'œil ; une flaque exactement au niveau du sol scintille (z-fighting) → 1 mm plus haut ; les règles Git LFS des `.blend`, `.fbx` et `.png` n'étaient pas encore commitées → les commiter d'abord, sinon les gros fichiers partent dans Git normal.
- **Pour aller plus loin :** règle `Duree Animation Essuyage` à 1,5 s pour voir l'effacement au ralenti ; ou peins un autre masque pour que la tache s'efface du centre vers les bords.
