# T007 — Proxy du corps et contenant (cacher une preuve)

**Statut :** À faire (dépend de T006)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`
**Branche :** `tache/T007-corps-contenant`
**Étape du GDD :** §11 étape 3 point 8 et étape 7, §5.2 (état Masquée), §6.2, §2.1 Version A (« un contenant permettant de cacher un objet ou le proxy du corps »)

## Objectif
Cacher devient une alternative au nettoyage : le joueur traîne le proxy du corps dans un contenant, le ferme, et la preuve passe à l'état **Masquée**, avec une limite physique claire.

## Travail attendu
### `gameplay-cpp`
1. `AContenant` (`Source/Nettoyeur/Containers/`) : mesh + porte/couvercle, `UBoxComponent` de volume intérieur, état ouvert/fermé, interaction `Use` (« Ouvrir » / « Fermer »).
2. Fermer : liste les acteurs avec `UEvidenceComponent` **entièrement** à l'intérieur du volume ; s'il y en a un qui dépasse (boîte englobante hors du volume), la fermeture est refusée avec un message (« Quelque chose dépasse »). Sinon les preuves dedans passent **Masquées** ; rouvrir les repasse **Actives**.
3. Règle de score de la preuve Masquée : **contribue 0** (règle v1 de T003, inchangée et documentée).
4. Prompt dynamique « Ouvrir » / « Fermer » selon l'état.

### `editeur-contenu`
1. `BP_CorpsProxy` : capsule ou forme simple d'environ 1,75 m × 0,5 m, 70 kg, Simulate Physics, profil [Pull], preuve type `Corps`, gravité 4 (GDD §5.4). Remplacé plus tard par le proxy Blender (piste art).
2. `BP_Contenant` (ex. grand coffre ou placard, blockout), placé dans `Lvl_FirstPerson` avec le corps.

## Critères d'acceptation
- [ ] Le corps se traîne (Pull) sans traverser les murs ni rester coincé de façon irrécupérable.
- [ ] Corps entièrement dans le contenant + Fermer → preuve Masquée, score en baisse, l'écran de résultat la classe comme cachée.
- [ ] Corps qui dépasse → fermeture refusée + message, rien ne change.
- [ ] Rouvrir → preuve de nouveau Active.
- [ ] Journal conforme (notions : `UBoxComponent`, overlap, test « boîte contenue dans une boîte »).
