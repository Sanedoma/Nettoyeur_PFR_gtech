# T011 — La maison (greybox)

**Statut :** En cours (démarrée le 2026-12-11)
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
- [ ] Menu → Jouer ouvre `L_Maison` ; la mission démarre (HUD, chrono, tableau) ; S'échapper → résultat → menu.
- [ ] La maison a 5 à 6 pièces lisibles, des ouvertures extérieures, un plafond et un éclairage suffisant ; le joueur ne peut pas sortir ni passer à travers un mur.
- [ ] Le spawn contient : 4 outils, 1 housse, le tableau et le bouton.
- [ ] Toutes les preuves prévues sont placées, sans aucun asset de test. Une preuve est masquée au départ.
- [ ] Chaque ouverture extérieure évacue un objet lancé ou une housse fermée. Aucune preuve n'est évacuée au démarrage. Aucune zone ne touche l'intérieur.
- [ ] La ronde passe par toutes les pièces, dure 60 à 90 s et finit toujours. Le policier ne se bloque pas.
- [ ] Les 2 cachettes fonctionnent : pas d'arrestation. Hors cachette : arrestation.
- [ ] Équilibrage : le score sans rien faire est supérieur à 60 %. Un scénario de nettoyage documenté passe sous 25 % dans le temps du chrono.
- [ ] Le log ne contient aucun Warning ni Error du jeu. Aucune régression des systèmes : nettoyage, outils, Grab, Pull, lancer, corps, housse, ronde.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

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

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
