# T013 — Ajustements du Sprint 1

**Statut :** ✅ Validée par le développeur (2026-12-22)
**Agents :** `gameplay-cpp`, puis `editeur-contenu` seulement si un asset doit changer, puis `qa`
**Branche :** `tache/T013-ajustements`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** §5.5 (score), §5.6 (réactions en chaîne), §9.4 (résultat) ; D025, D029, D030, D034, D037, D043
**Dépend de :** Sprint 1 (mergé)

## Objectif
Reprendre les remarques laissées de côté à la fin du Sprint 1, avant d'ajouter de nouvelles mécaniques.

## Règles

### 1. Score de la police en points (D043, choix du développeur)
- **Suspicion** = somme, pour les preuves **vues** par la police, de gravité × intensité au moment où elles sont vues. On ne divise plus par rien.
- Réussite si la suspicion est **inférieure ou égale au seuil en points** et que le joueur n'est pas arrêté.
- Le seuil est un réglage de `UMissionDataAsset`. Pour `DA_Mission_Maison` : **13 points** (25 % de 53 = 13,25).
- Les preuves non vues ne comptent ni pour ni contre le joueur. Créer des traces ne peut donc plus faire baisser le score.
- L'écran de résultat, le verdict (D034), le tableau des objectifs, les journaux et les commandes parlent en points. Exemple : « Suspicion : 17 points (seuil : 13) ». Les preuves non vues restent listées à part, sans laisser croire qu'elles comptent.
- Le **score de détection** en pourcentage (risque en cours de partie, toutes les preuves actives) est un autre indicateur : il ne change pas.

