# T016 — Contenants : housse, sacs poubelle, armoire

**Statut :** En cours (démarrée le 2026-12-28)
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
| Limites proposées | aucune (inchangé) | 15 kg, 4 objets, 80 cm | 40 kg, 8 objets, 120 cm |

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
- [ ] Compilation sans erreur ni avertissement.
- [ ] Sac : ouvrir, ranger un bras, un couteau et un outil, fermer, porter, lancer dehors → tout est évacué et le sac disparaît.
- [ ] Refus corrects et avec message : corps entier, objet trop grand, trop lourd, trop nombreux, sac ouvert ou vide dehors.
- [ ] Armoire : ouvrir, ranger, fermer ; portes sans collision gênante ; rien ne la déplace.
- [ ] F ressort le dernier objet, au bon endroit ; il se reprend et se range à nouveau.
- [ ] Un objet marqué d'une empreinte : elle entre, sort et s'évacue avec lui, avec toutes ses mains.
- [ ] Police : contenu fermé non vu (œil et UV), contenu ouvert vu. Housse pleine : toujours vue.
- [ ] Reste jeté dehors sans contenant : vu au début de la ronde, vraie ou simulée.
- [ ] La vitesse change dès qu'un objet entre dans un contenant porté ou en sort.
- [ ] Aucune régression : housse (T009, T013), zone Dehors, ceinture, gants, lampe UV, ronde. Sans rien faire : **47** points dans `L_Maison`, **44** dans `Lvl_FirstPerson`.
- [ ] Log sans Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes de test (rappel)
- Pas de Python sur les delegates de jeu ; en jeu, `setnopec Classe Propriete Valeur`, jamais `set_editor_property`.
- Mesures dans un processus de jeu séparé, à 60 images/s fixes ; ronde à vitesse 1.
- Trois processus de jeu en parallèle au maximum, un seul s'il affiche une image. S'arrêter sous 4 Go libres sur C:.

## Fil pédagogique
*(À compléter à la fin de la tâche.)*
