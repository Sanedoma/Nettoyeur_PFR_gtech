# Déroulement d'une mission — vision validée par le développeur

> Rédigé par l'orchestrateur et **validé par le développeur le 2026-12-08** (réponses point par point). Fait foi sur le GDD §3, §4, §7, §8 et §9 là où ils diffèrent ; reporté dans le GDD §4.6.

## 1. Le QG (menu principal)
- Le **menu principal est le QG**. On y lance les missions, on y lit le **rapport** de la dernière mission, et on y **achète les outils**.
- Les outils achetés se retrouvent **dans le van** au début de la mission. C'est **dans la mission** qu'on les sélectionne, les prend, les lâche, etc. (pas de choix d'inventaire au QG).

## 2. Le van
- Le van est la **base mobile** : on le **conduit** jusqu'au lieu, on y reprend ou dépose des outils, on y charge le corps et les sacs.
- **Le tableau / l'écran du van** affiche : briefing, pièces, objectifs, chrono, et les **preuves découvertes** par le joueur. Il n'affiche **ni le score, ni les preuves créées par le joueur**.
- **Le van peut contenir des preuves** : sacs poubelle remplis d'objets du domicile de la victime, corps de la victime, outils souillés (ex. éponge gorgée de sang).

## 3. Sur place
- Préparations possibles : pirater les caméras (clé, depuis le van), couper le courant, repérer la zone d'évacuation.
- Observer, découvrir les preuves (lampe UV pour les traces invisibles).
- **Une action ne s'affiche que si le joueur a en main l'objet adéquat** (serpillière pour le sang au sol, gants pour ne pas laisser d'empreintes, etc.).
- Traiter chaque preuve : nettoyer, cacher, emporter, remettre en place, détacher / retirer / déteindre un textile, nettoyer ou changer une vitre, repeindre, recouvrir (tableau, tapis, plante), passer du déodorant.
- **Le corps** : le cacher dans la maison, **l'enterrer**, ou **l'embarquer dans le van**.
- **Chaque action peut créer des traces** (pas dans le sang, traînée, empreintes sans gants, objet cassé, bruit, outil oublié, outil souillé).

## 4. La fin du chrono : l'inspection
- Un **chrono** court pendant la mission (arrivée des inspecteurs).
- Il n'y a **pas de bouton « Partir »** obligatoire : si le joueur est **encore dans la zone de la scène de crime à la fin du chrono**, les **objectifs changent** : il doit rester caché (armoire, accroupi) jusqu'à la fin de l'inspection, **ou s'échapper discrètement sans être vu** pour rejoindre le van, puis la zone d'évacuation.
- S'il est parti avant (van hors de la zone), l'inspection a lieu sans lui.
- Les inspecteurs examinent ce qui est dans leur **champ de vision** et notent chaque preuve vue avec sa gravité.
- Options « offensives » (plus tard) : **toutes non létales** — pièges (sol glissant), gaz somnifère, distractions.

## 5. Le retour : la police
- La police a une **jauge de méfiance**. Elle monte selon ce qu'elle voit ou trouve (contrôle du van et de son contenu, comportement…).
- Quand elle monte, la police peut **appeler des renforts pour boucler la zone** ou **tenter d'arrêter** le joueur.
- Cette phase se déclenche **au retour**.
- **Plus tard — missions express** : la police est déjà sur les lieux ; le joueur doit s'occuper discrètement de **l'arme du crime** qui porte les empreintes du tueur. Le cadre de mission doit permettre ce type sans réécriture.

## 6. Résultat
- **Échec** : trop d'indices (score au-dessus du seuil), repéré par un inspecteur ou un policier, arrêté au retour.
- **Réussite** : score sous le seuil et joueur sorti (évacuation atteinte) ou resté caché jusqu'à la fin.
- Le **rapport** s'affiche **au QG** : score de détection / discrétion, preuves détectées et manquées, traces créées par le joueur, temps, gains.

## 7. Objectif de développement (2026-12-08)
Toute la partie **code, architecture et possibilités de la boucle** doit être faite d'abord, avec des visuels provisoires ; ensuite il ne restera que les autres parties (design de niveaux, art, VFX, son, optimisation). Voir `doc/feuille-de-route.md`.
