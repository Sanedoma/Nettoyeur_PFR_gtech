# T009 — Corps et housse mortuaire

**Statut :** En cours (gameplay-cpp)
**Agents :** `gameplay-cpp`, puis `editeur-contenu`, puis `qa`
**Branche :** `tache/T009-corps-housse`, depuis `tache/T008-evacuer-dehors` (D011)
**Sprint :** 1 — MVP « la maison » (D023, D024)
**Étape du GDD :** §5.3 (corps / objet compromettant), §5.4, §6 (traîner le corps crée une traînée), §8 (proxy simple, pas de ragdoll) ; D024, D027, D029
**Dépend de :** T008 (validée)

## Objectif
Mettre **le corps** dans le jeu, sous la forme d'un **proxy simple** (des formes grises, sans ragdoll : GDD §8). Son état varie selon les données : poignardé, décapité, démembré, cloué… Des **parties du corps** peuvent être éparpillées.

Pour faire sortir le corps, il y a **une seule housse** : on y met le corps et les parties, on la ferme, puis on la traîne dehors. Sans housse, le corps et les parties **laissent couler du sang** quand on les déplace. Un corps **cloué** doit d'abord être décroché au **pied-de-biche**.

## Règles (D029, orchestrateur)

### Le corps
- **Acteur et preuve.** `ACorps` est un acteur physique lourd (≈ 70 kg, réglable) avec le profil **[Pull]** : on le **traîne** avec R, sans Grab.
  - Il porte un `UEvidenceComponent` de type `DA_TypePreuve_Corps`.
  - Ce type a la famille Corps, une **gravité 10**, la visibilité Directe et `bEvacuableSeul` = **faux** : il est refusé par la zone Dehors (T008).
- **État en données** : `UEtatCorpsDataAsset` (`DA_EtatCorps_*`), référencé par le corps. Champs :
  - `NomAffiche` et `Description` ;
  - `bCloue` (cloué au sol : immobile tant qu'on ne l'a pas décroché) ;
  - `GraviteSupplementaire` (optionnel : un corps démembré est plus grave) ;
  - **l'apparence du proxy** : quels morceaux du proxy sont visibles (tête, bras, jambes), pour que « décapité » ou « démembré » se voie.
  
  **Le proxy** est fait de quelques formes de base attachées : un tronc, une tête, deux bras, deux jambes. Il reste **un seul corps physique** (le tronc) ; les autres formes sont décoratives et sans collision. C'est la solution la plus simple, à justifier.
- **États fournis** : `DA_EtatCorps_Poignarde` (entier), `DA_EtatCorps_Decapite` (sans tête), `DA_EtatCorps_Demembre` (sans bras ni jambes), `DA_EtatCorps_Cloue` (entier, `bCloue`).
  - Les valeurs exactes sont libres ; la **crucifixion** du message du développeur est représentée par « cloué ».

### Les parties du corps
- **Acteur et preuve.** `APartieCorps` est un acteur physique saisissable avec les profils **[Grab, Launch]** (comme le couteau).
  - Il porte un `UEvidenceComponent` de type `DA_TypePreuve_PartieCorps`, avec la famille Corps, une **gravité 4** et `bEvacuableSeul` = faux.
  - Son apparence et sa masse se règlent par Blueprint : `BP_PartieCorps_Tete`, `_Bras`, `_Jambe`.
- **Placement.** Les parties sont placées **à la main dans le niveau** par le level design. L'état du corps ne les fait pas apparaître tout seul : c'est plus simple et plus lisible pour le niveau.
  - Le level designer met un corps décapité **et** une tête ailleurs. La cohérence entre les deux est de sa responsabilité, à documenter.
- `DA_TypePreuve_PartieCorps_Test` et `BP_Preuve_PartieCorps_Test` (T008) sont **remplacés** dans le niveau par les vraies parties. Les assets de test peuvent rester (ne pas supprimer sans la fiche), mais ils sont retirés du niveau.

### Le sang qui coule
- **Quand.** Un corps ou une partie qui **n'est pas dans la housse** et qu'on **déplace** (tenu en Pull ou en Grab, ou lancé) crée une **tache de sang** tous les `DistanceEntreTaches` cm parcourus (défaut 150, réglable). La tache est posée **au sol**, sous l'objet, par une trace vers le bas.
- **Comment.** On utilise `UEvidenceSubsystem::CreerPreuve` (T005) avec le type `DA_TypePreuve_Sang`, l'origine Joueur et `bCreeParJoueur` = vrai. La tache se **nettoie** comme les autres.
- **Limite.** Un plafond de taches par objet est réglable (`MaxTachesCreees`, défaut 20), pour éviter de saturer la scène.
- **Code.** Le comportement est le même pour le corps et pour les parties. Il doit être écrit **une seule fois** : un composant `UComposantSaignement` attaché aux deux, par exemple.

