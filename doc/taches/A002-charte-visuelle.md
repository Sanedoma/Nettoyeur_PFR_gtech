# A002 — Rédiger la charte visuelle avec le développeur

**Statut :** À faire (peut avancer en même temps qu'A001)
**Piste :** Art
**Agents :** orchestrateur (animation de la discussion), `blender-modelisation` (propositions et planche de test)
**Branche :** `art/A002-charte`
**Étape du GDD :** §1.2–1.3 (expérience visée, lisibilité), §12 Bloc 2 et 3 (rendu, ambiance)

## Objectif
Transformer le brouillon `doc/art/charte.md` en charte validée : style, palette, lumière, budgets, liste d'assets prioritaires. **Les décisions sont prises par le développeur**, les agents proposent.

## Travail attendu
1. L'orchestrateur pose au développeur les questions de la charte (style, palette, ambiance, références) et note ses réponses.
2. `blender-modelisation` produit une **planche de test** dans `Art/Sources/Tests/Planche_Style.blend` : 3 à 5 objets du quotidien en blockout + matériaux de couleur, éclairés selon l'ambiance proposée, avec capture du viewport. Objectif : voir la palette et la lisibilité d'une tache sur un sol, pas produire des assets finaux.
3. Mise à jour de `doc/art/charte.md` (crochets remplacés par les valeurs choisies) et de la liste des assets prioritaires avec un numéro de tâche par asset.

## Fichiers autorisés
`doc/art/charte.md`, `Art/Sources/Tests/`, `Art/References/` (liens ou images libres de droits).

## Critères d'acceptation
- [ ] Chaque section de la charte est remplie et **validée par le développeur** (mention « validé le … »).
- [ ] La planche de test existe, avec capture, et montre qu'une tache de sang reste lisible sur le sol choisi.
- [ ] Les budgets sont fixés (plus de crochets).
- [ ] La liste des assets prioritaires est ordonnée et chaque asset a une tâche `A00X` prévue.
- [ ] Journal conforme à `doc/CONVENTION.md`.
