# T015 — Traces du joueur : pas dans le sang et empreintes

**Statut :** ✅ Validée par le développeur (2026-12-28), sous réserve de la correction des empreintes, faite et mesurée le même jour. D2, D5 et D6 reportés en T018, voir `doc/agents/qa.md`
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
- L'empreinte suit le sort de son objet : évacué dehors ou emporté, elle ne reste ni dans la maison ni au score de la police.
- Un objet ordinaire (caisse) jeté dehors est évacué s'il porte une empreinte active ; sans empreinte, rien ne change pour lui.
- Elle ne gêne ni la visée, ni la prise, ni la physique de l'objet. Une fois découverte, elle se nettoie au chiffon.

### 4. L'écran de résultat
- Une ligne détaille les traces du joueur : pas, empreintes, sang répandu ; pour chacun, combien il en reste et combien la police en a vu.
- Rien à afficher : la ligne le dit simplement, ou n'apparaît pas.

## Fichiers et assets autorisés
- Code : `Source/Nettoyeur/Evidence/*`, `Outils/*`, `Corps/ComposantDepot.*`, `Corps/Housse.*`, `Mission/*`, `PreuveNettoyable.*`, `InteractionComponent.*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`, et de nouveaux fichiers si nécessaire.
- Assets : `Content/Nettoyeur/Preuves/`, `Materiaux/`, `Outils/`, `DA_Mission_Maison` (la case des gants seulement), `DA_Mission_Test` (à créer : copie, case décochée, pour `Lvl_FirstPerson`), `BP_FirstPersonCharacter` (*Class Defaults* seulement), `WBP_Ceinture` (contour noir des textes, ajout de l'orchestrateur), placement dans `Lvl_FirstPerson`.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Traces du policier, gants souillés ou à changer, chaussures à nettoyer, séchage du sang.
- Empreintes sur les portes, les murs et les boutons.
- Placer gants et lampe dans `L_Maison`, et l'équilibrage (T019).
- Le défaut D1 de T014 (T018). Le modèle 3D des gants (piste art).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement.
- [x] Marcher dans le sang puis en sortir laisse des pas gauche et droit, bien orientés, de plus en plus pâles, qui s'arrêtent après le nombre réglé.
- [x] Contourner le sang, le nettoyer avant de passer, sauter, marcher sur une trace de pas : aucune nouvelle trace.
- [x] Les traces de pas se voient, se nettoient, et comptent pour la police selon leur intensité.
- [x] Sans gants, porter ou tirer un objet y laisse une seule empreinte UV, au bon endroit, qui le suit. Rien sur les outils, la housse et le corps.
- [x] Avec gants : aucune empreinte. Les gants se mettent avec F et l'écran l'indique.
- [x] Une empreinte sur un objet évacué ou emporté n'est pas vue par la police.
- [x] L'écran de résultat détaille les traces du joueur, avec des nombres justes.
- [x] `L_Maison` : joueur ganté dès le départ, toujours 40 points sans rien faire. `Lvl_FirstPerson` : toujours 44.
- [x] Aucune régression : porter, tirer, lancer, nettoyage, ceinture, lampe UV, housse, zone Dehors, ronde.
- [x] Log sans Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes de test (rappel)
- Pas de Python sur les delegates de jeu ; en jeu, `setnopec Classe Propriete Valeur`, jamais `set_editor_property`.
- Mesures dans un processus de jeu séparé, à 60 images/s fixes ; ronde à vitesse 1.
- Trois processus de jeu en parallèle au maximum, un seul s'il affiche une image.

## Réalisation gameplay-cpp (2026-12-23)
Code écrit, compilé (0 erreur, 0 avertissement) et essayé en jeu sans image, avec des formes provisoires. Détail et mesures : `doc/agents/gameplay-cpp.md`, entrée T015.

### À trancher avant le câblage
**`Lvl_FirstPerson` et `L_Maison` utilisent la même fiche, `DA_Mission_Maison`.** Cocher la case des gants pour `L_Maison` gantera aussi le joueur dans `Lvl_FirstPerson` : on ne pourra plus y tester ni les gants ni les empreintes.
Proposition : dupliquer la fiche en `DA_Mission_Test` (case décochée) et la donner au `ConfigMission` de `Lvl_FirstPerson`. **Accepté par l'orchestrateur le 2026-12-23.**

Autre point : « rangé dans la housse » ne peut pas arriver aujourd'hui. La housse n'accepte que le corps et ses parties, qui ne reçoivent pas d'empreinte. **Règle et critère corrigés ; le cas se posera en T016 avec les autres contenants.**

### Étapes pour `editeur-contenu`
**A. Blueprint des pas.** `DA_TypePreuve_TracePas` fait apparaître `BP_PreuveNettoyable`, un cube de 80 cm : trop grand.
1. `Content/Nettoyeur/Preuves/` → clic droit → **Classe Blueprint** → **Toutes les classes** → `PreuveNettoyable` → `BP_Preuve_TracePas`.
2. **MeshPreuve** : *Static Mesh* = `Cube` (moteur, `/Engine/BasicShapes/`) ; *Échelle* = **0,28 / 0,11 / 0,005**. La longueur du pied suit X, les orteils vers **+X**. Matériau : celui de `rendu`, en attendant `M_Tache`.
3. **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_TracePas`. **Compiler**, **Enregistrer**.
4. `DA_TypePreuve_TracePas` → *Classe A Apparaitre* = `BP_Preuve_TracePas`. **Enregistrer**. Ne pas changer le reste (gravité 3, éponge et serpillière).

La collision et la position sont réglées par le code.

**B. Joueur.** `BP_FirstPersonCharacter` → composant **TracesJoueur** → panneau **Détails** :
- *Traces | Pas* → *Type Preuve Trace Pas* = `DA_TypePreuve_TracePas` ;
- *Traces | Empreintes* → *Type Preuve Empreinte* = `DA_TypePreuve_Empreinte`.

**Compiler**, **Enregistrer**. Ne pas toucher au graphe. Tant que ce n'est pas fait, le journal affiche un avertissement et aucune trace n'est créée.

**C. Gants.** `Content/Nettoyeur/Outils/` → clic droit → **Classe Blueprint** → **Toutes les classes** → `Gants` → `BP_Gants`. Matériau de **MeshGants** au choix (cube de 20 x 12 x 3 cm). En poser un dans `Lvl_FirstPerson`, près des autres outils, posé sur le sol (Z ≈ **211,5**).

**D. Fiche de mission.** `DA_Mission_Maison` → *Mission | Regles* → cocher ***Le joueur commence avec des gants***. Puis : clic droit sur `DA_Mission_Maison` → **Dupliquer** → `DA_Mission_Test`, case **décochée**. `Lvl_FirstPerson` → acteur `ConfigMission` → fiche de mission = `DA_Mission_Test`.

**E. Écran.** Vérifier que « Poids : 2,3 kg  |  Gants mis » tient à côté de la ceinture, et que la longue ligne des traces tient dans `WBP_Resultat`.

### Besoins pour `rendu`
- **Matériau de la trace de pas**, slot 0, avec un paramètre scalaire nommé exactement **`Progression`**, valeur par défaut **0**. Le code envoie `1 − intensité` : 0 pour le premier pas, 0,83 pour le sixième, 1 quand il est nettoyé. Il doit rendre la trace **plus pâle** ; un simple effacement par seuil, comme celui du sang, la trouerait.
- **Un seul dessin, celui du pied droit**, orteils vers +X. Le pied gauche est le même acteur avec une échelle Y négative.
- **Empreinte de main :** le matériau actuel convient. Elle est réduite sur les petits objets (6 cm sur le couteau).

### Procédure QA
Console : `Nettoyeur.Traces` écrit l'état des semelles, des gants et de chaque trace. `Nettoyeur.Traces gants` met les gants.

| Vérifier | Attendu |
|---|---|
| Traverser une tache et continuer tout droit | 6 pas, gauche et droit, tous les 70 cm ; le premier à 70–100 cm du bord ; intensités 1 ; 0,83 ; 0,67 ; 0,5 ; 0,33 ; 0,17 |
| Contourner, sauter, nettoyer avant, remarcher sur ses pas | aucune nouvelle trace |
| Passer sur la housse posée au sol, ou dans la zone Dehors | pas de trace à cet endroit |
| Éponge ou serpillière sur un pas | il s'efface |
| Porter ou tirer sans gants | une empreinte, invisible sans la lampe UV ; elle suit l'objet |
| Reprendre l'objet | toujours une seule |
| Lampe UV, puis viser l'empreinte | « Il faut : Chiffon » et la ligne pour porter ou tirer ; l'objet se prend encore |
| La nettoyer, puis reprendre l'objet | une nouvelle empreinte |
| Outil, housse, corps, tête, bras | aucune empreinte |
| F sur les gants | « F : Mettre les gants », puis « Gants mis » ; ceinture et vitesse inchangées |
| Gants mis, porter et tirer | aucune empreinte |
| Jeter dehors un objet marqué | l'objet et l'empreinte disparaissent ; `Evacuee=oui`, `VuePolice=non` |
| S'échapper en tenant un objet marqué | objet et empreinte comptés « emportés » |
| Écran de résultat | nombre de pas, empreintes et taches restants et vus ; « aucune » sans trace |
| `L_Maison` sans rien faire, vitesse 1 | gants mis au départ ; **40** points |
| `Lvl_FirstPerson` sans rien faire, vitesse 1 | **44** points |

**Pas encore testé :** tout le visuel, les vrais Blueprints, la touche F physique, un pas sur une pente ou une marche.

## Réalisation editeur-contenu (2026-12-23)
Étapes A à E faites. Gestes et mesures : `doc/agents/editeur-contenu.md`, entrée T015.

| Asset | Fait |
|---|---|
| `Preuves/BP_Preuve_TracePas` | créé ; cube 0,28 / 0,11 / 0,005, `M_Tache` provisoire |
| `Preuves/Types/DA_TypePreuve_TracePas` | *Classe A Apparaitre* = `BP_Preuve_TracePas` |
| `BP_FirstPersonCharacter` | les deux types donnés à **TracesJoueur** |
| `Outils/BP_Gants` | créé ; `MI_Policier_Bleu` provisoire |
| `Mission/DA_Mission_Maison` | case des gants cochée |
| `Mission/DA_Mission_Test` | créée ; identique, case décochée |

Dans `Lvl_FirstPerson` : `BP_Gants` posé en **180 / 70 / 211,5** ; `ConfigMission` utilise `DA_Mission_Test`. Rien d'autre n'est déplacé ni ajouté. `L_Maison` n'est pas modifiée.

**Mesuré :** 44 points dans `Lvl_FirstPerson`, 40 dans `L_Maison` (joueur ganté au départ) ; aucun Warning ni Error du jeu. « Gants mis » et la ligne des traces tiennent à l'écran en 1920 × 1080 ; aucun widget modifié.

**Pour `rendu` :**
- Mettre le matériau des pas sur **MeshPreuve** de `BP_Preuve_TracePas`, élément 0. Avec `M_Tache`, les six pas ont tous la même couleur.
- Le sol de test est orange très vif, avec un reflet presque blanc à l'ouest de la tache : y vérifier que les pas pâles restent visibles.
- Le cube fait 0,5 cm d'épaisseur : ses côtés se voient de près.

**Pour `qa` :**
- **Six pas sur sol plat :** pars de l'est de `BP_TacheSang_1` (x ≈ 215, y = 0) et marche vers l'ouest, vers le corps cloué. Les pas vont de x = 26 à x = −324. Vers l’est, le joueur est arrêté vers x = 283 (sans doute par le tableau), après un seul pas.
- **Marche et rampe :** depuis `BP_TacheSang_2`, marche vers l'ouest à y = −150.
- **Objets :** à porter `BP_ObjetGrab_Test1`, `BP_ObjetGrab_SansLancer`, `BP_Seau` ; à tirer `BP_ObjetPull_Test`.
- **Pas testé ici :** touche F physique, autres résolutions, lampe UV et chiffon sur une empreinte du joueur, évacuation, serpillière sur un pas, saut.

**À décider :** ajouter un contour noir au texte du poids dans `WBP_Ceinture` ? Blanc sur sol très clair, il se lit mal. Non appliqué.

## Réalisation rendu (2026-12-23)
Graphe, gestes et mesures : `doc/agents/rendu.md`, entrée T015.

| Asset | Fait |
|---|---|
| `Materiaux/M_TracePas`, `MI_TracePas` | créés ; semelle dessinée par calcul, éclairée comme le sol, pâlit avec `Progression` |
| `Preuves/BP_Preuve_TracePas` | élément 0 = `MI_TracePas` ; *Cast Shadow* décoché |
| `Materiaux/M_Empreinte` | corrigé : sur un petit objet, la main est réduite au lieu d'être coupée |
| `Outils/BP_Gants` | inchangé : les matériaux clairs existants le confondent avec les outils blancs |

**Observé en jeu :** six pas visibles et de plus en plus pâles dans les deux niveaux, gauche et droit symétriques, aucun bord de cube, nettoyage à l'éponge sans trou.

**Deux défauts viennent du code, non corrigés :**
1. **Les doigts de l'empreinte sont couchés** sur tous les objets : le code oriente l'axe +X, le dessin pointe vers +Y.
2. **Sur le seau visé d'en haut, l'empreinte flotte** au-dessus de l'ouverture.

**À vérifier par `qa` :** serpillière sur un pas, chiffon sur l'empreinte du couteau, traces superposées, fluidité en temps réel.

## Retouches avant QA (orchestrateur, 2026-12-23)
- Les doigts de l'empreinte pointent maintenant dans le bon sens, et la main ne flotte plus au-dessus du seau : elle va sur le flanc. Les deux défauts signalés par `rendu` plus haut ne valent plus.
- `TextePoids` et `TexteMessage` de la ceinture ont un contour noir.

## Retouches après la première QA (orchestrateur, 2026-12-23)
- **D1** : la main repose toujours en entier sur l'objet.
- **D3** : « 0 vu », « 0 empreinte ». **D4** : journaux à jour.
- **O1, ajouté au périmètre** (`InteractionComponent.cpp`, fonction `Grab`) : un clic droit très bref ne projette plus l'objet. Le défaut est sans doute plus ancien que T015, mais il gâche tout objet qu'on touche.
- **D2, reporté en T018** avec le D1 de T014 : une empreinte peut être vue à travers un petit objet.

## Ajout au périmètre : les nouveautés de T014 et T015 dans `L_Maison` (2026-12-24)
Demande du développeur avant de valider : « mets les nouvelles features dans le niveau maison ». C'était prévu en T019. Placé par script dans l'éditeur ; à la main, glisser chaque Blueprint depuis le **Navigateur de contenu** dans la vue, puis saisir la position dans **Détails** → *Transformation* :

| Objet (nom dans l'Organiseur) | Blueprint | Position | Réglages |
|---|---|---|---|
| `Outil_LampeUV` | `Outils/BP_Outil_LampeUV` | 300 / 1160 / 2,3 | *Rotation* Y = 90 (couchée au sol) |
| `Gants` | `Outils/BP_Gants` | 300 / 870 / 1,8 | — |
| `Seau_SdB` | `Props/BP_Seau` | 1345 / 1150 / 0,3 | — |
| `Empreinte_TableCuisine` | `Preuves/BP_Preuve_Empreinte` | 1682 / 463 / 75 | *Échelle* 0,25 / 0,25 / 0,02 |

`DA_Mission_Maison` → *Mission | Règles* → **Le joueur commence avec des gants** : **décoché**. Le joueur trouve maintenant ses gants dans l'entrée.

**Mesuré en jeu le 2026-12-24 (orchestrateur) :**
- sans rien faire, ronde complète : **47 points** au lieu de 40 (l'empreinte de la table compte 7, vue depuis l'arrêt 6) ; la police finit sa ronde sans être gênée par le seau ;
- seau porté sans gants : 1 empreinte ; après F sur les gants : 0 ;
- lampe et chiffon ramassés ; empreinte de la table invisible sans lampe, trouvée avec, effacée en 4 essuyages ;
- trois captures regardées : entrée, salle de bain, table. Aucun avertissement du jeu dans le journal.

Le critère « `L_Maison` : joueur ganté dès le départ, 40 points » ci-dessus est donc remplacé par : **sans gants au départ, 47 points**.

## Dernière retouche : une main sur chaque côté (orchestrateur, 2026-12-28)
Remarque du développeur : « les empreintes ne se posent pas sur les objets portés ». Elles y étaient, mais d'un seul côté, souvent caché après la chute de l'objet.
- Un objet saisi sans gants porte maintenant une main sur chaque face assez grande. C'est toujours **une seule preuve de 7 points**, effacée d'un seul nettoyage.
- Un message prévient : « Sans gants : tu laisses tes empreintes ».
- **Mesuré :** 23 prises, 23 découvertes à la lampe UV. Détail dans `doc/agents/gameplay-cpp.md`.
- Pas repassé par l'agent `qa` : contrôlé par l'orchestrateur, avec l'accord du développeur pour enchaîner.

## Fil pédagogique
- **Ce que le joueur voit :** s'il marche dans le sang, il laisse des pas de plus en plus pâles. S'il porte un objet sans gants, il y laisse des mains invisibles, que la lampe UV montre. S'il met les gants, plus rien.
- **L'idée en mots simples :** c'est comme rentrer du jardin avec les chaussures pleines de boue. Le premier pas est très sale, le suivant un peu moins, et après quelques pas il n'y a plus rien. Pour les mains, pense à un verre propre qu'on attrape avec des doigts gras : la trace reste, même si on ne la voit pas tout de suite. Le nettoyeur peut donc salir la scène qu'il est venu nettoyer.
- **Ce qu'on apprend :** mesurer un chemin parcouru avec une minuterie ; créer un objet pendant le jeu ; coller un objet à un autre pour qu'il le suive ; la normale d'une surface (la direction qui en sort) et le produit vectoriel, pour poser une main à plat et dans le bon sens ; la différence entre la collision simple et la vraie forme. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) toutes les 0,05 s, regarder si les pieds touchent du sang ; 2) si oui, charger les semelles pour 6 pas ; 3) tous les 70 cm, poser un pas, gauche puis droit, moins fort que le précédent ; 4) quand un objet est saisi sans gants, chercher où le joueur regarde et y poser une main ; 5) en poser une sur chaque autre côté ; 6) créer les gants, que F fait enfiler ; 7) compter les traces sur l'écran de fin. Détail : entrées T015 de `doc/agents/gameplay-cpp.md`, `editeur-contenu.md` et `rendu.md`.
- **Pièges rencontrés :**
  - « Ça ne marche pas » voulait dire « ça ne se voit pas ». L'empreinte existait, mais l'objet roulait dessus en tombant. Le journal du jeu a donné la réponse : regarde toujours ce qui s'est vraiment passé avant de corriger.
  - La main flottait au-dessus du seau : pour la physique, un seau est bouché comme une boîte. Il a fallu tester la vraie forme.
  - Les doigts étaient couchés, car le dessin et le code n'avaient pas choisi la même direction pour « devant ».
  - Un clic très court envoyait le seau à 17 m de haut : l'objet était tiré par un ressort tendu d'un seul coup. On tend maintenant le ressort petit à petit.
- **Pour aller plus loin :** change *Nombre Pas* et *Distance Entre Pas* du composant `TracesJoueur` dans `BP_FirstPersonCharacter`. Avec 20 pas, peux-tu encore réussir la mission ? Ou invente des surchaussures, l'équivalent des gants pour les pieds.
