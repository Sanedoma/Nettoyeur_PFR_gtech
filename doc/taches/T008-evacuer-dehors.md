# T008 — Évacuer dehors

**Statut :** En cours (gameplay-cpp)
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
- [ ] Compilation sans erreur ni avertissement.
- [ ] Lancer le couteau (preuve gravité 6) dans la zone Dehors → il disparaît. `ListePreuves` le montre HorsZone et évacué. Le score de détection baisse de la bonne valeur ; le total ne change pas.
- [ ] Le déposer, ou le relâcher pendant un Grab, dans la zone → même effet.
- [ ] Traverser la zone avec un outil souillé en ceinture → rien n'est évacué. Le poser ou le jeter dans la zone → évacué, et il sort de la ceinture.
- [ ] Partie de corps de test (`bEvacuableSeul` = faux) jetée dans la zone → **refusée** : elle reste visible, le message s'affiche, un log est écrit, et elle compte toujours.
- [ ] Fin de mission : une preuve évacuée n'est pas vue par la ronde. L'écran de résultat affiche Évacuées, Emportées, Restantes et Traitées avec des valeurs justes (calcul dans le rapport QA).
- [ ] Un objet sans preuve n'est pas touché par la zone.
- [ ] Aucune régression : nettoyage, outils, Grab, Pull, lancer et mission. Le log ne contient aucun Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- Tester les cas extrêmes :
  - lancer un objet qui rebondit sur le bord de la zone ;
  - lancer deux objets à la suite ;
  - évacuer juste avant la fin du chrono ;
  - évacuer pendant que l'écran de résultat est affiché (rien ne doit se passer).

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
