# Sprint 2 — Plus de façons de dissimuler

**Statut :** En cours (démarré le 2026-12-22)
**Décisions :** D023 (sprints), D041 (release de fin de sprint), D042 (objectif et règles du Sprint 2)

## Objectif
**Dans la même maison, donner au joueur plus de façons de cacher un crime, et plus de façons de se trahir.**
- Les preuves invisibles à l'œil se trouvent avec une **lampe UV**.
- Le joueur laisse ses propres **traces** : il marche dans le sang, ou touche un objet sans gants.
- On peut **ranger**, **recouvrir** et **casser** des objets.
- On peut **se cacher dans une armoire** ou **s'accroupir**.
- Le sprint se termine par un exécutable et une release `sprint-02`.

## Le jeu à la fin du sprint (règles proposées, D042)
Chaque fiche de tâche précise et peut ajuster ces règles. Ce qui reste à trancher est marqué ❓.
1. **Lampe UV** : nouvel outil de la ceinture.
   - Allumée, elle éclaire un cône devant le joueur.
   - Les preuves « UV seulement » (empreintes ; le sang nettoyé ne laisse rien, D047) apparaissent quand elles sont dans ce cône. Une fois vues, elles restent marquées comme **découvertes**.
   - Elle ne change pas le score.
   - ✅ (D046) **La police a aussi une lampe UV à ses arrêts.** À un arrêt, une preuve UV dans son cône est vue. Sans cette règle, les preuves UV ne servent à rien.
2. **Traces du joueur** (réactions en chaîne) :
   - **Marcher dans le sang frais** contamine les semelles : les pas suivants laissent des **traces de pas** (preuves créées par le joueur, nettoyables). La contamination s'arrête après quelques pas.
   - **Gants** posés au spawn : on les met avec F. **Sans gants**, saisir un objet y laisse une **empreinte** (preuve UV).
