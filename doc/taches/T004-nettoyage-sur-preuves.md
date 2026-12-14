# T004 — Brancher le nettoyage existant sur l'intensité des preuves

**Statut :** À faire (dépend de T003)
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
- [ ] Au lancement, le score de détection est de 100 % (toutes les preuves intactes).
- [ ] Essuyer une preuve de gravité 2 une fois (sur deux preuves 2 et 7) fait baisser le score de la bonne valeur (calcul attendu écrit dans le rapport QA).
- [ ] Une preuve totalement nettoyée est Neutralisée, ne compte plus, et disparaît visuellement.
- [ ] Le widget affiche toujours la progression 0.25 → 1.0.
- [ ] Nettoyer les deux preuves → score 0 %.
- [ ] Grab, Pull, Lancer inchangés.
- [ ] Journal conforme.

## Hérité de T001 et J001 (orchestrateur, 2026-12-08)
- Branche créée depuis `tache/T003-preuves-score` (D011).
- Remarques QA T001 : la barre du prompt n'est jamais remise à 0 en passant à une deuxième preuve ; un acteur [Wipe] qui n'est pas une `APreuveNettoyable` affiche le prompt sans effet ; la progression 1.0 peut être diffusée deux fois. À corriger ici.
- J001 : `Essuyer()` change l'état immédiatement puis anime l'apparence ; la preuve est cachée à la fin de l'animation. Garder cet ordre (donnée d'abord) en passant par `UEvidenceComponent` ; `BP_TacheSang` (enfant de `BP_PreuveNettoyable`) doit hériter du réglage gravité 2.
- Dette n° 15 restante : Clamp sur propriété non éditable de `PreuveNettoyable.h`, includes du `.h` du personnage.
- Le « Mission terminée » Blueprint reste jusqu'à T005, qui le retire : ne pas le corriger ici.

## Ajout de l'orchestrateur après T003 (2026-12-08)
- **D014** : une preuve détruite garde sa gravité dans le total maximal (elle compte 0 au numérateur). Modifier `UEvidenceSubsystem` en conséquence (ex. cumul `TotalGraviteRetiree` des preuves détruites hors Invalide, ou total figé à l'enregistrement) et ajouter le test « sang neutralisé + empreinte à 0,5 → 38,9 % ; détruire le sang → toujours 38,9 % ».
- Remarque QA T003 : remettre en Active une preuve neutralisée donne Active à intensité 0 ; `Essuyer()` ne doit pas produire ce cas.
