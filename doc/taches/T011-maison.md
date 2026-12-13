# T011 — La maison (greybox)

**Statut :** Renvoyé à l'orchestrateur — revérification QA n° 1 (2026-12-11) : R1, R2, R3 corrigés ; **R5 bloquant** : la housse traînée (orientation figée, 190 cm) ne passe pas P1 (100 cm), le scénario de réussite au vrai Pull est injouable. Voir `doc/agents/qa.md`.
**Agents :** `editeur-contenu` (niveau, placement, réglages), puis `qa` ; `gameplay-cpp` seulement si un manque bloquant apparaît (à signaler à l'orchestrateur, pas de code sans accord)
**Branche :** `tache/T011-maison`, depuis `tache/T010-ronde-police` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §4 (niveau / maison), §9 (inspection) ; D024, D027, D029, D031, D033
**Dépend de :** T006 à T010 (tous les systèmes existent : outils, mission, zone Dehors, corps et housse, ronde)

## Objectif
Construire **le niveau de mission du sprint** : une petite maison en **formes grises** (greybox) où l'on joue une mission complète, du spawn jusqu'à l'écran de résultat. On n'écrit **pas de code** : on assemble les acteurs qui existent déjà et on règle le niveau pour que la partie soit **jouable, lisible et équilibrée** (réussir est possible mais demande de vraiment nettoyer, évacuer et se cacher).

## Règles (orchestrateur)

### Le niveau
- **Nouveau niveau `L_Maison`** dans `Content/Nettoyeur/Maps/`. C'est un niveau simple, pas World Partition, comme `L_MenuPrincipal`. **`L_Maison01` n'est pas modifié** : c'est le niveau de test fait à la main par le développeur. **`Lvl_FirstPerson` reste le niveau de test** des systèmes avec ses assets de test, sans aucune modification.
- **World Settings** : *GameMode Override* identique à `Lvl_FirstPerson` (personnage du jeu, HUD, ceinture).
- **Menu principal** : « Jouer » ouvre désormais `L_Maison` (`WBP_MenuPrincipal` → *Niveau Mission*). `DA_Mission_Maison` → *Niveau Menu* reste `L_MenuPrincipal`.

### La maison (greybox)
- **Plan indicatif** : ~16 × 11 m, plain-pied, murs de 300 cm de haut et 20 cm d'épaisseur, avec plafond. Pièces :
  1. **Entrée / spawn** : la porte d'entrée, les outils, la housse, le tableau, le bouton.
  2. **Couloir**.
  3. **Salon** : la scène du crime principale.
  4. **Cuisine**.
  5. **Chambre**.
  6. **Salle de bain**.

  L'agent peut adapter le plan s'il le justifie.
- **Formes** : cubes du moteur avec `M_Mur` et `M_Sol` (comme `L_Maison01`). Le **mobilier** est en formes simples (table, canapé, lit, armoire, meubles de cuisine…), statique, avec collision. Il sert à **cacher des preuves** et à **cacher le joueur**.
- **Ouvertures** :
  - portes intérieures : 100 × 210 cm, sans battant ;
  - au moins **3 fenêtres** : 120 × 100 cm, à 90 cm du sol, sans vitre ;
  - la **porte d'entrée** ;
  - une **porte arrière** (cuisine).
- **Éclairage** : intérieur lisible (une lumière par pièce), ciel visible par les fenêtres. Pas de réglage artistique : la lumière sert seulement à y voir clair.

### Dehors (D027)
- Un **`ZoneDehors`** derrière **chaque** ouverture extérieure (fenêtres, porte arrière, porte d'entrée), juste à l'extérieur.
- **Remarque QA de T008** : une zone ne doit **pas** toucher l'intérieur, sinon une tache de sang ou un objet posé près du mur serait évacué.
- **Le joueur ne sort pas de la maison** : un mur invisible devant chaque ouverture extérieure. Il **bloque seulement le joueur** : profil de collision personnalisé qui bloque le canal Pawn, mais **pas** les objets physiques ni les objets lancés, qui doivent passer par la fenêtre. Le regard de la police (canal Visibility) ne doit pas être bloqué.
- Vérifier que le **policier** n'est pas gêné par ces murs : il démarre **à l'intérieur**, derrière la porte d'entrée.

### Spawn (D024)
- `PlayerStart` dans l'entrée, regard vers l'intérieur.
- Posés au spawn :
  - les 4 outils (`BP_Outil_Eponge`, `_Serpillere`, `_Chiffon`, `_PiedDeBiche`) ;
  - **une seule** `BP_Housse` ;
  - `BP_TableauObjectifs` et `BP_BoutonEchapper` ;
  - l'`AConfigMission` (`DA_Mission_Maison`).

### Le crime (preuves placées)
- **Corps** : un `BP_Corps` dans le salon. L'état est au choix, par exemple **cloué**, pour exiger le pied-de-biche, ou **démembré**.
- **Parties** : **2 à 3** `BP_PartieCorps_*` éparpillées dans **d'autres** pièces que le corps.
- **Arme** : `BP_Preuve_Couteau`, par exemple dans la cuisine ou sous un meuble.
- **Taches de sang** : **4 à 6** taches (`BP_TacheSang` / `BP_PreuveNettoyable`), dont au moins une **traînée** entre deux pièces.
- **Empreintes** : **1 à 2**, avec le type Empreinte (sa visibilité est celle du Data Asset).
- **Objets déplacés** : **1 à 2** objets saisissables (une chaise renversée, une lampe…) qui sont des preuves d'objet déplacé.
  - S'il manque un type de preuve adapté, `editeur-contenu` peut créer un Data Asset de type `DA_TypePreuve_ObjetDeplace`, des **données seulement**.
  - S'il faut du code, **on s'arrête et on le signale**.
- **Aucun asset de test** dans `L_Maison` : ni `_Test`, ni `BP_ObjetGrab_Test1`, ni `BP_ObjetPull_Test`, ni `BP_Preuve_PartieCorps_Test`.
- **Au moins une preuve masquée** au départ (derrière ou sous un meuble) : la police ne la voit pas si on ne la déplace pas.

### Ronde (D031–D033)
- **Un** `BP_Policier` dans l'entrée, à l'intérieur, et un `Chemin_Ronde` qui passe **par toutes les pièces**. Les arrêts se font au seuil des pièces et regardent vers l'intérieur.
- **Durée de la ronde** : environ **60 à 90 s**.
- **2 cachettes** au moins pour le joueur, hors des cônes du chemin et vérifiées en jeu. Par exemple : derrière l'armoire de la chambre, ou un recoin de la salle de bain.

### Équilibrage et chrono
- **Bilan** : sans rien faire, le score est **nettement au-dessus du seuil**, plus de 60 %. En traitant la plupart des preuves, on passe **sous 25 %**.
- **Chrono** : 480 s par défaut. L'agent le règle, dans la plage **6 à 10 min**, pour qu'une mission complète soit faisable sans être trop large, et justifie la valeur. Un seul `DA_Mission_Maison` : on modifie sa durée.
- **Calcul à documenter** : le total des gravités du niveau, et un scénario qui réussit.

## Travail attendu (`editeur-contenu`)
1. **Inventaire** des acteurs et des réglages à reprendre depuis `Lvl_FirstPerson` : GameMode, ConfigMission, etc.
2. **Construire** `L_Maison` selon les règles ci-dessus. Enregistrer souvent.
3. **Modifier** `WBP_MenuPrincipal` (*Niveau Mission*), et `DA_Mission_Maison` (durée) si on la change.
4. **Tester en PIE** depuis `L_MenuPrincipal` :
   - menu → Jouer → maison ;
   - parcours complet de la ronde (`Nettoyeur.Mission.FinChrono`, `Nettoyeur.Ronde.Vitesse`) ;
   - cachettes ;
   - chaque ouverture : un objet lancé sort et est évacué, le joueur ne sort pas.
5. **Documentation** :
   - journal `doc/agents/editeur-contenu.md` : le **plan de la maison** (schéma ASCII avec les cotes), les étapes comme un humain les ferait (menus, outils, valeurs), la liste des acteurs et leurs positions, le calcul du total des gravités ;
   - notions nouvelles dans `doc/notions.md`, par exemple : greybox, profil de collision personnalisé, niveau non World Partition, réglage de la *Game Default Map* ;
   - **procédure de test QA** avec les valeurs attendues ;
   - statut « Prêt pour QA ».

## Fichiers et assets autorisés
- `Content/Nettoyeur/Maps/L_Maison.umap` (nouveau) ;
- `Content/Nettoyeur/Mission/WBP_MenuPrincipal`, `DA_Mission_Maison` ;
- `Content/Nettoyeur/Preuves/Types/` (nouveau Data Asset de type **seulement si nécessaire**) ;
- `Content/Nettoyeur/Maison/` (nouveau, si des Blueprints ou matériaux de greybox sont utiles, par exemple `MI_` de couleur pour distinguer les meubles) ;
- doc : la fiche T011, `doc/agents/editeur-contenu.md`, `doc/notions.md`.

## Hors périmètre
- Code C++ (signaler un manque, ne pas coder).
- Art final, kit modulaire (A003), décor détaillé, VFX, son.
- Portes qui s'ouvrent, étage, extérieur jouable.
- Packaging (T012).
- Les remarques du développeur du 2026-12-11 sur la housse et le score de la police (notées dans `00_etat-projet.md`).
- Modifier `Lvl_FirstPerson` ou `L_Maison01`.

## Critères d'acceptation
- [x] Menu → Jouer ouvre `L_Maison` ; la mission démarre (HUD, chrono, tableau) ; S'échapper → résultat → menu.
- [x] La maison a 5 à 6 pièces lisibles, des ouvertures extérieures, un plafond et un éclairage suffisant ; le joueur ne peut pas sortir ni passer à travers un mur.
- [x] Le spawn contient : 4 outils, 1 housse, le tableau et le bouton.
- [x] Toutes les preuves prévues sont placées, sans aucun asset de test. Une preuve est masquée au départ. *(QA revérif. n° 1 : R2 corrigé, couteau saisi avec la vraie visée, non vu par la ronde.)*
- [x] Chaque ouverture extérieure évacue un objet lancé ou une housse fermée. Aucune preuve n'est évacuée au démarrage. Aucune zone ne touche l'intérieur.
- [x] La ronde passe par toutes les pièces, dure 60 à 90 s et finit toujours. Le policier ne se bloque pas.
- [x] Les 2 cachettes fonctionnent : pas d'arrestation. Hors cachette : arrestation.
- [x] Équilibrage : le score sans rien faire est supérieur à 60 %. Un scénario de nettoyage documenté passe sous 25 % dans le temps du chrono.
- [ ] Le log ne contient aucun Warning ni Error du jeu. Aucune régression des systèmes : nettoyage, outils, Grab, Pull, lancer, corps, housse, ronde. *(QA revérif. n° 1 : non coché — R1 corrigé (la housse reste au sol), mais R5 : la housse traînée ne passe pas la porte entrée → salon, le trajet housse → corps → porte arrière est impossible.)*
- [x] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- **Tester avec de vrais déplacements**, pas seulement `BugItGo` (qui met en mode Ghost ; la commande `Walk` le rétablit).
- **Cas à tester** :
  - lancer un objet par **chaque** fenêtre ;
  - sortir la housse fermée par la porte arrière ;
  - essayer de sortir à pied par chaque ouverture ;
  - suivre toute la ronde caché dans chaque cachette ;
  - mesurer le score sans rien faire.

## Réalisation editeur-contenu (2026-12-11)
Détail complet, plan coté et gestes manuels : `doc/agents/editeur-contenu.md`, entrée T011.

- **Niveau** `Content/Nettoyeur/Maps/L_Maison.umap` (niveau simple, un seul fichier), *GameMode Override* = `BP_FirstPersonGameMode`. Maison 16 × 11 m (repère : x 0 → 1600, y 0 → 1100, sol z 0, plafond z 300–320), murs de 300 × 20 cm en `M_Mur`, sol `M_Sol`, sol extérieur. 6 pièces : entrée 3 × 6 m, salon 9 × 5, cuisine 7 × 5, couloir 13 × 1,8, chambre 7,5 × 4, salle de bain 5,5 × 4. 7 portes intérieures 100 × 210, porte d'entrée (ouest, y 800–900), porte arrière (cuisine, est, y 200–300), **4 fenêtres** 120 × 100 à 90 cm (salon et cuisine au nord, chambre et salle de bain au sud).
- **Meubles** (cubes colorés par `MI_Maison_*`, `Content/Nettoyeur/Maison/`) : canapé, table basse, bibliothèque, plan de travail, frigo, table, lit, armoire, table de nuit, baignoire, lavabo, WC, colonne de rangement, socle du bouton.
- **Éclairage** : soleil, ciel, brouillard ; une Point Light par pièce (60 cd).
- **Dehors** : 6 `ZoneDehors_*` (boîtes 3 × 3 × 3 m, 10 cm après la face extérieure des murs) ; 6 `Bloqueur_*` (cubes cachés en jeu, collision Custom : Query Only, WorldStatic, tout Ignore sauf **Pawn = Block**).
- **Spawn** (entrée) : `PlayerStart` (150 ; 950) regard nord, 4 outils, 1 housse, tableau, bouton sur socle, `ConfigMission` (`DA_Mission_Maison`).
- **Preuves (13, total 53)** : corps **démembré** au salon (12), bras (cuisine), jambe (chambre), bras (salle de bain) (3 × 4), **couteau masqué** entre le canapé et le mur (6), 5 taches dont une **traînée** salon → cuisine en 2 taches étirées (5 × 2), 1 empreinte sur la table de la cuisine (7, UV), lampe renversée (salon) et chaise renversée (cuisine) (2 × 3). Aucun asset de test.
- **Nouveaux assets** : `DA_TypePreuve_ObjetDeplace` (famille ObjetDeplace, gravité 3, Directe, évacuable) ; `BP_Preuve_Chaise`, `BP_Preuve_Lampe` (copies de `BP_Preuve_Couteau`, Grab + Launch) ; 5 `MI_Maison_*`.
- **Ronde** : `Policier_1` en (70 ; 850) à l'intérieur derrière la porte d'entrée ; `Chemin_Ronde1` : 20 points, 10 arrêts (entrée, salon ×2, cuisine ×2, couloir ×2, **embrasure** de la salle de bain, couloir, **embrasure** de la chambre, entrée) ; *Duree Arret* = **4 s** sur l'instance. Durée simulée 73 s, mesurée 80,8 s (éditeur en arrière-plan).
- **Cachettes** : (1) chambre, derrière l'armoire, x 360–440, y 980–1040, point (400 ; 1010) ; (2) salle de bain, derrière la colonne, x 1460–1540, y 780–900, point (1500 ; 800).
- **Menu** : `WBP_MenuPrincipal` → *Niveau Mission* = `L_Maison`. **Chrono** : `DA_Mission_Maison` **inchangé** (480 s, justifié dans le journal §4.10).
- **Équilibrage** : sans rien faire 40 / 53 = **75,5 %** ; scénario minimal réussi (housse avec corps + 3 morceaux par la porte arrière, lampe, chaise, couteau par les fenêtres, aucune tache nettoyée) 10 / 53 = **18,9 %**.
- **Écarts** : 4 fenêtres ; porte salon → cuisine alignée sur la porte arrière (chemin de la housse) et double accès au salon ; *Duree Arret* 4 s sur l'instance ; colonne ajoutée en salle de bain ; une seule empreinte (marge au-dessus de 60 %).
- **Point ouvert (orchestrateur)** : `Nettoyeur.Mission.Echapper` (ronde simulée) compte **aussi le couteau masqué** comme vu → 12 vues, 86,8 % ; fuir est donc plus pénalisant que rester caché (code T007/T010, hors périmètre).

**Correctifs R2/R3 (2026-12-11)** — détail : `doc/agents/editeur-contenu.md`, entrée « T011 — correctifs QA R2/R3 ».
- **R2** : `Salon_Canape` décalé de x 35–125 à **x 70–160** → fente de **60 cm** contre le mur ouest ; `Couteau_DerriereCanape` recentré en **(43 ; 200 ; 0,5)** (x 37–43) ; nouveau meuble **`Salon_BoutDeCanape`** (x 10–70, y 330–380, haut 80 cm, `MI_Maison_Bois`, BlockAll, Static) qui ferme le bout sud de la fente (sans lui, la police voyait le couteau en enfilade par la porte P1). La fente s'atteint par le **nord** (passage de 110 cm le long du mur nord ; contourner la table basse par l'est). 103 acteurs.
- **Vérifié** : rayons Visibility depuis tout le chemin de ronde (pas de 5 cm, 5 hauteurs d'yeux, 9 points du couteau, sans cône) → **0 libre sur 43 335** ; chemin du policier libre (capsule Pawn). PIE ronde complète, joueur en cachette 1 : couteau non vu, aucun `passage bloque`, joueur jamais vu, **`ECHEC RondeTerminee 75.5 % Vues = 11 Restantes = 2`**, 80,3 s. PIE visée : depuis (50 ; 65), tangage −45°, **focus = `Couteau_DerriereCanape`** → `ActionPrincipale` → tenu → porté pas à pas jusque devant F1 → `EntrerModeLancer` + `ActionPrincipale` → **`Preuve evacuee dehors : Couteau_DerriereCanape`**.
- **R3** : journal corrigé (`Sol_Dehors` = `WorldGridMaterial`, gardé) ; niveau inchangé sur ce point.
- **À revérifier par la QA** : saisie du couteau à la souris depuis le nord du canapé ; ronde (couteau non vu, cachettes 1 et 2) ; score sans rien faire 75,5 %. Le Pull (R1) n'a pas été testé ici.

## Procédure de test QA (valeurs attendues)
Ouvrir `L_Maison` (ou partir du menu). Éditeur **au premier plan** pour les mesures de durée et les tests de cachette (en arrière-plan, l'éditeur tourne à ≈ 3 images/s). Après un `BugItGo`, taper `Walk`.

| # | Procédure | Attendu |
|---|---|---|
| Q1 | Ouvrir `L_MenuPrincipal`, **Jouer** | `L_Maison` se charge, HUD + chrono 08:00, tableau lisible dans l'entrée (à droite du joueur), réticule ; log `Mission demarree : DA_Mission_Maison … 480 s` |
| Q2 | `Nettoyeur.ListePreuves` | **13 preuves, Total maximal = 53,00** ; `Corps_Demembre` gravité 12 (surchargée) ; aucune `Evacuee=oui` ; aucun nom `_Test` |
| Q3 | `Nettoyeur.Ronde.Etat` | `1 policier(s)`, `Policier_1 | Etat = Cache | Point 1/20 (arret) | Position = (70 ; 850 ; 92)` |
| Q4 | Parcourir les 6 pièces à pied | lisibles, éclairées, ciel bleu par les fenêtres ; aucun passage à travers un mur ou un meuble |
| Q5 | Marcher / sauter contre la porte d'entrée, la porte arrière et chaque fenêtre (y compris debout sur le plan de travail et sur la baignoire) | on ne sort jamais (porte d'entrée : arrêt à x ≈ 45 ; porte arrière : x ≈ 1555) |
| Q6 | Lancer un objet par **chaque** fenêtre : lampe (F1 salon), chaise (F2 cuisine), couteau (F3 chambre, le prendre derrière le canapé), un outil ou autre objet (F4 salle de bain) ; poser/lancer un objet par la porte d'entrée | `Preuve evacuee dehors : …` (ou `Outil jete dehors`) pour chacun |
| Q7 | Housse : la traîner au salon, l'ouvrir (E), y traîner le corps, y lâcher les 3 morceaux, la fermer, la traîner par P3 → cuisine → **porte arrière** | `Housse evacuee dehors : Housse, 4 preuve(s)` ; housse ouverte → refusée ; housse vide → refusée |
| Q8 | Aucune action, joueur caché en **cachette 1** (`BugItGo 400 1010 100 0 90 0`), `Nettoyeur.Mission.FinChrono`, vitesse 1 | arrêts aux points 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 (4 s), **aucun `passage bloque`**, jamais `voit le joueur` ; ronde **≈ 73–81 s** (60–90) ; `ECHEC | RondeTerminee | Score final = 75.5 % | Vues = 11 | Restantes = 2` (couteau et empreinte non vus) |
| Q9 | Même chose en **cachette 2** (`BugItGo 1500 800 100 0 90 0`) | jamais `voit le joueur`, fin normale |
| Q10 | Joueur au centre de la chambre (`BugItGo 700 900 100 0 90 0`), FinChrono, vitesse 1 | `voit le joueur` vers le point 16, puis `arrestation` → `ECHEC | Raison = Arrete` |
| Q11 | Scénario réussi : Q7 + lampe, chaise, couteau dehors, aucune tache nettoyée, se cacher, FinChrono | `SUCCES | Score final = 18.9 % | Vues = 5 | Evacuees = 7` (≈ 7,5 % si 3 taches nettoyées) |
| Q12 | `Nettoyeur.Mission.Echapper` sur une partie neuve, puis **Retour au menu** | résultat (`Raison = Echappe`, 12 vues, 86,8 % : voir point ouvert) puis `L_MenuPrincipal` |
| Q13 | Log `Saved/Logs/Nettoyeur.log` | aucun Warning ni Error de `LogMission`, `LogPolice`, `LogPreuves`, `LogCorps`, `LogOutils` |
| Q14 | Non-régression | `Lvl_FirstPerson` et `L_Maison01` non modifiés (`git status`) ; nettoyage (éponge sur une tache, chiffon sur l'empreinte), Grab, Pull, lancer visé, housse, ronde OK dans `L_Maison` |

## Tests du développeur (validation)
La revérification QA n° 2 (R5 + molette, D036) a été interrompue avant de rendre un résultat. Ces tests la remplacent et valent validation.

### Plan de `L_Maison` (vu de dessus, nord en haut)
```
 x:  0            300                 900   1050                1600
y=0  +----[F1]-----------------------+------[F2]--------------------+
     |#|canapé|      lampe↓          |   plan de travail             |
     |K|      |                      |   chaise↓     bras            |
     |#|      |   CORPS (démembré)   P3              table+empreinte P2 → DEHORS (porte arrière)
     |#|      |  table basse   ~~~~ traînée ~~~~>                    |
     |bout    |   SALON              |   CUISINE                     |
y=500+--[P1]--+--------[P4]----------+-----[P5]----------------------+
     |        P6              COULOIR                                |
y=700|        +----[P7]------------------+--------[P8]---------------+
     | ENTRÉE |  armoire     jambe        |  colonne                  |
     | outils |  [C1]                     |  [C2]       bras          |
PE ← | housse |       CHAMBRE    lit      |   SdB    lavabo baignoire |
     | tableau|                           |                           |
     | bouton |                           |                           |
y=1100+-------+-------[F3]----------------+----------[F4]-------------+
 K = couteau caché (fente de 60 cm entre le mur ouest et le canapé, accès par le nord)
 bout = meuble « bout de canapé » qui cache le couteau à la police
 [C1] cachette derrière l'armoire (≈ 400 ; 1010)   [C2] cachette derrière la colonne (≈ 1500 ; 800)
 PE = porte d'entrée (le policier part de là)   P2 = porte arrière   F1–F4 = fenêtres (à 90 cm du sol)
 Chaque ouverture extérieure (PE, P2, F1–F4) a une zone DEHORS juste derrière ; le joueur ne peut pas sortir.
```
Preuves : 13, total des gravités 53 → corps 12, 3 morceaux × 4, couteau 6, 5 taches × 2, empreinte 7 (UV, invisible pour la police), lampe 3, chaise 3.

### Tests (éditeur au premier plan, en jouant depuis le menu)
| # | Ce que tu fais | Ce que tu dois voir |
|---|---|---|
| 1 | Ouvre `L_MenuPrincipal`, Play, clique **Jouer** | la maison se charge ; HUD, chrono 08:00, réticule ; tableau lisible dans l'entrée |
| 2 | Fais le tour des 6 pièces à pied | tout est éclairé et lisible, ciel par les fenêtres, aucun trou, rien qui flotte |
| 3 | Essaie de sortir par la porte d'entrée, la porte arrière et chaque fenêtre (saute, monte sur le plan de travail et la baignoire) | tu ne sors jamais |
| 4 | **Molette sans objet** | change d'outil comme avant |
| 5 | Vise la housse, maintiens **R** et tourne sur toi | elle reste au sol et tourne avec toi |
| 6 | Toujours en tenant R, molette cran par cran (haut puis bas) | elle tourne de 15° par cran (haut = vers la droite), sans sauter, même après plusieurs tours |
| 7 | Aligne la housse sur la porte P1 et tire-la jusqu'au salon | elle passe la porte |
| 8 | Housse au salon : **E** pour l'ouvrir, tire le corps (R) dedans, ramène les 3 morceaux (bras cuisine, jambe chambre, bras salle de bain) et lâche-les dedans, **E** pour fermer | tout disparaît dans la housse |
| 9 | Tire la housse fermée par P3 (cuisine) puis dehors par la porte arrière P2 | message « housse évacuée », 4 preuves |
| 10 | Variante : essaie de sortir la housse vide ou ouverte | refusée avec un message |
| 11 | **Grab** (clic droit maintenu) sur la lampe, molette | elle tourne de 15° par cran sans s'incliner ; elle ne tourne pas quand tu tournes la tête |
| 12 | Toujours la lampe en main, clic gauche (mode lancer), molette | la **puissance** change (arc), l'objet ne tourne pas ; lance-la par la fenêtre F1 → évacuée |
| 13 | Chaise par la fenêtre F2 de la cuisine | évacuée |
| 14 | Couteau : passe par le nord du canapé, vise vers le bas dans la fente, attrape-le (clic droit), lance-le par une fenêtre | tu peux le viser et l'attraper ; évacué |
| 15 | Tire le corps (R) près de la table basse et du canapé | il peut monter sur la table basse (marche ≤ 50 cm), il ne doit **pas** passer à travers le canapé |
| 16 | Nettoie une tache avec l'éponge (E) | la tache s'efface comme avant |
| 17 | Va en cachette 1 (derrière l'armoire de la chambre), console `Nettoyeur.Mission.FinChrono` | le policier fait sa ronde (≈ 75–80 s) sans se bloquer et ne te voit pas ; résultat : si tu as tout fait jusqu'ici → **RÉUSSIE** (≈ 18,9 %, moins si tu as nettoyé des taches) |
| 18 | Nouvelle partie, ne fais rien, cache-toi en cachette 2 (derrière la colonne de la salle de bain), FinChrono | jamais vu ; **ÉCHOUÉE**, 75,5 %, « Toi, elle ne t'a pas vu » |
| 19 | Nouvelle partie, reste au milieu de la chambre, FinChrono | arrêté quand le policier arrive à la chambre |
| 20 | Nouvelle partie, bouton **S'échapper**, puis **Retour au menu** | résultat « Échappé » (86,8 %, limite connue), retour au menu |
| 21 | `Lvl_FirstPerson` : tire `BP_ObjetPull_Test` (R) au sol, contre une caisse, au bord du vide | glisse au sol, passe la caisse, lâché au bord du vide ; il bute contre les plateformes hautes (voulu, D035) |

## Ajouts du développeur (2026-12-13, pendant sa validation)
- **D037** : housse portée (Grab), intangible pour le joueur, poids selon le contenu (code fait, compilé).
- **D038** : champ de vision des policiers dessiné au sol pendant la ronde (`gameplay-cpp` + matériau par `editeur-contenu`).
- **D039** : S'échapper → la vraie ronde se joue, caméra en troisième personne derrière le policier ; plus de ronde simulée s'il y a des policiers (`gameplay-cpp`).
- **D040** : maison agrandie d'environ 25 % (≈ 20 × 14 m), portes intérieures de 120 cm ; chemin, cachettes, zones, bloqueurs et équilibrage refaits (`editeur-contenu`).

Critères ajoutés :
- [ ] Pendant la ronde, la zone vue par chaque policier est visible au sol, coupée par les murs et les meubles, et suit son regard (arrêts compris) ; rien avant ni après la ronde.
- [ ] S'échapper (pendant le nettoyage ou pendant la ronde) → caméra en 3e personne derrière le policier jusqu'à la fin du chemin → résultat `Echappe` ; seules les preuves touchées par les rayons sont vues (le couteau caché ne l'est pas) ; ce que le joueur portait est emporté.
- [ ] Maison agrandie (~20 × 14 m, portes 120 cm), tous les critères de niveau ci-dessus revérifiés (sorties, zones, ronde 60–90 s, cachettes, > 60 % sans rien faire, < 25 % en scénario de réussite).

## Réalisation gameplay-cpp — D038, D039 (2026-12-13)
**Statut de cette partie :** code compilé (Editor Development et Game Shipping, 0 erreur, 0 avertissement), **non testé en jeu** ; prêt pour QA **après** le geste éditeur ci-dessous. Détail : `doc/agents/gameplay-cpp.md`, entrée « T011 — D038 champ de vision visible, D039 fuite en 3e personne ».
- **D038** : `APolicier` a un composant `ChampVision` (maillage procédural) : éventail de 32 rayons Visibility depuis les yeux, mêmes demi-angle et portée que le regard, recalculé toutes les 0,1 s pendant la ronde, posé 2 cm au-dessus du sol, caché hors ronde. Réglages *Policier | Champ de vision*. Plugin `ProceduralMeshComponent` (Build.cs + `.uproject`).
- **D039** : S'échapper avec des policiers → le joueur quitte la maison (caché, sans collision ni touches ; ce qu'il porte est emporté et caché), la vraie ronde se joue, vue par `BrasCamera` + `CameraSuivi` du premier policier (`SetViewTargetWithBlend`, 1 s) ; réticule, ceinture et prompt cachés ; plus de vue ni d'arrestation du joueur ; bilan : seules les preuves touchées par les rayons sont vues. Sans policier : ronde simulée comme avant.
- **Geste éditeur (`editeur-contenu`)** : créer `M_ChampVision` (Translucent, Unlit, Two Sided, Emissive jaune-orangé, Opacity 0,25) et le mettre dans `BP_Policier` → *Materiau Champ Vision* (procédure : journal gameplay-cpp §4).
- **QA doit vérifier** : tests V1–V5 et E1–E10 du journal gameplay-cpp §5 (zone au sol pendant la ronde seulement, coupée par les murs, suit le balayage ; fuite pendant le nettoyage et pendant la ronde ; caméra derrière le policier sans traverser les murs ; `Echappe` avec couteau caché non vu ; emportés ; pas d'arrestation après la fuite ; ronde simulée sans policier ; non-régression ronde / arrestation / cachettes ; log propre).

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
