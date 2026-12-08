# T009 — Niveau de la première mission (prototype complet)

**Statut :** À faire (dépend de T005 à T008 ; utilise l'appartement d'A003 s'il est validé, sinon un greybox)
**Agents :** `editeur-contenu`, `qa`
**Branche :** `tache/T009-premiere-mission`
**Étape du GDD :** §11 étape 9, §2.1 Version A (« un niveau test et un écran de résultat »), §13.4

## Objectif
Un niveau unique qui joue toute la boucle de la Version A, du départ au résultat, avec les familles de preuves existantes.

## Travail attendu
1. Niveau `L_Mission01` (greybox de 3 pièces, ou `L_Appartement01` d'A003).
2. Placer : 2 taches de sang (`BP_TacheSang`), 1 objet déplacé, le corps proxy + 1 contenant, le terminal de fin, l'Inspection Manager, un `PlayerStart`.
3. Régler les gravités (sang 2, objet 3, corps 4) et le seuil (25 %) pour qu'une solution **partielle** soit possible (ex. cacher le corps et nettoyer une tache suffit, oublier le corps fait échouer) ; noter le calcul dans la fiche.
4. Faire de `L_Mission01` la map de démarrage (décision dans `decisions.md`).

## Critères d'acceptation (GDD §13.4, §13.1, §13.2)
- [ ] Une partie complète se joue sans console ni debug : départ → nettoyage / dissimulation → terminal → résultat → recommencer.
- [ ] Au moins une stratégie réussit et une échoue ; le calcul est noté.
- [ ] Recommencer remet tout à l'état de départ (testé 3 fois de suite).
- [ ] Aucun objet ne peut rester coincé définitivement (ou recommencer règle le cas).
- [ ] Rapport QA avec captures de chaque étape.
