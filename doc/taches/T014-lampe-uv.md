# T014 — Lampe UV et découverte des preuves

**Statut :** ✅ Validée par le développeur le 2026-12-23
**Agents :** `gameplay-cpp`, puis `editeur-contenu` (outil, placement de test), puis `rendu` (lumière et apparence UV), puis `qa`
**Branche :** `tache/T014-lampe-uv`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** étape 8, §7.1 (mode détection), §5.5 (visibilité) ; D014, D019, D025, D043, D046
**Dépend de :** T013 (mergée)

## Objectif
Certaines preuves ne se voient pas à l'œil nu. Le joueur les trouve avec une lampe UV, puis les nettoie. La police a la même lampe à ses arrêts : une preuve oubliée peut donc le trahir.

## Règles (D046)

### 1. La lampe
- C'est un outil de la ceinture comme les autres : F pour la ramasser, 1 à 4 ou molette pour la prendre en main, G pour la lâcher.
- **Clic gauche** l'allume et l'éteint quand elle est en main et que le joueur ne porte rien. Quand il porte un objet, le clic gauche garde son rôle : armer le lancer (D019).
- Elle s'éteint quand elle est rangée ou lâchée. Pas de batterie.
- Elle ne nettoie rien et ne change aucun score.
- Une aide à l'écran indique la touche quand la lampe est en main.

### 2. Les preuves « UV seulement »
- **Pas encore découverte :** invisible, et impossible à viser. Aucun prompt ne doit la trahir.
- **Dans le faisceau** (cône et portée réglables, sans mur entre les deux) : elle apparaît nettement et devient **découverte** (`MarquerDecouverte`).
- **Découverte, hors du faisceau :** une marque discrète reste visible, et la preuve peut être visée et nettoyée. C'est nécessaire, car le joueur n'a qu'un outil en main : il doit pouvoir ranger la lampe et prendre le chiffon.
- Une preuve nettoyée ne réapparaît pas, même sous la lampe.
- L'état (découverte) reste dans `UEvidenceComponent` ; l'apparence le suit (GDD §5.2).

### 3. La police
- À ses **arrêts**, et seulement là, le policier éclaire aussi à l'UV : une preuve « UV seulement » dans son champ de vision, à portée de lampe et sans obstacle, est vue et compte dans la suspicion.
- La portée de sa lampe UV est réglable et plus courte que sa vue normale. En marchant, il ne voit pas les preuves UV.
- Elle est vue que le joueur l'ait découverte ou non.
- Le joueur doit comprendre ce qui se passe : à l'arrêt, la lumière du policier devient violette.
- La ronde simulée, sans policier, garde la règle actuelle (elle ne voit pas les preuves UV).

### 4. Le seau se porte et se redresse (ajout demandé par le développeur, 2026-12-23)
- `BP_Seau` se **porte** (clic droit maintenu) au lieu de se tirer, et se lance comme les autres petits objets.
- Quand on le prend, il se **redresse** tout seul : un seau renversé par un objet lancé peut être remis debout.
- Le redressement est un réglage par objet, désactivé par défaut. Les autres objets gardent leur inclinaison.

