# T009 — Corps et housse mortuaire

**Statut :** ✅ Validé par le développeur (2026-12-10), après QA (validé QA, R1 corrigé et revérifié). Merge dans l'ordre D011.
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
   - statut de la fiche : « Code écrit, à compiler ». ✅ (voir « Réalisation gameplay-cpp »)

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
- [x] Compilation sans erreur ni avertissement. *(QA : Build.bat 19:54, `Result: Succeeded`, aucun warning dans le journal UBT ; Source inchangé depuis `7112d68`)*
- [x] Les 4 états du corps se distinguent à l'œil : entier, sans tête, sans membres, cloué. *(editeur-contenu : visibilité des formes vérifiée par script ; contrôle à l'œil = G1)* *(QA : en PIE, corps cloué : 8 formes visibles dont 2 clous ; clous cachés après décrochage. Contrôle à l'œil laissé au développeur, G1)*
- [x] **Traîner le corps hors housse** (R) laisse des taches de sang régulières au sol. Ce sont des preuves créées par le joueur ; elles sont nettoyables ; elles sont comptées dans le total et le score, avec un calcul dans le rapport. *(QA : 374 cm traînés → 2 taches à 159 cm d'écart, au sol, `Origine=Joueur`, total 45 → 49, 100 %)*
- [x] Une partie lancée ou portée laisse aussi des taches. Le plafond est respecté. *(QA : portée et lancée → taches ; plafond relu dans le code, non rejoué en jeu → développeur)*
- [x] **Corps cloué** :
  - R affiche « Il est cloué au sol » et le corps ne bouge pas ;
  - le pied-de-biche, en 3 appuis sur E avec la barre visible, le décroche, puis il se traîne ;
  - sans pied-de-biche, le message s'affiche.
- [x] **Housse** :
  - E l'ouvre et la ferme, avec le bon prompt ;
  - un corps ou une partie relâché dedans quand elle est ouverte y est rangé : il disparaît, son emplacement passe à Contenant et il ne saigne plus ;
  - fermée, elle n'accepte plus rien et se traîne plus lentement si elle est pleine.
- [x] **Housse fermée jetée dans la zone Dehors** : tout le contenu est évacué, la housse disparaît et le score baisse de la bonne valeur. Une housse **ouverte** est refusée avec un message. *(QA : vrai Pull par la rampe → évacuée, 76,3 % = 45/59 ; R1 corrigée en `58770b9` : refermée sur place dans la zone, elle est évacuée (Q5c a–d vérifiés))*
- [x] Après la sortie de la housse, une partie restée dans la maison est **refusée** par la zone Dehors.
- [x] **Fin de mission** : corps ou parties dans la maison, au sol ou dans la housse, sont vus ; ceux de la housse sortie sont évacués. Le bilan est juste.
- [x] Aucune régression : nettoyage, outils (poids avec le pied-de-biche), Grab, Pull, lancer, mission et zone Dehors. Le log ne contient aucun Warning ni Error du jeu.
- [x] Journaux, notions et **Fil pédagogique** conformes. *(QA : conformes ; 1 correction mineure de doc pour `gameplay-cpp` ; Fil pédagogique à remplir à la validation)*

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

## Réalisation gameplay-cpp (2026-12-10)
Détail : `doc/agents/gameplay-cpp.md`, entrée T009. Résumé des choix :
- **Proxy** : `ACorps` = une boîte physique invisible (`CorpsPhysique`, 162 × 60 × 22 cm, 70 kg, racine) + 8 formes de base **NoCollision** créées par le C++ avec leurs tailles et positions (tronc, tête, 2 bras, 2 jambes, 2 clous). L'état (`DA_EtatCorps_*`) cache tête / bras / jambes ; les clous sont visibles tant que le corps est cloué. Visible **dans l'éditeur** dès qu'on choisit l'état (`OnConstruction`).
- **Saignement** : `UComposantSaignement`, ajouté au corps et aux parties : une tache (`CreerPreuve`, `DA_TypePreuve_Sang`, origine Joueur) tous les 150 cm parcourus, plafond 20 par objet, arrêt dans la housse.
- **Dépôt partagé** : la mécanique de la zone Dehors (T008) est **extraite** dans `UComposantDepot` (Mission/), utilisée par `AZoneDehors` et `AHousse`. Comportement de la zone inchangé ; elle n'accepte plus que les preuves **transportables** (profil Grab ou Pull), pour qu'une tache créée dans la zone ne soit pas « évacuée » (remarque 3 QA T008).
- **Housse** : `AHousse` (Pull + Utiliser), fermée au départ ; ouverte, range corps non cloué et parties (caché, attaché, `Contenant`, ne saigne plus) ; fermée et pleine : vitesse × 0,6 ; fermée et pleine dans la zone Dehors : contenu `HorsZone`, housse cachée ; ouverte : « Ferme la housse d'abord » ; vide (D030) : refusée, « La housse est vide » (elle est unique, la perdre bloquerait la partie).
- **Routage de E** : nouvelle interaction **`Decrocher`** (fin de l'enum) ; `EntreeUtiliser` essaie Décrocher puis Utiliser (bouton, housse).
- **Refus du Pull cloué** : délégué `UInteractionComponent::OnPullRefuse` (seule ligne ajoutée à `Pull`) → le personnage affiche « Il est cloué au sol ».
- **Emporté** : `EstPorteParJoueur` compte aussi un objet attaché à l'objet tenu (contenu de la housse traînée).
- **Compilation : à faire éditeur fermé** (nouvelles classes, `UPROPERTY`, valeur d'enum, `UPROPERTY` déplacée).

## Procédure éditeur (pour `editeur-contenu`)
> Pré-requis : code compilé (Build.bat, éditeur fermé). Toutes les classes ci-dessous apparaissent alors dans **Toutes les classes (All Classes)**. Les formes du corps et de la housse sont **déjà créées par le C++** avec leurs tailles : il n'y a ni forme à ajouter ni taille à régler. Les couleurs sont facultatives (voir C3).

### C1 — Types de preuve (`Content/Nettoyeur/Preuves/Types/`)
Clic droit → **Divers (Miscellaneous)** → **Data Asset** → classe `EvidenceTypeDataAsset` → **Sélectionner**.

| Champ (*Type de preuve*) | `DA_TypePreuve_Corps` | `DA_TypePreuve_PartieCorps` |
|---|---|---|
| Famille | Corps | Corps |
| Nom Affiche | Corps | Partie de corps |
| Description | Un corps sans vie. | Un morceau de corps. |
| Gravite Par Defaut | **10** | **4** |
| Visibilite | Directe | Directe |
| Creation en jeu → Classe A Apparaitre | (vide) | (vide) |
| Outils → Outils Compatibles | (vide) | (vide) |
| Evacuation → Evacuable Seul | **décoché** | **décoché** |

### C2 — États du corps (`Content/Nettoyeur/Corps/`, dossier nouveau)
Clic droit → **Divers** → **Data Asset** → classe `EtatCorpsDataAsset`.

| Champ (*Etat du corps*) | `DA_EtatCorps_Poignarde` | `DA_EtatCorps_Decapite` | `DA_EtatCorps_Demembre` | `DA_EtatCorps_Cloue` |
|---|---|---|---|---|
| Nom Affiche | Poignardé | Décapité | Démembré | Cloué |
| Description | Plusieurs coups de couteau. | La tête a été tranchée. | Bras et jambes tranchés. | Cloué au sol par les mains. |
| Cloue | ☐ | ☐ | ☐ | **☑** |
| Gravite Supplementaire | 0 | 0 | **2** | 0 |
| Apparence → Tete Visible | ☑ | **☐** | ☑ | ☑ |
| Apparence → Bras Visibles | ☑ | ☑ | **☐** | ☑ |
| Apparence → Jambes Visibles | ☑ | ☑ | **☐** | ☑ |

### C3 — `BP_Corps` (`Content/Nettoyeur/Corps/`)
1. Clic droit → **Classe Blueprint** → **Toutes les classes** → `Corps` → **Sélectionner** → `BP_Corps`. Ouvrir.
2. Panneau **Composants** : constater `CorpsPhysique` (racine, boîte rouge dans le viewport), `Tronc`, `Tete`, `BrasGauche`, `BrasDroit`, `JambeGauche`, `JambeDroite`, `ClouGauche`, `ClouDroit`, `ProfilInteractions`, `ComposantPreuve`, `Saignement` (tous hérités). Ne rien déplacer.
3. **ComposantPreuve** → **Détails** → *Preuve* → *Type Preuve* = `DA_TypePreuve_Corps`.
4. **Saignement** → *Saignement* → *Type Preuve Sang* = `DA_TypePreuve_Sang` (laisser 150 cm, 20, 0,1 s, 1 cm, 300 cm).
5. **Class Defaults** → *Corps* → *Masse Kg* = 70 ; *Corps | Decrocher* → *Outil Decrocher* = `DA_Outil_PiedDeBiche` (créé en C5 : faire C5 d'abord ou revenir ici) ; *Progression Par Appui* = 0,34. *Etat Corps* : laisser vide dans le Blueprint (réglé sur chaque corps du niveau).
6. ProfilInteractions : *Allowed Interactions* = [Tirer, Décrocher] (vérifier, ne pas modifier).
7. Couleurs (facultatif, pour lire le proxy) : sélectionner `Tete`, `BrasGauche`, `BrasDroit` → **Détails** → *Matériaux* → élément 0 = une instance de `BasicShapeMaterial` couleur peau (ex. `MI_Corps_Peau`, *Color* = 0,8 ; 0,6 ; 0,5) ; `Tronc`, `JambeGauche`, `JambeDroite` → vêtements (ex. `MI_Corps_Vetements`, 0,15 ; 0,2 ; 0,35) ; `ClouGauche`, `ClouDroit` → gris métal (0,3 ; 0,3 ; 0,3). Sans cela, tout reste gris (formes du moteur), conforme au GDD §8.
8. **Compiler**, **Enregistrer**.

### C4 — Parties du corps (`Content/Nettoyeur/Corps/`)
1. Clic droit → **Classe Blueprint** → **Toutes les classes** → `PartieCorps` → `BP_PartieCorps_Tete`. Ouvrir.
2. **ComposantPreuve** → *Type Preuve* = `DA_TypePreuve_PartieCorps` ; **Saignement** → *Type Preuve Sang* = `DA_TypePreuve_Sang`.
3. **MeshPartie** (racine) → *Static Mesh* et *Échelle* selon le tableau ; matériau couleur peau facultatif (C3.7).
4. **Class Defaults** → *Partie du corps* → *Masse Kg* selon le tableau. *Allowed Interactions* = [Saisir, Lancer] (vérifier).
5. Compiler, Enregistrer. Puis **clic droit → Dupliquer** pour `_Bras` et `_Jambe` et changer mesh, échelle, masse :

| | `BP_PartieCorps_Tete` | `BP_PartieCorps_Bras` | `BP_PartieCorps_Jambe` |
|---|---|---|---|
| Static Mesh | `/Engine/BasicShapes/Sphere` (défaut) | `/Engine/BasicShapes/Cylinder` | `/Engine/BasicShapes/Cylinder` |
| Échelle de MeshPartie | 0,22 ; 0,22 ; 0,22 | 0,10 ; 0,10 ; 0,60 | 0,14 ; 0,14 ; 0,85 |
| Masse Kg | 5 | 4 | 10 |

(Un cylindre posé debout tombe et se couche au début de la partie ; on peut aussi le poser couché dans le niveau avec *Rotation* Y = 90.)

### C5 — Pied-de-biche (`Content/Nettoyeur/Outils/`)
1. Clic droit → **Divers** → **Data Asset** → `ToolDataAsset` → `DA_Outil_PiedDeBiche` : *Nom Affiche* = **Pied-de-biche** ; *Poids* = **3** ; *Progression Par Essuyage* = 0,25 (sans effet : il n'est compatible avec aucune preuve) ; *Devient Souille* = **décoché**.
2. Ne l'ajouter à **aucune** liste *Outils Compatibles*.
3. Dupliquer `BP_Outil_Chiffon` → `BP_Outil_PiedDeBiche` ; **MeshOutil** : *Static Mesh* = `/Engine/BasicShapes/Cylinder`, *Échelle* = (0,03 ; 0,03 ; 0,6) (barre de 60 cm, Ø 3 cm), matériau gris foncé facultatif ; **Class Defaults** → *Donnees Outil* = `DA_Outil_PiedDeBiche` ; *Decalage En Main* = (60 ; 30 ; −35), *Rotation En Main* = (−60 ; 0 ; 0) (comme la serpillière, tenu penché).
4. Revenir à `BP_Corps` (C3.5) pour *Outil Decrocher*. Compiler, Enregistrer.

### C6 — Housse (`Content/Nettoyeur/Corps/`)
1. Clic droit → **Classe Blueprint** → **Toutes les classes** → `Housse` → `BP_Housse`. Ouvrir.
2. Constater les composants : `CorpsPhysique` (racine, boîte bleue), `MeshHousse`, `MeshFermeture`, `ZoneDepot` (boîte verte au-dessus), `Depot`, `ProfilInteractions` [Tirer, Utiliser].
3. **Class Defaults** → *Housse* : *Ouverte Au Depart* = décoché ; *Masse Kg* = 5 ; *Facteur Vitesse Pleine* = 0,6 ; textes par défaut.
4. Couleurs facultatives : `MeshHousse` noir (0,02 ; 0,02 ; 0,02), `MeshFermeture` gris clair (0,6 ; 0,6 ; 0,6).
5. Compiler, Enregistrer.

### C7 — `WBP_Interaction` : ligne Décrocher
1. Ouvrir `WBP_Interaction` → **Class Defaults** → *Interaction | Prompt* → *Textes Interactions* → **+** → clé **Décrocher**, valeur `E : Décrocher`.
2. Compiler, Enregistrer. (Sans cette ligne, le C++ affiche quand même « E : Décrocher » à la fin du prompt : c'est un secours, la ligne garde l'ordre voulu.)

### C8 — `Lvl_FirstPerson`
1. **Retirer** l'acteur `PartieCorps_Test` (sélection dans l'**Organiseur** → Suppr). Les assets `DA_TypePreuve_PartieCorps_Test` et `BP_Preuve_PartieCorps_Test` restent dans le Content Browser.
2. Glisser `BP_Corps` sur le sol de l'arène, **3 à 4 m** devant le point d'apparition, loin de la zone Dehors et de la rampe ; *Rotation* = 0 ; Z tel que le bas de la boîte rouge touche le sol (centre à sol + 11 cm). Détails → *Corps* → *Etat Corps* = `DA_EtatCorps_Decapite` (la tête disparaît dans le viewport). Libellé `Corps_Decapite`.
3. Glisser `BP_PartieCorps_Tete` à **2 à 3 m** du corps décapité (libellé `Tete_Corps`) et `BP_PartieCorps_Bras` encore ailleurs (libellé `Bras_Corps`), sur le sol, au moins 1 m de tout décor.
4. Glisser un deuxième `BP_Corps`, à l'écart (≥ 3 m des autres), *Etat Corps* = `DA_EtatCorps_Cloue` (clous visibles). Libellé `Corps_Cloue`.
5. Au point d'apparition, sur la plate-forme ou à côté : `BP_Housse` (libellé `Housse`, posée à plat, rien dans sa boîte verte) et `BP_Outil_PiedDeBiche` (libellé `PiedDeBiche`).
6. Vérifier qu'aucun corps, partie ou housse n'est dans la zone Dehors.
7. **Enregistrer tout**. Noter les coordonnées choisies dans le journal.
8. Contrôle PIE : `Nettoyeur.Score` → total **45**, score 100 % ; `Nettoyeur.Corps` → 4 lignes ; `Nettoyeur.Housse` → fermée, vide ; aucun Warning `LogCorps`.

**Valeurs du total de référence (à signaler) :** avant T009 : 2 taches (2 + 2) + empreinte 7 + couteau 6 + partie de test 4 = **21**. Après : 2 + 2 + 7 + 6 + corps décapité 10 + corps cloué 10 + tête 4 + bras 4 = **45**. Chaque tache de sang créée ajoute 2.

## Limites connues (MVP, D030)
- Sur un corps cloué, le prompt affiche toujours la ligne « R : Tirer » (le profil du corps contient Pull). Appuyer sur R donne le message « Il est cloué au sol ». Accepté pour le MVP par l'orchestrateur : rien à corriger.

- Housse **ouverte et pleine** déjà refusée dans la zone, reprise, fermée **en la tenant**, puis relâchée sur place : rien ne se passe (le mécanisme de dépôt ne réagit qu'à l'entrée et au relâchement d'un objet entré tenu). Contournement : la rouvrir et la refermer sans la tenir, ou la ressortir de la zone. Signalé par la QA (revérification R1), accepté pour le MVP (orchestrateur).

## Réalisation editeur-contenu (2026-12-10)
Détail : `doc/agents/editeur-contenu.md`, entrée T009. C1 à C8 faits par le MCP Unreal, tout enregistré, **aucun commit** (consigne).
- **Assets** : `DA_TypePreuve_Corps` (Corps, 10, non évacuable seul), `DA_TypePreuve_PartieCorps` (Corps, 4, non évacuable seul) ; `DA_EtatCorps_Poignarde / _Decapite / _Demembre / _Cloue` (valeurs C2) ; `DA_Outil_PiedDeBiche` (3 kg, non souillable) ; `BP_Corps`, `BP_PartieCorps_Tete / _Bras / _Jambe`, `BP_Housse`, `BP_Outil_PiedDeBiche` (valeurs C3–C6) ; couleurs facultatives faites : `MI_Corps_Peau`, `MI_Corps_Vetements`, `MI_Corps_Metal`, `MI_Housse_Noir`, `MI_Housse_Fermeture` (instances de `BasicShapeMaterial`, dans `Content/Nettoyeur/Corps/`).
- **C7** : rien à faire, la ligne *Decrocher → E : Décrocher* de `WBP_Interaction` est **héritée du C++** (le Blueprint n'enregistre que la ligne Grab qu'il a changée).
- **Écarts sans conséquence** : *Rotation En Main* du pied-de-biche = Pitch −60 (comme la serpillière ; la fiche écrivait « (−60 ; 0 ; 0) ») ; le pied-de-biche utilise `MI_Corps_Metal` ; le corps décapité est à l'avant-droite (devant : tableau puis rampe).
- **Niveau** (`Lvl_FirstPerson`, positions en cm, sols : plate-forme z 200 / disque z 210, arène z 0) :

| Libellé | Asset (état) | Emplacement | Rotation |
|---|---|---|---|
| `Corps_Decapite` | `BP_Corps` (`DA_EtatCorps_Decapite`) | (380 ; 300 ; 211) | 0 |
| `Tete_Corps` | `BP_PartieCorps_Tete` | (650 ; 420 ; 11,5) — sol de l'arène | 0 |
| `Bras_Corps` | `BP_PartieCorps_Bras` | (−100 ; 420 ; 205,5) | Pitch 90 (couché) |
| `Corps_Cloue` | `BP_Corps` (`DA_EtatCorps_Cloue`) | (−420 ; 0 ; 211,5) — derrière le spawn | Yaw 90 |
| `Housse` | `BP_Housse` | (−60 ; 130 ; 218,5) — au spawn | 0 |
| `PiedDeBiche` | `BP_Outil_PiedDeBiche` | (250 ; 100 ; 212) — à côté des outils | Pitch 90 (couché) |

  `PartieCorps_Test` retiré du niveau (assets conservés). Rien dans la zone Dehors (x 520 → 720, y −530 → −230) ni dans la boîte verte de la housse.
- **Chemin de la housse vers la zone Dehors** : traîner vers +X en restant vers y ≈ 130 (à droite du tableau), descendre **`SM_Ramp11`** (x 500 → 900, 4 m de large, pente 27°), tourner à gauche vers (620 ; −380). Autre voie : la pousser du bord gauche de la plate-forme (chute de 2 m près de la zone). Vérifié par relevé des hauteurs, **à confirmer à la souris par la QA** (Q4–Q6).
- **Contrôle PIE** : total **45** (8 preuves), 100 % ; `Nettoyeur.Corps` 4 lignes, cloué 0 % ; `Nettoyeur.Housse` fermée, vide ; aucune tache créée à la mise en place ; `TestDecrocher` → décroché ; `Housse ouvrir` + `TestRanger` ×3 + `Housse fermer` → 3 objets, Contenant, ne saignent plus, facteur 0,60 ; `TestEvacuer Housse` → 3 évacuées, **60,0 %** ; `Mission.Echapper` → ÉCHEC, **44,4 %**, Vues 4, Évacuées 3, Restantes 1. Aucun Warning / Error de `LogCorps`, `LogPreuves`, `LogMission`, `LogOutils`.
- **Total de référence** : 21 → **45** (comme prévu).

## Gestes du développeur
Aucun geste non scriptable : pas de Concepteur de widget, pas de graphe Blueprint.
- **G1 — Contrôle visuel (non bloquant)** : la capture du viewport a échoué (éditeur en arrière-plan). L'état des formes a été lu par script (décapité : tête cachée ; démembré : bras et jambes cachés ; cloué : clous visibles ; poignardé : entier). À regarder dans l'éditeur :
  1. Organiseur → double-clic sur `Corps_Decapite` (le viewport s'y place) : corps à plat, tronc et jambes **bleu foncé**, bras **couleur peau**, **pas de tête**.
  2. Double-clic sur `Corps_Cloue` : corps entier, deux petits **clous gris** sur les mains.
  3. Pour voir Poignardé et Démembré : sélectionner `Corps_Decapite` → Détails → *Etat Corps* = `DA_EtatCorps_Demembre` (bras et jambes disparaissent), puis `DA_EtatCorps_Poignarde` (entier), puis **remettre `DA_EtatCorps_Decapite`** (ou Ctrl+Z jusqu'au retour) **avant d'enregistrer**.
  4. Double-clic sur `Housse` : boîte noire plate à droite du point d'apparition, bande gris clair dessus ; `PiedDeBiche` : barre grise couchée à côté des trois outils.

## Procédure de test (pour `qa`)
Niveau `Lvl_FirstPerson` après C8. Noms des acteurs selon C8. Valeurs pour les états proposés (C2).

- **Q0 — Départ** : `Nettoyeur.Score` → 100 %, total **45** (8 preuves). `Nettoyeur.Corps` : `Corps_Decapite` Etat = DA_EtatCorps_Decapite, Cloue non, Gravite 10 ; `Corps_Cloue` Cloue oui (0 %) ; tête et bras Gravite 4 ; Taches 0 / 20. `Nettoyeur.Housse` : fermée, vide, facteur 1. Visuel : décapité sans tête, cloué avec deux clous. Log : aucun Warning.
- **Q1 — Traîner hors housse** : viser `Corps_Decapite`, R maintenu, reculer ≈ 4 m. Attendu : 2 taches (log `Saignement : Corps_Decapite laisse une tache de sang (1 / 20)`, puis 2) ; `Nettoyeur.ListePreuves joueur` → 2 taches `Origine=Joueur` ; total 49 ; score 100 %. Nettoyer une des taches (éponge) → elle passe Neutralisée, score = 100 × 47 / 49 = **95,9 %**.
- **Q2 — Partie portée / lancée** : Grab sur `Tete_Corps`, marcher 3 m → 2 taches ; lancer → éventuellement une de plus à l'atterrissage. Plafond : dans `BP_PartieCorps_Tete` (instance), *Max Taches Creees* = 2 → après 2 taches, log `plafond atteint`, plus aucune tache. (Remettre 20.)
- **Q3 — Corps cloué** : R sur `Corps_Cloue` → message « Il est cloué au sol » au-dessus de la ceinture, le corps ne bouge pas. Prompt sans outil : « Il faut un pied-de-biche » ; E → même message, `Nettoyeur.Corps` → 0 %. Ramasser `PiedDeBiche` (F), le prendre en main (1) : prompt « E : Décrocher (Pied-de-biche) », barre visible à 0 ; E ×3 → 34 %, 68 %, puis log `Corps Corps_Cloue decroche`, clous cachés, barre et ligne disparaissent. R → il se traîne (et saigne). `Nettoyeur.Inventaire` avec le seul pied-de-biche : 3 kg → 600 × (1 − 0,3 × 0,6) = **492 cm/s**.
- **Q4 — Housse** : viser la housse → « E : Ouvrir la housse » ; E → « E : Fermer la housse » (sans bouger la visée), bande grise cachée. Lancer `Bras_Corps` dedans → disparaît, `Nettoyeur.Corps` : Dans la housse = oui, Emplacement = Contenant, « ne saigne plus » ; score inchangé. Traîner `Corps_Decapite` dans la boîte verte et relâcher R → rangé. E → fermée. Lancer `Tete_Corps` sur la housse fermée → reste posée (log `Housse … fermee`). Traîner la housse (R) : `Nettoyeur.Inventaire` → vitesse **360 cm/s** sans outil (600 × 0,6) ; relâcher → 600.
- **Q5 — Housse ouverte dans la zone** : ouvrir la housse, la traîner dans la zone Dehors, relâcher → message « Ferme la housse d'abord », rien ne disparaît.
- **Q5b — Housse vide fermée dans la zone (D030)** : nouvelle partie, housse fermée et vide, la traîner (R) dans la zone Dehors, relâcher → message « La housse est vide », log `Evacuation refusee : la housse Housse est vide.`, la housse reste visible et se traîne encore ; score et total inchangés (100 %, 45). Même chose avec `Nettoyeur.TestEvacuer Housse`.
- **Q5c — Fermer la housse sur place dans la zone (correctif R1)** : après Live Coding de `Housse.cpp`.
  - (a) **Pleine.** Nouvelle partie ; `Nettoyeur.Housse ouvrir` ; `Nettoyeur.TestRanger Corps_Decapite`, `Tete_Corps`, `Bras_Corps` ; traîner la housse **ouverte** (R) dans la zone Dehors et relâcher R → « Ferme la housse d'abord », la housse reste. Viser la housse, **E** pour la fermer, sans la reprendre. Attendu dans le même instant : log `Housse Housse fermee (3 objet(s) dedans)`, 3 × `Preuve evacuee dehors`, `Housse evacuee dehors : Housse, 3 preuve(s) evacuee(s).` ; la housse disparaît ; score **60,0 %**, total 45 (comme Q6).
  - (b) **Vide.** Nouvelle partie ; housse vide, l'ouvrir, la traîner dans la zone, relâcher (refus « Ferme la housse d'abord ») ; E pour la fermer → « La housse est vide », log `Evacuation refusee : la housse Housse est vide.`, la housse reste et se traîne encore ; 100 %, total 45.
  - (c) **Tenue.** Préparer comme (a), puis traîner la housse ouverte dans la zone **sans relâcher R**, et la fermer (E) pendant qu'on la tient → rien ne disparaît (log `Evacuation : Housse est porte par le joueur, il n'est pas evacue.`) ; relâcher R → évacuée comme en (a).
  - (d) **Hors zone** : fermer la housse ailleurs → seulement le log `fermee`, rien d'autre (non-régression Q4).
- **Q6 — Housse fermée dans la zone (valeurs sans taches créées)** : nouvelle partie ; `Nettoyeur.Housse ouvrir` ; `Nettoyeur.TestRanger Corps_Decapite`, `Nettoyeur.TestRanger Tete_Corps`, `Nettoyeur.TestRanger Bras_Corps` ; `Nettoyeur.Housse fermer` ; `Nettoyeur.TestEvacuer Housse` → 3 logs `Preuve evacuee dehors (dans la housse)`, `Housse evacuee dehors : Housse, 3 preuve(s)` ; score = 100 × (45 − 18) / 45 = **60,0 %**, total 45 ; `ListePreuves HorsZone` → 3 lignes `Evacuee=oui`. (Même chose avec un vrai Pull de la housse dans la zone.)
- **Q7 — Une seule housse** : après Q6, `Nettoyeur.TestDecrocher`, traîner `Corps_Cloue` dans la zone et relâcher → refus « Il faut le mettre dans la housse ».
- **Q8 — Bilan, housse sortie** : après Q6, `Nettoyeur.Mission.FinChrono` → `Vues = 4` (2 taches, couteau, corps cloué), `Evacuees = 3`, `Restantes = 1` (empreinte UV), `Traitees = 3` ; score final = 100 × (2 + 2 + 6 + 10) / 45 = **44,4 %** → ÉCHEC.
- **Q9 — Housse pleine laissée dans la maison** : nouvelle partie ; Q6 sans `TestEvacuer` ; `FinChrono` → `Vues = 7`, score final = 100 × (4 + 6 + 10 + 18) / 45 = **84,4 %** ; les 3 objets de la housse `VuePolice=oui`.
- **Q10 — S'échapper en traînant la housse** : housse fermée et pleine (Q6 sans TestEvacuer), R maintenu sur elle, `Nettoyeur.Mission.Echapper` → `Emportees = 3`, `Vues = 4`, score final **44,4 %**.
- **Q11 — Fin de mission pendant un Pull du corps** : traîner `Corps_Decapite`, `Nettoyeur.Mission.Duree 2` → le corps est relâché, il est **vu**.
- **Cas extrêmes** (fiche) : traîner le corps dans la housse fermée (rien) ; lancer une partie dans la housse puis E très vite (rangée si l'examen a lieu avant la fermeture, sinon posée dessus : les deux sont acceptables, l'état doit être cohérent dans `Nettoyeur.Housse` et `Nettoyeur.Corps`) ; décrocher puis R aussitôt (traîné) ; plafond (Q2).
- **Non-régression** : nettoyage (éponge / serpillière), outils (F, G, 1–4, poids), Grab / lancer du couteau, Pull de `BP_ObjetPull_Test`, couteau évacué dehors (score comme T008 avec le nouveau total : 100 × 39 / 45 = 86,7 %), bouton S'échapper, écran de résultat. Log : aucun Warning ni Error de `LogCorps`, `LogPreuves`, `LogMission`, `LogOutils`.

## Fil pédagogique
- **Ce que le joueur voit :** un corps gris par terre (sans tête, ou cloué au sol), sa tête et un bras plus loin. Si on traîne le corps avec R, il laisse des taches de sang. Le corps cloué ne bouge pas : il faut le pied-de-biche, trois coups de E. On ouvre la housse noire avec E, on y met le corps et les morceaux, on la ferme, on la traîne (plus lentement, c'est lourd) jusqu'à la zone DEHORS : tout disparaît d'un coup.
- **L'idée en mots simples :** la housse, c'est un sac de sport : tant qu'on y met des choses, elles ne salissent plus ; une fois le sac fermé, on l'emporte en un seul voyage. Mais il n'y a qu'un sac : ce qu'on oublie dedans reste dans la maison. Le corps lui-même n'est qu'une grosse boîte invisible qui porte des formes grises, comme un mannequin en carton sur un chariot.
- **Ce qu'on apprend :** un Data Asset qui décrit un « état » (décapité, cloué…) ; `OnConstruction` pour voir le résultat dans l'éditeur ; formes décoratives sans collision attachées à un seul corps physique (et pourquoi l'échelle se transmet aux enfants) ; un composant réutilisable (saignement) branché sur plusieurs acteurs ; extraire un mécanisme commun quand il sert à deux endroits (`UComposantDepot`) ; attacher un acteur à un autre ; un délégué pour signaler un refus ; un nouvel outil avec une interaction et une barre de progression. Voir `doc/notions.md`.
- **Étapes à refaire :** 1) types de preuve Corps et PartieCorps ; 2) `UEtatCorpsDataAsset` et 4 états ; 3) `ACorps` (boîte physique + formes) et `APartieCorps` ; 4) `UComposantSaignement` ; 5) extraire `UComposantDepot` de la zone Dehors ; 6) `AHousse` (ouvrir, fermer, ranger, évacuer, refus) ; 7) pied-de-biche et interaction Décrocher ; 8) placer le tout dans le niveau. Détail : journaux `gameplay-cpp.md`, `editeur-contenu.md`, entrée T009.
- **Pièges rencontrés :** mettre le tronc à l'échelle comme racine aurait déformé la tête et les bras (l'échelle se transmet aux enfants) → une boîte invisible comme racine ; une tache de sang créée en traînant le corps dans la zone aurait été « évacuée » → la zone ne prend que les objets transportables ; une housse refusée puis fermée sur place ne réagissait pas (on ne regardait que l'entrée dans la zone) → la housse demande à la zone de la réexaminer quand on la ferme. Leçon : un événement « entrer » ne suffit pas quand l'état de l'objet change une fois dedans.
- **Pour aller plus loin :** ajoute un état « brûlé » (corps noirci, gravité +3) en créant seulement un nouveau Data Asset ; ou fais apparaître une flaque de sang sous le corps au début de la mission.
