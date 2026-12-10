# T008 — Évacuer dehors

**Statut :** ✅ Validé par le développeur (2026-12-10), après QA (validé du premier coup, 2026-12-10). Merge dans l'ordre D011.
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T008-evacuer-dehors`, depuis `tache/T007-mission-menus` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §5 (preuves, emplacements), D024 (« évacuer dehors »), D026
**Dépend de :** T007 (validée)

## Objectif
Une preuve qu'on peut porter (outil souillé, arme, objet…) jetée ou posée **dehors** — par une fenêtre ou une porte — est **traitée**. Elle ne compte plus dans le score et disparaît de la scène. C'est la troisième façon de traiter une preuve, après nettoyer et emporter (D026). Le corps et ses parties sont **refusés** hors de la housse ; la housse elle-même arrive en T009.

## Règles (D027, orchestrateur)
- **Volume `AZoneDehors`** : une boîte placée derrière chaque porte ou fenêtre ouverte sur l'extérieur.
- **Quand une preuve est évacuée.** Il faut que les quatre conditions soient vraies à la fois :
  1. un acteur portant un `UEvidenceComponent` se trouve **dans** le volume ;
  2. il n'est **ni tenu** (Grab/Pull) **ni attaché** au joueur (outil rangé ou en main) ;
  3. sa preuve est Active ;
  4. son type l'autorise.

  On vérifie à l'entrée dans le volume, et aussi quand on relâche ou lance l'objet à l'intérieur du volume.
  - Par conséquent, traverser la porte avec l'éponge en ceinture **n'évacue rien**.
- **Ce que devient une preuve évacuée.** On réutilise `DefinirEmplacement(HorsZone)` (T005) et on ajoute un état ou une règle pour qu'une preuve HorsZone :
  - ne compte plus dans le **score de détection** ;
  - ne soit **pas vue** par la ronde ;
  - garde sa gravité dans le **total**, comme une preuve détruite (D014) — sinon, évacuer ferait monter le score des autres preuves.
- **Ce que devient l'acteur.** Il disparaît (caché, sans collision ni physique, ou détruit).
  - Le registre doit **continuer à le compter** comme « traité / évacué ». La QA de T007 a montré qu'une preuve détruite quitte le registre et n'apparaît plus dans « Traitées ». Choisis la solution la plus simple qui garde le comptage juste et justifie-la.
- **Règle par type.** Ajouter à `UEvidenceTypeDataAsset` un booléen du genre `bEvacuableSeul`, vrai par défaut. S'il est faux (le corps et ses parties en T009) :
  - la preuve est **refusée** : elle n'est pas traitée et reste physiquement là ;
  - un message s'affiche à l'écran (« Il faut le mettre dans la housse ») ;
  - un log est écrit.

  T009 ajoutera l'exception « dans la housse ».
- **Objets sans preuve.** Un objet sans `UEvidenceComponent` qui entre dans le volume n'est pas touché.
- **Joueur.** Le joueur qui entre dans le volume ne déclenche rien. En T011, la géométrie de la maison l'empêchera de sortir.
- **Outil évacué.** Si un outil est évacué depuis le sol (souillé ou non), il sort aussi de l'inventaire s'il y était référencé.
  - Un outil **propre** n'est pas une preuve. Voir la question 1 ci-dessous.
- **Résultat (`FResultatMission`).** Ajouter **« Preuves évacuées »**. « Traitées » = neutralisées + évacuées, à préciser dans la doc.
  - La QA de T007 a montré que les preuves emportées tombaient dans « restantes ». Ajouter **« Emportées »**, c'est-à-dire attachées au joueur quand il s'échappe, pour que « restantes » veuille dire « laissées dans la maison ».

### Questions à trancher par gameplay-cpp (proposer, justifier)
1. **Outil propre jeté dehors.** On le fait disparaître lui aussi (cohérent pour le joueur) ou on le laisse ? Recommandation : il disparaît et sort de l'inventaire, sans compter comme une preuve.
2. **Message à l'écran.** Faut-il réutiliser `OnMessageInventaire` / `TexteMessage` de la ceinture ou créer un message générique ? Recommandation : un canal de message générique réutilisable, si c'est simple, sinon réutiliser celui de la ceinture.

## Travail attendu

### `gameplay-cpp`
1. **`AZoneDehors`** (`Source/Nettoyeur/Mission/` ou `Evidence/`, à justifier) : `UBoxComponent` qui détecte les recouvrements (overlap) des objets physiques, avec la logique décrite ci-dessus.
2. **Données et registre** :
   - `bEvacuableSeul` dans le type de preuve ;
   - l'état « évacuée » et son effet sur le score, le total et la ronde ;
   - les compteurs pour le résultat.
3. **Relâcher dans la zone** : quand on relâche ou lance un objet déjà dans le volume, il est évacué. Choisis le moyen le plus simple : une vérification par la zone (overlap persistant ou minuterie courte), ou un appel depuis `InteractionComponent`.
4. **Écran de résultat et commande `Nettoyeur.Mission.Etat`** : les nouvelles lignes Évacuées et Emportées.
5. **Commandes console** (hors Shipping), si utile pour la QA. Par exemple `Nettoyeur.TestEvacuer <n>` ou un `ListePreuves HorsZone` étendu.
6. **Préparer le test.** Il n'existe aujourd'hui **aucune preuve portable** en dehors des outils souillés. Propose une preuve de test simple :
   - `DA_TypePreuve_Arme` (Arme, gravité 6, Directe) ;
   - `BP_Preuve_Couteau`, une forme de base saisissable avec le profil [Grab] et un `UEvidenceComponent` ;
   - `DA_TypePreuve_PartieCorps_Test` avec `bEvacuableSeul` = faux, pour tester le refus.

   Les assets sont créés par `editeur-contenu`. Toi, tu écris la procédure.
7. **Documentation** :
   - journal avec « Pièges / gestes clés » ;
   - notions (overlap, `UBoxComponent`, cacher ou détruire un acteur…, si elles ne sont pas déjà dans l'index) ;
   - procédure éditeur pour `editeur-contenu` ;
   - procédure de test qa avec valeurs attendues (total, score avant et après évacuation, compteurs) ;
   - statut de la fiche → « Code écrit, à compiler ».

### `editeur-contenu`
- Créer les assets de test du point 6.
- Placer dans `Lvl_FirstPerson` (niveau de mission jusqu'à T011) **un** `AZoneDehors`, au bord de l'arène, accessible par un lancer depuis le spawn. Le signaler par une forme ou un texte, par exemple un plan au sol coloré « DEHORS ».
- Placer le couteau et la partie de corps de test près du spawn.

## Fichiers / assets autorisés
- **Code :** `Source/Nettoyeur/Mission/*`, `Source/Nettoyeur/Evidence/*`, `InteractionComponent.*` (accroche au relâchement seulement), `Outils/InventaireComponent.*` et `Outils/WidgetCeinture.*` (sortie d'inventaire, message), `PersonnageNettoyeur.*` si besoin.
- **Contenu :** `Content/Nettoyeur/Preuves/*` (nouveaux types et BP de test), `Content/Nettoyeur/Mission/*` (widgets si une ligne s'ajoute), `Lvl_FirstPerson`.

## Hors périmètre
- La housse et le corps réel (T009).
- La police (T010).
- La maison et ses vraies portes et fenêtres (T011).
- Le van.
- L'enterrement (`Enterree`).

## Critères d'acceptation
- [x] Compilation sans erreur ni avertissement. *(QA : Build.bat 0 / 0 au commit `7eed06a` ; classe `ZoneDehors` chargée et fonctionnelle en PIE.)*
- [x] Lancer le couteau (preuve gravité 6) dans la zone Dehors → il disparaît. `ListePreuves` le montre HorsZone et évacué. Le score de détection baisse de la bonne valeur ; le total ne change pas. *(QA : lancer réel, 100 % → 71,4 %, total 21.)*
- [x] Le déposer, ou le relâcher pendant un Grab, dans la zone → même effet. *(QA : tenu dans la zone = pas évacué ; lâché → évacué à l'image suivante.)*
- [x] Traverser la zone avec un outil souillé en ceinture → rien n'est évacué. Le poser ou le jeter dans la zone → évacué, et il sort de la ceinture. *(QA : posé avec G ; le lancer d'un outil n'existe pas, D028.)*
- [x] Partie de corps de test (`bEvacuableSeul` = faux) jetée dans la zone → **refusée** : elle reste visible, le message s'affiche, un log est écrit, et elle compte toujours. *(QA : affichage du message à contrôler à l'œil par le développeur.)*
- [x] Fin de mission : une preuve évacuée n'est pas vue par la ronde. L'écran de résultat affiche Évacuées, Emportées, Restantes et Traitées avec des valeurs justes (calcul dans le rapport QA).
- [x] Un objet sans preuve n'est pas touché par la zone.
- [x] Aucune régression : nettoyage, outils, Grab, Pull, lancer et mission. Le log ne contient aucun Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes. *(QA : 3 corrections mineures de doc demandées à gameplay-cpp, non bloquantes ; le Fil se remplit à la validation.)*

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- Tester les cas extrêmes :
  - lancer un objet qui rebondit sur le bord de la zone ;
  - lancer deux objets à la suite ;
  - évacuer juste avant la fin du chrono ;
  - évacuer pendant que l'écran de résultat est affiché (rien ne doit se passer).

## Réalisation gameplay-cpp (2026-12-10)
Détail et justification dans `doc/agents/gameplay-cpp.md` (entrée T008). En bref :
- **Évacuée = emplacement `HorsZone`** (règle `UEvidenceComponent::EstEvacuee`) : contribution 0 au score, pas vue par la police, gravité gardée au total. Le score avant toute évacuation est identique.
- **L'acteur est caché, pas détruit** (physique, collision, visibilité coupées) : la preuve reste dans le registre, donc dans le bilan.
- **Détection** : `AZoneDehors` (`Source/Nettoyeur/Mission/`), boîte profil *Trigger*, événement d'entrée examiné **juste après** (`SetTimerForNextTick`, une fois la fonction en cours terminée) ; un objet entré en étant tenu est surveillé par une minuterie de 0,2 s (seulement tant qu'il y en a un) et évacué s'il est relâché ou lancé dans la boîte. `InteractionComponent` n'est pas modifié.
- **« Porté par le joueur »** = attaché (ceinture, main) **ou** tenu par le Physics Handle (Grab / Pull) : règle unique `UMissionSubsystem::EstPorteParJoueur`, utilisée par la zone, la ronde et le bilan.
- **Question 1** : un outil propre jeté dehors disparaît et sort de la ceinture, sans compter comme une preuve.
- **Question 2** : le message réutilise la zone de message de la ceinture via `UInventaireComponent::AfficherMessage` (aucun Concepteur à modifier).
- **Bilan** : cases exclusives Vues / Évacuées / Emportées / Restantes (« laissées dans la maison ») ; Traitées = Neutralisées + Évacuées.
- **Commande** : `Nettoyeur.TestEvacuer <numéro|nom>` (règles de la zone sans exiger que l'objet soit dedans). `Nettoyeur.ListePreuves` affiche `Evacuee=oui/non` en fin de ligne.

## Procédure éditeur (pour `editeur-contenu`)
**Préalable :** code T008 compilé (éditeur fermé → `Build.bat` → rouvrir). Vérifier qu'aucun PIE n'est en cours.

### E1 — Type de preuve « arme » : `DA_TypePreuve_Arme`
1. **Content Browser** → `Content/Nettoyeur/Preuves/Types/` → clic droit dans le vide → **Divers (Miscellaneous)** → **Data Asset** → classe **EvidenceTypeDataAsset** → **Sélectionner** → nommer `DA_TypePreuve_Arme`.
2. Double-clic → **Détails** :
   - *Famille* = **Objet déplacé** (`ObjetDeplace`) — décision orchestrateur D028 : la famille Corps est réservée au corps et à ses parties, pour les règles de la housse en T009 ;
   - *Nom Affiche* = `Couteau` ; *Description* = `L'arme du crime.` ;
   - *Gravite Par Defaut* = **6** ; *Visibilite* = **Directe** ;
   - *Classe A Apparaitre* = vide ; *Outils Compatibles* = vide ;
   - catégorie **Evacuation** : *Evacuable Seul* = **coché** (valeur par défaut).
3. **Enregistrer** (Ctrl+S).

### E2 — Type de preuve de test refusé : `DA_TypePreuve_PartieCorps_Test`
1. Même dossier, même méthode → `DA_TypePreuve_PartieCorps_Test`.
2. *Famille* = **Corps** ; *Nom Affiche* = `Partie de corps (test)` ; *Gravite Par Defaut* = **4** (GDD §5.4) ; *Visibilite* = **Directe** ; **Evacuation → *Evacuable Seul* = décoché**.
3. Enregistrer.

### E3 — Blueprint du couteau : `BP_Preuve_Couteau`
Le plus simple est de partir de la caisse de test, qui est déjà saisissable et lançable.
1. `Content/Nettoyeur/Preuves/` → clic droit sur `BP_ObjetGrab_Test1` → **Dupliquer** → nommer `BP_Preuve_Couteau` → double-clic.
2. Panneau **Composants** → cliquer le mesh racine (*StaticMesh*) → **Détails** :
   - *Static Mesh* = `Cube` (moteur, inchangé) ; **Transformation → Échelle** = **(0,30 ; 0,06 ; 0,03)** (30 cm × 6 cm × 3 cm) ;
   - **Physique** : *Simulate Physics* ✓ ; *Mass (kg)* = **0,5** (case cochée) ;
   - **Collision** : *Collision Presets* = **PhysicsActor** ; **Generate Overlap Events = ✓** (indispensable pour la zone) ; *Use CCD* ✓ (ouvrir la flèche des options avancées de *Collision* si la case n'est pas visible).
3. Composant **InteractionProfile** → *Allowed Interactions* = **[Saisir (Grab), Lancer (Launch)]** (hérité de la caisse : vérifier).
4. **+ Ajouter (Add)** → chercher **Evidence** (`EvidenceComponent`) → l'ajouter. **Détails** → catégorie *Preuve* → *Type Preuve* = `DA_TypePreuve_Arme` (Gravite passe à 6, grisée).
5. **Compiler** (aucun message) → **Enregistrer**.

### E4 — Blueprint de la partie de corps de test : `BP_Preuve_PartieCorps_Test`
1. Clic droit sur `BP_Preuve_Couteau` → **Dupliquer** → `BP_Preuve_PartieCorps_Test` → double-clic.
2. Mesh racine : *Static Mesh* = `Sphere` (moteur, `/Engine/BasicShapes/Sphere`) ; Échelle = **(0,25 ; 0,25 ; 0,25)** ; *Mass (kg)* = **3**. Le reste inchangé (PhysicsActor, Generate Overlap Events ✓, CCD ✓).
3. Composant **Evidence** → *Type Preuve* = `DA_TypePreuve_PartieCorps_Test` (Gravite 4).
4. Compiler → Enregistrer.

### E5 — Placer la zone, le marquage et les objets dans `Lvl_FirstPerson`
1. Ouvrir `Lvl_FirstPerson`. **Panneau Placer des acteurs (Place Actors)** (ou le bouton **+** de la barre d'outils) → champ de recherche → `ZoneDehors` → glisser **Zone Dehors** dans le viewport.
2. Le placer **au bord de l'arène**, dans la direction que le joueur regarde au spawn, à **5 à 7 m** du point d'apparition (distance d'un lancer à puissance moyenne), **posé sur le sol** : le bas de la boîte au niveau du sol (avec *Box Extent* Z = 150, le centre est à sol + 150 cm). Libellé (F2) : `ZoneDehors_Test`.
3. **Détails** → composant **Boite** → *Box Extent* = **(100 ; 150 ; 150)** (valeur par défaut : 2 m de profondeur × 3 m de large × 3 m de haut). *Collision Presets* doit afficher **Trigger** et *Generate Overlap Events* ✓ (réglés par le C++ : ne pas changer).
4. Marquage au sol : **Placer des acteurs** → *Formes (Shapes)* → **Cube** → glisser dans la boîte. Échelle **(2 ; 3 ; 0,01)**, position : même X / Y que la zone, Z = sol **+ 1 cm** (évite le [Z-fighting](../agents/editeur-contenu.md#notion-z-fighting)). *Collision Presets* = **NoCollision** (le marquage ne doit ni gêner le joueur ni attraper les objets). Libellé `Marquage_Dehors`. Matériau : n'importe quel matériau coloré du projet (orange de préférence) ; à défaut, le matériau par défaut, le texte suffit.
5. Texte : **Placer des acteurs** → chercher **Text Render** → le glisser au-dessus du marquage. **Détails** → *Text* = `DEHORS` ; *Text Render Color* = **R 255, G 140, B 0** ; *World Size* = **50** ; *Horizontal Alignment* = **Center**. Le tourner (rotation Z) pour qu'il fasse face au spawn ; hauteur ≈ sol + 200 cm. Libellé `Texte_Dehors`.
6. Glisser `BP_Preuve_Couteau` et `BP_Preuve_PartieCorps_Test` **près du spawn**, sur le sol, à 1–2 m l'un de l'autre, **hors** de la zone. Libellés `Couteau_Test` et `PartieCorps_Test`.
7. **Fichier → Tout enregistrer (Save All)**.

### E6 — Écran de résultat (`WBP_Resultat`) : vérification seulement
Le bilan est un **seul** texte (`TexteDetails`) qui gagne 2 lignes : **aucun geste dans le Concepteur**.
1. Ouvrir `WBP_Resultat` → bouton **Class Defaults** → catégorie *Resultat | Textes* → **Format Details**.
2. S'il **n'y a pas** de flèche jaune « Réinitialiser » à droite du champ : rien à faire, le nouveau texte du C++ (9 lignes, avec *Preuves emportées avec toi* et *Preuves évacuées dehors*) est déjà utilisé.
3. S'il y a une flèche jaune (texte surchargé en T007) : cliquer la flèche → le texte du C++ revient → **Compiler** → **Enregistrer**.
4. Contrôle visuel en PIE (développeur) : `Nettoyeur.Mission.Echapper` → les 9 lignes tiennent à l'écran (police 26). Si ce n'est pas le cas en 1080p : dans le Concepteur, `TexteDetails` → *Police* → *Taille* = **22**.

## Réalisation editeur-contenu (2026-12-10)
Détail clic par clic dans `doc/agents/editeur-contenu.md` (entrée T008). En bref :
- **Assets** (`Content/Nettoyeur/Preuves/`) : `Types/DA_TypePreuve_Arme` (ObjetDeplace, 6, Directe, évacuable seul), `Types/DA_TypePreuve_PartieCorps_Test` (Corps, 4, Directe, **Evacuable Seul décoché**), `BP_Preuve_Couteau` (copie de la caisse : `SM_Cube` échelle 0,30 × 0,06 × 0,03, 0,5 kg, PhysicsActor, Generate Overlap Events ✓, CCD ✓, Grab + Launch, `Evidence` → Arme), `BP_Preuve_PartieCorps_Test` (sphère moteur échelle 0,25, 3 kg, mêmes réglages, `Evidence` → PartieCorps_Test).
- **Niveau `Lvl_FirstPerson`** (positions en cm ; le joueur apparaît en (0 ; 0 ; 302), sur une plate-forme dont le dessus est à z = 210, le sol de l'arène à z = 0) :
  - `ZoneDehors_Test` en **(620 ; −380 ; 150)**, Box Extent (100 ; 150 ; 150) par défaut : au pied de la plate-forme, devant-gauche du joueur, **7,3 m** du spawn, ≈ 2,5 m du bord de la plate-forme ;
  - `Marquage_Dehors` : cube moteur en (620 ; −380 ; 1), échelle (2 ; 3 ; 0,01), NoCollision, `MI_FirstPersonColorway` (orange) ;
  - `Texte_Dehors` : Text Render « DEHORS » en (620 ; −380 ; 200), lacet 148,5° (face au spawn), orange (255, 140, 0), World Size 50, centré ;
  - `Couteau_Test` en (150 ; −100 ; 215) et `PartieCorps_Test` en (150 ; 100 ; 235), sur la plate-forme, hors zone (ils reposent à z = 210 en PIE).
- **E6** : `WBP_Resultat` → *Format Details* **non surchargé** (identique au C++) : rien à faire.
- **Contrôle en PIE** (logs dans le journal) : total **21**, 100 % ; `Nettoyeur.TestEvacuer 3` (couteau) → évacué, **71,4 %**, total 21, `Emplacement=HorsZone … Evacuee=oui`, acteur caché ; `Nettoyeur.TestEvacuer 4` (partie) → refus + log ; `Nettoyeur.Mission.Echapper` → `ECHEC | 38.1 % | Vues = 3 | Restantes = 1 | Emportees = 0 | Evacuees = 1 | Traitees = 1`. Aucun Warning / Error du jeu.
- **Écarts** : le couteau garde le `SM_Cube` du gabarit (pivot dans un coin bas) hérité de la caisse, pas le `Cube` moteur ; le marquage au sol est caché par le rebord de la plate-forme depuis le spawn (le texte, lui, se voit) — voir le journal §7.

## Gestes du développeur
**G1 — Contrôle visuel de l'écran de résultat** (l'outil de capture du MCP ne voit pas l'interface UMG).
1. Ouvrir `Lvl_FirstPerson` → **Jouer**.
2. Touche **`** (console) → `Nettoyeur.Mission.Echapper` → Entrée.
3. L'écran de résultat doit montrer **9 lignes** entières, dont *Preuves emportées avec toi : 0* et *Preuves évacuées dehors : 0*.
4. Si le bas du texte est coupé (écran 1080p) : arrêter le jeu → ouvrir `WBP_Resultat` → onglet **Concepteur** → cliquer `TexteDetails` dans la **Hiérarchie** → **Détails** → *Apparence → Police → Taille* = **22** → **Compiler** → **Enregistrer**, puis refaire 1–3.

## Procédure de test (pour `qa`)
**Niveau de référence** (après E5) : 2 taches de sang (gravité 2, Directe), empreinte (gravité 7, UV seulement), couteau (gravité 6, Directe), partie de corps de test (gravité 4, Directe, refusée seule), 3 outils (serpillère et éponge souillables, gravité 3 une fois souillées ; chiffon jamais souillé).
**Total au départ = 2 + 2 + 7 + 6 + 4 = 21 ; score de détection = 100 %.** Relever d'abord les numéros avec `Nettoyeur.Score` (ils servent aux commandes). Lancer chaque scénario dans une **nouvelle** session PIE.

| # | Geste | Attendu |
|---|---|---|
| Q0 | PIE, `Nettoyeur.Mission.Etat` | Risque **100 %**, total **21** ; `Nettoyeur.ListePreuves` : toutes `Emplacement=Scene … Evacuee=non`. (Sans les objets de test : 100 %, total 11, comme T007.) |
| Q1 | Saisir le couteau (clic gauche), viser la zone, clic droit maintenu + clic gauche (lancer) | Le couteau entre dans la zone et **disparaît**. Log `Preuve evacuee dehors : Couteau_Test (Couteau), gravite 6.00`. Score **15 / 21 = 71,4 %**, total **21** (inchangé). `Nettoyeur.ListePreuves HorsZone` → couteau `Emplacement=HorsZone Contribution=0.00/6.00 Evacuee=oui`. |
| Q2 | Nouvelle session : porter le couteau **dans** la zone (en Grab), puis clic gauche (simple lâcher) à l'intérieur | Pas évacué tant qu'il est tenu ; disparaît **≤ 0,2 s** après le lâcher. Mêmes valeurs que Q1. |
| Q3 | Lancer la partie de corps dans la zone | **Refusée** : elle reste visible dans la zone, message « Il faut le mettre dans la housse » au-dessus de la ceinture, log `Evacuation refusee : PartieCorps_Test … il faut la housse`. Score inchangé (100 %, ou 71,4 % après Q1) ; `ListePreuves` : `Emplacement=Scene`, contribution 4.00/4.00. |
| Q4 | Ramasser la serpillère (F), l'essuyer sur une tache (E) une fois → souillée. Puis `Nettoyeur.TestReduire <tache essuyée> 1` et `Nettoyeur.TestIntensite <serpillère> 1` | Tache 0/2 (Neutralisee), serpillère 3/3 : total **24**, score **(2 + 7 + 6 + 4 + 3) / 24 = 91,7 %**. |
| Q5 | Suite de Q4 : traverser la zone serpillère **rangée**, puis serpillère **en main** | **Rien** : pas de log d'évacuation, score 91,7 %, `Nettoyeur.Inventaire` inchangé. |
| Q6 | Suite : serpillère en main, se placer au bord de la zone face à elle, **G** (l'outil est posé ~70 cm devant, dans la zone) | Elle disparaît (aussitôt). Score **(2 + 7 + 6 + 4) / 24 = 79,2 %**, total 24. `Nettoyeur.Inventaire` : son emplacement est **(vide)**. `ListePreuves` : serpillère `Evacuee=oui`. |
| Q7 | Chiffon (propre) en main, **G** dans la zone | Il disparaît, sort de la ceinture ; log `Outil jete dehors : … (pas une preuve active, rien n'est compte)` ; score **inchangé**. |
| Q8 | Lancer `BP_ObjetGrab_Test1` (caisse sans preuve) dans la zone ; entrer soi-même dans la zone | La caisse **reste** visible ; aucun log de la zone ; le joueur entre et sort librement. |
| Q9 | Suite de Q6 : lancer aussi le couteau dehors (score **(2 + 7 + 4) / 24 = 54,2 %**), puis `Nettoyeur.Mission.FinChrono` | Ronde : vues = tache restante (2) + partie de corps (4) ; score final **6 / 24 = 25,0 %** → **SUCCES** (≤ seuil 25 %). `Nettoyeur.Mission.Etat` : `Vues = 2 | Restantes = 1 (empreinte) | Emportees = 0 | Evacuees = 2 | Traitees = 3 (1 nettoyée + 2 évacuées) | Traces du joueur = 1`. Écran : les mêmes valeurs. |
| Q10 | Nouvelle session : éponge (F), essuyer une tache une fois, `Nettoyeur.TestReduire <tache> 1`, `Nettoyeur.TestIntensite <éponge> 1`, éponge **en ceinture**, **E sur le bouton** S'échapper | Total 24 ; vues = tache (2) + couteau (6) + partie (4) = 12 → **50,0 %**, ECHEC. `Vues = 3 | Restantes = 1 | Emportees = 1 (éponge) | Evacuees = 0 | Traitees = 1 | Traces = 1`. (Avant T008 : l'éponge comptait dans Restantes = 2.) |
| Q11 | Nouvelle session : tenir le couteau (Grab) et taper `Nettoyeur.Mission.Echapper` | Le couteau est **emporté** : vues = 2 + 2 + 4 = 8 → **8 / 21 = 38,1 %**, `Emportees = 1`, `Restantes = 1`. |
| Q12 | `Nettoyeur.TestEvacuer <numéro de la partie de corps>` ; `Nettoyeur.TestEvacuer <numéro d'un outil rangé>` | Refus (log + message) ; `… est porte par le joueur, il n'est pas evacue` puis `-> non evacue`. |

**Cas extrêmes (fiche)** : lancer le couteau pour qu'il **rebondisse sur le bord** de la zone (s'il y est entré, même un instant, il est évacué ; s'il ne l'a pas touchée, rien) ; lancer **deux objets** à la suite (les deux évacués, deux logs) ; `Nettoyeur.Mission.Duree 3` puis lancer juste avant la fin (évacué si l'entrée a lieu pendant le Nettoyage, sinon ignoré : rien pendant la ronde) ; **écran de résultat affiché** : rien ne peut entrer (jeu en pause) et `Nettoyeur.TestEvacuer` renvoie `non evacue` (phase Résultat).
**Non-régression** : nettoyage d'une tache, F / G / 1–4 / molette, Grab, Pull, lancer visé (D019), bouton S'échapper, fin du chrono, retour au menu. Aucun Warning / Error de `LogPreuves`, `LogMission`, `LogOutils` hors tests d'erreur volontaires.

## Fil pédagogique
- **Ce que le joueur voit :** une zone marquée « DEHORS ». On y lance le couteau : il disparaît et le risque baisse. On peut aussi y poser l'éponge sale avec G : elle sort de la ceinture et disparaît. En revanche, si on y jette un morceau de corps, il reste là et un message dit « Il faut le mettre dans la housse ». À la fin, le bilan sépare ce qui a été évacué, ce qu'on a emporté et ce qui est resté dans la maison.
- **L'idée en mots simples :** la zone Dehors, c'est comme la poubelle de la classe : ce qu'on y jette n'est plus sur la table. Mais le jeu se souvient qu'il y a eu quelque chose (la gravité reste dans le total), sinon jeter un objet ferait paraître les autres plus graves. Et certaines choses ne se jettent pas en vrac : il faut d'abord un sac.
- **Ce qu'on apprend :** volume déclencheur (`UBoxComponent`, profil Trigger) et événements de recouvrement (overlap) ; différer un appel (`SetTimerForNextTick`) ; une minuterie qui ne tourne que quand elle sert ; cacher un acteur au lieu de le détruire (pour garder ses données) ; une règle écrite à un seul endroit (`EstPorteParJoueur`) et réutilisée par trois systèmes ; une option dans les données (`bEvacuableSeul`) plutôt qu'un cas spécial dans le code ; `TActorIterator`, `Text Render`, dupliquer un Blueprint ou en créer un enfant. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) option `bEvacuableSeul` dans le type de preuve ; 2) emplacement HorsZone = contribution 0, total inchangé, non vue par la police ; 3) `AZoneDehors` : noter l'entrée, examiner juste après, surveiller les objets tenus ; 4) cacher l'acteur et le retirer de la ceinture ; 5) lignes Évacuées et Emportées dans le bilan ; 6) assets de test et zone dans le niveau. Détail : journaux `gameplay-cpp.md`, `editeur-contenu.md`, entrée T008.
- **Pièges rencontrés :** quand on pose un outil, il entre dans la zone *au milieu* de la fonction qui le pose : le cacher tout de suite le faisait tomber sans fin → on attend que la fonction finisse ; un objet relâché alors qu'il est déjà dans la zone ne déclenche pas de nouvelle « entrée » → il faut le surveiller tant qu'on le tient ; une preuve détruite disparaissait du bilan → on la cache. « Une image plus tard » n'est pas tout à fait vrai : la doc a dû être corrigée, il faut vérifier ce qu'on affirme.
- **Pour aller plus loin :** fais jouer un petit bruit et un nuage de poussière quand un objet est évacué ; ou ajoute un compteur « évacuées » sur le tableau des objectifs.
