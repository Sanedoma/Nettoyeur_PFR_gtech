# T011 — La maison (greybox)

**Statut :** ✅ Validé par le développeur (2026-12-14), après QA (2 renvois : R1 Pull au plafond → D035, R2 couteau inatteignable, R5 housse bloquée aux portes → D036/D037 ; R6 scénario et R7 touches corrigés dans la doc). Ajouts du développeur en cours de validation : D036–D040. Merge dans l'ordre D011.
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
- [ ] Équilibrage : le score sans rien faire est supérieur à 60 %. Un scénario de nettoyage documenté passe sous 25 % dans le temps du chrono. *(QA revérif. n° 2 : 75,5 % OK ; mais le scénario documenté (18,9 %, aucune tache nettoyée) donne **27,1 % ECHEC** joué avec les vrais gestes : le corps traîné et les morceaux portés saignent (+3 taches, total 59). R6.)*
- [x] Le log ne contient aucun Warning ni Error du jeu. Aucune régression des systèmes : nettoyage, outils, Grab, Pull, lancer, corps, housse, ronde. *(QA revérif. n° 2 : log propre sur deux sessions ; R5 corrigé par D036/D037 : housse portée par P1, P3, P2.)*
- [ ] Journaux, notions et **Fil pédagogique** conformes. *(QA revérif. n° 2 : R7, « clic gauche » pour porter / poser la housse dans la fiche (Q7, Q9, tests 5, 7, 8, 9, 11), `gameplay-cpp.md`, `editeur-contenu.md`, `00_etat-projet.md` ; le jeu suit D019 : clic droit maintenu = porter. Valeurs du scénario : R6.)*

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
*(Historique : maison 16 × 11 m. Cotes, chemin, cachettes et positions remplacés le 2026-12-13 par D040 : voir « Réalisation editeur-contenu — D040, D038, D037 ».)*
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
*Mise à jour 2026-12-13 pour la maison agrandie (D040) et D037, D038, D039. Remplace la version du 2026-12-11.*
Ouvrir `L_Maison` (ou partir du menu). Éditeur **au premier plan** pour les durées, les cachettes et l'aspect visuel (en arrière-plan, l'éditeur tourne à ≈ 3 images/s : durées ≈ +10 s, et un objet tenu peut osciller ; si besoin `slomo 0.25` pendant les tests physiques). Après un `BugItGo`, taper `Walk`.