3. **Contenants** :
   - Un même composant de contenant sert à la housse, à une **armoire** (fixe, porte qui s'ouvre et se ferme) et à des **sacs poubelle** (portables, capacité limitée). Ce composant réutilise et étend `UComposantDepot`.
   - Une preuve dans un contenant **fermé** n'est pas vue par la police.
   - Un sac fermé peut être jeté dehors (évacué).
   - Le corps reste réservé à la housse (D029). ✅ (D048) Les morceaux de corps vont aussi dans un sac ou dans l'armoire. La housse pleine reste vue par la police.
4. **Se cacher** :
   - **S'accroupir** (touche Ctrl) : les yeux du personnage descendent, et un meuble bas cache le joueur au regard de la police.
   - **Se cacher dans l'armoire** (E) : le joueur ne peut pas être vu. ❓ La police ouvre-t-elle l'armoire si elle y voit une preuve à côté ? Proposé : non au Sprint 2.
5. **Recouvrir** : un **tapis** ou un **tableau** posé sur une tache la rend **masquée** : elle n'est pas vue tant qu'elle reste couverte.
6. **Casser** : un objet **cassable** (vase, assiette) lancé fort se brise en **débris**. Chaque débris est une preuve à ramasser.
7. **Ajustements du Sprint 1** (remarques en attente) :
   - une housse ouverte, déplacée brusquement, laisse couler du sang ou perd un élément ;
   - le score de la police, désormais en points de suspicion (D043) ;
   - les limites N2 et N4 de T011 ;
   - le prompt « R : Tirer » sur un corps cloué.
8. **La maison** : `L_Maison` reçoit les nouveautés au spawn et dans le décor :
   - au spawn : lampe UV, gants, sacs poubelle ;
   - dans le décor : armoire-cachette, tapis, tableau, objets cassables, empreintes et traces UV.

   L'équilibrage est refait. Les éléments d'art livrés par la piste A remplacent des formes grises quand ils sont prêts.

**Hors sprint** :
- van, trajet, QG, boutique, argent ;
- disjoncteur, caméras ;
- pièges et gaz ;
- textiles et vitres, peinture ;
- odeur ;
- bruit et voisins ;
- police qui fouille ou poursuit ;
- son et VFX finaux.

## Définition de « terminé » du sprint
- [ ] Toutes les tâches du backlog sont **✅ validées** par le développeur et mergées dans `master` (ordre D011).
- [ ] L'**exécutable Shipping** se lance sur le menu. On y joue une mission qui utilise la lampe UV, un contenant, une cachette et un nettoyage de traces du joueur, jusqu'à la réussite **et** l'échec, sans crash.
- [ ] `00_etat-projet.md`, la feuille de route et les fiches sont à jour. Chaque fiche a son **Fil pédagogique**.
- [ ] Tag `sprint-02` et **release GitHub** (D041). Leçon et rétrospective écrites.

## Backlog du sprint
Ordre de réalisation : une tâche code à la fois (`CLAUDE.md` §4). La piste art avance en parallèle, une tâche art à la fois.

| # | Tâche | Contenu | Agents | Dépend de | Statut |
|---|---|---|---|---|---|
| T013 | Ajustements du Sprint 1 | Housse ouverte déplacée brusquement → sang ou élément qui ressort. Score de la police en points de suspicion (D043). N2 : dépôt réexaminé quand on reprend la housse dans la zone. N4 : corps lâché sur la housse ouverte. Prompt « Tirer » masqué sur un corps cloué | gameplay-cpp | Sprint 1 | ✅ Validée |
| T014 | Lampe UV et découverte | Outil lampe UV (ceinture, allumer et éteindre), cône de révélation des preuves UV, marquage « découverte », lampe UV de la police aux arrêts (D046) | gameplay-cpp, editeur-contenu, rendu (lumière UV) | T013 | ✅ Validée |
| T015 | Traces du joueur | Semelles contaminées après le sang frais → traces de pas (`CreerPreuve`, origine Joueur). Gants (équipement au spawn) ; sans gants, une saisie laisse une empreinte UV sur l'objet. Écran de résultat : les traces du joueur sont détaillées | gameplay-cpp, editeur-contenu, rendu | T014 | ✅ Validée |
| T016 | Contenants | Composant contenant générique (housse, armoire, sac poubelle) avec capacité, ouvrir et fermer, contenu masqué si fermé. Sacs évacuables. Règles corps et morceaux. Un objet rangé emmène son empreinte (T015) | gameplay-cpp, editeur-contenu | T013 | ✅ Validée |
| T017 | Se cacher | S'accroupir (Ctrl, hauteur des yeux, vitesse) ; cachette dans l'armoire (entrer et sortir avec E, vue depuis l'intérieur) ; le regard de la police en tient compte | gameplay-cpp, editeur-contenu | T016 | À faire |
| T018 | Recouvrir et casser | **D'abord : défaut D1 de T014** (une empreinte UV à moins de 5 cm sous un sol est trouvée, donc sans doute aussi sous un tapis), et **D2 de T015** (une empreinte est vue à travers un petit objet). Même cause probable : le second point visé, 3 cm au-dessus de la preuve. Aussi, mineurs, sur le couteau : D5 (la main dépasse de 1 cm s'il est pris par la tranche) et D6 (il fait un bond de 2 m s'il est pris en courant droit dessus). Recouvrables (tapis, tableau) qui masquent une preuve en dessous. Cassables (vase, assiette) : seuil d'impact → débris-preuves | gameplay-cpp, editeur-contenu | T016 | À faire |
| T019 | La maison, version 2 | Intégrer T016–T018 dans `L_Maison` (lampe UV, gants, seau et `Empreinte_TableCuisine` y sont depuis T015 ; spawn, décor, preuves UV, armoire, tapis, cassables). Une armoire sur le trajet du policier l'arrête (T016) : la placer à l'écart du chemin. Sacs et `Armoire_Chambre` y sont depuis T016 ; décider du sort du bloc `Chambre_Armoire`. D4 et D6 de T016, mineurs (objet repris sous les pieds, nom « Objet »). Mémoire vidéo saturée sur les captures : mesurer la fluidité. Rééquilibrer (sans rien faire > 60 %, scénario documenté < 25 %, joué avec les vrais gestes). Intégrer les assets art livrés | editeur-contenu (+ rendu) | T014–T018, A003 si livrée | À faire |
| T020 | Exécutable et release du sprint | Builds Development et Shipping, test à la souris, zip, tag `sprint-02`, release GitHub (D041) | editeur-contenu, qa | T019 | À faire |
| A001 | Pipeline Blender → Unreal (seau) | Tester toute la chaîne sur un objet simple : modélisation, UV, texture, collision, export, import (fiche existante) | blender-modelisation, editeur-contenu | — | ✅ Validée |
| A002 | Charte visuelle | Style, palette, budgets, avec le développeur (fiche existante) | blender-modelisation + développeur | — | À faire |
| A003 | Kit de la maison | Kit modulaire murs / portes de 120 cm / fenêtres / sol / plafond aux cotes de `L_Maison` (D040), pour remplacer la greybox. **La fiche existante est à adapter** : elle visait un appartement de 3 pièces | blender-modelisation, editeur-contenu | A001 (A002 souhaitable) | À faire |
| — | Mobilier (si le temps le permet) | Canapé, lit, armoire (avec porte, pour T017), table, et les objets cassables | blender-modelisation | A003 | Facultatif |

## Suivi
| Date | Événement |
|---|---|
| 2026-12-28 | T016 validée par le développeur et mergée. Deux sacs et une armoire sont dans `L_Maison`. |
| 2026-12-28 | T015 validée par le développeur et mergée. Lampe UV, gants et seau sont déjà dans `L_Maison`. Les empreintes couvrent chaque côté d'un objet. |
| 2026-12-23 | T015 démarrée. Le développeur décide que le sang nettoyé ne laisse aucune trace (D047). |
| 2026-12-23 | T014 validée par le développeur et mergée, avec trois ajouts : seau à porter, nouveau réticule, textes plus lisibles. |
| 2026-12-23 | A001 validée par le développeur et mergée : pipeline Blender → Unreal en version 1 (D044, D045). T014 démarrée. |
| 2026-12-22 | T013 validée par le développeur et mergée. A001 : seau modélisé et exporté, import Unreal lancé. |
| 2026-12-22 | Plan accepté par le développeur et mergé. T013 démarrée ; score de la police en points (D043). |
| 2026-12-17 | Sprint 2 défini avec le développeur : objectif « plus de façons de dissimuler » et piste art en parallèle (D042). |

## Journal du sprint
### 2026-12-17
- Sprint défini. Le développeur a choisi l'objectif (dissimuler, plutôt que le van ou l'art seul) et une piste art en parallèle. Trois règles restent à trancher au démarrage des tâches concernées (❓ ci-dessus).

## Leçon du sprint
*(À écrire à la fin du sprint.)*

## Rétrospective
*(À écrire à la fin du sprint.)*