## Fichiers et assets autorisés
- Code : `Source/Nettoyeur/Outils/*`, `Evidence/*`, `Police/*`, `PreuveNettoyable.*`, `InteractionComponent.*`, `InteractionProfileComponent.*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`.
- Assets : `Content/Nettoyeur/Outils/` (`BP_Outil_LampeUV`, `DA_Outil_LampeUV`), `Content/Nettoyeur/Materiaux/`, `Content/Nettoyeur/Preuves/`, `BP_Policier`, `Content/Nettoyeur/Props/BP_Seau` (profil d'interaction), `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` (*Class Defaults* seulement, étape C ; graphe inchangé), placement dans `Lvl_FirstPerson`, `WidgetReticule.*` (nouvelle forme demandée par le développeur, 2026-12-23), disposition et lisibilité des textes de `WBP_HudMission` et `WBP_Interaction` (ajout accepté par le développeur, 2026-12-23), intensité de `PointLight_Orange` dans `Lvl_FirstPerson` (ajout du 2026-12-23 : elle noie le violet), `L_Maison` (retrait de `Empreinte_TableCuisine` seulement).
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Créer des empreintes ou des traces de pas en jeu (T015).
- Un résidu UV laissé par le sang nettoyé : règle à décider avec le développeur, au plus tôt en T015.
- Placer la lampe et des preuves UV dans `L_Maison`, et l'équilibrage (T019). **Exception :** `Empreinte_TableCuisine`, déjà dans la cuisine, est retirée de `L_Maison` jusqu'à T019. Sinon, la police la verrait (7 points) alors que le joueur n'a pas de lampe pour la trouver. Sa position et ses réglages sont notés pour la remettre.
- Le modèle 3D définitif de la lampe (piste art).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement.
- [x] La lampe se ramasse, se prend, s'allume, s'éteint, se range et se lâche. Le clic gauche arme toujours le lancer quand on porte un objet.
- [x] Une preuve UV non découverte est invisible et n'affiche aucun prompt, même en la visant.
- [x] Sous la lampe, elle apparaît et devient découverte ; derrière un mur ou hors du cône, non.
- [x] Une fois découverte, elle se nettoie au chiffon, lampe rangée. Nettoyée, elle ne réapparaît plus.
- [x] À un arrêt, la police voit une preuve UV à portée, et la suspicion augmente de sa gravité. En marchant, hors de portée, derrière un mur ou nettoyée : non.
- [x] Allumer la lampe ou découvrir une preuve ne change ni la suspicion ni le score de détection.
- [x] Le seau se porte. Pris couché ou retourné, il se redresse en main et se repose debout. Il n'affiche plus « Tirer ». Les autres objets portés gardent leur inclinaison.
- [x] Aucune régression : preuves visibles à l'œil nu, ceinture, nettoyage, lancer, ronde. Dans `L_Maison`, toujours 40 points sans rien faire.
- [x] Log sans Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de Python sur les delegates de jeu, pas de `set_editor_property` en PIE, le fichier enregistré fait foi.
- Ronde à vitesse 1. L'éditeur en arrière-plan tourne à environ 3 images/s : préférer un processus de jeu séparé pour les mesures.
- Trois processus de jeu en parallèle au maximum.

## Réalisation gameplay-cpp (2026-12-23)
Code écrit, compilé (0 erreur, 0 avertissement) et essayé en jeu sans image. Détail et mesures : `doc/agents/gameplay-cpp.md`, entrée T014.

### Décision : `Empreinte_TableCuisine` retirée de `L_Maison` jusqu'à T019
Avec elle, `L_Maison` donnait 47 points sans rien faire au lieu de 40 : la police la voyait à l'UV (7 points) à l'arrêt du point 6, alors que ce niveau n'a pas de lampe pour le joueur. Elle est retirée ; la ronde redonne **40** (mesuré).

**Pour la remettre à l'identique en T019 :**

| Réglage | Valeur |
|---|---|
| Blueprint à glisser dans `L_Maison` | `Content/Nettoyeur/Preuves/BP_PreuveNettoyable` |
| Nom dans l'Organiseur | `Empreinte_TableCuisine` |
| Dossier de l'Organiseur / tags | `Preuves` / aucun |
| Position | **1682 / 463 / 75** (sur la table de la cuisine ; le pivot est un coin du cube) |
| Rotation / Échelle | 0 / 0 / 0 ; **0,25 / 0,25 / 0,02** |
| **ComposantPreuve** → *Type Preuve* | **`DA_TypePreuve_Empreinte`**, seul réglage changé à la main (gravité 7, nom et « UV seulement » en découlent) |
| Mesh, matériau, collision | ceux du Blueprint : `SM_Cube`, `M_Tache`, *BlockAllDynamic* |
| Attachée à / attachés | aucun |

En T019, mettre en plus *Pawn* sur **Ignore**, comme les empreintes de `Lvl_FirstPerson`. Ce n'était pas le cas avant le retrait.

### Étapes pour `editeur-contenu`
**A. Data Asset.** `Content/Nettoyeur/Outils/` → clic droit → **Divers** → **Data Asset** → `ToolDataAsset` → `DA_Outil_LampeUV` : *Nom Affiche* = `Lampe UV` ; *Poids* = **0,5** (proposition) ; *Devient Souille* = décoché. Ne l'ajouter à aucune liste *Outils Compatibles*.

**B. Blueprint.** Même dossier → clic droit → **Classe Blueprint** → **Toutes les classes** → `OutilLampeUV` → `BP_Outil_LampeUV`. Ne pas dupliquer le chiffon : la classe parente serait fausse.
1. **MeshOutil** : *Static Mesh* = `Cylinder` (moteur) ; *Échelle* ≈ (0,04 ; 0,04 ; 0,2) ; un matériau existant.
2. **Class Defaults** → *Donnees Outil* = `DA_Outil_LampeUV` ; *Rotation En Main* : Y (Pitch) = **−90**, pour coucher le cylindre vers l'avant. Ajuster *Decalage En Main* à l'œil.
3. Vérifier *Allowed Interactions* = [Ramasser].
4. Ne pas déplacer **LumiereUV** : le code la replace devant la caméra. **Compiler**, **Enregistrer**.

**C. Touche.** `BP_FirstPersonCharacter` → **Class Defaults** → *Outils | Entrees* → *Action Allumer Outil* = **`IA_Lancer`**. Ne pas toucher au graphe. **Compiler**, **Enregistrer**.

**D. Seau.** `BP_Seau` → **InteractionProfile** → *Allowed Interactions* : retirer **Pull**, ajouter **Grab** et **Launch** ; cocher ***Redresser En Main***. **Compiler**, **Enregistrer**. Ne pas toucher à la collision (*Pawn* = Ignore) ni à la masse.

**E. Placement dans `Lvl_FirstPerson`.** Une `BP_Outil_LampeUV` près des autres outils. Une empreinte UV existe déjà en (−40 ; 220 ; 210). En ajouter une sur un mur, une derrière un mur, et une à moins de 500 cm d'un arrêt du policier, dans son regard. Chaque empreinte : `BP_PreuveNettoyable`, *Type Preuve* = `DA_TypePreuve_Empreinte`, plate. Mettre le canal **Pawn** sur *Ignore* : une fois découverte, elle ne doit pas bloquer le joueur.

### Besoins pour `rendu`
- **Matériau d'empreinte** avec un paramètre scalaire nommé exactement **`Revelation`**, valeur par défaut **1**, dans le slot 0. Le code envoie 1 dans le faisceau et *Intensite Marque UV* (0,25) hors du faisceau. Un paramètre `Progression` (0 à 1), comme celui du sang, anime l'effacement s'il existe.
- **Lampe du joueur :** composant **LumiereUV** → couleur, intensité, *Inner Cone Angle*. *Outer Cone Angle* et *Attenuation Radius* sont écrasés au lancement par *Demi Angle Faisceau* et *Portee Faisceau*.
- **Lampe du policier :** `BP_Policier` → **Class Defaults** → *Policier | Lampe*. Ne pas régler le composant **LumiereLampe** : le code l'écrase. Vérifier que la tête et la casquette ne font pas d'ombre dans le faisceau.

### Procédure QA
Console : `Nettoyeur.LampeUV` écrit l'état de la lampe et de chaque preuve UV ; `Nettoyeur.LampeUV 1` ou `0` l'allume ou l'éteint.

| Vérifier | Attendu |
|---|---|
| Viser une empreinte non découverte | rien à l'écran, aucun prompt ; `Decouverte=non Visable=non` |
| Lampe en main | ligne « Clic gauche : Allumer la lampe », puis « Éteindre la lampe » |
| L'éclairer à moins de 400 cm | elle apparaît ; `Decouverte=oui SousLampe=oui` ; `Nettoyeur.Score` inchangé |
| Derrière un mur, à plus de 400 cm, à plus de 20° du centre de l'écran | `Decouverte=non` |
| Détourner la lampe | `SousLampe=non Visable=oui`, marque discrète |
| Prendre le chiffon, E | la lampe s'éteint ; l'empreinte s'efface et ne revient pas sous la lampe |
| Porter un objet, lampe allumée, puis clic gauche | la lampe se range, le lancer s'arme |
| Ranger, G, quitter la maison | la lampe s'éteint |
| Seau debout, couché, retourné | il se porte ; droit en 1 s environ ; reposé debout ; pas de « Tirer » |
| Caisse ou morceau de corps penché | garde son inclinaison en main |
| Ronde dans `L_Maison`, vitesse 1 | lampe blanche en marche, violette à l'arrêt ; aucune preuve vue à la lampe UV ; total **40** |
| Ronde dans `Lvl_FirstPerson`, vitesse 1 | journal `voit la preuve Empreinte_ArretPolice … a la lampe UV` à l'arrêt du point 3 ; total **44** |
| Même ronde, empreinte nettoyée | elle n'est pas vue |

Pour changer un réglage en jeu, utiliser `setnopec Classe Propriete Valeur` : `set_editor_property` reconstruit l'acteur et fausse l'essai.

**Pas encore testé :** tout le visuel, le paramètre `Revelation`, le vrai Blueprint de la lampe, la touche physique, quitter la maison lampe allumée, une ronde dans `Lvl_FirstPerson`, une preuve UV dans une housse.

## Réalisation editeur-contenu (2026-12-23)
Étapes A à F faites. Gestes et mesures : `doc/agents/editeur-contenu.md`, entrée T014.

| Asset | Réglages |
|---|---|
| `DA_Outil_LampeUV` (créé) | `Lampe UV`, 0,5 kg, *Devient Souille* décoché, pas d'icône |
| `BP_Outil_LampeUV` (créé, parent `OutilLampeUV`) | `Cylinder`, échelle 0,04 / 0,04 / 0,2, matériau `MI_Corps_Metal` (provisoire) ; *Rotation En Main* Pitch −90 ; *Decalage En Main* 45 / 25 / −25 (défaut gardé) |
| `BP_FirstPersonCharacter` | *Action Allumer Outil* = `IA_Lancer` |
| `BP_Seau` | [Grab, Launch], *Redresser En Main* coché ; *Pawn* = Ignore et 1,2 kg inchangés |
| `L_Maison` | `Empreinte_TableCuisine` retirée, les 102 autres acteurs inchangés |

**Acteurs de `Lvl_FirstPerson`** (centre de l'objet) :

| Acteur | Centre | À quoi il sert |
|---|---|---|
| `BP_Outil_LampeUV` | 250 / −85 / 212 | la lampe, couchée entre l'éponge et la caisse |
| `Empreinte_Mur` | 100 / 350 / 300 | face avant de `Mur_Cachette`. **Vue aussi par la police**, à l'arrêt du point 4 |
| `Empreinte_DerriereMur` | 100 / 370 / 300 | face arrière du même mur, juste derrière l'autre : ne doit pas être trouvée depuis l'avant |
| `Empreinte_ArretPolice` | −150 / −60 / 210 | au sol. Vue par la police à l'arrêt du point 3 (−150 ; −280), à 2,2 m |
| `BP_PreuveNettoyable` (déjà là) | 0 / 260 / 211 | en partie **sous** la caisse `BP_ObjetPull_Test` : tirer la caisse avant de l'éclairer. Non vue par la police |
| `BP_Seau` (déjà là, non déplacé) | 50 / −190 / 211 | debout au sol, place logique pour un objet à porter |

Les trois nouvelles font 25 × 25 × 0,5 cm. Les quatre ont *Pawn* = Ignore.

**Pour `rendu` :**
- Les empreintes utilisent `M_Tache` (matériau de `BP_PreuveNettoyable`). Pour l'instant, une empreinte découverte a le même aspect dans le faisceau et en dehors.
- Sur les murs, l'axe **+Z local** des empreintes regarde vers l'extérieur du mur. Le motif doit donc être sur la face du dessus du cube, comme au sol.
- `BP_Outil_LampeUV` → **LumiereUV** : valeurs du C++ (60 candelas, violet). Sous l'éclairage orange très fort de `Lvl_FirstPerson`, le faisceau se voit à peine : l'intensité est à revoir.

**Pour `qa` :**
- À 60 images/s, ronde de `Lvl_FirstPerson` sans rien faire : **44 points, 7 preuves vues**, dont `Empreinte_ArretPolice` et `Empreinte_Mur` à la lampe UV. `L_Maison` : **40 points, 11 preuves**.
- La lampe est fine : viser d'assez près (moins de 1,8 m), en regardant vers le bas.
- Après F, l'outil est rangé : il faut appuyer sur 1 pour le prendre en main (comportement existant).
- Dans l'éditeur en arrière-plan (3 images/s), le seau n'a pas fini de se redresser en 2 s. À 60 images/s, il est droit. Mesurer à 60.

**Pas testé :** la vraie touche de la souris (l'action `IA_Lancer` a été envoyée par script), le nettoyage d'une empreinte au chiffon avec ces assets, G avec la lampe allumée, `Empreinte_DerriereMur` éclairée depuis l'arrière, l'empreinte sous la caisse.

## Réalisation rendu (2026-12-23)
Détail, graphe et mesures : `doc/agents/rendu.md`, entrée T014.

- **`M_Empreinte` / `MI_Empreinte`** (créés) : une main de 20 cm dessinée par calcul. Verte et nette à `Revelation` = 1, gris-vert et discrète à 0,25, invisible à 0. `Progression` la troue peu à peu.
- **`BP_Preuve_Empreinte`** (créé, enfant de `BP_PreuveNettoyable`) : **le réglage unique des empreintes**. `DA_TypePreuve_Empreinte` → *Classe A Apparaitre* pointe dessus, donc celles de T015 l'utiliseront sans C++ de plus. Pour en poser une à la main, glisser ce Blueprint.
- **`Lvl_FirstPerson`** : les 4 empreintes sont maintenant des `BP_Preuve_Empreinte` (mêmes noms, positions et tailles).
- **Lampe du joueur :** violet plus bleu, 120 cd, bord doux. **Policier :** blanc froid 80 cd en marche, violet 350 cd à l'arrêt.

**Pour `qa` :**
- Juger les couleurs dans `L_Maison`. Dans `Lvl_FirstPerson`, la lumière orange (8 000 cd) noie le violet, sauf à l'ombre, par exemple derrière `Mur_Cachette`.
- Entre 3 et 4 m, l'empreinte brille mais le rond violet ne se voit presque plus : le code arrête la lumière exactement à la portée. À corriger en C++ si cela gêne.
- Vérifier à 60 images/s le bord des faisceaux, granuleux à 3 images/s.
- En T019, remettre `Empreinte_TableCuisine` avec `BP_Preuve_Empreinte`, pas `BP_PreuveNettoyable`.

**Pas testé :** rendu fluide à 60 images/s, ronde complète dans `L_Maison`, empreinte sous la caisse, jeu empaqueté.

## Retouches avant QA (orchestrateur, 2026-12-23)
- **Lumière de la lampe du joueur :** *Attenuation Radius* = portée de détection × 1,5 (600 cm). La **détection reste à 400 cm**. Entre 4 et 6 m, une lueur faible éclaire donc sans rien trouver. Les notes plus haut sur la lumière invisible entre 3 et 4 m ne valent plus.
- **`PointLight_Orange` de `Lvl_FirstPerson` :** 8 000 → 60 cd. Les couleurs peuvent maintenant se juger aussi dans ce niveau.

## Résultat QA (2026-12-23)
Validé, sans défaut bloquant. Rapport : `doc/agents/qa.md`. Défauts mineurs :
- **D1 :** une empreinte à moins de 5 cm sous un sol peut être trouvée. Reporté au début de T018, car aucun recouvrement n'existe encore.
- **D2 :** l'aide de la lampe (vert clair, sans fond) se lit mal sur un mur clair. Le chronomètre, trop près du viseur depuis T007, cache le bas de l'empreinte visée. **Corrigé** avec l'accord du développeur : chronomètre en haut de l'écran, contour noir sur les textes.
- **D3 :** journaux dépassés sur trois points. Corrigé.

### Ajouts après la QA (orchestrateur, 2026-12-23)
- `WBP_HudMission`, `WBP_Interaction` : voir D2.
- Réticule redessiné d'après l'image du développeur (`WidgetReticule`, réglage `Rayon`).

Ces ajouts ne sont pas passés par l'agent `qa` : compilation et captures en jeu seulement.

## Tests du développeur
Dans `Lvl_FirstPerson`, **Play** :
1. Vise le mur clair, à gauche de la grosse caisse : rien, aucun prompt.
2. **F** sur la lampe, **1**, **clic gauche** : une main verte apparaît. Derrière le mur : une autre main.
3. Recule : la main cesse de briller vers 4 m.
4. Lampe allumée, prends la petite caisse (**clic droit maintenu**), puis **clic gauche** : la lampe s'éteint, le lancer s'arme.
5. Prends le chiffon, essuie une main 4 fois (**E**), puis rééclaire-la : rien ne revient.
6. Lance la caisse sur le seau pour le renverser, puis prends-le : il se redresse. Avance contre un mur : il ne le traverse pas.
7. **S'échapper** : la lampe du policier est blanche en marche, violette à l'arrêt.

8. À l'écran : chronomètre en haut, aide lisible, nouveau réticule. Sa taille te convient-elle ?

Dans `L_Maison` : échappe-toi tout de suite, tu dois avoir **40 points**.

## Fil pédagogique
- **Ce que le joueur voit :** une lampe violette fait apparaître des mains vertes, invisibles à l'œil nu. Une fois trouvées, elles laissent une marque discrète, que l'on efface au chiffon. La police a la même lampe : elle devient violette quand le policier s'arrête. Et un seau renversé se remet debout quand on le prend.
- **L'idée en mots simples :** c'est comme un message à l'encre invisible. Il est déjà sur la feuille, mais il faut la bonne lampe pour le lire. Dans le jeu aussi, l'empreinte est là depuis le début : la lampe ne la crée pas, elle la montre. Et si tu ne l'effaces pas, quelqu'un d'autre peut arriver avec la même lampe.
- **Ce qu'on apprend :** une lumière en cône (Spot Light) ; savoir si un point est dans un cône, assez près et sans mur devant ; répéter une action avec une minuterie plutôt qu'à chaque image ; cacher un objet sans le faire disparaître du jeu ; changer un matériau avec un paramètre ; redresser un objet par le plus court chemin ; ancrer un texte à un bord de l'écran ; dessiner des lignes et des arcs. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) créer l'outil lampe, enfant de la classe des outils, avec une Spot Light ; 2) le clic gauche l'allume et l'éteint ; 3) dix fois par seconde, chercher les empreintes dans le cône ; 4) garder l'empreinte cachée et impossible à viser tant qu'elle n'est pas découverte ; 5) dessiner la main dans un matériau avec un paramètre `Revelation` ; 6) donner la même recherche au policier, seulement à l'arrêt ; 7) cocher *Redresser En Main* sur le seau. Détail : entrées T014 de `doc/agents/gameplay-cpp.md`, `editeur-contenu.md` et `rendu.md`.
- **Pièges rencontrés :**
  - La lampe trouvait une main à 4 m, mais sa lumière ne se voyait plus après 3 m : Unreal l'affaiblit jusqu'à zéro à sa portée maximale. On a donné à la lumière une portée plus longue que la recherche.
  - On ne voyait presque pas le violet dans le niveau de test. La lampe n'y était pour rien : une autre lumière était 130 fois trop forte. Avant de changer un objet, regarde ce qu'il y a autour.
  - Une main posée sous le sol, jusqu'à 5 cm, peut encore être trouvée : la petite marge qui aide à voir les empreintes plates est trop généreuse. À corriger avant les tapis (T018).
  - Le chronomètre cachait la main visée : sa position était mesurée depuis le centre de l'écran, pas depuis le haut.
  - Les pointes du réticule sortaient en pointillés, car elles étaient faites de petits morceaux mis bout à bout. Des lignes emboîtées ont réglé le problème.
- **Pour aller plus loin :** change *Demi Angle Faisceau* dans `BP_Outil_LampeUV` : à 8°, chercher devient un vrai travail de détective ; à 40°, c'est trop facile. Ou invente une autre preuve invisible, par exemple un message sur un mur.