### 2. Housse ouverte déplacée maladroitement
Seulement si la housse est **ouverte, non vide et portée** :
- **Elle fuit** : du sang tombe à intervalle de distance réglable, avec le composant de saignement existant (preuves d'origine Joueur, plafonnées).
- **Une secousse fait sortir un élément**, à côté de la housse, avec sa physique et sa preuve de nouveau actives.
  - Une secousse est un choc contre le décor, ou un balancement brusque **par rapport au porteur**. Marcher normalement n'en est pas une.
  - Un seul élément sort à la fois, avec un délai minimum entre deux. Il ne doit pas être ravalé aussitôt.
- Fermée ou vide : rien de tout cela.

### 3. Limites relevées par la QA de T011
- **N2** : une housse (ou un objet) reprise puis relâchée **sans sortir** d'une zone Dehors doit être réexaminée au moment où on la lâche.
- **N4** : le corps tiré doit pouvoir être rangé dans la housse ouverte sans la pousser devant lui.
- **N3**, à examiner seulement : à bas nombre d'images par seconde, un objet lancé vite a traversé une zone Dehors sans être évacué. Le corriger si c'est simple, sinon l'expliquer.

### 4. Corps cloué
Le prompt « R (maintenir) : Tirer » ne s'affiche pas sur un corps cloué. Il apparaît une fois le corps décroché.

## Fichiers et assets autorisés
- `Source/Nettoyeur/Corps/*`, `Mission/*`, `Evidence/*`, `InteractionComponent.*`, `InteractionProfileComponent.*`, `WidgetInteraction.*`.
- `DA_Mission_Maison` (seuil), et les widgets de mission si un texte y est écrit en dur.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Le composant contenant générique (T016), la lampe UV (T014), les gants et les traces de pas (T015).
- Modifier `L_Maison` ou son équilibrage (T019).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement. *(QA : module entièrement recompilé avec `-Rebuild` au commit `0758fc3`, 0 erreur, 0 avertissement. Pour `b965933` : résultat donné par gameplay-cpp.)*
- [x] La suspicion ne dépend que des preuves vues : à preuves vues identiques, ajouter des preuves non vues ne change rien.
- [x] Dans `L_Maison` : sans rien faire, 40 points → échec ; scénario de réussite joué avec les vrais gestes → 13 points ou moins.
- [x] Le résultat, le verdict et le tableau affichent des points. Aucun ancien texte en « % » ne reste pour le score de la police.
- [x] Housse ouverte et pleine : elle fuit quand on la porte et perd un élément sur une secousse. Fermée ou vide : rien. Une marche normale ne fait rien sortir. *(QA : Q1 corrigé et vérifié. Q4 corrigé et vérifié : l'élément reste dans la maison.)*
- [x] N2 et N4 corrigés. N3 corrigé ou expliqué.
- [x] Pas de prompt « Tirer » sur un corps cloué ; il revient après le décrochage.
- [x] Aucune régression : housse, évacuation, saignement du corps, ronde, fuite en 3e personne, arrestation. Log sans Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de Python sur les delegates de jeu, pas de `set_editor_property` en PIE, le fichier enregistré fait foi.
- Tester avec les vrais gestes. Touches : D019 (porter = clic droit maintenu).
- Ronde à vitesse 1 pour les arrestations.

## Réalisation gameplay-cpp (2026-12-22)
Détail, causes et notions : `doc/agents/gameplay-cpp.md`, entrée T013.

**Fait :** suspicion en points (résultat, verdict, tableau, journaux, commandes), fuite et secousses de la housse ouverte, N2, N3, N4, prompt du corps cloué. Compilation : 0 erreur, 0 avertissement.

**Gestes éditeur : aucun.** `DA_Mission_Maison` lit 13 points par défaut (nouvelle propriété `SeuilSuspicion`). Les WBP ne surchargent pas les textes du C++.

**Écart de périmètre :** une ligne de journal dans `Police/Policier.cpp` (elle affichait le score de la police en %).

### Procédure de test QA
Touches (D019) : porter = **clic droit maintenu** ; lancer = clic gauche pour armer, puis relâcher le clic droit ; tirer = R maintenu ; ouvrir, fermer, décrocher = E.
Ne téléporte pas le joueur (`BugItGo`) pendant qu'il porte la housse ouverte : le saut du regard compte comme un balancement.

| # | Geste | Attendu |
|---|---|---|
| 1 | `L_Maison`, lire le tableau des objectifs | dernière ligne « - Suspicion maximale : 13 points », entière et lisible ; aucun % |
| 2 | S'échapper sans rien faire | ÉCHOUÉE ; « Suspicion : 40 points (seuil : 13) » ; verdict « (suspicion 40 > seuil 13) » ; 11 vues, 2 restantes |
| 3 | Même chose, après avoir créé des traces que la police ne voit pas | la suspicion reste à 40 |
| 4 | Scénario de réussite avec les vrais gestes : housse **fermée** pour la porter, objets évacués, traces nettoyées, cachette 1, ronde à vitesse 1 | RÉUSSIE, 13 points ou moins |
| 5 | Ouvrir la housse au sol, tirer le corps (R) dessus | la housse ne bouge pas ; relâcher R : `… range` |
| 6 | Porter la housse ouverte et pleine, marcher, s'arrêter net, tourner normalement, molette | du sang tous les 150 cm environ ; rien ne sort |
| 7 | La porter de face contre un mur, en marchant | `secousse, choc (cm/s) = …` puis `… est sorti` : un seul élément, à côté, visible et saisissable |
| 8 | Tourner la souris d'un coup sec | `secousse, balancement (deg/s) = …`, un élément sort ; pas d'autre avant 2 s |
| 9 | `Nettoyeur.Corps` après une sortie | l'élément est à l'emplacement `Scene` ; il saigne de nouveau quand on le porte |
| 10 | Ranger de nouveau l'élément sorti (le porter, le lâcher au-dessus) | `… range` |
| 11 | Refaire 6 à 8 housse **fermée**, puis housse ouverte et **vide** | ni sang, ni sortie |
| 12 | N2 : lâcher la housse ouverte dans une zone Dehors, la reprendre, la relâcher sans sortir | « Ferme la housse d'abord » à **chaque** lâcher |
| 13 | N3 : poser une jambe dans la zone de F3, la reprendre sur place, la lancer | « Il faut le mettre dans la housse » au lancer, même si elle retombe plus loin |
| 14 | Lampe ou couteau lancé par une fenêtre | `Preuve evacuee dehors` |
| 15 | `Lvl_FirstPerson`, viser le corps cloué | pas de « R (maintenir) : Tirer » ; R affiche « Il est cloué au sol » |
| 16 | Le décrocher au pied-de-biche (3 fois E) | « R (maintenir) : Tirer » apparaît sans bouger la visée |
| 17 | Régressions : évacuer la housse fermée et pleine, ronde, fuite en 3e personne, arrestation à vitesse 1 | comme en T011 ; aucun Warning ni Error du jeu |

`Nettoyeur.Housse` écrit l'état complet : contenu, port ouvert, taches de fuite, passage des corps.
**Déjà essayé** sans rendu ni souris réelle : lignes 2, 5, 6, 7, 8, 12, 13 et 15, et 16 avec un décrochage forcé au lieu du pied-de-biche. **Pas essayé :** les autres lignes, et tout ce qui se voit à l'écran.

## Retour QA (2026-12-22)
Rapport complet : `doc/agents/qa.md`, entrée T013.

**Q1 — à corriger.** Une housse ouverte qui contient des membres **sans le corps** ne perd rien quand elle cogne un mur de face à la marche. Le journal écrit `secousse, choc (cm/s) = 573` puis `pas de place autour, rien ne sort`.
- Reproduire : `L_Maison`, ranger un bras dans la housse ouverte, la porter et marcher droit vers un mur nu du salon.
- Mesuré au moment du choc : le centre de la housse est à 20 à 31 cm de celui du joueur, dont la capsule fait 34 cm de rayon. Avec le corps dedans, le joueur est plus lent, l'écart est de 64 à 80 cm, et un élément sort.
- Cause probable : `AHousse::TrouverPlace` n'ignore pas le joueur, donc son rayon part de l'intérieur de la capsule et les quatre côtés sont refusés.

### Correction de Q1 (gameplay-cpp, 2026-12-22)
Cause confirmée : le rayon de `TrouverPlace` partait de l'intérieur de la capsule du joueur. Il ignore maintenant le joueur pour le **trajet**, mais pas pour la **place** ; si les quatre côtés sont pris, il essaie 75 cm plus loin. Un seul fichier : `Corps/Housse.cpp`. Aucun geste éditeur. Détail : `doc/agents/gameplay-cpp.md`, T013 §8.

À revérifier par la QA :

| # | Geste | Attendu |
|---|---|---|
| Q1a | Housse ouverte avec 1 bras, puis 1 jambe, puis 2 bras ; marcher de face contre un mur nu | `secousse, choc (cm/s) = 550` environ, puis `… est sorti` : un seul élément |
| Q1b | Même chose dans un angle de pièce | un élément sort et reste dans la pièce ; le joueur n'est ni projeté ni coincé |
| Q1c | Le corps, de face puis dans un angle | il sort de face ; en diagonale dans l'angle, rien si aucun choc n'atteint 250 cm/s (pas de ligne `secousse`) |
| Q1d | Marche, molette, virage normal | rien ne sort |

### Revérification QA (2026-12-22, commit `0758fc3`)
**Q1 est corrigé.** Q1a, Q1b et Q1c donnent le résultat attendu. Q1d aussi, sauf le saut, qui ne se teste pas : le jeu l'interdit tant qu'on tient un objet (`CanJumpInternal`). Mesures : `doc/agents/qa.md`.

**Q4 — à corriger ou à trancher.** Devant une fenêtre ouverte, un élément peut sortir **dehors**. Aucun mur n'est traversé : `TrouverPlace` ne vérifie que les obstacles, et l'ouverture est libre.
- **Corps :** `L_Maison`, corps seul dans la housse ouverte, joueur en (560, 210) face à la fenêtre du salon, housse dans la longueur du regard, coup sec de 120° en 0,25 s. Le corps finit au sol dehors, en (571, -101).
- **Conséquence :** l'évacuation est bien refusée (« il faut la housse »), mais la police ne voit plus le corps : ses 12 points disparaissent du score.
- **Bras ou jambe :** de face contre la fenêtre, housse en travers, il finit sur le rebord. À 60 images/s il y reste ; à 30 et 15, il tombe dehors.
- **Attendu :** l'élément reste du côté du joueur. Sinon, une décision du développeur dit que c'est accepté.

### Correction de Q4 (gameplay-cpp, 2026-12-22)
Une place est refusée si elle touche une zone Dehors (avec 25 cm de marge, qui couvrent le rebord et le seuil), ou si elle est juste devant une ouverture dans le sens où le joueur pousse. On essaie alors la suivante ; si aucune ne convient, rien ne sort. Code : `Corps/Housse.cpp`. Aucun geste éditeur. Détail : `doc/agents/gameplay-cpp.md`, T013 §9.

À revérifier par la QA :

| # | Geste | Attendu |
|---|---|---|
| Q4a | Corps, joueur en (560, 210) face à F1, housse dans la longueur du regard, coup sec de 120° en 0,25 s | le corps sort **dans la pièce** |
| Q4b | Bras puis jambe, de face contre chaque fenêtre, housse en travers, à 60, 30 et 15 images/s | dans la pièce, jamais sur le rebord ni dehors |
| Q4c | Même chose à la porte d'entrée et à la porte arrière | dans la pièce ; rien dehors, même si le joueur continue d'avancer |
| Q4d | Housse tenue à travers une ouverture, puis coup sec | l'élément sort dans la pièce, ou `pas de place autour, rien ne sort` |
| Q4e | Q1a à Q1c | mêmes résultats qu'avant |

### Contrôle final QA (2026-12-22, commit `b965933`)
**Q4 est corrigé, Q1 n'a pas changé.** 252 essais aux 4 fenêtres et aux 2 portes extérieures (bras, jambe, corps, à 60 et 15 images/s) : 208 sorties dans la maison, 44 sans sortie, **aucune dehors ni sur un rebord**. Mesures : `doc/agents/qa.md`.

### Tests du développeur
**Préparation :** ouvre le niveau `L_Maison`, puis Play. Laisse la fenêtre de l'éditeur au premier plan. Relance Play quand un test te le demande : la maison revient à son état de départ. Tu as 8 minutes avant l'arrivée de la police.

**Touches :**
- **Porter** : clic droit maintenu. Relâcher = lâcher.
- **Lancer** : en portant, clic gauche pour armer, puis relâche le clic droit.
- **Tirer** : R maintenu. **Ouvrir, fermer, essuyer, décrocher** : E.
- **Ramasser un outil** : F. **Le prendre en main** : 1 à 4.
- **Tourner l'objet porté** : molette.

**Où :** tu commences dans l'entrée, avec la housse. Le corps et la lampe sont au salon. Un bras est dans la cuisine, un autre dans la salle de bain, la jambe dans la chambre.

| # | Ce que tu fais | Ce que tu dois voir |
|---|---|---|
| 1 | Lis le tableau des objectifs, dans l'entrée | dernière ligne : « - Suspicion maximale : 13 points », aucun « % » |
| 2 | Utilise tout de suite le bouton **S'échapper** (E) et laisse finir la ronde | la vue suit le policier, puis MISSION ÉCHOUÉE, « Suspicion : 40 points (seuil : 13) » |
| 3 | **Relance Play.** Porte la housse fermée au salon, pose-la près du corps, ouvre-la (E). Tire le corps au-dessus (R maintenu), puis lâche R | la housse ne bouge pas, le corps y entre |
| 4 | Porte cette housse ouverte. Marche au milieu du salon et tourne la molette | du sang tombe derrière toi, rien ne sort |
| 5 | Toujours au milieu du salon, tourne la vue **comme tu le fais d'habitude**, puis d'un coup sec | rien d'abord, puis le corps sort à côté. S'il sort dès un mouvement normal, dis-le : on montera *Vitesse Balancement Secousse* (450) dans `BP_Housse` |
| 6 | Remets le corps dans la housse ouverte (test 3). Porte-la à environ 2 m d'une fenêtre du salon, face à elle, puis donne un coup sec de la souris sur le côté. Recommence si besoin | le corps tombe dans la pièce, ou rien ne sort. **Jamais dehors** |
| 7 | **Relance Play.** Range seulement le bras de la cuisine dans la housse ouverte, puis marche droit contre un mur sans fenêtre ni porte | le bras tombe à côté, dans la pièce |
| 8 | Remets le bras dans la housse et marche droit contre une fenêtre, housse en travers (molette) | le bras tombe dans la pièce, ni sur le rebord ni dehors |
| 9 | Remets le bras, **ferme** la housse (E), puis refais la marche, le coup sec et le choc contre le mur | ni sang, ni sortie |
| 10 | Ouvre la housse. Avance jusqu'à la porte arrière (cuisine) pour que la housse dépasse dehors, lâche-la, reprends-la, lâche-la encore | « Ferme la housse d'abord » à chaque fois |
| 11 | Ferme la housse restée dehors (E) | elle disparaît : elle est évacuée avec le bras |
| 12 | **Relance Play** et joue la mission. Mets le corps, les deux bras et la jambe dans la housse, ferme-la et lâche-la dehors par la porte arrière. Lance la lampe, la chaise (cuisine) et le couteau (derrière le canapé) par les fenêtres. Essuie tes traces à l'éponge. Cache-toi derrière l'armoire de la chambre et attends la police | MISSION RÉUSSIE, 13 points ou moins (la QA a obtenu 9,5) |
| 13 | Ouvre `Lvl_FirstPerson`, Play. Vise le corps cloué, puis décroche-le avec le pied-de-biche en main (E, 3 fois) | pas de « Tirer » avant ; « R (maintenir) : Tirer » juste après |

Pour ne pas attendre la police au test 12 : ouvre la console et tape `Nettoyeur.Mission.FinChrono` une fois caché.

## Fil pédagogique
- **Ce que le joueur voit :** à la fin, la police donne des points de suspicion : 13 ou moins, c'est gagné. La housse ouverte est devenue risquée : elle laisse du sang derrière elle, et un coup contre un mur ou un mouvement brusque en fait tomber un morceau. Fermée, elle ne craint rien.
- **L'idée en mots simples :** avant, le score était une fraction : ce que la police a vu, divisé par tout ce qui existe. C'est comme une note sur 20 où l'on pourrait ajouter des questions faciles pour remonter sa moyenne : salir un coin caché faisait baisser le pourcentage. Maintenant, on compte seulement les fautes vues, comme des points de pénalité. Et la housse ouverte, c'est un sac de courses mal fermé : si tu cours et que tu te cognes, une orange tombe.
- **Ce qu'on apprend :** choisir une formule de score et voir comment un joueur peut la contourner ; être prévenu d'un choc (`OnComponentHit`) ; mesurer un mouvement par rapport au porteur et non dans l'absolu ; chercher une place libre avec un rayon et une boîte ; renommer un réglage déjà enregistré ; accorder « point » et « points ». Voir `doc/notions.md`.
- **Étapes à refaire :** 1) additionner gravité × intensité des preuves vues ; 2) mettre le seuil dans la fiche de mission ; 3) changer les textes en points ; 4) faire tomber une tache tous les 1,5 m quand la housse est ouverte, pleine et portée ; 5) détecter le choc et le balancement ; 6) chercher une place autour et y poser l'élément ; 7) refuser les places dehors. Détail : `doc/agents/gameplay-cpp.md`, entrée T013.
- **Pièges rencontrés :**
  - Contre un mur, rien ne sortait : la housse était collée au joueur, et le jeu prenait le joueur pour un obstacle de tous les côtés. On l'ignore pour le trajet, mais pas pour la place finale.
  - Une fois ce défaut corrigé, un autre est apparu : devant une fenêtre ouverte, le corps tombait dehors et la police ne le voyait plus. « Pas d'obstacle » ne veut pas dire « bon endroit ».
  - Un objet reposé sans avoir quitté la zone Dehors n'était pas compté, car le jeu n'écoutait que les entrées dans la zone.
  - Leçon : après une correction, on reteste aussi les endroits voisins (portes, fenêtres, angles), pas seulement le cas réparé.
- **Pour aller plus loin :** change *Vitesse Balancement Secousse* dans `BP_Housse` et cherche la valeur où le jeu est tendu sans être injuste ; ou invente une autre façon de se trahir, par exemple une housse trop pleine qui se ferme mal.
