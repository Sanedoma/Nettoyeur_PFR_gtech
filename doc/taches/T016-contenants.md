# T016 — Contenants : housse, sacs poubelle, armoire

**Statut :** Validé QA (2026-12-28), petits défauts corrigés ensuite — en attente du développeur
**Agents :** `gameplay-cpp`, puis `editeur-contenu` (Blueprints, types, placement de test), puis `qa`
**Branche :** `tache/T016-contenants`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** §5 (preuves et emplacements), §10.2 ; décisions D027, D029, D037, D043, D047, **D048**
**Dépend de :** T013, T015 (mergées). **Prépare :** T017 (se cacher dans l'armoire), T018, T019.

## Objectif
Le joueur peut ranger des preuves ailleurs que dans la housse : dans un **sac poubelle** qu'il porte et jette dehors, ou dans une **armoire** fixe. Les trois utilisent le même composant.

## Règles (D048)

### 1. Commun aux trois contenants
- **E** ouvre et ferme. Le prompt donne le nom : « E : Ouvrir le sac poubelle ».
- **Ouvert**, un objet **déposé** dedans (lâché, lancé, tombé) est rangé : caché, sans physique, attaché au contenant, preuve à l'emplacement Contenant. **Fermé**, il n'accepte rien.
- Un objet rangé **emmène ses empreintes** (T015) : elles sont cachées avec lui, changent d'emplacement avec lui, et reviennent avec lui.
- Une limite par contenant : masse totale, nombre d'objets, taille maximale d'un objet. Refus = message court (« Le sac est plein », « Trop grand pour le sac »), une seule fois par dépôt.
- Un contenant ne se range pas dans un autre.
- Rien ne se range et rien ne sort pendant la ronde ou l'écran de résultat.

### 2. Qui accepte quoi
| | Housse | Sac poubelle | Armoire |
|---|---|---|---|
| Corps entier (décapité ou démembré compris) | oui, s'il n'est pas cloué | non | non |
| Parties du corps | oui | oui | oui |
| Petits objets et outils | non (inchangé) | oui | oui |
| Limites proposées | aucune (inchangé) | 15 kg, 4 objets, 88 cm | 40 kg, 8 objets, 120 cm |

« Petits objets » = tout ce qui se porte (profil Grab) ou se tire (Pull), preuve ou non, et les outils posés. Ni les gants, ni un objet attaché à autre chose. La taille est la plus grande dimension de l'objet, pas de sa boîte dans le monde. Les parties du corps doivent tenir dans le sac : vérifier la taille réelle des bras et des jambes et ajuster.

### 3. Ce que voit la police
- Contenu d'un sac ou d'une armoire **fermé** : **pas vu**, ni à l'œil ni à la lampe UV.
- **Ouvert** : vu quand le regard touche le contenant, comme aujourd'hui pour la housse.
- **Housse** : inchangée (D029). Fermée et pleine dans la maison, elle est toujours vue.
- Une empreinte posée sur le contenant lui-même suit les règles ordinaires. Le sac en reçoit une s'il est porté sans gants ; l'armoire n'est jamais portée.

### 4. Reprendre un objet
- Sac ou armoire **ouvert**, non vide, visé : **F** ressort le dernier objet rangé, à côté du sac ou devant l'armoire, jamais dans un mur, dans le joueur, ni dehors. Prompt : « F : Reprendre (Couteau) ». Pas de place : message.
- L'objet sorti n'est pas ravalé aussitôt (même règle que T013).
- Un outil repris redevient un outil ordinaire, à ramasser avec F.
- La housse n'a pas cette action.

### 5. Le sac poubelle
- Se porte (Grab) **et se lance**. Intangible pour le joueur (D037, D045). Le contenu ralentit le joueur, avec la même formule que la housse et une masse de référence propre.
- Fermé et non vide dans une zone Dehors : tout son contenu est **évacué** (HorsZone), empreintes comprises, puis il disparaît. Une empreinte active collée au sac part avec lui.
- Ouvert : refusé, « Ferme le sac d'abord ». Fermé dans la zone ensuite : évacué, comme la housse (correctif R1 de T009).
- Vide : « Le sac est vide », il reste là. S'il porte une empreinte active : évacué quand même, avec elle.
- Un sac ouvert ne fuit pas et ne perd rien quand on le secoue. Cette règle reste propre à la housse.
- S'échapper avec le sac en main : son contenu est emporté (D026).

### 6. L'armoire
- Fixe, jamais déplacée. Deux portes qui s'ouvrent et se ferment, avec un mouvement simple. Les portes ne poussent ni le joueur, ni un objet, ni le policier.
- Fermée, elle bloque le regard comme un meuble plein. Prévoir la place d'un homme debout à l'intérieur (≈ 100 × 65 × 200 cm) pour T017, **sans rien écrire de T017**.

### 7. Restes jetés dehors sans contenant
Un corps ou une partie ne sort que dans une housse ou un sac. Jusqu'ici, lancer un bras par la fenêtre était refusé avec un message, mais le bras restait dehors, hors de vue de la police : c'était une façon de tricher.
**Règle :** au début de la ronde, toute preuve active, visible à l'œil nu, qui se trouve dans une zone Dehors est **vue** d'office (la police la trouve en arrivant). Cela vaut aussi pour la ronde simulée, et pour une housse ou un sac ouvert laissé dans la zone. Le message de refus le dit : « … la police le trouvera ».
Ce que le joueur emporte n'est pas concerné.

### 8. Vitesse de marche
La vitesse est recalculée dès qu'un élément entre dans un contenant porté ou en sort (limite notée après T013).

## Architecture attendue
- **`UComposantContenant`** (`ActorComponent`) : liste du contenu, ouvert / fermé, règles d'acceptation réglables, limites, rangement, sortie, masse, facteur de vitesse, évacuation. Il utilise `UComposantDepot` pour la détection.
- `AHousse` utilise ce composant et garde ce qui lui est propre : fuite, secousses, passage du corps. **Son comportement ne change pas.** Les réglages déjà enregistrés dans `BP_Housse` et dans les niveaux ne doivent pas être perdus : lister les valeurs modifiées avant de déplacer une propriété.
- `ASacPoubelle` et `AArmoire` : petites classes. Pas de système plus général que ces trois cas.
- Ceinture, prompt, zone Dehors, police et touche E interrogent le **composant**, au lieu d'un `Cast<AHousse>` par classe.
- `TrouverPlace`, `EstPlaceDehors` et `SortisRecemment` existent dans `Housse.cpp` : les déplacer, ne pas les recopier.
- Commande `Nettoyeur.Contenant` : état de tous les contenants. Les commandes `Nettoyeur.Housse` et `TestRanger` restent.

## Fichiers et assets autorisés
- Code : `Source/Nettoyeur/Corps/*`, `Mission/*`, `Outils/*`, `Evidence/*`, `Police/*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`, `InteractionComponent.*` si nécessaire, et un nouveau dossier `Contenants/`.
- Assets : nouveau dossier `Content/Nettoyeur/Contenants/` (`BP_SacPoubelle`, `BP_Armoire`), matériaux simples, placement dans `Lvl_FirstPerson`.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Se cacher dans l'armoire (T017) ; placement et équilibrage dans `L_Maison` (T019) ; modèles 3D (piste art).
- Police qui ouvre ou fouille un contenant ; sac qui se déchire ; odeur.

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement.
- [x] Sac : ouvrir, ranger un bras, un couteau et un outil, fermer, porter, lancer dehors → tout est évacué et le sac disparaît.
- [x] Refus corrects et avec message : corps entier, objet trop grand, trop lourd, trop nombreux, sac ouvert ou vide dehors.
- [x] Armoire : ouvrir, ranger, fermer ; portes sans collision gênante ; rien ne la déplace.
- [x] F ressort le dernier objet, au bon endroit ; il se reprend et se range à nouveau.
- [x] Un objet marqué d'une empreinte : elle entre, sort et s'évacue avec lui, avec toutes ses mains.
- [x] Police : contenu fermé non vu (œil et UV), contenu ouvert vu. Housse pleine : toujours vue.
- [x] Reste jeté dehors sans contenant : vu au début de la ronde, vraie ou simulée.
- [x] La vitesse change dès qu'un objet entre dans un contenant porté ou en sort.
- [x] Aucune régression : housse (T009, T013), zone Dehors, ceinture, gants, lampe UV, ronde. Sans rien faire : **47** points dans `L_Maison`, **44** dans `Lvl_FirstPerson`.
- [x] Log sans Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes de test (rappel)
- Pas de Python sur les delegates de jeu ; en jeu, `setnopec Classe Propriete Valeur`, jamais `set_editor_property`.
- Mesures dans un processus de jeu séparé, à 60 images/s fixes ; ronde à vitesse 1.
- Trois processus de jeu en parallèle au maximum, un seul s'il affiche une image. S'arrêter sous 4 Go libres sur C:.

## Réalisation gameplay-cpp (2026-12-28)
Code écrit, compilé (0 erreur, 0 avertissement) et essayé en jeu sans image, avec des formes simples du moteur. Détail et mesures : `doc/agents/gameplay-cpp.md`, entrée T016.

### Tranché par l'orchestrateur (2026-12-28) : 1, 2 et 3 acceptés ; 4 noté pour T019
1. **Taille maximale du sac : 88 cm** au lieu de 80. Une jambe mesure 85 cm. Bras 60 cm, tête 22 cm ; la chaise (90 cm) reste refusée.
2. **Touche G, ajout non écrit dans la fiche.** Si le joueur vise un contenant ouvert, G range l'outil dedans. Avant, G le posait à 70 cm devant le joueur, et il n'entrait dans le sac que de très près. Refusé, l'outil reste en main.
3. **Objet refusé dans une zone Dehors, ajout non écrit.** Il tombe sur place. Sans cela, un bras lancé fort traversait la zone et n'était plus jamais vu.
4. **Une armoire posée sur le trajet du policier l'arrête.** À prévoir pour T019.

### Étapes pour `editeur-contenu`
**A. Sac.**
1. Dans `Content/Nettoyeur/`, crée le dossier `Contenants`. Dedans : clic droit → **Classe Blueprint** → **Toutes les classes** → `SacPoubelle` → `BP_SacPoubelle`.
2. **MeshSac** et **MeshNoeud** : un matériau sombre simple. Ne change ni les formes, ni les échelles, ni la collision.
3. Clique sur **Contenant** et vérifie : *Masse Max* **15**, *Nombre Max* **4**, *Taille Max* **88**, *Masse Reference* **30**.
4. **Compiler**, **Enregistrer**.

**B. Armoire.**
1. Même dossier, même geste avec `Armoire` → `BP_Armoire`.
2. Les cinq panneaux et les deux portes : un matériau simple, une teinte différente pour les portes. Ne change pas la collision : le code règle celle des portes.
3. Clique sur **Contenant** et vérifie : *Masse Max* **40**, *Nombre Max* **8**, *Taille Max* **120**, *Sortie* **Devant**.
4. **Compiler**, **Enregistrer**.

**C. Placement dans `Lvl_FirstPerson`.** L'origine de l'armoire est **au sol**, celle du sac **au milieu**. L'avant de l'armoire est +X.
- `BP_Armoire` : **-400 / -250 / 200**, rotation **0**.
- `BP_SacPoubelle` : **-170 / 60 / 235**.

Ce sont les endroits de mes essais. Lance ensuite une ronde sans rien faire : elle doit donner **44** points, sans que le policier soit arrêté. Je ne l'ai pas mesuré avec ces deux objets en place. S'il bute, déplace l'objet et note-le ici.

**D. Écran.** Vérifie que trois lignes tiennent dans le prompt : « Clic droit (maintenir) : Porter », « E : Fermer le sac poubelle », « F : Reprendre (Couteau) ».

Rien à faire dans `BP_Housse`, `IMC_Default`, `WBP_Interaction` ni `L_Maison`.

### Procédure QA
Console : `Nettoyeur.Contenant` écrit l'état de tous les contenants.

| Vérifier | Attendu |
|---|---|
| E sur le sac, sur l'armoire | « Ouvrir » / « Fermer » avec le bon nom ; nœud visible sac fermé ; portes en 0,5 s |
| Lâcher un bras, un couteau dans le sac ouvert ; G avec le chiffon en le visant | rangés et cachés |
| Même chose, sac fermé | rien n'entre |
| Corps, caisse, serpillière dans le sac | « Trop grand » ou « Trop lourd pour le sac », une seule fois par dépôt ; la serpillière reste en main |
| Un cinquième objet | « Le sac est plein » |
| Gants, ou sac dans l'armoire | rien, sans message |
| F, contenant ouvert et visé | le dernier rangé ressort à côté (ou devant l'armoire), pas ravalé ; il se range à nouveau |
| F au fond d'un angle | « Pas de place pour le ressortir ici », ou une place libre ; jamais dans un mur ni dehors |
| Outil repris | se ramasse avec F |
| Porter le sac plein | plus lent ; la vitesse change si un objet entre ou sort |
| Sac fermé lancé dehors | tout est évacué, empreintes comprises ; le sac disparaît |
| Sac ouvert / vide dehors | « Ferme le sac d'abord », évacué si on le ferme / « Le sac est vide », il reste |
| Sac vide marqué d'une empreinte, dehors | évacué |
| Secouer le sac ouvert | rien ne sort, rien ne coule |
| S'échapper sac en main | contenu compté « emporté » |
| Se tenir dans l'encadrement, fermer l'armoire | les portes passent au travers, puis deviennent solides quand on s'écarte |
| Objet marqué d'une empreinte : ranger, reprendre | l'empreinte disparaît puis revient, avec toutes ses mains |
| Ronde : preuve dans un contenant fermé / ouvert | non vue / vue |
| Ronde : housse fermée et pleine dans la maison | vue |
| Bras lancé fort par une fenêtre | « Il faut un contenant fermé, sinon la police le trouvera » ; il tombe dans la zone ; vu au début de la ronde |
| Housse : ranger, fuite, secousse, évacuation, corps cloué | comme avant T016 |
| Sans rien faire, vitesse 1 | **47** dans `L_Maison`, **44** dans `Lvl_FirstPerson` |

**Pas encore testé :** tout le visuel, les vrais Blueprints, les touches physiques, une ronde complète avec l'armoire et le sac placés, une armoire tournée d'un angle quelconque ou redimensionnée. La lampe UV du policier sur un contenant n'a été vérifiée que par la fonction qui décide de ce qu'il voit, pas pendant une ronde.

## Réalisation editeur-contenu (2026-12-28)
Étapes A à D faites. Gestes, mesures et détails : `doc/agents/editeur-contenu.md`, entrée T016.

- **Assets créés :** `BP_SacPoubelle` (sac `MI_Policier_BleuFonce`, nœud `MI_Housse_Noir`) et `BP_Armoire` (panneaux `MI_Maison_Bois`, portes `MI_Maison_Blanc`). Aucun matériau créé, aucun asset existant modifié.
- **Positions dans `Lvl_FirstPerson`, celles prévues :** armoire **-400 / -250 / 200**, sac **-170 / 60 / 235**, rotation 0. Posés au sol, immobiles.
- **Ronde sans rien faire : 44 points**, policier jamais bloqué.
- **Avec ces deux objets :** ouvrir, ranger, fermer, rouvrir et reprendre marchent. Le prompt à trois lignes est lisible et entier en 1920 × 1080.

**À savoir**
1. Le policier **traverse le sac** au dernier segment de sa ronde (y = 30). Il n'est pas arrêté ; c'est seulement visuel. Pour l'éviter, déplacer le sac.
2. Un sac ouvert se reconnaissait seulement au nœud absent. **Corrigé depuis** par **MeshOuverture**, voir « Retouche avant QA ».

**Pas testé :** touches physiques, autre résolution, ronde avec les contenants ouverts ou pleins, évacuation dehors avec ces Blueprints.

## Retouche avant QA (orchestrateur, 2026-12-28)
- **Sac ouvert illisible :** il ressemblait à un cube plein. `ASacPoubelle` a maintenant **MeshOuverture**, une plaque sombre de 36 × 36 cm sur le dessus, visible seulement quand il est ouvert. Dans `BP_SacPoubelle`, clique sur **MeshOuverture**, puis mets `MI_Housse_Noir` dans **Matériaux → Élément 0**. **Compiler**, **Enregistrer**.
- Compilé, puis quatre captures regardées : fermé, ouvert vide, ouvert plein, porté ouvert.
- **Le policier traverse le sac** à la fin de sa ronde : accepté, c'est la règle des petits objets (D033, D045).

## Retouches après la QA (orchestrateur, 2026-12-28)
- **D3 corrigé :** viser l'empreinte découverte d'un contenant permet de l'ouvrir (E), de reprendre (F) et de ranger (G). Seule exception : avec le chiffon en main, E nettoie l'empreinte et n'ouvre pas.
- **D5 corrigé :** pendant la ronde, les lignes « E : Fermer » et « F : Reprendre » disparaissent.
- **O1 corrigé :** les mains ajoutées par le code ont le même réglage *Disallow Nanite* que celle du Blueprint. L'avertissement du moteur ne sort plus.
- **D1 et D2 corrigés** dans les journaux.
- **D4 et D6 laissés :** très rare pour l'un, simple nom pour l'autre. Notés pour T019.
- **Vérifié en jeu :** ouvrir, reprendre et nettoyer à travers l'empreinte ; lignes de la ronde ; rondes à 47 (`L_Maison`) et 44 (`Lvl_FirstPerson`).

## Ajout au périmètre : les contenants dans `L_Maison` (2026-12-28)
Prévu en T019, fait maintenant pour que le développeur valide T016 dans la vraie mission, comme pour T015. À la main : glisser chaque Blueprint depuis le **Navigateur de contenu** dans la vue, puis saisir la position dans **Détails** → *Transformation*.

| Objet (nom dans l'Organiseur) | Blueprint | Position | Rotation Z |
|---|---|---|---|
| `Sac_1` | `Contenants/BP_SacPoubelle` | 50 / 1150 / 25,5 | 0 |
| `Sac_2` | `Contenants/BP_SacPoubelle` | 50 / 1215 / 25,5 | 0 |
| `Armoire_Chambre` | `Contenants/BP_Armoire` | 560 / 1355 / 0 | −90 |

Les sacs sont dans l'entrée, près de la porte. L'armoire est contre le mur de la chambre, à l'écart du trajet du policier. L'ancien bloc gris `Chambre_Armoire` reste en place : c'est une cachette de la mission, à revoir en T019.

**Mesuré :** sans rien faire, toujours **47 points**, ronde finie sans blocage. Sac et armoire : ouvrir, ranger, reprendre, porter le sac plein (552 cm/s avec un bras). Quatre captures regardées.
**Vu sur les captures :** « Video memory has been exhausted », environ 290 Mo de trop, avec Blender ouvert et d'autres essais en cours. Cause possible des ralentissements notés après T015, à confirmer en T019.

## Fil pédagogique
- **Ce que le joueur voit :** il ouvre un sac poubelle, y met un couteau et un bras, le ferme et le lance par la fenêtre : tout a disparu. Il peut aussi cacher un objet dans une armoire fermée.
- **L'idée en mots simples :** c'est comme ranger sa chambre avant l'inspection des parents. Tout mettre dans l'armoire marche, si on ferme la porte. Et si on jette un jouet cassé par la fenêtre, ils le trouveront en rentrant : il faut d'abord le mettre dans un sac.
- **Ce qu'on apprend :** écrire une règle une seule fois dans un composant, puis s'en servir pour trois objets différents ; cacher un objet au lieu de le détruire ; attacher un objet à un autre ; chercher une place libre avant de faire réapparaître quelque chose. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) créer un composant avec une liste d'objets et un état ouvert ou fermé ; 2) quand un objet tombe dedans et que c'est ouvert, le cacher et l'attacher ; 3) refuser ce qui est trop grand, trop lourd ou de trop, avec un message ; 4) ressortir le dernier objet rangé dans une place libre ; 5) dire à la police d'ignorer ce qui est dans un contenant fermé ; 6) construire le sac et l'armoire autour du composant. Détail : entrées T016 de `doc/agents/gameplay-cpp.md` et `editeur-contenu.md`.
- **Pièges rencontrés :**
  - Le sac ouvert ressemblait à un cube plein. Le code marchait, mais le joueur ne pouvait pas le savoir : une plaque sombre a suffi.
  - Une jambe ne rentrait pas : elle mesure 85 cm et la limite était à 80. Mesure les vrais objets avant de choisir une limite.
  - Un bras lancé fort traversait la zone dehors et n'était jamais trouvé. Il fallait l'arrêter dans la zone.
  - Une empreinte de main sur le sac empêchait de l'ouvrir : le jeu visait la main, pas le sac dessous.
- **Pour aller plus loin :** change *Masse Max* et *Nombre Max* du composant **Contenant** dans `BP_SacPoubelle`. Combien de sacs faut-il alors pour vider la maison ? Ou invente une valise, avec le même composant.
