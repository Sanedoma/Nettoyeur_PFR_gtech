# Organisation en sprints

> Tenu par l'orchestrateur. En place depuis le 2026-12-09 (D023). Remplace l'ordre « tâche après tâche » de `doc/feuille-de-route.md` : la feuille de route reste le **backlog produit** (tout ce que le jeu fera un jour) ; les sprints disent **ce qu'on fait maintenant et dans quel ordre**.

## 1. Le principe
Un **sprint** est une période de travail qui a :
1. **Un objectif** en une phrase (ex. « jouer une mission complète dans la maison »).
2. **Un backlog de sprint** : la liste des tâches (`T0XX` code, `A0XX` art), chacune avec sa fiche dans `doc/taches/`.
3. **Une définition de « terminé »** : à la fin, on produit un **exécutable Windows jouable** (`.exe`), testé par le développeur, et on publie une **release GitHub** du sprint (D041) : tag `sprint-XX` sur `master` après les merges, notes de version (contenu du sprint, contrôles, limites connues) et l'exécutable Shipping zippé en pièce jointe.
4. **Un journal** : ce qui a été fait, chaque jour où ça avance, et ce qui a changé de plan.
5. **Une rétrospective** : ce qui a marché, ce qui a coincé, ce qu'on change au sprint suivant.

Les règles de `CLAUDE.md` ne changent pas : une tâche code active à la fois, fiche → branche → agent → journal → QA → validation humaine → merge.

## 2. Fichiers
| Fichier | Rôle |
|---|---|
| `doc/sprints/README.md` | Ce mode d'emploi |
| `doc/sprints/sprint-XX-<nom>.md` | Un sprint : objectif, périmètre, backlog, suivi, journal, rétrospective |
| `doc/feuille-de-route.md` | Backlog produit (tout le jeu), découpé en sprints au fur et à mesure |
| `doc/taches/T0XX-*.md` | Fiche détaillée d'une tâche (écrite quand la tâche démarre) |
| `doc/00_etat-projet.md` | Ce qui existe **réellement** (fait foi) |

## 3. Statuts d'une tâche dans le tableau de suivi
`À faire` → `En cours` → `Prêt pour QA` → `Validé QA` → `✅ Validé` (par le développeur) → `Mergé`. Une tâche renvoyée par QA repasse `En cours` avec la liste des problèmes.

## 4. Fil pédagogique (pour le futur cours)
Le projet servira plus tard à écrire une **série de tutoriels pour un enfant de 12 ans**. Le cours lui-même ne sera pas publié sur GitHub ; ses brouillons locaux vont dans le dossier `cours/` à la racine, ignoré par Git. Pour pouvoir l'écrire sans tout redécouvrir, **chaque fiche de tâche se termine par une section « Fil pédagogique »**, remplie par l'orchestrateur à la validation :

```markdown
## Fil pédagogique
- **Ce que le joueur voit :** (une phrase, ce qui a changé dans le jeu)
- **L'idée en mots simples :** (explication pour un enfant de 12 ans, avec une comparaison de la vie courante)
- **Ce qu'on apprend :** (notions Unreal / C++ / Blender, avec un lien vers `doc/notions.md`)
- **Étapes à refaire :** (la suite minimale de gestes pour reproduire la fonctionnalité, en renvoyant aux journaux)
- **Pièges rencontrés :** (erreurs réelles et comment on les a résolues — c'est souvent la partie la plus utile)
- **Pour aller plus loin :** (petit défi à proposer à l'élève)
```

Chaque sprint a aussi une section « Leçon du sprint » qui raconte en quelques lignes ce que le sprint a construit, dans l'ordre où un débutant devrait l'apprendre.
