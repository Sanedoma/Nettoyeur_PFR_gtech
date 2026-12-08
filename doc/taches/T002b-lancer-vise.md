# T002b — Lancer visé : trajectoire transparente et puissance à la molette

**Statut :** En cours (2026-12-08)
**Agents :** `gameplay-cpp` (code), puis `editeur-contenu` (+ `rendu` pour le matériau si besoin), puis `qa`
**Branche :** `tache/T002b-lancer-vise`, depuis `tache/T004-nettoyage-preuves` (D016)
**Étape du GDD :** §6.2 (« Lancer : impulsion limitée et prévisible »), §11 étape 3

## Demande du développeur (2026-12-08)
- **Maintenir clic gauche** : porter l'objet (inchangé).
- **Clic droit** pendant qu'on porte : entrer en **mode lancer** (un second clic droit l'annule).
- En mode lancer : une **trajectoire transparente** montre où l'objet va retomber (arc + point d'impact) ; la **molette** règle la puissance entre un minimum et `MaxLaunchSpeed`.
- **Relâcher clic gauche** en mode lancer = lancer ; hors mode lancer = simple lâcher (inchangé).

## Travail attendu
Voir la section « Reprise : lancer visé » de `doc/taches/T002-lancer-objet.md` (travail `gameplay-cpp` et `editeur-contenu` détaillé).

## Fichiers / assets autorisés
`InteractionComponent.h/.cpp` (et un nouveau composant d'affichage de trajectoire si c'est plus propre, ex. `Source/Nettoyeur/Carry/TrajectoireLancerComponent.*`), `WidgetInteraction.*` (seulement si le prompt doit montrer la puissance), `PersonnageNettoyeur.*` (création du composant), `IA_Lancer`, nouvel `IA_PuissanceLancer`, `IMC_Default`, `BP_FirstPersonCharacter` (graphe d'entrée), nouveau `M_TrajectoireLancer`.

## Critères d'acceptation
- [ ] Clic droit en portant affiche l'arc transparent ; il suit la caméra en direct.
- [ ] La molette allonge / raccourcit l'arc ; la puissance reste entre min et max.
- [ ] Relâcher clic gauche lance l'objet ; il retombe près du point montré (sol plat, écart < 50 cm).
- [ ] Hors mode lancer, relâcher clic gauche lâche simplement l'objet ; un 2e clic droit annule le mode.
- [ ] L'arc disparaît après le lancer, au lâcher et si l'objet est perdu.
- [ ] Un objet sans `Launch` dans son profil n'entre pas en mode lancer.
- [ ] Pas de baisse de FPS visible (`stat unit`).
- [ ] Nettoyage, Pull, preuves et score inchangés ; journaux conformes.