### La housse (une seule)
- **Acteur.** `AHousse` est un acteur physique posé **au spawn** (D024 : tout est au spawn), avec le profil **[Pull]** (traînée avec R) et l'interaction **[Utiliser]** (E : « Ouvrir la housse » / « Fermer la housse »).
- **Ouverte.** Une boîte de dépôt (overlap) accepte :
  - un **corps** relâché dedans (fin du Pull) **s'il n'est pas cloué** ;
  - une **partie** relâchée ou lancée dedans.
  
  L'objet est alors **rangé** :
  - il est caché, sans physique ni collision, et attaché à la housse, comme l'outil évacué en T008 ;
  - sa preuve passe à l'emplacement **Contenant** ;
  - il ne saigne plus.
  
  On réutilise le mécanisme « examiner juste après / surveiller les objets tenus » de `AZoneDehors` **sans le dupliquer**. Si une partie commune s'impose (deux cas concrets, GDD §10.2), on l'extrait ; sinon, on justifie.
- **Fermée.** Elle n'accepte plus rien. Une fois fermée et contenant au moins un objet, elle se traîne (Pull) **plus lentement** : `FacteurVitessePleine`, réglable.
- **Contenu dans la maison.** Une housse fermée qui contient le corps **reste une preuve** : la police voit une housse mortuaire.
  - La ronde simulée voit donc les preuves en emplacement **Contenant** comme les autres. Il n'y a **pas** de cachette : cacher dans la maison n'est pas une stratégie du MVP.
  - Seule l'évacuation les retire du score.
- **Évacuation.** Une housse **fermée** qui entre dans la zone Dehors **évacue tout son contenu** (chaque preuve passe en HorsZone), puis disparaît.
  - Une housse **ouverte** est refusée : message « Ferme la housse d'abord ».
  - La housse **vide** n'est pas une preuve.
- **Une seule housse.** Une fois la housse sortie, les restes du corps qui sont encore dans la maison **ne peuvent plus sortir** : `bEvacuableSeul` = faux, ce qui découle déjà de T008. C'est la règle du développeur, D024 : « il n'y en a qu'une ».
- **Rouvrir.** On peut rouvrir la housse tant qu'elle est dans la maison. Les objets **restent dedans** : MVP, pas de sortie de la housse.

### Corps cloué et pied-de-biche
- **Corps cloué.** Il est immobile : physique coupée, Pull refusé avec le message « Il est cloué au sol ». Il ne peut pas entrer dans la housse.
- **Le pied-de-biche.** C'est un nouvel **outil** de la ceinture : `DA_Outil_PiedDeBiche`, environ **3 kg** (il ralentit), non souillable. Il est posé au spawn.
- **Décrocher.** Pied-de-biche en main, on vise le corps cloué et on appuie sur **E** : le prompt affiche « E : Décrocher (pied-de-biche) ».
  - Il faut **plusieurs appuis** (`ProgressionParAppui`, défaut 0,34, donc 3 appuis), avec une barre de progression comme pour le nettoyage.
  - À 100 % : `bCloue` = faux et le corps devient traînable.
  - Sans pied-de-biche, le prompt affiche « Il faut un pied-de-biche » et rien ne se passe.
- **Routage de E.** Choisis le plus simple qui ne casse ni Essuyer ni Utiliser (D026) et justifie : nouvelle interaction **`Decrocher`** dans le profil, ou `Utiliser` conditionné par l'outil en main.

### Bilan et police
- **Ronde simulée et bilan.** Aucune règle nouvelle : un corps ou une partie dans la maison (au sol ou dans la housse) est **vu** ; s'il est évacué dans la housse, il est **évacué**.
- **Fin de mission.** Si la mission se termine pendant qu'on traîne le corps, il est relâché, comme les autres objets en T007.

## Travail attendu

### `gameplay-cpp`
1. **Données.** `UEtatCorpsDataAsset`, puis les nouveaux champs du type de preuve s'il en faut.
2. **Acteurs.** `ACorps` (proxy, état, cloué, décrocher), `APartieCorps`, `UComposantSaignement`, `AHousse` (ouvrir, fermer, ranger, traîner, évacuer le contenu). Il faut aussi une extension de `AZoneDehors` pour la housse.
3. **Pied-de-biche.** Interaction Décrocher avec son prompt et sa barre de progression.
4. **Messages.** « Il est cloué au sol », « Ferme la housse d'abord », « Il faut un pied-de-biche », par le canal de message existant (D028).
5. **Commandes console** (hors Shipping) utiles à la QA. Par exemple :
   - `Nettoyeur.Corps` : état, cloué, dans la housse, taches créées ;
   - `Nettoyeur.Housse` : ouverte ou fermée, contenu ;
   - `Nettoyeur.TestDecrocher`.
