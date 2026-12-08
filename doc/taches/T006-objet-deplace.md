# T006 — Preuve « objet déplacé » (position de référence)

**Statut :** À faire (dépend de T005)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`
**Branche :** `tache/T006-objet-deplace`
**Étape du GDD :** §11 étape 4 points 4 à 8, §5.3 (objet déplacé), §5.6

## Objectif
Un objet physique devient une preuve quand il est déplacé loin de sa position d'origine, et redevient neutre quand on le remet en place : deuxième famille de preuve, qui réutilise `UEvidenceComponent` sans le dupliquer.

## Travail attendu
### `gameplay-cpp`
1. Composant `UComposantPositionReference` (`Source/Nettoyeur/Evidence/`) : mémorise la transform au `BeginPlay`, compare périodiquement (timer 0,25 s, pas de Tick) position et rotation actuelles.
2. Réglages : `ToleranceDistance` (cm, défaut 10), `DistanceMax` (cm, défaut 150 : au-delà intensité 1), `ToleranceAngle` (°, défaut 15).
3. Intensité = 0 sous la tolérance, puis croissante jusqu'à 1 à `DistanceMax` ; écrit dans le `UEvidenceComponent` du même acteur (type `ObjetDeplace`). Une intensité 0 = Neutralisée, > 0 = Active (la preuve peut se réactiver).
4. Les micro-mouvements physiques au démarrage ne créent pas de preuve.

### `editeur-contenu`
1. `BP_ObjetDeplacable` (cube ou chaise du template, Simulate Physics, profil [Grab, Launch, Pull], composants preuve + position de référence, gravité 3).
2. En placer un dans `Lvl_FirstPerson`.

## Critères d'acceptation
- [ ] Au départ, l'objet ne compte pas (intensité 0, score inchangé).
- [ ] Le déplacer de 1 m fait monter le score ; le remettre à sa place le fait redescendre à la valeur de départ.
- [ ] Le faire tourner de plus de la tolérance compte aussi.
- [ ] Une petite poussée (< tolérance) ne compte pas.
- [ ] L'écran de résultat de T005 liste l'objet s'il est déplacé.
- [ ] Journal conforme (notions : timer, `FTransform`, distance et angle entre rotations).
