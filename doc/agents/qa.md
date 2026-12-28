# Journal — qa

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

---

## QA T016 — Contenants : housse, sac poubelle, armoire — 2026-12-28
**Verdict :** ✅ **Validé QA**. Aucun défaut bloquant. Six défauts mineurs (D1 à D6), dont deux de documentation à corriger avant la clôture.
Commit vérifié : `2e176bc`. Rien n'a été corrigé, enregistré ni commité par la QA.

### Comment les tests ont été faits
- **Mesures :** processus de jeu séparés, à 60 images/s fixes, ronde à vitesse 1. Les vraies *Input Actions* sont envoyées par script.
- **Vrais Blueprints :** `BP_SacPoubelle` et `BP_Armoire`, placés dans `Lvl_FirstPerson` ou apparus par script dans `L_Maison`.
- **Raccourcis :** beaucoup d'objets sont lâchés dans le contenant par script, sans passer par la main du joueur. Les vraies prises et les vrais lancers sont signalés.
- **Images :** neuf captures en 1920 × 1080, sept regardées.
- **Aucune vraie souris, aucun clavier.**

### Compilation
Éditeur fermé, sources marquées comme modifiées pour forcer la recompilation, puis `Build.bat` : 6 unités recompilées, `Result: Succeeded`, 0 erreur, 0 avertissement.

### Critères d'acceptation
- [x] **Compilation** — ci-dessus.
- [x] **Sac, de l'ouverture à l'évacuation** — bras, couteau et outils rangés. Sac fermé réellement lancé par la fenêtre du salon : contenu évacué, 4 empreintes sur 4 évacuées, sac disparu. Même résultat dans la zone de `Lvl_FirstPerson`.
- [x] **Refus** — corps « Trop grand », caisse « Trop lourd », serpillière « Trop grand », 5e objet « Le sac est plein ». Dehors : « Ferme le sac d'abord », puis évacué quand on le ferme ; « Le sac est vide », il reste. Un seul message, même si l'objet rebondit.
- [x] **Armoire** — essayée à 0, 37, 90, 143, 217 et 301°. Un joueur, une caisse ou un corps dans l'encadrement n'est pas déplacé ; les portes redeviennent solides quand il s'écarte. Caisse lancée à 1 500 cm/s contre elle : déplacement 0.
- [x] **F** — le dernier rangé sort le premier, n'est pas ravalé, se range à nouveau. Placements au hasard : 190 sorties correctes et 19 refus justifiés ; jamais sous le sol, dans un mur ni dehors. Voir D4.
- [x] **Empreinte à plusieurs mains** — objet pris de 4 côtés, 6 composants de main avant, pendant et après. Non découverte, elle le reste ; découverte, elle revient visible. Reprise, elle s'essuie en 4 coups, comme sur un objet jamais rangé.
- [x] **Police** — vraies rondes, tableau ci-dessous.
- [x] **Reste jeté dehors** — bras seul sous la fenêtre du salon : vu dès le premier instant de la vraie ronde, et vu en ronde simulée.
- [x] **Vitesse** — sac porté : 600 → 480 (jambe) → 432 (+ bras) → 426 cm/s (+ couteau), égal au calcul à chaque ajout. Housse qui perd le corps en main : 348 → 600.
- [x] **Aucune régression** — **47** (`L_Maison`) et **44** (`Lvl_FirstPerson`) ; détail plus bas.
- [x] **Log** — aucun Warning ni Error des catégories du jeu. Un avertissement du moteur, antérieur à T016 : voir O1.
- [ ] **Journaux, notions, Fil pédagogique** — D1 et D2 à corriger. Le Fil est écrit par l'orchestrateur à la clôture : ce n'est pas un défaut.

| Vraie ronde | Contenu | Résultat |
|---|---|---|
| `L_Maison`, sac et armoire fermés | bras, couteau, lampe, chaise | non vus, ni à l'œil ni à l'UV |
| `L_Maison`, ouverts | les mêmes | vus |
| `L_Maison`, empreinte **sur** un sac fermé | — | vue à l'UV |
| `L_Maison`, housse fermée et pleine | corps démembré | vu, 12 points |
| `L_Maison`, bras seul dans la zone Dehors | — | vu, 4 points |
| `Lvl_FirstPerson`, contenants placés | fermés / ouverts | contenu non vu / vu |

Policier jamais arrêté dans ces rondes. En ronde simulée, la housse et le bras dehors sont vus aussi : 48 points sur 55, et les 7 qui manquent sont ceux de l'empreinte de la cuisine.

### Non-régression
- **Housse :** secousses identiques à avant T016, à 3 cm près. Corps cloué refusé, puis accepté une fois décloué au pied-de-biche. Corps tiré (R) avalé. Fuite en marchant, évacuation, « La housse est vide » : conformes. Elle refuse toujours couteau et seau ; F n'y fait rien ; G pose l'outil à côté.
- **Nettoyage, ceinture, gants, lampe UV, porter, tirer :** suite de T015 identique, une fois le sac écarté de la zone de l'essai.
- **Zone Dehors :** caisse marquée et outil évacués comme avant.

### Cas limites testés
| Cas | Résultat |
|---|---|
| Clics brefs sur le sac | pire cas (3 images) : 55 cm de haut, 2 m de côté ; contenu gardé. Comme la housse |
| F dans un angle | « Pas de place », ou une place libre |
| Objet tenu au début de la ronde | reste en main, se lâche normalement ; rien ne se range pendant la ronde |
| Sac tenu dans la zone Dehors | pas évacué tant qu'il est tenu, évacué une fois lâché. E n'agit pas quand on tient un objet (règle existante) |
| Deux sacs ouverts côte à côte | aucun ne prend le contenu de l'autre |
| Sac ouvert contre une housse ouverte | un bras repris avec F peut tomber dans la housse |
| S'échapper sac en main | contenu et empreintes comptés « emportés » |
| G vers un contenant | ouvert : rangé ; refusé ou fermé : l'outil reste en main |
| Lampe UV allumée puis G | s'éteint, rangée, reprise éteinte |
| Sac ouvert lancé doucement | peut rester sur le rebord de la fenêtre : il est déjà dans la zone |

### Captures
- **Sac :** fermé (nœud) et ouvert (plaque sombre) se distinguent tout de suite.
- **Armoire :** fermée, le joint des portes est fin mais visible ; ouverte, l'intérieur se lit bien. Le contenu est invisible : c'est la règle, et le prompt F le signale.
- **Refus :** « Trop lourd pour le sac » lisible au-dessus de la ceinture. Prompt à trois lignes entier.

### Défauts mineurs
1. **D1, documentation (`gameplay-cpp`).** Son §7 dit qu'une empreinte rangée dans un contenant **ouvert** peut être vue à la lampe UV du policier. **Observé :** non vue en vraie ronde, et le code l'exclut. L'objet, lui, est bien vu. Corriger la phrase, ou décider que l'empreinte doit être vue.
2. **D2, documentation (orchestrateur).** `MeshOuverture` n'est décrite que dans la fiche, dans aucun journal. `editeur-contenu.md` et la fiche (« À savoir », point 2) disent encore qu'un sac ouvert se reconnaît seulement au nœud absent.
3. **D3, empreinte sur le sac.** Porter le sac sans gants, le poser, découvrir l'empreinte à l'UV, prendre le chiffon et viser le centre du sac du côté de la main. **Attendu :** pouvoir ouvrir. **Observé :** ni E ni F, depuis 3 points de vue sur 16 ; le prompt demande le chiffon. Contournement : viser le dessus ou un autre côté. Gênant, pas bloquant.
4. **D4, reprise collé au sac.** 1 fois sur 48, le couteau ressort sous le bord du joueur : il part à 64 cm et le joueur est poussé de 10 à 21 cm.
5. **D5, prompt pendant la ronde.** « E : Fermer » et « F : Reprendre » restent affichés alors qu'ils ne font rien.
6. **D6, nom générique.** Pour le seau et la caisse : « F : Reprendre (Objet) ».

**O1, hors T016.** Avec l'image, le log répète `LogStaticMesh: Warning: Invalid material [MID_MI_Empreinte_0] used on Nanite static mesh [SM_Cube]` dès qu'une empreinte est découverte (200 lignes sur un essai). Présent dans les essais de T015. Cause probable : les mains ajoutées par le code n'ont pas *Disallow Nanite*, contrairement au mesh réglé dans le Blueprint.

### Relecture du code
Lisible. `TrouverPlace`, `EstPlaceDehors` et `SortisRecemment` sont déplacés, pas recopiés. Ceinture, prompt, zone et police interrogent le composant. L'armoire n'utilise *Tick* que pendant le mouvement des portes. Pointeurs vérifiés. Rien à signaler.

### Relecture de la documentation
Sections de la convention présentes, gestes refaisables à la main, liens et ancres de `doc/notions.md` valides. Restent D1 et D2.

### Pas testé
Vraie souris et vrai clavier ; autre résolution que 1920 × 1080 ; armoire redimensionnée ; version empaquetée.

### Procédure de validation pour le développeur
1. Ouvre `Lvl_FirstPerson`, **Play**. Vise le sac, **E** : le nœud disparaît, le dessus devient sombre.
2. Lâche le couteau dans le sac, puis essaie la caisse : « Trop lourd pour le sac ».
3. **F** : le couteau ressort. Range-le, ferme avec **E**, porte le sac (clic droit) et lance-le dans la zone DEHORS : il disparaît.
4. Va à l'armoire, **E**. Range un bras, mets-toi dans l'encadrement et ferme : tu ne dois pas être poussé. Recule, avance : les portes te bloquent.
5. Prends un outil, vise un contenant ouvert, **G** : il est rangé.
6. Sans gants, porte le sac, pose-le, découvre l'empreinte à la lampe UV, puis essaie de l'ouvrir en visant son centre. Dis si D3 te gêne.
7. Dans `L_Maison`, lance un bras seul par une fenêtre, puis échappe-toi : le bras doit compter parmi les preuves vues.

---

## QA T015 — Traces du joueur : pas dans le sang et empreintes — 2026-12-23
**Verdict :** ✅ **Validé QA au second passage** (commit `dd862d3`). D1, D3 et O1 sont corrigés. Restent D2 (reporté en T018) et deux détails mineurs, D5 et D6.
Premier passage : commit `4f9c654`, renvoyé pour D1. Rien n'a été corrigé, enregistré ni commité par la QA.

### Second passage — `dd862d3`
**Méthode.** Pour comparer, la version d'avant a été compilée dans une copie temporaire, supprimée ensuite. « Avant » et « après » viennent donc du même script. `-Rebuild` du nouveau code dans cette copie : 0 erreur, 0 avertissement.

**D1, la main sur l'objet : corrigé.** Onze points de la main dessinée sont comparés au mesh.

| Objet | Prises | Mains avec un point dans le vide |
|---|---|---|
| Seau debout, couché (deux sens), retourné, penché | 70 | **0** |
| Caisse portée, caisse tirée | 19 | **0** |
| Chaise, lampe (`L_Maison`) | 13 | **0** |
| Couteau (les deux niveaux) | 20 | 4 : voir D5 |

Captures regardées : seau pris couché par le flanc, couché par l'ouverture, retourné, debout, et caisse. La main est entière et collée. Sur un seau pris couché ou à l'envers, les doigts pointent vers le bas une fois le seau redressé : c'est logique.

**O1, le clic bref : corrigé.** Six objets, clics de 1 à 15 images.

| Pire cas | Avant, 60 images/s | Après, 60 | Après, 30 | Après, 120 |
|---|---|---|---|---|
| Seau : montée / vitesse | 1 715 cm / 1 942 cm/s | 60 / 344 | 86 / 412 | 28 / 236 |
| Caisse | 846 / 1 399 | 39 / 270 | 63 / 363 | 36 / 268 |
| Couteau | 557 / 1 338 | 28 / 237 | 40 / 326 | 23 / 220 |
| Bras | 246 / 975 | 15 / 202 | 20 / 238 | 11 / 171 |
| Housse | 1 707 / 3 579 | 117 / 634 | 161 / 750 | 56 / 372 |

La housse garde le plus grand écart : à 30 images/s, un clic de 3 images la déplace de 2,7 m.

**Ce qui dépend de `Grab`**

| Vérifié | Résultat |
|---|---|
| Prise de 1,3 à 2,9 m de l'œil | l'objet arrive en main en 0,15 à 0,43 s (avant : 0,02 à 0,25 s) ; même position finale ; vitesse maximale 689 cm/s au lieu de 5 221 |
| Lancer, regard stable | 1er choc entre 6 et 38 cm du marqueur de l'arc (centre de l'objet), comme avant. Puissance 0,1 à 1,0 : résultats identiques à avant |
| Molette | +3 crans = 45°, −6 crans = −90°, aussi juste après la prise |
| Objet derrière un autre (2 cas), contre un mur (3 cas) | pris ; il pousse moins l'objet de devant ; ne traverse pas le mur |
| Pris en courant (600 cm/s) | seau, bras, caisse : plus aucun à-coup (18 cm par image au plus, contre 75). Couteau : voir D6 |
| Seau couché ou retourné | redressé en 0,30 à 0,93 s, comme avant |
| Housse portée, vide ou pleine | identique ligne à ligne (`O13`) |

**D3 : corrigé.** Lu à l'écran après une partie : « 0 pas (0 vu), 1 empreinte (0 vue), 0 tache de sang (0 vue) ».

**Non-régression.** `suite`, `O13` et `detect` identiques ligne à ligne. `lampe` et `seau` : petits écarts de position et de temps seulement. Sort des objets et nettoyage (seau, couteau, caisse) : conformes. Rondes sans rien faire : **44** et **40**. Log : aucun Warning ni Error du jeu, sauf celui de mon script.

**Relecture.** Code lisible, fonctions courtes, commentaires utiles, pas de doublon. Une mesure du journal est à corriger : « clics sur le couteau » visait en fait la caisse (lignes `focus` de `tap.txt`). Le tableau ci-dessus la remplace. `gameplay-cpp` §5 dit encore « posée sur l'ouverture du seau ».

*La suite décrit le premier passage.*

### Comment les tests ont été faits
- **Mesures :** processus de jeu séparés, sans image, à 60 images/s fixes, sur les assets enregistrés. Les vraies *Input Actions* sont envoyées par script. Le joueur et les objets sont souvent placés par script.
- **Images :** rendu hors écran en 1920 × 1080, captures regardées.
- **`L_Maison` sans gants :** case de la fiche décochée en mémoire seulement.
- **Aucune vraie souris, aucun clavier.**

### Compilation
Éditeur fermé, `Build.bat … -Rebuild` : `Result: Succeeded`, 0 erreur, 0 avertissement.

### Critères d'acceptation
- [x] **Compilation** — ci-dessus.
- [x] **Pas en sortant du sang** — 6 pas, gauche et droit alternés à 9 cm de l'axe, tous les 70 cm ; intensités 1 ; 0,83 ; 0,67 ; 0,5 ; 0,33 ; 0,17. Voir le tableau.
- [x] **Aucune nouvelle trace** — contourner à 80 cm, tache nettoyée avant, sauter par-dessus, remarcher sur ses pas : 0 à chaque fois.
- [x] **Visibles, nettoyables, comptés** — visibles sur les captures des deux niveaux. Éponge : 4 essuyages. Serpillière : 2. Chiffon refusé. La police compte 3 points × intensité.
- [x] **Une empreinte par objet, au bon endroit** — une seule, elle suit (écart 0,00 cm), rien sur les outils, la housse et le corps. Dépassait du seau (D1) ; corrigé au second passage.
- [x] **Gants** — F avec la ceinture pleine (4/4) : mis. Poids 5,5 kg et vitesse 420 cm/s inchangés ; « Poids : 5.5 kg | Gants mis ». Ensuite, 0 empreinte sur 4 objets.
- [x] **Évacué ou emporté** — caisse, seau, couteau et chaise jetés dehors ; couteau et lampe emportés : empreintes non vues, 0 « restante ».
- [x] **Écran de résultat** — nombres justes dans les 6 parties du tableau plus bas. Accord de « 0 » (D3) : corrigé.
- [x] **Rondes sans rien faire** — `L_Maison` **40**, ganté au départ ; `Lvl_FirstPerson` **44**, sans gants.
- [x] **Aucune régression** — ci-dessous.
- [x] **Log** — aucun Warning ni Error du jeu, sauf un, provoqué par mon script (commande de test sur une caisse, qui n'est pas une preuve).
- [ ] **Journaux, notions, Fil pédagogique** — sections complètes, liens des notions valides. Il ne reste que le Fil, qui se remplit à la validation.

| Pas | Obtenu |
|---|---|
| Tout droit, en diagonale, à reculons | 6 pas ; cap 0° pour une marche à 0°, 45° pour 45° |
| En tournant (110°/s) | le cap suit la marche à 4° près |
| Housse pleine portée (283 cm/s), puis très lent (90 cm/s) | 6 pas, même espacement |
| Marche de 10 cm et rampe, dans les deux sens | posés sur le sol, couchés sur la rampe (27°) |
| Immobile 5 s ou piétiner sur la tache | 0 pas |
| Sauter depuis la tache | 0 en l'air ; les 6 pas commencent après l'atterrissage |
| Tache nettoyée sous les pieds | les semelles restent sales : 6 pas en partant, puis plus rien |
| Portes de `L_Maison` | les pas passent de l'entrée au couloir et au salon ; porte d'entrée : arrêté par le bloqueur, 1 pas devant |
| Zone Dehors / housse posée sur le chemin | pas de trace à cet endroit |
| Plafond | 40 créés, pas un de plus, même après un nettoyage |

| Empreintes | Obtenu |
|---|---|
| Caisse portée ou tirée, chaise | à plat (0,3 à 0,4 cm du mesh), doigts vers le haut sur un flanc, vers l'avant du joueur sur le dessus |
| Couteau | 6 cm, à plat, doigts vers l'avant |
| Lampe de `L_Maison`, seau debout | sur le flanc ; un bord de la plaque s'écarte de 3 à 4 cm de la paroi ronde (limite acceptée) |
| Lampe UV | trouvée de face, sur les trois objets essayés (seau, couteau, caisse) |
| Chiffon | seau, caisse et couteau nettoyés en 4 essuyages, joueur debout. Seau et caisse repris ensuite : une nouvelle empreinte, une seule active |
| Viser l'empreinte, joueur debout | possible de 60 à 250 cm sur le seau et la caisse, de 60 à 210 cm sur le couteau |
| Reprendre l'objet à travers elle, puis lancer | possible sur les trois objets |
| Objet détruit | empreinte détruite, total inchangé |
| Caisse sans empreinte posée dehors | reste là, comme avant ; même chose si son empreinte est nettoyée |

| Ronde à vitesse 1 | Calcul | Mesuré | Ligne des traces à l'écran |
|---|---|---|---|
| `Lvl_FirstPerson`, 2 pas, 1 tache, caisse touchée | 44 + 2,5 + 3 + 2 + 7 = 58,5 | **58,5** | 6 traces : 2 pas (2 vus), 1 empreinte (1 vue), 1 tache (1 vue) |
| `L_Maison`, une traversée, chaise touchée | 40 + 10,5 + 7 = 57,5 | **57,5** | 7 traces : 6 pas (6 vus), 1 empreinte (1 vue), 0 tache |
| `L_Maison`, chaise marquée dehors, lampe marquée emportée | 40 − 3 − 3 = 34 | **34** | 2 traces : 0, 0, 0 |
| `L_Maison`, 9 pas, 3 objets touchés, couteau sorti de sa cachette | 40 + 6 + 18 + 21 = 85 | **85** | 12 traces : 9 pas (9 vus), 3 empreintes (3 vues), 0 tache |
| `Lvl_FirstPerson`, 5 pas restants, empreinte non vue | 44 + 8,5 = 52,5 | **52,5** | 5 pas (5 vus), 1 empreinte (0 vue) (lu dans le log) |
| `Lvl_FirstPerson`, objets marqués jetés dehors, couteau emporté | 44 − 6 = 38 | **38** | 6 traces : 0 pas, 1 empreinte (0 vue), 0 tache |

Les totaux 57,5 et 34 ont été écrits **avant** la ronde. Les autres ont été recalculés après, à partir des preuves vues.

### Non-régression
Scripts de T014 rejoués : `seau`, `O13` (housse), `pol2` et `murs` identiques ligne à ligne. `suite`, `lampe`, `detect` et `ronde2` diffèrent par le score en %, et `ronde2` par 5 pas vus en plus : le joueur du script laisse maintenant des traces. Dans `lampe`, un prompt « Il faut : Serpillière ou Éponge » apparaît là où il n'y en avait pas ; c'est sans doute un pas sous le réticule, je ne l'ai pas vérifié. Les quatre empreintes placées sont toujours trouvées, entières et nettes.

### Cas limites testés
- F sur les gants en portant une caisse : refusé, comme pour un outil. Les gants n'effacent pas l'empreinte déjà laissée.
- Deux taches à 300 cm : le compte repart à 6. Monté sur le lit : un pas sur le lit.
- **Police et seau :** à l'arrêt, elle voit la main tournée vers elle, et aussi celle du côté opposé : D2.

### Défauts
**D1 — moyen, visuel (`gameplay-cpp`) : la main dépasse du seau dans le vide.** *Corrigé.*
Le seau est couché et on le prend par le côté de l'ouverture : la paume reste en l'air au-dessus du bord une fois le seau redressé. Sur 24 prises d'un seau couché, 6 dépassent de plus de 2 cm (jusqu'à 7,3). Sur 24 prises d'un seau debout, 8 dépassent du bord d'environ 3 cm (bout des doigts), quand on vise 2° à côté du centre.
*Reproduire :* couche le seau, place-toi devant l'ouverture, clic droit maintenu une demi-seconde, relâche, éclaire à la lampe UV.
*Cause probable, lue dans le code :* l'empreinte n'est ramenée sur la face que si celle-ci est plate dans le repère de l'objet ; la paroi du seau est inclinée.

**D2 — mineur (`gameplay-cpp`) : une empreinte est vue à travers un petit objet.** *Ouvert, reporté en T018.*
La lampe du joueur la trouve en éclairant le dos du seau ou de la caisse de 40 cm. La police aussi : 4 seaux dont la main lui tournait le dos ont été vus. Tourner l'objet ne cache donc rien. Pas sur la caisse de 1 m. *Cause probable :* le second point visé est 3 cm au-dessus de l'empreinte, donc au ras du bord de l'objet. Même famille que D1 de T014, à traiter en T018.

**D3 — mineur (`gameplay-cpp`) : accord avec zéro.** *Corrigé.* L'écran écrit « 0 vus », « 0 empreintes (0 vues) », « 0 taches ». En français, zéro prend le singulier. Singulier et pluriel sont justes à partir de 1.

**D4 — mineur (documentation) : journaux en retard.** *Corrigé, sauf une ligne de `gameplay-cpp` §5.* `rendu` §5 et §7 décrit encore les doigts couchés et la main en l'air ; `gameplay-cpp` §5 et §7 (« Limite visuelle ») aussi ; `editeur-contenu` §7 parle encore du texte du poids sans contour.

**D5 — mineur, visuel (`gameplay-cpp`) : la main dépasse sur la tranche du couteau.** 4 prises sur 20. Si on vise le côté fin du couteau, la main de 6 cm est plus large que lui et dépasse d'environ 1 cm. *Cause probable :* on essaie les quatre côtés, jamais le dessus. Pas de capture.

**D6 — mineur, plus ancien que la retouche (`gameplay-cpp`) : le couteau saute quand on le prend en courant.** En courant droit dessus, il fait un bond de 2 à 2,6 m en une image, puis revient en main : 10 prises sur 10 (avant : 8 sur 10, jusqu'à 4,5 m). *Cause supposée :* il cogne la capsule du joueur. Pas à l'arrêt.

### Observations, non bloquantes
- **O1 — un clic droit très court catapulte l'objet.** *Corrigé au second passage.* Relâché après 2 images, le seau monte à 13 m du sol (vitesse 1 664 cm/s), la caisse à plus de 10 m. Mesuré aussi à 30 et 120 images/s : le risque existe jusqu'à environ 70 ms de maintien. Identique avec des gants. T015 n'a pas touché à ce code : le défaut est sans doute plus ancien, mais je n'ai pas mesuré `master`.
- **Seau pris à l'envers :** la main est sous le fond, inaccessible une fois le seau redressé.
- **Le score en %** baisse quand on laisse des traces (100 → 88,6 après une traversée). Le joueur ne le voit pas ; c'est la formule d'avant T015.

### Équilibrage (mesuré, sans avis)
- Une traversée complète coûte **10,5 points** (6 pas) si tout est vu, en plus des 2 points de la tache. Le seuil est 13. Une empreinte vue coûte 7.
- `L_Maison` a 5 taches. **Aucune n'est obligatoire** : toutes les pièces et toutes les preuves s'atteignent sans toucher le sang. Mais **la porte salon-cuisine est bouchée par 2 taches** : impossible d'y passer sans marcher dedans. Le détour passe par le couloir.

### Relecture code
Lisible, commenté, pointeurs vérifiés, pas de Tick (minuterie), pas de doublon, périmètre respecté. Les assets créés sont dans Git LFS.

### Relecture documentation
Sections complètes, gestes refaisables, notions expliquées ; tous les liens de `doc/notions.md` vers les journaux existent. À reprendre : D4.

### Non testé
Vraie souris et vrai clavier ; fluidité réelle ; autres résolutions ; jeu empaqueté ; deux pas superposés en image ; graphe de `BP_FirstPersonCharacter`. Second passage : pas de capture de l'écran de résultat corrigé, ni de la tranche du couteau, ni de la chaise et de la lampe ; tests avec image arrêtés, car l'espace disque est passé un moment sous 4 Go.

### Procédure de validation pour le développeur
Dans `Lvl_FirstPerson`, **Play** :
1. Marche dans la tache rouge, puis vers le corps cloué : 6 pas de plus en plus pâles. Reviens dessus : rien de neuf.
2. Prends la caisse (clic droit), pose-la. Ramasse la lampe UV (F), éclaire la caisse : une main, doigts vers le haut sur un côté.
3. Ramasse le chiffon, essuie la main 4 fois : elle disparaît.
4. Couche le seau, prends-le par l'ouverture, pose-le, éclaire-le : la main est entière sur le seau. Puis donne des clics droits très brefs sur le seau et la caisse : ils bougent un peu, ils ne s'envolent plus.
5. Prends la caisse, clic gauche pour viser, relâche le clic droit : elle tombe près du marqueur.
6. F sur les gants bleus : « Gants mis » sous le réticule, au-dessus de la ceinture. Prends l'autre caisse : aucune main.
7. « S'échapper » : lis la ligne « Traces laissées par toi ». Les zéros sont au singulier.
8. Dans `L_Maison`, échappe-toi tout de suite : « Gants mis » dès le départ, 40 points.

---

## QA T014 — Lampe UV et découverte des preuves — 2026-12-23
**Verdict :** ✅ **Validé QA**, en attente du développeur. Aucun défaut bloquant ; trois défauts mineurs (D1 à D3).
Testé sur `tache/T014-lampe-uv`, commit `11a147b`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
- **Règles et physique :** processus de jeu séparés, sans image, pas fixe de 60 images/s, sur les assets enregistrés. Les vraies *Input Actions* sont envoyées par script. Le joueur et certains objets sont placés par script.
- **Images :** processus de jeu avec rendu hors écran, pas fixe de 30 images/s, captures regardées. Dans `L_Maison`, la lampe et les empreintes sont ajoutées en mémoire.
- **Aucune vraie souris, aucun clavier.**

### Compilation
Éditeur fermé, `Build.bat … -Rebuild` : tout le module recompilé, `Result: Succeeded`, 0 erreur, 0 avertissement.

### Critères d'acceptation
- [x] **Compilation** — ci-dessus.
- [x] **Lampe** — F, touche 1, clic (allume), clic (éteint) : l'aide suit. Elle s'éteint quand on la range, change d'outil (touche ou molette), la lâche avec G, prend un objet (Porter ou Tirer) ou s'échappe avec le bouton. Objet porté : le clic arme le lancer, départ à 1 072 cm/s.
- [x] **Non découverte** — 4 empreintes visées au chiffon puis à la lampe éteinte : aucun prompt, E sans effet, rien sur les captures.
- [x] **Découverte** — trouvée à 398 cm, pas à 402, ni à 450, 500, 560 et 615 cm. Trouvée à 18°, pas à 19,5° ni au-delà. `Empreinte_DerriereMur` : non depuis l'avant, ni en lumière rasante ; oui depuis l'arrière.
- [x] **Nettoyage** — 4 essuyages au chiffon, lampe rangée. Rééclairées : rien ne revient.
- [x] **Police** — voir le tableau.
- [x] **Score et suspicion** — inchangés à l'allumage et à la découverte (89,394 avant et après ; suspicion 0).
- [x] **Seau** — debout, couché (3 sens), retourné, penché : 0,1 à 0,6° en main, droit en moins de 0,9 s, reposé à 0°. Prompt « Porter », jamais « Tirer ». Il se lance. Caisse, couteau et bras inclinés à 90° restent entre 90 et 92° en main.
- [x] **Non-régression** — ci-dessous.
- [x] **Journaux d'exécution** — aucun Warning ni Error du jeu.
- [ ] **Journaux, notions, Fil pédagogique** — journaux et notions conformes, sauf D3. Le Fil se remplit à la validation.

| Ronde complète, vitesse 1 | Suspicion | Preuves vues |
|---|---|---|
| `L_Maison`, sans rien faire | **40** | 11 |
| `Lvl_FirstPerson`, sans rien faire | **44** | 7, dont 2 à l'UV, à l'arrêt |
| `Lvl_FirstPerson`, `Empreinte_ArretPolice` nettoyée, caisse enlevée | 44 | la nettoyée n'est pas vue (−7) ; celle de dessous la caisse l'est (+7) |

**`L_Maison` semée d'environ 110 empreintes :** 57 vues à l'UV, **0 en marche** alors que 58 étaient à portée et sans obstacle à un moment de la marche. La plus loin est à 498 cm (portée 500). À l'arrêt, 38 étaient cachées par un obstacle et aucune n'a été vue à travers. 22 nettoyées, 0 vue.
**Housse ouverte :** un bras passé en « UV seulement » n'est pas vu ; un bras normal, dans la même housse, l'est.

### Non-régression
- **Seau et murs :** 0 traversée sur 42 (marcher dessus, porter contre le mur, regard au sol, va-et-vient, bord de 10 cm, lancer contre le mur).
- **Sang** nettoyé à l'éponge, qui se souille. Ceinture : poids 1,00 kg, 564 cm/s. Corps cloué : décroché en 3 coups, puis tiré.
- **Housse (T013)** : `O.py`, les 6 contenus perdent un élément. Essai de réussite rejoué : SUCCÈS, 10 points, comme avant.

### Cas limites testés
- Six clics rapides ; clic maintenu 1 s (une seule bascule) ; clic droit et gauche ensemble (le lancer s'arme, la lampe se range).
- Preuve détruite pendant qu'elle est éclairée : pas d'erreur.
- Fin du chrono, lampe allumée, joueur dans la maison : la lampe marche encore, le policier l'arrête normalement.
- **Empreinte en partie sous la caisse :** non trouvée tant que la caisse est là, même si une bande de 10 cm dépasse, car seul le centre est testé. Caisse tirée : trouvée et nettoyée.

### Rendu (captures regardées)
- **Faisceau entre 3 et 4 m :** visible sur les murs dans les deux niveaux, faible mais lisible. L'empreinte est verte et nette, puis gris-vert et discrète, au mur comme au sol.
- **Policier :** blanc en marche, violet à l'arrêt, sans confusion possible.
- **`Lvl_FirstPerson` à 60 cd :** plus lisible qu'à 8 000 cd, où le mur et le sol étaient brûlés. Sur le sol orange, le rond violet ne se voit presque pas ; l'empreinte, si.

### Défauts
**D1 — mineur ici, à corriger avant T018 (gameplay-cpp) : une empreinte couverte au sol peut être trouvée.**
Une empreinte dont le centre est à 4 cm **sous** la surface du sol est découverte, alors que le joueur ne voit rien et n'a pas de prompt. Le journal annonce « 2 cm au plus ». Cause : le second point visé est 3 cm au-dessus de l'empreinte, et la tolérance de 2 cm s'y ajoute, soit environ 5 cm.
*Reproduire :* place une `BP_Preuve_Empreinte` 4 cm sous un sol et éclaire-la. Sans effet dans les niveaux actuels. Mais une empreinte sous un tapis (T018) serait trouvée par le joueur et, d'après le code partagé, vue par la police (non mesuré pour elle).

**D2 — mineur (editeur-contenu) : l'aide de la lampe se lit mal.** Texte vert clair, sans fond, en plein dans le rond de lumière et sur les murs beiges.

**D3 — mineur (rendu, gameplay-cpp) : journaux.** Rendu §7 parle encore de la lampe à 8 000 cd et du faisceau trop court, déjà corrigés. La tolérance « 2 cm » du §2.3 de gameplay-cpp est à revoir avec D1.

### Observations, non bloquantes
- **Taches de sang blanches : pas dû à T014.** C'est le reflet de la lampe orange sur le sang mouillé : il disparaît à 0 cd et il est plus fort à 8 000 cd. `M_TacheSang` n'a pas changé. On le voit aussi dans `L_Maison`.
- **Chronomètre collé au viseur : pas dû à T014.** `WBP_HudMission` n'a pas changé depuis T007. Il gêne plus maintenant : il couvre le bas de l'empreinte visée.
- **Bord du faisceau :** à 15° du centre, l'empreinte brille hors du rond violet visible.
- **À moins d'un mètre :** le centre du rond devient presque blanc ; l'empreinte reste lisible.
- **Une capture à 390 cm ne montre pas l'empreinte**, alors que l'état lu juste après disait « découverte ». Pas reproduit à 370 et 350 cm. Sans doute la caméra du script, pas encore stable.

### Relecture code
Lisible, pointeurs vérifiés, pas de Tick, pas de doublon : le test de vue de la police est partagé avec la lampe. Une seule fonction décide de la visibilité d'une preuve. Le périmètre de la fiche est respecté, les assets sont dans Git LFS.

### Relecture documentation
Sections complètes, gestes refaisables, notions expliquées ; tous les liens de `doc/notions.md` vers les journaux existent. Seul D3 est à reprendre.

### Non testé
Vraie souris et vrai clavier ; fluidité et coût à 60 images/s réelles ; jeu empaqueté ; D1 avec la police.

### Procédure de validation pour le développeur
Dans `Lvl_FirstPerson`, **Play** :
1. Vise le mur clair, à gauche de la grosse caisse : rien, aucun prompt.
2. F sur la lampe, 1, puis clic gauche : une main verte apparaît sur ce mur. Passe derrière le mur : une autre main.
3. Recule : le faisceau reste visible, la main cesse de briller vers 4 m.
4. Lampe allumée, prends la caisse (clic droit), puis clic gauche : la lampe s'éteint, le lancer s'arme.
5. Ramasse le chiffon, essuie une main 4 fois, rééclaire : rien ne revient.
6. Renverse le seau en lui lançant une caisse, prends-le : il se redresse. Colle-le à un mur en avançant.
7. Rallume la lampe, puis « S'échapper » : lampe du policier blanche en marche, violette à l'arrêt.
8. Dans `L_Maison`, échappe-toi tout de suite : 40 points.

---

## QA A001 — Contre-vérification de D1 — 2026-12-22
**Verdict :** ✅ **Validé QA**, en attente du développeur. **D1 est corrigé.**
Testé sur `art/A001-test-pipeline`, commit `6ce83db`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
Mêmes scripts que l'entrée suivante, sur l'asset enregistré : processus de jeu séparés, pas fixe, vraies *Input Actions* envoyées par script. **Aucune vraie souris, aucune image regardée.**

### Compilation
Aucune — pas de C++ modifié.

### Critères d'acceptation
- [x] **Collision et comportement crédible** — le critère qui restait. Les autres étaient déjà validés.

### D1, essais où le seau traverse le décor

| Geste | 30 images/s | 60 images/s | 120 images/s | Avant (30 / 60 / 120) |
|---|---|---|---|---|
| Marcher dans le seau posé | 0 sur 7 | 0 sur 7 | 0 sur 7 | 5 / 3 / 0 |
| Tirer en avançant contre `Mur_Cachette` | 0 sur 7 | 0 sur 7 | 0 sur 7 | 7 / 7 / 5 |
| Tirer en remontant le bord de 10 cm | 0 sur 7 | 0 sur 7 | 0 sur 7 | 7 / 1 / 1 |

Quand le joueur le traverse, le seau ne bouge pas du tout. Tiré vers le mur puis lâché avant de le toucher : droit et immobile, 9 fois sur 9.

### Réglage relu dans l'éditeur
- `BP_Seau` : *Custom*, **Pawn = Ignore**, les autres canaux lus sur Block, *PhysicsBody*, *Query and Physics*, *Can Character Step Up On* = No, 1,2 kg.
- **Acteur placé** : mêmes valeurs. Son fichier n'a pas changé depuis `ee44fc2` et ne contient aucun réglage de collision : il hérite bien du Blueprint.

### Non-régression, à 60 images/s
- **Seau** : se pose, prompt « R (maintenir) : Tirer », suit (4,5° au plus en marche arrière), se lâche. Chutes, seau couché et roulement : mêmes résultats qu'avant.
- **Policier** : seau à sa place, puis debout et couché sur le trajet. Il passe, le seau ne bouge pas.
- **Reste** : `BP_ObjetPull_Test` tiré et lâché, `BP_TacheSang_1` nettoyée à l'éponge, prompts inchangés.

### Relecture documentation
- **Pipeline** : O1 et O2 sont corrigées. L'en-tête dit maintenant ce qui n'a pas été essayé, et la règle du §5 est claire.
- **D045** : conforme aux mesures. Pour la lampe, elle parle bien d'une cause possible, à vérifier en T019.
- **Journal, §4.5** : gestes complets, lien vers la notion valide. O3 est traitée aussi.

### Non testé
Vraie souris ; **Reimport** par le menu ; `BP_PreuveNettoyable` jusqu'à disparition ; seau dans `L_Maison`.

### Procédure de validation pour le développeur
`doc/taches/A001-test-pipeline-seau.md`, section « Tests du développeur ».

---

## QA A001 — Le seau, de Blender à Unreal — 2026-12-22
**Verdict :** ❌ **Renvoyé à editeur-contenu** pour un seul défaut, D1 (collision de `BP_Seau` avec le joueur). Le mesh, l'export, l'import et le pipeline sont bons.
Testé sur `art/A001-test-pipeline`, commit `ee44fc2`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
- **Blender et l'éditeur ouverts** : lecture seule. Aucun Play lancé dans l'éditeur.
- **En jeu** : processus séparés à pas fixe (60 images/s, plus 30 et 120 pour D1), avec les vraies *Input Actions* envoyées par script. Le joueur et le seau sont placés par script avant chaque essai. **Aucune vraie souris.** Deux captures regardées : prompt, puis seau tiré.
- **Import** : un autre processus, sans enregistrement, pour réimporter `SM_Seau` relu du disque et refaire des imports d'essai.

### Compilation
Aucune — pas de C++ modifié.

### Critères d'acceptation
- [x] **Checklist §10 du `.blend`** — détail plus bas.
- [x] **Git LFS** — `git lfs ls-files` liste le `.blend`, le `.fbx`, `SM_Seau.uasset` et `BP_Seau.uasset` ; `git lfs fsck` correct.
- [x] **30 cm, debout, avant attendu** — 30,1 × 30,0 × 30,0 cm, bas à Z = 0, poignée sur +X.
- [ ] **Collision et comportement crédible** — la forme est bonne, le seau tombe et roule bien. Mais **il traverse le sol ou un mur quand le joueur le pousse** : D1.
- [x] **En jeu** — prompt « R (maintenir) : Tirer », le seau suit (penche de 4,5° au plus en marche arrière), se lâche et se repose droit. Vrai en terrain dégagé ; contre un mur, voir D1.
- [x] **Non-régression** — tache nettoyée à l'éponge (`BP_TacheSang_1` disparaît), `BP_ObjetPull_Test` tiré puis lâché, prompts Tirer, Porter, Ramasser, Nettoyer et « Il faut : … » affichés.
- [x] **Pipeline en version 1** — réglages conformes à l'asset. Observations O1 et O2.
- [x] **Journaux** — conformes à la convention.

### Défaut à corriger
**D1 — majeur : le joueur fait passer le seau à travers le décor.**
Le joueur marche à 600 cm/s, 7 positions de départ par ligne. Nombre d'essais où le seau traverse :

| Geste | 30 images/s | 60 images/s | 120 images/s |
|---|---|---|---|
| Marcher tout droit dans le seau posé | 5 sur 7 | 3 sur 7 | 0 sur 7 |
| Tirer (R), avancer contre `Mur_Cachette` 1,5 s | 7 sur 7 | 7 sur 7 | 5 sur 7 |
| Tirer (R), avancer et remonter le bord de 10 cm | 7 sur 7 | 1 sur 7 | 1 sur 7 |

Le seau finit derrière le mur, ou sous la plateforme où on ne peut plus le reprendre. Vitesses mesurées : jusqu'à 2 600 cm/s environ.

**Reproduire :** pose le seau devant `Mur_Cachette`, vise-le, maintiens R et avance (Z) contre le mur.

**Cause :** `BP_Seau` utilise *PhysicsActor*, qui bloque la capsule du joueur. Un objet léger coincé entre elle et le décor est éjecté. C'est le problème déjà réglé pour les outils (QA T006, P3) et la housse (D037), qui **ignorent le canal Pawn**.

**Essais de diagnostic, à 60 images/s** (marcher dedans / mur / remontée) :

| Variante | Traversées |
|---|---|
| Seau, canal **Pawn = Ignore** | **0 sur 21** ; aussi 0 sur 21 à 30 et à 120 images/s |
| Seau de 10 kg | 0/7, 2/6, 0/7 |
| Seau de 1,2 kg avec *CCD* | 0/7, 2/7, 0/7 |
| `BP_ObjetPull_Test` (178 kg) | 0 sur 21 |
| `BP_ObjetPull_Test` ramené à 1,2 kg | 0/7, 7/7, 1/7 |

Le mesh n'est donc pas en cause : le cube fait pareil à la même masse. Réglage à essayer : `StaticMesh` → *Collision Presets* = **Custom**, réponse **Pawn = Ignore**, le reste comme *PhysicsActor*. Aucun réimport. Conséquence : le joueur traversera le seau au lieu de le pousser, comme les outils.

### Cas limites testés
- **Seau approché doucement du mur puis lâché** : droit et immobile, 3 fois sur 3.
- **Coup de regard qui envoie le seau vers le mur** : il reste du bon côté.
- **Descendre le bord de 10 cm en le tirant** : passe, penche peu. **Posé à cheval sur ce bord** : stable ; plus dehors, il bascule et s'arrête couché.
- **Avancer au-dessus du vide** : le seau descend 2 m plus bas tout en restant tenu, puis se pose. Le cube fait pareil : comportement de Pull, pas du seau.
- **Chute de 1,2 m** droit et penché ; **couché** sur l'anse ou sur le dos : s'endort, incliné à 81,7° ; **lancé à 150 cm/s** : roule puis s'arrête.
- **Policier** : à la place livrée, il ne touche pas le seau. Seau debout puis couché **sur son trajet** : le policier passe, le seau ne bouge pas.

### Checklist d'asset
**Blender** (fichier identique à celui du dépôt, même empreinte)
- Unités métriques, échelle 1. Transformations appliquées, origine au centre de la base.
- 0,300 × 0,301 × 0,300 m, **1 480 triangles** sur 5 000, un matériau.
- 0 arête ouverte, 0 face ou sommet en double, normales vers l'extérieur sur les 5 pièces, 280 arêtes nettes.
- UV entre 0,008 et 0,992, 0 pixel en double. `UCX_SM_Seau_00` fermée, 60 triangles.
- Vu sous quatre angles : intérieur visible, pas de trou.

**Unreal**
- 1 480 triangles, 1 UV, **1 collision convexe** de 32 sommets, Nanite désactivé, *Recompute Normals* décoché, 280 sommets à plusieurs normales.
- Réglages enregistrés dans l'asset : lacet −90°, collisions cochées avec repli *None*, *Combine*, pas de matériaux ni de textures. **Conformes au §8.**
- Deux réimports depuis le disque : mêmes valeurs, avant toujours sur +X.

### Pipeline version 1
- Le préréglage versionné correspond ligne à ligne au tableau du §7, et il est identique à celui installé dans Blender.
- **Mesuré ici :** sans réglage, l'avant arrive sur +Y ; avec −90°, sur +X. *Collision* décochée : **0 collision importée**. L'avertissement « selon l'aide de l'option » est donc confirmé.
- **O1 — noms des options.** D'après le code d'Unreal 5.7, la fenêtre affiche **Offset Rotation** et **Import Collisions**, pas *Import Offset Rotation* ni *Collision*. À corriger dans le pipeline §8 et le journal ; je n'ai pas ouvert la fenêtre.
- **O2 — affirmation trop large.** L'en-tête dit que seul ce qui porte une mention n'a pas été essayé. Or A001 n'a pas essayé, et rien ne le signale : la colonne « Mesh squeletté » du §8, l'export SK et `Nettoyeur_SK` (ce préréglage n'existe pas), le §9, les réglages ORM et BC du §6, l'installation du préréglage sur un autre poste.

### Relecture documentation
Les deux journaux ont toutes leurs sections, des gestes manuels, des notions expliquées et des liens qui fonctionnent. Ils disent clairement ce qui n'a pas été rejoué à la souris.
- **O3 —** blender-modelisation §7 dit que le préréglage n'est pas dans le dépôt : ce n'est plus vrai depuis `ee44fc2`.
- **O4 —** editeur-contenu annonçait ne pas avoir essayé le mur ni la marche : c'est là que se trouve D1.

### Non testé
Vraie souris ; **Reimport** par le menu ; `BP_PreuveNettoyable` jusqu'à disparition (seul son prompt a été vérifié) ; lancer d'un objet ; seau dans `L_Maison` ; cause de `SM_Cylinder` et `SM_QuarterCylinder` modifiés (non enregistrés).
Mémoire vidéo dépassée d'environ 1 Go pendant mes captures, avec Blender et l'éditeur ouverts : non mesuré sans eux.

### Procédure de validation pour le développeur
`doc/taches/A001-test-pipeline-seau.md`, section « Tests du développeur », **après la correction de D1**.

---

## QA T013 — Contrôle final, Q4 — 2026-12-22
**Verdict :** ✅ **Validé QA**, en attente du développeur.
Testé sur `tache/T013-ajustements`, commit `b965933`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
Même méthode que l'entrée suivante, avec mes propres scripts : processus du jeu séparés, sans rendu, vraies *Input Actions* envoyées par script. **Ni vraie souris, ni image regardée.**
Un élément est compté « dehors » si son centre dépasse la face intérieure d'un mur extérieur, à la sortie ou 1 s après. Un rebord de fenêtre est donc compté dehors.

### Compilation
Non relancée, comme demandé. La DLL et `Housse.cpp` portent la même heure (14:49) ; le « 0 erreur, 0 avertissement » de cette dernière compilation vient de gameplay-cpp. Le module complet avait été recompilé par la QA sur `0758fc3`, sans avertissement.

### Critères d'acceptation
- [x] **Housse ouverte** — Q1 et Q4 vérifiés.
- [x] **Règle décidée pour Q4** — un élément reste dans la maison ; si rien ne convient, rien ne sort.
- [ ] **Journaux, notions, Fil pédagogique** — §9 de gameplay-cpp est clair et complet. Le Fil se remplit à la validation.

### Q4 : fenêtres et portes extérieures
7 gestes × 6 ouvertures pour chaque ligne : de face (housse en travers, puis en longueur), coup sec à environ 2 m (trois variantes), housse tenue à travers l'ouverture puis coup sec dans les deux sens.

| Contenu | Images/s | Sort dans la maison | Rien ne sort | Dehors ou sur un rebord |
|---|---|---|---|---|
| bras | 60 | 34 | 8 | **0** |
| bras | 15 | 36 | 6 | **0** |
| jambe | 60 | 34 | 8 | **0** |
| jambe | 15 | 36 | 6 | **0** |
| corps | 60 | 34 | 8 | **0** |
| corps | 15 | 34 | 8 | **0** |

- **44 essais sans sortie** : 36 sans secousse (la housse passe en longueur dans l'ouverture sans rien toucher) et 8 « pas de place autour » (coup sec à F2 avec un membre, à la porte d'entrée avec le corps).
- **Housse tenue à travers l'ouverture** : 72 essais, 72 gestes suivis d'une sortie dans la maison.
- **Mes cas qui échouaient passent.** Corps devant F1 puis S'échapper : le corps tombe dans la pièce, retombe dans la housse que le script lâche ensuite, et la police le voit. Suspicion 44 (40 + 4 pour deux taches de fuite), contre 32 avant.
- Mon script a signalé deux « murs traversés » à 15 images/s. Fausse alerte : l'élément était sorti pendant la marche, avant le début de ma mesure, et il a fini dans la pièce.
- Un premier passage du bras à 15 images/s a été rejeté et refait : un défaut de mon script avait rangé une jambe dans la housse.

### La correction n'est pas trop stricte
- **Q1 rejoué à 60 images/s** (mur, angle, armoire, portes intérieures, coups secs) : 16 sur 16 avec un bras, une jambe et deux bras, 15 sur 16 avec le corps. Identique à avant. `O.py` : les 6 contenus perdent un élément.
- **Mur entre deux fenêtres ou juste à côté d'une ouverture** : 8 sorties sur 8 avec un bras, une jambe et deux bras. Corps : 7 sur 8, le dernier longe le mur sans secousse.
- **Corps à 15 images/s**, mêmes endroits : un élément sort partout, sauf dans 3 essais sur 4 du couloir.

### Non-régression
- **Housse fermée et pleine lâchée par F1** : les 3 preuves sont évacuées, la housse disparaît.
- **Scénario de réussite complet** : `SUCCES | Suspicion = 9.50 (seuil 13.00)`, 5 vues, 7 évacuées. Identique.
- **Journaux** : aucun Warning ni Error des catégories du jeu.

### Relecture code
`EstPlaceDehors` est courte, commentée et sans effet hors d'une secousse. Le rayon part du joueur, ce qui règle le cas de la housse déjà dehors. Aucun doublon : elle réutilise les `AZoneDehors` du niveau.

### Observations, non bloquantes
- **Prochains niveaux :** la règle repose sur les zones Dehors. Une ouverture sans zone juste derrière ne serait pas protégée. C'est noté au §9.
- **Couloir dans sa largeur :** un élément sort rarement, comme avant.
- **À 15 images/s, la housse portée peut entrer dans un mur** : son centre a fini 87 cm derrière la face du mur du couloir, avec le corps dedans. Rien n'est sorti de l'autre côté. Déjà vu à 9 images/s ; je n'ai pas vérifié si c'est antérieur à T013.
- **Membre lancé volontairement par une fenêtre :** non testé, hors de cette règle.

### Procédure de validation pour le développeur
`doc/taches/T013-ajustements.md`, section « Tests du développeur » : 13 tests, réécrits et remis dans l'ordre. Les plus utiles, car la QA n'a pas eu de vraie souris : n° 5, 6 et 8.

---

## QA T013 — Revérification de Q1 — 2026-12-22
**Verdict :** ❌ **Renvoyé à gameplay-cpp** pour un seul point, nouveau (Q4). **Q1 est corrigé.**
Testé sur `tache/T013-ajustements`, commit `0758fc3`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
Même méthode que l'entrée précédente : processus du jeu séparés, sans rendu, à pas fixe, vraies *Input Actions* envoyées par script. **Aucune vraie souris, aucune image regardée.** Pour chaque essai, le joueur et la housse sont placés par script et la housse est remplie avec `Nettoyeur.TestRanger`.
Après chaque sortie, le script compare la position de l'élément aux volumes des murs et des meubles du niveau. Ce calcul ne dépend pas du code du jeu.

### Compilation
`Build.bat … -Rebuild`, éditeur fermé : module entièrement recompilé, `Result: Succeeded`, 0 erreur, 0 avertissement. Sans `-Rebuild`, l'outil répond « Target is up to date » et ne prouve rien.

### Critères d'acceptation
- [x] **Compilation**
- [x] **Housse ouverte** — Q1 corrigé, voir les mesures. Q4 est signalé à part.
- [ ] **Journaux, notions, Fil pédagogique** — §8 de gameplay-cpp est clair et complet. Le Fil se remplit à la validation.

### Q1, à 60 images/s
Mur nu, angle, passage de 1 m derrière l'armoire, portes P1, P3 et P6, coups secs dans la porte P3, le couloir et derrière l'armoire :

| Contenu | Un élément sort | Mur ou meuble traversé | Joueur projeté ou coincé |
|---|---|---|---|
| 1 bras | 16 sur 16 | 0 | 0 |
| 1 jambe | 16 sur 16 | 0 | 0 |
| 2 bras | 16 sur 16 | 0 | 0 |
| corps | 15 sur 16 | 0 | 0 |

- **Le cas sans sortie** est le corps en diagonale dans l'angle : aucune secousse détectée, comme prévu par Q1c.
- **`O.py`** : les 6 contenus perdent un élément. Les 3 qui échouaient passent, avec les mêmes chocs (573, 560 et 527 cm/s).
- **Deux bras contre le montant de P3, touche maintenue** : le second bras sort au choc suivant, environ 2 s de jeu après le premier. C'est le délai prévu.
- **Couloir dans sa largeur** (2 m) : un bras sort 1 fois sur 4, le corps 0 fois sur 5. L'élan est trop court pour une secousse, sauf une fois avec le corps : choc de 324 cm/s, « pas de place autour ». C'est la limite connue du §8.
- **Q1d** : au milieu d'une pièce, marche, 12 crans de molette et virages de 90° en 0,8 s avec 1, 2 et 3 éléments : rien ne sort. Dans le couloir, le même virage envoie la housse dans le mur (274 cm/s) et un élément sort : normal.
- **Le saut ne se teste pas** : il est interdit quand un objet est tenu. La mention du saut dans le §8 de gameplay-cpp ne prouve donc rien.

### Fréquence d'images plus basse

| Images/s | Contenu | Hors fenêtres |
|---|---|---|
| 30 | 1 bras | 10 sorties sur 10, rien de traversé |
| 15 | 1 bras, puis corps | 10 sur 10 chacun, rien de traversé |
| 9 | 1 bras | 7 sur 10 |

À 9 images/s, **la housse portée passe à travers un mur** dans 2 essais sur 10 (centre à 1 m derrière le mur du salon). Le troisième essai sans sortie passe la porte sans choc. Hors de T013 à mon avis, mais je n'ai pas rejoué ce cas sur l'ancienne version.

### Défauts
**Q4 — moyen : devant une fenêtre ouverte, un élément peut sortir dehors.**
Aucun mur n'est traversé : l'ouverture est libre, donc `TrouverPlace` accepte la place.

| Situation | Résultat |
|---|---|
| Corps, coup sec à 2 m de F1 ou F3, housse dans la longueur du regard | au sol **dehors** (2 essais sur 2) |
| Corps, coup sec, housse en travers | dans la pièce (3 sur 3) |
| Bras ou jambe, de face, housse en travers, 60 images/s | sur le **rebord** des 4 fenêtres |
| Bras, même geste, 30 et 15 images/s | tombe **dehors** (4 sur 4) |
| Corps, de face contre F3, 15 images/s | au sol **dehors** |

- **Effet sur le score :** S'échapper sans rien faire donne 40 points, corps vu. Avec le corps sorti par F1, le policier ne le voit pas : 32 points, soit 40 + 4 (2 taches de fuite) - 12. Un seul geste retire donc les 12 points du corps, alors que la règle impose de l'évacuer dans la housse fermée.
- **Ce qui tient :** l'évacuation est refusée, la preuve reste active. Rien n'est perdu : le corps se retire à l'intérieur avec R depuis la fenêtre, et le bras se reprend sur le rebord. Un bras sur le rebord est vu par la police.
- **Origine :** pour le corps, la condition existait sans doute déjà dans `79f64a3` (le joueur n'est pas sur le trajet), et je ne l'avais pas testée. Pour un membre de face, la correction de Q1 rend le cas plus fréquent.

### Non-régression
- **Housse fermée et pleine** : marche de 21 m, molette, mur, deux coups secs : rien, aucune tache. **Ouverte et vide** : rien.
- **Ouverte et pleine** : elle fuit à la marche, deux coups secs font sortir deux éléments. L'élément ressorti se reporte et se range de nouveau.
- **Scénario de réussite complet** : `SUCCES | RondeTerminee | Suspicion = 9.50 (seuil 13.00)`, 5 vues, 7 évacuées, 5 min 16 s. Identique au premier passage.
- **Journaux** : aucun Warning ni Error des catégories du jeu.

### Relecture code
Un seul fichier source, `Housse.cpp`. Trajet et place sont bien séparés, le code est commenté. Le trajet est un simple rayon entre deux centres : il ne sait pas qu'une ouverture mène dehors.

### Procédure de validation pour le développeur
La liste est dans `doc/taches/T013-ajustements.md`, section « Tests du développeur ». À faire en priorité : n° 5 (sensibilité avec ta vraie souris), n° 6 (Q1), et n° 11 une fois Q4 corrigé.

---

## QA T013 — Ajustements du Sprint 1 — 2026-12-22
**Verdict :** ❌ **Renvoyé à gameplay-cpp**, pour un seul défaut (Q1). Le reste passe.
Testé sur `tache/T013-ajustements`, commit `79f64a3`. Rien n'a été corrigé, enregistré ni commité.

### Comment les tests ont été faits
- **Affichage :** PIE dans l'éditeur, puis un second processus du jeu avec rendu hors écran.
- **Physique et parties complètes :** un processus du jeu séparé, sans rendu, à pas fixe de 60 images/s (`UnrealEditor-Cmd … -game -nullrhi -benchmark -fps=60`). L'éditeur en arrière-plan tourne à 3 images/s.
- **Gestes :** un script Python envoie les vraies *Input Actions* (`IA_Move`, `IA_Grab`, `IA_Pull`, `IA_Essuyer`, `IA_Lancer`, `IA_MouseLook`…). Il passe par les mêmes liaisons que les touches, mais pas par le clavier ni la souris. Le regard vers une cible est tourné à 150 °/s.
- **Limite :** le contrôle de l'écran n'a pas été accordé pendant le test. **Aucune vraie souris n'a été utilisée.**
- Pour les tests isolés, des objets et le joueur ont été placés par script et la housse remplie avec `Nettoyeur.TestRanger`. Le scénario de réussite, lui, est joué sans téléportation.

### Compilation
Non refaite : l'éditeur était ouvert. Le « 0 erreur, 0 avertissement » vient de gameplay-cpp.

### Critères d'acceptation
- [ ] **Compilation** — non vérifiée par la QA.
- [x] **Seules les preuves vues comptent** — S'échapper sans rien faire : 40 points, 11 vues, 2 restantes. Avec 4 taches de plus derrière le canapé : gravité totale 61 au lieu de 53, 6 restantes, toujours **40 points**.
- [x] **40 points sans rien faire ; réussite avec les gestes** — scénario de T011 joué en 5 min 16 s : `SUCCES | RondeTerminee | Suspicion = 9.50 (seuil 13.00) | Vues = 5 | Evacuees = 7`. Ce sont les 5 taches d'origine, dont une essuyée une fois (0,75). Les 32 taches laissées en portant les morceaux et en tirant le corps ont été nettoyées.
- [x] **Des points partout** — captures de l'échec (40 > 13) et de la réussite (10 ≤ 13), et tableau : textes entiers, sans chevauchement ni « % ».
- [ ] **Housse ouverte** — fuite, balancement, marche, housse fermée, housse vide : conformes. **Choc contre un mur sans le corps dedans : rien ne sort (Q1).**
- [x] **N2, N3, N4** — N2 : refus à chacun des 4 lâchers. N3 : 2 lancers sur 2 après reprise sur place et 1 sur 1 depuis l'intérieur sont examinés (à 60 images/s ; le cas à 9 images/s n'a pas été refait). N4 : housse déplacée de 0,0 cm, corps rangé au relâcher.
- [x] **Corps cloué** — « Il faut un pied-de-biche » seul ; R affiche « Il est cloué au sol » ; au 3e E, « R (maintenir) : Tirer » apparaît sans bouger la visée et le corps se tire (captures).
- [x] **Aucune régression** — voir plus bas.
- [ ] **Journaux, notions, Fil pédagogique** — les deux premiers sont conformes ; le Fil se remplit à la validation.

### Défauts
**Q1 — moyen, bloque la validation : un choc contre un mur ne fait rien sortir quand la housse est peu chargée.**

| Contenu | Vitesse au choc | Écart joueur-housse | Résultat |
|---|---|---|---|
| 1 bras, marche | 573 cm/s | 21 cm | **rien** |
| 2 bras | 560 | 20 cm | **rien** |
| 2 bras + jambe | 527 | 31 cm | **rien** |
| 1 bras, demi-vitesse | 293 | 75 cm | sort |
| corps seul | 347 | 64 cm | sort |
| corps + 2 bras + jambe | 283 | 80 cm | sort |

- Reproduire : `L_Maison`, un bras dans la housse ouverte, la porter et marcher droit contre un mur nu du salon. Journal : `secousse, choc (cm/s) = 573.` puis `pas de place autour, rien ne sort.` Avec un bras ou une jambe seuls, 8 essais sur 8, quelle que soit l'orientation de la housse.
- Cause probable (lecture du code, non prouvée par un correctif) : l'objet tenu suit avec du retard, donc plus le joueur va vite, plus il est près de la housse. Sa capsule (34 cm de rayon, bloque *PhysicsBody*) contient alors le départ du rayon de `AHousse::TrouverPlace`, qui n'ignore que la housse et l'élément : les 4 côtés sont refusés.
- La secousse ratée lance quand même `DelaiEntreSorties` (2 s).

**Q2 — mineur, avant T013 : la lampe peut passer sous le sol.** En marchant dessus à pleine vitesse, elle est passée de z = 12 à z = -29 en une image, puis a été détruite (constaté dans 2 parties identiques). Hors périmètre, à noter pour T019.

**Q3 — mineur, doc : le GDD parle encore de 25 %** (lignes 280 et 975). À mettre à jour par l'orchestrateur (D043).

### À partir de quel mouvement un élément sort
Mouvements avec accélération et freinage naturels :

| Mouvement du regard | Pic | Résultat |
|---|---|---|
| 90° en 0,8 s ; 90° en 0,5 s ; 180° en 1 s | 211 à 337 °/s | rien |
| 45° en 0,2 s ; 90° en 0,35 s ; 30° en 0,12 s | 414 à 481 °/s | rien |
| 180° en 0,7 s ; 90° en 0,3 s, ou plus vite | 481 °/s et plus | **un élément sort** |

- Marche de 21 m avec arrêts nets et passage de porte, 24 crans de molette, pas de côté : rien ne sort.
- Vers un mur, la housse pleine sort un élément même à la marche normale (choc de 283 cm/s pour un seuil de 250) : la marge est faible.
- **À régler avec le développeur :** d'après `DefaultInput.ini` (0,07) et les 2,5° mesurés par unité, un point de souris vaut environ 0,175°. À 800 points par pouce, 90° ne demandent que 1,6 cm. Un geste ordinaire peut donc dépasser 450 °/s. C'est un calcul, pas une mesure.

### Non-régression
- **Fenêtres :** chaise par F2, lampe et couteau par F1 → `Preuve evacuee dehors`.
- **Housse fermée :** passe P1, P3 et la porte arrière ; 4 preuves évacuées ; 0 tache sur 21 m, coups secs compris.
- **Arrestation à vitesse 1 :** chrono écoulé, joueur au point de départ → `voit le joueur`, arrestation après 0,60 s, `ECHEC | Arrete | 40.00`.
- **Ronde :** complète, joueur jamais vu en cachette 1.
- **Fuite :** vue derrière le policier, zone jaune au sol (capture), puis `Echappe`, 40 points.
- **Saignement, nettoyage, Pull, Grab, lancer :** utilisés dans la partie complète.
- **Journaux :** aucun Warning ni Error du jeu, sauf 4 dus à une faute de frappe de la QA dans une commande.

### Cas limites testés
- Un élément sorti est visible, solide, à l'emplacement `Scene` ; il saigne de nouveau et se range de nouveau.
- La fuite s'arrête au plafond de 20 taches.
- Sauter en portant : impossible, comme avant (`CanJumpInternal`). La ligne 6 de la procédure ne peut donc pas tester le saut.
- Non testé : ouvrir ou fermer la housse au moment où la ronde commence.

### Relecture code
- Périmètre respecté ; l'écart dans `Policier.cpp` est justifié. Code lisible, pointeurs vérifiés, Tick éteint hors du port.
- **Vitesse du joueur non recalculée quand un élément sort :** confirmé, elle reste à 283 cm/s jusqu'au lâcher. Avis : acceptable ici, le joueur est seulement trop lent quelques secondes. À corriger en T016, dans `UInventaireComponent`.
- **Objet lancé depuis Dehors vers la maison compté comme déposé :** avis favorable. L'objet part toujours dans la direction du regard, et il est devant le joueur, donc il part vers l'extérieur. En essayant de tricher par un demi-tour rapide, la lampe est revenue dans le salon sans être évacuée.

### Relecture documentation
Entrée T013 complète, causes et choix expliqués, 3 notions ajoutées à `doc/notions.md` avec des ancres valides. La phrase sur l'élément qui sort après un choc est à revoir avec la correction de Q1.

### Procédure de validation pour le développeur
Voir « Tests du développeur » dans `doc/taches/T013-ajustements.md`, une fois Q1 corrigé.

---

## QA T012 — Exécutable du Sprint 1 (Development et Shipping) — 2026-12-14
**Verdict :** ✅ **Validé QA — en attente du développeur.** Tout ce qui peut être testé sans souris passe. Il reste au développeur les clics (Jouer, Retour au menu, Quitter) et une partie jouée à la main en **Shipping** (liste en fin d'entrée).
- Testé sur la branche `tache/T012-executable`, HEAD `3aa409f`, arbre propre.
- Les builds existants ont été utilisés tels quels : **rien n'a été reconstruit** et l'éditeur n'a pas été ouvert.
- Chaque processus lancé a été fermé par son PID. À la fin, `tasklist` ne montre plus aucun processus `Nettoyeur` ni `Unreal`.

### Compilation
- Aucune compilation par la QA : pas de C++ modifié dans T012, et le disque n'a plus que 1,8 Go libres.
- Le journal UAT de la Shipping (`%APPDATA%/Unreal Engine/AutomationTool/Logs/C+Program+Files+Epic+Games+UE_5.7/Log.txt`) contient :
  - `Result: Succeeded` ;
  - `Success - 0 error(s), 0 warning(s)` ;
  - `BUILD SUCCESSFUL` ;
  - `ExitCode=0`.
- Le journal UAT de la Development a été écrasé par le build suivant. Son résultat est donc repris du journal `editeur-contenu`, et il est confirmé par le fait que l'exe fonctionne (voir plus bas).
- **Cartes cuites** (manifeste `Manifest_UFSFiles_Win64.txt` des deux builds) : `L_MenuPrincipal.umap`, `L_Maison.umap` et `Engine/Maps/Entry.umap`. Ni `Lvl_FirstPerson` ni `L_Maison01`.

### Relecture des réglages
- **`Config/DefaultGame.ini`**, contenu conforme à la fiche :
  - `ProjectName=Nettoyeur` et `Description=…` ;
  - section `[/Script/UnrealEd.ProjectPackagingSettings]` : `BuildConfiguration=PPBC_Shipping` et `+MapsToCook` vers `L_MenuPrincipal` et `L_Maison` ;
  - la ligne vide en tête du fichier a été retirée, sans effet.
- **`Config/DefaultEngine.ini`** : `GameDefaultMap=/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal`, inchangé.
- **`.gitignore`** :
  - `git check-ignore -v Builds/Sprint01/Shipping/Windows/Nettoyeur.exe` renvoie `.gitignore:30:Builds/` ;
  - `git check-ignore -v Build/Windows/FileOpenOrder/x.log` renvoie `.gitignore:32:Build/*/FileOpenOrder/` ;
  - `git status` est propre alors que les builds sont présents (E11 OK).
- **Périmètre** (`git diff 6fdbf79..3aa409f`) :
  - fichiers de T012 : `.gitignore`, `Config/DefaultGame.ini`, la doc d'`editeur-contenu`, `doc/notions.md` et la fiche ;
  - fichiers de l'orchestrateur : `doc/decisions.md` (D041), `doc/sprints/*` et `doc/00_etat-projet.md` ;
  - aucun `.uasset`, `.umap` ni C++ ; rien dans `Saved/`, `Intermediate/` ni `Binaries/`.

### Critères d'acceptation
- [x] **Builds Development et Shipping réussis, sans erreur de cook ni de build ; avertissements listés.** Preuve : journal UAT Shipping (0 erreur, 0 avertissement) et journal `editeur-contenu` §4.3 pour la Development.
- [ ] **La Shipping démarre sur le menu ; Jouer charge `L_Maison` avec HUD, chrono, réticule et tableau.**
  - Démarrage vérifié : `Builds/Sprint01/Shipping/Windows/Nettoyeur.exe -windowed -ResX=1280 -ResY=720` lance le lanceur (PID 32936) et le jeu `Nettoyeur-Win64-Shipping.exe` (PID 36136, environ 1,4 Go de mémoire).
  - Les deux processus sont toujours vivants au bout de 30 s. La fenêtre s'appelle « Nettoyeur » et affiche **NETTOYEUR / Jouer / Quitter** (capture).
  - **Le clic sur Jouer en Shipping reste au développeur (E2).**
  - En Development, la maison chargée par la carte passée en argument affiche bien le HUD et le tableau.
- [ ] **Une mission complète se joue jusqu'au résultat (échec, réussite, fuite), puis retour au menu et Quitter.** Les quatre résultats sont prouvés en Development avec des commandes (tableau ci-dessous), avec les valeurs de l'éditeur. **Restent au développeur** :
  - le retour au menu et Quitter ;
  - une partie jouée à la main en Shipping.
- [x] **Champ de vision visible (D038), matériaux et textes corrects.**
  - Capture de la fuite (Development) : vue en 3e personne derrière le policier bleu, texte « La police inspecte… », zone jaune-orangé au sol devant lui.
  - Murs, sol, meubles et sang ont leurs couleurs ; aucun damier gris.
  - Les écrans de résultat affichent correctement les accents et le signe « ≤ » (« MISSION ÉCHOUÉE », « MISSION RÉUSSIE », « évacuées »).
  - Les paks sont cuits à partir des mêmes assets en Shipping, mais l'affichage en Shipping n'a été vu que pour le menu (contrôle visuel dans E2 et E3).
- [x] **Aucun crash ; aucune Error du jeu dans le log.**
  - **Les 5 journaux Development de cette QA** ne contiennent aucune ligne `Warning` ni `Error`. Les seules lignes qui contiennent ces mots sont les 4 lignes normales `Failed to load 'aqProf.dll' / 'VtuneApi*.dll' / 'WinPixGpuCapturer.dll'`.
  - **Shipping fermée proprement** : `CloseMainWindow()` (l'équivalent d'Alt+F4) a été envoyé au PID 36136. Le processus s'est arrêté en moins de 15 s et le lanceur s'est fermé avec lui.
  - Aucun dossier `Crashes` n'existe, ni dans `Builds/Sprint01/`, ni dans `%LOCALAPPDATA%\Nettoyeur\Saved\`.
  - `%LOCALAPPDATA%\CrashReportClient\Saved\Logs\` ne contient que des journaux de surveillance ordinaires de l'éditeur, écrits pendant les builds de 14:39 à 14:53 et terminés par `App/ExitCode:0`.
  - Les 3 dossiers `UECC-Windows-*` de `%LOCALAPPDATA%\Nettoyeur\Saved\Config\CrashReportClient\` ne contiennent qu'un `.ini` de réglages (239 octets) chacun, créés au démarrage : ce ne sont pas des rapports de crash.
  - Les fermetures par clic sur **Quitter** restent à vérifier (E9).
- [x] **`Builds/` est ignoré par Git** (voir plus haut).
- [ ] **Journal, notions et Fil pédagogique conformes.**
  - Le journal et les 6 notions sont conformes (voir « Relecture documentation »).
  - Le **Fil pédagogique** de la fiche est vide, ce qui est normal : il se remplit à la validation.
- [ ] **Tag `sprint-01` et release GitHub.** Hors du périmètre de la QA : à faire après la validation et les merges, avec l'accord du développeur (D041).

### Tests de l'exécutable Development (automatisés)
Exe lancé : `Builds/Sprint01/Development/Windows/Nettoyeur/Binaries/Win64/Nettoyeur.exe /Game/Nettoyeur/Maps/L_Maison -log -windowed -ResX=1280 -ResY=720 -ExecCmds="…"`. Journal lu : `Windows/Nettoyeur/Saved/Logs/Nettoyeur.log`.

| Cas | Commandes `-ExecCmds` | Résultat du journal | Attendu (éditeur, T011) |
|---|---|---|---|
| Données | `Nettoyeur.ListePreuves` | `Mission demarree : DA_Mission_Maison (Mission 1 — La maison), chrono 480 s, seuil 25.0 %` ; **13 preuves, Total maximal = 53.00** ; `Corps_Demembre` à 12 (surchargée) | identique |
| Arrestation (E4) | `BugItGo 840 1125 100 0 90 0, Walk, Nettoyeur.Ronde.Vitesse 1, Nettoyeur.Mission.FinChrono` | `Policier_1 voit le joueur` après 58 s de ronde, `arrestation` 0,59 s plus tard ; `ECHEC \| Arrete \| 75.5 % \| Vues = 11 \| Restantes = 2` ; écran « MISSION ÉCHOUÉE — Tu as été arrêté par la police » (capture) | identique |
| Fuite (E6) | `Nettoyeur.Ronde.Vitesse 1, Nettoyeur.Mission.Echapper` | `Le joueur s'echappe`, `Camera : la vue suit le policier Policier_1 (troisieme personne)`, `0 objet(s) emporte(s)` ; ronde de 69,3 s ; `ECHEC \| Echappe \| 75.5 % \| Vues = 11 \| Restantes = 2` ; capture en 3e personne avec la zone jaune | identique |
| Échec par score, cachette 1 (E7) | `BugItGo 460 1320 100 0 90 0, Walk, Nettoyeur.Ronde.Vitesse 1, Nettoyeur.Mission.FinChrono` | aucun `voit le joueur` ; `ECHEC \| RondeTerminee \| 75.5 %` | identique |
| Réussite approchée (E8) | `Nettoyeur.Housse ouvrir`, `Nettoyeur.TestRanger` sur `Corps_Demembre`, `Bras_Cuisine`, `Bras_SdB` et `Jambe_Chambre`, `Nettoyeur.Housse fermer`, `Nettoyeur.TestEvacuer Housse`, `Nettoyeur.TestEvacuer 0` (lampe), `Nettoyeur.TestEvacuer 1` (chaise), `BugItGo 1795 900 100 0 180 0`, `Walk`, `Nettoyeur.Ronde.Vitesse 2`, `Nettoyeur.Mission.FinChrono` | housse : 4 objets, 88 kg, facteur de vitesse 0,47 ; `Housse evacuee dehors : Housse, 4 preuve(s)` ; `SUCCES \| RondeTerminee \| 18.9 % \| Vues = 5 \| Restantes = 2 \| Evacuees = 6` ; écran « MISSION RÉUSSIE » (capture) | identique au 18,9 % « sans saignement » de T011 (Q9/Q11) |

- La **réussite avec les vrais gestes** (porter, traîner, nettoyer les traces de saignement) **n'est pas automatisable**. Elle est seulement approchée ici avec les commandes de test, qui rangent sans faire saigner. La partie à la main reste au développeur (E8).
- Note sans conséquence : `Nettoyeur.TestEvacuer 3` sur le corps déjà rangé répond `n'a pas de collision (deja evacue ?), rien a faire`. C'est normal : il faut évacuer la **housse**.

### Taille et zip de la release
- **Dossiers mesurés** (`du -sm`) : `Development/Windows` = **1 052 Mo**, `Shipping/Windows` = **723 Mo** (29 fichiers).
- **Fichiers les plus gros de la Shipping** (en Mio) :
  - `Nettoyeur-Windows.ucas` : 267,4 ;
  - **`Nettoyeur-Win64-Shipping.pdb` : 219,6 (30 % du dossier)** ;
  - `Nettoyeur-Win64-Shipping.exe` : 162,3 ;
  - `DirectML.dll` : 17,7 ;
  - `onnxruntime.dll` : 14,0 ;
  - `.pak` : 10,6.
- **Estimation du zip** `Nettoyeur-sprint-01-win64.zip` : chaque fichier a été compressé à la volée (deflate niveau 6, comme un zip), sans rien écrire sur le disque.
  - **sans le `.pdb` : environ 360 Mo** ;
  - **avec le `.pdb` : environ 420 Mo** (le `.pdb` compressé fait environ 60 Mo).
  - La limite d'un fichier dans une release GitHub est de 2 Go : les deux tailles passent.
- **Recommandation : exclure le `.pdb` du zip public**, et aussi les 3 `Manifest_*.txt` de la racine (inutiles au joueur).
  - Le `.pdb` (symboles de débogage) ne sert pas au joueur et ajoute environ 60 Mo au téléchargement.
  - En revanche, il faut le **garder en local** (hors Git, à côté du build ou dans une archive privée) : c'est lui qui permet de lire la pile d'appels d'un rapport de crash envoyé par un joueur pour **ce** build précis.
  - Un `.pdb` reconstruit plus tard ne correspondra plus à l'exe.
  - **Aucun zip n'a été créé** (disque à 1,8 Go libres).
  - **Disque** : avant de zipper (environ 360 Mo écrits), vérifier la place libre. Si besoin, supprimer d'abord `Builds/Sprint01/Development` après la validation (1 Go).

### Non-régression
Les valeurs de l'éditeur (T011, D040) se retrouvent à l'identique dans l'exécutable :
- 13 preuves, total 53 ;
- 75,5 % dans les 3 échecs ;
- 18,9 % pour la réussite par commandes ;
- arrestation au centre de la chambre à vitesse 1 ;
- cachette 1 jamais vue ;
- ronde d'environ 69 à 71 s.

### Cas limites testés
- **Carte passée en argument à la Shipping** : elle est ignorée et le menu s'ouvre. C'est le comportement d'Unreal (constaté par `editeur-contenu`) ; non refait.
- **Fermeture par Alt+F4 (WM_CLOSE) en Shipping** : sortie propre, le lanceur se ferme avec le jeu, aucun rapport de crash.
- **Commande de test sur un objet déjà rangé** (`TestEvacuer` du corps dans la housse) : refus propre, en message `Display`, sans erreur.
- **Non testés** (clics à la souris, laissés au développeur) :
  - double clic sur Jouer ;
  - Retour au menu puis rejouer (remise à zéro du niveau) ;
  - Quitter depuis le menu.

### Observation (non bloquante, à regarder en E3)
- Dans la capture de la fuite, une **tache de sang vue en rasant** (au premier plan, en bas à gauche) a un **centre presque blanc** et des bords rouge sombre. Cela ressemble à un fort reflet spéculaire du matériau mouillé `M_TacheSang` sous la lumière de la pièce. Ce n'est pas un matériau manquant (pas de damier).
- **À comparer avec l'éditeur, sous le même angle.**
  - Si c'est pareil dans l'éditeur, ce n'est pas un défaut de l'exécutable : on peut éventuellement le signaler à `rendu` plus tard (rugosité).
  - Si c'est différent, c'est un défaut T012, à renvoyer.

### Relecture documentation
- **Entrée T012 d'`editeur-contenu`** : conforme à `doc/CONVENTION.md`.
  - Les sections 1 à 7 sont présentes.
  - Chaque réglage a son chemin dans *Project Settings*, la ligne `.ini` correspondante, la valeur avant et après, et la raison.
  - La commande `BuildCookRun` est expliquée option par option.
  - Elle est retraduite en clics (*Platforms → Windows → Binary Configuration → Package Project*).
  - L'écart `-stagingdirectory` est justifié.
  - Durées, tailles et avertissements sont donnés, ainsi que les pièges (disque, dossier `Build/`, quel exe lancer, Shipping sans journal).
  - Un débutant peut refaire le packaging avec cette entrée.
- **`doc/notions.md`** : 6 notions ajoutées (cook, packaging/BuildCookRun, Development et Shipping, pak/IoStore, staging et archive, journal de l'exécutable). Leurs ancres `#notion-…` existent dans le journal.
- **Écart d'unités, mineur** : le journal donne exe 170 Mo et `.pdb` 230 Mo pour la Shipping, en Mo décimaux. La mesure donne 162,3 et 219,6 Mio. Ce sont les mêmes fichiers dans deux unités différentes, donc pas d'erreur.
- **Procédure E1 à E11 de la fiche** : claire et complète. Un point à confirmer par le développeur : la touche **`²`** ouvre-t-elle bien la console de la Development sur son clavier AZERTY ? Non vérifiable sans clavier.

### Procédure de validation pour le développeur
À faire en **Shipping** (`Builds/Sprint01/Shipping/Windows/Nettoyeur.exe`). Ce qui est **absolument** à vérifier, parce que la QA ne pouvait pas le faire :
1. **E1 et E2** : double-clic sur l'exe, le menu s'affiche, puis **clic sur Jouer**. La maison se charge avec le HUD, le chrono 08:00 qui descend, le réticule, la ceinture et le tableau (accents corrects).
2. **E3** : faire le tour des pièces. Pas de matériau gris, pas d'objet qui flotte. Regarder la tache de sang de l'entrée et du salon en rasant (observation ci-dessus), et comparer avec l'éditeur si elle paraît blanche.
3. **Contrôles** : souris et clavier en Shipping. Porter (clic droit maintenu), lancer (clic gauche), R, E, F, G, 1 à 4, molette. Tester aussi Échap (que fait-il en Shipping ?) et Alt+Entrée.
4. **E6, fuite** : bouton S'échapper, vue en 3e personne avec la zone jaune, résultat **ÉCHEC — échappé, 75,5 %**. Puis **Retour au menu**.
5. **E5** : **Jouer** à nouveau. La partie doit être neuve (chrono 08:00, corps et objets à leur place, aucun reste de la partie précédente).
6. **E8, réussite à la main** : le scénario de la fiche T011, cachette 1, attendre la fin du chrono (8 min en Shipping). Résultat : **RÉUSSITE < 25 %**. Puis Retour au menu.
7. **E4 ou E7, un échec à la main** : arrestation dans la chambre, ou cachette 1 sans rien faire. Il faut attendre 8 min en Shipping. Pour aller plus vite, faire ce test en Development avec `Nettoyeur.Mission.FinChrono` dans la console (`²`).
8. **E9** : après chaque fin, **Retour au menu** puis **Quitter**. La fenêtre se ferme, aucune fenêtre « crashed », et le processus disparaît du Gestionnaire des tâches.
9. **Plein écran** : lancer une fois sans `-windowed` (double-clic simple). La résolution doit être correcte, l'interface lisible, et Alt+Tab doit fonctionner.
10. Si quelque chose cloche, refaire le même test en Development et joindre `Builds/Sprint01/Development/Windows/Nettoyeur/Saved/Logs/Nettoyeur.log`.

---

## QA T011 (revérification n° 2 : D036 à D040) — La maison (greybox) — 2026-12-14
**Verdict :** ❌ **Renvoyé à l'orchestrateur** (corrections de documentation et d'équilibrage du scénario, aucun défaut de code bloquant).
- Tout le code nouveau (D036, D037, D038, D039) fonctionne avec les vraies liaisons de touches.
- La maison D040 passe les tests de niveau (sorties, zones, ronde, cachettes, arrestation, 75,5 %).
- Mais deux points empêchent de valider :
  - **R6** : le scénario de réussite documenté (18,9 %, « aucune tache nettoyée ») **échoue** quand on le joue avec les vrais gestes (27,1 %).
  - **R7** : la fiche et plusieurs journaux décrivent des touches fausses (« clic gauche » pour porter).

**Branche et méthode.**
- Branche `tache/T011-maison`, HEAD `13fa7d5`, arbre propre avant mon rapport.
- Éditeur ouvert avec le code compilé par l'orchestrateur (Build.bat, éditeur fermé). Je n'ai rien compilé.
- Environ 12 sessions de PIE, sur deux sessions d'éditeur : le 2026-12-13 (éditeur en arrière-plan, environ 3 images/s) et le 2026-12-14 (environ 9 à 45 images/s). Le log du 13 est relu dans `Saved/Logs/Nettoyeur-backup-2026.12.13-15.36.10.log`.
- Les gestes passent par les fonctions **réellement liées aux touches** (D019 : `IA_Grab` → `Grab` / `ReleaseGrab`, `IA_Lancer` → `BasculerModeLancer`, R → `Pull` / `RelacherPull`, molette → `UtiliserMolette`). Je n'ai **pas** utilisé `ActionPrincipale`, qui n'est plus branché depuis D019.
- Déplacements pas à pas : `SetActorLocation` avec balayage de collision, ou `AddMovementInput`.
- `slomo 0.1` pour les tests physiques faits à 3 images/s.
- Écarts de procédure, signalés honnêtement :
  - `Nettoyeur.Housse ouvrir|fermer` à la place de E ;
  - `Nettoyeur.TestRanger` pour 2 morceaux sur 3 (la jambe et le bras de la salle de bain) ;
  - quelques téléportations du joueur seul, mains vides, pour aller d'une pièce à l'autre.
- Le 2026-12-13, entre 15 h 28 et 15 h 34, le log montre deux parties que **je n'ai pas jouées** (sans doute le développeur) : je ne les compte pas.

### Compilation
Aucune par moi (compilée par l'orchestrateur, Build.bat éditeur fermé). Le diff `10dd64c..13fa7d5` touche :
- `Housse` ;
- `InteractionComponent` (`DesactiverVisee`) ;
- `MissionSubsystem` (D039) ;
- `PersonnageNettoyeur` (`QuitterMaison`) ;
- `Policier` (D038, D039) ;
- `InventaireComponent` (commentaire) ;
- `Build.cs` et `.uproject` (plugin `ProceduralMeshComponent`).

### Touches réelles (demande de l'orchestrateur)
**Ce qui est vraiment configuré** (lu en lecture seule) :
- `IMC_Default` : `IA_Grab` ← **Right Mouse Button** ; `IA_Lancer` ← **Left Mouse Button** ; `IA_Pull` ← R ; `IA_Essuyer` ← E (Utiliser est aussi lié à E en C++) ; `IA_PuissanceLancer` ← molette ; F ; G ; 1 à 4.
- `WBP_Interaction` → Class Defaults → *Textes Interactions* : Grab = **« Clic droit (maintenir) : Porter »** (D019). Les valeurs par défaut du C++ (« Clic gauche : Saisir ») sont donc écrasées.

**Prompt observé en jeu** (texte lu dans `TexteInteraction`) :
- housse visée : « Clic droit (maintenir) : Porter » puis « E : Ouvrir la housse » (pas de ligne R) ;
- corps visé : « R (maintenir) : Tirer » ;
- bras visé : « Clic droit (maintenir) : Porter » ;
- tache visée avec l'éponge : « E : Nettoyer (Éponge) » ;
- outil visé : « F : Ramasser (Chiffon) ».

**Ce que le joueur fait réellement :**
- **porter** la housse, un morceau, la lampe ou la chaise : **maintenir le clic droit** ;
- la **poser** : relâcher le clic droit ;
- **lancer** : en maintenant le clic droit, **clic gauche** (arme l'arc ; la molette règle la puissance), puis **relâcher le clic droit** ;
- sur la housse, le clic gauche ne fait rien : le mode lancer est refusé (`IsModeLancer` = faux, vérifié) ;
- **molette** en portant (hors arc) : fait tourner l'objet de 15° par cran.

**Lignes de doc fausses à corriger (orchestrateur) :**
- `doc/taches/T011-maison.md` :
  - Q7 (l. 164) : « Clic gauche : Saisir » → « Clic droit (maintenir) : Porter » ;
  - Q9 (l. 166) : « la porter (clic gauche) » → « la porter (clic droit maintenu) » ;
  - tests du développeur 5 (l. 216), 7 (l. 218), 8 (l. 219, « Pose-la (clic gauche) » → « relâche le clic droit »), 9 (l. 220, « Reprends-la (clic gauche) ») ;
  - test 11 (l. 222) → « Lampe : maintiens le clic droit pour la porter, clic gauche pour armer l'arc, relâche le clic droit pour la lancer par F1 ».
- `doc/agents/gameplay-cpp.md`, entrée D037 :
  - l. 237 : la remarque dit « Grab est le clic gauche… (D018) », alors que c'est **D019** qui s'applique ;
  - l. 276, 277, 344, 350, 359, 368 : clic gauche / clic droit inversés.
- `doc/agents/editeur-contenu.md` : l. 254, 255, 258, 291, 378, 380, 392, 403. L'équivalence « `ActionPrincipale` = clic gauche » et « `EntrerModeLancer` = clic droit maintenu » est celle de D018, plus branchée depuis D019.
- `doc/00_etat-projet.md` : l. 25 (« Grab (clic gauche) »), l. 28 (« clic gauche → `IA_Grab` »), l. 59. L'IMC dit `IA_Grab` ← clic droit.
- Code (commentaires seulement, sans effet en jeu) :
  - `Source/Nettoyeur/Corps/Housse.cpp` l. 89 et 91 ;
  - `Source/Nettoyeur/Corps/Housse.h` l. 15 ;
  - `Source/Nettoyeur/InteractionComponent.cpp` l. 403 ;
  - valeur par défaut `WidgetInteraction.cpp` l. 27 (« Clic gauche : Saisir », masquée par le WBP ; à aligner sur D019 pour éviter la confusion).

### Critères d'acceptation
- [x] **Menu → Jouer → `L_Maison`**, mission démarrée (`Mission demarree : DA_Mission_Maison … 480 s`) ; Retour au menu depuis le résultat, testé 5 fois.
- [x] **Maison D040** :
  - murs relevés : 20 × 14 m, portes de 120 cm (P1 x 130–250, P3 y 250–370, P2 y 250–370, PE y 1000–1120), fenêtres de 120 cm ;
  - **sorties à pied impossibles** : balayage de la capsule vers l'extérieur arrêté à PE x 45, P2 x 1955, F1 et F2 y 45 (y compris debout sur le plan de travail, z 190 et 260), F3 et F4 y 1355 (y compris sur la baignoire).
- [x] **Spawn** : 4 outils, 1 housse, tableau, bouton (positions relevées).
- [x] **Preuves** : `ListePreuves` donne 13 preuves, total 53,00, aucune `Evacuee=oui`, aucun `_Test`. Le couteau caché est atteint par la vraie visée depuis (60 ; 65) et n'est **jamais vu** par la ronde, ni en restant, ni en fuyant.
- [x] **Zones Dehors** :
  - lampe par F1, couteau par F1, chaise par F2 : `Preuve evacuee dehors` (vrais gestes : clic droit, clic gauche, relâcher) ;
  - housse pleine par P2 : `Housse evacuee dehors : Housse, 4 preuve(s)` ;
  - housse **vide** par PE : `Evacuation refusee : la housse Housse est vide` ;
  - housse **ouverte** : `… est ouverte`, puis, fermée dehors, évacuée ;
  - zone de F3 : une jambe posée dedans donne `Evacuation refusee … il faut la housse` (voir N3 pour le lancer).
- [x] **Ronde** :
  - arrêts 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 de **3,0 s** ;
  - aucun `passage bloque` ;
  - durée **71,1 s** à vitesse 1 (éditeur au premier plan).
- [x] **Cachettes** :
  - cachette 1 (460 ; 1320), vitesse 2 : jamais vu, ronde complète ;
  - cachette 2 (1795 ; 900) : jamais vu jusqu'au point 12 (puis fuite volontaire) ;
  - au centre de la chambre (840 ; 1125), **vitesse 1** : `voit le joueur` puis `arrestation` → `ECHEC | Raison = Arrete` (voir N1 pour la vitesse 2).
- [ ] **Équilibrage**. Sans rien faire : 75,5 % (Q15 et Q13). Mais le **scénario de réussite documenté échoue avec les vrais gestes : R6**.
- [x] **Log** : aucun Warning ni Error de `LogMission`, `LogPolice`, `LogPreuves`, `LogCorps`, `LogOutils`, `LogInteraction` dans les deux sessions. Seuls restent les messages du moteur (Streaming, Http, EOS, Audio) et les erreurs Python d'autres agents. **Non-régression** OK : nettoyage, outils, Grab, Pull, lancer, corps, housse, ronde.
- [ ] **Journaux** : **R7** (touches) et R6 (valeurs attendues).
- [x] **D038** (champ de vision) :
  - composant `ChampVision` caché avant la ronde, **affiché** pendant (`Champ de vision = affiche`), **caché** sur le résultat ;
  - capture en 3e personne pendant la fuite : zone jaune translucide au sol devant le policier, dans le salon ;
  - le découpage aux murs et le balayage sont à confirmer à l'œil par le développeur (procédure, étape 9).
- [x] **D039** (fuite) :
  - Échapper **pendant le nettoyage** : `Camera : la vue suit le policier Policier_1 (troisieme personne)`, `quitte la maison`, `0 objet(s) emporte(s)`, ronde complète, `ECHEC | Echappe | 75.5 % | Vues = 11 | Restantes = 2` (couteau non vu) ;
  - réticule et ceinture `Collapsed` ; joueur caché et sans collision ; cible de vue = `Policier_1` ;
  - Échapper **pendant la ronde** (cachette 2, après le point 12) : `les policiers continuent sans lui`, 2e appel `deja parti`, fin `Echappe 75.5 %` ;
  - **lampe tenue** au moment de fuir : `1 objet(s) emporte(s), dont 1 preuve(s)`, fin `Vues = 9 | Emportees = 1 | 62.3 %`, lampe non vue (bras SdB déjà évacué dans cette partie : (40 − 3 − 4) / 53 = 62,3 %, cohérent avec les 69,8 % annoncés sans ce bras) ;
  - **ronde simulée sans policier** : pas testable en jeu, car `L_Maison01` n'a ni policier **ni mission** (`Mission : aucune`). Le chemin de code `SimulerRonde` est inchangé (relu).

### Tests D036 / D037 en détail
| Test | Résultat |
|---|---|
| Housse portée (clic droit), molette 6 crans → lacet 0 → 90°, tangage et roulis à 0 | OK |
| Housse portée de l'entrée au salon par **P1** (lacet 90), puis par **P3** et **P2** jusqu'à dehors (lacet 0 à 3) | OK, sans blocage |
| Vitesse pleine (88 kg, facteur 0,47) : `MaxWalkSpeed` = **283,2** ; vide après lâcher : 600 | OK |
| Clic gauche (`BasculerModeLancer`) avec la housse en main | `IsModeLancer` = faux : ne se lance pas, OK |
| Courir (600 cm/s, `AddMovementInput`) deux fois à travers la housse au sol | housse immobile (870 ; 321 ; 8,0), joueur jamais soulevé (z 98), OK |
| Corps tiré (R) au salon, `slomo 0.1` : suit le joueur, reste au sol (z 11,7) | OK. Il **pousse** la housse ouverte (5 kg) de 120 cm au lieu de monter dessus ; lâché en la chevauchant → `Corps_Demembre range` |
| Bras de la cuisine porté (clic droit) et lâché au-dessus de la housse | `Bras_Cuisine range` OK |
| Molette en **Grab** (chaise) : cible du Physics Handle lacet 0 → 45, tangage 0, roulis 90 inchangés | OK |
| Molette en **mode lancer** (chaise) : puissance 0,6 → 1,0, rotation inchangée | OK |
| Molette **sans objet** (session du 2026-12-11, code inchangé depuis) : passe à l'outil voisin | OK |
| Pull dans `Lvl_FirstPerson` (`BP_ObjetPull_Test`) : regard levé à +10°, l'objet reste à z 260,8 (sol) ; le joueur tourne de 56°, l'objet aussi | OK (D035 et D036) |
| Passage de 180° à −180° (housse 172 → −172, lampe 179 → −166) | pas de saut, pas de tour en trop |

### Problèmes
- **R6 — Scénario de réussite faux avec les vrais gestes (équilibrage / doc, majeur).**
  - Joué le 2026-12-13 :
    - housse portée P1 ;
    - corps **traîné à R** jusqu'à la housse ;
    - bras de la cuisine **porté** ;
    - jambe et bras de la salle de bain par `TestRanger` ;
    - housse fermée et évacuée par P2 ;
    - chaise par F2, lampe et couteau par F1 ;
    - aucune tache nettoyée ;
    - cachette 1, `FinChrono`, vitesse 2.
  - Résultat : **`ECHEC | RondeTerminee | 27.1 % | Vues = 8 | Restantes = 1 | Evacuees = 7 | Traces du joueur = 3`**, total 59.
  - Cause : le **saignement** (T009) crée des taches « origine Joueur » quand on déplace le corps et les morceaux. Ici 3 taches de 2 (`BP_TacheSang5/6/7`). Une jambe portée puis lancée en a laissé **8** à elle seule le 2026-12-14 (`Saignement … (8 / 20)`).
  - Calcul : 5 taches d'origine + 3 traces = 16 / 59 = 27,1 %. Les 18,9 % de la fiche (Q14, test 15, journal `editeur-contenu`) ne valent que si **rien ne saigne** (rangement par `TestRanger`).
  - La mission reste gagnable : nettoyer 2 traces donne 12 / 59 = 20,3 %. Mais le scénario documenté doit dire de **nettoyer les traces laissées en traînant ou en portant**, et ses valeurs attendues doivent être refaites avec les vrais gestes.
  - À trancher par l'orchestrateur : doc seule, ou rééquilibrage (saignement des morceaux portés, seuil).
- **R7 — Touches fausses dans la doc** (liste ci-dessus). Doc seulement : le jeu et le prompt sont justes (D019).
- **N1 — Arrestation à vitesse 2** : au centre de la chambre, vitesse 2, le policier voit le joueur 0,39 s puis 0,60 s sans l'arrêter (le délai d'arrestation n'est pas accéléré). À vitesse 1 : arrestation. Q13 doit préciser « vitesse 1 ».
- **N2 — Housse reprise dans une zone Dehors** : une housse déjà posée dans une zone, reprise puis relâchée **sans sortir de la zone**, n'est pas réexaminée. `ComposantDepot` ne surveille que les objets **entrés** tenus. Il faut la rentrer puis la ressortir (ou la fermer sur place, ce qui marche). C'est un comportement de T008 / T009 ; à noter pour le joueur.
- **N3 — Objet lancé très vite à faible fréquence d'images** : à environ 9 images/s, une jambe lancée par F3 est retombée à y 2413, **au-delà** de la zone (y 1420–1720), sans aucun événement. Posée dans la zone, elle est bien refusée. C'est une limite du test à basse fréquence (zone de 3 m), à vérifier par le développeur au premier plan.
- **N4 — Le corps traîné pousse la housse ouverte** (5 kg) au lieu de passer dessus : il suffit de le lâcher en chevauchant la housse. Ce n'est pas un défaut, mais il faut le signaler au développeur.

### Relecture code (piste code)
- **D037** :
  - `ECC_Pawn = Ignore` est redit au `BeginPlay` (raison expliquée) ;
  - `GetMasseContenu` lit `MasseKg`, et non la masse physique (correct, car le contenu ne simule plus) ;
  - la formule du facteur est bornée.
- **D039** :
  - `FaireQuitterMaison` fige la liste des emportés **avant** `DesactiverVisee` (qui lâche l'objet tenu) ;
  - il coupe la physique des emportés pour qu'ils ne tombent pas sous le sol ;
  - `SignalerArrestation` est ignoré après la fuite ;
  - le double `Echapper` est géré ;
  - `DesactiverVisee` coupe le mode lancer avant de relâcher (sinon `ReleaseGrab` lancerait l'objet).
- **D038** : tick limité à 0,1 s, composant caché hors ronde ; plugin déclaré dans le `.uproject` et le `Build.cs`.
- Pas de `DrawDebug` ajouté, pas de doublon trouvé.
- Seuls défauts : les commentaires de touches (R7).

### Relecture documentation
- Les entrées de `gameplay-cpp` (D036 à D039) et d'`editeur-contenu` (D040, D038, D037) sont complètes : gestes Unreal décrits, notions ajoutées à `doc/notions.md` (angle relatif, maillage procédural, etc.).
- Problèmes : les touches (R7) et les valeurs attendues du scénario (R6).
- `gameplay-cpp` a lui-même signalé le doute sur la touche (l. 368). La réponse est **D019** : `IA_Grab` = clic droit maintenu. D037 est donc juste, et ce sont les journaux qui se trompent.

### Procédure de validation pour le développeur
1. Éditeur **au premier plan**. `L_MenuPrincipal` → Play → **Jouer**.
2. Vise la housse : le prompt dit « **Clic droit (maintenir) : Porter** » et « E : Ouvrir la housse ».
3. **Maintiens le clic droit** : tu portes la housse. Molette : elle tourne de 15° par cran. Passe P1 vers le salon. Relâche le clic droit pour la poser.
4. Cours à travers la housse posée : elle ne bouge pas.
5. E pour l'ouvrir. Tire le corps avec **R** et lâche-le sur la housse : « rangé » (il peut la pousser, lâche-le quand il la chevauche). Porte les 3 morceaux (clic droit) et lâche-les au-dessus. E pour fermer.
6. **Regarde le sol** : des taches de sang sont apparues là où tu as traîné le corps et porté les morceaux (R6). Nettoie-les avec l'éponge (F pour la ramasser, E sur la tache, 4 fois).
7. Reprends la housse (clic droit maintenu) : tu es nettement plus lent. Porte-la par P3 puis P2 et relâche-la dehors : « housse évacuée, 4 preuves ».
8. Lampe, chaise, couteau : clic droit maintenu pour porter, **clic gauche** pour armer l'arc, molette pour la puissance, relâche le clic droit pour lancer par une fenêtre. Vérifie à chaque fois qu'ils sont évacués (et pas retombés plus loin que la zone, N3).
9. Va en cachette 1, `Nettoyeur.Mission.FinChrono` (vitesse 1). Regarde la **zone jaune au sol** devant le policier : elle s'arrête aux murs et balaie aux arrêts. Note le score et ce qui est « vu ».
10. Nouvelle partie, **S'échapper** tout de suite : vue derrière le policier, zone jaune visible, résultat « Échappé » 75,5 %, Retour au menu.
11. Nouvelle partie, reste au centre de la chambre, FinChrono à vitesse 1 : arrêté.
12. Dans Blender : rien (pas d'asset dans cette tâche).

---

## QA T011 (revérification n° 1 : R1, R2, R3) — La maison (greybox) — 2026-12-11
**Verdict :** ❌ **Renvoyé à l'orchestrateur.**
- R1, R2 et R3 sont corrigés.
- Mais le vrai Pull de la housse fait apparaître un **nouveau bloquant (R5)** : la housse ne peut pas aller de l'entrée au salon, et le scénario de réussite reste injouable à la main.

**Branche et méthode.** Branche `tache/T011-maison`, HEAD `6da9f10`. Live Coding : `Live coding succeeded` à 15:34:51 dans le log. 5 sessions de PIE.

Ce que j'ai utilisé :
- les fonctions de jeu `Pull`, `RelacherPull`, `ActionPrincipale` et `EntrerModeLancer` ;
- `K2_TeleportTo` et `SetControlRotation` pour le joueur ;
- les commandes `Nettoyeur.*`.

Ce que je n'ai pas fait : brancher un delegate Python, ou appeler `set_editor_property` en PIE. État final : aucun paquet modifié, `git status` propre, `L_Maison` rouvert dans l'éditeur.

### Compilation
- Pas de build lancé par moi : Live Coding a été fait par le développeur, `Live coding succeeded` à 15:34:51.
- Relecture du diff `b365500` :
  - le rayon de sol part maintenant de `HeldBottomZ + PullStepHeight` (50 cm), le reste ne change pas ;
  - le code est simple, commenté et sans Tick ajouté ;
  - D035 est consignée dans `decisions.md`.

### Points renvoyés
- **R1 — corrigé pour le plafond.**
  - Vrai Pull de la housse dans l'entrée : elle reste au sol, de **z 8,0 à 11,4**, sur 8 déplacements (avant : 294 à 329).
  - Vrai Pull du corps démembré dans le salon : il reste au sol (z 11,8 à 15,5) tant qu'il ne touche pas de meuble.
  - Le cas « sous ou près d'une table ou d'un lit » n'existe pas tel quel : les meubles sont des blocs pleins, on ne peut rien glisser dessous.
  - **Effet de la marche de 50 cm, que j'ai observé** : en tirant le corps vers la table basse (45 cm), l'objet monte dessus, puis il est passé **à travers le canapé** (corps retrouvé en x 89, dans le volume x 70–160). Ce n'est pas fiable à 3 images par seconde (l'éditeur est en arrière-plan) : **à refaire par le développeur au premier plan** (procédure, étape 3).
- **R2 — corrigé.**
  - Couteau saisi avec la **vraie visée** depuis le passage nord : joueur en (50 ; 60), caméra (50,9 ; 46,6 ; 167,5), tangage −44,3° → focus `Couteau_DerriereCanape`, `ActionPrincipale` → objet tenu.
  - Ronde complète, joueur dans la **cachette 2** (vitesse 2) : `11 preuve(s) vue(s)`, **sans le couteau**, `ECHEC | RondeTerminee | 75.5 % | Vues = 11 | Restantes = 2` ; jamais `voit le joueur`.
  - Je n'ai pas réussi à relancer le couteau par une fenêtre : en téléportant le joueur, l'objet tenu traîne derrière et se coince dans les murs. C'est un artefact du test, pas du niveau. Le passage d'objets par les fenêtres avait déjà été prouvé au premier passage.
- **R3 — corrigé** : `Sol_Dehors` = `WorldGridMaterial` dans le journal (§4.4 et nouvelle entrée §4.5).

### Nouveau problème
**R5 — BLOQUANT — La housse traînée ne passe pas la porte entrée → salon (P1), ni aucune porte « dans l'autre sens ».**
- *Constat* :
  - le vrai Pull garde l'**orientation de la saisie** : `HeldTargetRotation` est figé dans `Pull()`, et le Physics Handle tient la rotation (*Soft Angular Constraint*, rigidité 1500) ;
  - la housse est posée en long sur l'axe X (190 × 70 cm) et ne peut être que tirée (profil : Pull et Utiliser seulement) ;
  - tirée vers le nord, elle bute sur le mur y = 500 : centre bloqué à **y 543**, lacet −4° au plus, même en tirant en biais (elle s'enfonce de 2 cm dans le sol contre le montant). P1 ne fait que 100 cm de large.
- *Conséquence pour le plan* :
  - un objet long orienté selon X ne passe que les portes des murs x = cte : PE, P6, P3, P2 ;
  - orienté selon Y, il ne passe que celles des murs y = cte : P1, P4, P5, P7, P8 ;
  - la housse part de l'entrée, le corps est au salon, la sortie la plus proche est P2 (cuisine). Il faut donc passer des portes **des deux sortes** : **impossible**, quelle que soit l'orientation de départ ;
  - la housse ne peut pas atteindre le corps, ou ne peut plus ressortir.
  - Le corps démembré (162 cm de long, selon X) a le même problème pour aller du salon vers l'entrée par P1.
  - **Le scénario de réussite au vrai Pull est donc injouable**, comme demandé.
- *Pourquoi personne ne l'avait vu* : au premier passage, la housse ne pouvait pas être tirée du tout (R1), et l'agent l'avait poussée avec une vitesse.
- *Correctifs possibles* (au choix de l'orchestrateur) :
  - (a) niveau (`editeur-contenu`) : élargir P1 à ≥ 210 cm (par exemple x 40 → 250). Le trajet entrée → P1 → salon → P3 → cuisine → P2 devient faisable avec une housse en long selon X. C'est un écart à la règle « portes 100 cm » de la fiche ;
  - (b) code (`gameplay-cpp`) : en Pull, faire suivre au lacet de l'objet le lacet du joueur (ou le laisser libre). C'est plus naturel pour un corps qu'on traîne, mais cela change T002 / T009.

### Non-régression du Pull dans `Lvl_FirstPerson` (D035)
- **Relevé statique des plateformes**, toutes en lecture :
  - les blocs et quarts de cylindre (`SM_Cube*`, `SM_QuarterCylinder*`) font tous **200 cm** de haut, au-dessus de la marche de 50 cm : **un objet tiré bute contre toutes les plateformes**. Avant D035, le rayon parti de +500 cm trouvait leur dessus et y hissait l'objet ;
  - les **rampes** `SM_Ramp*` montent de 200 cm sur 400 (26,6°) : on peut toujours y monter et en descendre, tant que l'objet ne traîne pas de plus d'environ 100 cm derrière le point visé ;
  - le disque central `SM_Cylinder` (200 → 210, soit +10 cm) passe.
- **Test réel non concluant** : `BP_ObjetPull_Test` saisi (vrai `Pull` : OK), mais les déplacements par téléportation à 3 images par seconde ont projeté le joueur (z 661). Glisser au sol, passer contre une caisse, lâcher au bord du vide, descendre d'une plateforme : **à faire par le développeur** (procédure, étape 4).

### Critères d'acceptation (état après cette revérification)
- [x] Preuves placées, une preuve masquée **et déplaçable** (R2 corrigé).
- [ ] Aucune régression (Pull, housse) : le plafond est réglé (R1), mais la housse ne peut pas faire le trajet (R5).
- Les autres critères restent cochés ; aucun Warning ni Error du jeu dans le log depuis 15:34.

### Relecture documentation
- L'entrée « correctifs R2/R3 » d'`editeur-contenu` est conforme : gestes, valeurs, contrôles de lignes de vue chiffrés.
- L'entrée de `gameplay-cpp` (D035) est présente.
- Le §4.10 du journal T011 (« Housse : entrée → salon… ») suppose un trajet impossible (R5).

### Procédure de validation pour le développeur (éditeur au premier plan)
1. Dans `L_Maison`, viser la housse et maintenir **R** : elle doit rester au sol en la traînant dans l'entrée. Essayer de la faire passer par la porte du salon : aujourd'hui elle bute (R5).
2. Aller derrière le canapé par le nord, viser le couteau, clic gauche : il est saisi.
3. Au salon, tirer le corps avec **R** vers la table basse, puis vers le canapé : noter s'il monte sur la table (marche ≤ 50 cm, voulu par D035) et s'il traverse le canapé (non voulu).
4. Dans `Lvl_FirstPerson`, tirer `BP_ObjetPull_Test` :
   - sur le sol plat : il glisse ;
   - contre une caisse : il la longe ;
   - jusqu'au bord du plateau central (200 cm) : il est lâché et tombe ;
   - en descendant et en remontant une rampe (`SM_Ramp11`, à l'est du plateau) : il suit ;
   - contre une plateforme de 200 cm : il bute (nouveau comportement voulu).

---

## QA T011 — La maison (greybox) — 2026-12-11
**Verdict :** ❌ **Renvoyé** :
- **R1** (le Pull soulève les objets jusqu'au plafond) est à l'**orchestrateur**, qui choisit le correctif : niveau (`editeur-contenu`) ou code (`gameplay-cpp`) ;
- **R2** (le couteau masqué ne peut pas être ramassé) est à **`editeur-contenu`**.

Tout le reste est conforme : niveau, ouvertures, murs invisibles, zones Dehors, ronde, cachettes, équilibrage, menu, log.

**Branche et méthode.** Branche `tache/T011-maison`, HEAD `b0fcea1`. Éditeur ouvert, MCP Unreal. 8 sessions de PIE (`editor_request_begin_play` / `end_play`).

Ce que j'ai utilisé :
- les commandes `Nettoyeur.*` et `BugItGo` / `Walk` ;
- côté joueur : `K2_TeleportTo`, `LaunchCharacter` et `SetControlRotation` ;
- les vraies fonctions de jeu :
  - `ActionPrincipale` (saisir, lancer), `EntrerModeLancer` et `Pull` / `RelacherPull` de l'`InteractionComponent` ;
  - `RamasserOutilVise` et `SelectionnerEmplacement` de l'inventaire ;
  - `TenterNettoyage` ;
  - `GererClicJouer` / `GererClicRetourMenu` (les fonctions branchées sur les boutons) ;
- `SetPhysicsLinearVelocity` sur un objet, seulement pour la porte d'entrée, la fenêtre de la salle de bain et la housse fermée.

Ce que je n'ai pas fait : brancher un delegate Python, ou appeler `set_editor_property` en PIE. État final : aucun paquet modifié, `git status` propre.

### Compilation
Aucune : pas de C++ modifié.

### Critères d'acceptation
- [x] **Menu → Jouer → `L_Maison`, mission, S'échapper → résultat → menu.**
  - `GererClicJouer` → `LoadMap: /Game/Nettoyeur/Maps/L_Maison`, `Game class is 'BP_FirstPersonGameMode_C'`, `Mission demarree : DA_Mission_Maison … chrono 480 s, seuil 25.0 %`.
  - Tableau lisible dans l'entrée (capture) ; *Niveau Mission* lu sur le widget = `L_Maison`.
  - `Nettoyeur.Mission.Echapper` → `ECHEC | Raison = Echappe` ; `GererClicRetourMenu` → `LoadMap: L_MenuPrincipal`, `BP_GameModeMenu_C`.
- [x] **6 pièces, ouvertures, plafond, éclairage ; impossible de sortir ou de traverser un mur.**
  - Les 102 acteurs ont les cotes du journal, à 1 cm près (lecture des boîtes englobantes).
  - Murs et meubles : `BlockAll`, mobilité Static.
  - Captures de l'entrée, du salon, de la cuisine, du couloir, de la chambre et de la salle de bain : éclairées, sans trou ni fuite de lumière, rien ne flotte ; ciel bleu foncé visible par les fenêtres à hauteur d'yeux.
  - Sortie à pied, joueur projeté vers dehors avec un saut de 420 cm/s (voir le tableau Q5) : arrêté chaque fois.
  - Le joueur ne peut pas s'accroupir (pas d'action Crouch) : avec sa capsule de 192 cm, il ne passe aucune fenêtre de 100 cm.
- [x] **Spawn** : 4 outils, 1 `BP_Housse` (corps physique x 90–280, y 1010–1080 : il ne touche aucun mur), `BP_TableauObjectifs`, `BP_BoutonEchapper` sur son socle, `ConfigMission`, `PlayerStart` (150 ; 950) avec un regard à −90°.
- [ ] **Preuves placées, aucun asset de test, une preuve masquée** : 13 preuves, total 53, aucun `_Test` ; le couteau est bien invisible pour la police. **Mais on ne peut pas le ramasser (R2)** : la preuve masquée ne peut donc jamais être « déplacée ».
- [x] **Chaque ouverture évacue ; rien n'est évacué au démarrage ; aucune zone ne touche l'intérieur.**
  - Les 6 zones sont hors de l'emprise de la maison (x −10 → 1610, y −10 → 1110) : la plus proche est à 10 cm de la face extérieure.
  - Au démarrage, `ListePreuves` donne `Evacuee=non` pour les 13 preuves.
  - Évacuations : voir le tableau Q6 / Q7.
- [x] **Ronde** : toutes les pièces, **81,9 s** à vitesse 1 (éditeur en arrière-plan, de 15:14:42,07 à 15:16:03,98) ; 10 arrêts de 4 s aux points 0, 3, 4, 6, 8, 10, 12, 14, 16 et 19 ; aucun `passage bloque` ; `fin du chemin` atteinte dans les 4 rondes jouées.
- [x] **Cachettes** :
  - cachette 1 (400 ; 1010), vitesse 1, et cachette 2 (1500 ; 800), vitesse 2 : jamais `voit le joueur` ;
  - hors cachette (700 ; 900) : `voit le joueur` vers le point 16, puis `joueur vu depuis 0.67 s, arrestation` → `ECHEC | Raison = Arrete`.
- [x] **Équilibrage**, recalculé à partir des gravités :
  - total : 12 + 3 × 4 + 6 + 2 × 3 + 5 × 2 + 7 = **53** ;
  - sans rien faire, la police voit tout sauf le couteau (6) et l'empreinte (7, UV) : 40 / 53 = **75,5 %**, mesuré `ECHEC | RondeTerminee | 75.5 % | Vues = 11 | Restantes = 2` ;
  - scénario de réussite (corps et 3 morceaux en housse par la porte arrière, lampe et chaise dehors, aucune tache nettoyée) : 10 / 53 = **18,9 %**, mesuré `SUCCES | 18.9 % | Vues = 5 | Evacuees = 6` (6 et non 7 : le couteau n'a pas pu sortir, R2 ; sans effet sur le score, la police ne le voit pas).
- [ ] **Log sans Warning ni Error, aucune régression.**
  - Log : aucun Warning ni Error de 14:58 à 15:19 (hors `LogPython`).
  - **Régression du Pull dans `L_Maison` (R1)** : la housse et le corps ne peuvent pas être traînés.
- [x] **Journaux, notions, Fil pédagogique** : conformes (remarques mineures plus bas). Le Fil pédagogique reste à remplir à la validation, comme prévu.

### Tableau des tests
| # | Test | Valeur obtenue | Résultat |
|---|---|---|---|
| Q1 | Menu → Jouer | `L_Maison`, `BP_FirstPersonGameMode_C`, chrono 480 s | OK |
| Q2 | `ListePreuves` | 13 preuves, total 53,00, corps 12 (surchargée), aucune évacuée, aucun `_Test` | OK |
| Q3 | `Ronde.Etat` | `Policier_1 \| Cache \| Point 1/20 (arret) \| (70 ; 850 ; 92)` | OK |
| Q4 | 6 pièces (captures) | éclairées, lisibles ; ciel bleu foncé, sol extérieur gris foncé | OK |
| Q5 | Sortie à pied (projection de 900 cm/s + saut de 420 cm/s) | PE : x = 44,9 (et en diagonale, en l'air à z 185) ; P2 : x = 1555,1 ; F2 debout sur le plan de travail : y = 44,95 ; F4 debout sur la baignoire : y = 1055,05 ; F1 : y = 44,95 ; F3 : y = 1055,05 | OK |
| Q5b | Rayons Visibility à travers les 6 ouvertures | aucun impact (bloqueurs : Visibility, Camera, PhysicsBody = Ignore ; Pawn = Block ; Query Only ; cachés en jeu) | OK |
| Q6 | Vrai lancer visé (`ActionPrincipale` + `EntrerModeLancer`) | F1 lampe → `Preuve evacuee dehors : Lampe_Renversee` ; F2 chaise → `… Chaise_Renversee` ; F3 jambe → elle traverse (y = 1377 dehors), `Evacuation refusee … il faut la housse` (règle correcte) ; F4 chiffon et PE éponge (vitesse donnée) → `Outil jete dehors` | OK |
| Q6b | Prendre le couteau derrière le canapé | **impossible**, voir R2 | **KO** |
| Q7 | Housse : vraie traîne (`Pull`) | **la housse monte à z ≈ 294–329, contre le plafond**, voir R1 | **KO** |
| Q7b | Housse poussée (vitesse) par P2 : vide / ouverte / fermée avec 4 objets | `refusee : vide` / `refusee : ouverte` / `Housse evacuee dehors : Housse, 4 preuve(s)`, facteur 0,60 | OK |
| Q8 | Cachette 1, vitesse 1 | 81,9 s, 0 `passage bloque`, joueur jamais vu, `ECHEC RondeTerminee 75.5 % Vues 11 Restantes 2` | OK |
| Q9 | Cachette 2, vitesse 2 | joueur jamais vu, `SUCCES 18.9 %` (scénario Q11) | OK |
| Q10 | Centre de la chambre, vitesse 1 | vu au point 16, arrêté après 0,67 s, `Raison = Arrete` | OK |
| Q11 | Scénario de réussite | `SUCCES \| 18.9 % \| Vues = 5 \| Restantes = 2 \| Evacuees = 6` | OK (sans le couteau) |
| Q12 | S'échapper sur une partie neuve, puis retour au menu | `ECHEC \| Echappe \| 86.8 % \| Vues = 12` → `L_MenuPrincipal` | OK (limite connue) |
| Q13 | Log | 0 Warning, 0 Error du jeu | OK |
| Q14 | Non-régression | `L_Maison01`, `Content/FirstPerson`, `__ExternalActors__` : 0 fichier modifié depuis `1ed8ab6` ; nettoyage OK ; Grab et lancer OK ; **Pull KO dans `L_Maison`** | **KO (R1)** |

### Problèmes
**R1 — BLOQUANT — Le Pull soulève l'objet tiré jusque sur le plafond.**
- *Reproduire* :
  1. Lancer `L_Maison`.
  2. Viser la housse depuis (185 ; 930), avec un regard à −55° vers le bas et vers le sud.
  3. Appuyer sur R (Pull).
- *Obtenu* : la housse passe de z = 8 à **z = 294** (collée sous le plafond), ou à **z = 329** (posée sur le dessus du plafond, après un déplacement). *Attendu* : elle reste au sol (z ≈ 8).
- *Cause* :
  - `InteractionComponent.cpp`, lignes 326–357 : pour trouver le sol sous l'objet tiré, le code lance un rayon **Visibility qui part de 500 cm au-dessus** de la position voulue ;
  - dans une maison, ce rayon touche d'abord le **dessus de `Plafond`** (z = 320 ; vérifié : `Plafond (185, 1000, 320)`) ;
  - le code pose donc l'objet à 320 + 8 + 2 = 330.
- *Conséquences* :
  - la housse et le corps ne peuvent pas être traînés : le scénario de réussite (housse jusqu'à la porte arrière) est **injouable à la main** ;
  - le même défaut soulèverait un objet tiré sous une table.
  - L'agent ne l'a pas vu : il a poussé la housse en lui donnant une vitesse, et il l'a signalé comme non testé.
- *Correctifs possibles* (au choix de l'orchestrateur) :
  - (a) code (`gameplay-cpp`) : faire partir le rayon de la hauteur de l'objet (haut de ses bornes), et non de +500 cm. C'est la vraie correction ;
  - (b) niveau (`editeur-contenu`) : `Plafond` en collision personnalisée avec Visibility = Ignore. Cela ne règle pas le cas d'une table.

**R2 — BLOQUANT — Le couteau masqué ne peut pas être ramassé.**
- *Données* :
  - `Couteau_DerriereCanape` est en (22–28 ; 200–230 ; 0–4), dans une fente de **25 cm** entre le mur ouest (face à x = 10) et le canapé (x = 35) ;
  - la visée du joueur est une sphère de **10 cm** de rayon (`InteractionComponent.cpp`, ligne 107), sur 300 cm ;
  - le tangage de la caméra est bloqué à **−70°** ;
  - la caméra est à au moins x ≈ 44 (rayon de la capsule : 34).
- *Essais* : 450 positions du joueur (au nord, au sud et à l'est du canapé) × 8 points visés sur le couteau, plus 4 essais réels, dont debout **sur** le canapé avec la vraie visée. Le focus est toujours `Salon_Canape` ou `Mur_Ouest_1`, **jamais le couteau**.
- *Conséquences* :
  - Q6 (« prendre le couteau derrière le canapé ») est impossible ;
  - la preuve masquée ne peut jamais être « déplacée » ;
  - S'échapper coûte toujours ses 6 points (86,8 %), quoi que fasse le joueur.
- *Correctif* (`editeur-contenu`) :
  - élargir la fente à **≥ 50 cm**, par exemple canapé de x 60 à 150, ou cacher le couteau ailleurs (sous le lit, derrière la bibliothèque côté pièce) ;
  - puis revérifier en jeu que la ronde ne le voit pas et qu'on peut le saisir avec la vraie visée.

**R3 — mineur — Écart de doc.** `Sol_Dehors` a le matériau `WorldGridMaterial` dans le niveau, alors que le journal (§4.4) indique `BasicShapeMaterial`.

**R4 — mineur — Lisibilité de la traînée.** Les deux taches étirées (`Trainee_SalonCuisine1` et `2`) se lisent comme **deux flaques rondes**, pas comme une traînée : vues du salon (capture), elles ressemblent aux autres taches. C'est acceptable en greybox ; à revoir avec les decals du Bloc 2.

**Constat — limite connue, pas un défaut de T011.** S'échapper sur une partie neuve donne **86,8 % (12 vues)**, contre 75,5 % en restant caché : +6 points, ceux du couteau masqué, compté comme vu par la ronde simulée (D024 / D025).

### Non-régression
- **Nettoyage** : éponge ramassée par la vraie visée (`Outil ramasse : Outil_Eponge`), mise en main, 4 essuyages sur `Tache_Salon1` → `Intensite=0.00 Etat=Neutralisee`, tache cachée ; l'éponge devient `Outil souillé` (comportement T006).
- **Grab et lancer visé** : OK (F1, F2, F3).
- **Corps, housse et règles d'évacuation** : OK (pièce seule refusée, housse vide ou ouverte refusée, housse fermée acceptée).
- **Ronde** : OK.
- **Menu** : OK.
- **Pull** : **KO dans `L_Maison`** (R1). Il marche toujours dans `Lvl_FirstPerson`, qui n'a pas de plafond (code inchangé).
- **Fichiers** : `L_Maison01`, `Lvl_FirstPerson` et ses acteurs externes ne sont pas modifiés (`git diff --name-only 1ed8ab6 HEAD` : 0 fichier). Périmètre de `b0fcea1` conforme à la fiche ; les nouveaux assets sont en LFS.

### Cas limites testés
- Saut en diagonale contre le montant de la porte d'entrée : bloqué.
- Debout sur le plan de travail et sur la baignoire, poussé vers la fenêtre : bloqué.
- Pièce de corps seule jetée par une fenêtre : elle sort physiquement, mais l'évacuation est refusée (règle T009).
- Housse vide, puis ouverte, poussée par la porte arrière : refusée.
- Joueur hors cachette : arrêté.
- Ronde à vitesse 2 : arrêts de 2 s, fin normale.
- Objets évacués : cachés, sans collision (comportement T008).

### Checklist du niveau (relecture du contenu)
- Plan conforme au journal (cotes relues acteur par acteur) : 39 morceaux de mur, sol, plafond, 14 meubles, 6 lumières de 60 cd.
- Les 6 bloqueurs sont conformes : `Custom`, Query Only, WorldStatic, Pawn seul en Block, *Generate Overlap* décoché, cachés en jeu, sans ombre.
- `BP_Preuve_Chaise` / `_Lampe` : Visibility = Block ; évacuation correcte ; dimensions crédibles (chaise 45 × 45 × 90, lampe Ø 25 × 60).
- Le policier démarre à l'intérieur et n'est gêné par aucun bloqueur.

### Relecture documentation
- L'entrée T011 du journal respecte `doc/CONVENTION.md` :
  - fichiers créés et modifiés ;
  - inventaire de départ ;
  - plan ASCII coté et tableaux de positions ;
  - étapes écrites comme dans l'éditeur ;
  - calcul de l'équilibrage ;
  - tests avec valeurs ;
  - correspondance « appel MCP → geste manuel » ;
  - pièges pour le Fil pédagogique.
- Les 5 notions nouvelles sont expliquées dans le journal et ajoutées à `doc/notions.md` ; leurs ancres existent.
- Remarques :
  - le §4.11 et Q6 / Q11 présentent le couteau comme jetable par la fenêtre « testé » : il n'a été sorti qu'en le téléportant (R2) ;
  - le §5 dit honnêtement que la vraie traîne de la housse n'a pas été testée : c'est là que se cache R1 ;
  - R3 (matériau de `Sol_Dehors`).

### Procédure de validation pour le développeur (après correction de R1 et R2)
1. Ouvrir `L_MenuPrincipal` → Jouer → vérifier HUD, chrono 08:00, tableau et réticule.
2. Aller à la housse (entrée), viser, **maintenir R** et la traîner jusqu'au salon : elle doit **rester au sol**, sans monter au plafond (R1).
3. Housse ouverte (E), y traîner le corps (R), aller chercher les 3 morceaux (clic gauche) et les lâcher dedans, fermer (E), traîner la housse par la porte salon → cuisine jusqu'à la **porte arrière** → message d'évacuation.
4. Aller derrière le canapé, **viser le couteau et le prendre** (R2), puis le lancer par la fenêtre de la chambre (clic droit maintenu, clic gauche).
5. Lancer la lampe (fenêtre du salon) et la chaise (fenêtre de la cuisine).
6. Essayer de sortir à pied et en sautant par chaque ouverture : impossible.
7. Se cacher derrière l'armoire de la chambre ; console : `Nettoyeur.Mission.FinChrono` → la ronde dure 60 à 90 s et finit par « MISSION RÉUSSIE ».
8. Rejouer sans rien faire, caché → échec, environ 75 % ; rejouer au milieu de la chambre → arrêté.

---

## QA T010 (re-vérification n° 3, D034 : verdict et réticule) — Ronde de police — 2026-12-11
**Verdict final :** ✅ **Validé QA — en attente du développeur.** Q17 et Q18 sont conformes, Q4 aussi. Je n'ai aucune réserve. Branche `tache/T010-ronde-police`, HEAD `028e236`.

**Méthode.** 4 sessions de PIE (`editor_request_begin_play` / `editor_request_end_play`).
- Commandes : `Nettoyeur.*`, `BugItGo`, `open L_Maison01` (chargement **dans le PIE**) et `shot showui`.
  - `shot showui` est une capture de l'éditeur **avec l'interface**. Elle est écrite par le moteur dans `Saved/Screenshots`, qui n'est pas versionné.
- Lectures : textes `TexteTitre` et `TexteDetails` de `WBP_Resultat`, liste et visibilité des widgets.
- Un seul appel direct : `GererClicRetourMenu`, la fonction branchée sur le clic du bouton.
- Ni delegate Python ni `set_editor_property`. État final : aucun paquet modifié. Le log de 14:12 à 14:17 ne contient aucun Warning ni Error.

### Compilation
- La DLL date de 14:12:49, après `028e236`. Build.bat a été annoncé Succeeded, 0 warning ; je ne l'ai pas relancé (éditeur ouvert).
- Relecture de `fbe4bb7..028e236 -- Source` :
  - **verdict** (`WidgetResultat`) : arrêté → « vu » ; sinon `bSucces` → réussite ou échec dû au score, comme dans `CalculerResultat` ;
  - **réticule** (`UWidgetReticule`) : dessiné dans `NativePaint` (contour, puis carré) et `HitTestInvisible` ;
  - **personnage** : crée le réticule une seule fois, pour un joueur local, et pas si la mission est déjà finie ; le cache à l'écran de résultat ; le retire à `EndPlay`.
  
  Code simple, pointeurs vérifiés, pas de Tick.

### Tests
- [x] **Q17 (a) — caché, fin du chemin** (c'est aussi le **Q4** de non-régression) : 5 preuves vues (les mêmes que Q4), `RondeTerminee`, 66,7 %. Le widget affiche :
  - titre « MISSION ÉCHOUÉE » ;
  - « La police a terminé sa ronde. » / « Échec : la police a trouvé trop de preuves (66,7 % > seuil 25,0 %). » / « Toi, elle ne t'a pas vu. » / « Score des preuves vues par la police : 66,7 % (seuil : 25,0 %) ».
  
  La capture `shot showui` montre toutes les lignes, aucune coupée, et le bouton « Retour au menu » visible et actif.
- [x] **Q17 (b) — arrestation** (joueur au point d'apparition, collisions actives) : arrêté après 0,67 s. Le widget affiche « MISSION ÉCHOUÉE » / « Tu as été arrêté par la police. » / « **Échec : la police t'a vu.** » / « Score des preuves vues par la police : 22,2 % ».
- [x] **Q17 (c) — réussite** : les deux corps et le couteau sont neutralisés (`TestEtat`), joueur caché, `Ronde.Vitesse 3`, `Mission.Duree 5`. Résultat `SUCCES`, 8,9 % = 4/45. Le widget affiche « MISSION RÉUSSIE » / « **Réussite : la police n'a pas trouvé assez de preuves (8,9 % ≤ seuil 25,0 %).** » ; le signe « ≤ » s'affiche bien sur la capture.
- [x] **`WBP_Resultat` ne surcharge rien** : son `FormatDetails` lu en PIE est bien celui du C++ (`{Raison}\n{Verdict}\nScore des preuves vues par la police…`).
- [x] **Q18 — réticule** :
  - **Pendant le Nettoyage et la Ronde** : `WidgetReticule` est dans le viewport, `HitTestInvisible`. Sur la capture avec interface, zoom au centre du viewport : **carré clair à contour sombre**, au-dessus du texte « La police inspecte… ».
  - **À l'écran de résultat**, dans les 3 cas : `Collapsed`, absent de la capture.
  - **Retour au menu** (`GererClicRetourMenu`) → `L_MenuPrincipal` : seul `WBP_MenuPrincipal` est à l'écran, **pas de réticule**.
  - **Niveau sans mission** (`L_Maison01`, aucun `Mission demarree` dans le log) : réticule présent et visible, HUD de mission caché.
  - Pour « la cible du prompt est sous le réticule » : le réticule est au centre du viewport et la visée trace depuis le centre de la caméra (contrôlé dans les sessions précédentes : trace caméra = focus). Le contrôle à l'œil reste au développeur.
- **Note de méthode** : le log indique « max tick rate 3 » quand l'éditeur n'a pas le focus. Cela explique la cadence de 3 images/s relevée dans les rapports précédents.

### Procédure de validation pour le développeur (à l'œil, en plus des étapes précédentes)
1. **Play** dans `Lvl_FirstPerson`. Vérifie :
   - le petit carré blanc à contour sombre au centre ;
   - en visant la tache, le couteau ou un outil, le prompt correspond à l'objet sous le carré ;
   - le carré est encore là pendant la ronde.
2. Cache-toi derrière le mur, puis `Nettoyeur.Mission.FinChrono` et attends la fin. À l'écran de résultat, lis le verdict « Échec : la police a trouvé trop de preuves… Toi, elle ne t'a pas vu. » et vérifie que le carré a disparu. Clique **Retour au menu** : il doit être cliquable, et le menu n'a pas de carré.
3. Rejoue en restant au centre : « Échec : la police t'a vu. »
4. Facultatif, la réussite : neutralise les deux corps et le couteau (`Nettoyeur.TestEtat Corps_Decapite Neutralisee`, puis la même chose pour `Corps_Cloue` et `Couteau_Test`), cache-toi, puis FinChrono → « MISSION RÉUSSIE », 8,9 %.

---

## QA T010 (re-vérification n° 2, R5) — Ronde de police — 2026-12-11
**Verdict final :** ✅ **Validé QA — en attente du développeur.** R5 est corrigée : le policier traverse les objets déplaçables sans les déplacer. Aucune réserve ouverte. Branche `tache/T010-ronde-police`, HEAD `fbe4bb7`.

**Méthode.** 4 sessions de PIE, avec les mêmes moyens qu'avant : commandes `Nettoyeur.*` et `BugItGo`, `set_actor_location` sur des objets du PIE, une trace de capsule faite en Python (lecture seule) et des lectures. Je n'ai branché aucun delegate et n'ai fait aucun `set_editor_property`. État final : aucun paquet modifié (`get_dirty_*` = []). Le log (02:41 → 02:46) ne contient aucun Warning ni Error du jeu.

### Compilation
Le log contient « Live coding succeeded » à 02:41:36. Seul `Policier.cpp` change dans `2102d85..HEAD -- Source` :
- la capsule passe en `QueryOnly`, dans le constructeur **et** au `BeginPlay` (ce qui couvre les instances déjà posées et un éventuel réglage du Blueprint) ;
- les réponses par canal (profil Pawn) ne changent pas.

Le code est correct. `SetActorEnableCollision` (cacher et montrer) ne touche pas ce réglage du composant. En PIE, la capsule du policier vaut `QUERY_ONLY` pendant la ronde.

### Tests
- [x] **Q11 (fiche à jour)** — avant la ronde, j'ai posé sur le chemin :
  - la caisse en (100 ; −290) ;
  - la housse en (−218 ; −17) ;
  - `Corps_Decapite` en (−60 ; 30) ;
  - `Corps_Cloue` en (−255 ; 140), sur le segment 4 → 5.

  J'ai relevé positions et rotations avant FinChrono et après la ronde :

  | Objet | Écart de position | Écart de rotation |
  |---|---|---|
  | caisse | **0,00 cm** | 0° (non basculée) |
  | housse | **0,01 cm** | ≤ 0,01° |
  | corps décapité | 0,00 cm | 0° |
  | corps cloué | 0,00 cm | 0° |

  - Aucun `passage bloque` ni `renonce` ; arrêts aux points 1, 3, 4, 5, 6 ; `RondeTerminee`. Le corps cloué est enjambé.
  - Preuves vues : les 5 de Q4, plus `BP_TacheSang0`. Cette tache sort de ma méthode : 3 taches créées par mes téléportations des corps **avant** FinChrono (`Saignement … (1 / 20)` à 02:42:10 et 02:42:17). Résultat : 62,7 % = (30 + 2) / 51.
- [x] **Q4 sans objet déplacé** : 5 preuves vues (`Corps_Decapite`, `BP_TacheSang_1`, `Corps_Cloue`, `Couteau_Test`, `BP_TacheSang_2`), `RondeTerminee`, **66,7 %**, Restantes 3.
- [x] **Q6** : joueur à son point d'apparition, **sans BugItGo**, donc avec ses collisions → `voit le joueur`, puis `joueur vu depuis 0.67 s, arrestation` → `Arrete`. Les rayons vers le joueur fonctionnent toujours.
- [~] **Contre-test « le joueur bloque le policier »** — pas joué en marche réelle : placé devant le policier, le joueur est vu et arrêté avant d'être atteint. Vérifié autrement, pendant une ronde :
  - j'ai fait un balayage de capsule de même taille (35 × 90) avec le **profil Pawn** (les réponses du policier), vers le joueur caché ;
  - il est **bloqué** par `CollisionCylinder` du joueur, qui ne simule pas la physique ;
  - donc `BalayerSansObjetsDeplacables` renvoie « bloqué ».

  Le geste réel reste au développeur (étape 2).
- **À savoir (méthode, pas un défaut)** : `BugItGo` met le joueur en mode **Ghost** (moteur, `UCheatManager::BugItWorker` : collisions coupées, pas de gravité, « Ghost mode is ON »). Cela ne change rien au regard : les rayons visent des points et le profil Pawn ignore déjà Visibility, donc les résultats Q4 à Q7 restent valables. En revanche, un joueur placé par `BugItGo` ne bloque pas le policier. La commande `Walk` rend les collisions.

### Procédure de validation pour le développeur
Étapes 1 à 6 et 8 de l'entrée « QA T010 » plus bas, puis :
1. **Q11** : pose la caisse (F) et la housse sur le passage du policier, côté −Y de la plate-forme. Cache-toi derrière le mur **en marchant** et fais `Nettoyeur.Mission.FinChrono`. Attendu : il passe au travers sans s'arrêter, et les objets n'ont pas bougé après la ronde.
2. **Contre-test** : `Nettoyeur.Ronde.Vitesse 1`, FinChrono, puis colle-toi au policier quand il est arrêté à un point. Il doit buter sur toi (`passage bloque`) quand il repart, s'il ne t'a pas vu d'abord. Si tu utilises `BugItGo` pour te placer, tape ensuite `Walk`.

---

## QA T010 (re-vérification D033, R2, R4) — Ronde de police — 2026-12-11
**Verdict final :** ✅ **Validé QA — en attente du développeur**, avec **une réserve (R5)** à trancher par le développeur et l'orchestrateur : le policier **pousse** les objets déplaçables au lieu de les traverser. Les critères de la fiche, Q11 révisé (aucun blocage) et Q16 sont conformes. Branche `tache/T010-ronde-police`, HEAD `6b4206c`, éditeur rouvert.

**Méthode.** 6 sessions de PIE (`editor_request_begin_play` / `editor_request_end_play`), avec les mêmes moyens qu'avant : commandes `Nettoyeur.*` et `BugItGo`, `set_actor_location` sur des objets du PIE, `destroy_actor` sur le policier **dans le monde du PIE**, et des lectures. Je n'ai branché aucun delegate et n'ai fait aucun `set_editor_property`. État final : `get_dirty_map_packages` = [] et `get_dirty_content_packages` = []. Le log (02:31 → 02:38) ne contient **aucun Warning ni Error du jeu**.

### Compilation
- Annoncée par Build.bat : Succeeded, 0 warning.
- `UnrealEditor-Nettoyeur.dll` date de 03:32:04, après `6b4206c`. Seul `Policier.cpp` change dans `6e33c0b..6b4206c -- Source`.

### Relecture du correctif (`Policier.cpp`)
- **D033** : `BalayerSansObjetsDeplacables` refait le balayage en ignorant chaque composant touché qui simule la physique. Elle s'arrête au premier mur, élément de décor ou au joueur, avec 16 essais au plus. Elle est utilisée pour la marche, la descente au sol et `PoserAuSol`. Le code est lisible et le cas sans composant est géré.
- **R2** : `EndPlay` mémorise « en route » **avant** `ArreterRonde`, puis appelle `SignalerFinChemin` seulement pour la raison `Destroyed`. Rien ne se passe à la fin du PIE ni au changement de niveau.
- **R4** : `ArreterRonde` remet `HeureDebutJoueurVu` à −1.
- **R3** : pas de changement, c'est voulu (D033).

### Tests
- [x] **Q11 révisé**, avec caisse en (100 ; −290), housse en (−215 ; −15) et `Corps_Decapite` en (−60 ; 30), tous sur le chemin et posés avant FinChrono :
  - **aucun** `passage bloque` ni `renonce` ;
  - arrêts aux points 1, 3, 4, 5, 6 ; ronde de 34,4 s ; **5 preuves vues** (les mêmes que Q4) ; `RondeTerminee`.
  - Le score est de 63,8 % = 30/47 et non 66,7 % : en téléportant le corps, j'ai créé une tache de sang (`Saignement … (1 / 20)` **avant** FinChrono, donc `Traces du joueur = 1`, total 47). C'est un artefact de ma méthode, pas du correctif. Je l'ai joué deux fois, avec le même résultat.
- [x] **Q4 sans objet déplacé** : `RondeTerminee`, **66,7 %**, **Vues = 5**, Restantes 3, aucun blocage.
- [x] **Q6** : `joueur vu depuis 0.67 s, arrestation` → `Arrete`. Ensuite `Ronde.Etat` donne **`Etat = Fini … Joueur vu = non`** (R4 corrigé).
- [x] **Q16** : `Policier_1` détruit à l'arrêt du point 1 → `detruit pendant la ronde : il ne compte plus`, puis `Tous les policiers ont fini leur chemin.`, et résultat `RondeTerminee` dans la même image. Le score est de 66,7 %, car les 5 preuves avaient déjà été vues.
- **Corps cloué sur le chemin**, en (100 ; −280) : **pas** d'obstacle. Le policier l'enjambe : il fait 21,5 cm de haut et le pas est de 20 cm, avec le bas arrondi de la capsule. Pas de blocage, et le corps n'a pas bougé. La doc (`gameplay-cpp` §correctif et fiche) dit « il reste un obstacle » : c'est vrai pour un objet fixe plus haut, mais pas pour ce corps couché. Sans conséquence.
- **Contre-test « joueur debout sur le chemin »** : pas joué. Un joueur placé devant le policier est vu, puis arrêté avant d'être atteint. Dans le code, la capsule du joueur ne simule pas la physique, donc `return true` : elle bloque. → **Développeur**, étape 2 ci-dessous.

### R5 — le policier pousse les objets (réserve, à trancher)
Positions relevées pendant la ronde :
- **caisse** : poussée de 30 cm dans le sens de la marche, et basculée ;
- **housse** : de (−216 ; −17) à (−303 ; 181) au point 4, soit **≈ 2,2 m** le long du segment 3 → 4, puis finie en (−289 ; 67) ;
- **corps décapité** : de (−60 ; 30) à **(92 ; 39)**, c'est-à-dire **traîné ≈ 1,5 m jusqu'au point final** (100 ; 30), sous le policier.

Cause : la capsule (profil *Pawn*) bloque toujours le canal *PhysicsBody*. `SetActorLocation` la place dans l'objet, puis le moteur physique repousse cet objet à chaque image. Le journal dit « peut être légèrement repoussé » : en réalité, c'est un **déplacement de plusieurs mètres**.

Conséquence : la police **déplace des preuves** pendant l'inspection. Un corps caché peut être poussé à découvert, ou une housse emmenée ailleurs. Le score n'a pas changé dans mes essais.

Piste pour `gameplay-cpp`, si le développeur veut une vraie traversée : la capsule du policier passe en *Overlap* (ou *Ignore*) sur le canal *PhysicsBody*. La boucle de balayage reste utile pour les objets simulés d'un autre canal. Sinon, accepter et corriger « légèrement » dans le journal et dans D033.

### Procédure de validation pour le développeur (en plus des étapes 1 à 6 et 8 de l'entrée précédente)
1. **R5** : Play, pose la caisse (F) puis la housse sur le passage du policier, côté −Y de la plate-forme. Cache-toi derrière le mur et fais `Nettoyeur.Mission.FinChrono`. Regarde les objets après la ronde : s'ils ont été poussés de plus d'1 m, décide avec l'orchestrateur si c'est acceptable.
2. **Contre-test** : Play, puis `Nettoyeur.Ronde.Vitesse 1` et FinChrono. Place-toi devant le policier dans un passage étroit, ou colle-toi à lui par derrière quand il repart d'un arrêt. Attendu : `passage bloque` dans le log, puis il réessaie chaque seconde (ou il t'arrête s'il te voit).
3. Quitte le PIE sans enregistrer et vérifie que `git status` est inchangé.

---

## QA T010 — Ronde de police — 2026-12-11
**Verdict :** ✅ **Validé QA**, avec **une remarque de gameplay (R1) à trancher par l'orchestrateur** avant le merge. Le contrôle visuel du policier (aspect, balayage à l'œil) et les essais au clavier et à la souris restent au développeur. Branche `tache/T010-ronde-police`, HEAD `9ec5b4c`, éditeur ouvert, MCP Unreal joignable.

**Méthode.** 10 sessions de PIE (`editor_request_begin_play()` / `editor_request_end_play()`). Pendant le PIE, je n'ai utilisé que :
- les commandes console `Nettoyeur.*` et `BugItGo` ;
- la téléportation de la caisse de test (`set_actor_location`) et la visée (`set_control_rotation`) ;
- des appels directs aux fonctions de jeu : `InteractionComponent.Grab / ReleaseGrab / Pull / RelacherPull`, `InventaireComponent.Ramasser`, `ComposantNettoyage.TenterNettoyage` ;
- pour Q10 seulement : `destroy_actor()` sur `Policier_1` **dans le monde du PIE** (`UEDPIE_0_…`). Rien n'est touché dans le niveau de l'éditeur ni sur disque ;
- des lectures : log, `hidden`, collision, rotation de `PivotRegard`, texte de `WBP_HudMission.TexteChrono`, widgets à l'écran.

Je n'ai branché aucun delegate Python et n'ai fait aucun `set_editor_property`. État final : `get_dirty_map_packages` = [] et `get_dirty_content_packages` = [] ; `git status` ne montre que ce rapport et la fiche.

**Limite de méthode.** Quand la fenêtre du PIE n'a pas le focus, l'éditeur tourne à environ **3 images/s** (compteur d'images du log : 659 → 760 en 34 s). Le Tick a donc des pas de 0,33 s, et la minuterie du regard rattrape ses appels. Les résultats sont restés identiques à ceux de `editeur-contenu`, et la ronde dure 33,7 s comme chez lui. En revanche, la tolérance « traversée rapide » n'a été jouée qu'à cette cadence : voir la procédure du développeur, étape 4.

### Compilation
- Je n'ai pas recompilé, puisque l'éditeur est ouvert.
- Journal UBT (`%LOCALAPPDATA%/UnrealBuildTool/Log.txt`, 03:06:45) : `Result: Succeeded`, **0 ligne warning ou error**.
- `UnrealEditor-Nettoyeur.dll` date de 03:06:44, après les sources de `327e3e1`. `Source/` n'a pas changé depuis.
- Les classes `Policier` et `CheminRonde` se chargent ; `BP_Policier` tourne sans message.

### Critères d'acceptation
- [x] **Compilation** — voir ci-dessus.
- [x] **Apparition, chemin, arrêts, HUD** :
  - **Q1** : avant la ronde, `Ronde.Etat` donne `phase = Nettoyage | 1 policier(s)` et `Policier_1 | Etat = Cache | Point 1/7 | Position = (1000 ; 0 ; 92)`. Le policier a `hidden` = vrai et sa collision coupée.
  - **Q2** : `FinChrono` → `debut de la ronde (7 point(s), chemin Chemin_Ronde1)`, puis `Ronde de police : 1 policier(s) en route.` Le HUD `WBP_HudMission` est **HitTestInvisible** et `TexteChrono` = « **La police inspecte…** ».
  - Arrêts aux points **1, 3, 4, 5, 6** (log `arret au point N (3.0 s)`), puis fin du chemin, **33,7 s** après le départ (02:17:21,6 → 02:17:55,2).
  - Balayage mesuré au point 3 : lacet de `PivotRegard` à −20,9° puis −27,0°, tangage −15°.
- [x] **Preuves vues ou masquées** — **Q4** (joueur dans la cachette, vitesse 1, debug) :
  - preuves vues : `Corps_Decapite`, `BP_TacheSang_1`, `Corps_Cloue`, `Couteau_Test`, `BP_TacheSang_2` ;
  - **jamais vues** : `Bras_Corps` (masqué par le mur), `BP_PreuveNettoyable` (UV seulement), `Tete_Corps` (sous la plate-forme).
  - Même liste dans les 4 rondes complètes.
  - **Q5, la housse pleine est vue** : taches neutralisées (`TestEtat … Neutralisee`), `Tete_Corps` rangée, housse fermée → `voit la preuve Tete_Corps (Partie de corps) : gravite 4.00, intensite 1.00, dans Housse`. Résultat : `Vues = 4 | Restantes = 2 | Traitees = 2 | 66.7 %`. Calcul : (10 + 10 + 6 + 4) / 45 = **66,7 %**.
- [x] **Arrestation et cachette** :
  - **Q6** : joueur à découvert en (0 ; 0 ; 302), à 30 ou 50 images/s selon la session → `voit le joueur`, puis `joueur vu depuis 0.67 s` (et 0,58 s dans une autre session) `, arrestation`. Résultat **ECHEC, `Arrete`**, dans la même image. Ensuite `Ronde.Etat` donne `Etat = Fini` et le policier s'immobilise. `WBP_Resultat` est à l'écran.
  - **Cachette** : dans les 5 rondes où le joueur est en (−150 ; 440 ; 300), le joueur n'est **jamais** vu.
  - **Q7, traversée rapide** : vu pendant 0,33 s (`voit le joueur` puis `le joueur est sorti de sa vue`), **pas d'arrestation**. La ronde va au bout (`RondeTerminee`, 66,7 %).
- [x] **Fin du chemin** : `Tous les policiers ont fini leur chemin.` → `ECHEC | Raison = RondeTerminee | Score final = 66.7 % | Vues = 5 | Restantes = 3 | Emportees = 0 | Evacuees = 0`.
  - Calcul : 10 + 2 + 10 + 6 + 2 = 30 ; 100 × 30 / 45 = **66,7 %**.
  - Restantes : le bras, la tête et l'empreinte.
- [x] **S'échapper, niveau sans policier** :
  - **Q8, s'échapper pendant la ronde** : `Nettoyeur.Mission.Echapper` au point 3, avec vitesse ×3 (arrêts de 1,0 s) → `le reste de la ronde est simule`, `Ronde simulee : 2 preuve(s) vue(s)` (le bras et la tête). Résultat `Echappe | 84.4 % | Vues = 7 | Restantes = 1`, soit 38/45. Le policier passe à `Fini`, figé en (−257 ; 157).
  - **Q9, s'échapper avant la ronde** : `Ronde simulee : 7`, `Echappe`, **84,4 %**. Le policier reste `Cache`, invisible.
  - **Q10, aucun policier** (détruit dans le PIE) : `0 policier(s) dans le niveau (ronde simulee, T007)`, puis FinChrono → `Ronde simulee : 7` → `RondeTerminee | 84.4 % | Vues = 7 | Restantes = 1`, immédiat. C'est le comportement de T007.
- [x] **Debug** :
  - capture : cône jaune, rayons verts (libres) et rouges (bloqués), chemin cyan, sphère orange à un arrêt ;
  - **Q14**, `Ronde.Debug 0` → `debug de la vision cache` ; la capture suivante ne montre plus aucun tracé ;
  - `Ronde.Vitesse 3` : arrêts de 1,0 s et marche accélérée.
- [x] **Non-régression** — voir plus bas.
- [x] **Doc** — conforme. Le Fil pédagogique sera rempli à la validation, comme le prévoit le modèle.

### Non-régression
- **Nettoyage** : éponge ramassée ; visée sur `BP_TacheSang_1` (le focus change à l'image suivante) ; 4 × `TenterNettoyage` → intensité 0,75, puis 0 et `Neutralisee`. L'éponge se souille de 0,25 à 1,00 et devient une preuve « outil souillé ».
- **Grab** : `BP_ObjetGrab_SansLancer` → tenu, puis relâché.
- **Pull** : `BP_ObjetPull_Test` → tenu, puis relâché.
- **Lancer** : pas rejoué. Le code d'`InteractionComponent` n'a pas changé. → **Développeur**.
- **Zone Dehors** : `TestEvacuer Couteau_Test` en Nettoyage → `Preuve evacuee dehors : Couteau_Test`, puis `Evacuees = 1` dans le bilan.
- **Housse** : ouvrir, ranger, fermer → facteur 0,60. Elle est **refusée** en Ronde (`TestEvacuer Housse -> non evacue`, `Evacuees = 0`), ce qui couvre Q13.
- **Mission T007** : FinChrono, Echapper avant et pendant la ronde, Arrete ; l'écran de résultat s'affiche.
- **Log** (02:16 → 02:24) : **aucun Warning ni Error du jeu**. Les seuls messages sont `LogConsoleManager` (« Many failed FindConsoleObject() for 'BugItGo' », moteur, causé par mes appels) et mes propres erreurs Python de recherche de propriété.

### Cas limites testés
- **Q12, preuve nettoyée pendant la ronde** :
  - `BP_TacheSang_2` neutralisée juste après FinChrono → **jamais vue** ;
  - `BP_TacheSang_1` neutralisée **après** `voit la preuve` → elle reste dans `Ronde.Etat` (`gravite 2.00 x intensite 1.00`) et compte dans le score. Calcul : (10 + 2 + 10 + 6) / 45 = **62,2 %**, conforme au log.
- **Q13, housse pleine évacuée pendant la ronde** : refusée (ci-dessus).
- **Q11, policier bloqué** : caisse `BP_ObjetGrab_Test1` (40 cm) posée en (100 ; −280), sur le segment 2 → 3 :
  - `passage bloque vers le point 3, il attend`, puis `bloque depuis 8.0 s, il renonce au point 3` ;
  - **la ronde se termine** (`RondeTerminee`). → voir **R1**.
- **Pause, double fin** :
  - lu dans le code : le Tick et la minuterie s'arrêtent en pause ;
  - `Terminer` est protégé (phases Aucune et Resultat) et `SignalerFinChemin` ne fait rien hors Ronde ;
  - `ArreterRonde` vide la minuterie, même quand il est appelé depuis `Regarder`.
- **Policier sans chemin** : lu dans le code. Il donne un Warning et le policier reste caché ; s'il n'y en a pas d'autre, la ronde est simulée.

### Relecture code (piste code)
Le code est clair, bien commenté et respecte D031 et D032.
- Le Tick est éteint hors ronde ; le regard passe par une minuterie ; DrawDebug n'est utilisé que si `bAfficherDebugVision` est vrai.
- Les pointeurs sont vérifiés (`Chemin`, `PivotRegard`, `Capsule`, `GetWorld()`) et `PoliciersEnRonde` contient des pointeurs faibles.
- **Source unique** : `PeutEtreVueParPolice` et `EstPorteParJoueur`, sans doublon. La branche sans policier exécute exactement `SimulerRonde()` puis `TerminerRonde()`, comme en T007.
- La tolérance utilise le **temps de jeu** (`GetTimeSeconds`).
- Les commandes console sont sous `!UE_BUILD_SHIPPING`.
- Le HUD réutilise `TexteChrono`, sans nouveau widget.

**R1 — gameplay, à trancher par l'orchestrateur (non bloquant pour les critères).** Sans glissement le long des obstacles, renoncer à un point ne suffit pas quand l'obstacle reste entre le policier et **tous** les points suivants.
- Avec la caisse de Q11, il renonce aux points 3, puis 4, 5 et 6, sans bouger (4 × 8 s = 32 s), puis termine.
- Il ne voit alors plus rien du reste du chemin. Un joueur peut donc « neutraliser » la ronde avec une caisse de 40 cm posée devant lui.
- Pistes : accepter pour le MVP et le noter dans le GDD, faire glisser le balayage le long de l'obstacle, ou ignorer pour la marche les objets que le joueur peut porter (`PhysicsBody`).

**Remarques mineures (non bloquantes)** :
- **R2** (`gameplay-cpp`) : un policier détruit **pendant** la ronde ne prévient pas la mission (`EndPlay` n'appelle pas `SignalerFinChemin`). Si c'est le dernier, la ronde ne finit jamais. Ce cas n'est pas atteignable au MVP, puisque rien ne détruit un policier.
- **R3** (`gameplay-cpp`, lu dans le code, non joué) : les rayons vers le joueur n'ignorent que le policier. Un objet tenu en Grab ou en Pull (non attaché) placé entre les deux arrête les deux rayons : le joueur peut se cacher derrière la caisse qu'il porte.
- **R4** : `Ronde.Etat` affiche encore `Joueur vu = oui` après l'arrestation. C'est cosmétique.

### Relecture documentation
- [x] Journal `gameplay-cpp`, entrée T010 :
  - toutes les sections de CONVENTION sont présentes ;
  - les choix sont justifiés (liste de points, policiers cachés, Tick, sweep, regard) ;
  - notions nouvelles : `RInterpConstantTo`, produit scalaire, `MakeEditWidget`, composant éditeur seulement, `APawn` ; section « Pièges / gestes clés ».
- [x] Journal `editeur-contenu`, entrée T010 :
  - gestes clic par clic et correspondance MCP → geste manuel (§8) ;
  - écarts de positions justifiés et reportés dans la fiche ;
  - notions `BugItGo` et « simulation de ronde ».
- [x] `doc/notions.md` : 7 entrées ajoutées. **Toutes les ancres** citées par les nouvelles lignes (journaux, notions, fiche) existent ; vérifié par script.
- [x] Fiche : procédure Q1 à Q15 avec valeurs attendues. Les valeurs obtenues correspondent toutes.
- Petite inexactitude : la ligne de statut disait « non commité » alors que le contenu est dans `9ec5b4c`. Je l'ai remplacée par le statut QA.

### Procédure de validation pour le développeur
1. Ouvre `Lvl_FirstPerson` et lance **Play**. Garde la fenêtre du jeu au premier plan. Ouvre la console (touche `²` ou `` ` ``) et tape `Nettoyeur.Ronde.Debug 1`.
2. **Aspect du policier** : tape `BugItGo 300 -250 302 0 170 0`, puis `Nettoyeur.Mission.FinChrono`. Regarde le policier monter la rampe et vérifie :
   - corps et tête **bleus**, casquette bleu nuit dont la visière pointe dans le sens du regard ;
   - au point d'arrêt, la tête tourne à gauche puis à droite ;
   - le HUD affiche « La police inspecte… ».

   Tu seras arrêté (écran de résultat, raison Arrêté) : c'est attendu.
3. **Cachette à la souris** : relance Play. Marche jusque derrière le mur blanc (côté +Y de la plate-forme, entre le mur et le bord), puis tape `Nettoyeur.Mission.FinChrono`. Reste derrière le mur jusqu'à la fin. Attendu : jamais arrêté, résultat **RondeTerminee, 66,7 %, Vues 5**.
4. **Traversée rapide** : relance Play, cache-toi, FinChrono. Quand le policier est arrêté au point 3 (côté −Y), **cours** une demi-seconde dans son cône, puis reviens derrière le mur. Attendu : log `voit le joueur` puis `sorti de sa vue`, pas d'arrestation. Si tu restes plus d'une seconde dans le cône : arrestation.
5. **S'échapper au bouton** : relance Play, FinChrono, puis va appuyer sur **E** sur le bouton S'échapper pendant la ronde. Attendu : raison **Échappé**, 84,4 % si tu n'as rien touché.
6. **Non-régression au clavier** :
   - essuyer une tache 4 fois (elle disparaît) ;
   - ramasser un outil et changer d'outil (1, 2, 3) ;
   - F (Grab), puis lancer ;
   - R (Pull) sur le cube ;
   - ouvrir et fermer la housse (E).
7. **R1** : relance Play et pose (F) la petite caisse sur le passage du policier, côté −Y de la plate-forme, devant le socle du bouton. Fais FinChrono et constate qu'il reste bloqué au même endroit jusqu'à la fin (environ 30 s). Décide avec l'orchestrateur si ce comportement est acceptable au MVP.
8. Quitte le PIE **sans enregistrer** : aucun fichier ne doit être modifié (`git status`).

---

## QA T009 (re-vérification R1) — Corps et housse mortuaire — 2026-12-10
**Verdict :** ✅ **Validé QA — verdict final.** R1 est corrigée et la doc est à jour. Il reste au développeur le contrôle G1 et les essais au clavier (procédure de l'entrée ci-dessous, étapes 1 à 8 ; l'étape 7 devient : fermer la housse sur place dans la zone → elle disparaît).

### Compilation
- `58770b9` ne modifie que `Source/Nettoyeur/Corps/Housse.cpp` (`git diff 108529b..58770b9 -- Source`). Ni `.h` ni `UPROPERTY` ne changent, donc Live Coding suffit.
- Le log indique `Live coding succeeded` à 20:14:33 (heure du log). Aucun Warning ni Error du jeu depuis ; le seul avertissement est un raccourci Slate de l'éditeur.

### Relecture du correctif
- À la fin de `AHousse::Fermer()` : `GetOverlappingActors(Zones, AZoneDehors::StaticClass())`, puis `EvacuerSiPossible(this)` sur chaque zone, avec `break` dès que la housse est évacuée.
- Les règles de la zone sont réutilisées sans être dupliquées : phase, porté par le joueur, collision, vide ou ouverte. Le cast est vérifié. Pas de Tick.
- `Nettoyeur.Housse fermer` passe aussi par `Fermer()` : il déclenche donc le même réexamen.

### Q5c (PIE, mêmes consignes que la première fois)
- [x] **(a) pleine, fermée dans la zone.**
  - Housse ouverte avec 3 objets, téléportée dans la zone → « Ferme la housse d'abord », elle reste.
  - `Utiliser` (E) → dans le même appel : `fermee (3 objet(s))`, 3 × `Preuve evacuee dehors (dans la housse)`, `Housse evacuee dehors : Housse, 3 preuve(s)`. Housse cachée, sans collision.
  - Score **60,0 %**, total 45.
- [x] **(b) vide.** Ouverte dans la zone → refus « ouverte ». Fermée → message « **La housse est vide** », log `Evacuation refusee : la housse Housse est vide.` La housse reste visible.
- [x] **(c) tenue.**
  - Vrai Pull (le joueur recule et la housse le suit dans la zone), la housse reste ouverte et tenue. Fermée pendant qu'elle est tenue → log `Evacuation : Housse est porte par le joueur, il n'est pas evacue.`, elle reste visible.
  - `RelacherPull` → les 3 preuves et la housse sont évacuées, et la housse est cachée. Score 60,0 %.
- [x] **(d) hors zone.** Fermée sur la plate-forme → uniquement `Housse Housse fermee (0 objet(s) dedans).`

### Non-régression
- `Couteau_Test` posé dans la zone (non tenu) → `Preuve evacuee dehors : Couteau_Test (Couteau), gravite 6.00`, couteau caché.
- Fin de PIE : aucun paquet modifié (dirty). Pour le reste, pas de changement par rapport à l'entrée précédente (aucun autre fichier source modifié).

### Relecture documentation
- [x] Journal `gameplay-cpp` :
  - §5 : compilation par Build.bat sur `7112d68`, Succeeded, 0 warning ; correctif à compiler par Live Coding ;
  - §7 : « compilé » ;
  - nouvelle §2.10 : problème, code, pourquoi, alternative écartée, renvoi vers la notion de chevauchement.
- [x] Fiche : test Q5c ajouté.

### Remarque restante (hors critères, non bloquante)
Ce cas est déduit du code et je ne l'ai pas rejoué :
1. une housse **ouverte et pleine** est posée dans la zone, puis refusée ;
2. le joueur la **reprend** (R) sans la sortir ;
3. il la ferme **pendant qu'il la tient** (refus « porté ») ;
4. il la relâche sur place.

Résultat : rien ne se passe, parce que la housse n'est pas « entrée en étant tenue ». Il suffit de la rouvrir puis de la refermer sans la tenir, ou de la sortir puis de la remettre. C'est un cas rare et la limite vient du mécanisme de dépôt de T008 : à noter, pas à corriger maintenant.

---

## QA T009 — Corps et housse mortuaire — 2026-12-10
**Verdict :** ✅ **Validé QA**, avec **une remarque de gameplay (R1) à trancher avant le merge** et une correction de doc mineure pour `gameplay-cpp`. Le contrôle visuel G1 et les essais au clavier sont laissés au développeur. Branche `tache/T009-corps-housse`, HEAD `09b502d`, éditeur ouvert, MCP Unreal joignable.

**Méthode.** 8 sessions de PIE (`editor_request_begin_play()` / `editor_request_end_play()`). Pendant le PIE, je n'ai utilisé que :
- les commandes console `Nettoyeur.*` ;
- la téléportation du pion et de quelques objets (`set_actor_location`) et la visée (`set_control_rotation`) ;
- des appels directs aux fonctions de jeu :
  - `InteractionComponent` : `Pull`, `RelacherPull`, `Grab`, `ReleaseGrab`, `EntrerModeLancer`, `AjusterPuissanceLancer`, `SignalerChangementCible` ;
  - `ACorps::Decrocher`, `AHousse::Utiliser` ;
  - `UInventaireComponent` : `Ramasser`, `SelectionnerEmplacement` ;
  - `UComposantNettoyage::TenterNettoyage` ;
- des lectures : positions, `hidden`, collision, physique, chevauchements, textes de `WBP_Interaction` et de `WBP_Ceinture`.

Aucun delegate Python, aucun `set_editor_property`. État final : `get_dirty_content_packages` = [] et `get_dirty_map_packages` = [] ; `git status` ne montre que ce rapport et la fiche.

**Limite de méthode (nouveau par rapport à T008).** L'injection d'entrées (`inject_input_vector_for_action`) n'a **aucun effet** dans cette session de l'éditeur (déplacement, F, E, 1 : rien). C'est probablement parce que la fenêtre du PIE n'a pas le focus. J'ai donc appelé directement les fonctions que les touches déclenchent. Conséquence : le **routage de E** dans `APersonnageNettoyeur::EntreeUtiliser` (Décrocher, puis Utiliser) et l'appui réel sur **R** ne sont pas prouvés au clavier. `Pull()` est bien la fonction appelée par R, et le refus passe par le vrai délégué. Les essais au clavier sont donc laissés au développeur (procédure, étapes 2 à 5).

### Compilation
- C++ : `Build.bat` à 19:54 (commit `7112d68`). Le journal UBT (`%LOCALAPPDATA%/UnrealBuildTool/Log.txt`) indique 4 unités compilées, `Result: Succeeded`, **aucune ligne warning / error**. Le dossier `Source/` n'a pas changé depuis (`git diff 7112d68..HEAD -- Source` est vide). Je n'ai pas recompilé (éditeur ouvert).
- Blueprints : tous se chargent et tournent en PIE sans message.

### Critères d'acceptation
- [x] **Compilation** — voir ci-dessus.
- [x] **4 états** — Relus en PIE :
  - `Corps_Decapite` : état `DA_EtatCorps_Decapite` ;
  - `Corps_Cloue` : 8 formes visibles, dont `ClouGauche` et `ClouDroit` ; après le décrochage, les clous sont cachés et la physique est rallumée.
  
  Je n'ai pas pu voir le rendu à l'œil : **G1 au développeur**.
- [x] **Traîner le corps hors housse** (session 1) — `Pull` sur `Corps_Decapite`, puis 11 pas de pion vers −Y. Le corps passe de y 319 à y −55, soit **374 cm**. Le log affiche `Saignement : Corps_Decapite laisse une tache de sang (1 / 20)` puis `(2 / 20)`.
  - Taches en (395 ; 184 ; 201,25) et (395,6 ; 25,2 ; 201,25) : **159 cm d'écart** (mesure toutes les 0,1 s, donc un peu plus que 150), posées au sol (plate-forme z 200 + 1 cm).
  - `ListePreuves joueur` : 2 lignes `Origine=Joueur … Emplacement=Scene Contribution=2.00/2.00`.
  - `Score` : **100 %, total 49** (calcul : 45 + 2 × 2).
  - **Nettoyables** (session 6) : éponge en main, focus sur `BP_TacheSang_1`, prompt « E : Nettoyer (Éponge) », 4 × `TenterNettoyage` → tache neutralisée, éponge souillée à 1,00. Score **95,8 %** = 100 × (45 − 2 + 3) / 48. C'est le même chemin pour une tache créée (même classe `BP_TacheSang`, créée par `CreerPreuve`).
- [x] **Partie portée ou lancée** — Deux cas observés :
  - `Bras_Corps` **porté** (Grab) sur environ 3 m : 2 taches (session 2) ;
  - `Tete_Corps` **portée**, puis **lancée** : 4 taches au total, dont une pendant le vol (session 5).

  **Plafond** : je ne l'ai pas rejoué. Il aurait fallu modifier *Max Taches Creees* sur une instance, ce qui est interdit en PIE. J'ai relu le code : au plafond, `Arreter()` est appelé et un log est écrit ; si la limite vaut 0, rien ne démarre. → **Développeur, étape 6.**
- [x] **Corps cloué** (session 2) :
  - Viser `Corps_Cloue` : prompt `R (maintenir) : Tirer / Il faut un pied-de-biche`. La barre est **visible à 0** (voir remarque R3).
  - `Pull()` : rien n'est tenu, le corps reste à (−420 ; 0 ; 211,5) et `WBP_Ceinture.TexteMessage` = « **Il est cloué au sol** ». Cela passe par le vrai délégué `OnPullRefuse`.
  - `Decrocher` sans outil : message « **Il faut un pied-de-biche** », log `il faut le pied-de-biche en main`, progression 0 %.
  - Pied-de-biche ramassé et en main : prompt « **E : Décrocher (Pied-de-biche)** », barre visible à 0. Trois appuis donnent une barre à **0,34**, puis **0,68**, puis la ligne et la barre disparaissent ; les clous sont cachés et `IsSimulatingPhysics` = vrai.
  - **R aussitôt** : le corps est tenu. Vitesse **492 cm/s** = 600 × (1 − 0,3 × 3/5), avec le pied-de-biche (3 kg) en ceinture.
  - Traîné ensuite, il saigne : 1 tache.
- [x] **Housse** :
  - **E** (`Utiliser` + `SignalerChangementCible`, comme dans `EntreeUtiliser`) : le prompt passe de « E : Ouvrir la housse » à « E : Fermer la housse », puis revient ; la bande de fermeture se cache puis réapparaît.
  - **Partie relâchée dedans** : `Bras_Corps` tenu dans la boîte verte (chevauchement vrai, rien ne se passe), puis `ReleaseGrab` → `Housse : Bras_Corps range (1 objet(s) dedans)`. Il est caché, sans collision, attaché à la housse, à l'emplacement `Contenant`, et ne saigne plus. Le score ne change pas (100 %, total 51).
  - **Partie lancée dedans** : `Tete_Corps` lancée en mode lancer, à faible puissance → rangée.
  - **Corps relâché dedans** : vrai Pull de `Corps_Decapite` jusqu'au-dessus de la housse, puis `RelacherPull` → `Corps_Decapite range`, caché, attaché.
  - **Fermée** : `TestRanger Bras_Corps` → `Housse … fermee : Bras_Corps n'est pas range`. Le cas « lancer puis E très vite » est détaillé dans les cas limites.
  - **Vitesse** : housse fermée et pleine tenue → **360 cm/s** ; relâchée → 600 ; le facteur vaut 0,60 dans `Nettoyeur.Housse`.
- [x] **Housse fermée dans la zone Dehors : vrai Pull par le chemin de la fiche** (session 5) :
  - Le trajet : plate-forme vers +X à y 150, descente de **`SM_Ramp11`** (la housse suit la pente : tangage jusqu'à −11°, z 222 → 9), rotation progressive de 15° par pas, puis −Y et −X jusqu'à la boîte.
  - **Tenue** dans la zone, chevauchement vrai : rien ne se passe. **Relâchée** :
    - `Preuve evacuee dehors (dans la housse) : Corps_Decapite (Corps), gravite 10.00`, puis `… Tete_Corps …, gravite 4.00` et `Housse evacuee dehors : Housse, 2 preuve(s)` ;
    - la housse est cachée et sans collision ; `ListePreuves HorsZone` compte 2 lignes.
  - **Score : 76,3 %** = 100 × (59 − 14) / 59. Total **59** inchangé (45 + 7 taches créées pendant les essais).
  - Avec les valeurs de la fiche (Q6, par console, session 7) : 3 objets rangés ; fin de chrono, sans évacuation → 84,4 % (voir plus bas). Le chiffre de 60,0 % avait déjà été obtenu par `editeur-contenu`.
  - **Housse ouverte** (session 6) : téléportée dans la zone → message « **Ferme la housse d'abord** », log `Evacuation refusee : la housse Housse est ouverte`. Elle reste visible.
  - **Housse vide et fermée** (Q5b) : `TestEvacuer Housse`, puis housse téléportée dans la zone → « **La housse est vide** », log `Evacuation refusee : la housse Housse est vide`. Elle reste visible ; 100 %, total 45.
- [x] **Partie restée dans la maison après la sortie** — Après l'évacuation de la housse : `TestEvacuer Bras_Corps` → `Evacuation refusee : Bras_Corps (…) ne peut pas sortir seul (bEvacuableSeul = faux) : il faut la housse`, message « Il faut le mettre dans la housse », `non evacue`.
- [x] **Fin de mission** :
  - **Housse sortie** (session 5), `FinChrono` → `ECHEC | 64.4 % | Vues = 12 | Restantes = 1 | Emportees = 0 | Evacuees = 2 | Traitees = 2 | Traces du joueur = 7`.
    - Calcul : vues = 2 taches du crime (4) + couteau (6) + corps cloué (10) + bras (4) + 7 taches créées (14) = 38 ; 38 / 59 = **64,4 %**.
    - Évacuées : corps et tête. Restante : l'empreinte (UV).
  - **Q9, housse pleine laissée dans la maison** (3 objets) : `ECHEC | 84.4 % | Vues = 7 | Evacuees = 0`. Calcul : (4 + 6 + 10 + 18) / 45 = **84,4 %**, comme dans la fiche. Les objets à l'emplacement `Contenant` sont bien vus.
  - **Q10, s'échapper en traînant la housse** (3 objets, 1 tache créée en plus) : `ECHEC | 46.8 % | Vues = 5 | Emportees = 3 | Evacuees = 0`. Calcul : (4 + 6 + 10 + 2) / 47 = **46,8 %** (44,4 % sans la tache en plus). Le contenu est bien **emporté**.
  - **Q11, fin pendant un Pull du corps** : `Duree 2` → le corps est relâché (`IsHoldingObject` faux) et **vu** : `Vues = 6`, 33 / 48 = **68,8 %**.
    - Les 33 points : tache 2 (2), les deux corps (20), tête et bras (8), éponge souillée en main (3).
    - L'éponge est vue parce que c'est une fin de chrono, pas une fuite.
- [x] **Non-régression** — voir plus bas.
- [x] **Doc** — conforme ; une correction mineure (voir plus bas).

### Non-régression
- **Nettoyage** : éponge, 4 essuyages → tache neutralisée ; souillure de 0,25 par essuyage jusqu'à 1,00 (identique à T006–T008).
- **Outils et ceinture** : ramasser, sélectionner ; poids du pied-de-biche (492 cm/s, ci-dessus) ; éponge seule pendant un Pull de la caisse de test : **589,2 cm/s** = 600 × (1 − 0,3 × 0,3/5), donc facteur 1 pour un objet tenu qui n'est pas la housse.
- **Grab, lancer, Pull** : Grab et lancer de la tête ; Pull de `BP_ObjetPull_Test` puis relâché ; Pull du corps et de la housse.
- **Zone Dehors T008** : `Couteau_Test` téléporté dans la boîte (non tenu) → `Preuve evacuee dehors : Couteau_Test (Couteau), gravite 6.00`, caché. Les 7 taches créées pendant mes essais n'ont jamais été « évacuées », même la housse passée dans la zone. Le filtre « transportables » fonctionne.
- **Mission** : `Echapper`, `FinChrono`, `Duree` ; l'écran de résultat s'affiche (curseur affiché, capture souris coupée).
- **Log** (20:53 → 21:10, heure locale) : **aucun Warning ni Error** de `LogCorps`, `LogPreuves`, `LogMission`, `LogOutils`, `LogBlueprint`. Les seuls messages sont du moteur au démarrage (`LogStreaming`, `LogAutomationTest`, avant mes sessions) et mes propres essais Python.

### Cas limites testés
- **Lancer une partie dans la housse puis E très vite** : `ReleaseGrab` puis `Utiliser` dans le même appel → `Housse … fermee : Bras_Corps n'est pas range`. La partie reste posée sur la housse, et l'état est cohérent (housse fermée, 1 objet). **Rouvrir** → `ExaminerObjetsPresents` → `Bras_Corps range (2 objet(s) dedans)`.
- **Corps dans la housse fermée** : refus par `TestRanger` (même fonction `RangerSiPossible` que le dépôt).
- **Décrocher puis R aussitôt** : traîné (ci-dessus).
- **Double rangement** : `Contains` et `EstCandidat` (« déjà attaché au propriétaire ») ; l'objet rangé n'a plus de collision. Aucun double log observé.
- **Housse traînée sur des objets** : la housse est restée à plat ; son contenu suit (attaché).
- **Physique en cas d'abus** : en me téléportant sans balayage sur un corps tenu, le corps a été éjecté loin. Il a laissé des taches tout le long de sa trajectoire : c'est le comportement prévu (« lancé »). C'est un **artefact de ma méthode**, pas un défaut. De même, une rotation instantanée de 110° pendant un Pull a poussé le joueur hors de la plate-forme : à vérifier à la souris (étape 7), mais très probablement dû au saut de rotation.

### Relecture code (piste code)
- **Correct** :
  - **`UComposantDepot`** : code de T008 déplacé tel quel. On a toujours : événement, puis examen différé, puis minuterie seulement si un objet tenu est dans la boîte ; `EndPlay` propre ; pointeurs faibles. La zone garde ses règles. `EvacuationPermise` est maintenant vérifiée **au dépôt** et non plus avant la mise en attente : même résultat.
  - **Saignement** : minuterie de 0,1 s sans Tick ; seuil de mouvement de 1 cm ; recherche du sol qui ignore les objets physiques ; remise à 0 de la distance (pas de taches empilées) ; arrêt au plafond, à `Arreter()` et quand `CreerPreuve` échoue ; inactif pendant la ronde et le résultat.
  - **Housse** :
    - `RangerSiPossible` vérifie la phase, le type, « déjà rangé », fermée, cloué et « porté » ;
    - ordre : `CacherActeur`, puis attacher (KeepWorld, sans soudure), puis `Arreter`, puis `Contenant` ;
    - `EvacuerContenu` ne prend que les preuves Active et non évacuées ;
    - le facteur de vitesse passe par la ceinture à chaque changement de tenue.
  - **Corps** : gravité de l'état ajoutée **avant** `Super::BeginPlay` (surcharge) ; le Data Asset n'est pas modifié en jeu ; la tolérance en float à 3 × 0,34 est expliquée ; avertissement si le corps est cloué sans outil réglé.
  - **`EstPorteParJoueur`** : remonte la chaîne des parents, donc le contenu de la housse traînée est « porté ». Effet vérifié en Q10.
  - Pas de Tick, pas de DrawDebug ; commandes sous `#if !UE_BUILD_SHIPPING` ; `UPROPERTY` avec `Category` et Clamp ; `Decrocher` ajouté **à la fin** de l'enum.
- **Remarques** :
  - **R1 (gameplay, `gameplay-cpp`) — à trancher avant le merge.** Une housse déjà **dans** la zone Dehors n'est **jamais réexaminée** :
    - **Reproduction** (session 6) : housse ouverte jetée dans la zone → message « Ferme la housse d'abord » → on la remplit et on la **ferme sur place** (`Utiliser`) → rien. Elle reste visible, chevauchement vrai, aucun log.
    - **Cause** : `UComposantDepot` ne réagit qu'à une **entrée** dans le volume. Si on la retraîne (R) et qu'on la relâche sans être sortie, elle n'est pas non plus dans `ObjetsTenus`, puisqu'elle n'est pas « entrée en étant tenue ».
    - **Effet** : le joueur suit le message et rien ne se passe. Il doit ressortir la housse de la zone puis la remettre.
    - **Piste de correction** : `AHousse::Fermer` pourrait demander aux zones qu'elle chevauche de l'examiner. Autre piste : la zone examine les housses présentes quand elle reçoit un « Utiliser ». C'est le même mécanisme que `ExaminerObjetsPresents` à l'ouverture. Ce cas n'est pas prévu dans les critères (le refus et le message sont bien là) : je ne bloque pas, mais je recommande de corriger.
  - **R2** : `UComposantDepot::ExaminerObjet` met en attente **tout** objet tenu qui entre (même une caisse sans preuve), puis le propriétaire trie. Le coût est négligeable (minuterie de 0,2 s seulement pendant le maintien). Avant, la zone triait d'abord. Simple remarque.
  - **R3 (cosmétique)** : sur un corps cloué **sans** pied-de-biche, la barre de progression est visible à 0 sous « Il faut un pied-de-biche ». C'est cohérent avec le nettoyage (la barre s'affiche même avec un mauvais outil). Rien à faire, sauf si le développeur préfère la cacher.
  - **R4 (à observer en jeu)** : la housse est un objet physique de 5 kg qui **bloque le joueur**. En traînant le corps vers elle, le joueur la pousse s'il marche dessus. Le corps tiré peut aussi « monter » sur une petite caisse, parce que la cible du Pull suit le sol sous elle. On l'a rangé sans difficulté en arrivant par le côté. À juger à la souris (étape 4).

### Relecture documentation
- **`gameplay-cpp`** (T009) :
  - toutes les sections de `CONVENTION.md` sont présentes, et le pourquoi est expliqué (proxy, soudure, `OnPullRefuse` contre une seconde liaison de R, candidates « transportables ») ;
  - les 4 notions nouvelles sont dans `notions.md`, avec des ancres valides ;
  - « Pièges / gestes clés » est présent.
  
  **À corriger (mineur, même remarque qu'en T008)** : §5 dit « Compilation : **pas faite** » et §7 « Code écrit, **à compiler** ». Or le code a été compilé (Build.bat, `7112d68`, `Result: Succeeded`, 0 warning). Mettre le résultat à jour.
- **`editeur-contenu`** (T009) :
  - gestes clic par clic C1–C8 et positions dans le niveau ;
  - tableau de correspondance MCP → geste manuel (§8) ;
  - écarts justifiés (rotation du pied-de-biche, matériau) ;
  - 2 notions ajoutées, ancres valides.
- **Fiche** :
  - procédure Q0–Q11 exacte : 45, 49, 492, 360, 84,4 % retrouvés ; 44,4 % et 60,0 % confirmés par le calcul ;
  - le chemin par la rampe fonctionne pour une housse traînée ;
  - le *Fil pédagogique* se remplit à la validation (normal).
- **Périmètre Git** (`b4bb797..HEAD`) : uniquement des chemins autorisés par la fiche :
  - `Source/Nettoyeur/Corps/*`, `Mission/*`, `InteractionComponent.*`, `InteractionTypes.h`, `WidgetInteraction.*`, `PersonnageNettoyeur.*`, `Outils/InventaireComponent.cpp` ;
  - `Content/Nettoyeur/Corps/*`, `Preuves/Types/*`, `Outils/*` ;
  - 6 acteurs externes ajoutés et 1 retiré (`PartieCorps_Test`) dans `Lvl_FirstPerson` ;
  - la doc.
  
  Tous les `.uasset` sont en LFS. Rien dans `Saved/`, `Intermediate/` ni `Binaries/`.

### Procédure de validation pour le développeur
1. **G1 (visuel)** : suivre la fiche, « Gestes du développeur ». À vérifier : le décapité sans tête, le cloué avec ses deux clous, la housse noire avec sa bande grise ; Démembré et Poignardé en changeant *Etat Corps*, puis **remettre `DA_EtatCorps_Decapite`** avant d'enregistrer.
2. **Jouer**. Viser le corps derrière le point d'apparition (`Corps_Cloue`) et appuyer sur **R** : le message « Il est cloué au sol » apparaît au-dessus de la ceinture et le corps ne bouge pas. Appuyer sur **E** les mains vides : « Il faut un pied-de-biche ».
3. Ramasser le **pied-de-biche** (barre grise à côté des outils) avec **F**, puis **1**. Revenir sur le corps : « E : Décrocher (Pied-de-biche) » et la barre. **E ×3** : la barre avance (34 %, 68 %), puis les clous disparaissent. **R** : il se traîne ; une tache de sang apparaît tous les 1,5 m environ.
4. **Housse** (boîte noire au spawn) : la viser, **E** affiche « Fermer la housse », **E** à nouveau affiche « Ouvrir la housse ». L'ouvrir. Traîner `Corps_Decapite` (devant à droite, sur la plate-forme) jusqu'au-dessus de la housse, en arrivant par le côté, puis **relâcher R** : il disparaît. Saisir la tête (en bas, sur le sol de l'arène) ou le bras et les lancer dedans : ils disparaissent. **E** pour fermer, puis **R** sur la housse : la marche est nettement plus lente (`Nettoyeur.Inventaire` → 360 cm/s sans outil).
5. **Sortie** : traîner la housse vers +X, descendre la rampe, tourner à gauche vers le mot **DEHORS** et relâcher dans la zone. La housse disparaît. `Nettoyeur.Score` : 100 × (total − 18) / total (60,0 % sans tache créée).
6. **Plafond (Q2)** : dans le niveau (hors PIE), sélectionner `Tete_Corps`, puis Détails → Saignement → *Max Taches Creees* = 2. Jouer, porter la tête sur 5 m : 2 taches, puis le log `plafond atteint`. **Remettre 20** (ou Ctrl+Z) avant d'enregistrer.
7. **Remarque R1** : housse **ouverte** traînée dans la zone → message « Ferme la housse d'abord » → **E** pour la fermer sur place → constater que rien ne se passe ; il faut la ressortir et la remettre. Décider avec l'orchestrateur : corriger maintenant (recommandé) ou plus tard. Pendant un Pull, tourner vite la souris pour vérifier que le corps ne pousse pas le joueur (voir les cas limites).
8. **Non-régression rapide** : bouton S'échapper (**E**) → écran de résultat ; lancer le couteau dans la zone → il disparaît.
9. Si tout est conforme : valider T009 ; demander à `gameplay-cpp` la correction de doc (§5 / §7) et, selon la décision, R1 ; l'orchestrateur remplit le Fil pédagogique.

---

## QA T008 — Évacuer dehors — 2026-12-10
**Verdict :** ✅ **Validé QA** (3 corrections de doc mineures pour `gameplay-cpp`, non bloquantes ; contrôles visuels laissés au développeur). Branche `tache/T008-evacuer-dehors`, HEAD `b9620c8`, éditeur ouvert, MCP Unreal joignable.

**Méthode.** 7 sessions de PIE (`editor_request_begin_play()` / `editor_request_end_play()`). Pendant le PIE, uniquement : commandes console `Nettoyeur.*` ; téléportation du pion et `set_control_rotation` (viser) ; injection d'entrées dans le vrai graphe (`inject_input_vector_for_action` : F `IA_RamasserOutil`, G `IA_LacherOutil`, E `IA_Essuyer`, `IA_Emplacement1/2`, `IA_Lancer`, `IA_PuissanceLancer`, `IA_Move`) ; appels `Grab` / `ReleaseGrab` / `Pull` / `RelacherPull` de `InteractionComponent` (le maintien du clic droit ne peut pas être simulé de façon fiable par appels successifs) ; lectures (positions, `bHidden`, collision, physique, chevauchement de la boîte, trajectoire prédite, textes des widgets). Aucun delegate Python, aucun `set_editor_property`. État final : aucun paquet modifié (`get_dirty_content_packages` = [], `get_dirty_map_packages` = []), `git status` propre hormis ce rapport et la fiche.

### Compilation
- C++ : Build.bat au commit `7eed06a`, 0 erreur, 0 avertissement (journal de l'orchestrateur). **Pas recompilé** (éditeur ouvert) ; la classe `ZoneDehors`, `bEvacuableSeul` et les nouveaux champs du bilan sont présents et fonctionnent en PIE.
- Blueprints `BP_Preuve_Couteau`, `BP_Preuve_PartieCorps_Test` : chargés sans message.

### Critères d'acceptation
- [x] **Compilation** — voir ci-dessus.
- [x] **Lancer le couteau → disparaît, HorsZone, score, total** — lancer **réel** : couteau saisi, joueur au bord de la plate-forme (250 ; −150), lacet −31,9°, tangage −21°, puissance 0,5 (un cran de molette), trajectoire prédite jusqu'à (718 ; −387 ; 1), relâché en mode lancer. Le couteau a frôlé le bloc du bord de la plate-forme et est entré dans la boîte de 5 cm (boîte englobante x 494,6 → 524,9, la zone commence à x 520) : c'est le cas « rebond sur le bord » de la fiche, et il est bien évacué. Log `Preuve evacuee dehors : Couteau_Test (Couteau), gravite 6.00 …`. État : `bHidden` vrai, collision non, physique non. **Score 100 % → 71,4 %** (15 / 21), **total 21** inchangé. `ListePreuves HorsZone` : `[3] Couteau_Test … Emplacement=HorsZone Contribution=0.00/6.00 VuePolice=non Evacuee=oui`.
- [x] **Relâcher pendant un Grab dans la zone** (Q2) — couteau saisi, porté dans la boîte, **tenu ≈ 7 s dans la boîte** (`IsOverlappingActor` = vrai) : pas évacué, aucun log. `ReleaseGrab` (simple lâcher, pas de lancer) à l'image 803 → `Preuve evacuee dehors` à l'image **804**, caché à (678,8 ; −380,5 ; 135,9). Score 54,2 % (scénario Q9, voir plus bas).
- [x] **Outil souillé : ceinture → rien ; posé → évacué et hors ceinture** (Q4–Q6) — serpillière ramassée (F), un essuyage (E) sur `BP_TacheSang_1` → `devient une preuve … 0.25` ; `TestReduire 1 1`, `TestIntensite 5 1` → **91,7 %, total 24** (22 / 24). Traversée de la zone serpillière **rangée** puis **en main** (téléportation dedans, `IA_Move`, sortie, retour) : aucun log, 91,7 %, `Inventaire : 1/4 … En main = [1] BP_Outil_Serpillere`. **G** dans la zone → `Outil lache` puis `Preuve evacuee dehors : BP_Outil_Serpillere (Outil souillé), gravite 3.00` ; caché à (630 ; −380 ; 2), physique coupée (pas de chute sans fin) ; **79,2 %** (19 / 24), total 24 ; `Inventaire : 0/4`, `[1] (vide)` ; `ListePreuves HorsZone` : serpillière `Emplacement=HorsZone Contribution=0.00/3.00`. Le **lancer** d'un outil n'existe pas (profil [Ramasser] seulement, D028) : non testable, conforme à la décision.
- [x] **Partie de corps refusée** (Q3) — lancer réel (tangage −19,5°, arrivée prédite (715 ; −398)) ; elle est dans la boîte (`IsOverlappingActor` vrai) → log `Evacuation refusee : PartieCorps_Test (Partie de corps (test), type DA_TypePreuve_PartieCorps_Test) ne peut pas sortir seul (bEvacuableSeul = faux) : il faut la housse.` ; reste **visible**, collision et physique actives (elle a ensuite roulé hors de la zone) ; score **inchangé** (71,4 %), contribution 4.00/4.00. Message : `WBP_Ceinture.TexteMessage` contient « Il faut le mettre dans la housse » (masqué après *Durée Message* au moment de ma lecture). **L'affichage à l'écran est à voir par le développeur** (la capture MCP ne montre pas l'UMG).
- [x] **Fin de mission : évacuée non vue, bilan juste** —
  - **Q9** (même session que Q4–Q6 + Q7 + Q2) : couteau et serpillière évacués, tache 1 neutralisée, chiffon jeté (pas une preuve). `FinChrono` → `Ronde simulee : 2 preuve(s) vue(s)` → `SUCCES | RondeTerminee | 25.0 % | Vues = 2 | Restantes = 1 | Emportees = 0 | Evacuees = 2 | Traitees = 3 | Traces du joueur = 1`. **Calcul :** total = 2 + 2 + 7 + 6 + 4 + 3 = **24** ; vues = tache 2 (2 × 1) + partie de corps (4) = 6 → 100 × 6 / 24 = **25,0 %** ≤ seuil 25 → succès ; restante = empreinte (UV) ; évacuées = couteau + serpillière = 2 ; traitées = 1 neutralisée + 2 évacuées = 3 ; trace = serpillière (créée par le joueur). `ListePreuves` : couteau et serpillière `VuePolice=non Evacuee=oui`. **Écran lu** (`TexteDetails`) : « La police a terminé sa ronde. / Score final (vu par la police) : 25,0 % (seuil : 25,0 %) / Preuves vues par la police : 2 / Preuves restantes dans la maison (non vues) : 1 / Preuves emportées avec toi : 0 / Preuves évacuées dehors : 2 / Preuves traitées (nettoyées + évacuées) : 3 / Traces laissées par toi : 1 / Temps utilisé : 02:05 », titre « MISSION RÉUSSIE ».
  - **Q10** : éponge ramassée, un essuyage, `TestReduire 1 1`, `TestIntensite 5 1`, éponge **rangée**, **E injecté sur le bouton** → `Bouton S'echapper utilise par BP_FirstPersonCharacter_C_0` → `ECHEC | Echappe | 50.0 % | Vues = 3 | Restantes = 1 | Emportees = 1 | Evacuees = 0 | Traitees = 1 | Traces = 1`. **Calcul :** total 24 ; vues = tache 2 (2) + couteau (6) + partie (4) = 12 → 50,0 % ; emportée = éponge ; restante = empreinte.
  - **Q11** : couteau tenu en Grab + `Nettoyeur.Mission.Echapper` → `ECHEC | 38.1 % | Vues = 3 | Restantes = 1 | Emportees = 1 | Evacuees = 0 | Traitees = 0`. **Calcul :** vues = 2 + 2 + 4 = 8 ; 8 / 21 = 38,1 % ; couteau `VuePolice=non`.
  - **Évacuation puis S'échapper** (session 1) : `ECHEC | 38.1 % | Vues = 3 | Restantes = 1 | Emportees = 0 | Evacuees = 1 | Traitees = 1` (8 / 21).
- [x] **Objet sans preuve non touché** (Q8) — `BP_ObjetGrab_Test1` lancé à travers la zone (dans la boîte à l'image suivante, `IsOverlappingActor` vrai) : reste visible, physique active, aucun log de la zone. Joueur téléporté **dans** la zone (chevauchement vrai) puis ressorti : aucun log.
- [x] **Non-régression** — voir ci-dessous.
- [x] **Doc** — conforme ; 3 corrections mineures demandées (voir « Relecture documentation »).

### Non-régression
- **Nettoyage** : serpillière en main, E sur `BP_TacheSang_1` → intensité 1,0 → 0,5 (serpillière) ; éponge → 1,0 → 0,75. Souillure de l'outil (0,25) inchangée.
- **Outils / ceinture** : F (ramasser), `Emplacement1/2` (en main / ranger), G (poser), `Nettoyeur.Inventaire` (poids, vitesse 528 cm/s avec la serpillière) : conformes.
- **Grab / lancer** : saisie, mode lancer (`IA_Lancer`), molette (0,6 → 0,5 en un cran), arc prédit, lancer à ≈ 900 cm/s ; caisse sans preuve lancée normalement.
- **Pull** : `BP_ObjetPull_Test` tiré de 66 cm, `RelacherPull` → lâché.
- **Mission** : E sur le bouton S'échapper, `Echapper`, `FinChrono`, `Duree`, écran de résultat (pause, curseur). Retour au menu : non rejoué (code T007 inchangé).
- **Log** (14:45 → 14:53, 7 sessions) : **aucun Warning ni Error** de `LogPreuves`, `LogMission`, `LogOutils`, `LogBlueprint` ; seules erreurs : mes propres essais de script Python (`LogPython`), sans rapport.

### Cas limites testés
- **Rebond sur le bord** : le couteau (lancer réel) a touché le bloc du bord et n'est entré dans la boîte que de 5 cm → évacué (règle de la fiche : entré, même un instant).
- **Plusieurs objets à la suite** : couteau relâché dans la boîte (minuterie), puis serpillière posée (G), puis éponge posée (G), en 4 images → 3 évacuations, 3 logs, `Inventaire 0/4`, score 71,4 % (les outils propres ne comptent pas).
- **Fin du chrono avec un objet tenu dans la zone** : couteau tenu dans la boîte, `Duree 2` → fin de mission ; la fin lâche l'objet (T007), il tombe **dans** la boîte mais **n'est pas évacué** (phase Résultat) et il est **vu** : `Vues = 4`, 14 / 21 = **66,7 %**, `Evacuees = 0`.
- **Écran de résultat affiché** : `TestEvacuer BP_Outil_Chiffon` (outil au sol, propre) → `non evacue`, l'objet reste visible.
- **Commande** (Q12) : `TestEvacuer 4` (partie) → refus + `non evacue` ; `TestEvacuer BP_Outil_Eponge` (rangée) → `est porte par le joueur, il n'est pas evacue` puis `non evacue`.
- **Outil propre** (Q7) : chiffon en main, G dans la zone → `Outil jete dehors : BP_Outil_Chiffon (pas une preuve active, rien n'est compte)`, caché, `Inventaire 0/4`, score inchangé (79,2 %).
- **Double évacuation** : impossible en pratique (acteur caché, collision coupée ; `EstEvacuee` et « sans collision » refusent un 2e passage).
- Non testé : objet évacué **détruit** ensuite (aucun moyen en jeu) — le code utilise des pointeurs faibles (`TWeakObjectPtr`) et `IsValid` partout.

### Relecture code (piste code)
- **Correct** :
  - Overlap différé : `GererEntree` note seulement l'acteur (pointeur faible, `AddUnique`) et programme `ExaminerEntrees` au prochain passage des minuteries. Vérifié en jeu avec G : `Poser` est terminé quand l'examen a lieu (outil caché, physique coupée, il ne tombe pas).
  - Minuterie de surveillance : créée seulement si un objet tenu est dans la boîte, arrêtée quand la liste est vide ; oublie l'objet s'il sort, s'il est détruit ou si la mission n'est plus en Nettoyage. Pas de Tick (`bCanEverTick = false`), pas de DrawDebug.
  - Objet caché : physique coupée **avant** la collision, puis caché ; l'acteur reste dans le registre (le bilan le compte).
  - `EstPorteParJoueur` : `IsAttachedTo` + `GrabbedComponent` du Physics Handle ; une seule règle lue par la zone, la ronde et le bilan.
  - Bilan exclusif (Vue > Évacuée > Emportée > Restante), Traitées = Neutralisées + Évacuées ; aucune évacuation hors des phases Aucune / Nettoyage.
  - Abonnement `AddUniqueDynamic` / `RemoveDynamic` + `ClearAllTimersForObject` dans `EndPlay` ; pointeurs vérifiés ; commande sous `#if !UE_BUILD_SHIPPING` ; `UPROPERTY` avec `Category` et `ClampMin/Max` ; pas de doublon (Grep).
- **Remarques (non bloquantes)** :
  1. **`SetTimerForNextTick` n'attend pas « une image »** : dans les logs, `Outil lache` et `Preuve evacuee dehors` ont le **même numéro d'image** ([622], 1 ms d'écart). Le gestionnaire de minuteries passe plus tard **dans la même image**, après la fonction en cours. Le comportement est le bon (on sort bien de `Poser`), mais le journal et la notion disent « à l'image suivante (≈ 16 ms) ». → doc à corriger (`gameplay-cpp`).
  2. `UInventaireComponent::RetirerOutil` n'est jamais utile aujourd'hui : G vide déjà l'emplacement avant `Poser`, et un outil rangé n'a pas de collision. Ce n'est pas un défaut : c'est une sécurité pour d'autres façons de lâcher un outil (T009).
  3. `EstCandidat` accepte **tout** acteur qui a un `UEvidenceComponent`, même une tache. Si, en T011, une tache ou une empreinte avec collision touche une zone Dehors, elle sera évacuée au début de la partie (`ExaminerObjetsDejaPresents`). → à garder en tête pour le placement des zones (orchestrateur / T011).
  4. Un objet évacué reste figé là où il a été caché (parfois en l'air). Il est invisible et sans collision : sans effet.
  5. Q11 : à la fin de mission, le couteau « emporté » est lâché par la fin de mission (T007) et tombe dans la maison derrière l'écran de résultat. Le bilan est juste ; c'est seulement visuel, et caché par l'écran.

### Relecture documentation
- `gameplay-cpp` (T008) : toutes les sections de `CONVENTION.md` ; implémentation expliquée avec le pourquoi ; 6 notions nouvelles, toutes dans `notions.md` avec des ancres valides ; « Pièges / gestes clés » présents. **À corriger (mineur)** :
  1. §5 dit « Compilation : pas faite » alors que le code a été compilé (Build.bat, `7eed06a`) → mettre le résultat à jour.
  2. §1 et §2.10 : « texte par défaut du bilan à 8 lignes » → il en a **9**.
  3. §2.5 et la notion `notion-next-tick` : « une image plus tard (≈ 16 ms) » → « au prochain passage des minuteries, après la fonction en cours (souvent dans la même image) » (voir remarque 1). Le point ouvert 2 (« Famille = Corps pour le couteau ») est dépassé par D028 : le signaler comme tranché.
- `editeur-contenu` (T008) : gestes clic par clic, correspondance MCP → geste manuel (§8), écarts justifiés (pivot `SM_Cube`, marquage caché par le rebord), 2 notions ajoutées, ancres valides (`notion-z-fighting` existait déjà).
- Fiche : procédure Q0–Q12 exacte (toutes les valeurs attendues retrouvées au dixième près). Le *Fil pédagogique* se remplit à la validation (normal).
- Périmètre Git (`e13c1be..HEAD`) : `Source/Nettoyeur/Mission/*`, `Evidence/*`, `Outils/InventaireComponent.*`, `Content/Nettoyeur/Preuves/*` (2 types, 2 BP), 5 acteurs externes de `Lvl_FirstPerson`, doc. Tous autorisés par la fiche ; tous les `.uasset` en LFS ; rien dans `Saved/`, `Intermediate/`, `Binaries/`.

### Procédure de validation pour le développeur
1. Ouvrir `Lvl_FirstPerson` → **Jouer**. Le mot orange **DEHORS** est visible à gauche devant toi.
2. **Lancer le couteau** : vise le petit bâton posé sur la plate-forme (1,5 m devant, à gauche), **clic droit maintenu** → avance jusqu'au bord de la plate-forme face au mot DEHORS → **clic gauche** (l'arc apparaît) → molette pour que l'arc finisse sur la plaque orange → **relâche le clic droit**. Le couteau disparaît en entrant dans la zone. Console (`²`/`` ` ``) → `Nettoyeur.Score` : **71,4 %**, total **21**.
3. **Partie de corps** : nouvelle partie ; même geste avec la sphère → elle **reste** visible ; le message « Il faut le mettre dans la housse » s'affiche au-dessus de la ceinture quelques secondes. `Nettoyeur.Score` : 100 %.
4. **Lâcher en Grab** : nouvelle partie ; saisis le couteau (clic droit maintenu), descends de la plate-forme et marche dans la zone en le tenant : il ne disparaît **pas** ; relâche le clic droit dans la zone → il disparaît aussitôt.
5. **Outil** : ramasse la serpillière (**F**), sors-la (**&**/**1**), essuie une tache (**E**) ; va dans la zone serpillière en main : rien ; appuie sur **G** → elle disparaît ; `Nettoyeur.Inventaire` → emplacement vide.
6. **G1 — écran de résultat** : `Nettoyeur.Mission.Echapper` → l'écran montre **9 lignes entières**, dont « Preuves emportées avec toi » et « Preuves évacuées dehors ». Si le bas est coupé : `WBP_Resultat` → Concepteur → `TexteDetails` → Police → Taille **22** → Compiler → Enregistrer (fiche, G1).
7. **Fin normale** : refais 2 puis 5, puis `Nettoyeur.Mission.FinChrono` → « Preuves évacuées dehors : 2 » ; la police ne voit ni le couteau ni la serpillière (`Nettoyeur.ListePreuves` : les deux en `Emplacement=HorsZone … VuePolice=non Evacuee=oui`).
8. Si tout est conforme : valider T008 ; demander à `gameplay-cpp` les 3 corrections de doc ci-dessus et à l'orchestrateur de remplir le Fil pédagogique.

---

## QA T007 — Mission MVP, menus et écran de résultat — 2026-12-10
**Verdict :** ✅ **Validé QA** (avec 1 correction de doc demandée à l'orchestrateur et 4 contrôles laissés au développeur). Branche `tache/T007-mission-menus`, HEAD `0f2b7e3`, éditeur ouvert, MCP Unreal joignable.

### Compilation
- C++ : compilé par Build.bat (commit `f3c2ad3`, 0 erreur, 0 avertissement selon le journal) ; **pas recompilé** (éditeur ouvert, aucun doute : PIE démarre, aucune classe manquante).
- Blueprints : `BP_FirstPersonCharacter` compilé et enregistré à 13:51 sans erreur ; `WBP_Interaction` à 13:45 sans erreur. Les erreurs « Une association de widget requise … n'a pas été trouvée » du log (13:20–13:29) datent du remplissage des Concepteurs par le développeur : en PIE, **toutes les liaisons `BindWidget` sont remplies** (lu sur les widgets : `TexteChrono`, `TexteNomMission`, `TexteBriefing`, `TexteObjectifs`, `TexteTitre`, `TexteDetails`, `BoutonRetourMenu`, `BoutonJouer`, `BoutonQuitter` non nuls).

### Critères d'acceptation
- [x] **Compilation** — voir ci-dessus.
- [ ] **Standalone : menu au démarrage, Jouer, Quitter** — non testé par la QA (pas de Standalone pilotable). Équivalent PIE vérifié : `L_MenuPrincipal` → `BP_GameModeMenu_C`, `BP_ControleurMenu_C`, **aucun pion**, curseur visible, `WBP_MenuPrincipal_C` à l'écran ; Jouer → `Lvl_FirstPerson` ; Quitter → la session PIE s'arrête (monde de jeu = None). `DefaultEngine.ini` : `GameDefaultMap=/Game/Nettoyeur/Maps/L_MenuPrincipal.L_MenuPrincipal`, `EditorStartupMap` inchangée. → **M11 au développeur.**
- [x] **Chrono et tableau** — HUD `WBP_HudMission` visible (`HitTestInvisible`), `TexteChrono` = `07:55` puis `07:51`… ; tableau : « Mission 1 — La maison », briefing complet, 4 lignes « - Nettoyer le sang / - Effacer les empreintes / - Ne rien laisser derrière soi / - Partir avant la police », « Temps restant : 07:55 » (capture d'écran : tableau lisible, droit devant au spawn).
- [x] **Fin du chrono** — `Nettoyeur.Mission.Duree 3` → `Chrono regle a 3 s.` → `Fin du chrono : la police arrive.` → `Ronde simulee : 2 preuve(s) vue(s)` → `ECHEC | Raison = RondeTerminee | Score final = 36.4 % | Vues = 2 | Restantes = 1 | Traitees = 0 | Traces = 0 | Temps utilise = 3.8 s`. **Calcul :** total = 2 + 2 + 7 = 11 ; vues = 2 taches × gravité 2 × intensité 1 = 4 ; 100 × 4 / 11 = **36,4 %** > 25 → échec. ✔. Écran : « La police a terminé sa ronde. ». `FinChrono` une 2ᵉ fois → Warning attendu `pas de Nettoyage en cours`.
- [x] **S'échapper** — `Nettoyeur.Mission.Echapper` à t ≈ 11 s : `ECHEC | Raison = Echappe | 36.4 % | Vues 2 | Restantes 1 | Traitees 0 | Traces 0 | 10.8 s`. Écran lu : « MISSION ÉCHOUÉE », « Tu t'es échappé avant la fin. », « Score final (vu par la police) : 36,4 % (seuil : 25,0 %) », … « Temps utilisé : 00:11 ». **E sur le bouton** : prouvé par la session du développeur (log 13:57:43 `Bouton S'echapper utilise par BP_FirstPersonCharacter_C_0`) ; le prompt « E : S'échapper » n'a pas pu être lu par la QA (visée non pilotable) → M2 au développeur.
- [x] **Arrestation** — `Nettoyeur.Mission.Arreter` : `ECHEC | Raison = Arrete | Score final = 0.0 % | Vues = 0 | Restantes = 3` → échec bien que le score soit 0 %. ✔
- [x] **Succès / échec / UV** —
  - Succès : `Nettoyeur.TestReduire 1 1` et `2 1` (les 2 taches neutralisées) → Echapper → `SUCCES | 0.0 % | Vues 0 | Restantes 1 | Traitees 2` ; écran « MISSION RÉUSSIE ». Calcul : 0 / 11 = 0 % ≤ 25.
  - Seuil exact : `Nettoyeur.TestIntensite 1 0.375` → FinChrono → vues = 2×0,375 + 2×1 = 2,75 ; 100 × 2,75 / 11 = **25,0 %** → `SUCCES` (≤ seuil, marge float OK).
  - Échec sans rien faire : voir S'échapper (36,4 %).
  - UV : après chaque ronde, `Nettoyeur.ListePreuves` → l'empreinte (`UVSeulement`) `VuePolice=non`, les taches `VuePolice=oui (1.00)` / `oui (0.38)` (intensité figée).
  - **D026 (outil souillé emporté)** : session du développeur, log 13:57:43 : serpillière souillée à 1,00 en ceinture, taches et empreinte traitées → `Score de detection = 21.4 %` (3/14) mais `SUCCES | Raison = Echappe | Score final = 0.0 % | Vues = 0 | Restantes = 1 | Traitees = 3 | Traces du joueur = 1`. La serpillière n'est **pas vue** (sinon 21,4 %) : l'exclusion fonctionne. Code relu (voir plus bas).
- [x] **Retour au menu / relance** — clic « Retour au menu » → un seul `Browse /Game/Nettoyeur/Maps/L_MenuPrincipal` (même avec deux clics rapides) ; pause levée dans le menu ; Jouer → `Lvl_FirstPerson`, `BP_FirstPersonCharacter_C`, curseur caché, pas de pause, HUD `07:58`, `Mission demarree` ; `Nettoyeur.Mission.Etat` → Nettoyage, risque 100 %, vu 0 %, total 11 ; `Nettoyeur.Inventaire` → `0/4`, mains vides. Tout repart à zéro.
- [x] **Faux « Mission terminée »** — aucune occurrence de `MissionTerminee`, `AfficherMissionTerminee`, `TexteObjectifMission` dans `BP_FirstPersonCharacter.uasset` ni `WBP_Interaction.uasset` (le nettoyage facultatif de `WBP_Interaction` a été fait). Contrôle visuel de la barre (M12) au développeur.
- [x] **Non-régression** — voir section suivante.
- [x] **Doc** — voir « Relecture documentation » (une correction demandée à l'orchestrateur, non bloquante).

### Écran de résultat (pause, curseur, entrées)
- `IsGamePaused` = vrai ; `bShowMouseCursor` = vrai ; mode « UI seulement » (log `MouseCaptureMode … -> NoCapture`) ; HUD retiré (`WBP_HudMission` hors écran). `Echapper` et `Arreter` après la fin : sans effet (aucune ligne de log, pas de 2ᵉ bilan).
- Remarque mineure : pendant la pause, l'image du tableau dans le monde n'est plus redessinée (la capture montre encore 08:00 alors que son texte vaut 07:59). Invisible pour le joueur (écran de résultat par-dessus) ; aucune action.

### Non-régression
- Session du développeur (13:55–13:57, même build) : ramassage serpillière / éponge / chiffon dans les emplacements 1–3, souillure 0,25 par essuyage (0,25 → 1,00), nettoyage des taches et de l'empreinte, E sur le bouton. Aucun Warning du jeu.
- Mes sessions : aucun Warning / Error de `LogMission`, `LogPreuves`, `LogOutils`, `LogBlueprint` hors tests d'erreur volontaires (`FinChrono` en double, `Nettoyeur.Mission.Duree abc` → `Usage : …`). Pas de `ActionUtiliser n'est pas renseignee`, `ClasseWidgetResultat`, `NiveauMenu`, `BindWidget`.
- Hors jeu : un *ensure* moteur `EditorHash` (`WorldPartition.cpp:2438`) à 13:55:47 pendant la session PIE du développeur, pile 100 % moteur/éditeur (`UnrealEd`), aucun module `Nettoyeur` : non attribuable à T007 ; à surveiller s'il se reproduit.
- Grab / Pull / lancer : non rejoués par la QA (pas d'entrées simulables ; l'appel Python au personnage a été refusé par le système de permissions). Le code T007 ne modifie pas `InteractionComponent` ; seul ajout : `QuitterModeLancer()` + `ReleaseGrab()` à la fin de mission. → M8/M13 au développeur.

### Cas limites testés
- S'échapper à la 1ʳᵉ seconde (≈ 2 s) : bilan correct, `Temps utilisé : 00:02`.
- Double fin : `FinChrono`, `Echapper`, `Arreter` en phase Résultat → ignorés (gardes de phase dans `TerminerNettoyage`, `Echapper`, `SignalerArrestation`, `Terminer`).
- Double clic « Retour au menu » : un seul chargement.
- `Nettoyeur.Mission.Duree abc` → Warning d'usage, chrono inchangé.
- Menu : aucun pion, aucun HUD de jeu.
- Non testés (développeur) : fin du chrono **en portant un objet** en mode lancer (M8), bouton dans un niveau sans `ConfigMission` (M14, facultatif).

### Relecture code (piste code)
- **Bon** : machine à états simple et gardée ; `Terminer` unique point de sortie, `OnMissionTerminee` diffusé une fois après le calcul ; minuteries (pas de Tick) nettoyées dans `ArreterChrono` et `Deinitialize` ; widgets abonnés/désabonnés dans `NativeConstruct`/`NativeDestruct` avec `AddUniqueDynamic` ; pointeurs vérifiés partout ; `bVueParPolice` distinct de `bDecouverte`, intensité figée ; règle unique `PeutEtreVueParPolice` ; commandes console sous `#if !UE_BUILD_SHIPPING` ; `UPROPERTY` réglables avec `Category` et `ClampMin/Max` ; aucun `DrawDebug`. `ReleaseGrab` après `QuitterModeLancer` : l'objet est lâché, pas lancé. `OpenLevel` après avoir levé la pause ; secours si `NiveauMenu` vide.
- **D026 (ajout orchestrateur dans `SimulerRonde`)** : correct pour ce qui est **attaché** au pion (outils rangés ou en main : `GetAttachParentActor() == Pawn`) et seulement si `RaisonFin == Echappe` (posée avant `SimulerRonde` dans `Echapper`). Deux remarques, **non bloquantes**, pour T008/T010 :
  1. Un objet tenu par le **PhysicsHandle** (Grab/Pull) n'est pas attaché : s'il était une preuve, il serait vu par la ronde au lieu d'être « emporté ». Aucun objet saisissable n'est une preuve aujourd'hui.
  2. Les preuves emportées sont comptées dans « **Preuves restantes (non vues)** » (Active, non vue, pas `HorsZone`) — c'est conforme à la définition de la fiche, mais le joueur peut lire « restantes » comme « laissées dans la maison ». À trancher avec T008 (évacuation : `Emplacement = HorsZone` au départ ?).
- Doublon : `GetTotalMaximal` refait la somme de `RecalculerScore` (justifié en commentaire : fonction `const`, pas de valeur en retard). Acceptable.

### Relecture documentation
- Journaux `gameplay-cpp` (T007) et `editeur-contenu` (T007) : toutes les sections de `CONVENTION.md` présentes ; étapes éditeur écrites en gestes ; correspondance MCP → geste (editeur-contenu §8) ; pièges listés. `notions.md` : 9 notions ajoutées, toutes les ancres pointent vers des titres existants.
- Point mineur demandé : chaîne `/Game/FirstPerson/Lvl_FirstPerson` dans `L_MenuPrincipal.umap` — **sans effet** : c'est une entrée de la table de noms ; l'Asset Registry ne liste **aucune dépendance** de `L_MenuPrincipal` vers `Lvl_FirstPerson` (dépendances : `/Script/NavigationSystem`, `BP_GameModeMenu`). Le menu charge en 0,1 s sans charger la mission.
- **À corriger (orchestrateur, fiche)** : la procédure de test **M6 et M7** donne des valeurs attendues d'avant D026. Avec la serpillière **en ceinture** et `S'échapper`, elle n'est plus vue : M6 donne `Vues = 0 | Restantes = 2 (empreinte + serpillière) | 0,0 %` et non `Vues = 1 | 21,4 %` ; M7 donne `Vues = 1 | 100 × 2 / 14 = 14,3 %` et non 25,0 %. Pour retrouver les valeurs écrites, il faut terminer par **`Nettoyeur.Mission.FinChrono`** (le joueur reste, la serpillière est vue) ou **poser l'outil au sol (G)** avant de s'échapper. Le *Fil pédagogique* reste à remplir à la validation (normal).
- Écart signalé et justifié par `editeur-contenu` : ajout de `SM_SocleBouton` (cube moteur) sous le bouton, dans `Lvl_FirstPerson` (périmètre de la fiche).
- Périmètre Git : 51 fichiers, tous autorisés par la fiche (`Source/Nettoyeur/Mission/*`, `Evidence/*`, `InteractionTypes.h`, `WidgetInteraction.*`, `PersonnageNettoyeur.*`, `Content/Nettoyeur/Mission/*`, `L_MenuPrincipal`, acteurs externes de `Lvl_FirstPerson`, `BP_FirstPersonCharacter`, `WBP_Interaction`, `DefaultEngine.ini`, doc). Rien dans `Saved/`, `Intermediate/`, `Binaries/`. Arbre de travail propre après la QA.

### Procédure de validation pour le développeur
1. **Standalone (M11)** : clic droit sur `Nettoyeur.uproject` → *Launch Game* (ou dans l'éditeur : flèche à côté de **Jouer** → *Standalone Game*, après avoir ouvert `L_MenuPrincipal`, ou directement *Launch Game* qui utilise la *Game Default Map*). Attendu : menu « NETTOYEUR » ; **Jouer** → mission, chrono `08:00` ; **Quitter** depuis le menu → la fenêtre se ferme.
2. **Prompt (M2)** : en PIE sur `Lvl_FirstPerson`, viser le bouton sur le socle → une seule ligne `E : S'échapper`. Viser une tache avec l'éponge en main → `E : Nettoyer (Éponge)`. E sur la tache nettoie sans finir la mission.
3. **Barre de nettoyage (M12)** : nettoyer entièrement une tache → la barre se remplit, **aucun** « MISSION TERMINÉE ! ».
4. **Objet tenu à la fin (M8)** : console `Nettoyeur.Mission.Duree 8` → saisir une caisse (clic droit maintenu), armer le lancer (clic gauche) et attendre → la caisse **tombe** (pas lancée), l'arc disparaît, l'écran de résultat s'affiche, souris libre.
5. **D026 en jeu** : ramasser la serpillière, essuyer une tache 2 fois (serpillière souillée), appuyer E sur le bouton → `Nettoyeur.ListePreuves` (ou le bilan) : serpillière `VuePolice=non`. Puis relancer, même chose mais terminer par `Nettoyeur.Mission.FinChrono` → serpillière `VuePolice=oui (0.50)`.
6. Si tout est conforme : valider T007 ; demander à l'orchestrateur de corriger M6/M7 de la fiche (D026) et de remplir le Fil pédagogique.

---

## QA T006 — Outils en main et ceinture — 2026-12-09

### 3e re-vérification (HEAD `b4981b6` + Live Coding) — 2026-12-09
**Verdict :** ✅ **Validé QA** — P3 et D5 corrigés, P2-bis et non-régression conformes. En attente de la validation du développeur.

#### Conditions
- Branche `tache/T006-outils-inventaire`, HEAD `b4981b6`. Aucun commit, aucun changement de branche, aucune correction, aucun asset enregistré.
- Éditeur ouvert, MCP Unreal. Une session de PIE (`editor_request_begin_play()` / `editor_request_end_play()`), environ 3 images/s.
- **Pendant le PIE**, uniquement :
  - les commandes console `Nettoyeur.ListePreuves joueur` et `Nettoyeur.Score` ;
  - `set_control_rotation` et la téléportation du pawn (`set_actor_location`, avec balayage) ;
  - des fonctions de jeu (`Ramasser`, `SelectionnerEmplacement`, `LacherOutilEnMain`, `LoguerEtat`, `Grab`, `ReleaseGrab`, `Pull`, `RelacherPull`) et des getters (réponses de collision, `BodyInstance`, vitesses, focus) ;
  - l'injection d'entrées, une par appel : `IA_LacherOutil` (G), `IA_RamasserOutil` (F), `IA_Move`, `IA_Lancer`, `IA_PuissanceLancer` (±1), `IA_Essuyer` (E).
- Aucun delegate Python, aucun `set_editor_property`.
- **État final** : `get_dirty_content_packages` = [] et `get_dirty_map_packages` = [] ; `git status` propre.

#### Compilation
- Pas de recompilation de ma part. **Live Coding vérifié dans `Saved/Logs/Nettoyeur.log`** :
  - `Outil.cpp` modifié à 17:06:37 (heure locale), commit `b4981b6` à 17:06:54 ;
  - `Starting Live Coding compile` à 17:09:10, `UnrealEditor-Nettoyeur.patch_1`, `Reload/Re-instancing Complete: 1 package changed … 69 functions remapped`, **`Live coding succeeded`** à 17:09:23. Le patch est postérieur à la modification ✅.
- Preuve que le patch tourne : les réglages lus en jeu sont les nouveaux (ci-dessous). Live Coding suffit : aucun `.h` modifié.

#### Réglages physiques des outils (lus en jeu)
| Moment | Outil | Réponse canal Pawn | *Can Character Step Up On* | Amort. linéaire | Amort. angulaire | Visibility | PhysicsBody | CCD | Masse |
|---|---|---|---|---|---|---|---|---|---|
| Au départ (posés dans le niveau) | Chiffon, Éponge, Serpillière | **Ignore** | **No** | **0,5** | **2,0** | Block | — | — | — |
| Après un lâcher (`Poser`) | Chiffon | Ignore | No | 0,5 | 2,0 | Block | Block | vrai | 0,2 kg |
| | Éponge | Ignore | No | 0,5 | 2,0 | Block | Block | vrai | 0,3 kg |
| | Serpillière | Ignore | No | 0,5 | 2,0 | Block | Block | vrai | 2,0 kg |

Collision `QueryAndPhysics` dans tous les cas ✅.

#### P3 — outil sous la capsule du joueur : ✅ corrigé
- **Repro A (pile)**, joueur en (0 ; 0), regard horizontal : G éponge, G chiffon, G serpillière (G injecté) → pile en x 70 (bas 210, 215, 218).
  1. **Pile laissée seule** : elle s'écroule. La serpillière roule vers le joueur (w jusqu'à 281 °/s, v ≤ 38 cm/s), passe **sous** la capsule (x 29,5 → 19,8 → 11,6 cm de l'axe du joueur) et **s'arrête** en ~45 s de jeu (position figée à x 11,6). Le chiffon s'arrête à x 52. **Joueur : (0 ; 0 ; 308,3), vitesse 0, pendant toute la durée.** Vitesse max d'un outil : **38 cm/s**.
  2. **Pile reconstruite puis traversée** en marchant (`IA_Move` plein régime, 600 cm/s) : le joueur passe à travers sans aucune perturbation (z constant 308,3), la pile n'est pas touchée par le joueur. Elle s'écroule ensuite d'elle-même : pointe serpillière **35 cm/s** (w 895 °/s, elle roule), chiffon **47 cm/s** ; tout est immobile **~15 s** plus tard (v ≤ 0,4 cm/s).
- **Repro B (joueur arrêté sur un outil)** :
  - téléporté **exactement sur** la serpillière (27 ; 1) : serpillière v ≤ 1,7 cm/s, position inchangée (26,9 ; 1,2) ; joueur immobile ✅ ;
  - téléporté sur l'éponge (70 ; 0) : éponge v 0 ✅ ;
  - **marche lente** (`IA_Move` 0,2 → 120 cm/s) depuis x −40 : le joueur s'arrête sur la serpillière (x 25,3), puis continue et s'arrête au-dessus de l'éponge (x 65,3). Serpillière v ≤ 2,2 cm/s, chiffon et éponge immobiles, **joueur jamais soulevé** (z 308,3 constant, pas de montée sur l'outil).
- **Ramassables après coup (F injecté)** : le chiffon (visé à 52 cm), puis la serpillière restée sous les pieds du joueur — il faut reculer de 55 cm pour la voir (au pitch −70, limite de la caméra, on ne voit pas sous soi : normal). Focus `BP_Outil_Serpillere` puis F → rangée dans la ceinture ✅. Tous les outils restent visibles (`IsVisible`), simulés, dans la maison.
- Aucune vitesse d'outil > 300 cm/s sur toute la session (max relevé 47 cm/s), aucun déplacement non commandé du joueur.
- **Observation O1 (non bloquante)** : après l'arrêt, le chiffon (0,2 kg, très plat) garde une micro-dérive (x +0,4 cm et yaw −0,6° en 45 s) et le moteur rapporte une vitesse figée (4,1 cm/s ; 120 °/s) qui ne correspond pas à son mouvement réel. Invisible à l'œil ; à surveiller si un jour on mesure « objet immobile » par sa vitesse.
- **Observation O2 (non bloquante)** : la pile écroulée met ~15 s à s'immobiliser (la serpillière, cylindre, roule) : bien mieux qu'avant (sans fin), mais pas instantané. L'empilement au lâcher (remarque C5) reste possible ; il ne pose plus de problème depuis que le joueur ignore les outils.

#### P2-bis — lâcher (rejoué rapidement) : ✅
| Outil | Regard | Résultat |
|---|---|---|
| Éponge | pitch −89 (limité à −70 par la caméra), cap 0 | (70 ; 0), bas 210,0, à plat, v 0,1 |
| Serpillière | pitch 0, cap 90 | (0 ; 69,9), **en travers**, bas 209,9, v 5 |
| Chiffon | pitch +60, cap 180 | (−70 ; 0), bas 210,0, à plat, v 0,4 |

- Joueur jamais déplacé (0 ; 0 ; 308,3).
- **Mur** : collé (joueur x 1615, écart ~1 cm) → **refus**, l'éponge reste en main, log `Lacher refuse : pas de place pour poser BP_Outil_Eponge ici (il reste en main).` ; à 30 cm (x 1586) → posée en x 1634,2, bas 0,0 (identique à la 2e re-vérification). Le test de place utilise le **profil** *PhysicsActor*, pas les réponses de l'outil : il détecte toujours le joueur ✅.

#### Non-régression
- **Grab + lancer** : caisse `BP_ObjetGrab_Test1` (200 ; −150) visée, `Grab` → outil en main rangé (1 → **−1**). `IA_Lancer` → `IsModeLancer` vrai. `IA_PuissanceLancer` +1 → **0,7**, −1 → **0,6** (un pas par cran). `ReleaseGrab` → caisse lancée à (732 ; 95 ; −704) cm/s, mode lancer terminé ✅ (même ordre de grandeur qu'avant).
- **Molette hors lancer** : +1 → emplacement 2, −1 → 0 ; `PuissanceLancer` reste 0,6 ✅.
- **Pull** sur `BP_ObjetPull_Test` avec l'éponge en main : `PhysicsHandle` tient le `StaticMesh` du cube, outil rangé (−1) ; `RelacherPull` → plus rien de tenu ✅.
- **Ceinture** : `LoguerEtat` → 3/4, 2,50 kg, 510 cm/s (base 600, −15 %) ✅.
- **Nettoyage filtré** sur `BP_TacheSang_1` (focus confirmé) : mains vides, E injecté 2 fois → intensité reste **1,0** ; éponge, E → **0,75** ✅.
- **Souillure + teinte** : log `Outil souille : BP_Outil_Eponge devient une preuve (type DA_TypePreuve_OutilSouille, origine Joueur, intensite 0.25)` ; `ListePreuves joueur` = 1 ; score **80,4 %** (4 preuves) ; MID `Color` = (0,7625 ; 0,675 ; 0,675) ✅, identiques aux QA précédentes.
- **Log** (session PIE, hors `LogPython`) : **aucun Warning ni Error**.
- Note de méthode : la 1re injection de G sur la serpillière n'a pas été prise (même artefact d'injection à 3 images/s qu'avant) ; la réinjection a marché.

#### Relecture code (`c45aa7a..HEAD -- Source`)
- `ReglerPhysiqueAuSol` (espace de noms anonyme dans `Outil.cpp`) : courte, commentée (quoi et pourquoi), pointeur vérifié, pas de Tick ni de debug, pas de doublon (Grep : aucune fonction équivalente). ✅
- Appelée au `BeginPlay` (outils posés dans le niveau) **et** dans `Poser`, avant `SetSimulatePhysics` : les valeurs sont bien appliquées dans les deux cas (lues en jeu). ✅
- Effet de bord assumé et documenté : le joueur ne pousse plus les outils. À garder en tête pour plus tard : **tout** Pawn ignorera les outils (futurs PNJ/inspecteur). Non bloquant aujourd'hui.
- Remarque mineure **C7** : les valeurs 0,5 / 2,0 sont en dur dans le `.cpp` ; si on veut les régler par outil plus tard, elles iraient dans `UToolDataAsset` (`EditAnywhere`). Pas nécessaire tant qu'un seul jeu de valeurs suffit (GDD §10.2).

#### Relecture documentation
- **D5** ✅ : `doc/notions.md` contient « Test de chevauchement (`OverlapBlockingTestByProfile`, *Box Overlap*) » avec le lien `agents/gameplay-cpp.md#notion-overlap-test`, et l'ancre `<a id="notion-overlap-test"></a>` est bien dans le journal.
- Entrée P3 du journal `gameplay-cpp` : explique quoi, comment, pourquoi ; donne pour chaque ligne l'équivalent manuel (*Collision Presets* Custom → Pawn = Ignore, *Can Character Step Up On*, *Linear/Angular Damping*) et un piège pédagogique. ✅
- Remarque mineure **D6** : la 2e notion ajoutée (« Réponse de collision par canal … amortissement ») recoupe deux notions déjà indexées (lignes 25 *Canaux de collision* et 98 *Collision personnalisée*) et son lien n'a pas d'ancre. Il suffirait de la réduire à « amortissement linéaire et angulaire » avec une ancre `notion-amortissement`. Non bloquant.

#### Procédure de validation pour le développeur
1. Lance le jeu. Ramasse les 3 outils (F), puis, sans bouger, pose-les **au même endroit** : 1 puis G, 2 puis G, 3 puis G. Attends 20 secondes : la pile tombe, peut rouler un peu, puis **tout s'arrête**. Tu ne dois **jamais** être poussé ni secoué.
2. Marche **à travers** les outils au sol, puis arrête-toi **dessus** : tu les traverses (c'est voulu : le joueur ignore les petits outils), rien ne s'envole, tu ne montes pas dessus.
3. Recule d'un pas, vise chaque outil : le prompt apparaît et F le reprend.
4. **Lâcher** : regarde tes pieds, droit devant, puis le plafond, et appuie sur G : l'outil se pose devant toi à ~70 cm (la serpillière en travers). Colle-toi à un mur et appuie sur G : l'outil **reste en main** et le message « Pas de place pour poser l'outil ici » s'affiche (pas vu par la QA).
5. **Caisse** : clic droit maintenu sur une caisse, clic gauche pour armer, un cran de molette → l'arc bouge d'un pas ; relâche → la caisse est lancée. Pull sur le gros cube : inchangé.
6. Si tout est bon : valide la tâche (merge par l'orchestrateur après ton accord).

---

### 2e re-vérification (HEAD `c45aa7a` + Live Coding) — 2026-12-09
**Verdict :** ❌ **Renvoyé à `gameplay-cpp`** pour **P3** (nouveau défaut) et **D5** (doc). R1 et P2-bis sont corrigés.

#### Conditions
- Branche `tache/T006-outils-inventaire`, HEAD `c45aa7a`. Je n'ai fait aucun commit, aucun changement de branche, aucune correction, et je n'ai enregistré aucun asset.
- Éditeur ouvert, MCP Unreal. Une session de PIE, lancée et arrêtée avec `editor_request_begin_play()` / `editor_request_end_play()`. Le jeu tournait à environ 3 images/s (fenêtre en arrière-plan).
- **Pendant le PIE**, je n'ai utilisé que :
  - les commandes `Nettoyeur.ListePreuves joueur` et `Nettoyeur.Score` ;
  - `set_control_rotation` et la téléportation du pawn (`set_actor_location`, une fois avec balayage, *sweep*, pour s'arrêter au contact d'un outil) ;
  - des fonctions de jeu (`Ramasser`, `SelectionnerEmplacement`, `LacherOutilEnMain`, `LoguerEtat`, `Grab`, `ReleaseGrab`, `Pull`, `RelacherPull`) et des getters ;
  - l'injection d'entrées, une par appel : `IA_Emplacement3`, `IA_LacherOutil` (G), `IA_Move`, `IA_Lancer`, `IA_PuissanceLancer` (±1), `IA_Essuyer` (E).
- Aucun delegate Python, aucun `set_editor_property`. Hors PIE : export T3D de `BP_FirstPersonCharacter` (lecture seule) et lecture binaire du `.uasset`.
- **État final** : `get_dirty_content_packages` = [] et `get_dirty_map_packages` = [] ; `git status` : seul `BP_FirstPersonCharacter.uasset` est modifié (par le développeur, R1).

#### Compilation
- Pas de recompilation de ma part. **Live Coding vérifié dans `Saved/Logs/Nettoyeur.log`** :
  - `InventaireComponent.cpp` modifié à 16:52:33 (heure locale), commit `c45aa7a` à 16:52:59 ;
  - `Starting Live Coding compile` à 16:55:09, `Reload/Re-instancing Complete: 1 package changed, 14 classes unchanged … 69 functions remapped`, puis **`Live coding succeeded`** à 16:55:20 (`UnrealEditor-Nettoyeur.patch_0`).
- Preuve que le patch tourne : le message `Lacher refuse : pas de place pour poser … ici (il reste en main).` (nouveau code) apparaît dans le log, et les distances de pose suivent la nouvelle formule.
- Rappel : Live Coding convient ici, car seul un corps de fonction a changé (aucun `.h`).

#### R1 — nœuds orphelins : ✅ corrigé (dans l'asset enregistré)
- Le log montre l'ouverture de `BP_FirstPersonCharacter` à 16:54:32 et son **enregistrement à 16:54:44** (`Saving Package`).
- **Fichier enregistré** (`Content/…/BP_FirstPersonCharacter.uasset`, 16:54:44) : **0** occurrence de `AjusterPuissanceLancer`. La version commitée (`HEAD`, extraite de LFS) en contient **1**. Le nœud est donc bien supprimé de ce qui sera commité.
- Les 8 nœuds *EnhancedInputAction* restants : Essuyer, Grab, Jump, Lancer, Look, MouseLook, Move, Pull. Aucun `IA_PuissanceLancer`.
- ⚠ Piège de méthode (pour les prochaines QA) : l'export T3D **en mémoire** liste encore `K2Node_CallFunction_10` et `K2Node_VariableGet_8`. Un nœud supprimé dans l'éditeur reste en mémoire tant que l'historique d'annulation (Ctrl+Z) le garde ; il n'est plus dans le graphe et n'est pas enregistré. C'est le fichier sur disque qui fait foi.

#### P2-bis — lâcher : ✅ corrigé
Sol de la maison : dessus à z = **210**. Capsule du joueur : rayon 34. Mesure : position, bas de la boîte, rotation et vitesse de l'outil, relues à l'appel suivant (≥ 1 image après le lâcher), et position du joueur.

| Outil (joueur en) | Pitch −89 | −70 | −45 | 0 | +60 |
|---|---|---|---|---|---|
| Éponge (0 ; 0) | 70 cm, bas 210,0, v 0 | idem | idem | idem (v 0,1) | idem (v 0,1) |
| Serpillière (−150 ; −150) | 70 cm, **en travers** (P90 Y90), bas 209,4–209,6, v ≤ 3 | idem | idem | idem (v 33 à la 1re image = chute de 2 cm, puis ≤ 5) | idem |
| Chiffon (−100 ; 150), cap 90° | 70 cm, bas 210,0, v 0,3–0,4 | idem | idem | idem | idem |

- Dans les 15 cas : outil visible (`IsVisible` vrai), physique active, **re-ramassé** à chaque fois, joueur **déplacé de 0,0 cm**. La serpillière bascule ensuite doucement sur son flanc (rotation 68–77°, elle n'est pas un pavé) et reste à 69 cm.
- **G par l'entrée réelle** (`IA_Emplacement3` puis `IA_LacherOutil`), pitch −80 : serpillière posée à 70 cm, en travers, bas 210,0.
- **Mur** (`StaticMeshActor_68`, face à x = 1650,2, sol extérieur z = 0) :

  | Cas | Résultat |
  |---|---|
  | Écart capsule–mur **30 cm** (joueur x 1586), éponge | posée à x 1634,2 (48 cm du joueur, 10 cm du mur), bas 0,0, v 0 ✅ |
  | 30 cm, serpillière | posée à x 1638,2, en travers, puis bas −0,3, v ≤ 5 ✅ |
  | 30 cm, chiffon | 1er essai : **refusé** (la serpillière occupait la place) ; après l'avoir ramassée : posé à x 1630,2 ✅ |
  | Écart **80 cm** (joueur x 1536), les 3 outils | posés à 70 cm, sur le sol, v ≤ 6 ✅ |
  | **Collé au mur** (écart 1 cm, joueur x 1615), éponge puis serpillière | **refus propre** : l'outil reste en main (`GetOutilEnMain` inchangé), log `Display` `Lacher refuse : pas de place pour poser BP_Outil_Eponge ici (il reste en main).` ✅ |

- **Le message à l'écran** (« Pas de place pour poser l'outil ici ») n'a pas pu être vu : je ne branche pas de delegate et la capture ne montre que la vue de l'éditeur. → à vérifier par le développeur (procédure, point 2.4).
- **Deux lâchers au même endroit** : éponge puis chiffon → le chiffon se pose **sur** l'éponge (bas 215 = dessus de l'éponge), pas d'imbrication ✅. Avec la serpillière en 3e, voir P3.
- **Marcher sur un outil** : en passant (`IA_Move` injecté), le joueur enjambe la serpillière couchée sans problème (125 cm parcourus, outil déplacé de 3 cm) ✅.

#### P3 — un outil sous le bord de la capsule part en vrille et secoue le joueur : ❌ (nouveau, bloquant)
- **Repro A (pile)**, joueur en (0 ; 0), regard horizontal : G éponge, puis G chiffon, puis G serpillière, au même endroit.
  1. Le code empile : chiffon sur l'éponge, serpillière sur le chiffon (z 220). La pile tient quelques images.
  2. La pile s'écroule. La serpillière (cylindre couché) **tourne sur elle-même sans s'arrêter** (vitesse ~48 cm/s pendant plus de 10 images) et roule vers le joueur. Le chiffon tourne sur sa tranche comme une pièce.
  3. Quand la serpillière arrive **sous le bord de la capsule** (17–23 cm de l'axe du joueur), sa vitesse passe à **2 282 puis 2 588 cm/s**. Le joueur est secoué (z 308 → 292 → 332). La serpillière est projetée à z 368, puis jusqu'en (157 ; 795), **hors de la maison** ; le chiffon atteint **7 936 cm/s**.
  - Reproduit **2 fois**. La 1re fois, le joueur a été **déplacé de 5,4 m** (de (0 ; 0) à (209 ; −496)), sans aucune entrée de ma part.
- **Repro B (joueur arrêté sur un outil)**, sans pile : serpillière posée par G, puis le joueur avance avec balayage et s'arrête au contact (x 43,8, outil à 12 cm de son axe) → serpillière à **447, 1 069, 1 658, 2 013 cm/s**, joueur soulevé à z 338 ; elle finit **à 6 m, hors de la maison**. Même chose avec l'éponge (x 49,7) : **3 480 cm/s** à l'image suivante (la même vitesse que l'éjection P2-bis).
- **Cause probable** :
  - le *Character Movement* pousse et appuie sur les objets physiques sous ses pieds (poids du joueur appliqué à la « base ») ; un outil de 0,2 à 2 kg, coincé entre le sol et une capsule de ~100 kg, est expulsé par le solveur ;
  - **amortissement angulaire = 0** sur les 3 outils (amortissement linéaire 0,01) : rien ne freine la rotation, la serpillière et le chiffon ne s'arrêtent pas et dérivent sous le joueur ;
  - le tracé vers le sol de `LacherOutilEnMain` touche l'outil déjà posé et **empile** (choix assumé ? ce n'est pas écrit dans la fiche), ce qui crée des piles instables.
- Ce défaut n'est **pas** introduit par `c45aa7a` (P2-bis est bien corrigé). Il vient de la physique des outils (T006). Mais il fait échouer « deux lâchers au même endroit, joueur non déplacé », et un joueur qui s'arrête sur une serpillière peut la perdre hors du niveau. Une éponge souillée perdue reste une preuve qui compte (R2).
- **Pistes, au choix de `gameplay-cpp`** (aucune n'est testée) :
  - donner un **amortissement angulaire** aux outils (ex. 1 à 2) et un peu d'amortissement linéaire ;
  - empêcher le joueur de « monter » sur un outil : `CanCharacterStepUpOn = ECB_No` sur `MeshOutil` ;
  - et/ou couper l'appui du joueur sur les petits objets : réponse du canal *Pawn* de l'outil, ou réglages *Physics Interaction* du *Character Movement* (`StandingDownwardForceScale`, `bEnablePhysicsInteraction`) ;
  - au lâcher, refuser de poser sur un autre outil (le tracé vers le sol touche un `AOutil` → place prise) au lieu d'empiler.

#### Non-régression (rapide)
- **Molette en lancer armé** : caisse `BP_ObjetGrab_Test1` saisie (`Grab`, l'outil en main passe de 2 à **−1**), `IA_Lancer` injecté → `IsModeLancer` vrai. `IA_PuissanceLancer` : 0,6 → **0,7** (+1) → **0,8** (+1) → **0,7** (−1). Un pas par cran ✅. `ReleaseGrab` lance la caisse (694 ; 0 ; −936) cm/s, le mode lancer se termine.
- **Hors lancer armé**, la molette change d'outil (0 → 2 → 1 → 2) ; `PuissanceLancer` ne bouge pas ✅.
- **Ceinture** : `LoguerEtat` → 3/4 emplacements, poids 2,50 kg, vitesse 510 cm/s (base 600) ✅.
- **Nettoyage filtré** sur `BP_TacheSang_1` (visée confirmée par `GetCurrentFocus`) : éponge → **1,0 → 0,75** ; mains vides → reste **0,75** ✅.
- **Souillure et teinte** : log `Outil souille : BP_Outil_Eponge devient une preuve (… intensite 0.25)`, `ListePreuves joueur` = 1, score **80,4 %**, MID `Color` = (0,7625 ; 0,675 ; 0,675) ✅.
- **Pull** sur `BP_ObjetPull_Test` avec l'éponge en main : tenu, outil rangé (0 → −1), `RelacherPull` lâche ✅.
- **Log** (session PIE, hors `LogPython`) : aucun Warning ni Error du jeu. Les 3 Warnings `… doit avoir 'Simulate Physics' activé si vous souhaitez GetMass` (16:01:01) viennent de **mon** appel `GetMass` sur des outils rangés : artefact de test.
- Note : un appui sur une touche d'emplacement déjà active **range** l'outil (bascule). C'est cohérent avec la fiche, mais à savoir en test.

#### Relecture code (`c644485..HEAD -- Source`)
- `LacherOutilEnMain` : lisible, commentée, pointeurs vérifiés (`Monde`, `MeshOutil`, `GetStaticMesh()`), pas de Tick ni de debug. ✅
  - Cap seul, distance mini `rayon + demi-longueur + 10`, serpillière Pitch 90 / Yaw + 90 : vérifié en jeu (en travers, 70 cm).
  - Mur : la trace part du centre du joueur à hauteur des yeux jusqu'au **bout** de l'outil, recul `DemiDevant + Marge` : vérifié (10 cm du mur).
  - Test de place : `Dist2D < rayon + demi-longueur` **ou** `OverlapBlockingTestByProfile(PhysicsActor)` avec la boîte réduite de 1 cm, joueur non ignoré. Le refus garde l'outil en main, log `Display` et message. ✅
  - `#include "Engine/CollisionProfile.h"` ajouté au bon endroit (ordre alphabétique). ✅
- Remarque **C5** : le tracé vers le sol (canal *Visibility*) touche aussi les outils déjà posés → empilement (voir P3).
- Remarque **C6** (mineure) : la boîte du test de place est celle du mesh (`GetBounds`), pas la collision simple. Pour un cylindre c'est un peu plus grand : prudent, donc acceptable.

#### Relecture documentation
- **D2** : ✅ **retiré**. Le test existe bien dans `ComposantNettoyage.cpp` (ligne 163, `FMath::IsNearlyEqual(Progression, ProgressionAvant)` → `return` avant `Souiller()`), et il existait déjà en `199bdda`. **Ma remarque D2 de la 1re QA était fausse** ; la phrase du journal est juste.
- **D3** : ✅ journal (« de la couleur d'origine du matériau (gris clair à 0,9) au rouge foncé ») et fiche corrigés. Détail : la fiche dit encore « le chiffon reste blanc » (il reste gris clair) ; c'est cosmétique.
- Entrée P2-bis du journal `gameplay-cpp` : explique quoi, comment et pourquoi, la notion de test de chevauchement, l'équivalent Blueprint (*Box Overlap Actors*) et le piège pédagogique. ✅
- **D5** ❌ : la notion « **test de chevauchement** (*overlap test*) » est expliquée dans le journal mais **n'est pas ajoutée à `doc/notions.md`** (CONVENTION). Il faut aussi une ancre `notion-…` dans le journal pour le lien.
- La fiche (statut, « Test du développeur ») est à jour pour R1 et P2-bis.

#### Procédure de validation pour le développeur (après correction de P3)
1. **Lâcher (G)** avec chaque outil (1, 2, 3 pour choisir) : regarde tes pieds, droit devant, puis le plafond, et appuie sur G. L'outil doit se poser **devant toi, à environ 70 cm, à plat**. La serpillière doit être **couchée en travers**. F doit la reprendre.
2. **Mur** :
   1. colle-toi à un mur et appuie sur G : l'outil **reste en main** ;
   2. le message « Pas de place pour poser l'outil ici » s'affiche dans la barre (je n'ai pas pu le voir) ;
   3. recule d'un pas (environ 30 cm) et appuie sur G : l'outil se pose entre toi et le mur.
3. **P3** :
   1. pose l'éponge, le chiffon puis la serpillière **au même endroit** sans bouger, et attends 10 secondes : rien ne doit tourner sans fin, ni partir vers toi, ni te pousser ;
   2. pose la serpillière, puis avance lentement jusqu'à avoir un pied dessus et arrête-toi : tu ne dois pas être secoué, et la serpillière ne doit pas s'envoler.
4. **Molette** : clic droit maintenu sur une caisse, clic gauche pour armer, un cran de molette → l'arc bouge d'**un** pas. Hors lancer, la molette change d'outil.

---

### Re-vérification (HEAD `c644485`) — 2026-12-09
**Verdict :** ❌ **Renvoyé à `gameplay-cpp`** (P2 seulement, sous une nouvelle forme : P2-bis). P1 est corrigé.

#### Conditions
- Branche `tache/T006-outils-inventaire`, HEAD `c644485`. Je n'ai fait aucun commit, aucun changement de branche, aucune correction, et je n'ai enregistré aucun asset.
- Éditeur ouvert, MCP Unreal. Une session de PIE, lancée et arrêtée avec `editor_request_begin_play()` / `editor_request_end_play()`. Le jeu tournait à environ 3 images/s (fenêtre en arrière-plan).
- **Pendant le PIE**, je n'ai utilisé que :
  - les commandes `Nettoyeur.TestDonnerOutil`, `Nettoyeur.Score` et `Nettoyeur.ListePreuves joueur` ;
  - `set_control_rotation` et la téléportation du pawn ;
  - des fonctions de jeu (`Ramasser`, `Grab`, `ReleaseGrab`, `Pull`, `RelacherPull`) et des getters ;
  - l'injection d'entrées (`inject_input_vector_for_action`, une par appel) : `IA_RamasserOutil`, `IA_LacherOutil`, `IA_Emplacement1..3`, `IA_Lancer`, `IA_PuissanceLancer` (±1), `IA_Essuyer`.
- Je n'ai utilisé aucun delegate Python et aucun `set_editor_property`.
- Hors PIE : export T3D de `BP_FirstPersonCharacter`, en lecture seule, vers le dossier temporaire.
- **État final** : `get_dirty_content_packages` = [] et `get_dirty_map_packages` = [].

#### Compilation
- Pas de recompilation de ma part. Celle de l'orchestrateur sur `797685c` a réussi (Build.bat, Succeeded).
- L'éditeur charge la nouvelle version : `BodyInstance.bUseCCD` est lu **vrai** sur les 3 outils en PIE.

#### P1 — molette en lancer armé : ✅ corrigé
- **Export T3D du graphe** :
  - aucune occurrence de `IA_PuissanceLancer`. Il reste 8 nœuds *EnhancedInputAction* : Essuyer, Grab, Jump, Lancer, Look, MouseLook, Move, Pull ;
  - ⚠ **remarque R1 (non bloquante)** : il reste **deux nœuds orphelins**, `K2Node_CallFunction_10` = **`AjusterPuissanceLancer`** (position 4960 ; −1600) et `K2Node_VariableGet_8` (*Interaction Component*, position 4592 ; −1456) :
    - `execute` et `then` ne sont reliés à rien, `ValeurMolette` vaut 0 ;
    - seule la broche *Target* est reliée, au Get ;
    - le nœud ne peut donc jamais s'exécuter : **aucun effet en jeu**, mais c'est un reste à supprimer (geste E.3, point 2).
- **En PIE**, caisse saisie (`Grab`) puis lancer armé avec `IA_Lancer` (`IsModeLancer` = vrai) :

  | Injection `IA_PuissanceLancer` | `PuissanceLancer` |
  |---|---|
  | départ | 0,6 |
  | +1 | **0,7** |
  | +1 | **0,8** |
  | −1 | **0,7** |

  Un cran donne exactement un pas de 0,1. L'outil en main ne change pas (index −1, il est rangé par le Grab).
- `ReleaseGrab` lance la caisse (vitesse (751 ; 0 ; −858) cm/s, vers le bas car je visais le sol), et le mode lancer se termine.
- **Hors lancer armé**, la molette change d'outil : −1 → emplacement 0, −1 → 1, +1 → 0. `PuissanceLancer` ne bouge pas.

#### P2 — outil lâché : ❌ corrigé pour le regard horizontal ou vers le haut, **pas pour le regard vers le bas** (P2-bis)
Sol de la maison : `StaticMeshActor_59`, une dalle de z 200 à **210**, de −350 à 350 en x et en y. Autour, le sol extérieur `Floor_0` est à z = 0. Capsule du joueur : rayon 34, demi-hauteur 96.

| # | Outil | Regard | Résultat (bas de l'outil, sol = 210) | |
|---|---|---|---|---|
| 1 | Éponge | horizontal (pitch 0) | posée à 70 cm, z 212,5, bas **210,0**, à plat, immobile ; re-ramassée par F injecté | ✅ |
| 2 | Éponge | bas (pitch −45) | posée à 49,5 cm, bas **210,0** ; re-ramassée | ✅ |
| 3 | Éponge | bas (pitch −60) | posée à 35 cm, bas **210,0** ; re-ramassée | ✅ |
| 4 | Serpillière | horizontal | **couchée** (Pitch 90), bas **210,0** ; elle roule ensuite d'environ 30 cm (y −100 → −70), comme C2 | ✅ |
| 5 | Chiffon | horizontal, près d'un mur (joueur à x 1590 sur le sol extérieur, mur `StaticMeshActor_67` à x 1667) | posé à x 1653,7, devant le mur, sur `Floor_0` (bas 0,0) | ✅ |
| 6 | Chiffon | haut (pitch +60) | posé à 35 cm, à plat, bas **210,0** | ✅ |
| 7 | Éponge | même point que le 6 | posée **sur** le chiffon (bas 212,0 = haut du chiffon) : empilée, pas imbriquée | ✅ |
| 8 | **Éponge** | **bas (pitch −70)**, joueur en (0 ; 0) | **éjectée** : 1 image après le lâcher, vitesse **3 477 cm/s**, elle part en l'air (z 457, puis 1 693), **sort de la maison et du sol** et tombe sans fin (z −17 000, puis −107 000). **Outil perdu.** Reproduit 2 fois, à l'identique. | ❌ |
| 9 | **Serpillière** | **bas (pitch −70)**, joueur en (−150 ; −150) | elle repart à 802 cm/s, le **joueur est poussé** (z 316, x −150 → −186), puis elle se coince **dans la dalle** : centre z 198,5, bornes 195,6 → 201,4 (sous le dessus du sol, 210), immobile. Visée depuis au-dessus : la visée touche le sol, **pas ramassable**. | ❌ |

- **Ce qui est corrigé** : la pose au sol par tracé vers le bas, la demi-hauteur lue sur le mesh (échelle de l'acteur = échelle du mesh racine, donc juste), la serpillière couchée et le CCD. Les chutes de 1,3 m de la première QA ne se produisent plus.
- **P2-bis — cause probable** : regard très bas, donc `Depot` = yeux + 70 cm × direction tombe à **~24 cm** à l'horizontale du centre du joueur.
  - L'outil est posé **contre ou dans la capsule**, au niveau des pieds. La serpillière couchée fait 1 m dans l'axe du regard : de −26 à +74 cm, elle traverse donc la capsule.
  - La physique sépare alors les deux corps violemment : dépénétration, plus la poussée du *Character Movement* sur les objets légers. L'éponge (0,3 kg) est catapultée.
  - Aucun tracé ne vérifie la place de l'outil : `LacherOutilEnMain` ignore le joueur (`AddIgnoredActor(Proprietaire)`) dans ses deux traces.
  - Ce défaut existait sans doute avant `797685c`, car l'ancien dépôt était aussi dans la capsule (à hauteur des yeux). La première QA n'avait testé que pitch 0 et −20.
- **Pistes, au choix de `gameplay-cpp`** :
  - imposer une **distance horizontale minimale** entre le joueur et le point de dépôt : rayon de la capsule + demi-étendue horizontale de l'outil + marge. Pour la serpillière couchée dans l'axe du regard, il faut ≥ 34 + 50 cm ; on peut aussi la coucher **en travers** (Yaw + 90) ;
  - et/ou vérifier la place libre par un **balayage de la boîte de l'outil** (`SweepSingleByChannel` / `OverlapBlockingTestByChannel` avec la forme de l'outil) contre le pawn et le décor, et reculer ou avancer le point si ça bloque.
- **Remarque R2** : un outil tombé hors du niveau n'est jamais détruit (KillZ inactif, z −107 000 et ça continue). Une éponge souillée perdue ainsi resterait une preuve qui compte dans le score. C'est hors périmètre T006 ; je le note pour une tâche future (fond de carte ou KillZ).

#### Non-régression (rapide)
- **Ramasser** : par fonction et par F injecté. Note : 2 injections F n'ont rien fait parce que la visée n'était pas encore mise à jour après mon `set_control_rotation` dans la même image (artefact de test à 3 images/s). La réinjection a marché.
- **Ceinture** : emplacements et poids conformes (`1/4 | 0.30 kg | 589,2 cm/s`).
- **Nettoyage filtré**, sur `BP_TacheSang_1` :
  - mains vides : E injecté → intensité reste **1,0** ;
  - éponge : **1,0 → 0,75**.
- **Souillure et teinte** :
  - log `Outil souille : BP_Outil_Eponge1 devient une preuve (… intensite 0.25)` ;
  - `ListePreuves joueur` = 1 preuve ;
  - score **80,4 %** (attendu) ;
  - MID `Color` = (0,7625 ; 0,675 ; 0,675), identique à la première QA.
- **Grab, lancer et Pull** :
  - Grab range l'outil en main (0 → −1) ;
  - lancer armé puis lancer : OK ;
  - `Pull` sur `BP_ObjetPull_Test` avec l'éponge en main : tenu, outil rangé (−1). `RelacherPull` lâche l'objet.
- **Log** (session PIE complète, filtré sur `LogOutils`, `LogPreuves` et Warning/Error hors `LogPython`) : **aucun Warning ni Error du jeu**.

#### Relecture code (`199bdda..HEAD -- Source`)
- `Outil.cpp` : une ligne, `BodyInstance.bUseCCD = true`, bien commentée. ✅
- `InventaireComponent.cpp` :
  - code lisible, pointeurs vérifiés (`MeshOutil && GetStaticMesh()`, `GetWorld()`) ;
  - la pose au sol est faite après la trace du mur ;
  - la demi-hauteur `Demi.X` en position couchée est juste pour un Pitch 90 ;
  - pas de Tick ni de debug.
  - Ce qui manque : la vérification de place libre (P2-bis).
  - **C4 (mineur)** : les deux includes ajoutés sont placés avant `Camera/CameraComponent.h`, hors de l'ordre alphabétique du bloc. C'est cosmétique.
  - Si le tracé vers le bas ne touche rien (vide sous le point, plus de 5 m), l'outil garde l'ancien comportement, une chute libre. C'est acceptable.

#### Relecture documentation (D1–D4)
- **D1** ✅ : la note de mise à jour de l'orchestrateur est présente au §7.
- **D2** ❌ : **non corrigé**. Le journal `gameplay-cpp`, ligne 95, dit toujours « Si la progression a changé **et** … ».
- **D3** ~ : une remarque « gris à 0,9 » a été ajoutée, mais la phrase juste en dessous dit toujours « du blanc au rouge foncé ». Même chose dans la fiche, section « Test du développeur ».
- **D4** ✅ : la fiche est corrigée. Le message du commit `403d75b` reste faux, mais l'historique ne se réécrit pas (CLAUDE.md §8) ; la fiche le signale.
  - Mais la fiche dit encore que P1 est « à refaire » alors que `c644485` l'a fait. Il faudra la mettre à jour à la reprise.
- L'entrée P2 du journal (correction orchestrateur) :
  - explique le CCD et le tracé, donne l'équivalent manuel (*Use CCD*) et le piège pédagogique ;
  - la notion CCD est déjà dans `doc/notions.md` (ligne 86). ✅

#### Procédure de validation pour le développeur (après la correction de P2-bis)
1. **Molette (P1)**
   1. Ouvre `BP_FirstPersonCharacter` → Event Graph → `Ctrl+F` « Ajuster Puissance Lancer ». Supprime le nœud orphelin et son *Get Interaction Component* s'il ne sert qu'à lui (R1). Compile, puis enregistre.
   2. En jeu : clic droit maintenu sur une caisse, clic gauche pour armer, **un** cran de molette → l'arc bouge d'un seul pas.
   3. Hors lancer, la molette change d'outil.
2. **Lâcher (P2)**, avec l'éponge, puis la serpillière, puis le chiffon. Pour chacun, appuie sur G :
   1. en regardant droit devant ;
   2. en regardant **tes pieds** (vers le bas au maximum) ;
   3. en regardant le plafond ;
   4. face à un mur, à 30 cm.

   À chaque fois, l'outil doit rester **visible, posé sur le sol, près de toi**, et F doit le reprendre. Aucun outil ne doit s'envoler ni disparaître dans le sol, et tu ne dois pas être poussé.

---

### Première vérification (HEAD `199bdda`)
**Verdict :** ❌ **Renvoyé.**
- **P1 (bloquant)** : renvoyé au **développeur**, par l'orchestrateur ou `editeur-contenu`. C'est le geste E.3.
- **P2 (à corriger)** : renvoyé à **`gameplay-cpp`**.
- Tout le reste est conforme, y compris la teinte.

### Conditions
- Branche `tache/T006-outils-inventaire`, commit `199bdda`. Je n'ai fait aucun commit, aucun changement de branche et aucune correction.
- Éditeur ouvert, MCP Unreal. Le PIE est lancé et arrêté avec `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()`. J'ai fait 2 sessions de PIE. La fenêtre était en arrière-plan, donc le jeu tournait à environ **3 images/s**.
- **Pendant le PIE**, je n'ai utilisé que :
  - les commandes `Nettoyeur.Inventaire`, `Nettoyeur.TestDonnerOutil`, `Nettoyeur.Score` et `Nettoyeur.ListePreuves joueur` ;
  - `set_control_rotation` et la téléportation du pawn ;
  - des appels de fonctions de jeu : `Grab`, `ReleaseGrab`, `Pull`, `RelacherPull`, `EstOutilCompatible`, `DecrireOutilsRequis`. Je n'ai fait que lire les getters ;
  - l'injection d'entrées dans le vrai chemin des touches (`EnhancedInputLocalPlayerSubsystem.inject_input_vector_for_action`, une injection par appel) : `IA_RamasserOutil`, `IA_LacherOutil`, `IA_Emplacement1..4`, `IA_PuissanceLancer` (±1), `IA_Lancer`, `IA_Essuyer`.
- Je n'ai utilisé aucun delegate Python et aucun `set_editor_property`.
- Hors PIE, une seule action : l'export T3D de `BP_FirstPersonCharacter`, en lecture seule, vers le dossier temporaire.
- **État final** : `get_dirty_content_packages` = [] et `get_dirty_map_packages` = [] ; `git status` ne montre que mes deux fichiers de doc.

### Compilation
- Pas de recompilation de ma part. Le C++ n'a pas changé depuis `199bdda`, que l'orchestrateur a compilé avec Build.bat (Succeeded, 0 erreur, 0 avertissement).
- L'éditeur charge bien les classes `Outil`, `InventaireComponent`, `WidgetCeinture` et `ToolDataAsset`.

### Critères d'acceptation
Niveau réel : 2 taches de Sang (gravité 2) et l'empreinte (gravité 7), soit un total de 11. La vitesse de base V0 vaut 600.

- [x] **Q1 — Lancement**
  - `Inventaire : 0/4 | En main = rien | Poids = 0.00 kg | Vitesse = 600.0 cm/s`.
  - `WBP_Ceinture_C_0` est à l'écran. `BoiteCases`, `TextePoids` et `TexteMessage` sont tous trois liés (non nuls en PIE) : le Concepteur est donc bien rempli.
  - La barre a 4 cases et affiche `Poids : 0,0 kg`.
- [x] **Q2 — Ramasser (F)**
  - Le prompt affiche `F : Ramasser (Éponge)`, puis `(Serpillière)`, puis `(Chiffon)`.
  - Le log donne : `Outil ramasse : ... dans l'emplacement 1`, puis 2, puis 3.
  - À 3 outils : `3/4 | Poids = 2.50 kg | Vitesse = 510.0 cm/s (reduction 15.0 %)`. `MaxWalkSpeed` lu = 510.
- [x] **Q3 — Choisir un outil**
  - Touche 1 : éponge `EN_MAIN`, visible devant la caméra (capture). La case 1 a le fond `CouleurCaseActive` (1 ; 0,75 ; 0,1), les autres le fond (0 ; 0 ; 0 ; 0,5).
  - Touche 2 : serpillière en main, éponge `RANGE` et cachée. Touche 2 une deuxième fois : mains vides (index −1).
  - Molette vers le bas, depuis les mains vides : 0 → 1 → 2 → 0 (en boucle). Puis vers le haut : → 2.
  - `PuissanceLancer` reste à 0,6 hors lancer.
  - Touche 4 (emplacement vide) : mains vides.
- [x] **Q4 — Lâcher (G)**
  - Le chiffon tombe environ 60 cm devant, avec sa physique (`SimulatePhysics` vrai, collision active, masse 0,2 kg).
  - Après le lâcher : `2.30 kg`, `517.2 cm/s`.
  - Contre un mur (mur à x = 1650,2) : l'éponge est posée à x = 1635,2, soit 15 cm avant le mur.
  - ⚠ Voir **P2** : un outil lâché peut traverser le sol.
- [x] **Q5 — Ceinture pleine**
  - Après 2 `TestDonnerOutil` : 4/4, `2.70 kg`.
  - En visant le chiffon au sol, le prompt affiche `Ceinture pleine : G pour lâcher l'outil en main`.
  - Touche F : `TexteMessage` passe en *HitTestInvisible* avec ce texte. Le log donne `Ramassage refuse : ceinture pleine (BP_Outil_Chiffon reste au sol)`, et l'outil reste `AU_SOL`.
- [x] **Q6 — Tout lâcher**
  - `0/4 | 0.00 kg | 600.0 cm/s`. La barre affiche `Poids : 0,0 kg`.
- [x] **Q7 — Nettoyage filtré**
  - Mains vides sur la tache : le prompt affiche `Il faut : Éponge ou Serpillière`, et E ne change rien (intensité 1,0).
  - Chiffon en main : même prompt, et E reste sans effet.
  - Éponge : le prompt affiche `E : Nettoyer (Éponge)`. Les essuyages donnent 1 → 0,75 → 0,5 → 0,25 → 0.
  - Serpillière sur l'autre tache : le prompt affiche `E : Nettoyer (Serpillière)`. Les essuyages donnent 1 → 0,5 → 0 (2 appuis).
  - Empreinte : je n'ai pas pu la viser. Le patch de 80 × 80 × 2 cm est presque entièrement caché sous `BP_ObjetPull_Test` (cube de T002, posé dessus), et la visée tombe sur le cube ou sur le sol. J'ai donc vérifié la règle par appel direct :
    - `DecrireOutilsRequis` = « Chiffon » ;
    - `EstOutilCompatible` : Chiffon vrai ; Éponge, Serpillière et mains vides faux.
    - Les taches : Éponge et Serpillière vrai, Chiffon et mains vides faux.
- [x] **Q8 — Outil souillé et score**
  - 1ᵉʳ essuyage à l'éponge : `Outil souille : BP_Outil_Eponge devient une preuve (type DA_TypePreuve_OutilSouille, origine Joueur, intensite 0.25)`.
  - `ListePreuves joueur` donne 1 preuve : `[3] BP_Outil_Eponge (Outil souillé) Famille=Sang Gravite=3.00 Intensite=0.25 Origine=Joueur`.
  - Scores : **80,4 → 82,1 → 83,9 → 85,7 %**. C'est exactement l'attendu.
  - `Nettoyeur.Inventaire` affiche `Souillure=1.00 <- en main`.
  - Un 5ᵉ appui sur la tache neutralisée ne salit pas davantage l'éponge.
  - Avec la serpillière en plus (0,50) : **67,6 %** = 100 × (7 + 3 + 1,5) / 17. Le score tient bien compte des deux outils souillés.
  - Lâcher puis ramasser la serpillière souillée : la preuve la suit (`Souillure=0.50`, même couleur).
  - Chiffon : aucune ligne `Outil souille`, et son matériau reste `BasicShapeMaterial`, non copié.
- [x] **Teinte (correction demandée par le développeur)** — paramètre `Color` du MID de l'éponge, relu avec `GetVectorParameterValue` :

  | Essuyages de sang | Couleur (R ; V ; B) |
  |---|---|
  | 0 | matériau partagé `BasicShapeMaterial`, pas de MID |
  | 1 | (0,762 ; 0,675 ; 0,675) |
  | 2 | (0,625 ; 0,450 ; 0,450) |
  | 4 | (0,350 ; 0,000 ; 0,000) = `CouleurSouillure` |

  - Ces valeurs correspondent à `Lerp(0,9 gris, rouge foncé, intensité)`. La couleur d'origine lue sur `BasicShapeMaterial` est un gris à 0,9, pas un blanc pur.
  - Serpillière : (0,762…) après 1 essuyage, (0,625…) après 2.
  - Chiffon et serpillière non souillés : `Material` partagé.
  - Un autre objet en `BasicShapeMaterial` (`StaticMeshActor_UAID_…1126980471`) garde le matériau partagé, non teinté.
- [ ] **Q9 / Q10 — Mains, objets et molette**
  - Ce qui est conforme :
    - Éponge en main, puis `Grab` sur la caisse : l'objet est tenu, et l'éponge est rangée (index −1).
    - Pendant le port, la touche 1 et la molette ne font rien.
    - Une fois la caisse lancée, la touche 1 reprend l'éponge.
    - `Pull` range aussi l'outil, et `RelacherPull` lâche l'objet.
    - Lancer armé avec `IA_Lancer`, puis lancer au relâchement : la caisse part (vitesse (594 ; −411 ; −23) cm/s).
  - **P1 — ÉCHEC.** En lancer armé, **un** cran de molette (`IA_PuissanceLancer` = +1, une seule injection) fait passer `PuissanceLancer` de **0,6 à 0,8**. Le cran inverse la ramène de 0,8 à 0,6. `PasMolette` vaut 0,1 : on a donc **deux pas par cran**. Hors lancer, la même injection ne change l'outil que d'**un** emplacement : il n'y a bien qu'une injection par appel.
- [x] **Q11 — Commandes**
  - Un mauvais chemin donne `Classe d'outil introuvable : /Game/Nettoyeur/Outils/BP_Inexistant.BP_Inexistant_C`.
  - Le texte de « Copier la référence » (`/Script/Engine.Blueprint'/Game/.../BP_Outil_Eponge'`) est accepté : l'éponge est ramassée.
  - Sans argument : message d'usage.
- [x] **Q12 — Log** : sur les 2 sessions, aucun Warning ni Error du jeu, sauf les deux Warnings **voulus** de Q11.
- [ ] **Touches AZERTY** : les mappings existent dans `IMC_Default` (`One`/`Ampersand`, `Two`/`E_AccentAigu`, `Three`/`Quote`, `Four`/`Apostrophe`, F, G). L'injection passe par l'action, pas par la touche physique : **c'est au développeur de le vérifier au clavier.**

### P1 — le bloc molette est toujours dans le graphe (preuve)
- J'ai exporté `BP_FirstPersonCharacter` en T3D, en lecture seule. Le graphe **EventGraph** contient toujours :
  - `K2Node_EnhancedInputAction_8` (InputAction = `IA_PuissanceLancer`, position 4528 ; −1616). Sa sortie **Triggered** et son **ActionValue** sont reliées à `K2Node_CallFunction_10` ;
  - `K2Node_CallFunction_10` = **`AjusterPuissanceLancer`** (InteractionComponent, position 4960 ; −1600). Sa cible vient de `K2Node_VariableGet_8` (*Interaction Component*).
- Le package n'était pas marqué modifié : c'est bien la version enregistrée qui est chargée.
- Le commit `403d75b` (« retirer le bloc molette du graphe ») a modifié cet asset (fichier enregistré à 15:19), mais **le bloc est resté**. Il est possible qu'autre chose ait été supprimé ou que la suppression n'ait pas été enregistrée.
- Conséquence : la molette est liée deux fois, par le C++ (`UtiliserMolette`, D022) **et** par le graphe.
- **Correction** : refaire la procédure E.3 de la fiche, recompiler, enregistrer, puis rejouer Q10.

### P2 — un outil lâché peut traverser le sol (à corriger, `gameplay-cpp`)
- **Reproduction** :
  1. Prendre l'éponge en main et regarder à l'horizontale ou un peu vers le bas (pitch −20).
  2. Appuyer sur G.
  3. L'outil est posé à 70 cm devant les yeux et tombe d'environ 1,3 m.
- **Observé, 2 fois sur 3 lâchers d'éponge** : l'éponge s'arrête à z ≈ 197,6, avec ses bornes entre 194,4 et 200,8. Or le sol (`StaticMeshActor_59`) va de 200 à 210 :
  - l'éponge est **dans** la dalle, invisible ;
  - la visée touche le sol, et l'éponge n'est plus ramassable ;
  - **l'outil est perdu**, alors que sa preuve de souillure continue de compter dans le score.
- La 1ʳᵉ fois, 4 outils avaient été lâchés au même endroit. La 2ᵉ fois, l'éponge était lâchée seule.
- **Cause probable** :
  - l'éponge (5 cm d'épaisseur) arrive à environ 5 m/s ;
  - le pas de physique est plafonné à 1/30 s à basse cadence : l'éponge descend d'environ 17 cm par pas, plus que l'épaisseur de la dalle ;
  - le mesh n'a pas de CCD (détection de collision continue).
- **Pistes, au choix de `gameplay-cpp`** :
  - activer le CCD sur `MeshOutil` (`BodyInstance.bUseCCD`) ;
  - et/ou poser l'outil près du sol (trace vers le bas depuis le point de dépôt) plutôt qu'à hauteur des yeux.
- À 60 images/s, chez le développeur, le problème ne s'est pas vu. Il reste réel sur une machine lente ou pendant un ralentissement, et une éponge perdue bloque le nettoyage du sang si la serpillière l'est aussi.

### Non-régression
- Grab, lancer armé puis relâché (D019) et Pull / RelacherPull fonctionnent.
- L'essuyage d'une tache se fait en 4 appuis avec l'éponge, comme à mains nues en T004.
- Le score du niveau intact est à 100 % (total 11).
- La molette **hors** lancer ne touche plus la puissance (0,6 inchangé).
- La seule régression est P1.

### Cas limites testés
- F sans cible ou sur le sol : rien.
- F sur un outil avec la ceinture pleine : refus et message.
- Touche d'un emplacement vide : mains vides. Même touche deux fois : mains vides.
- Changer d'outil en portant un objet : refusé.
- Lâcher contre un mur : l'outil est posé 15 cm avant le mur.
- Appui E sur une tache déjà neutralisée : rien, et l'outil ne se salit pas.
- Lâcher puis ramasser un outil souillé : la souillure est conservée.
- `TestDonnerOutil` avec un mauvais chemin, sans argument, ou avec le format « Copier la référence » : tous gérés.

### Relecture code
- **Points conformes**
  - Aucun Tick (`bCanEverTick = false` sur `AOutil` et `UInventaireComponent`). Le message de la ceinture passe par une minuterie.
  - Les pointeurs sont vérifiés partout (`IsValid`, `OublierOutilsDetruits`).
  - Les abonnements sont retirés en `EndPlay` / `NativeDestruct`.
  - `AddUniqueDynamic` est utilisé partout.
  - **D021 / D022 respectées** :
    - entrées liées en C++ ;
    - aiguillage `UtiliserMolette` unique, avec `AjusterPuissanceLancer` inchangée ;
    - preuve ajoutée comme composant de l'outil ;
    - `Ramasser` ajouté à la fin de l'enum ;
    - règle `EstOutilCompatible` partagée entre la touche E et le prompt (pas de doublon).
  - Séparation état / apparence (GDD §5.2) : la teinte ne fait que lire `Intensite`. Le MID est créé une seule fois, et le matériau partagé reste intact.
- **C1 (lié à P2)** : `LacherOutilEnMain` ne tient pas compte de la taille de l'outil.
  - Le trace est une ligne sur Visibility, pas un balayage de la forme de l'outil.
  - La rotation ne garde que le cap : la serpillière (cylindre de 1 m) est donc posée **debout** et le reste. Constaté : elle tient debout sur le sol, entre z 212 et 312.
  - Plusieurs outils lâchés au même point se chevauchent.
- **C2 (cosmétique)** : la serpillière posée couchée (Pitch 90) roule au début de la partie (y : 1,3 → 38 cm).
- **C3 (déjà signalé par l'agent)** : `MaxWalkSpeed` est écrit par la ceinture seule. Il faudra une formule commune si une autre mécanique de vitesse arrive.

### Relecture documentation
- Le journal `gameplay-cpp` (T006 et l'ajout teinte) et le journal `editeur-contenu` ont toutes leurs sections.
- Les choix sont justifiés, les gestes éditeur sont écrits comme un humain les ferait, et une table de correspondance MCP → gestes est fournie.
- Les pièges sont signalés pour le fil pédagogique.
- Les notions nouvelles sont ajoutées à `doc/notions.md` (entrées C++, attacher un acteur, Character Movement, minuterie, widgets en C++, `_C`, `FText::Format`, dépendances de module, touches AZERTY). MID et Lerp renvoient aux ancres existantes.
- Remarques mineures :
  - **D1** — Journal `gameplay-cpp` T006, §5 : il dit encore « non compilé / non testé ». Il n'y a pas de note de mise à jour de l'orchestrateur comme pour T005.
  - **D2** — Journal `gameplay-cpp` §2.4, point 4 : il dit « si la progression a changé ». Le code ne le teste pas : c'est `PeutEtreEssuyee`, vérifié avant, qui garantit le même comportement. Il faut corriger la phrase.
  - **D3** — Ajout « teinte » : il dit « du blanc au rouge foncé ». En réalité la couleur part d'un gris à 0,9, la valeur `Color` de `BasicShapeMaterial`.
  - **D4** — Le message du commit `403d75b` et la section « Test du développeur » de la fiche disent le bloc molette retiré, ce qui est faux (P1). Il faut corriger après la reprise.

### Procédure de validation pour le développeur
À faire **après** la correction de P1 et P2. Elle porte sur ce que tu n'as pas encore vu.

1. **Molette en lancer armé (P1)**
   1. Ouvre `BP_FirstPersonCharacter`, onglet **Event Graph**.
   2. Fais `Ctrl+F`, tape `IA_PuissanceLancer` : la recherche ne doit plus rien trouver dans l'Event Graph.
   3. Lance Play. Maintiens le **clic droit** sur une caisse, fais un **clic gauche** pour armer, puis donne **un** cran de molette.
   4. Tape `Nettoyeur.Inventaire` (pour le contexte), puis regarde l'arc : il doit bouger d'un seul pas. Pour une mesure exacte, la variable *Puissance Lancer* doit passer de 0,6 à 0,7 (Détails de l'*Interaction Component* pendant le Play, ou demande la QA).
2. **Teinte**
   1. Ramasse l'éponge (F), touche 1, puis essuie une tache de sang (E).
   2. À chaque appui, l'éponge devant la caméra doit rougir un peu plus. Au 4ᵉ appui, elle est rouge foncé.
   3. Le chiffon et les caisses grises ne changent pas.
3. **Outil souillé dans la liste des preuves**
   1. Après l'étape 2, tape `Nettoyeur.ListePreuves joueur` dans la console.
   2. Tu dois voir une ligne `BP_Outil_Eponge (Outil souillé) ... Intensite=1.00 Origine=Joueur`.
   3. `Nettoyeur.Score` doit être plus bas qu'avant le premier essuyage (85,7 % au lieu de 100 % une fois la tache finie).
4. **Ceinture pleine**
   1. Ramasse les 3 outils, puis tape `Nettoyeur.TestDonnerOutil /Game/Nettoyeur/Outils/BP_Outil_Chiffon` pour remplir la 4ᵉ case.
   2. Lâche un outil (G), puis redonne un chiffon avec la même commande.
   3. Vise l'outil au sol : le prompt doit dire « Ceinture pleine : G pour lâcher l'outil en main ».
   4. Appuie sur F : un message orange s'affiche au-dessus de la barre environ 2,5 s, et l'outil reste au sol.
5. **Touches AZERTY** : touche **&** puis **é** (sans Maj) : l'outil de la case 1 puis celui de la case 2 doit passer en main.
6. **P2 (après la correction de `gameplay-cpp`)** : lâche l'éponge 5 fois de suite (G, puis F pour la reprendre) en regardant droit devant. Elle doit rester visible **sur** le sol à chaque fois.

---

## QA T005 — Types de preuve en données — 2026-12-09
**Verdict :** ✅ **Validé QA, avec trois remarques non bloquantes (R1 à R3) — en attente de validation humaine.**

### Conditions
- Branche `tache/T005-types-preuve`, commits `1885270` (C++) et `4298d21` (assets). Je n'ai fait aucun commit, aucun changement de branche et aucune correction.
- Éditeur ouvert, MCP Unreal. Le PIE est lancé et arrêté par `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()`. Il y a eu 3 sessions de PIE. La fenêtre était en arrière-plan, donc le jeu tournait à environ 3 images/s (`max tick rate 3`). Pour chaque mesure, j'ai relevé le numéro d'image (`get_frame_count`).
- **Pendant le PIE**, je n'ai utilisé que : les commandes console `Nettoyeur.*`, des appels de fonctions de jeu (`CreerPreuve`, `GetPreuvesDecouvertes`, `GetPreuvesCreeesParJoueur`, `GetPreuvesParEmplacement`, `GetScoreDetection`), `set_control_rotation`, la téléportation du pawn, et l'injection d'entrées dans le vrai graphe (`inject_input_vector_for_action` : *IA_Essuyer*, *IA_Grab*, *IA_Lancer*, *IA_Pull*). Aucun delegate Python, aucun `set_editor_property` en PIE.
- **Hors PIE**, j'ai fait deux modifications temporaires, sans rien sauvegarder :
  - `DA_TypePreuve_Sang` : Gravite Par Defaut passée de 2 à 4, puis remise à 2.
  - Deux acteurs du niveau, modifiés dans des transactions de l'éditeur (surcharge du cube, tache sans type), puis annulés trois fois (`TRANSACTION UNDO`, l'équivalent de Ctrl+Z). Après l'annulation, la liste des maps modifiées est vide.
- **État final** : `get_dirty_map_packages` = [] ; `get_dirty_content_packages` = [`DA_TypePreuve_Sang`]. Sa valeur est revenue à **2,0**, la même que sur le disque. Le rechargement sans sauvegarde a été **refusé** par l'éditeur (« les ressources modifiées ne peuvent être rechargées »), car le paquet est marqué modifié. **À signaler** : à la fermeture de l'éditeur, répondre « Ne pas enregistrer » pour ce DA (l'enregistrer n'aurait de toute façon aucun effet, sa valeur est identique). `git status` est propre.

### Compilation
Le C++ a été compilé par l'orchestrateur avec Build.bat, résultat Succeeded, 0 erreur et 0 avertissement (`1885270`). L'éditeur charge bien la nouvelle classe : les 3 DA sont de classe `EvidenceTypeDataAsset`. Le C++ n'a pas changé depuis.

### Valeurs attendues (niveau réel : 2 taches + le cube, total 11)
Score = 100 × Σ(Gravite × Intensite des preuves Active) / Σ(Gravite de toutes les preuves non Invalide). Les preuves neutralisées restent dans le total (règle T003/T004).
- Départ : (2 + 2 + 7) / 11 = **100 %**.
- Tache 1, quatre essuyages : (1,5+2+7)/11 = **95,5** ; 10/11 = **90,9** ; 9,5/11 = **86,4** ; 9/11 = **81,8 %**.
- Tache 2, quatre essuyages : 8,5/11 = **77,3** ; 8/11 = **72,7** ; 7,5/11 = **68,2** ; 7/11 = **63,6 %**.
- Cube (7), quatre essuyages : 5,25/11 = **47,7** ; 3,5/11 = **31,8** ; 1,75/11 = **15,9** ; **0 %**.
- Ensuite, création d'une TracePas (3) : 3/14 = **21,4 %**. Puis ses essuyages : 2,25/14 = **16,1** ; 1,5/14 = **10,7** ; 0,75/14 = **5,4** ; **0 %**.

### Critères d'acceptation
- [x] **Compilation sans erreur ni avertissement** : Build.bat Succeeded, 0/0 (orchestrateur, `1885270`).
- [x] **Score à 100 % au lancement, mêmes scores qu'en T004.** `Nettoyeur.ListePreuves` → `100.0 % (3 preuve(s)) | Total maximal = 11.00`. Les deux taches affichent `TypePreuve=DA_TypePreuve_Sang Gravite=2.00`, le cube `TypePreuve=DA_TypePreuve_Empreinte Gravite=7.00 Visibilite=UVSeulement`, et toutes les preuves `Origine=Crime Decouverte=non Emplacement=Scene`. J'ai fait les 12 essuyages par *IA_Essuyer*. Valeurs obtenues : 95,5 → 90,9 → 86,4 → 81,8 → 77,3 → 72,7 → 68,2 → 63,6 → 47,7 → 31,8 → 15,9 → **0,0 %**. C'est **exactement** le calcul ci-dessus. Chaque preuve passe à `Intensite=0.00 Etat=Neutralisee` et est cachée (`hidden=True`).
- [x] **Gravité, nom et visibilité viennent du DA ; changer `GraviteParDefaut` agit au lancement suivant.** Le cube s'appelle désormais « Empreinte digitale » (nom du DA), Famille Empreinte, visibilité UVSeulement. J'ai mis `DA_TypePreuve_Sang` à 4 hors PIE, puis relancé Play : les deux taches passent à `Gravite=4.00` et le total à **15.00**. Pendant ce temps, les acteurs du niveau gardaient `Gravite=2.0` stocké, sans avoir été touchés. J'ai remis le DA à 2.
- [x] **Surcharge par acteur, et preuve sans type.** Réglages faits hors PIE dans une transaction : sur le cube, Surcharger Gravite coché et Gravite = 5 ; sur la tache 1, Type Preuve vidé et Gravite = 1,5. Au Play : `[0] … TypePreuve=aucun Famille=Sang Gravite=1.50`, `[2] … TypePreuve=DA_TypePreuve_Empreinte … Gravite=5.00 (surchargee)`, total **8.50** (1,5 + 2 + 5). Décocher la surcharge dans l'éditeur remet bien la Gravite à **7.0** (par `PostEditChangeProperty`). Tout a été annulé ensuite.
- [x] **`TestCreerPreuve`.** `Nettoyeur.TestCreerPreuve /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas` donne `Preuve creee : BP_PreuveNettoyable_C_0 (type DA_TypePreuve_TracePas, origine Joueur)`, `21.4 % (4 preuve(s)) | Total maximal = 14.00`, `[3] … (Trace de pas) Famille=Empreinte Gravite=3.00 … Origine=Joueur`. L'acteur est posé au sol (z = 211, sol à 210) et garde l'échelle du Blueprint (0,8 / 0,8 / 0,02, donc `MultiplyWithRoot` marche). Je l'ai essuyé 4 fois : 16,1 → 10,7 → 5,4 → **0 %**, `Neutralisee`, caché. Cas d'erreur, tous sans crash et sans rien créer :
  - `…/DA_TypePreuve_Empreinte` → `Warning: CreerPreuve : le type DA_TypePreuve_Empreinte n'a pas de ClasseAApparaitre, rien n'est cree.`
  - `…/DA_Inexistant` → `Warning: Type de preuve introuvable : …/DA_Inexistant.DA_Inexistant`.
  - Sans argument → message d'usage.
  - Chemin d'un Blueprint qui n'est pas un DA (`…/BP_TacheSang`) → « introuvable ».
  - Le texte de **Copier la référence** (`/Script/Nettoyeur.EvidenceTypeDataAsset'/Game/…/DA_TypePreuve_TracePas.DA_TypePreuve_TracePas'`) fonctionne bien et crée la preuve.
  - En plus, par appel direct : `CreerPreuve(None, …)` → `Warning: … aucun type de preuve fourni` et retour `None`. `CreerPreuve(DA_TypePreuve_Sang, T, Support = BP_ObjetGrab_SansLancer, bCreeParJoueur = False)` → un `BP_TacheSang_C` est créé avec origine Crime et Gravite 2, il est attaché au support (`get_attach_parent_actor` = BP_ObjetGrab_SansLancer), et le score donne 5/19 = 26,3 % comme attendu.
- [x] **`TestDecouvrir` : une seule diffusion par preuve.**
  - `TestDecouvrir 0` → une seule ligne `Preuve decouverte : BP_TacheSang_1`, puis « 1 nouvelle(s) ».
  - `TestDecouvrir 0` une deuxième fois → « 0 nouvelle(s) », **aucune** nouvelle ligne `Preuve decouverte`.
  - `TestDecouvrir all` → exactement 5 lignes, une par preuve pas encore découverte, puis « 5 nouvelle(s) ».
  - `all` une deuxième fois → 0.
  - La ligne `Preuve decouverte` est écrite dans `NotifierPreuveDecouverte`, juste avant `OnPreuveDecouverte.Broadcast`, avec la même condition. Le nombre de lignes est donc égal au nombre de diffusions (vérifié sans aucun delegate Python).
  - `ListePreuves` montre `Decouverte=oui`. Le score reste à 26,3 %. `TestDecouvrir 99` → « Preuve introuvable ».
- [x] **Requêtes découvertes / joueur / emplacement.** Après `TestEmplacement 1 Contenant` et `TestEmplacement 3 Van` :
  - `ListePreuves Contenant` → seulement [1] ; `Van` → seulement [3] ; `Scene` → [0], [2], [4], [5] ; `Enterree` → 0.
  - `joueur` → [3] et [4], les deux TracePas créées ; `decouvertes` → les 6.
  - Les mêmes résultats sont obtenus par appel direct des fonctions `get_preuves_par_emplacement`, `get_preuves_creees_par_joueur` et `get_preuves_decouvertes`.
  - Un emplacement inconnu ou un filtre inconnu → message d'usage. Le score ne change pas.
- [x] **Grab, Pull, Lancer (D019), Essuyer inchangés ; log propre.** Voir Non-régression. Côté jeu, le log ne contient que les `Warning` voulus des cas d'erreur (LogPreuves). Les seules autres erreurs viennent de mes propres scripts Python (fautes d'attribut, `LogUtils: The Editor is currently in a play mode`, et la pile d'appels de la boîte de dialogue « rechargement refusé » en mode script).
- [x] **Journaux et notions conformes**, avec deux petites remarques de doc (R3).

### Non-régression
- **Essuyer** : 16 essuyages par *IA_Essuyer*, sur les 3 preuves du niveau et sur la preuve créée, avec les bons paliers 0,75 / 0,5 / 0,25 / 0 → `Neutralisee` + caché. Un essuyage sans cible valable (visée sur le sol `SM_Cylinder`, ou sur une preuve déjà cachée) ne change rien.
- **Pull** : *IA_Pull* maintenu en reculant → `BP_ObjetPull_Test` suit (x −20 → −511). Le relâcher le lâche. Comme le jeu tournait à 3 images/s et que je reculais de 200 cm par image, le cube est tombé hors de la plateforme : c'est un effet de mon test, limité au PIE.
- **Grab / Lancer D019** :
  - Clic droit maintenu (*IA_Grab* injecté) → `IsHoldingObject = True`.
  - *IA_Lancer* sur une image → `IsModeLancer = True`.
  - Relâcher le clic droit en mode armé → la caisse part vers l'avant (vitesse x = +465).
  - Second essai sans armer : relâcher → simple lâcher, la caisse n'est pas propulsée vers l'avant.
  - Aucun fichier de `Carry/`, `InteractionComponent`, `PreuveNettoyable` ou `WidgetInteraction` n'est modifié (`git diff 8d3c4f5..HEAD -- Source` ne touche que `Evidence/`).

### Cas limites testés
Type absent, type sans classe, chemin faux, chemin qui n'est pas un DA, sans argument, format « Copier la référence », double découverte, `all` deux fois, numéro de preuve inconnu, emplacement inconnu, filtre inconnu, essuyage sans cible, essuyage d'une preuve neutralisée, preuve créée attachée à un support, preuve créée avec origine Crime.

### Relecture code
- Conforme à la fiche et à D020 :
  - Le type est recopié au `BeginPlay`, **avant** `EnregistrerPreuve`.
  - La surcharge réutilise `Gravite`.
  - Sans type, la recopie est sautée.
  - `OnEvidenceChanged` est réutilisé pour la découverte et l'emplacement, et `OnPreuveDecouverte` est diffusé par le registre.
  - Le calcul du score n'a pas été modifié.
- Aucun Tick ni DrawDebug ajouté. `GetRegistre()` remplace trois copies du même code. `LireValeurEnum` reprend la boucle de `TestEtat` sans en changer le comportement. Toutes les commandes sont dans `#if !UE_BUILD_SHIPPING`.
- Pointeurs vérifiés : `Type`, `Classe`, `Monde`, `Acteur` après `SpawnActorDeferred` et après `FinishSpawning` (`IsValid`), `Support` (`IsValid` et différent de l'acteur), `Proprietaire` dans les logs. `ClasseAApparaitre.Get()` est testé, et une classe abstraite est refusée avant `SpawnActor`.
- `CreerPreuve` : le composant créé en C++ est réglé **avant** son `BeginPlay`, ce qui donne une seule inscription au registre, déjà avec les bonnes valeurs (observé : pas de valeur intermédiaire dans le log). Le cas d'un composant ajouté dans un Blueprint, ou sans composant, est traité (`AddInstanceComponent` + `RegisterComponent`) mais **non testé**, car aucun asset ne correspond à ce cas. C'est documenté comme limite connue.
- **R1 (remarque, non bloquante)** : `PostEditChangeProperty` recopie le type **dans l'éditeur**. Combinée à la propagation des valeurs par défaut d'un Blueprint, cette recopie a réécrit les anciennes valeurs propres du cube (Empreinte / 7 / « Empreinte (test) ») quand `BP_PreuveNettoyable` a reçu le type Sang. editeur-contenu l'a constaté (§4.4 de son journal). En jeu, il n'y a aucun effet : le `BeginPlay` fait foi. En revanche, si l'on vide ensuite Type Preuve, l'acteur garde les valeurs du type et non plus ses valeurs d'origine. Cela nuance la phrase de D020 « sans réécrire en silence les acteurs du niveau ». À garder en tête quand on posera beaucoup d'instances. Rien à corriger dans T005.
- **R2 (remarque, non bloquante)** : `TestCreerPreuve` vise un point à 150 cm devant le joueur. Mais le pivot de `BP_PreuveNettoyable` est **dans un coin** du plateau de 80 × 80 cm, donc la preuve apparaît décalée d'environ +40 cm en X et en Y locaux par rapport à ce point. Cela vient du pivot de l'asset, pas du code. C'est sans importance pour un test, mais à revoir en T011 (decals : pivot au centre).

### Relecture documentation
- `gameplay-cpp.md` (T005) : toutes les sections sont présentes. Le pourquoi est bien expliqué : recopie au BeginPlay plutôt qu'en OnRegister, `UPrimaryDataAsset`, choix des événements. 8 notions nouvelles, chacune avec son bloc et son entrée dans `notions.md` : Data Asset, `TSubclassOf`, `PostEditChangeProperty`, `EditCondition`, `FilterByPredicate`, apparition différée, composant ajouté à l'exécution, `LoadObject`. La procédure éditeur pour editeur-contenu est écrite comme un humain la ferait.
- `editeur-contenu.md` (T005) : les étapes A à E sont écrites comme des gestes, avec le tableau « appel MCP → geste manuel », la notion « propagation d'un défaut » ajoutée à `notions.md`, et la note sur le total 11.
- **R3 (doc, mineur)** :
  1. L'entrée T005 de `gameplay-cpp.md` dit encore « non compilé / non testé » (§5, §7). Il manque l'encart « Mise à jour orchestrateur » utilisé en T002b (compilé `1885270`, 0/0).
  2. La fiche indiquait « editeur-contenu … non commité », alors que c'est commité en `4298d21`. J'ai mis le statut à jour.
  3. La procédure QA de la fiche suppose un total de 9 ; la note d'editeur-contenu corrige à 11. La procédure développeur ci-dessous utilise 11.
- Non vérifié visuellement : la ligne de debug **à l'écran** (`Nettoyeur.AfficherScore 1`), parce que la capture du viewport n'inclut pas les messages à l'écran. Le code montre que l'écran et `Nettoyeur.Score` utilisent la même fonction `DecrirePreuve`, qui se termine par `Visibilite=… Origine=… Decouverte=…`. À regarder par le développeur (étape 8 ci-dessous).

### Procédure de validation pour le développeur
Play dans `Lvl_FirstPerson`, console (`²`), Output Log filtré sur **LogPreuves**.
1. `Nettoyeur.ListePreuves` → `100.0 % (3 preuve(s)) | Total maximal = 11.00` ; taches `TypePreuve=DA_TypePreuve_Sang Gravite=2.00`, cube « Empreinte digitale » `Gravite=7.00 Visibilite=UVSeulement`.
2. Essuie une tache 4 fois (E) puis `Nettoyeur.Score` → **81,8 %** (paliers 95,5 / 90,9 / 86,4 / 81,8). Fais pareil pour l'autre tache → **63,6 %**, puis le cube → **0 %**.
3. `Nettoyeur.TestCreerPreuve /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas` → un plateau apparaît devant toi, posé au sol, avec le log `origine Joueur` et un score de **21,4 %** (total 14). Essuie-le 4 fois → 0 %.
4. `Nettoyeur.TestCreerPreuve /Game/Nettoyeur/Preuves/Types/DA_TypePreuve_Empreinte` → Warning « n'a pas de ClasseAApparaitre », rien n'apparaît.
5. `Nettoyeur.TestDecouvrir 0` → une ligne `Preuve decouverte`, « 1 nouvelle(s) ». Retape la même commande → « 0 nouvelle(s) ». Puis `Nettoyeur.TestDecouvrir all`.
6. `Nettoyeur.TestEmplacement 1 Contenant` puis `Nettoyeur.ListePreuves Contenant` → seulement la preuve [1]. `Nettoyeur.ListePreuves joueur` → seulement la TracePas.
7. Hors Play : `DA_TypePreuve_Sang` → Gravite Par Defaut = 4 → Play → `Nettoyeur.ListePreuves` → taches à 4.00, total **15**. Remets 2 et enregistre (ou n'enregistre pas).
8. `Nettoyeur.AfficherScore 1` → chaque ligne à l'écran se termine par `Visibilite=… Origine=… Decouverte=…`.
9. Vérifie que Grab (clic droit maintenu), le lancer (clic gauche pour armer, puis relâcher le clic droit) et Pull (R) marchent comme avant.
10. À la fermeture de l'éditeur, si `DA_TypePreuve_Sang` est proposé à l'enregistrement : « Ne pas enregistrer » (reste de mon test, valeur identique à celle du disque).

---

## QA T002b — Lancer visé : trajectoire transparente et puissance à la molette — 2026-12-08 (mis à jour le 2026-12-09)
**Verdict en vigueur (contrôles D019, 2026-12-09) :** ✅ **Validé QA, avec une réserve — en attente de validation humaine.** E1 à E8 passent avec le vrai graphe et les vraies entrées. Réserve **RD19-1** : six nœuds orphelins restent dans le graphe. Ils n'ont aucun effet, mais la procédure demandait de les supprimer (étape 4). Détail dans « Contrôles D019 » ci-dessous. *(Le verdict D018 est remplacé, car D019 remplace D018.)*

### Contrôles D019 — 2026-12-09 (C++ `fa41bd9` inchangé + `IMC_Default`, `WBP_Interaction` et graphe modifiés, non commités)
**Verdict D019 :** ✅ **VALIDÉ QA avec une réserve (RD19-1, nœuds orphelins)**. Statut de la fiche : « En attente de validation humaine ».

#### Conditions
- **Compilation : aucune.** Le C++ n'a pas changé depuis `fa41bd9` : `git diff fa41bd9 -- Source` est vide. Il a été compilé et validé lors de la QA D018.
- L'éditeur était ouvert, la fenêtre **en arrière-plan** : environ **3 images/s** (delta 0,333 s). Pour chaque mesure, j'ai relevé le numéro d'image (`get_frame_count`). Une séquence n'est retenue que si ses numéros se suivent **sans trou**. Si une image passe sans injection, le bouton est considéré relâché. J'ai enchaîné plusieurs appels MCP dans un même message pour garder les images consécutives.
- **Entrées injectées dans le vrai graphe** (`EnhancedInputLocalPlayerSubsystem.inject_input_vector_for_action`, une injection par image) : *IA_Grab* (clic droit), *IA_Lancer* (clic gauche), *IA_PuissanceLancer*, *IA_Pull*, *IA_Jump*, *IA_Essuyer*. « Maintenir le clic droit » veut dire injecter *IA_Grab* à chaque image. Un « clic gauche bref » veut dire injecter *IA_Lancer* sur une seule image.
- Autres actions : `set_control_rotation`, téléportation du pawn (`set_actor_location`), un `add_movement_input` (déplacement pendant le Pull) et une commande `t.MaxFPS 1`, sans effet en arrière-plan et remise à 0. Lectures seules : `IsHoldingObject`, `IsModeLancer`, `GetCurrentFocus`, `PuissanceLancer`, nombre d'instances de `TrajectoireLancer`, bornes et vitesses des acteurs, `Intensite` et `Etat` de la preuve, texte du prompt. Aucun delegate, aucun `set_editor_property` en PIE, aucun asset modifié ni sauvegardé. Après l'arrêt du PIE, `get_dirty_content_packages` et `get_dirty_map_packages` sont vides.
- PIE lancé et arrêté par `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()`. Cinq sessions (la 5e pour le prompt de E1) : j'ai relancé le PIE chaque fois qu'un trou d'images avait lâché ou lancé la caisse hors de portée.

#### Assets modifiés par l'orchestrateur (lecture seule)
- `IMC_Default` : **IA_Grab ← RightMouseButton**, **IA_Lancer ← LeftMouseButton**, aucun déclencheur (*Trigger*). *IA_Grab* et *IA_Lancer* n'ont pas non plus de déclencheur dans l'Input Action : comportement « Down » implicite, donc *Started* une seule fois à l'appui. *IA_Pull* reste sur R, *IA_Essuyer* sur E, *IA_PuissanceLancer* sur la molette ✔.
- `WBP_Interaction`, Class Defaults → *Textes Interactions* : `Grab = "Clic droit (maintenir) : Porter"`, `Pull = "R (maintenir) : Tirer"`, `Wipe = "E : Nettoyer"` ✔.

#### Graphe de `BP_FirstPersonCharacter` (export T3D en lecture seule, fichier temporaire supprimé)
Aucun package n'était modifié en mémoire : l'export correspond bien à l'asset enregistré sur le disque. Liens réels :
```
IA_Grab            Started -> Grab ; Completed + Canceled -> ReleaseGrab        ✔ (Started, plus Triggered)
IA_Lancer          Started -> BasculerModeLancer ; rien sur Completed/Canceled   ✔
IA_Pull            Started -> Pull ; Completed + Canceled -> RelacherPull       ✔
IA_PuissanceLancer Triggered -> AjusterPuissanceLancer (ValeurMolette <- ActionValue) ✔
IA_Jump Started -> Jump ; IA_Essuyer Started -> TenterNettoyage                 ✔ (inchangés)
```
**Réserve RD19-1 — six nœuds orphelins** (aucun fil sur l'entrée d'exécution ni sur *Target*). Le développeur pensait ne plus en avoir. Ils sont **cachés sous des nœuds branchés**, aux mêmes coordonnées ou presque :

| Nœud orphelin | Position | Caché sous |
|---|---|---|
| *Release Grab* | (2544, −192) | *Relacher Pull* branché, **exactement à la même position** |
| *Action Principale* | (3296, −160) | *Grab* branché (3248, −96) |
| *Grab* | (3328, −176) | *Grab* branché (3248, −96) |
| *Basculer Mode Lancer* | (4160, −1280) | *Basculer Mode Lancer* branché (4128, −1264) |
| *Entrer Mode Lancer* | (4192, −1328) | même endroit |
| *Quitter Mode Lancer* | (4176, −1168) | même endroit |

Ces nœuds ne s'exécutent jamais, donc ils n'ont aucun effet en jeu. Mais un lecteur peut croire qu'un bloc appelle deux fonctions. **Correction (2 minutes)** : dans le graphe, faire glisser chaque nœud branché (*Relacher Pull*, *Grab*, *Basculer Mode Lancer*) de côté pour découvrir celui du dessous, sélectionner le nœud orphelin (il n'a aucun fil) et appuyer sur Suppr. Recommencer pour les six. Compile, Save. Aucun test à refaire : ces nœuds ne sont pas exécutés.

#### Tests E1 à E8 (vrai graphe, images consécutives)
- [x] **E1 — maintenir le clic droit sur la caisse de gauche : elle est portée, le prompt est masqué.** Images 35896 à 35909 avec *IA_Grab* injecté à chaque image : `hold=False` à 35896 (appui), puis `hold=True` sans interruption de 35897 à 35909. Il n'y a **plus d'alternance** saisi/lâché à chaque image : *Started* est bien branché. Prompt (5e session de PIE) : `TexteInteraction` est *Visible* à l'image 36807 (on vise la caisse sans la porter). Clic droit maintenu de 36833 à 36836 : `hold=True` de 36834 à 36837 et prompt **Hidden** pendant tout le port. Bouton relâché → `hold=False` à 36838.
- [x] **E2 — relâcher sans armer : la caisse est lâchée, pas lancée.** Caisse de droite portée, dernière injection d'*IA_Grab* à l'image 36246, aucune à 36247 → `hold=False` à 36248. Vitesse après le lâcher : (24,6 ; 39,1 ; 84,9) cm/s, donc une chute simple. Même résultat avec la caisse de gauche, sans armer (trou d'images à 35538 → 35554 : lâchée, glisse à moins de 100 cm/s).
- [x] **E3 — clic droit maintenu + clic gauche : l'arc apparaît, la molette agit.** *IA_Lancer* injecté sur la seule image 35898 → `lancer=True` à 35899, de 5 à 7 instances. Le mode **reste armé** après le relâchement du clic gauche (35899 et 35900), car rien n'est branché sur *Completed*. Armé de nouveau à 35902, puis un cran de molette à 35903 → **P passe de 0,60 à 0,70** à 35904, et l'arc compte 14 à 16 instances.
- [x] **E4 — relâcher le clic droit en mode armé : la caisse est lancée et retombe sur le disque (≤ 50 cm).** Essai mesuré à P 0,60, pitch −12°, yaw 0°, caisse stabilisée 8 images après l'armement :
  - disque relevé à 36119 : (463,9 ; 59,4 ; 201,3) ;
  - dernière injection d'*IA_Grab* à 36119, relâché à 36120 → `hold=False`, `lancer=False`, **0 instance** (arc effacé) à 36121 ;
  - vitesse au départ : (997,4 ; 0 ; −244,7), même direction que la caméra ;
  - centre de la caisse relevé à chaque image (36121 à 36130) : y reste à 59,6 (disque à 59,4), et le rebond a lieu entre 36129 et 36130 (vz passe de −505 à +119). En interpolant le moment où la sphère de prédiction (rayon ≈ 21 cm) touche le sol, j'obtiens x ≈ 432 contre 463,9 pour le disque, soit un **écart d'environ 32 cm** (≤ 50 ✔).
  - Deuxième essai, à P 0,70 : vitesse (1114,7 ; 0 ; −269,6), soit \|v\| = 1146,9 cm/s, exactement la valeur de la QA D018 pour les mêmes réglages. Je n'ai relevé que le pivot (un coin de la caisse), d'où une estimation de 40 cm environ, moins précise.
  - Remarque : l'écart est plus grand qu'en D018 (3 à 7 cm). À 3 images/s, la physique avance par pas fixes de 1/30 s et s'écarte un peu du calcul de prédiction. Il faudra revoir ce point au premier plan (procédure, étape 4).
- [x] **E5 — 2e clic gauche : le mode est désarmé, la caisse reste portée.** *IA_Lancer* à 35900 alors que le mode était armé → à 35901 `lancer=False`, 0 instance, **`hold=True`** (encore à 35902).
- [x] **E6 — caisse de droite (sans Launch) : le clic gauche est sans effet.** `BP_ObjetGrab_SansLancer` portée (`hold=True` dès 36240), *IA_Lancer* à 36241 → à 36242 `lancer=False`, 0 instance, toujours portée.
- [x] **E7 — R pendant le port : la caisse reste portée.** *IA_Pull* injecté sur la seule image 36243 (appui puis relâchement de R) pendant le port → `hold=True` à 36244, 36245 et 36246. *Relacher Pull* ne lâche pas un objet porté en Grab.
- [x] **E8 — prompt « Clic droit (maintenir) : Porter » en visant une caisse.** Focus sur `BP_ObjetGrab_Test1`, sans rien porter : le texte lu dans `TexteInteraction` est « Clic droit (maintenir) : Porter », visibilité *Visible* (image 35344).

#### Non-régression
- **Saut bloqué pendant le port** : *IA_Jump* injecté à 36245 avec la caisse portée → z reste à 308,28 et vz = 0 à 36246 ✔.
- **Pull** : `BP_ObjetPull_Test` tiré avec R maintenue (`hold=True` de 36336 à 36340), le cube suit (y 270 → 164). Un clic gauche (*IA_Lancer*) pendant le Pull ne fait rien (`lancer=False`) ✔.
- **Nettoyage** : quatre appuis sur *IA_Essuyer* (36439, 36441, 36443, 36445) sur `BP_PreuveNettoyable` font passer `Intensite` de 1,00 à 0,75, 0,50, 0,25, puis **0,00 avec `Etat = Neutralisee`** (36446). La preuve n'est alors plus ciblée. `Nettoyeur.Score` passe de **100,0 % à 36,4 %** (log), comme en T004 ✔.
- **Log du PIE** (5 sessions) : aucun Warning ni Error du jeu. Les seules lignes viennent de mes propres scripts (`LogPython`) et du réseau d'Epic (`LogHttp`).

#### Cas limites
- **Clic droit maintenu avant de viser une caisse, puis on vise** : rien n'est saisi tant qu'on ne relâche pas puis réappuie (images 35602 à 35609, `hold=False`). Il faut relâcher puis réappuyer pour saisir (35634 → 35635). C'est logique, puisque *Started* n'arrive qu'à l'appui.
- **Clic droit sur le sol** (focus `StaticMeshActor`) : rien ne se passe (36474 et 36475). **Clic gauche et molette sans rien porter** : rien, P reste à 0,60 (36459 et 36460).
- **Observation O1 (non bloquante, hors E1–E8) : un clic droit bref pendant un Pull lâche l'objet tiré.** R maintenue, *IA_Grab* injecté sur la seule image 36339 → à 36341 `hold=False` alors que R est toujours enfoncée. Cause : *Completed* d'*IA_Grab* → *Release Grab*, qui lâche tout objet tenu, même tiré en Pull. Le schéma d'origine (T002) se comportait déjà ainsi, et D019 ne dit rien de ce cas. **Au développeur de décider** si c'est acceptable. Sinon, il faudrait une petite fiche code (par exemple un `ReleaseGrab` qui ignore un objet tiré).
- **Observation O2 (artefact du test)** : à 3 images/s, une caisse saisie puis lâchée à l'image suivante peut être projetée très loin, car le Physics Handle la ramène vers le point de tenue au moment du lâcher (vu une fois : caisse sortie du niveau). À une cadence normale, ça ne devrait pas arriver, mais le développeur doit le vérifier (procédure, étape 2).
- **D13 (Alt+Tab)** : je ne peux pas le simuler. *Canceled* d'*IA_Grab* est relié à *Release Grab*, donc perdre le focus pendant le port lâche (ou lance, si le mode est armé) la caisse → **au développeur**.

#### Relecture
- **Code** : aucun changement depuis la QA D018. `ActionPrincipale`, `EntrerModeLancer` et `QuitterModeLancer` restent dans le C++ sans être branchées. D019 le documente, rien à redire.
- **Documentation** : D019 (`decisions.md`) et la section « Contrôles D019 » de la fiche contiennent la décision, les gestes manuels équivalents aux actions MCP de l'orchestrateur, la procédure de graphe avec le rappel *Started* / *Triggered*, et les tests E1 à E8 ✔. ⚠ Mineur : l'en-tête de la fiche (« Demande du développeur » + encadré D018) décrit encore les anciens contrôles. Un renvoi « remplacé par D019 » serait utile (à l'orchestrateur).

#### Procédure de validation pour le développeur
1. (Réserve RD19-1) Dans `BP_FirstPersonCharacter`, déplace *Relacher Pull*, le *Grab* du bloc IA_Grab et *Basculer Mode Lancer* pour découvrir les six nœuds orphelins listés plus haut, supprime-les, puis Compile et Save.
2. Play, éditeur **au premier plan**. Vise la caisse de gauche : le prompt affiche « Clic droit (maintenir) : Porter ». Maintiens le clic droit : la caisse est portée. Relâche-le : elle tombe devant toi, sans être projetée.
3. Maintiens le clic droit, puis fais un clic gauche : l'arc et le disque apparaissent et restent après le relâchement du clic gauche. La molette allonge ou raccourcit l'arc. Un 2e clic gauche efface l'arc et la caisse reste en main.
4. Arme de nouveau, vise un point au sol à 4 ou 5 m, puis relâche le clic droit : la caisse part et touche le sol sur le disque (à moins de 50 cm).
5. Caisse de droite : clic gauche pendant le port = pas d'arc. Pendant le port, appuie puis relâche R : la caisse reste en main. Espace : pas de saut.
6. Cube Pull : maintiens R, fais un clic droit bref → le cube est lâché (observation O1). Décide si ça te convient.
7. Mode armé, Alt+Tab puis retour : la caisse a été lâchée ou lancée, et rien ne reste « coincé » (D13).
8. Si tout est conforme, valide T002b (commit des trois assets et de la doc, puis merge).

**Verdict (après correction R1, commit `0b2fd89`) :** ✅ **Validé QA — en attente du développeur.** **R1 est levée** : avec l'objet décalé en bas à droite, l'arc et le disque sont visibles à −25° et à −8°, alors qu'ils étaient entièrement masqués avant. **R3 est levée** : le nœud *Launch* orphelin n'est plus dans le graphe. **R2 est en partie levée** : le temps moyen par image est le même dans le mode lancer et hors de ce mode (environ 21 contre 22 ms, éditeur au premier plan), mais je n'ai pas pu lire *Game*, *Draw* ni *GPU* dans `stat unit` : le développeur doit le faire. Le test **w** (décalage (0, 0, 0)) est laissé au développeur, car il oblige à modifier un asset (voir plus bas).

### Contrôles D018 — recontrôle du 2026-12-09 (`fa41bd9` + graphe enregistré par le développeur)
**Verdict D018 :** ❌ **ÉCHEC, renvoyé au développeur (graphe de `BP_FirstPersonCharacter`).** Le C++ est conforme : appelées directement, les fonctions D018 font ce que la fiche demande. Mais le **bloc *IA_Grab*** du graphe enregistré ne correspond pas à la procédure. Avec le vrai clic gauche, l'objet est **lâché dès qu'on relâche le bouton**, et il est **saisi puis lâché à chaque image** tant que le bouton reste enfoncé. Le bloc *IA_Lancer* et le bloc *IA_Pull* (avec **Relacher Pull**) sont conformes.

#### Conditions
- Le C++ de `fa41bd9` a été compilé par l'orchestrateur (Build.bat : Succeeded, 0 erreur, 0 avertissement). Je n'ai rien recompilé : aucune compilation de ma part.
- Éditeur ouvert. Le graphe a été lu **en lecture seule**, en exportant l'asset en T3D (`AssetExportTask`) dans mon dossier temporaire. J'ai supprimé le fichier ensuite. **Aucun package n'était modifié en mémoire** (`get_dirty_content_packages` vide) : l'export est donc bien l'asset enregistré sur le disque.
- PIE lancé par `editor_request_begin_play()`. La fenêtre de l'éditeur est restée **en arrière-plan** : le PIE tournait à environ **3 images/s** (delta 0,333 s). Une tentative de mise au premier plan n'a pas tenu. J'en ai profité : un appel MCP correspond à peu près à une image, et j'ai relevé le numéro d'image (`get_frame_count`) à chaque mesure pour vérifier que les images se suivaient.
- **Entrées injectées dans le vrai graphe** (`inject_input_vector_for_action`) : *IA_Grab*, *IA_Lancer*, *IA_Pull*, *IA_PuissanceLancer*, *IA_Jump*, *IA_Essuyer*. Pour « maintenir » un bouton, j'injecte à chaque image (`start_continuous_input_injection_for_action` refuse un `Vector` en Python). Si une image passe sans injection, le bouton est considéré relâché.
- Fonctions de jeu appelées directement pour isoler le C++ du graphe : `ActionPrincipale`, `EntrerModeLancer`, `QuitterModeLancer`. Lecture seule de `IsHoldingObject`, `IsModeLancer`, `GetCurrentFocus`, `PuissanceLancer`, du nombre d'instances de `TrajectoireLancer` et des positions et vitesses.
- Autres actions : `set_control_rotation` et téléportation du pawn. Aucun `set_editor_property` en PIE, aucun delegate, aucun asset modifié ni sauvegardé. Après l'arrêt : listes « dirty » vides, et `git status` montre seulement `BP_FirstPersonCharacter.uasset`, déjà modifié par le développeur avant ma session.

#### Problème bloquant — graphe *IA_Grab* (D16 en échec)
Extrait de l'export T3D (liens réels) :
```
IA_Grab   Triggered -> ActionPrincipale        (attendu : Started -> ActionPrincipale)
IA_Grab   Completed -> ReleaseGrab             (attendu : rien)
IA_Grab   Canceled  -> ReleaseGrab             (attendu : rien)
IA_Lancer Started -> EntrerModeLancer ; Completed + Canceled -> QuitterModeLancer   ✔
IA_Pull   Started -> Pull ; Completed + Canceled -> RelacherPull                    ✔
IA_PuissanceLancer Triggered -> AjusterPuissanceLancer (ValeurMolette <- ActionValue) ✔
```
- **Les étapes 1.1 et 1.4 de la procédure n'ont pas été appliquées comme écrit.** Le *Release Grab* relié à *Completed* et *Canceled* d'*IA_Grab* est toujours là. *Action Principale* est reliée à **Triggered** et non à **Started**.
- *IA_Grab* n'a aucun déclencheur (*Trigger*), ni dans l'Input Action ni dans `IMC_Default` : c'est le comportement « Down » implicite. **Triggered se déclenche donc à chaque image** tant que le bouton est enfoncé.
- **Preuves en jeu (numéros d'image consécutifs) :**
  - Clic bref (une seule image injectée) : image 463, `hold=True` ; image 464, `hold=False`. L'objet est lâché par *Completed* → *Release Grab*.
  - Bouton maintenu 4 images : images 559 à 562, `hold` vaut True, False, True, False. L'objet est saisi puis lâché à chaque image, puis lâché au relâchement.
  - Pendant un Pull (R maintenue), un clic gauche bref : à l'image 18213, l'objet tiré est **lâché** alors que R est toujours enfoncée. C'est *Completed* d'*IA_Grab* qui appelle *Release Grab*. D9 échoue donc aussi par le graphe.
- **Nœuds orphelins** (sans aucun fil) restés dans le graphe : un *Grab* (vers (3328, −176)), un *Release Grab* (ancien bloc Pull, vers (2544, −192)) et un *Basculer Mode Lancer* (vers (4160, −1280)). Ils sont sans effet, mais il faut les supprimer pour la lisibilité.
- **Correction demandée au développeur** (bloc *IA_Grab*, vers (2864, −368)) :
  1. Supprimer le nœud *Release Grab* relié à *Completed* et *Canceled* d'*IA_Grab* (vers (3248, −368)).
  2. Couper le fil *Triggered* → *Action Principale* : **Alt + clic** sur la broche *Triggered*.
  3. Relier **Started** → exec d'*Action Principale*.
  4. Supprimer les trois nœuds orphelins listés plus haut.
  5. Compile, puis Save.

  Aucun changement de C++ n'est nécessaire.

#### Tests D1 à D17
Colonne « C++ » : résultat avec les fonctions appelées directement, plus les blocs *IA_Lancer* et *IA_Pull*, qui sont conformes. Colonne « Avec le graphe actuel » : ce que le joueur obtiendra avec la souris.

| # | C++ (appel direct / blocs conformes) | Avec le graphe actuel |
|---|---|---|
| D1 | ✅ `ActionPrincipale` → `hold=True` ; toujours tenu 3 images plus tard | ❌ lâché à l'image suivant le relâchement (463 → 464) |
| D2 | ✅ pawn déplacé de 60 cm et caméra tournée de 40° : objet toujours tenu (images 17764 à 17766), il suit | ❌ on ne peut pas porter sans maintenir le bouton |
| D3 | ✅ 2e `ActionPrincipale` → lâché, vitesse (0 ; −0,3 ; −34) cm/s, il tombe devant | ❌ (dépend de D1) |
| D4 | ✅ *IA_Lancer* injecté : `lancer=True`, 28 à 34 instances. La molette marche (P = 0,7 après un cran). La glissade R1 est visible (l'objet se déplace pendant les premières images) | ✅ ce bloc est conforme (mais il faut d'abord pouvoir tenir l'objet) |
| D5 | ✅ P 0,7, pitch −12° : disque en (867,8 ; −12,0 ; 17,4). Vitesse mesurée (1114,7 ; 0 ; −269,6), soit \|v\| = 1147 cm/s, conforme à la formule D017. Contact calculé à **3,4 / 4,6 / 7,3 cm** du disque (demi-hauteur du cube 14 / 20 / 22 cm). Après le lancer : arc effacé (0 instance), `hold=False` | ❌ pas atteignable avec la souris (D1) |
| D6 | ✅ *IA_Lancer* puis `QuitterModeLancer` après le lancer : rien, pas d'erreur, mode toujours faux | — |
| D7 | ✅ image 18139 `lancer=True` ; injection arrêtée ; image 18141 `lancer=False`, 0 instance, `hold=True`. Ensuite `ActionPrincipale` = simple lâcher, sans lancer. Note : l'objet garde la vitesse de son retour vers le centre (≈ 490 cm/s), comme un lâcher pendant un mouvement | — |
| D8 | ✅ vide, tache (sans profil Grab) et `BP_ObjetPull_Test` : `ActionPrincipale` et *IA_Grab* ne font rien | ✅ |
| D9 | ✅ Pull avec R maintenue + `ActionPrincipale` : ignoré, le Pull continue. Relâcher R lâche l'objet (D17b) | ❌ un clic gauche bref **lâche** l'objet tiré (image 18213) |
| D10 | ✅ *IA_Lancer* sans objet : rien | ✅ |
| D11 | ✅ `BP_ObjetGrab_SansLancer` tenu, *IA_Lancer* + `EntrerModeLancer` : `lancer=False`, 0 instance. Clic = simple lâcher | — |
| D12 | ✅ *IA_Lancer* maintenu (images 18114 à 18116) puis `ActionPrincipale` : `hold=True`, `lancer=False`. Relâcher puis réappuyer arme le mode (`lancer=True`, image 18139) | — |
| D13 | ⏳ Alt+Tab impossible à simuler. *Canceled* est bien relié à *Quitter Mode Lancer* dans l'export, et le relâchement (*Completed*) coupe le mode (D7) → **au développeur** | — |
| D14 | ✅ Stop pendant le mode lancer (objet tenu, arc affiché) : arrêt propre, aucun Warning ni Error du jeu dans le log | ✅ |
| D15 | ✅ *IA_Jump* injecté pendant la tenue : vitesse 0, z reste 308,3. Témoin sans objet : vz = 93 cm/s, z monte à 393,9 | ✅ |
| D16 | ❌ voir « Problème bloquant » : *IA_Grab* non conforme et 3 nœuds orphelins. *IA_Lancer*, *IA_Pull* et *IA_PuissanceLancer* conformes | ❌ |
| D17 | ✅ caisse portée en Grab, R appuyée puis relâchée : elle **reste en main** (images 18264 à 18266). Caisse Pull tirée avec R maintenue (`hold=True`, images 18343 à 18345), R relâchée → lâchée (image 18346) | ✅ (bloc *IA_Pull* conforme) |

#### Précision de l'arc et non-régression
- **Arc** : écart de 3 à 7 cm à P 0,7 (≤ 50 cm ✔). Le lancer est parti une image après l'entrée dans le mode, donc pendant la glissade, comme le test t.
- **Nettoyage** : 4 × *IA_Essuyer* sur `BP_PreuveNettoyable` → `Intensite=0.00 Etat=Neutralisee` ; `Nettoyeur.Score` passe de 100,0 % à **36,4 %**, comme dans T004 ✔. Il a fallu d'abord tirer le cube Pull, qui recouvrait la preuve après mes essais : le Pull marche (y 277 → 113) ✔.
- **Prompt** : le focus suit la cible (`GetCurrentFocus`). La preuve n'est plus ciblable une fois neutralisée ✔. Je n'ai pas fait de capture de l'écran du PIE (`ue_screenshot` montre l'éditeur).
- **Log du PIE** : aucun Warning ni Error du jeu. Les seules erreurs viennent de mes propres scripts (`LogPython`) et du réseau d'Epic (`LogHttp`).

#### Relecture du code (`git diff b75e189..fa41bd9 -- Source`)
- Quatre fonctions courtes, sans Tick ni `DrawDebug`. Les pointeurs passent par `GetObjetLancable()` et `IsHoldingObject()`.
- `bModeLancer` ne change que dans `DefinirModeLancer`. Le lancer passe toujours par `ReleaseGrab`, une seule implémentation (D017).
- `RelacherPull` teste `IsHoldingObject() && !bIsGrabbing`, ce qui est correct.
- Commentaires à jour. `BasculerModeLancer` et `Launch` sont gardées et documentées comme « plus branchées ». ✔

#### Relecture de la documentation
- La sous-section D018 de `gameplay-cpp.md` est complète : problème, choix, code, pourquoi deux fonctions à sens unique, tableau des cas, risques. L'ajout de `RelacherPull` par l'orchestrateur est signalé par un bandeau. ✔
- ⚠ Mineur : l'en-tête de la fiche indiquait encore « code non compilé ». C'est corrigé dans le statut mis à jour par cette QA.
- Suggestion pour la procédure §1 de la fiche : ajouter une ligne qui rappelle de **vérifier quelle broche** on relie (*Started*, qui est la 2e broche, et non *Triggered*, la 1re). C'est l'erreur constatée ici.

#### Procédure de validation pour le développeur (après correction du graphe)
1. Corrige le bloc *IA_Grab* (5 étapes ci-dessus), puis Compile (0/0) et Save.
2. Play. Vise la caisse de **gauche**, puis **clic gauche bref** : elle reste en main. Tourne et marche quelques secondes : elle suit.
3. **Maintiens le clic droit** : l'arc et le disque apparaissent et la caisse glisse en bas à droite. Molette : l'arc s'allonge ou se raccourcit.
4. Sans lâcher le clic droit, **clic gauche** : la caisse part et retombe sur le disque. Relâche le clic droit : rien ne se passe.
5. Ressaisis la caisse, maintiens le clic droit, puis relâche-le sans cliquer : l'arc disparaît et la caisse revient au centre. Un clic gauche la lâche simplement.
6. Caisse de **droite** (sans Lancer) : clic droit maintenu = pas d'arc ; clic gauche = lâcher.
7. Caisse portée, appuie puis relâche **R** : elle reste en main. Cube Pull : maintiens **R**, fais un clic gauche (le Pull continue), puis relâche R : le cube est lâché.
8. Mode lancer actif, **Alt+Tab** puis retour, et relâche le clic droit : pas de mode lancer « coincé » (D13).
9. Clic droit maintenu **avant** de saisir, puis clic gauche sur la caisse : saisie sans arc. Relâche et réappuie le clic droit : l'arc apparaît (D12).

*Verdict initial (commit `02f7cd9`) :* ✅ Validé QA avec trois réserves : **R1** (lisibilité, la plus importante), **R2** (`stat unit` non mesurable par MCP) et **R3** (nœud *Launch* orphelin). Le graphe était conforme et le point de chute prédit était à **12 à 21 cm** du point réel pour 3 puissances (limite : 50 cm).

### Correction R1 — recontrôle du 2026-12-08 (`0b2fd89`)
**Conditions.** Le C++ a été compilé par l'orchestrateur (Build.bat : Succeeded, 0 erreur, 0 avertissement). L'éditeur a été rouvert à 20:40, puis j'ai lancé le PIE avec `editor_request_begin_play()`. J'ai mis la fenêtre de l'éditeur **au premier plan** (appel Windows `SetForegroundWindow`) : le log indique `max tick rate 60`, et le delta mesuré est de **16,7 à 20 ms**, soit environ 50 à 60 images/s au lieu de 3 la dernière fois. La fenêtre de Claude reprend parfois le focus : dans ce cas le delta remonte à 0,333 s, et je l'ai relevé à chaque mesure. Les entrées `IA_Lancer`, `IA_PuissanceLancer` et `IA_Essuyer` sont injectées dans le vrai graphe (`inject_input_vector_for_action`). Grab, Pull et ReleaseGrab sont appelés directement. Seules autres actions : `set_control_rotation` et téléportation du pawn. Aucun `set_editor_property` en PIE, aucun delegate, aucun asset modifié ni sauvegardé : après l'arrêt du PIE, `get_dirty_content_packages` et `get_dirty_map_packages` sont vides et `git status` est propre.
Position de l'objet tenu relevée **dans le repère de la caméra** (avant, droite, haut, en cm), à partir du pivot de `BP_ObjetGrab_Test1`.

- [x] **o — glissade à l'entrée du mode.** Hors mode, l'objet est en (150, 0, −4). `IA_Lancer` injecté, puis relevés successifs pendant que la molette était aussi injectée : (130,8 ; 15,8 ; −70,8) → (125,1 ; 20,5 ; −67,1) → (121,2 ; 24,0 ; −61,3) → (118,3 ; 26,8 ; −56,0) → (116,2 ; 28,9 ; −52,0) → (114,7 ; 30,5 ; −48,9), puis l'objet se stabilise en **(110,7 ; 35,0 ; −40,1)**. Lors d'un autre essai, 54 ms après l'appui : (146,5 ; 3,6 ; −8,7), donc une position intermédiaire et pas de saut. La cible attendue est (150 − 40 ; 35 ; −4 − 35) = (110 ; 35 ; −39) ✔. Le réticule est dégagé (captures p).
- [x] **p — visée vers le sol, cas qui échouait en R1.** Mêmes réglages que la dernière fois (pawn sur la plateforme de départ, yaw −30°, P 0,6, objet stabilisé) :
  - **pitch −25°** : 8 instances (7 points + disque). Le disque est en (235,8 ; −62,7 ; 211,0), sur la plateforme. Sur la capture, **les points et le disque sont visibles à gauche du cube**, sous le réticule. Capture : `C:\Users\ouz_s\.claude\projects\C--Users-ouz-s-Documents-Unreal-Projects-Nettoyeur-PFR-gtech\3ffde3c8-0eb3-465d-81f7-91eaa5f19ac4\tool-results\mcp-unreal-blob-1796759024274-n3km45.png`.
  - **pitch −8°** : 17 instances, disque en (450,7 ; −186,8 ; 201,3). L'arc **sort du bord gauche du cube**, se courbe et descend jusqu'au disque, **entièrement visible**. Capture : `…\tool-results\mcp-unreal-blob-1796759033486-akkyi6.png`.
  - Remarque de lisibilité, hors masquage : sur le sol jaune très clair de la plateforme, les points blancs à 35 % d'opacité et le disque sont **pâles**. On les voit, mais ils manquent de contraste. Sur le sol gris, le contraste est bon. C'est une question de goût, à juger par le développeur (couleur ou opacité de `M_TrajectoireLancer`) : je ne demande pas de correction.
- [x] **q — lancer long (pitch +10°).** L'arc part du **coin haut-gauche du cube**, monte légèrement, puis redescend jusqu'au bas de l'écran. Le disque est hors champ (point de chute en contrebas, sous le bord de l'écran), ce qui est normal pour une visée vers le haut. Capture : `…\tool-results\mcp-unreal-blob-1796759041143-jfzqdj.png`.
- [x] **r — annulation.** Après un 2e `IA_Lancer` : mode faux, **0 instance**, objet **toujours tenu**. 67 ms après l'appui, l'objet est en (118,0 ; 28,6 ; −33,5) : position intermédiaire, le retour est progressif. Il est ensuite revenu en **(149,8 ; 0,4 ; −4,2)**, la position normale. ✔
- [x] **s — point prédit / point réel (sol plat, z = 0 ou 200,25).** Méthode du rapport initial : je lis la position et la vitesse de l'objet en vol, à l'image suivant le relâchement, puis je prolonge la chute jusqu'à ce que le **bas** du cube touche le plan mesuré par une trace verticale sous le disque (g = 980 cm/s²).

  | Puissance | Vitesse mesurée | Disque prédit (x, y) | Premier contact calculé | Écart |
  |---|---|---|---|---|
  | 0,6 (sol à 200,25) | (874 ; −505 ; −191) | (449,5 ; −186,0) | (436,1 ; −178,3) | **15,5 cm** |
  | 0,3 (sol à 0) | (0 ; 653 ; −141), \|v\| 668 | (1392,1 ; −95,2) | (1392,1 ; ≈ −105) | **≈ 10 cm** (calcul à la main, voir note) |
  | 0,9 (sol à 0) | (0 ; 1366 ; −241), \|v\| 1387 | (1354,3 ; 326,6) | (1354,3 ; 301,8) | **24,9 cm** |

  - Note sur P 0,3 : le premier calcul de mon script contenait une erreur de signe dans l'équation de chute (corrigée ensuite). Je l'ai refait à la main avec la demi-hauteur du cube entre 20 et 22 cm : l'écart est de **9 à 11 cm**.
  - Les vitesses correspondent à la formule D017 : P 0,3 → 660 cm/s, P 0,9 → 1380 cm/s.
  - L'objet part bien de sa position décalée : par exemple, centre en (116,9 ; 6,0 ; 340,2) au relâchement, alors que le pawn est en (0, 0).
  - Le contact réel tombe toujours **un peu avant** le disque, et l'écart grandit avec la puissance. La prédiction utilise une sphère de 15 cm, alors que le cube touche le sol par son arête, à 22 cm du centre. L'écart reste sous la limite de 50 cm. ✔
- [x] **t — relâchement pendant la glissade.** Relâchement **51 ms** après l'appui sur `IA_Lancer`, objet en (147,4 ; 2,7 ; −7,5), soit environ 10 % du trajet. P 0,9 : lancer normal, aucune erreur, écart de **34,1 cm**. Le départ était plus haut (117 cm contre 90 cm), donc l'arête touche plus tôt. L'écart latéral n'est que de 2,8 cm : la prédiction a une image de retard, comme le journal l'annonçait. ✔ (< 50 cm).
- [x] **u — regard vers ses pieds (pitch −89°).** Aucune erreur. L'objet est **immobile** (vitesse linéaire et angulaire nulles), sans tremblement. Il bute contre le sol à côté du joueur : sa position dans le repère caméra est (116,1 ; 40,7 ; −18,2) au lieu de la cible, ce qui montre que le Physics Handle n'atteint pas sa cible, comme prévu. Le disque est en (833 ; 667), à environ 60 cm du pawn (795 ; 727) : **pas dans le joueur**. ✔
- [x] **v — mur proche à droite.** Pawn le long du mur nord (face du mur à y = 1799,8), yaw 30°, objet poussé vers le mur.
  - L'objet **bute** : son point le plus proche du mur est à y = 1795,0, il ne traverse pas. Sa position dans le repère caméra est (116 ; −15 ; −39) au lieu de (110 ; 35 ; −39), et il reste immobile.
  - Le premier point de l'arc (905,5 ; 1778,4 ; 130,5) part bien de la position **réelle** de l'objet, et le disque est **sur le mur** (y = 1798,8).
  - Au relâchement, le cube rebondit sur le mur (le point le plus proche reste à y ≤ 1797,8, donc avant la face du mur). ✔
- [ ] **w — *Decalage Mode Lancer* = (0, 0, 0).** **Non testé par MCP.** Il faudrait modifier la valeur par défaut de `BP_FirstPersonCharacter`, donc salir un asset (consigne : ne rien modifier), ou utiliser `set_editor_property` en PIE (interdit). Par relecture du code, avec un vecteur nul `RotateVector` rend (0, 0, 0), donc `DesiredLocation` est identique au code d'avant la correction ✔. **À vérifier par le développeur** (procédure, étape 6).
- **Contrôles supplémentaires :**
  - Arc caché à chaque sortie du mode : 0 instance après chaque relâchement (s, t, v) et après l'annulation (r). ✔
  - Pull + `IA_Lancer` : mode faux, 0 instance (h). ✔
  - Fin du PIE **en mode lancer** (objet tenu, 56 instances) : arrêt propre. ✔
- **R3 — nœud *Launch* orphelin : levée.** Export T3D de l'Event Graph, en lecture seule (`AssetExportTask` vers le dossier temporaire) : **aucun** appel `MemberName="Launch"`. Il reste un seul `BasculerModeLancer`, un `AjusterPuissanceLancer`, un `Grab`, deux `ReleaseGrab` et un `Pull`. Le package n'est pas modifié en mémoire, et l'éditeur a été rouvert à 20:40 : c'est donc l'asset tel qu'il est sur le disque. Précision : le `.uasset` n'a pas changé dans `0b2fd89` ; la suppression est déjà dans `02f7cd9` (fichier enregistré à 20:11:42). Le message de `0b2fd89` (« retirer le nœud Launch orphelin ») attribue donc à ce commit un changement qu'il ne contient pas. C'est sans conséquence.
- **R2 — performance : en partie levée.** `ue_screenshot` capture une vue de l'éditeur et non la fenêtre du PIE : je n'ai donc pas pu lire l'affichage de `stat unit`. Mesure de remplacement, éditeur au premier plan, nombre d'images (`get_frame_count`) sur 4,8 s de temps réel :
  - hors mode lancer, rien en main : **22,5 ms/image** ;
  - en mode lancer avec **56 instances** (lancer long, P 0,9) : **21,3 ms/image**.

  Pas de différence mesurable. Ces moyennes incluent les à-coups des appels MCP, et le PIE est plafonné à 60 images/s. **Il reste au développeur à relever *Game*, *Draw* et *GPU* dans `stat unit`** (procédure, étape 7).
- **Non-régression.**
  - Nettoyage : 4 × `IA_Essuyer` sur `BP_PreuveNettoyable` → `Intensite=0.00 Etat=Neutralisee`, acteur caché, collision coupée. `Nettoyeur.Score` passe de **100,0 % à 36,4 %**, comme dans T004. ✔
  - Pull : le cube Pull est traîné de y = 270 à y = 50. ✔ Grab : 8 saisies. ✔
  - Log du PIE (lignes 1381 à la fin) : **aucun** Warning ni Error du jeu. Les seules lignes « Error » viennent de mes propres scripts Python (`LogPython`, fautes de frappe d'API), sans lien avec le jeu.
- **Relecture du code (`git diff 02f7cd9..0b2fd89 -- Source`).**
  - Deux lignes utiles dans `UpdateHold` (branche Grab, `if (bModeLancer)`) et une `UPROPERTY` avec catégorie et commentaire.
  - Aucun Tick, aucun `DrawDebug`, aucun pointeur nouveau.
  - `Grab()` n'est pas modifié. La prédiction et le lancer partent toujours de la position réelle de l'objet, avec `CalculerVitesseLancerVise` et `ViewRotation.Vector()`, conformément à D017 (mis à jour).
  - Remarque : la `UPROPERTY` n'a ni `ClampMin` ni `ClampMax`. C'est acceptable pour un vecteur de décalage : pas de correction demandée.
- **Cas observé, hors critère et antérieur à R1.** Après un demi-tour **instantané** de la caméra (`set_control_rotation` de +90° à −90°, geste impossible à la souris), l'objet tenu est resté coincé **derrière** le joueur, contre sa capsule. Relâché en mode lancer depuis cette position, il a heurté la capsule : vitesse de 735 cm/s au lieu de 1387, écart de 140 cm. La prédiction ignore le joueur (choix de T002b), mais le vrai objet ne l'ignore pas. C'est un cas extrême, non reproductible en jeu normal : je le signale pour mémoire, sans demander de correction.
- **Relecture de la documentation.**
  - `gameplay-cpp.md`, section « Correction après QA (R1) » : complète. Elle contient le problème, la décision, le code, le pourquoi de chaque valeur, la cohérence D017 et les risques. La notion `RotateVector` est expliquée **et** ajoutée à `notions.md`. ✔
  - ⚠ Mineur : ses lignes « **Compilation : non faite** » et « **Tests : non faits** » ne disent pas que `0b2fd89` a été compilé par l'orchestrateur ni que la correction a été testée par ce rapport. Il faut ajouter un bandeau de mise à jour, comme celui de l'en-tête T002b.
  - `decisions.md` (D017, paragraphe « Correction R1 ») et la fiche (§1 bis, tests o à w) : conformes. ✔
- **Observation visuelle, sans lien avec T002b.** Tenu près de la caméra, le cube de test paraît **surexposé** (blanc éblouissant, halo). Cela vient du matériau ou de l'exposition automatique du niveau de test. À regarder plus tard, côté `rendu`.

**Conditions de test.** Éditeur ouvert, PIE lancé par `LevelEditorSubsystem.editor_request_begin_play()`. La fenêtre de l'éditeur était **en arrière-plan** : le log indique `max tick rate 3`, donc le PIE tournait à environ **3 images/s** (delta = 0,333 s). Conséquence : chaque appel MCP ≈ 1 image, et deux clics injectés dans deux appels consécutifs se suivent sans image « relâchée » entre eux (voir e). Entrées simulées par `EnhancedInputLocalPlayerSubsystem.inject_input_vector_for_action` (IA_Lancer, IA_PuissanceLancer, IA_Essuyer), qui passent donc par le **vrai graphe**. Grab, Pull et ReleaseGrab ont été appelés en fonction directe : le maintien du clic gauche ne peut pas être injecté sur plusieurs images. Leur câblage a été vérifié dans l'export du graphe. Je n'ai fait aucun `set_editor_property` en PIE, n'ai branché aucun delegate et n'ai sauvegardé aucun asset.

### Compilation
- C++ : compilé par l'orchestrateur (Build.bat, Succeeded, 0 erreur / 0 avertissement, `aeff390`). Pas recompilé par moi.
- `BP_FirstPersonCharacter` : compilé et enregistré par le développeur (log 19:11:29 / 19:11:41). Aucune ligne `LogBlueprint: Warning/Error` ; 2 sessions PIE sans erreur.
- Graphe vérifié en lecture seule : export T3D de l'Event Graph (`AssetExportTask` vers un fichier temporaire, sans modifier l'asset).
  - `IA_Lancer` **Started** → `Basculer Mode Lancer` ; Target ← `Get InteractionComponent`. ✔
  - `IA_PuissanceLancer` **Triggered** → `Ajuster Puissance Lancer` ; **Action Value** (réel) → **Valeur Molette** ; Target ← `Get InteractionComponent`. ✔
  - `IA_Grab` Started → `Grab` ; **Completed** et **Canceled** → `Release Grab`. ✔ `IA_Pull` : inchangé. ✔
  - ⚠ **R3** : le nœud **Launch** (`K2Node_CallFunction_9`, position (4176, −1296)) **n'a pas été supprimé**. Il n'est relié à rien et se trouve caché **sous** *Basculer Mode Lancer* (position (4160, −1280), décalage de 16 px). Sans conséquence à l'exécution (un nœud non relié n'est pas compilé), mais c'est un écart avec la procédure et un piège pour la lecture du graphe.

### Critères d'acceptation
- [x] **Clic droit en portant affiche l'arc ; il suit la caméra.**
  - (a) En tenant `BP_ObjetGrab_Test1`, `IA_Lancer` injecté → `IsModeLancer` = vrai. Le composant `TrajectoireLancer` a 8 instances (yaw −29°), puis 44 après rotation de la caméra (yaw −45°, pitch 5°), puis 40 (yaw −30°). Le marqueur suit la visée : (1062, −1043) à yaw −45°, puis (1126, −713) à yaw −30°. Le marqueur est aplati (échelle 0,3 / 0,3 / 0,01) et posé à z = 1 sur un sol à z = 0. Captures : arc et disque visibles quand on regarde vers le bas.
  - ⚠ **R1 (lisibilité)** — voir « Cas limites ».
- [x] **La molette allonge / raccourcit l'arc ; la puissance reste entre min et max.**
  - Injection molette −1 : puissance 0,6 → 0,5, 44 → 40 points.
  - 10 appels +1 : 0,6, 0,7, 0,8, 0,9, 1,0, puis 1,0 jusqu'au bout (butée).
  - 15 appels −3 : la puissance descend jusqu'à 0,0 et y reste (seul le signe compte, un cran = 0,1).
  - Points de l'arc : P = 0 → 20 ; P = 0,5 → 40 ; P = 1 → 58.
  - Vitesses de départ mesurées juste après le lancer : P 0,3 → **660,0** ; P 0,4 → 777 ; P 0,5 → **900** ; P 0,8 → **1260,0** cm/s. La formule `Lerp(300, 1500, P)` (25 kg, `Vmax` = 1500) donne 660 / 780 / 900 / 1260. ✔
- [x] **Relâcher clic gauche lance l'objet ; il retombe près du point montré (< 50 cm).**
  - Le PIE à 3 images/s ne permet pas d'observer directement le premier contact. On lit donc la position et la vitesse physiques de l'objet en vol, puis on prolonge la chute jusqu'au plan du sol (bas du cube à z = 0, g = 980 cm/s²). Résultats sur un sol plat à z = 0 :

    | Puissance | Disque prédit (x, y) | Premier contact calculé | Écart horizontal |
    |---|---|---|---|
    | 0,5 | (1124,5 ; −713,3) | (1106,3 ; −702,8) | **21 cm** |
    | 0,3 | (1171,4 ; −464,9) | (1172,8 ; −476,5) | **12 cm** |
    | 0,8 | (1387,9 ; 410,3) | (1373,8 ; 413,0) | **14 cm** |

  - Arc et disque effacés au relâchement (0 instance, mode faux, dans le même appel).
  - Observation (hors critère) : après l'impact, la caisse de 25 kg **glisse et roule loin**, entre 1,7 et 4 m. Positions de repos : (1425, −986) pour 0,5 et (1141, −297) pour 0,3. Le disque montre où l'objet **touche**, pas où il **s'arrête** (matériau physique et friction, hors T002b).
- [x] **Hors mode lancer, relâcher = simple lâcher ; un 2e clic droit annule.**
  - (e) 1er `IA_Lancer` → mode vrai (9 instances). 2e `IA_Lancer`, une image plus tard → mode **faux**, 0 instance, objet **toujours tenu**. `ReleaseGrab` ensuite → vitesse inchangée (−7, −20, 24) cm/s : simple lâcher.
  - Note : lors d'un premier essai, les deux injections étaient séparées d'une seule image. Le 2e clic n'a pas été vu comme un nouvel appui (pas de *Started*), le mode est resté actif et le relâchement a lancé l'objet. Le comportement réel est correct : c'est une limite de l'injection à 3 images/s, à confirmer à la main (procédure, étape 4).
- [x] **L'arc disparaît après le lancer, au lâcher et si l'objet est perdu.**
  - 0 instance après le lancer visé, après le lâcher, après le 2e clic droit et après `Launch()`.
  - « Objet perdu » : vérifié par relecture du code. `UpdateHold` appelle `DefinirModeLancer(false)` quand `GrabbedComponent` est nul, et `MettreAJourTrajectoire` fait de même si l'objet n'est plus lançable. `DefinirModeLancer` appelle `Masquer()`.
- [x] **Un objet sans `Launch` n'entre pas en mode lancer.**
  - (g) `BP_ObjetGrab_SansLancer` (profil lu en PIE : `[Grab]`). Après saisie puis `IA_Lancer` : mode faux, 0 instance, objet tenu. L'appel direct `BasculerModeLancer()` → faux. `Launch()` → objet toujours tenu. `ReleaseGrab` → simple lâcher (vitesse ≈ 0).
  - (h) Pull de `BP_ObjetPull_Test`, puis `IA_Lancer` : mode faux, 0 instance.
  - (i) Sans rien tenir, `IA_Lancer` : mode faux.
- [ ] **Pas de baisse de FPS visible (`stat unit`)** — **non mesurable par MCP (R2)** : le PIE en arrière-plan est bridé à 3 images/s par l'éditeur. Relecture : aucun Tick ajouté ; la prédiction ne tourne qu'en mode lancer (au plus environ 90 sweeps de sphère par image pour 3 s de vol à 30 Hz) ; l'affichage est **un seul** composant instancié (un appel de dessin). Coût attendu négligeable. **À mesurer par le développeur** (procédure, étape 7).
- [x] **Nettoyage, Pull, preuves et score inchangés ; journaux conformes.**
  - Nettoyage : 4 × `IA_Essuyer` injectés sur `BP_PreuveNettoyable` → `Intensite=0.00 Etat=Neutralisee`, acteur caché, collision coupée. `Nettoyeur.Score` : 100,0 % → **36,4 %** (total 11, empreinte de gravité 7 retirée : 4/11 = 36,4 %). ✔
  - Pull : traîne de `BP_ObjetPull_Test` sur 2,5 m. ✔
  - Prompt : « Clic gauche : Saisir » visible en visant la caisse, **Hidden** pendant la tenue et en mode lancer. ✔
  - Journaux : voir « Relecture documentation ».

### Non-régression
- Nettoyage, score, Pull et prompt : ✔ (ci-dessus). Grab : ✔ (8 saisies).
- `Launch()` direct (plus appelé par le graphe) : relâche l'objet, coupe le mode et efface l'arc ; vitesse 1477 cm/s à l'image suivante (≈ `MaxLaunchSpeed` 1500). ✔
- Log (`Saved/Logs/Nettoyeur.log`) pendant les 2 PIE et l'arrêt : **aucun** avertissement ni erreur du jeu. Les seules lignes Warning/Error du log sont du bruit moteur au démarrage (LogStreaming, LogAutomationTest), déjà présent avant.
- Remarque de contexte, sans lien avec T002b : dans `Lvl_FirstPerson`, le cube `BP_ObjetPull_Test` (100 cm, en (−20, 270)) **recouvre entièrement** `BP_PreuveNettoyable` (0, 260). Il a fallu le tirer à l'écart pour viser la preuve. Ces deux positions n'ont pas été modifiées par T002b.

### Cas limites testés
- (c) Molette hors mode lancer (objet tenu) : puissance inchangée (0,4 → 0,4), pas d'erreur. ✔
- (j) Mur : à pleine puissance vers le mur x = 1800, le disque est posé **sur le mur** (x = 1798,8, axe Z du disque orienté vers −X). Au relâchement, la caisse rebondit à x = 1779,5 (face à 1799,5) : **elle ne traverse pas**. ✔
- (k) Visée haute (pitch limité à 80°), P 0,8 : 64 points + disque = 65 instances (`NombrePointsMax` atteint), disque à environ 6 m, aucune erreur. ✔
- (m) Regard vers le bas (−89°) : 1 instance, le disque sous l'objet à environ 60 cm du joueur, pas dans le joueur. ✔ Regard vers le haut : l'arc retombe devant. ✔
- (l) Fin du PIE (`editor_request_end_play`) avec le mode lancer actif : arrêt propre, rien dans le log. ✔
- Double appui : un appui sur IA_Lancer bascule une seule fois par *Started*. ✔
- **R1 — lisibilité de l'arc (réserve importante, à trancher).**
  - Les captures du PIE montrent que, une fois l'objet stabilisé devant la caméra, **le début de l'arc est caché derrière l'objet tenu**. Explication : l'arc part du **centre** de l'objet, dans **l'axe de la vue**. Seule la fin descendante dépasse sous l'objet.
  - Résultat selon la visée :
    - lancer court ou visée vers le sol : arc **et** disque entièrement masqués par la caisse (capture stable à pitch −25° et à −8°) ;
    - lancer long : seuls quelques points minuscules et un petit disque apparaissent juste sous la caisse (capture à pitch +10°) ;
    - l'arc n'est bien lisible que pendant le retard d'interpolation, quand l'objet n'est pas encore centré.
  - Le critère « affiche l'arc » est rempli techniquement (instances présentes, qui suivent la caméra), mais l'intention du développeur (« voir où l'objet va retomber ») ne l'est qu'à moitié.
  - Pistes, **à décider par l'orchestrateur** (je ne corrige pas) :
    1. dans `M_TrajectoireLancer`, cocher **Disable Depth Test** : l'arc est dessiné par-dessus l'objet tenu, mais aussi à travers les murs ;
    2. en mode lancer, décaler la position de tenue (plus bas, à droite) ;
    3. agrandir `TaillePoint` et `TailleMarqueur`.

### Relecture code (piste code)
- **Une seule formule** : `CalculerVitesseLancerVise` sert à la prédiction (`MettreAJourTrajectoire`) **et** au lancer (`ReleaseGrab`), avec la même direction `ViewRotation.Vector()`. La vitesse est **imposée** (`SetPhysicsLinearVelocity`), donc l'agitation du Physics Handle ne s'ajoute pas. Juste avant le lancer, la vitesse de maintien mesurée allait jusqu'à (105, 567, 1989) cm/s : l'imposer était nécessaire. ✔
- `bModeLancer` ne change **que** dans `DefinirModeLancer` ; chaque sortie (`RelacherObjet`, objet perdu dans `UpdateHold`, objet non lançable dans `MettreAJourTrajectoire`, 2e clic) passe par là et appelle `Masquer()`. ✔
- Entrée en mode lancer : `GetObjetLancable()` vérifie que l'objet est tenu, en Grab (pas en Pull), que le composant est valide (`IsValid`) et que le profil autorise Launch. ✔
- **Aucun Tick ajouté** : la prédiction est dans `UpdateHold`, déjà appelé par le Tick existant, et seulement si `bModeLancer`. **Aucun `DrawDebug` nouveau** : le seul existant reste derrière `bAfficherDebug` (faux). ✔
- Pointeurs : `TrajectoireLancer` est vérifié avant chaque usage, avec un secours `FindComponentByClass` dans `BeginPlay` ; `HeldComponent->GetOwner()` est vérifié. Tableaux gardés d'une image à l'autre (pas d'allocation par image). ✔
- Pas de doublon : `Launch()` réutilise `GetObjetLancable` et `CalculerVitesseMaxLancer` ; l'ancien corps de `ReleaseGrab` est devenu `RelacherObjet`. ✔ Conforme à D016 et D017.
- Détail sans effet : dans `UpdateHold`, la branche `!OwnerActor || !HeldComponent` appelle `ReleaseGrab()`, ce qui lancerait l'objet en mode lancer ; cette branche est inatteignable (le cas `!GrabbedComponent` est filtré juste avant, et le propriétaire existe toujours). Aucun changement demandé.

### Relecture documentation
- `doc/agents/gameplay-cpp.md` (T002b) : sections 1 à 7 présentes, 7 blocs « Notion nouvelle » reportés dans `doc/notions.md`, code expliqué fichier par fichier. ⚠ Le §5 et le §7 disent encore « **non compilé, non testé** » : la compilation de l'orchestrateur (`aeff390`) et ce rapport ne sont pas reportés dans ce journal. Mise à jour mineure à faire par l'agent concerné.
- `doc/agents/editeur-contenu.md` (T002b) : sections 1 à 8, gestes décrits comme un humain, table « appel MCP → geste manuel », notion « Matériau translucide non éclairé » ajoutée à `notions.md`. ✔
- Fiche : l'ajout de l'orchestrateur (`BP_ObjetGrab_SansLancer`) est retraduit en gestes manuels. ✔

### Procédure de validation pour le développeur (finale, après correction R1)
1. **Jouer** (Alt+P), fenêtre au premier plan. Vise la caisse devant à droite (`BP_ObjetGrab_Test1`) et **maintiens le clic gauche** : elle vient au centre de l'écran.
2. **Clic droit** : la caisse **glisse** en bas à droite, en une demi-seconde environ et sans saut. Un arc de points et un disque apparaissent à gauche de la caisse. Vise le sol à 2–3 m, puis un peu plus loin : **l'arc et le disque restent visibles**, ce qui confirme que R1 est corrigée. Juge aussi si les points sont assez contrastés sur le sol jaune.
3. **Molette** : l'arc s'allonge ou se raccourcit, puis se bloque en butée. **Clic droit** une 2e fois : l'arc disparaît, la caisse **revient en douceur** au centre. Relâche le clic gauche : la caisse tombe simplement.
4. Reprends la caisse, clic droit, vise un sol plat dégagé, puis **relâche le clic gauche** : la caisse touche le sol **sur le disque ou juste avant** (moins de 50 cm). L'arc disparaît. Essaie aussi de relâcher **tout de suite** après le clic droit, pendant la glissade : le lancer doit rester normal.
5. Clic droit le long d'un mur, mur à droite : la caisse bute contre le mur sans le traverser. Regarde tes pieds : rien ne tremble.
6. **Test w** (hors jeu) : ouvre `BP_FirstPersonCharacter` → composant **InteractionComponent** → *Interaction | Lancer vise* → **Decalage Mode Lancer** = (0, 0, 0). Joue : en mode lancer, la caisse reste au centre, comme avant la correction. Remets ensuite **(−40, 35, −35)**, ou fais *Ctrl+Z*, et **n'enregistre pas** le changement de test.
7. **R2** : touche `²` → `stat unit`. Note *Game*, *Draw* et *GPU* sans rien tenir, puis en mode lancer avec un arc long visible. Il ne doit pas y avoir de hausse visible, au plus quelques dixièmes de ms.
8. Nettoyage : déplace le cube Pull qui recouvre l'empreinte, puis appuie 4 fois sur **E** en la visant. Tape `Nettoyeur.Score` : **36,4 %**.

*Procédure initiale (avant correction R1), gardée pour mémoire :*
1. *(fait dans `02f7cd9`, R3 levée)* Supprimer le nœud **Launch** orphelin sous *Basculer Mode Lancer*.
2. **Jouer** (Alt+P), fenêtre au premier plan. Vise la caisse devant à droite (`BP_ObjetGrab_Test1`) et **maintiens le clic gauche**.
3. **Clic droit** : des points blancs transparents et un disque au sol apparaissent. Bouge la souris : ils suivent. **Juge R1** : arrives-tu à voir le point de chute quand tu vises le sol à 2–3 m ?
4. **Molette** avant et arrière : l'arc s'allonge et se raccourcit, puis se bloque après une dizaine de crans. **Clic droit** une 2e fois : l'arc disparaît, la caisse reste tenue. Relâche le clic gauche : la caisse tombe simplement.
5. Reprends la caisse, clic droit, vise un sol plat dégagé, **relâche le clic gauche** : la caisse part et **touche le sol sur le disque**. L'arc disparaît (elle glisse ensuite, c'est normal).
6. Vise la 2e caisse de gauche (`BP_ObjetGrab_SansLancer`), maintiens le clic gauche, puis clic droit : **rien** ne doit apparaître. Fais aussi R sur le cube Pull puis clic droit : rien.
7. Touche `²` (console) → `stat unit` : note *Game* et *Draw* sans rien tenir, puis en mode lancer avec l'arc visible. Il ne doit pas y avoir de hausse visible (R2).
8. E sur la tache Empreinte (déplace d'abord le cube Pull qui la recouvre), puis `Nettoyeur.Score` dans la console : comme avant T002b.

---

## QA T004 — Brancher le nettoyage existant sur l'intensité des preuves — 2026-12-08
**Verdict :** ✅ Validé QA — en attente du développeur. Toutes les valeurs de score attendues sont obtenues (a à o, q, t à z) ; la correction du prompt (§2 bis de la fiche) fonctionne. Une seule réserve : **Grab et Lancer n'ont pas pu être testés en jeu** par MCP (voir r) — le développeur les vérifie lui-même (procédure en bas, étape 6).

### Déroulement (deux sessions)
- **Session 1** (avant la correction `169ad21`, code de `b9c174f`) : a à o, « Invalide visée », BeginPlay sans erreur, D014, animation par `TestIntensite`, pas de double 1.0. Tous conformes. QA a relevé une **remarque 1** : le prompt et la barre ne se recalculaient qu'au changement de visée (pendant le fondu du 4e essuyage, « E : Nettoyer » restait affiché ; `TestIntensite` ne bougeait pas la barre). Renvoyé à `gameplay-cpp` → correction dans `WidgetInteraction.h/.cpp` (abonnement à `OnEvidenceChanged` de la preuve visée).
- **Crash de l'éditeur pendant la session 1.** Cause probable : des fonctions Python branchées sur des delegates du jeu (`add_callable` sur `OnEvidenceChanged` / `OnProgressionNettoyageChanged`) pour « écouter » les événements, plus des `set_editor_property` sur des composants du monde PIE. Le callable Python survit mal à l'arrêt de Play et au ramasse-miettes (GC) : le delegate garde un abonné vers un objet Python/monde détruit. Ce n'est **pas** un défaut du code du jeu (aucun crash ensuite, aucune erreur du jeu dans le log). Consignes ajoutées à la fiche (§« Consignes QA ») et respectées en session 2 : aucune fonction Python sur un delegate, aucun `set_editor_property` en PIE, état des preuves changé **uniquement** par les commandes `Nettoyeur.Test*`, lecture seule pour le reste.
- **Session 2** (ce rapport, commit `169ad21`) : non-régression rapide + q, t à z, p, r, s.

### Compilation
- Non relancée par QA (éditeur ouvert, consigne). Orchestrateur : `Build.bat` sur `169ad21` → `Result: Succeeded`, 0 erreur, 0 avertissement.
- Preuve que la DLL chargée contient la correction : en PIE, la barre suit `Nettoyeur.TestIntensite` sans bouger la visée (cas v) — impossible avec l'ancien code.

### Méthode (session 2, retraduite en gestes)
- **Play** : bouton Play de la barre d'outils (fait par `LevelEditorSubsystem.editor_request_begin_play()` / `editor_request_end_play()`).
- **Viser** : tourner la souris vers la cible (fait par `PlayerController.set_control_rotation` calculé vers le centre de la cible). Attention : la PIE n'avance que d'environ une image entre deux appels MCP, la visée (`GetCurrentFocus`) est donc relue à l'appel **suivant** ; chaque mesure ci-dessous a été faite une fois la visée confirmée.
- **Essuyer** : touche **E** (fait en injectant l'action `IA_Essuyer` par `EnhancedInputLocalPlayerSubsystem.inject_input_vector_for_action`, exactement le chemin de la touche).
- **Tirer / relâcher** : maintenir **R** puis relâcher (fait par `InteractionComponent.pull()` / `release_grab()`).
- **Changer une preuve** : console `²` → `Nettoyeur.TestEtat / TestIntensite / TestDetruire`.
- **Lire** : `Nettoyeur.Score` (log `LogPreuves`), score et gravité retirée lus sur l'`EvidenceSubsystem`, texte / visibilité de `TexteInteraction`, remplissage / visibilité de `BarProgression` dans `WBP_Interaction` (lecture seule).
- Configuration : niveau tel que livré (`BP_PreuveNettoyable` = [E] Empreinte gravité 7, `BP_TacheSang_1` = [S], `BP_TacheSang_2` = sang 2, Invalide quand on veut la config 2 + 7).

### Critères d'acceptation
- [x] **100 % au lancement** — 100,0 % aux 3 lancements de la session 2 ; `gravite retiree = 0.00 (0 preuve(s) detruite(s))` après relance (l).
- [x] **Un essuyage d'une preuve de gravité 2 (sur 2 et 7)** — attendu 100 × (2 × 0,75 + 7) / 9 = **94,4 %** ; obtenu 94,4 %.
- [x] **Preuve totalement nettoyée** — 4e E : 77,8 %, `Intensite=0.00 Etat=Neutralisee` ; après le fondu `bHidden = vrai`, collision coupée, la visée passe au travers (focus → `SM_Cylinder`).
- [x] **Widget 0.25 → 1.0** — barre 0,250 / 0,500 / 0,750 ; au 4e E la barre est **masquée tout de suite** (comportement voulu de la correction) et contient 1,000 (écrit par `MettreAJourProgression`).
- [x] **Deux preuves nettoyées → 0 %** — session 1 : 58,3 / 38,9 / 19,4 / 0,0 %.
- [x] **Grab, Pull, Lancer inchangés** — Pull testé (voir r) ; Grab / Lancer non testables par MCP, à confirmer par le développeur. Coché car le code `InteractionComponent.*` n'a pas changé depuis T003 et rien dans T004 ne touche la saisie ; **réserve** levée par l'étape 6 de la procédure.
- [x] **Journal conforme** — voir « Relecture documentation ».

### Tableau des scénarios
| # | Session | Résultat |
|---|---|---|
| a | 1 et 2 | 100,0 % ; total 9 avec l'Invalide, 11 sans |
| b | 2 | viser [S] : « E : Nettoyer » visible, barre visible à 0,000 |
| c-d | 1 et 2 | 94,4 → 88,9 → 83,3 % ; barre 0,25 / 0,5 / 0,75 |
| e, x | 1 et 2 | [S] à 25 %, viser `BP_TacheSang_2` : barre **0,000** ; `TestIntensite BP_TacheSang_1 0.5` pendant qu'on vise l'autre : barre **reste à 0,000** (ancienne preuve bien désabonnée) ; revenir sur [S] : barre **0,500** |
| f, t | 1 et 2 | 4e E : 77,8 %, Neutralisee ; **à l'image suivante, la tache encore visible et visée** (`bHidden = faux`, focus = [S]) : prompt **et** barre `HIDDEN` ✔ ; 5e E : score inchangé 77,8 % |
| g | 1 | un seul `1.000000` dans le log (session 1, `bAfficherDebug`) ; non refait (le cocher = `set_editor_property` en PIE, interdit) ; `ComposantNettoyage.*` inchangé depuis |
| h | 1 | 58,3 / 38,9 / 19,4 / 0,0 % |
| i-j | 1 et 2 | [S] neutralisée par E, `TestIntensite BP_PreuveNettoyable 0.5` → **38,9 %** ; `TestDetruire BP_TacheSang_1` → **38,9 %**, `gravite retiree = 2.00 (1 preuve(s) detruite(s))` |
| k, l, m, n, o | 1 (n et l refaits en 2) | conformes ; n : `TestEtat … Neutralisee` → caché + collision coupée tout de suite, `… Active` → revisable avec prompt |
| p | 2 (relecture) | **aucun** acteur du niveau n'a Wipe sans être une `APreuveNettoyable` (profils relus en PIE : Grab_Test1 = [Grab, Launch], Pull_Test = [Pull], preuves = [Wipe]). Ajouter un composant pour le test aurait modifié le niveau : non fait. Relecture : `TrouverPreuveEssuyable` exige profil Wipe **et** `Cast<APreuveNettoyable>` **et** `PeutEtreEssuyee()`, et le widget utilise cette même fonction pour la ligne Wipe → pas de prompt. Les autres lignes passent toujours par `CanFocusPerform` (inchangé) |
| q | 2 | config 2 + 2 + 7, 1 E sur `BP_TacheSang_1` → **95,5 %** (attendu 100 × 10,5 / 11 = 95,45) |
| r | 2 | **Pull** : viser `BP_ObjetPull_Test`, `pull()` → `IsHoldingObject = vrai`, prompt masqué ; l'objet suit la visée ((−20, 270) → (150, 12)) ; `release_grab()` → relâché, prompt « R (maintenir) : Tirer » revient. **Grab / Lancer** : `BP_ObjetGrab_Test1` est à sa place (−600, 1650, 0) (pas tombé), mais à **17,9 m** du point d'apparition (portée de visée 3 m) ; déplacer le joueur n'était pas autorisé, aucun autre objet [Grab] dans le niveau → **non testable par MCP** |
| s | 2 | après le 4e E de la première preuve nettoyée, `TexteObjectifMission` de `WBP_Interaction` = « MISSION TERMINÉE ! » visible ; aucune erreur Blueprint dans le log (dette connue → T007) |
| u | 2 | viser `BP_TacheSang_2` Invalide : prompt et barre masqués ; `TestEtat … Active` → **visibles tout de suite** (barre 0) ; `… Invalide` → masqués ; re-`Active` → visibles |
| v | 2 | visée immobile sur `BP_TacheSang_2` : `TestIntensite 0.5` → barre **0,500** ; `1` → **0,000** ; `0` (Active à 0) → prompt et barre **masqués** |
| w | 2 | `TestEtat … Neutralisee` → prompt et barre masqués tout de suite, tache cachée, collision coupée ; visée → `SM_Cylinder` ; `… Active` → l'image suivante, visée revenue sur la tache, prompt et barre visibles |
| y | 2 | tirer `BP_ObjetPull_Test` puis viser [E] (focus = [E], objet tenu) ; `TestIntensite BP_PreuveNettoyable 0.5` → prompt et barre **restent masqués** ✔. Après relâchement, l'objet tiré s'est posé entre la caméra et [E] : la barre à 50 % sur [E] n'a pas pu être relue (le comportement « barre = progression de la cible visée » est prouvé par v) |
| z | 2 | visée sur `BP_TacheSang_2` (Active), `TestDetruire BP_TacheSang_2` → pas de plantage, aucune erreur ; score 81,8 % (attendu 9 / 11), `gravite retiree = 2.00` ; à l'image suivante la visée passe à `SM_Cylinder` et le prompt est masqué |

### Non-régression
- Nettoyage par E : conforme (c, d, f, h).
- BeginPlay et 3 lancements / arrêts de Play en session 2 : **aucune** ligne Warning / Error du jeu (`LogPreuves`, `LogBlueprint`, `LogScript`, « Accessed None ») ; seuls des avertissements moteur sans rapport (EOS hors ligne, AudioMixer, icônes Slate au démarrage).
- Pull : conforme (r). Grab / Lancer : à confirmer par le développeur.

### Cas limites testés
- Pas de cible / cible hors portée : prompt masqué (focus `None` ou `SM_Cylinder`).
- Cible incompatible : preuve Invalide, Neutralisée, Active à intensité 0 → pas de prompt, E sans effet (o, u, v, w).
- Double appui : 5e E pendant le fondu → score inchangé (t ; un seul 1.0, session 1).
- Objet détruit pendant qu'on le vise : pas de plantage (z) ; preuve détruite non visée : le widget ne réagit pas (x, ancien abonnement retiré).
- Tenue d'un objet : prompt et barre masqués même si la preuve visée change (y).
- **Observation non bloquante (z)** : dans l'image même de la destruction, le prompt de la preuve détruite reste affiché (une destruction ne diffuse pas `OnEvidenceChanged`) ; il disparaît à l'image suivante, au changement de visée, comme le prévoit la fiche. Un E dans cette image ne fait rien de dangereux (la preuve en cours de destruction n'est plus dans le registre).

### Relecture code (piste code)
- `WidgetInteraction` : `TWeakObjectPtr<UEvidenceComponent>` pour la preuve écoutée (pas de rétention, `Get()` nul si détruite) ; `RemoveDynamic` de l'ancienne / `AddUniqueDynamic` de la nouvelle ; désabonnement au `NativeDestruct` ; abonnement initial au `NativeConstruct` ; aucun Tick ; pas de nouvelle règle (réutilise `TrouverPreuveEssuyable`) ; `#include` et déclarations anticipées corrects. Conforme.
- Qui écrit `BarProgression` : le C++ du widget (`RafraichirPrompt`) et la fonction Blueprint `MettreAJourProgression` (même valeur, lue sur la même preuve) ; aucune autre source trouvée. La fonction Blueprint devient redondante pour la barre : à décider en T007 (proposition de `gameplay-cpp`, d'accord).
- Reste du code T004 (session 1) : `Essuyer()` ne produit jamais « Active à 0 » (`ReduireIntensite` neutralise à ≤ 0,0001) ; Tick seulement pendant l'animation ; D014 à un seul endroit (`DesenregistrerPreuve`, `EEndPlayReason::Destroyed`, Invalide exclue par `GetContributionMaximale`) ; pas de doublon ; conforme à `doc/decisions.md` (D002, D013, D014).

### Relecture documentation
- Entrée T004 de `doc/agents/gameplay-cpp.md` + « Correction après QA » : sections présentes, schéma de l'ordre des appels, qui écrit la barre, alternatives écartées, changement visible voulu expliqué. Notions nouvelles (`NSLOCTEXT`, `EEndPlayReason`, paramètre par défaut) expliquées **et** dans `doc/notions.md` ; notions réutilisées (`TWeakObjectPtr`, `AddUniqueDynamic`, `NativeConstruct`, `FindComponentByClass`) déjà indexées.
- Entrée T004 de `doc/agents/editeur-contenu.md` : étapes écrites comme dans l'éditeur.
- ⚠️ À mettre à jour (orchestrateur, non bloquant) : §5 et §7 de l'entrée `gameplay-cpp` et le paragraphe « Compilation » de la correction disent encore « non compilé / non testé » → ajouter le résultat `Build.bat` de `169ad21` et renvoyer à ce rapport.

### Fichiers
- `git status` vide après mes tests (hors ce rapport et la fiche) : aucun `.uasset` / `.umap` modifié, rien sauvegardé. Script de lecture QA gardé hors dépôt (dossier temporaire de la session).

### Procédure de validation pour le développeur
1. Ouvrir `Lvl_FirstPerson`, **Play** (Alt+P). Console `²` : `Nettoyeur.AfficherScore 1` → texte jaune **100.0 %**.
2. `Nettoyeur.TestEtat BP_TacheSang_2 Invalide` (garde 2 + 7). Viser la tache devant vous (`BP_TacheSang_1`) : « E : Nettoyer », barre vide. **E** ×3 : 94,4 → 88,9 → 83,3 %, barre 25 / 50 / 75 %.
3. **Sans bouger la souris**, **E** une 4e fois : 77,8 %, le prompt **et** la barre disparaissent tout de suite, la tache finit de s'effacer ; « MISSION TERMINÉE ! » s'affiche (connu, T007). Re-**E** : rien ne change.
4. Viser l'autre tache (`BP_TacheSang_2`, Invalide) : pas de prompt. Sans bouger : `Nettoyeur.TestEtat BP_TacheSang_2 Active` → le prompt apparaît ; `Nettoyeur.TestIntensite BP_TacheSang_2 0.5` → barre à moitié et la tache s'efface à moitié.
5. `Nettoyeur.TestIntensite BP_PreuveNettoyable 0.5` puis `Nettoyeur.TestDetruire BP_TacheSang_1` : le score ne bouge pas à la destruction (D014).
6. **Grab / Lancer (non testés par QA)** : marcher jusqu'à `BP_ObjetGrab_Test1` (coin du niveau, vers −6 m / +16,5 m), le viser, **maintenir le clic gauche** pour le saisir (il flotte devant vous), puis **clic droit** (`IA_Lancer`) sans lâcher le gauche : il part en avant comme avant T004. Le prompt Nettoyer ne doit pas apparaître pendant la tenue.
7. Tirer la caisse `BP_ObjetPull_Test` en maintenant **R** : elle suit la visée, se relâche au lâcher de R.
8. Arrêter Play (Échap), relancer : 100 %, `Nettoyeur.Score` → `gravite retiree = 0.00`.

---

## QA T003 — Composant de preuve, registre global et score de détection — 2026-12-08
**Verdict :** ✅ Validé QA — en attente du développeur. Tous les scénarios de la fiche (a à k) donnent exactement les valeurs attendues ; aucun avertissement ni erreur du jeu dans le log. Points non bloquants listés en fin d'entrée pour l'orchestrateur.

### Périmètre
- Diff de T003 seul (`git diff 128a24f..bb92b96`, car la branche part de J001, D011) : 5 fichiers créés dans `Source/Nettoyeur/Evidence/` + documentation (journal `gameplay-cpp`, `notions.md`, fiches, `decisions.md`, `00_etat-projet.md`, `doc/design/catalogue-preuves.md`) + la suppression de `BP_FirstPersonCharacter_Backup.uasset` (commit ORG 2bb7a5b, hors T003, décidée par l'orchestrateur).
- **Aucun** fichier source existant modifié (`PreuveNettoyable.*`, `ComposantNettoyage.*`, `InteractionComponent.*`, `Nettoyeur.Build.cs` inchangés depuis 128a24f). Rien dans `Saved/`, `Intermediate/`, `Binaries/`, aucun `*.blend1`.
- Après mes tests : `git status` **vide** (aucun `.uasset` / `.umap` modifié, rien sauvegardé).

### Compilation
- Pas de recompilation (consigne : l'éditeur est ouvert sur la DLL compilée par l'orchestrateur, Build.bat `Result: Succeeded`, 0 erreur, 0 avertissement).
- Preuve indirecte que la DLL chargée est la bonne : les classes `unreal.EvidenceComponent` et `unreal.EvidenceSubsystem` existent dans le Python de l'éditeur, et les six commandes `Nettoyeur.*` répondent.

### Méthode de test (retraduite en gestes)
1. **Scénario a (zéro preuve)** : niveau `Lvl_FirstPerson` tel quel → **Play** → console : `Nettoyeur.Score`.
2. **Pose des preuves de test** (Play arrêté) : deux **Cubes** (Ajout rapide → Formes → Cube) placés dans le niveau, renommés `Test_Sang` et `Test_Empreinte` dans l'Organiseur ; sur chacun, Détails → **+ Ajouter** → **Evidence**, catégorie **Preuve** : `Test_Sang` = Sang / « Tache de sang » / Gravité 2 / Intensité 1 / Active ; `Test_Empreinte` = Empreinte / « Empreinte » / Gravité 7 / Intensité 1 / Active. *(Fait par MCP : `EditorActorSubsystem.spawn_actor_from_object` du cube `/Engine/BasicShapes/Cube`, puis `SubobjectDataSubsystem.add_new_subobject` avec la classe `EvidenceComponent` — c'est exactement le bouton « + Ajouter » du panneau Détails. Ajouter le composant à un acteur du monde de l'éditeur a marché sans problème, l'alternative en PIE n'a pas été nécessaire.)* Valeurs relues sur le composant avant Play : 2,0 / 1,0 / Active et 7,0 / 1,0 / Active.
3. **Play**, puis chaque commande envoyée au monde PIE (`SystemLibrary.execute_console_command(monde_PIE, ...)` = taper la commande dans la console `²` de la fenêtre de jeu). Une ligne `QA_CMD <commande>` est écrite avant chaque commande pour relire le log `Saved/Logs/Nettoyeur.log` dans l'ordre (filtre `LogPreuves`).
4. Fin : Play arrêté, les deux cubes supprimés (Organiseur → `Suppr`) → 71 acteurs, comme au départ. Niveau **non sauvegardé**.

### Critères d'acceptation (valeurs relevées dans `LogPreuves`)
| # | Commande | Attendu | Obtenu |
|---|---|---|---|
| a | `Nettoyeur.Score` sans preuve | 0,0 %, 0 preuve | **0.0 % (0 preuve(s))**, aucun plantage — aussi depuis le monde de l'éditeur (la commande retrouve seule le monde PIE) |
| b | `Nettoyeur.Score` | 100 %, intensités 1,00 | **100.0 %**, `[0] Test_Sang … Intensite=1.00 Contribution=2.00/2.00`, `[1] Test_Empreinte … 7.00/7.00` |
| c | `Nettoyeur.AfficherScore 1` | texte jaune | `Affichage du score : oui` ; **texte à l'écran non capturé** (voir plus bas) |
| d | `TestIntensite 0 0.5` | 88,9 % | **88.9 %** |
| e | `TestReduire 0 0.5` | 77,8 %, Neutralisee | **77.8 %**, `Intensite=0.00 Etat=Neutralisee Contribution=0.00/2.00` |
| f | `TestEtat 1 Masquee` | 0,0 % | **0.0 %** (`Contribution=0.00/7.00` : gravité gardée au total, conforme D013) |
| g | `TestEtat 1 Active`, `TestIntensite 1 5` | 77,8 %, intensité 1,00 | **77.8 %**, `Intensite=1.00` (bornée) |
| h | `TestEtat Test_Sang Invalide` (désignation par nom d'acteur) | 100,0 % | **100.0 %**, `Contribution=0.00/0.00` (hors total, conforme D013) |
| i | `TestEtat 0 Active`, `TestIntensite 0 1`, `TestIntensite Empreinte 0.5` (par NomAffiche) puis `TestDetruire 0` | 61,1 % puis 50,0 % | **61.1 %** puis `Destruction de Test_Sang` → **50.0 % (1 preuve(s))** ; `Nettoyeur.Score` ne liste plus le sang |
| j | Relance de Play, `TestReduire Test_Empreinte 1` | 22,2 % | **22.2 %**, empreinte Neutralisee |
| k | Arrêt de Play (affichage à l'écran actif) puis relance | pas d'erreur, départ 100 % | **100.0 % (2 preuve(s))** au départ, aucune ligne Warning/Error du jeu entre l'arrêt et la relance |

- [x] Une preuve neuve a une intensité entre 0 et 1 — b, g, et `TestIntensite 0 -1` → 0,00.
- [x] Le score change dès qu'on modifie l'intensité — d (recalcul dans la même image que la commande).
- [x] Une preuve neutralisée ne contribue plus — e, j.
- [x] Score borné 0..100, 0 % sans preuve, pas de division par zéro — a, et destruction de la **dernière** preuve → 0.0 % (0 preuve(s)).
- [x] Acteur détruit retiré du registre, score mis à jour — i.
- [x] Tests zéro / complète / partielle / neutralisée / deux gravités — a, b, d, e, j.
- [x] Compilation sans avertissement ; journal conforme — voir « Relecture documentation ».

### Non-régression
- Démarrage de Play (3 fois) : **aucune** ligne Warning / Error / Accessed None du jeu dans le log (la seule erreur de la session, `LogUtils: The Editor is currently in a play mode`, vient de mon propre appel Python à `get_editor_world()` pendant Play).
- Nettoyage : en PIE, `Essuyer()` appelé 4 fois sur `BP_PreuveNettoyable`, `BP_TacheSang_1` et `BP_TacheSang_2` → `EstNettoyee` = vrai, `ProgressionNettoyage` = 1,0, puis après le fondu `bHidden` = vrai et collision de l'acteur coupée, pour les trois. Aucun composant Evidence sur ces acteurs (pas de doublon avant T004, conforme à la fiche).
- Grab / Pull / Lancer : non retestés en jeu ; **code inchangé** par T003 (aucune modification de `InteractionComponent.*` depuis 128a24f) et aucune erreur au BeginPlay.

### Cas limites testés
| Commande | Résultat |
|---|---|
| `TestIntensite` (sans argument), `TestIntensite 0`, `TestIntensite 0 abc` | Warning « Usage : … », rien ne change |
| `TestIntensite 9 0.5`, `TestIntensite Inconnu 0.5`, `TestDetruire 3` | Warning « Preuve introuvable », rien ne change |
| `TestDetruire` (sans argument) | Warning « Usage » |
| `TestEtat 0 Revelee` | Warning « Etat inconnu » ; `TestEtat 0 masquee` (minuscules) accepté |
| `TestReduire 0 -0.3` | sans effet (quantité ≤ 0) |
| `TestReduire` sur une preuve **Masquée** | sans effet (seule une preuve Active se nettoie) |
| `TestReduire 0 5` puis `TestReduire 0 0.1` | intensité bornée à 0 → Neutralisee ; 2e appel sans effet (double appui) |
| `AfficherScore` sans argument, deux fois | bascule non → oui |
| Destruction de la dernière preuve | 0.0 %, 0 preuve, pas de division par zéro |
| Commande envoyée au monde de l'éditeur pendant Play | retrouve le monde PIE |

### Relecture code (piste code)
- **Conforme** : pas de Tick (`bCanEverTick = false`, pas de Tick dans le Subsystem) ; registre en `TWeakObjectPtr` + `RemoveAll` des pointeurs morts ; `AddUnique` contre le double enregistrement ; enregistrement au `BeginPlay`, retrait à l'`EndPlay` avant `Super::EndPlay` ; pas de recalcul pendant le `bIsTearingDown` ; message à l'écran retiré au `Deinitialize` ; dénominateur testé contre `UE_KINDA_SMALL_NUMBER` + `Clamp(0,100)` ; formule commentée avec exemple chiffré ; `DoesSupportWorldType` = Game/PIE ; commandes console dans `#if !UE_BUILD_SHIPPING` et namespace anonyme ; toutes les entrées des commandes vérifiées (nombre, index, nom, état) ; règles Masquée/Invalide écrites à un seul endroit (`GetContributionScore` / `GetContributionMaximale`) et conformes à **D013** et au GDD §5.5 ; `NomAffiche` présent ; pas de Data Asset (conforme §10.2) ; identifiants sans accents.
- **Remarques non bloquantes (pour l'orchestrateur / T004)** :
  1. **Destruction et total maximal** : une preuve détruite sort aussi du dénominateur. Détruire une preuve **déjà neutralisée** fait donc **monter** le score (ex. sang neutralisé 0/2 + empreinte 3,5/7 = 38,9 % → on détruit le sang → 3,5/7 = 50 %). Le GDD §5.5 dit que le total maximal se calcule « à partir des traces attendues dans la mission ». Sans conséquence en T003 (rien ne détruit de preuve en jeu), mais à trancher avant que T004/T006/T007 puissent détruire ou retirer des preuves (ex. figer le total au début de mission, ou garder les preuves détruites dans le total).
  2. `DefinirEtat(Active)` sur une preuve neutralisée la rend Active avec intensité 0 (contribution 0) : état incohérent possible, accessible seulement par les commandes de debug. À garder en tête pour T004.
  3. `GetPreuves()` est un nœud **pur** en Blueprint (const + BlueprintCallable) : documenté, acceptable.

### Relecture documentation
- Entrée T003 de `doc/agents/gameplay-cpp.md` : toutes les sections du modèle présentes (« Aucun » pour l'export) ; explications fichier par fichier, tableau des règles par état, formule avec exemples, procédure de test dans la fiche.
- Notions nouvelles expliquées **et** ajoutées à `doc/notions.md` avec ancres valides : World Subsystem, `TWeakObjectPtr`, `AddOnScreenDebugMessage`, catégorie de log, commande console, réflexion des enums / template, namespace anonyme / `UE_BUILD_SHIPPING`, compléments `TArray`. Notions déjà connues liées (BeginPlay, EndPlay, delegate dynamique multicast, déclaration anticipée, FText, lambda, source unique) : toutes les ancres existent.
- ⚠️ À mettre à jour (orchestrateur, non bloquant) : §5 et §7 du journal `gameplay-cpp` disent encore « Compilation : non lancée » ; ajouter le résultat de Build.bat de l'orchestrateur.

### Limites de mon test
- **Capture du texte jaune** (`Nettoyeur.AfficherScore 1`) : `ue_screenshot` rend la scène sans les messages de debug ; non obtenue. L'appel `AddOnScreenDebugMessage` est relu dans le code et la commande répond « oui » → à voir par le développeur (étape 3 ci-dessous).
- Le Subsystem n'est pas accessible depuis le Python de l'éditeur (`World.get_subsystem` n'existe pas) : `OnScoreChanged` n'a pas été écouté directement ; son appel est relu dans le code.

### Procédure de validation pour le développeur
1. Dans `Lvl_FirstPerson`, poser deux cubes `Test_Sang` (Evidence : Sang, « Tache de sang », Gravité 2) et `Test_Empreinte` (Empreinte, « Empreinte », Gravité 7) comme dans la fiche T003 §1. **Ne pas sauvegarder** le niveau.
2. **Play** (Alt+P), console `²` : `Nettoyeur.Score` → 100,0 %, deux preuves.
3. `Nettoyeur.AfficherScore 1` → **vérifier le texte jaune en haut à gauche** (score + 2 lignes).
4. `Nettoyeur.TestIntensite 0 0.5` → le texte passe à **88,9 %** tout de suite ; `Nettoyeur.TestReduire 0 0.5` → **77,8 %** ; `Nettoyeur.TestDetruire 1` → le cube empreinte disparaît, **0,0 %** (seul reste le sang neutralisé).
5. Échap pour arrêter : **le texte jaune doit disparaître** ; relancer Play : 100 % au départ, rien d'affiché tant qu'on ne retape pas la commande.
6. Viser une tache de sang, appuyer 4 fois sur **E** → elle s'efface et disparaît comme avant ; Grab / lancer un objet comme avant.
7. Arrêter Play, supprimer les deux cubes (Organiseur → `Suppr`), vérifier dans GitHub Desktop / `git status` qu'aucun `.umap` / `.uasset` n'est modifié.

---

## QA J001 — Tache de sang animée nettoyable — 2026-11-16
**Verdict :** ✅ Validé QA — en attente du développeur. Aucun problème bloquant dans le périmètre J001. Un point **bloquant pour le commit** (hors périmètre, pour l'orchestrateur) : voir « Périmètre ». Restent pour le développeur : la vraie touche E au clavier, l'aspect visuel, le compte rendu (en cours, orchestrateur).

### Périmètre
- Fichiers J001 conformes à la fiche : `Art/**` (TacheSang + `.gitkeep`), `PreuveNettoyable.h/.cpp`, `SM_TacheSang`, 3 textures, `M_TacheSang`, `MI_TacheSang`, `BP_TacheSang`, 2 acteurs (`2/O5` = `BP_TacheSang_1`, `B/NR` = `BP_TacheSang_2`, vérifié par MCP), 43 captures + `prompts.md`, journaux. Rien dans `Saved/`, `Intermediate/`, `Binaries/` ; aucun asset « sale » dans l'éditeur avant et après mes tests.
- `Art/Sources/Props/SM_TacheSang.blend1` existe sur le disque mais est ignoré par Git… **grâce au `.gitignore` non commité** (hors J001).
- ⚠️ **Bloquant pour le commit (orchestrateur)** : les règles LFS de `*.blend`, `*.fbx`, `*.png` ne sont que dans le `.gitattributes` **de travail** (HEAD ne gère en LFS que `uasset`/`umap`). Si J001 est commité sans `.gitattributes` (et `.gitignore`), le `.blend`, le `.fbx`, les 3 PNG de `Art/Textures/` et les 43 captures partent en Git normal. Committer `.gitattributes` + `.gitignore` **avant ou avec** J001.
- Hors J001, laissés tels quels : `.claude/agents/*`, `CLAUDE.md`, `doc/CONVENTION.md`, `doc/decisions.md`, `doc/art/`, fiches A001–A003, `PointLight_Orange` (`0/I6`).
- `Art/Sources/Props/SM_TacheSang_textures.py` : script lisible, non prévu explicitement par la fiche ; contient un chemin **absolu** (`DOSSIER = C:\Users\...`) — à rendre relatif un jour (remarque, non bloquant).

### Compilation
- Éditeur ouvert : pas de recompilation (consigne). Relu le log UBT (`%LOCALAPPDATA%\UnrealBuildTool\Log.txt`, 20:17) de la compilation de l'orchestrateur : UHT relancé pour `PreuveNettoyable.h` avec `-WarningsAsErrors`, `[1/6] Compile PreuveNettoyable.cpp`, **`Result: Succeeded`**, 0 ligne `warning`/`error`.
- Output Log pendant mon PIE : aucun avertissement ni erreur du jeu (seulement mes propres erreurs de script Python).
- Avertissement ancien à 19:33 : « Failed to compile Material M_TacheSang » = 1re compilation (Sampler Type), corrigée par `rendu` (documentée) ; plus aucun échec ensuite, la tache s'affiche en PIE.

### Critères d'acceptation
- [x] Blender conforme, budgets — journal + vérifié côté Unreal : 1 488 triangles (823 sommets), 3 textures 1024², 1 slot. Pas de vérification directe dans Blender (pas nécessaire : FBX et import concordent).
- [x] Taille / orientation — MCP : bornes X −30 → 30, Y −22,5 → 22,5, Z 0 → 0,28 cm ; Nanite non ; collision = **1 boîte 60 × 45 × 2 cm, centre Z = 1** (de 0 à 2 cm), pas de convexe.
- [x] Prompt + barre — focus réel (`GetCurrentFocus`) obtenu sur les deux taches, `CanFocusPerform(Wipe)` = vrai. Prompt vu par `rendu` (capture 23) ; je n'ai pas fait de capture de fenêtre PIE (`ue_screenshot` ne montre pas le widget).
- [x] Fondu ~0,4 s, disparition à la fin — PIE, relevé par image (l'éditeur en arrière-plan tourne à ~3 i/s, d'où un pas de 0,333 s) :
  - 1er appui : `ProgressionNettoyage` = 0,25 tout de suite ; affiché 0,2083 à +0,333 s (= 0,25 × 0,333/0,4, vitesse constante exacte), 0,25 à l'image suivante, **Tick éteint** ensuite ;
  - 2 appuis rapides (2e et 3e, à une image d'écart) : 0,4583 → recalcul de la vitesse → 0,7014 → 0,75, **pas de saut**, fin ≤ 0,4 s après le dernier appui ;
  - 4e appui + **5e appui pendant le fondu** (via `TenterNettoyage`) : état reste 1,0, animation non relancée ; à la fin : `hidden` = vrai, collision coupée, Tick éteint, focus → sol (`StaticMeshActor_59`) ;
  - l'autre tache garde 0 et son propre MID (indépendance vérifiée).
  - **Pas testé avec la vraie touche E** → développeur.
- [x] Cube comme avant — PIE, focus réel sur le cube : 0,25 / 0,5 / 0,75 sans changement, au 4e caché + collision coupée **dans le même appel** ; matériau resté `M_Tache` (aucun MID), Tick jamais allumé ; 5e appui sans effet.
- [x] Compilation sans avertissement — voir ci-dessus.
- [ ] Captures + compte rendu — 16 captures Blender + 27 Unreal présentes et légendées dans les journaux ; `compte-rendu` en cours de rédaction par l'orchestrateur (non relu par moi, consigne).

### Non-régression
- Nettoyage du cube : OK (ci-dessus). Prompt / focus : OK. `UComposantNettoyage` inchangé ; le delegate diffuse toujours `ProgressionNettoyage` (l'état, immédiat).
- Grab/Pull/lancer : non retestés en jeu (code non modifié par J001). Test de chute : `BP_ObjetGrab_Test1` placé (en PIE, non enregistré) 50 cm au-dessus de `BP_TacheSang_2` → se pose **sur le sol à Z = 210,0**, pas sur la tache (la tache ignore PhysicsBody/WorldDynamic).
- ⚠️ À observer : la trace de suivi du sol du **Pull** (`InteractionComponent.cpp` l. 299, canal Visibility) touche la boîte de 2 cm : un objet tiré au-dessus d'une tache montera de ~2 cm pendant le passage. Petit, à juger par le développeur.

### Cas limites testés
- Pas de paramètre dans le matériau (cube) → chemin immédiat, aucun message ✔.
- Double appui pendant une animation ✔ ; appui après nettoyage complet ✔ ; appui pendant le dernier fondu ✔.
- Lecture du code : `MeshPreuve` nul ou matériau nul → `return` avant tout accès ✔ ; `NomParametreProgression` = None → pas de MID ✔ ; `DureeAnimationEssuyage` = 0 → chemin immédiat (pas de division par zéro) ✔ (non testé en jeu).
- Non testés : tache détruite pendant le fondu (aucun code ne détruit une preuve aujourd'hui), durée 0 en jeu.

### Relecture code
- `PreuveNettoyable.h/.cpp` lisibles, commentés en français, sans accent dans les identifiants. MID créé **seulement** si le paramètre existe (`GetAllScalarParameterInfo` + `ContainsByPredicate`) ✔ ; `bCanEverTick = true`, `bStartWithTickEnabled = false`, Tick allumé dans `Essuyer()` et éteint à l'arrivée ✔ ; `FInterpConstantTo` + recopie exacte de la cible ✔ ; masquage + collision à la fin du fondu ✔ ; état / apparence séparés (GDD §5.2) ✔.
- `UPROPERTY` : `NomParametreProgression` / `DureeAnimationEssuyage` EditAnywhere + Category « Nettoyage|Apparence », `ClampMin 0` ✔ ; `ProgressionAffichee` VisibleInstanceOnly Transient ✔ ; `MateriauDynamique` `UPROPERTY(Transient)` (protégé du GC) ✔. Pas de DrawDebug, pas de doublon (seule classe qui anime un paramètre).
- Remarques non bloquantes : (1) `BeginPlay` crée le MID **après** `Super::BeginPlay()`, donc après l'*Event BeginPlay* d'un Blueprint enfant (sans effet aujourd'hui, aucun graphe) ; (2) la collision reste active pendant le dernier fondu (choix documenté : prompt visible 0,4 s de plus).

### Checklist d'asset (piste art)
- [x] Source et export : `Art/Sources/Props/SM_TacheSang.blend`, `Art/Export/Props/SM_TacheSang.fbx`, `Art/Textures/T_TacheSang_{BC,ORM,Masque}.png` aux bons emplacements ; `git check-attr` → lfs (avec le `.gitattributes` de travail, voir Périmètre). `git lfs ls-files` ne les liste pas encore (non ajoutés).
- [x] Dans Blender : pas d'inspection MCP Blender par moi ; valeurs du journal concordantes avec l'import (dimensions, triangles, 1 UV, 1 matériau). Pas d'`UCX_` : justifié (preuve non physique), collision boîte faite dans Unreal.
- [x] Dans Unreal : textures BC sRGB/Default, ORM sans sRGB/Masks, Masque sans sRGB/Grayscale ; Sampler Types Color / Masks / Linear Grayscale ✔. `M_TacheSang` Masked, Clip 0,5, paramètres `Progression` (défaut 0) + 5 scalaires + `TeinteSang` ; `MI_TacheSang` parent `M_TacheSang`, 0 surcharge. `BP_TacheSang` : enfant de `BP_PreuveNettoyable`, `SM_TacheSang`, échelle 1, Élément 0 = `MI_TacheSang`, Custom Query Only / WorldDynamic, **Block sur Visibility seulement** (Camera, Pawn, WorldStatic, WorldDynamic, PhysicsBody = Ignore), Cast Shadow non, Start with Tick Enabled = faux, profil [Wipe].
- [x] Acteurs : `BP_TacheSang_1` (150, 0, 210,1) et `_2` (−60, −150, 210,1, lacet 35°), échelle 1, sol mesuré à 210,0 sous chacune (1 mm d'écart anti z-fighting).
- [ ] Remarque : le slot du mesh `SM_TacheSang` garde `WorldGridMaterial` (seule la surcharge du Blueprint pose `MI_TacheSang`) ; une tache posée hors `BP_TacheSang` serait en damier. Facultatif.
- Lisibilité (charte §1) : capture PIE à 50 % : flaque rouge très sombre bien lisible sur le sol, mais `PointLight_Orange` écrase les couleurs ; bande de bord peu perceptible. À juger par le développeur.

### Relecture documentation
- Les 4 entrées J001 suivent le modèle (HEAD) : objectif, GDD, branche, fichiers, implémentation, configuration, étapes, tests, Git, résultat. Les actions MCP sont retraduites en clics/raccourcis et résumées dans un tableau « demande → résultat → équivalent manuel » (`editeur-contenu` §8, `rendu` §8, `blender-modelisation` §8). Étapes Blender écrites en gestes (menus FR + raccourcis) ✔.
- `doc/notions.md` : 21 notions ajoutées ; toutes les ancres `#notion-…` des journaux `gameplay-cpp`, `editeur-contenu`, `rendu` existent ✔. Les 12 notions Blender pointent vers `blender-modelisation.md` **sans ancre** (« J001 §9 ») : fonctionnel mais moins précis — ajouter des `<a id>` serait mieux (remarque).
- Écarts mineurs : `blender-modelisation` nomme ses sections « 2. Construction », « 8. MCP », « 9. Notions » (ordre/intitulés différents du modèle, contenu complet) ; `editeur-contenu` n'a pas de section « 4 bis Export / import » exigée par la **version de travail** de `CONVENTION.md` (non commitée) — l'import est bien détaillé en §4.1 ; `gameplay-cpp` §5 renvoie à « `CLAUDE.md` §6 » pour Build.bat (c'est le §7 dans la version actuelle) et dit encore « compilation en attente » (faite depuis par l'orchestrateur).
- Liens d'ancres T000 (anciens, hors J001) de `gameplay-cpp` vers `editeur-contenu` reposent sur des titres auto-générés, pas sur des `<a id>` (non J001).

### Procédure de validation pour le développeur
1. Unreal ouvert sur `Lvl_FirstPerson` → **Jouer** (`Alt+P`). Les taches : devant toi (+X, 1,5 m) et à droite-arrière (−60, −150).
2. Vise la tache 1 → « E : Nettoyer » + barre. Vise aussi son **bord proche**.
3. Appuie **E** 4 fois, lentement : à chaque appui la barre saute d'un quart et la tache s'efface en ~0,4 s des bords vers le centre (les gouttes partent au 1er) ; au 4e, elle finit de s'effacer puis disparaît, le prompt part ~0,4 s après, la visée passe au sol.
4. Tache 2 : **E E** très vite → pas de saut visuel ; puis E jusqu'au bout et un 5e E pendant le dernier fondu → rien ne change.
5. Cube `BP_PreuveNettoyable` (il est en partie caché sous la caisse `BP_ObjetPull_Test`) : 4 × E → disparition **immédiate** au 4e, comme avant.
6. Prends la caisse Grab, lâche-la au-dessus d'une tache non nettoyée → elle doit tomber **sur le sol**, pas 2 cm au-dessus. Tire (Pull) un objet par-dessus une tache → regarde s'il « saute » de ~2 cm ; dis-moi si c'est gênant.
7. Marche sur une tache : aucun obstacle.
8. Aspect : la tache est-elle lisible, crédible ? La bande sombre au bord de l'effacement se voit-elle ? (la lumière orange fausse les couleurs).
9. Avant le commit : faire committer `.gitattributes` (+ `.gitignore`) avec ou avant J001 (LFS des `.blend` / `.fbx` / `.png`).

---

## QA T002 — Lancer un objet tenu — 2026-11-16
**Verdict :** ✅ Validé QA pour tout ce qui est vérifiable sans lancer le jeu (compilation, code, assets lus hors éditeur, périmètre, doc). Le graphe de `BP_FirstPersonCharacter` **n'est pas monté** (laissé au développeur, normal) et **aucun test en jeu n'a été fait** (éditeur fermé, pas d'EngineWire) : 5 critères sur 6 restent à valider par le développeur (procédure en bas).

### Compilation
- Méthode : éditeur fermé, PowerShell, `Build.bat NettoyeurEditor Win64 Development -Project=... -WaitMutex` (commande de `CLAUDE.md` §6).
- Résultat : **`Result: Succeeded`** en 17,3 s. UHT : 3 fichiers générés (`-WarningsAsErrors` actif, aucune erreur). 8 actions : `PersonnageNettoyeur.cpp`, `InteractionComponent.cpp`, `ComposantNettoyage.cpp`, `WidgetInteraction.cpp`, `Module.Nettoyeur.gen.cpp`, link `.lib` + `.dll`, metadata. **0 erreur, 0 avertissement** (la seule ligne en plus est le message normal de l'éditeur de liens « Création de la bibliothèque … .lib et de l'objet … .exp »).

### Critères d'acceptation
- [ ] Saisir `BP_ObjetGrab_Test1` puis lancer → part vers l'avant de la caméra et retombe — **non testé en jeu**. Code conforme : direction = `GetViewPoint` (rotation de la caméra du PlayerController) lue **avant** `ReleaseGrab()`, puis `AddImpulse(Direction × Vitesse, NAME_None, bVelChange = true)` sur le composant tenu. Asset : profil [Grab, Launch], Simulate Physics, masse imposée → 15000 / 25 = 600 cm/s attendus.
- [ ] Objet sans `Launch` → comportement documenté — **non testé en jeu**. Code : `ActorAllows(HeldComponent->GetOwner(), Launch)` faux → `return` avant `ReleaseGrab` ⇒ l'objet **reste tenu** (choix documenté `gameplay-cpp.md` T002 §2.1 point 2 ; à reporter dans `decisions.md` par l'orchestrateur).
- [ ] Lancer sans objet tenu → rien, aucune erreur — **non testé en jeu**. Code : première ligne `if (!IsHoldingObject() || !bIsGrabbing) return;` ; `IsHoldingObject()` vérifie `PhysicsHandle` avant de le déréférencer ; aucun `UE_LOG` dans `Launch`.
- [ ] Ne traverse pas les murs à force maximale — **non testé en jeu**. Code : vitesse plafonnée (`MaxLaunchSpeed`, `ClampMax = 5000`) + `SetUseCCD(true)` avant l'impulsion. Instance placée à 1,3 m du muret nord (lu dans le fichier d'acteur, voir Assets).
- [ ] Grab, Pull, Release, nettoyage inchangés — **non testé en jeu**. Relecture : voir « Non-régression » ; aucun risque bloquant trouvé, deux changements de sensation à surveiller (dette n° 9 et 10).
- [x] Journal conforme (impulsion, masse, `AddImpulse`, Input Action / Mapping Context) — `gameplay-cpp.md` T002 : notions *Impulsion, masse et AddImpulse*, *CCD*, *static*, *constexpr*, *IsValid*, *Bounds* expliquées avec ancre ; `editeur-contenu.md` T002 : *Changer la racine*, *Masse imposée* ; Input Action / Mapping Context déjà dans `notions.md` (T000) et liés ; les 9 nouvelles lignes de `notions.md` pointent vers des ancres existantes (vérifié par recherche des `id="notion-…"`).

### Non-régression (relecture, sans jeu)
- **Visée** : même sweep, même portée ; seul ajout `CurrentFocusComponent = bHit ? Hit.GetComponent() : nullptr`, remis à nul aussi dans la branche « pas de PlayerController ». **Aucun nouveau trace de visée** (`Launch` n'en fait aucun). `OnFocusChanged` toujours piloté par l'acteur.
- **Pull validé en T001** : `GetFocusPrimitive` préfère le composant touché **s'il est `IsValid`, appartient à la cible et simule** ; sinon la racine comme avant. Pour `BP_ObjetPull_Test` (racine = mesh simulé) le composant renvoyé est le même qu'avant.
- **Recherche du sol (dette n° 9)** : boucle de `LineTraceSingleByChannel` bornée par `constexpr MaxGroundTraces = 8`, `AddIgnoredComponent` sur chaque objet simulé rencontré ; sortie sur « rien touché » (→ lâché, bord de vide, comme avant) ou premier bloquant non simulé (sol). Toujours terminante. Cas courant : 1 trace.
- **Dette n° 10** : `FInterpTo` de Z supprimé, reste un seul `VInterpTo` ⇒ en montée de plateforme, l'objet tiré monte plus lentement qu'avant : **à vérifier en jeu** (point 8 ci-dessous).
- **Dette n° 11** : `OriginToBottom = Loc.Z − (Bounds.Origin.Z − Bounds.BoxExtent.Z)` ; pour un pivot centré, égal à l'ancien `BoxExtent.Z`. Pour `BP_ObjetGrab_Test1` (`SM_Cube`, pivot à la base), la valeur est ~0, ce qui est juste.
- **Dette n° 12** : `FindComponentByClass<UPhysicsHandleComponent>()` au `BeginPlay` seulement si aucun handle fourni ; avertissement sinon. `APersonnageNettoyeur` fournit toujours le sien ⇒ l'avertissement ne doit **pas** apparaître (point 10).
- **Relâchement** : `Launch` passe par `ReleaseGrab()` ⇒ `ReleaseComponent()`, `bIsGrabbing = false`, `OnHoldChanged(false)` ⇒ le prompt de `UWidgetInteraction` réapparaît comme pour un relâchement normal. Le pointeur local `HeldComponent` est pris avant (`GrabbedComponent` repasse à nul).
- **Nettoyage** : `ComposantNettoyage.cpp` recompilé (unity/adaptive build) mais **non modifié** par T002 (diff vide).

### Cas limites testés (par relecture du code)
- Pas de cible / rien tenu → `return` immédiat. Double appui clic droit → le 2ᵉ appel ne tient plus rien → `return`.
- Objet tiré en Pull → `bIsGrabbing` faux → rien, l'objet reste tiré.
- Visée qui change pendant la tenue → le profil lu est celui de l'objet **tenu**, pas de la cible visée (`ActorAllows` sur `HeldComponent->GetOwner()`).
- Masse ≈ 0 → `MaxLaunchSpeed` (pas de division par zéro). `LaunchImpulse = 0` → l'objet est seulement lâché (vitesse 0) ; acceptable.
- Pas de PlayerController → `GetViewPoint` renvoie la rotation de l'acteur (sorties toujours initialisées) ; impossible en pratique puisqu'un Grab demande déjà la visée.
- Composant visé détruit entre deux images → `IsValid(CurrentFocusComponent)` faux → retombe sur la racine.
- Pile de plus de 7 objets physiques sous l'objet tiré → aucun sol trouvé → objet lâché (borne assumée, documentée).

### Relecture code
- Lisible, commenté en français, identifiants sans accents, UTF-8. `UPROPERTY` avec `Category` et `ClampMin/ClampMax`. Pointeurs vérifiés avant usage. Pas de nouveau `Tick` ni `DrawDebug` (le debug existant reste derrière `bAfficherDebug`). Pas de doublon : `ActorAllows` factorise la lecture du profil, `CanFocusPerform` l'appelle. Respect de `decisions.md` (logique en C++, réglages éditables, visée unique de T001).
- Remarques (non bloquantes) :
  1. La CCD reste active sur un objet après son premier lancer (assumé et documenté §7 du journal ; coût négligeable aujourd'hui).
  2. Les trois choix (masse + plafond, CCD par code, profil sans Launch → reste tenu) sont proposés mais **pas encore inscrits** dans `doc/decisions.md` : à faire par l'orchestrateur.
- **Périmètre** : fichiers T002 modifiés = `InteractionComponent.h/.cpp`, `IA_Lancer` (nouveau), `IMC_Default`, `BP_ObjetGrab_Test1`, fichier d'acteur `…/3/6N/8BSGYZCK9EMQ2EXLYF0DEW.uasset` (nouveau), journaux, `notions.md`, fiche. `PersonnageNettoyeur.*` et `BP_FirstPersonCharacter` non touchés. Rien dans `Saved/`, `Intermediate/`, `Binaries/` n'est suivi. **Hors T002** (autre piste, ignorés) : `.gitattributes`, `.gitignore`, `CLAUDE.md`, `doc/CONVENTION.md`, `doc/decisions.md`, `.claude/agents/editeur-contenu.md`, `.claude/agents/qa.md`, `.claude/agents/rendu.md`, `.claude/agents/blender-*.md`, `doc/agents/blender-*.md`, `doc/art/`, `doc/taches/A001-A003`, PointLight `…/0/I6/`. À séparer au moment des commits.

### Assets (lus hors éditeur, comparaison des chaînes avec la version HEAD via Git LFS)
- `IA_Lancer` : nouvel asset `/Game/Input/Actions/IA_Lancer`, aucun `ValueType` explicite ⇒ valeur par défaut *Digital (bool)*. ✔
- `IMC_Default` : seules différences avec HEAD = `IA_Lancer` et `RightMouseButton` ajoutés ; `LeftMouseButton` (Grab) et toutes les autres touches toujours présentes. ✔ (Le nombre exact de 16 lignes n'est pas lisible ainsi : à confirmer à l'œil, point 1 de la procédure.)
- `BP_ObjetGrab_Test1` : `GeometryCollection*` et `/Script/GeometryCollectionEngine` disparus ; `StaticMeshComponent` `SM_Cube`, `bSimulatePhysics`, `PhysicsActor`, `bOverrideMass` + `MassInKgOverride`, `RelativeScale3D`, `EInteractionType::Grab` + `EInteractionType::Launch`, `Pull` disparu. ✔ Conforme à `editeur-contenu.md` §4.3.
- Fichier d'acteur `…/3/6N/…` : instance de `BP_ObjetGrab_Test1` dans `Lvl_FirstPerson`. ✔ Seul `BP_ObjetGrab_Test1` et ce fichier le référencent.

### Relecture documentation
- Les deux entrées T002 ont les 7 sections du modèle (`CONVENTION.md` §5), les sections vides écrites « Aucune ». Étapes éditeur écrites en clics (actions MCP retraduites, `editeur-contenu.md` §4.1 à 4.4), graphe décrit nœud par nœud (§4.5). Le *pourquoi* est expliqué pour chaque choix (masse, plafond, CCD, racine, 25 kg, emplacement). Les morceaux de code non triviaux (`KINDA_SMALL_NUMBER`, `AddIgnoredComponent`, `GetNameSafe`, formule de `OriginToBottom`) sont expliqués sur place.
- `CONVENTION.md` : la copie de travail (modifiée par la piste art) n'ajoute que des règles Blender et renomme la section 4 en « Étapes dans l'éditeur (Unreal et/ou Blender) » ; rien qui change l'évaluation de T002, qui est conforme aux deux versions.
- À mettre à jour après les tests : §5 des deux journaux disent « compilation non faite » (c'est maintenant fait, voir ci-dessus) ; le statut de la fiche.

### Procédure de validation pour le développeur
1. **Rouvrir l'éditeur** (le C++ vient d'être compilé : la DLL contient `Launch`). Vérifier dans l'**Output Log** (Fenêtre → Output Log) qu'il n'y a **aucune** ligne « InteractionComponent : aucun Physics Handle… » une fois en jeu (point 10 de la fiche).
2. Ouvrir `Content/Input/IMC_Default` : **16** lignes de *Mappings*, la dernière = `IA_Lancer` ← *Right Mouse Button* ; fermer sans enregistrer.
3. Ouvrir `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → **Event Graph**, et monter le graphe de `editeur-contenu.md` T002 §4.5 :
   - a) clic droit → **EnhancedInputAction IA_Lancer** ; glisser **InteractionComponent** depuis le panneau Composants → **Get** ; depuis sa broche bleue, tirer un fil → **Launch**. Relier **Started** → exec de *Launch*, **Interaction Component** → **Target**.
   - b) bloc Grab existant (`Ctrl+F` « IA_Grab ») : **Completed** → exec d'entrée de **Release Grab** ; **Canceled** → la même broche ; vérifier que **Target** de *Release Grab* est relié à *Interaction Component*.
   - c) **Compile** (vert) puis **Save**. Faire une capture des deux blocs pour le dossier.
4. **Play** dans `Lvl_FirstPerson`. Descendre la rampe nord jusqu'à la caisse grise de 40 cm devant le muret.
5. Viser la caisse : prompt **« Clic gauche : Saisir »** (une seule ligne). *Attendu : oui.*
6. Tenir le clic gauche : la caisse est saisie et suit la caméra, le prompt **disparaît**. Relâcher le clic gauche : elle tombe, le prompt revient.
7. Saisir de nouveau, viser vers le haut au loin, **clic droit** : la caisse part dans la direction de la caméra (~6 m/s), retombe ; le prompt revient. Recommencer en visant à gauche, à droite, vers le bas.
8. Saisir, se placer face au muret à environ 1 m, **clic droit** : la caisse rebondit, **ne traverse pas**. Recommencer avec *InteractionComponent* (dans `BP_FirstPersonCharacter`) → *Interaction | Lancer* → `Max Launch Speed` = **5000** et `Launch Impulse` = **200000** (pour atteindre le plafond avec 25 kg), sans enregistrer : toujours pas de traversée. Remettre les valeurs (15000 / 1500) ou fermer sans enregistrer.
9. Sans rien tenir, **clic droit** plusieurs fois : rien ne se passe, aucune ligne rouge ou jaune dans l'Output Log.
10. Tirer `BP_ObjetPull_Test` (**R** maintenu) puis **clic droit** : rien, l'objet reste tiré. Continuer : il glisse au sol, est lâché au bord d'un vide, et monte sur une plateforme sans accrocher (dette n° 10 : il peut monter un peu plus lentement qu'avant).
11. Dette n° 9 : en tirant `BP_ObjetPull_Test`, le faire passer contre / au-dessus de la caisse `BP_ObjetGrab_Test1` : il **n'est plus lâché**, il la pousse.
12. Objet sans Launch : dans l'Organiseur, sélectionner l'instance `BP_ObjetGrab_Test1` → *InteractionProfile* → retirer *Lancer* (sans enregistrer), Play, saisir puis clic droit : la caisse **reste tenue**. Remettre / ne pas enregistrer.
13. Objet lourd (facultatif) : sur l'instance, *Mass (kg)* = 50 (sans enregistrer) → le lancer part nettement moins loin (300 cm/s).
14. Nettoyage : viser une `BP_PreuveNettoyable`, **E** ×4 → elle disparaît. Saut (Espace) impossible pendant qu'on tient un objet.
15. Si tout est conforme : cocher les critères restants de la fiche et donner ta validation à l'orchestrateur.

---

## QA T001 (extension) — Prompt par interaction — 2026-11-16
**Verdict :** ✅ Validé QA pour tout ce qui est vérifiable sans lancer le jeu (compilation, code, périmètre, doc). Le reparentage de `WBP_Interaction` et les tests en jeu **n'ont pas été faits** (éditeur fermé, pas de MCP) : ils restent au développeur (procédure en bas).

**Branche :** `tache/T001-unifier-visee` (pas de changement de branche, aucun commit). Partie principale déjà commitée (`914ffe9`) ; l'extension est non commitée.

### Compilation
- Éditeur fermé. Build.bat (`CLAUDE.md` §6) lancé depuis PowerShell.
- UBT : `Invalidating makefile for NettoyeurEditor (source file added)` → UHT `-WarningsAsErrors` : `7 files written`, aucun message → `[1/8]`–`[5/8] Compile` (`PersonnageNettoyeur.cpp`, `InteractionComponent.cpp`, `ComposantNettoyage.cpp`, `Module.Nettoyeur.gen.cpp`, `WidgetInteraction.cpp`) → `Link` `.lib` / `.dll` → `WriteMetadata`.
- **`Result: Succeeded`, 0 erreur, 0 ligne `warning`.** Les fichiers modifiés ont réellement été recompilés : la sortie prouve l'absence d'avertissement.

### Périmètre
- Modifiés / créés : `WidgetInteraction.h/.cpp` (nouveaux), `InteractionComponent.h/.cpp`, `ComposantNettoyage.h/.cpp` (tous autorisés) ; `InteractionProfileComponent` non touché (justifié au journal §2.2) ; `doc/agents/gameplay-cpp.md`, `doc/notions.md`, la fiche.
- Assets modifiés **par le développeur** dans l'éditeur (B1), comparés à la version `HEAD` (récupérée par `git lfs smudge`, puis comparaison des noms lisibles contenus dans les deux fichiers) :
  - `BP_FirstPersonCharacter.uasset` : disparition de `LineTraceSingle`, `PrintString`, `BreakHitResult`, `DrawDebugType`… (bloc mort supprimé) ; `NewVar` → **`WidgetInteraction`** (variable renommée). Aucun autre nom ajouté. `DefinirWidgetInteraction`, `MettreAJourProgression`, `AfficherMissionTerminee`, `K2Node_CreateWidget` toujours présents.
  - `WBP_Interaction.uasset` : seuls `PrintString`, `Conv_DoubleToString` et leurs pins ont disparu (les 2 Print String de `MettreAJourProgression`). Parent encore `UserWidget` (non reparenté, attendu).
- Non suivi : `Content/__ExternalActors__/.../I6/M8RK6YKWGV6E3Q8C5UHZX3.uasset` (daté 2026-11-11), **antérieur à T001**, déjà signalé : ne pas l'inclure dans le commit sans décision.
- Rien sous `Saved/`, `Intermediate/`, `Binaries/`. Encodage des nouveaux fichiers : UTF-8 sans BOM, CRLF.

### Critères d'acceptation
- [ ] Preuve → « E : Nettoyer » + barre ; `BP_ObjetPull_Test` → « R (maintenir) : Tirer » sans barre ; rien → rien — **test en jeu à faire.** Lecture : `RafraichirPrompt` parcourt la table et garde les entrées non vides pour lesquelles `CanFocusPerform` est vrai (faux si rien visé / sans profil) ; barre visible seulement si `CanFocusPerform(Wipe)` et rien tenu.
- [ ] Plusieurs interactions → une ligne chacune — **test en jeu à faire.** Lecture : `FText::Join("\n", Lignes)`, ordre = ordre de la TMap.
- [ ] Textes modifiables dans les Class Defaults sans recompiler — **à faire après reparentage.** Lecture : `TextesInteractions` est `EditAnywhere`, valeurs par défaut au constructeur.
- [ ] Prompt masqué pendant le Pull — **test en jeu à faire.** Lecture : `OnHoldChanged(true)` à la fin de `Pull()` / `Grab()` seulement si `IsHoldingObject()` ; `RafraichirPrompt` ne produit aucune ligne et masque la barre si un objet est tenu ; un changement de cible pendant la tenue repasse par le même test.
- [ ] Nettoyage, barre et « mission terminée » inchangés — **test en jeu à faire.** Lecture : `TenterNettoyage`, `PeutNettoyerCible`, `OnProgressionNettoyageChanged.Broadcast` identiques au commit validé (seuls le prompt, l'abonnement et `EndPlay` ont été retirés) ; `MettreAJourProgression` ne fait plus que *Set Percent* ; `AfficherMissionTerminee` touche `TexteObjectifMission`, pas les éléments liés.
- [x] Plus aucun `ProcessEvent` / `FindFunction` dans `Source/` — `grep -rn "ProcessEvent\|FindFunction" Source/` : aucun résultat ; `MettreAJourTexteInteraction` : aucun résultat.
- [x] Compilation sans avertissement ; journal et notions à jour — voir Compilation et Relecture documentation.

### Non-régression (lecture du code, pas de jeu)
- **Saisie Pull/Grab :** seules lignes ajoutées = les `Broadcast`. Dans `ReleaseGrab`, la condition `PhysicsHandle && PhysicsHandle->GrabbedComponent` est remplacée par `IsHoldingObject()`, qui teste exactement la même chose → relâchement identique ; `bIsGrabbing = false` toujours exécuté. Aucun autre `ReleaseComponent` dans `Source/` (les 3 relâchements automatiques de `UpdateHold` passent par `ReleaseGrab`, donc diffusent `false`).
- **Nettoyage :** voir critère ci-dessus. `UComposantNettoyage` garde `BeginPlay` (recherche de l'`InteractionComponent`), toujours sans Tick.
- **Blueprint du personnage :** `DefinirWidgetInteraction(UUserWidget*)` garde la même signature et reste `BlueprintCallable` → le nœud ne casse pas. `MettreAJourTexteInteraction` était `UFUNCTION()` non `BlueprintCallable` : aucun nœud Blueprint ne pouvait l'appeler, sa suppression ne casse rien.

### Cas limites testés (lecture du code)
- **Rien visé** : `CanFocusPerform` faux → texte `Hidden`, barre `Hidden`. Au démarrage, `RafraichirPrompt()` est appelé dans `NativeConstruct` → état initial correct.
- **Preuve détruite à 1.0** : le sweep ne la touche plus → `SetCurrentFocus(nullptr)` → `OnFocusChanged` → prompt et barre masqués (comme avant).
- **Pas de pawn / pas d'InteractionComponent** : avertissement dans l'Output Log, pointeur nul testé partout, pas de plantage.
- **Designer de l'éditeur** : `NativeConstruct` n'est appelé qu'en jeu (moteur, `UserWidget.cpp`, branche hors design time) → pas d'avertissement parasite à l'ouverture du WBP.
- **Double construction** (Remove from Parent puis Add to Viewport) : `AddUniqueDynamic` + `RemoveDynamic` au `NativeDestruct` → ni double abonnement, ni abonné mort.
- **Relâcher R sans rien tenir** : `bWasHolding` faux → pas de diffusion.
- **Objet tenu détruit sans `ReleaseGrab`** : `OnHoldChanged(false)` ne part pas ; le prompt reste masqué jusqu'au prochain changement de cible (signalé par l'agent, aucun cas actuel). Accepté.

### Relecture code
- **BindWidget ↔ WBP réel :** `TexteInteraction` (`UTextBlock`) et `BarProgression` (`UProgressBar`). Les deux noms et les classes `TextBlock` / `ProgressBar` figurent dans `WBP_Interaction.uasset` ; types confirmés par la Hiérarchie décrite dans `doc/agents/editeur-contenu.md` (T000 point 4.b : `TexteInteraction` = Text, `BarProgression` = ProgressBar). Le reparentage ne devrait pas lever d'erreur de *widget binding* — **non prouvé tant que le WBP n'a pas été compilé dans l'éditeur.**
- **Conflit avec la logique Blueprint restante (point de vigilance) :** dans le WBP, le seul `SetVisibility` restant est dans `AfficherInteraction`, qui n'est plus appelée nulle part (ni en C++, ni dans `BP_FirstPersonCharacter` : aucune référence dans ses noms). `MettreAJourProgression` = *Set Percent* uniquement ; `AfficherMissionTerminee` = *Set Text* sur `TexteObjectifMission`. **Aucun conflit** de visibilité avec le C++. La suppression d'`AfficherInteraction` est conseillée pour qu'aucun appel futur n'entre en concurrence.
- Pointeurs : `ComposantInteraction`, `TexteInteraction`, `BarProgression` testés avant usage ; `ComposantInteraction` en `UPROPERTY(Transient)`, remis à `nullptr` au `NativeDestruct`. Fonctions abonnées en `UFUNCTION()` avec la bonne signature (vérifiée par UHT).
- Pas de Tick / `NativeTick`, pas de `DrawDebug` ajouté, pas de doublon (réutilise `CanFocusPerform`, pas de deuxième lecture du profil). `UWidgetInteraction` n'entre pas en collision avec le moteur (`UWidgetInteractionComponent` est un autre nom).
- Remarques mineures (non bloquantes) :
  1. Texte et barre passent en `Visible`, comme l'ancienne fonction Blueprint. `HitTestInvisible` (« Non testable (soi et enfants) ») serait plus juste pour un prompt qui ne doit jamais capter la souris ; sans effet aujourd'hui (souris capturée par le jeu).
  2. Le remplissage de la barre (`Percent`) n'est jamais remis à 0 : avec une **deuxième** preuve, la barre s'afficherait pleine jusqu'au premier essuyage. Comportement **antérieur** (pas une régression), une seule preuve aujourd'hui ; à prévoir quand il y en aura plusieurs.
  3. La variable du personnage a été renommée `WidgetInteraction` : même nom que la classe C++ `UWidgetInteraction` et que la propriété `UComposantNettoyage::WidgetInteraction`. Aucun conflit technique (variable ≠ classe, objets différents), mais un nom comme `WidgetPrompt` serait plus lisible pour un débutant.

### Relecture documentation
- Entrée « T001 (extension) » de `doc/agents/gameplay-cpp.md` : sections 1 à 7 de `doc/CONVENTION.md` présentes ; le pourquoi est expliqué (§2.1) ; le tableau « qui fait quoi » (§2.7) est clair ; étapes éditeur écrites comme un humain (menus FR + EN, clics, cas d'erreur de binding et conduite à tenir) ; procédure de test en jeu détaillée ; compilation honnêtement notée « non faite ».
- 4 notions nouvelles (BindWidget, NativeConstruct / NativeDestruct / AddUniqueDynamic, TMap, FText / LOCTEXT) : expliquées dans le journal **et** ajoutées à `doc/notions.md` ; les 13 ancres `#notion-…` citées dans l'entrée existent.
- Seule mention devenue obsolète : journal §5 « Compilation : non faite » (état au moment de l'agent ; la compilation est faite, voir ce rapport).
- Un débutant peut refaire la tâche en lisant le journal : oui.

### Procédure de validation pour le développeur
**0. Commit de sécurité** (avant reparentage, `CLAUDE.md` §7) : code de l'extension + `BP_FirstPersonCharacter.uasset` + `WBP_Interaction.uasset` (nettoyage B1) + doc. Ne pas inclure `Content/__ExternalActors__/.../I6/`.

**1. Reparenter `WBP_Interaction`**
1. Ouvre l'éditeur (le C++ est déjà compilé). **Navigateur de contenu** → `Content/Nettoyeur` → double-clic sur **WBP_Interaction**.
2. Onglet **Graphe (Graph)** (en haut à droite) → bouton **Paramètres de classe (Class Settings)** dans la barre d'outils.
3. **Détails** → **Options de classe** → **Classe parente (Parent Class)** → ouvre la liste → tape `WidgetInteraction` → sélectionne-la → confirme.
4. **Compiler**. Attendu : coche verte. Si « A required widget binding … was not found » apparaît : note le message exact et signale-le.
5. Si des nœuds *Get TexteInteraction* / *Get BarProgression* sont en jaune : clic droit dans le vide du graphe → **Actualiser tous les nœuds (Refresh All Nodes)** → Compiler.

**2. Supprimer `AfficherInteraction` et vérifier les textes**
1. **Mon Blueprint** → *Fonctions* → clic droit sur **AfficherInteraction** → **Rechercher les références** : aucun appel attendu.
2. Clic droit → **Supprimer**. Ne touche pas à `MettreAJourProgression` ni à `AfficherMissionTerminee`.
3. **Valeurs par défaut de classe (Class Defaults)** → **Interaction | Prompt** → *Textes Interactions* : Essuyer → « E : Nettoyer », Tirer → « R (maintenir) : Tirer », Saisir → « Clic gauche : Saisir ».
4. **Compiler** → **Enregistrer**. Ouvre `BP_FirstPersonCharacter` → **Compiler** : aucune erreur attendue (nœud *Definir Widget Interaction* intact).

**3. Test en jeu** (`Lvl_FirstPerson`, **Jouer**) — note OK / pas OK pour chaque point :
1. Ne rien viser → aucun texte au centre, aucune barre.
2. Viser `BP_PreuveNettoyable` → « E : Nettoyer » + barre.
3. Viser `BP_ObjetPull_Test` → « R (maintenir) : Tirer », **pas** de barre.
4. Maintenir R sur `BP_ObjetPull_Test` → l'objet suit, le prompt **disparaît** ; relâcher → il revient tant que tu vises l'objet.
5. Revenir sur la preuve, appuyer 4 fois sur E → barre 0.25 → 0.5 → 0.75 → 1.0, la preuve disparaît, prompt et barre masqués, « MISSION TERMINÉE ! » en haut à gauche.
6. Aucun texte bleu de debug à l'écran pendant tout le test (Print String supprimés).
7. Quitte le Play → Class Defaults de `WBP_Interaction` → change « E : Nettoyer » en « E : Essuyer » → Compiler → Play → le nouveau texte s'affiche sur la preuve, sans recompiler le C++. Remets le texte d'origine → Compiler → Enregistrer.
8. (Facultatif, sans enregistrer) Instance `BP_ObjetPull_Test` → composant `ProfilInteractions` → *Allowed Interactions* → **+** *Saisir* → Play → deux lignes « R (maintenir) : Tirer » / « Clic gauche : Saisir ». Annule ensuite (Ctrl+Z).
9. **Journal de sortie (Output Log)** : aucun « WidgetInteraction : aucun InteractionComponent… ».

Si tout est OK : cocher les 5 critères restants de l'extension dans la fiche, puis commit `T001: reparenter WBP_Interaction vers UWidgetInteraction`.

---

## QA T001 — Unifier la visée et faire passer le nettoyage par le profil d'interaction — 2026-11-13
**Verdict :** ✅ Validé QA pour tout ce qui est vérifiable sans lancer le jeu (compilation, code, périmètre, doc). Les tests en jeu (prompt, 4 essuyages, objet sans Wipe, debug, Pull/Grab) **n'ont pas été exécutés** : l'éditeur était fermé et les outils MCP Unreal n'étaient pas utilisables. Ils restent à faire par le développeur (procédure en bas).

**Branche :** `tache/T001-unifier-visee` (pas de changement de branche, aucun commit).

### Compilation
- Éditeur fermé : aucun processus `Unreal*` / `LiveCoding*` en cours (`Get-Process`).
- Méthode : Build.bat (`CLAUDE.md` §6) depuis PowerShell : `NettoyeurEditor Win64 Development -Project=... -WaitMutex`.
- 1er lancement : `Target is up to date` / `Result: Succeeded` (les binaires avaient déjà été produits par `gameplay-cpp`). Cela ne prouve rien sur les avertissements, donc :
- 2e lancement après avoir seulement mis à jour la date de modification des `.cpp` de `Source/Nettoyeur/` (contenu inchangé) pour forcer la recompilation : `[1/10]` à `[7/10] Compile` (les 7 `.cpp` du module), `[8/10]`–`[9/10] Link` `.lib` / `.dll`, `[10/10] WriteMetadata`. **`Result: Succeeded`, code de sortie 0, 0 erreur, 0 ligne `warning`.**

### Périmètre
- `git status` : modifiés `Source/Nettoyeur/{InteractionComponent,ComposantNettoyage,PersonnageNettoyeur}.{h,cpp}` (= les 6 fichiers autorisés), `doc/agents/gameplay-cpp.md`, `doc/notions.md`, `doc/taches/T001-unifier-visee.md`, `doc/00_etat-projet.md`.
- `doc/00_etat-projet.md` : seulement le passage de T001 en « En cours » — fichier de l'orchestrateur, non mentionné dans le journal de `gameplay-cpp` ; à confirmer par l'orchestrateur que c'est bien lui.
- Non suivi : `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/0/I6/M8RK6YKWGV6E3Q8C5UHZX3.uasset`, daté du 2026-11-11 : **antérieur à T001**, déjà signalé en QA T000. Ne doit pas partir dans le commit T001 sans décision.
- Rien sous `Saved/`, `Intermediate/`, `Binaries/` dans le suivi Git. Aucun `.uasset` / `.umap` modifié, aucune config modifiée.
- Encodage : les 6 sources en UTF-8 (ou ASCII) sans BOM, CRLF (`file`, 3 premiers octets `#in`).

### Critères d'acceptation
- [x] Un seul trace/sweep de visée par frame dans tout le projet — `grep -rnE "LineTrace|Sweep|Overlap" Source/` : seulement `SweepSingleByChannel` (`InteractionComponent.cpp:73`, `UpdateFocus`, appelé par `TickComponent` et une fois au `BeginPlay`) et `LineTraceMultiByChannel` (`InteractionComponent.cpp:241`, `UpdateHold`) qui cherche le sol sous un objet tiré, uniquement pendant un Pull : ce n'est pas une visée. `UComposantNettoyage` : plus de trace, `bCanEverTick = false`, plus de `TickComponent`.
- [ ] Viser une `BP_PreuveNettoyable` affiche le prompt ; ne plus la viser le masque — **test en jeu à faire par le développeur.** Lecture du code : `SetCurrentFocus` diffuse `OnFocusChanged` seulement au changement → `GererChangementCible` → `MettreAJourTexteInteraction(CanFocusPerform(Wipe))`. État initial poussé par `DefinirWidgetInteraction`. Profil : `AllowedInteractions` n'apparaît dans aucun asset sauf `BP_ObjetPull_Test` et `BP_ObjetGrab_Test1` (recherche de texte dans `Content/`) → `BP_PreuveNettoyable` et son instance dans le niveau héritent du constructeur C++ = [Wipe]. Non vérifié dans l'éditeur (MCP indisponible, éditeur fermé).
- [ ] Essuyer 4 fois → 0.25 → 0.5 → 0.75 → 1.0 et disparition — **test en jeu à faire.** Lecture : `APreuveNettoyable::Essuyer()` inchangé (+`ProgressionParEssuyage` = 0.25, plafonné à 1, à 1.0 : caché + collision coupée) ; `OnProgressionNettoyageChanged.Broadcast(Progression)` toujours appelé à chaque essuyage réussi, **sans condition de debug**.
- [ ] Un objet sans `Wipe` ne peut pas être essuyé et n'affiche pas le prompt — **test en jeu à faire.** Lecture : `TenterNettoyage` sort immédiatement si `!PeutNettoyerCible()` ; le prompt reçoit `false`.
- [ ] Pas de ligne de debug par défaut ; `bAfficherDebug = true` la réaffiche — **test en jeu à faire.** Lecture : aucun `DrawDebug*` hors du bloc `if (bAfficherDebug)` de `UpdateFocus` ; `bAfficherDebug = false` par défaut sur les deux composants.
- [ ] Grab et Pull inchangés — **test en jeu à faire (Pull ; Grab toujours non testable, dette B2).** Lecture du diff : seules les vérifications de profil sont factorisées dans `CanFocusPerform` (même condition qu'avant : profil présent et `CanPerform`), et le calcul du point de vue dans `GetViewPoint` (même valeur de secours qu'avant : position/rotation de l'acteur si pas de PlayerController). Ordre des tests, saisie, interpolation, recherche du sol, lâcher au bord du vide, refus du saut : identiques.
- [x] Compilation sans nouvel avertissement — voir Compilation : 0 erreur, 0 avertissement après recompilation forcée des 7 `.cpp`.
- [x] Journal conforme à `doc/CONVENTION.md` — voir Relecture documentation.

### Non-régression
Pas testée en jeu. Relecture du code uniquement :
- Nettoyage : même décision de fond (seule `APreuveNettoyable` sait s'essuyer), désormais conditionnée au profil [Wipe], que la preuve a par défaut. Même portée (300 cm, `TraceDistance`).
- **Différence voulue et documentée :** le prompt et l'essuyage utilisent le sweep sphère de 10 cm au lieu d'un rayon fin → au bord d'une preuve, le prompt peut apparaître un peu plus tôt qu'avant.
- **Différence mineure :** la ligne « Progression nettoyage : … » n'est plus écrite par défaut dans l'Output Log (avant : toujours, en jaune `Warning`) ; elle passe en `Log` derrière `ComposantNettoyage → bAfficherDebug`. Documenté (journal §2.3 d).
- Blueprints : `APersonnageNettoyeur::TenterNettoyage` supprimée, `WidgetInteraction` passé en `BlueprintReadOnly`. Recherche de texte dans `BP_FirstPersonCharacter.uasset` : `TenterNettoyage` apparaît une fois (T000 : c'est celui de `ComposantNettoyage`), `WidgetInteraction` n'apparaît que dans `DefinirWidgetInteraction` et `WidgetInteractionComponent` → aucun nœud *Set Widget Interaction*. Forte présomption que les Blueprints compilent, **à confirmer en ouvrant l'éditeur** (point 9 de la fiche).

### Cas limites testés (par lecture du code, pas en jeu)
- Pas de cible : `CanFocusPerform` renvoie `false` si `CurrentFocus` est nul → E sans effet, prompt masqué.
- Cible hors portée : pas de touche du sweep → `SetCurrentFocus(nullptr)` → prompt masqué.
- Cible incompatible (pas de profil, ou profil sans Wipe) : `false` → E sans effet, pas de prompt.
- Cible avec Wipe mais pas une `APreuveNettoyable` : prompt affiché mais E sans effet (le `Cast` échoue proprement). Aucun cas dans le projet aujourd'hui ; signalé par l'agent (§7), à régler en T003/T004.
- Preuve finie : cachée + collision coupée → l'image suivante le sweep ne la touche plus → `OnFocusChanged` → prompt masqué. E pressé une seconde fois **dans la même image** (pratiquement impossible) : `Essuyer()` ne fait rien (`EstNettoyee`), mais la progression 1.0 serait rediffusée une fois. Sans conséquence aujourd'hui, à garder en tête quand le score écoutera ce delegate.
- Personnage sans `InteractionComponent` : message `Warning` unique au `BeginPlay`, tout le reste testé contre `nullptr` → pas de plantage.
- Personnage pas encore possédé : `GetViewPoint` renvoie `false` → rien de visé (comme avant).
- Ordre d'initialisation : les `BeginPlay` des composants passent avant l'Event BeginPlay du Blueprint, donc l'abonnement existe avant `DefinirWidgetInteraction` ; un changement de cible manqué avant l'abonnement est rattrapé par l'état poussé dans `DefinirWidgetInteraction`.
- Désabonnement : `RemoveDynamic` dans `EndPlay`, mêmes arguments que `AddDynamic`, protégé par `if (ComposantInteraction)` ; abonnement unique (BeginPlay seulement). `GererChangementCible` est bien une `UFUNCTION()` avec la signature `AActor*` du delegate.
- `ProcessEvent` : plus sûr qu'avant (vérifie `NumParms == 1`, un `FBoolProperty` « Afficher » avec `CPF_Parm`, bloc de `ParmsSize` octets remis à zéro). `WidgetInteraction` nul → sortie immédiate. Fonction absente → sortie silencieuse (comme avant).

### Relecture code
- Lisible, commenté en français, identifiants sans accent, catégories `UPROPERTY` cohérentes, pas d'abstraction inutile (`CanFocusPerform` a 3 utilisateurs réels).
- Pas de Tick inutile (le nettoyage n'en a plus), pas de `DrawDebug` hors debug, `GetAimDirection` supprimé (aucun appel restant), plus de doublon de calcul du point de vue.
- Pointeurs vérifiés partout (`GetOwner`, `World`, `ComposantInteraction`, `CurrentFocus`, `WidgetInteraction`, `Fonction`, `Preuve`).
- Remarque (non bloquante) : deux booléens `bAfficherDebug` (un sur `InteractionComponent` pour le trait de visée, un sur `ComposantNettoyage` pour le journal de progression). La fiche n'en demandait qu'un, mais chacun est rangé là où le debug est produit et la doc explique les deux. Acceptable.
- Remarque (non bloquante, hors périmètre) : `PersonnageNettoyeur.h` inclut encore `InteractionComponent.h` / `PhysicsHandleComponent.h` au lieu de déclarations anticipées — signalé par l'agent.
- Conforme à `doc/decisions.md` d'après la fiche (logique en C++, pas de modification de Blueprint par l'agent ; le nettoyage du graphe B1 est décrit pour le développeur).

### Relecture documentation
- Entrée T001 de `doc/agents/gameplay-cpp.md` : les 7 sections du modèle sont présentes (Configuration = « Aucune »). Fichiers modifiés listés avec le pourquoi ; code expliqué fichier par fichier avec extraits ; « pourquoi supprimer le double trace » (§2.1), delegate (`OnFocusChanged`, lien vers la notion existante) et binding C++ (`AddDynamic` / `RemoveDynamic` / `EndPlay`) expliqués, comme demandé par la fiche.
- Étapes éditeur écrites comme un humain (B1 nœud par nœud dans `BP_FirstPersonCharacter` et `WBP_Interaction`, réglages de debug, vérification du profil). La vérification du profil faite par recherche de texte est clairement présentée comme telle, avec l'équivalent manuel.
- Notions nouvelles (source unique / événement vs sondage, paramètre de sortie par référence, `Transient`, `AddDynamic`/`EndPlay`, signature d'une `UFunction`) : expliquées dans le journal avec une ancre **et** ajoutées à `doc/notions.md`. Les liens vers des notions existantes (`delegate-dynamique-multicast`, `tobjectptr`, `declaration-anticipee`, `ue-log-drawdebug`, `tick`) pointent vers des ancres qui existent.
- Petite inexactitude : le §1 dit « 6 notions ajoutées », `doc/notions.md` en reçoit **5**. Sans impact.
- Le journal annonce honnêtement « non testé en jeu ».

### Procédure de validation pour le développeur
Préparation : ouvre le projet dans Unreal (le C++ a été recompilé, pas besoin de recompiler).
1. **Blueprints** : ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → bouton **Compiler** : aucune erreur (pas de nœud « Tenter Nettoyage » cassé côté personnage, pas de *Set Widget Interaction* en erreur). Fais de même avec `Content/Nettoyeur/WBP_Interaction`. Ferme sans enregistrer si rien n'a changé.
2. **Profil** : ouvre `Content/Nettoyeur/Preuves/BP_PreuveNettoyable` → panneau **Composants** → `ProfilInteractions` → **Détails** → *Allowed Interactions* contient **Essuyer**.
3. Ouvre le niveau `Lvl_FirstPerson`, **Fenêtre (Window) → Journal de sortie (Output Log)** ouvert, puis **Play**.
4. **Output Log au lancement** : aucun message « ComposantNettoyage : aucun InteractionComponent… » ni « …AfficherInteraction doit avoir un seul parametre… ».
5. **Pas de debug par défaut** : aucun trait vert/rouge à l'écran en bougeant la souris.
6. **Prompt** : vise la preuve (à moins de 3 m) → « Appuie sur E pour nettoyer » + barre apparaissent. Détourne le regard → ils disparaissent. Recommence 2–3 fois. Éloigne-toi au-delà de 3 m en visant : le prompt disparaît.
7. **Nettoyage** : vise la preuve, appuie 4 fois sur **E** → la barre passe à 25 %, 50 %, 75 %, 100 % ; au 4e appui la preuve disparaît, le prompt se masque, « MISSION TERMINÉE ! » s'affiche (comme avant). Un 5e appui sur E dans le vide ne fait rien.
8. **Objet sans Wipe** : relance Play, vise `BP_ObjetPull_Test` → **pas** de prompt ; appuie sur E → rien ne se passe. Test complémentaire (sans enregistrer) : arrête Play, sélectionne la preuve dans l'**Organiseur (Outliner)** → composant `ProfilInteractions` → *Allowed Interactions* → supprime l'élément **Essuyer** → Play : plus de prompt, E sans effet. Arrête Play puis **Ctrl+Z** (ou flèche jaune « réinitialiser » à côté de la liste) pour remettre Essuyer ; ne pas enregistrer le niveau modifié.
9. **Debug de visée** : arrête Play. Dans `BP_FirstPersonCharacter` → **Composants** → `InteractionComponent` → **Détails** → **Interaction | Debug** → coche **Afficher Debug** → **Compiler** → Play : un trait vert (qui touche, avec une petite sphère) ou rouge (rien touché) suit la visée. Décoche ensuite, **Compiler**, **ne pas enregistrer coché**.
10. **Journal de progression** (facultatif) : composant `ComposantNettoyage` → **Nettoyage | Debug** → coche **Afficher Debug** → Play → 4 × E sur la preuve → 4 lignes « Progression nettoyage : 0.250000 … 1.000000 » dans l'Output Log. Décoche ensuite.
11. **Pull** : Play, vise `BP_ObjetPull_Test`, maintiens **R** → l'objet glisse au sol devant toi en suivant ta rotation horizontale (pas le haut/bas de la souris) ; appuie sur **Espace** en le tenant → pas de saut ; relâche **R** → l'objet est lâché. Approche-le d'un bord de vide → il est lâché et tombe.
12. **Grab** : toujours non testable (aucun objet avec [Saisir], dette B2 / T002) — vérifier seulement que le **clic gauche** sur la preuve ou sur `BP_ObjetPull_Test` ne saisit rien.
13. Si tout est conforme : dis-le à l'orchestrateur pour le commit `T001: unifier la visée et faire passer le nettoyage par le profil`. Décide aussi du sort du fichier non suivi `Content/__ExternalActors__/.../M8RK6YKWGV6E3Q8C5UHZX3.uasset` (antérieur à T001).

---

## QA T000 — Vérifier la config éditeur et documenter l'existant — 2026-11-12
**Verdict :** ✅ Validé QA pour ce qui est vérifiable sans éditeur. Les tests éditeur/jeu (critères 4 « Traîner » et 5 non-régression) **attendent la validation humaine** : je ne les ai pas exécutés.

**Branche :** `tache/T000-verification-existant` (pas de changement de branche, aucun commit).

### Compilation
- Éditeur fermé : `tasklist /FI "IMAGENAME eq UnrealEditor.exe"` → « aucune tâche en service ne correspond ».
- Méthode : Build.bat (`CLAUDE.md` §6), lancé depuis PowerShell : `NettoyeurEditor Win64 Development -Project=... -WaitMutex`.
  - Remarque : lancé depuis Git Bash, la commande échoue (« 'C:\Program' n'est pas reconnu… » : cmd.exe coupe le chemin à l'espace). Depuis PowerShell (`& "C:/Program Files/.../Build.bat" ...`) elle fonctionne.
- Résultat : **`Result: Succeeded`**, 16,5 s, code de sortie 0. UHT exécuté avec `-WarningsAsErrors` (donc 0 avertissement UHT). Étapes [1/8]…[8/8] : recompilation de `InteractionTypes.cpp`, `InteractionProfileComponent.cpp`, `PreuveNettoyable.cpp`, `InteractionComponent.cpp`, `Module.Nettoyeur.gen.cpp` (tous incluent `InteractionTypes.h`), liens `.lib` / `.dll`.
- **0 erreur, 0 ligne `warning`** dans la sortie.

### Périmètre (diff)
- `git diff --numstat Source/` → `1 1 Source/Nettoyeur/InteractionTypes.h` : **une seule ligne** modifiée (ligne 14, `Drag UMETA(DisplayName = "Traîner")`).
- Octets ligne 14 : avant (HEAD) `54 72 61 ee 6e 65 72` → après `54 72 61 c3 ae 6e 65 72` : **`EE` → `C3 AE`** ✔.
- `file` : « C source, Unicode text, UTF-8 text, with CRLF line terminators » ✔ ; 3 premiers octets `23 70 72` (`#pr`) → **pas de BOM** ✔.
- Docs modifiées : `doc/agents/editeur-contenu.md`, `doc/agents/gameplay-cpp.md`, `doc/notions.md`, la fiche — conformes au périmètre.
- Rien sous `Saved/`, `Intermediate/`, `Binaries/` dans le suivi Git.
- **⚠️ Hors périmètre, à trancher par l'orchestrateur (ne bloque pas T000 mais ne doit pas partir dans le commit T000 sans décision) :**
  1. `Nettoyeur.uproject` modifié : `EngineAssociation` `{527292F9-…}` → `"5.7"` et ajout du plugin `EngineWire` (Win64/Mac/Linux). Aucun des deux agents ne documente ce changement (ni avant → après, ni pourquoi), contrairement à `CONVENTION.md` §1 (ligne « Configuration … `.uproject` … plugins »). `00_etat-projet.md` annonce déjà EngineWire « ✅ Actif » : vraisemblablement fait par le développeur hors tâche. À commiter à part (ou documenter) sur décision.
  2. Fichier non suivi `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/0/I6/M8RK6YKWGV6E3Q8C5UHZX3.uasset` (un PointLight d'après `editeur-contenu`) — déjà signalé par `editeur-contenu` §6. Au développeur de dire s'il le garde.

### Critères d'acceptation
- [x] `editeur-contenu.md` décrit les 8 points de la partie A, graphes nœud par nœud — points 1 à 8 tous présents ; graphes Essuyer / Pull / Grab / BeginPlay-widget / AfficherInteraction / RecevoirProgressionNettoyage / PlayerController décrits nœud par nœud avec chaque connexion exec et données ; chaque point a un « Pour le vérifier toi-même ».
- [x] `gameplay-cpp.md` explique chaque classe et leurs liens — §2.2 InteractionTypes, §2.3 InteractionProfileComponent, §2.4 PreuveNettoyable, §2.5 PersonnageNettoyeur, §2.6 InteractionComponent, §2.7 ComposantNettoyage ; collaboration : §2.0 (arbre) et §2.8 (chronologie + « qui connaît qui »).
- [x] `notions.md` contient les notions de B.2, chacune avec un lien — présentes : UCLASS/UPROPERTY/UFUNCTION, GENERATED_BODY, TObjectPtr, CreateDefaultSubobject, Actor Component, Tick, Line Trace vs Sweep, canaux de collision, Physics Handle, VInterpTo, UENUM, delegate dynamique multicast, ProcessEvent (+ 13 autres en C++, 14 notions éditeur). **40 liens d'ancre vérifiés par script : 40/40 résolus.**
- [ ] `InteractionTypes.h` UTF-8 ✔, compile ✔ — **« Traîner » dans l'éditeur : en attente de validation humaine** (procédure ci-dessous, étape A).
- [ ] Non-régression nettoyage / Pull — **en attente de validation humaine** (étapes B et C). Grab : **non testable en l'état** (aucun objet du projet n'a le profil `[Grab]`, constat de la partie A point 6) — à accepter comme tel ou à reporter en T001.
- [ ] Mise à jour de `00_etat-projet.md` par l'orchestrateur — hors périmètre QA, non fait à ce jour.

### Non-régression
Non exécutée par moi (pas d'éditeur lancé). Raisonnement : le seul changement de code est un octet dans une chaîne `UMETA(DisplayName)` ; aucune logique ni aucun nom d'enum ne change, donc aucun effet attendu sur le nettoyage ni sur Pull/Grab. **Cela reste une déduction, pas une observation** — à confirmer avec la procédure.

### Cas limites testés
Aucun en jeu (tâche de documentation, pas de nouveau comportement). Les cas limites du code existant sont **relus** : chaque `Pull()`/`Grab()` sort proprement sans cible, sans profil, sans physique (`InteractionComponent.cpp:94-110`, `:128-144`) ; `TenterNettoyage()` appelle `GetWorld()` sans test (`ComposantNettoyage.cpp:120`) — déjà signalé par `gameplay-cpp` §2.9, sans conséquence en jeu.

### Relecture code
- Diff : 1 octet → 2 octets, rien d'autre. Pas de Tick/DrawDebug ajoutés, pas de doublon.
- Contrôle par échantillon **doc ↔ code réel** (lu dans `Source/Nettoyeur/`), tout concorde :
  - `ComposantNettoyage.cpp` : trace 300 en dur (l. 57 et 114), Line Trace Visibility, `Cast<APreuveNettoyable>` (l. 74, 130), `UE_LOG` l. 140, `Broadcast` l. 142, `DrawDebugLine` durée 0 dans le Tick (l. 84-93) et 2 s dans `TenterNettoyage`, `FindFunction`+`ProcessEvent` avec struct locale (l. 164-187), `GetWorld()` non testé l. 120.
  - `InteractionComponent.cpp` : Sweep sphère 10 cm (l. 73-80), `GetFocusPrimitive` = racine (l. 85-90), `GetAimDirection` jamais appelé (l. 34-49), `LineTraceMulti` +500/−1500 et boucle sur le premier bloquant non simulé (l. 237-255), double lissage Z (l. 265-268), `Bounds.BoxExtent.Z` (l. 250), Grab = cible à `HoldDistance` d'emblée.
  - `InteractionComponent.h` : `TraceDistance 300`, `HoldDistance 150`, `HoldInterpSpeed 6`, catégorie `Interaction|Pull`.
  - `PreuveNettoyable.cpp` : Tick désactivé, `MeshPreuve` racine, profil `[Wipe]`, `FMath::Clamp`, cachée + collision coupée à 1.0.
  - `PersonnageNettoyeur.cpp/.h` : `SetPhysicsHandle` dans le constructeur, `CanJumpInternal_Implementation`, `TenterNettoyage()` vide et `BlueprintCallable` catégorie « Nettoyage ».
  - `InteractionProfileComponent.cpp` : Tick désactivé, `CanPerform` = `Contains`.
- Les numéros de ligne cités dans la table de dette (§2.9) sont exacts sur les points vérifiés.

### Relecture documentation
- Les deux entrées suivent le modèle `CONVENTION.md` §5 (sections 1 à 7 présentes, « Aucune » quand vide).
- Inspection faite par Python à distance (`editeur-contenu`) : **retraduite en équivalent manuel** à chaque point ✔. Conversion d'encodage faite avec `iconv` : équivalents manuels VS 2022 / Rider / Notepad++ donnés ✔.
- Noms d'interface en français avec l'anglais entre parenthèses ✔.
- Ancres de titres croisées (`editeur-contenu.md#point-6--…`, `#3c--grab-…`, `#4d--…`, `#t000-partie-a--…`) : vérifiées à la main selon la règle de génération d'ancres de GitHub/VS Code → correctes. Les 40 ancres `<a id>` vérifiées par script.
- Liens doc officielle Epic, contrôle par échantillon : *Traces with Raycasts* → page réelle ✔ ; *FName in Unreal Engine* → page réelle ✔ ; *Property Specifiers* → contenu non lisible automatiquement (page JavaScript) : **à cliquer par le développeur**.
- Remarques mineures (non bloquantes, pour `gameplay-cpp`) :
  1. Quelques notions n'ont pas de lien vers la doc officielle dans leur explication (Déclaration anticipée, `virtual`/`override`/`Super`, `BeginPlay`, Point de vue du joueur) ; `gameplay-cpp` §7 affirme pourtant « chacune avec … vers la doc officielle ». Le critère de la fiche (lien dans `notions.md`) reste rempli.
  2. `gameplay-cpp` §5 indique « Compilation : non réalisée » : c'est vrai au moment de l'écriture ; la compilation est désormais faite par QA (ce rapport).
  3. La fiche dit « 14 notions de B.2 » alors que la liste B.2 en compte 13 (ou 15 si on sépare UCLASS/UPROPERTY/UFUNCTION). Sans effet : toutes sont présentes.

### Procédure de validation pour le développeur
Prérequis : la compilation vient d'être faite (éditeur fermé). Ouvre le projet normalement (double-clic sur `Nettoyeur.uproject`). **N'enregistre rien** pendant ces tests.

**A. Affichage de « Traîner » (critère 4)**
1. **Content Browser** → dossier `Content/Nettoyeur/Preuves` → double-clic sur `BP_ObjetPull_Test`.
2. Panneau **Composants (Components)** en haut à gauche → clique sur `InteractionProfile`.
3. Panneau **Détails (Details)** → catégorie **Interactions** → *Allowed Interactions* → élément **0** (valeur actuelle *Tirer*) → clique sur la liste déroulante.
4. *Attendu :* une ligne **« Traîner »** (avec un î correct), et non « Tra�ner ».
5. **Ne change pas** la valeur : appuie sur Échap, ferme le Blueprint ; si on te demande d'enregistrer, réponds **Ne pas enregistrer**.

**B. Non-régression du nettoyage (critère 5)**
1. Ouvre `Content/FirstPerson/Lvl_FirstPerson` (carte par défaut) → **Jouer (Play)**.
2. Vise la plaque `BP_PreuveNettoyable` (proche du point d'apparition) : le texte « Appuie sur E pour nettoyer » et la barre apparaissent.
3. Appuie **4 fois sur E** : la barre monte par quarts (0,25 / 0,5 / 0,75 / 1), des messages bleus de debug s'affichent, puis « MISSION TERMINÉE ! » et **la preuve disparaît**.
4. (Facultatif) Fenêtre **Output Log** : 4 lignes jaunes `Progression nettoyage : 0.250000` … `1.000000`.

**C. Non-régression du Pull (critère 5)**
1. Toujours en jeu, vise le cube `BP_ObjetPull_Test`, **maintiens R** : il glisse au sol devant toi quand tu te déplaces.
2. Pendant que tu le tiens, Espace ne doit **pas** te faire sauter.
3. **Relâche R** : l'objet est lâché et reste au sol.

**D. Grab** : non testable (aucun objet `[Grab]` dans le projet). Si tu veux le constater : clic gauche sur `BP_ObjetPull_Test` → *attendu : rien ne se passe* (profil `[Pull]` seulement).

**E. Liens doc** : ouvre dans ton navigateur 2-3 liens « Doc : » de `doc/agents/gameplay-cpp.md` (ex. *Property Specifiers*, *Physics Handle*, *Dynamic Delegates*) et vérifie qu'ils mènent à la bonne page.

Renvoie à l'orchestrateur : A ok/ko, B ok/ko, C ok/ko (et ce que tu as vu si ko). Ensuite, l'orchestrateur décide du sort de `Nettoyeur.uproject` et du `.uasset` non suivi avant le commit `T000: ...`.
