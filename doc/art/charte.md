# Charte visuelle — NETTOYEUR

> **Brouillon — à compléter avec le développeur dans la tâche A002.** Les valeurs entre crochets sont des propositions de départ ; tant que A002 n'est pas validée, les agents les appliquent mais signalent tout cas où elles posent problème.
> Les choix artistiques appartiennent au **développeur** : les agents proposent, il décide.

## 1. Intention

- Ambiance : appartement ordinaire, crédible, après un crime — tension, silence, détails du quotidien. (GDD §1.2 : lisibilité des systèmes avant le spectaculaire.)
- Style : **[réaliste stylisé — formes simples et lisibles, matériaux crédibles, pas de photoréalisme]** — à confirmer.
- Priorité absolue : **lisibilité des traces**. Le joueur doit distinguer sans hésiter une tache, un objet déplacé, un objet compromettant. Les décors restent plus neutres que les preuves.

## 2. Palette

- Décor : **[tons neutres désaturés — gris chauds, beiges, bois moyens]** — à choisir.
- Preuves : couleurs plus saturées ou plus contrastées que le décor (sang rouge sombre lisible, empreintes visibles en mode UV).
- Lumière : **[intérieur nuit, éclairage artificiel chaud + lumière extérieure froide]** — à confirmer.

## 3. Budgets techniques

| Catégorie | Triangles max | Textures | Matériaux max |
|---|---|---|---|
| Petit objet (couteau, éponge, vase) | [2 000] | [1024²] | 1 |
| Objet moyen (seau, chaise, lampe) | [5 000] | [1024²] | 1–2 |
| Meuble (table, armoire, canapé) | [15 000] | [2048²] | 2 |
| Pièce d'architecture modulaire | [1 000] | textures répétées [1024²] | 1 |
| Bras FPS | [10 000] | [2048²] | 1–2 |
| Proxy du corps | [8 000] | [1024²] | 1 |

Ces budgets laissent de la marge sur le PC du développeur (RTX 3050 Ti 4 Go). Ils seront revus avec les mesures de performance du Bloc 2 (GDD §12, semaine 6).

## 4. Niveau de détail par étape du GDD

| Étape | Niveau visuel attendu |
|---|---|
| Version A — prototype | **Blockout** : formes justes, tailles justes, matériaux gris ou couleur unie |
| Version B — démo verticale | Objets finaux texturés pour l'appartement, bras FPS animés |
| Versions C et D | Variantes, objets supplémentaires (van, textiles, vitres…) |

## 5. Références

_(à remplir avec le développeur : images, jeux de référence, planches d'ambiance — chemins sous `Art/References/`, non versionnés en LFS si ce sont des images trouvées sur le web, ou liens)_

## 6. Liste des assets prioritaires

| Asset | Usage gameplay | Étape | Tâche |
|---|---|---|---|
| Objet test (seau) | Test du pipeline, objet Pull | A | A001 |
| Kit appartement 3 pièces (murs, sols, portes, fenêtres) | Niveau de la première mission | A | A003 |
| Serpillière / éponge | Outil de nettoyage | A/B | à planifier |
| Lampe UV | Outil de détection | B | à planifier |
| Sac / contenant | Dissimulation | A | à planifier |
| Proxy du corps | Objet compromettant, traîne | A | à planifier |
| Chaise, table, armoire | Objets déplaçables, cachette | A/B | à planifier |
| Bras FPS + animations (essuyer, saisir, lancer) | Retour visuel des actions | B | à planifier |