| # | Procédure | Attendu |
|---|---|---|
| Q1 | Ouvrir `L_MenuPrincipal`, **Jouer** | `L_Maison` se charge, HUD + chrono 08:00, tableau lisible dans l'entrée (mur est, face à la porte d'entrée), réticule ; log `Mission demarree : DA_Mission_Maison … 480 s` |
| Q2 | `Nettoyeur.ListePreuves` | **13 preuves, Total maximal = 53,00** ; `Corps_Demembre` 12 (surchargée) ; aucune `Evacuee=oui` ; aucun `_Test` |
| Q3 | `Nettoyeur.Ronde.Etat` | `Policier_1 | Etat = Cache | Point 1/20 (arret) | Position = (70 ; 1060 ; 92) | … | Champ de vision = cache` |
| Q4 | Parcourir les 6 pièces | maison ≈ 20 × 14 m, portes de 120 cm, pièces éclairées, ciel par les fenêtres ; rien ne flotte, aucun trou |
| Q5 | Marcher / sauter contre PE, P2 et chaque fenêtre (y compris debout sur le plan de travail et la baignoire) | on ne sort jamais (PE : arrêt à x ≈ 44 ; P2 : x ≈ 1956) |
| Q6 | Lancer un objet par **chaque** fenêtre et par PE : lampe (F1), chaise (F2), couteau (le prendre derrière le canapé par le nord), un outil (F3, F4, PE) | `Preuve evacuee dehors : …` / `Outil jete dehors : …` |
| Q7 | **D037** : viser la housse (entrée) | prompt « Clic droit (maintenir) : Porter », « E : Ouvrir la housse », pas de ligne R ; Détails de l'instance : `CorpsPhysique` Pawn = Ignore, sans flèche jaune ; interactions [Grab, Utiliser] |
| Q8 | **D037** : marcher et courir dans la housse posée au sol | elle ne bouge pas, ne traverse aucun mur |
| Q9 | **D037** : la porter (clic droit maintenu), molette pour l'aligner, P1 → salon ; l'ouvrir (E), y ranger le corps (traîné avec R) et les 3 morceaux, fermer (E) ; la porter par P3 puis P2 et la lâcher dehors | passe toutes les portes ; vitesse ≈ 283 cm/s pleine (`Nettoyeur.Housse` : `Masse contenu = 88.0 kg | Facteur de vitesse = 0.47`) ; `Housse evacuee dehors : Housse, 4 preuve(s)` ; housse vide ou ouverte → refusée |
| Q10 | **D038** : `FinChrono`, regarder le policier (et `Ronde.Etat`) | zone jaune-orangé translucide au sol devant lui (éventail 90°), coupée par les murs, l'armoire, la colonne ; suit ses demi-tours et balaie aux arrêts ; `Champ de vision = affiche` ; par une fenêtre ouverte elle se prolonge dehors (voulu) ; disparue sur l'écran de résultat |
| Q11 | Aucune action, **cachette 1** (`BugItGo 460 1320 100 0 90 0`), `FinChrono`, vitesse 1 | arrêts aux points 0, 3, 4, 6, 8, 10, 12, 14, 16, 19 (**3,0 s**) ; aucun `passage bloque` ; jamais `voit le joueur` ; ronde **≈ 70 s** au premier plan (79 s en arrière-plan) ; `ECHEC | RondeTerminee | Score final = 75.5 % | Vues = 11 | Restantes = 2` (couteau et empreinte non vus) |
| Q12 | Même chose en **cachette 2** (`BugItGo 1795 900 100 0 180 0`) | jamais vu, même résultat |
| Q13 | Joueur au centre de la chambre (`BugItGo 840 1125 100 0 90 0`), FinChrono, **vitesse de ronde 1** (à vitesse 2, le temps de vue peut ne pas atteindre 0,5 s) | `voit le joueur` en arrivant à la chambre (après l'arrêt 14), `arrestation` → `ECHEC | Raison = Arrete` |
| Q14 | Scénario réussi **avec les vrais gestes** : Q9 + lampe, chaise, couteau dehors, puis **nettoyer les traces de sang laissées en traînant le corps et en portant les morceaux** (au moins 2), cachette 1, FinChrono | `SUCCES`, score < 25 % (QA : 27,1 % sans nettoyer les traces, 20,3 % en en nettoyant 2 ; le chiffre exact dépend du nombre de traces laissées). Le 18,9 % « sans aucune tache » ne vaut que si les morceaux sont rangés sans saigner (`Nettoyeur.TestRanger`) |
| Q15 | **D039** : partie neuve, `Nettoyeur.Mission.Echapper` (ou bouton S'échapper) | fondu vers une vue derrière et au-dessus du policier, dans la maison ; plus de réticule ni de ceinture ; logs `Le joueur s'echappe…`, `Camera : la vue suit le policier Policier_1…`, `… quitte la maison…`, `0 objet(s) emporte(s)` ; ronde complète ; `ECHEC | Raison = Echappe | 75.5 % | Vues = 11 | Restantes = 2` (couteau caché **non vu**) ; **Retour au menu** → `L_MenuPrincipal` |
| Q16 | **D039** : FinChrono, cachette 1, ~20 s après `Echapper` | `Le joueur s'echappe pendant la ronde…`, vue sur le policier qui continue, fin `Raison = Echappe`, 75,5 % |
| Q17 | **D039** : partie neuve, prendre la lampe, S'échapper | lampe emportée (`1 objet(s) emporte(s), dont 1 preuve(s)`) ; fin `Vues = 10 | Emportees = 1`, 69,8 % (non testé par `editeur-contenu`) |
| Q18 | Log `Saved/Logs/Nettoyeur.log` | aucun Warning ni Error de `LogMission`, `LogPolice`, `LogPreuves`, `LogCorps`, `LogOutils` |
| Q19 | Non-régression | `Lvl_FirstPerson` et `L_Maison01` non modifiés (`git status`) ; nettoyage (éponge, chiffon sur l'empreinte), Grab, Pull du corps, lancer visé |

## Tests du développeur (validation)
*Mis à jour le 2026-12-13 pour la maison agrandie (D040) et les ajouts D037, D038, D039. Valeurs mesurées par `editeur-contenu` (éditeur en arrière-plan) ; au premier plan les rondes sont un peu plus courtes.*

### Plan de `L_Maison` (vu de dessus, nord en haut) — 20 × 14 m
```
x (cm)  0   130  250 375  565 685 750 870      1125     1380 1500 1565 1685       2000
y=0     +-------------------[F1]-----------------+---------------[F2]-----------------+
        |K|canape|  table                        |  plan de travail            chaise |
        | |      |  basse                        |    bras                            |
y=250   | |      |                               P3 ~traînée~               table     P2 -> DEHORS
        |bout    |       CORPS      SALON        P3                         +empreinte P2
y=370   |  lampe                                 |        CUISINE               frigo |
y=625   +--P1--+----------------P4----------biblio+---------P5---------------------------+
        |      P6                    COULOIR                                            |
y=850   | ENTRÉE+-------P7--------------------------+-----P8---------+[col.]-[C2]--------+
        |       |                      lit        | lavabo                              |
y=1000  PE      |                                 |        SALLE DE BAIN                |
        |outils |      CHAMBRE                    |   bras    tache                     |
y=1120  PE tabl.|   jambe                         |                                     |
        |housse |armoire                          |                                     |
        |bouton |[C1]                             | WC                     baignoire    |
y=1400  +-------+-------------[F3]----------------+-----------------[F4]--------------+
 K = couteau caché (fente de 60 cm entre le mur ouest et le canapé, accès par le nord)
 bout = « bout de canapé » qui cache le couteau à la police
 [C1] cachette derrière l'armoire (460 ; 1320)   [C2] cachette derrière la colonne, contre le mur nord (1795 ; 900)
 PE = porte d'entrée (le policier part de là)   P2 = porte arrière, alignée avec P3   F1–F4 = fenêtres (90 → 190 cm)
 Toutes les portes font 120 cm de large (210 de haut) ; chaque ouverture extérieure a une zone DEHORS juste derrière.
```
Pièces : salon 11 × 6 m, cuisine 8,5 × 6, couloir 16 × 2, entrée 3,5 × 7,5, chambre 9 × 5,3, salle de bain 6,8 × 5,3.
Preuves : 13, total 53 → corps 12, 3 morceaux × 4, couteau 6, 5 taches × 2, empreinte 7 (UV, jamais vue par la police), lampe 3, chaise 3. Sans rien faire : **75,5 %** ; scénario minimal : **18,9 %**.

### Tests (éditeur au premier plan, en jouant depuis le menu)
| # | Ce que tu fais | Ce que tu dois voir |
|---|---|---|
| 1 | Ouvre `L_MenuPrincipal`, Play, clique **Jouer** | la maison se charge ; HUD, chrono 08:00, réticule ; tableau lisible dans l'entrée |
| 2 | Fais le tour des 6 pièces à pied | pièces plus grandes qu'avant, portes larges (120 cm), tout éclairé, ciel par les fenêtres, rien qui flotte |
| 3 | Essaie de sortir par la porte d'entrée, la porte arrière et chaque fenêtre (saute, monte sur le plan de travail et la baignoire) | tu ne sors jamais |
| 4 | **Molette sans objet** | change d'outil comme avant |
| 5 | Vise la housse dans l'entrée : regarde le prompt | « Clic droit (maintenir) : Porter » et « E : Ouvrir la housse », plus de « R » |
| 6 | Marche puis cours dans la housse posée au sol, plusieurs fois | elle ne bouge pas, ne disparaît pas (D037) |
| 7 | **Maintiens le clic droit** sur la housse : tu la portes ; molette cran par cran | elle tourne de 15° par cran ; aligne-la et passe la porte P1 vers le salon ; elle passe sans forcer |
| 8 | Pose-la au salon (relâche le clic droit), **E** pour l'ouvrir, tire le corps (R) dedans, ramène les 3 morceaux (bras cuisine, jambe chambre, bras salle de bain) et lâche-les dedans, **E** pour fermer | tout disparaît dans la housse |
| 9 | Reprends-la (clic droit maintenu) et porte-la par P3 (cuisine) puis la porte arrière P2 ; lâche-la dehors | tu es **nettement plus lent** (≈ moitié de ta vitesse) ; message « housse évacuée », 4 preuves |
| 10 | Variante : sors la housse vide, ou ouverte | refusée avec un message |
| 11 | Lampe : maintiens le clic droit pour la porter, clic gauche pour armer l'arc (molette = puissance), relâche le clic droit pour la lancer par F1 | évacuée |
| 12 | Chaise par la fenêtre F2 de la cuisine | évacuée |
| 13 | Couteau : passe par le nord du canapé, vise vers le bas dans la fente, prends-le, lance-le par une fenêtre | tu peux le viser et le prendre ; évacué |
| 14 | Nettoie une tache avec l'éponge | la tache s'efface comme avant |
| 15 | Va en **cachette 1** (derrière l'armoire de la chambre, côté mur sud), console `Nettoyeur.Mission.FinChrono` | le policier apparaît, une **zone jaune translucide au sol** devant lui montre ce qu'il voit ; elle s'arrête aux murs, balaie aux arrêts ; ronde ≈ 70 s sans blocage ; il ne te voit pas ; si tu as tout fait **et nettoyé les traces de sang que tu as laissées** en traînant le corps et en portant les morceaux : **RÉUSSIE** (< 25 % ; sans nettoyer ces traces, la QA a obtenu 27,1 % → échec) ; plus de zone jaune sur l'écran de résultat |
| 16 | Nouvelle partie, ne fais rien, **cachette 2** (salle de bain, derrière la colonne, contre le mur nord), FinChrono | jamais vu ; **ÉCHOUÉE**, 75,5 % |
| 17 | Nouvelle partie, reste au milieu de la chambre, FinChrono | arrêté quand le policier arrive à la chambre |
| 18 | Nouvelle partie, bouton **S'échapper** tout de suite | la vue passe **derrière le policier, en troisième personne** ; il fait toute sa ronde (la zone jaune est visible) ; résultat « Échappé », **75,5 %** (le couteau caché n'est pas vu) ; **Retour au menu** fonctionne |
| 19 | Nouvelle partie, cache-toi, FinChrono, puis S'échapper au milieu de la ronde | la vue passe sur le policier, qui continue où il en était ; résultat « Échappé » |
| 20 | Nouvelle partie, prends la lampe à la main, S'échapper | la lampe part avec toi : résultat avec 1 preuve « emportée » (≈ 69,8 %) |
| 21 | `Lvl_FirstPerson` : tire `BP_ObjetPull_Test` (R) au sol, contre une caisse, au bord du vide | comme avant (D035) |

## Ajouts du développeur (2026-12-13, pendant sa validation)
- **D037** : housse portée (Grab), intangible pour le joueur, poids selon le contenu (code fait, compilé).
- **D038** : champ de vision des policiers dessiné au sol pendant la ronde (`gameplay-cpp` + matériau par `editeur-contenu`).
- **D039** : S'échapper → la vraie ronde se joue, caméra en troisième personne derrière le policier ; plus de ronde simulée s'il y a des policiers (`gameplay-cpp`).
- **D040** : maison agrandie d'environ 25 % (≈ 20 × 14 m), portes intérieures de 120 cm ; chemin, cachettes, zones, bloqueurs et équilibrage refaits (`editeur-contenu`).

Critères ajoutés :
- [x] Pendant la ronde, la zone vue par chaque policier est visible au sol, coupée par les murs et les meubles, et suit son regard (arrêts compris) ; rien avant ni après la ronde. *(QA revérif. n° 2 : caché / affiché / caché vérifié, capture en 3e personne ; découpage et balayage à confirmer à l'œil par le développeur.)*
- [x] S'échapper (pendant le nettoyage ou pendant la ronde) → caméra en 3e personne derrière le policier jusqu'à la fin du chemin → résultat `Echappe` ; seules les preuves touchées par les rayons sont vues (le couteau caché ne l'est pas) ; ce que le joueur portait est emporté. *(QA revérif. n° 2 : 75,5 % Vues 11 couteau non vu ; lampe emportée ; ronde simulée sans policier non testable en jeu, code relu.)*
- [ ] Maison agrandie (~20 × 14 m, portes 120 cm), tous les critères de niveau ci-dessus revérifiés (sorties, zones, ronde 60–90 s, cachettes, > 60 % sans rien faire, < 25 % en scénario de réussite). *(QA revérif. n° 2 : tout OK (ronde 71,1 s, sorties bloquées, cachettes, arrestation à vitesse 1, 75,5 %) sauf « < 25 % en scénario de réussite » : R6.)*

## Réalisation gameplay-cpp — D038, D039 (2026-12-13)
**Statut de cette partie :** code compilé (Editor Development et Game Shipping, 0 erreur, 0 avertissement), **non testé en jeu** ; prêt pour QA **après** le geste éditeur ci-dessous. Détail : `doc/agents/gameplay-cpp.md`, entrée « T011 — D038 champ de vision visible, D039 fuite en 3e personne ».
- **D038** : `APolicier` a un composant `ChampVision` (maillage procédural) : éventail de 32 rayons Visibility depuis les yeux, mêmes demi-angle et portée que le regard, recalculé toutes les 0,1 s pendant la ronde, posé 2 cm au-dessus du sol, caché hors ronde. Réglages *Policier | Champ de vision*. Plugin `ProceduralMeshComponent` (Build.cs + `.uproject`).
- **D039** : S'échapper avec des policiers → le joueur quitte la maison (caché, sans collision ni touches ; ce qu'il porte est emporté et caché), la vraie ronde se joue, vue par `BrasCamera` + `CameraSuivi` du premier policier (`SetViewTargetWithBlend`, 1 s) ; réticule, ceinture et prompt cachés ; plus de vue ni d'arrestation du joueur ; bilan : seules les preuves touchées par les rayons sont vues. Sans policier : ronde simulée comme avant.
- **Geste éditeur (`editeur-contenu`)** : créer `M_ChampVision` (Translucent, Unlit, Two Sided, Emissive jaune-orangé, Opacity 0,25) et le mettre dans `BP_Policier` → *Materiau Champ Vision* (procédure : journal gameplay-cpp §4).
- **QA doit vérifier** : tests V1–V5 et E1–E10 du journal gameplay-cpp §5 (zone au sol pendant la ronde seulement, coupée par les murs, suit le balayage ; fuite pendant le nettoyage et pendant la ronde ; caméra derrière le policier sans traverser les murs ; `Echappe` avec couteau caché non vu ; emportés ; pas d'arrestation après la fuite ; ronde simulée sans policier ; non-régression ronde / arrestation / cachettes ; log propre).

## Réalisation editeur-contenu — D040, D038, D037 (2026-12-13)
Détail, plan coté et gestes : `doc/agents/editeur-contenu.md`, entrée « T011 — D040 maison agrandie, D038 matériau du champ de vision, D037 vérification de la housse ».
- **D038** : `Content/Nettoyeur/Police/M_ChampVision` (Translucent, Unlit, Two Sided, Emissive (1 ; 0,6 ; 0,1), Opacity 0,25) ; `BP_Policier` → *Materiau Champ Vision* ; `Policier_1` ne surcharge pas. En PIE : zone affichée pendant la ronde seulement, bord coupé aux murs (sommets relevés).
- **D037** : housse de `L_Maison` sans surcharge (Pawn = Ignore, [Grab, Utiliser]). Portée à travers P1, P3, P2 (120 cm), pleine → évacuée ; traversée par le joueur → 0 cm de déplacement ; vitesse 283 cm/s pleine (facteur 0,47).
- **D040** : maison **20 × 14 m** reconstruite (39 morceaux de mur, mêmes pièces, mêmes ouvertures ; **toutes** les portes à 120 cm, extérieures comprises — écart à valider) ; meubles, preuves, spawn, lumières (rayon 1100), 6 zones, 6 bloqueurs déplacés ; chemin refait (20 points, arrêt 12 à 1 m dans la salle de bain) ; *Duree Arret* de `Policier_1` revenue à **3 s** (valeur du Blueprint) ; cachettes (460 ; 1320) et (1795 ; 900) ; coin du couteau inchangé (0 rayon libre sur 26 415). 103 acteurs.
- **Mesures (PIE, arrière-plan)** : ronde 79,3 s (simulée 69,5 s) ; cachettes 1 et 2 jamais vues ; hors cachette → `Arrete` ; sans rien faire **75,5 %** ; scénario réussi **18,9 %** (SUCCES) ; Échapper pendant le nettoyage et pendant la ronde → `Echappe`, 75,5 %, couteau non vu, caméra derrière le policier ; menu → Jouer → Retour au menu OK ; log sans Warning ni Error du jeu.
- **À vérifier par la QA** : procédure ci-dessus (Q1–Q19), en particulier l'aspect visuel de la zone et de la caméra (non capturés : éditeur en arrière-plan) et Q17 (non testé).

## Fil pédagogique
- **Ce que le joueur voit :** en cliquant sur Jouer, on arrive dans une maison grise de six pièces (entrée, salon, cuisine, couloir, chambre, salle de bain). Le crime est éparpillé : un corps démembré au salon, ses morceaux dans d'autres pièces, des taches, une lampe et une chaise renversées, un couteau glissé derrière le canapé. On porte la housse (clic droit maintenu), on la tourne à la molette pour passer les portes, on y range le corps et les morceaux, et on la sort par la porte de la cuisine ; on lance les objets par les fenêtres. Quand la police arrive, une zone jaune au sol montre ce qu'elle voit. Si on s'enfuit, on regarde la ronde derrière le policier.
- **L'idée en mots simples :** un niveau, c'est une maquette : des boîtes grises pour les murs et les meubles, comme un décor en carton, avant de peindre. Ce qui compte d'abord, c'est que le jeu marche dedans : qu'on ne puisse pas sortir, que la police ait un chemin, qu'il y ait des cachettes, et que gagner soit possible mais pas facile.
- **Ce qu'on apprend :** construire une greybox avec des cubes et des matériaux simples ; un niveau « simple » (sans World Partition) ; un mur invisible qui ne bloque que le joueur (profil de collision personnalisé) ; placer des zones et un chemin en vérifiant avec des rayons ce que la police voit ; équilibrer un score avec un calcul avant de jouer ; un maillage fabriqué par le code (champ de vision) ; changer de caméra (`SetViewTargetWithBlend`, Spring Arm) ; un angle relatif et sa normalisation (molette). Voir `doc/notions.md`.
- **Étapes à refaire :** 1) dessiner le plan coté sur papier ; 2) murs, sol, plafond, ouvertures ; 3) meubles ; 4) lumières ; 5) zones Dehors et murs invisibles ; 6) spawn (outils, housse, tableau, bouton, ConfigMission) ; 7) preuves ; 8) chemin de ronde, policier, cachettes ; 9) brancher le menu ; 10) tester la ronde et le score, ajuster. Détail : journaux `editeur-contenu.md`, `gameplay-cpp.md`, entrées T011.
- **Pièges rencontrés :** dans une maison avec plafond, l'objet tiré montait sur le toit (le rayon qui cherchait le sol partait de trop haut) → partir du bas de l'objet (D035) ; un couteau trop bien caché devient impossible à ramasser → tester aussi avec la vraie visée ; une housse longue ne passait pas les portes → la faire tourner (D036) et la porter (D037) ; le « scénario gagnant » calculé échouait en vrai parce que le corps saigne quand on le traîne → toujours rejouer avec les vrais gestes. Leçon : un niveau se vérifie en jouant comme un joueur, pas seulement en comptant.
- **Pour aller plus loin :** ajoute un deuxième policier avec son propre chemin dans la chambre et la salle de bain, puis cherche une nouvelle cachette ; ou ajoute un placard où cacher la lampe au lieu de la jeter dehors.