6. **Documentation** :
   - journal, avec « Pièges / gestes clés » ;
   - notions (attacher un acteur à un autre, composant réutilisable, etc., si elles sont nouvelles) ;
   - **procédure éditeur pas à pas** pour `editeur-contenu`. Si un geste n'est pas scriptable, l'écrire clic par clic pour le **développeur**, avec les ancres, tailles, couleurs et positions ;
   - **procédure de test QA** avec les valeurs attendues (total, score, taches créées, bilan) ;
   - statut de la fiche : « Code écrit, à compiler ».

### `editeur-contenu`
- **Assets.** Créer :
  - les DA : types Corps et PartieCorps, 4 états, pied-de-biche ;
  - les BP : `BP_Corps` avec un proxy en formes de base, `BP_PartieCorps_Tete`, `_Bras`, `_Jambe`, `BP_Housse`, `BP_Outil_PiedDeBiche`.
- **Dans `Lvl_FirstPerson`**, niveau de mission jusqu'à T011 :
  - **un corps décapité** au sol à quelques mètres du spawn, **sa tête** et **un bras** éparpillés plus loin ;
  - **un deuxième corps cloué**, pour tester le pied-de-biche ;
  - la housse et le pied-de-biche au spawn ;
  - retirer du niveau la partie de corps de test (T008).
- **Signaler les valeurs du total** de référence qui changent.

## Fichiers et assets autorisés
- **Code :**
  - nouveau : `Source/Nettoyeur/Corps/*` ;
  - `Source/Nettoyeur/Evidence/*` et `Source/Nettoyeur/Mission/*` (zone Dehors pour la housse, bilan si besoin) ;
  - `InteractionTypes.h`, `InteractionComponent.*` (seulement si le Pull exige une accroche pour le refus « cloué », à justifier) ;
  - `WidgetInteraction.*` (ligne Décrocher) ;
  - `Outils/*` ;
  - `PersonnageNettoyeur.*` si besoin.
- **Contenu :** `Content/Nettoyeur/Corps/*` (nouveau), `Content/Nettoyeur/Preuves/Types/*`, `Content/Nettoyeur/Outils/*`, `WBP_Interaction` (ligne Décrocher), `Lvl_FirstPerson`.

## Hors périmètre
- Ragdoll et squelette : un proxy seulement (GDD §8).
- Animations et assets Blender du corps : ils viendront sur la piste art.
- Enterrer le corps, le van, la police réelle (T010), la maison (T011).
- La traînée de sang continue sous forme de decal (Version B). Ici, ce sont des taches discrètes.

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] Les 4 états du corps se distinguent à l'œil : entier, sans tête, sans membres, cloué.
- [ ] **Traîner le corps hors housse** (R) laisse des taches de sang régulières au sol. Ce sont des preuves créées par le joueur ; elles sont nettoyables ; elles sont comptées dans le total et le score, avec un calcul dans le rapport.
- [ ] Une partie lancée ou portée laisse aussi des taches. Le plafond est respecté.
- [ ] **Corps cloué** :
  - R affiche « Il est cloué au sol » et le corps ne bouge pas ;
  - le pied-de-biche, en 3 appuis sur E avec la barre visible, le décroche, puis il se traîne ;
  - sans pied-de-biche, le message s'affiche.
- [ ] **Housse** :
  - E l'ouvre et la ferme, avec le bon prompt ;
  - un corps ou une partie relâché dedans quand elle est ouverte y est rangé : il disparaît, son emplacement passe à Contenant et il ne saigne plus ;
  - fermée, elle n'accepte plus rien et se traîne plus lentement si elle est pleine.
- [ ] **Housse fermée jetée dans la zone Dehors** : tout le contenu est évacué, la housse disparaît et le score baisse de la bonne valeur. Une housse **ouverte** est refusée avec un message.
- [ ] Après la sortie de la housse, une partie restée dans la maison est **refusée** par la zone Dehors.
- [ ] **Fin de mission** : corps ou parties dans la maison, au sol ou dans la housse, sont vus ; ceux de la housse sortie sont évacués. Le bilan est juste.
- [ ] Aucune régression : nettoyage, outils (poids avec le pied-de-biche), Grab, Pull, lancer, mission et zone Dehors. Le log ne contient aucun Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de fonction Python branchée sur des delegates de jeu.
- Pas de `set_editor_property` sur des composants ou des acteurs en PIE.
- Le fichier enregistré fait foi.
- **Cas extrêmes à tester** :
  - traîner le corps dans la housse **fermée** ;
  - lancer une partie dans la housse puis la refermer très vite ;
  - housse pleine laissée dans la maison à la fin du chrono ;
  - s'échapper en traînant la housse : elle est emportée (D028), et son contenu aussi ;
  - décrocher puis retraîner tout de suite ;
  - plafond de taches.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
