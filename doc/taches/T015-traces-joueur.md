# T015 — Traces du joueur : pas dans le sang et empreintes

**Statut :** En cours — démarrée le 2026-12-23
**Agents :** `gameplay-cpp`, puis `editeur-contenu` (types, gants, placement de test), puis `rendu` (traces de pas), puis `qa`
**Branche :** `tache/T015-traces-joueur`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** §3 (« chaque action peut créer une trace »), §5.3 ; B11 de la feuille de route ; D043, D045, D046, D047
**Dépend de :** T014 (mergée)

## Objectif
Le joueur peut se trahir lui-même : il marche dans le sang, ou touche un objet à mains nues. Il peut l'éviter (contourner, mettre des gants) ou réparer (nettoyer).

## Règles (D047)

### 1. Les pas dans le sang
- Marcher **au sol** sur une tache de sang encore active contamine les semelles. Tout sang actif est « frais » : pas de séchage.
- Hors du sang, les pas suivants laissent des **traces de pas** : pied gauche, pied droit, tournées dans le sens de la marche. Distance entre deux pas et nombre de pas réglables (proposé : 70 cm, 6 pas).
- Chaque pas est plus pâle que le précédent : son intensité, donc ses points, baisse aussi.
- Une trace de pas ne recontamine pas les semelles. Une tache nettoyée non plus.
- Pas de trace en sautant, ni dehors (`ZoneDehors`), ni sous un autre objet : elle est posée sur le sol.
- Un plafond réglable de traces pour toute la partie.
- Visibles à l'œil nu, nettoyables à l'éponge ou à la serpillière. Origine Joueur.
- Le policier ne laisse pas de traces.

### 2. Les gants
- Un objet à ramasser avec **F** : « F : Mettre les gants ». Ils ne prennent pas de place dans la ceinture et ne pèsent rien.
- Une fois mis, ils le restent jusqu'à la fin de la mission.
- L'écran l'indique, à côté du poids de la ceinture, sans nouvel élément à poser dans un Concepteur.
- La fiche de mission a une case « le joueur commence avec des gants », décochée par défaut. **Cochée dans `DA_Mission_Maison` jusqu'à T019.**

### 3. Les empreintes
- **Sans gants**, porter (clic droit) ou tirer (R) un objet y laisse une empreinte « UV seulement », à l'endroit visé, collée à l'objet. Elle le suit quand il bouge.
- **Une seule empreinte active par objet.** Si elle est nettoyée et que le joueur retouche l'objet sans gants, une nouvelle apparaît.
- Pas d'empreinte sur les outils, la housse, le corps et ses parties.
- L'empreinte suit le sort de son objet : évacué dehors, emporté ou rangé dans la housse, elle ne reste ni dans la maison ni au score de la police.
- Elle ne gêne ni la visée, ni la prise, ni la physique de l'objet. Une fois découverte, elle se nettoie au chiffon.

### 4. L'écran de résultat
- Une ligne détaille les traces du joueur : pas, empreintes, sang répandu ; pour chacun, combien il en reste et combien la police en a vu.
- Rien à afficher : la ligne le dit simplement, ou n'apparaît pas.

## Fichiers et assets autorisés
- Code : `Source/Nettoyeur/Evidence/*`, `Outils/*`, `Corps/ComposantDepot.*`, `Corps/Housse.*`, `Mission/*`, `PreuveNettoyable.*`, `InteractionComponent.*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`, et de nouveaux fichiers si nécessaire.
- Assets : `Content/Nettoyeur/Preuves/`, `Materiaux/`, `Outils/`, `DA_Mission_Maison` (la case des gants seulement), `BP_FirstPersonCharacter` (*Class Defaults* seulement), placement dans `Lvl_FirstPerson`.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Traces du policier, gants souillés ou à changer, chaussures à nettoyer, séchage du sang.
- Empreintes sur les portes, les murs et les boutons.
- Placer gants et lampe dans `L_Maison`, et l'équilibrage (T019).
- Le défaut D1 de T014 (T018). Le modèle 3D des gants (piste art).

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] Marcher dans le sang puis en sortir laisse des pas gauche et droit, bien orientés, de plus en plus pâles, qui s'arrêtent après le nombre réglé.
- [ ] Contourner le sang, le nettoyer avant de passer, sauter, marcher sur une trace de pas : aucune nouvelle trace.
- [ ] Les traces de pas se voient, se nettoient, et comptent pour la police selon leur intensité.
- [ ] Sans gants, porter ou tirer un objet y laisse une seule empreinte UV, au bon endroit, qui le suit. Rien sur les outils, la housse et le corps.
- [ ] Avec gants : aucune empreinte. Les gants se mettent avec F et l'écran l'indique.
- [ ] Une empreinte sur un objet évacué, emporté ou rangé dans la housse n'est pas vue par la police.
- [ ] L'écran de résultat détaille les traces du joueur, avec des nombres justes.
- [ ] `L_Maison` : joueur ganté dès le départ, toujours 40 points sans rien faire. `Lvl_FirstPerson` : toujours 44.
- [ ] Aucune régression : porter, tirer, lancer, nettoyage, ceinture, lampe UV, housse, zone Dehors, ronde.
- [ ] Log sans Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes de test (rappel)
- Pas de Python sur les delegates de jeu ; en jeu, `setnopec Classe Propriete Valeur`, jamais `set_editor_property`.
- Mesures dans un processus de jeu séparé, à 60 images/s fixes ; ronde à vitesse 1.
- Trois processus de jeu en parallèle au maximum, un seul s'il affiche une image.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
