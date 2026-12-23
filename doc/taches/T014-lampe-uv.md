# T014 — Lampe UV et découverte des preuves

**Statut :** En cours (démarrée le 2026-12-23)
**Agents :** `gameplay-cpp`, puis `editeur-contenu` (outil, placement de test), puis `rendu` (lumière et apparence UV), puis `qa`
**Branche :** `tache/T014-lampe-uv`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** étape 8, §7.1 (mode détection), §5.5 (visibilité) ; D014, D019, D025, D043, D046
**Dépend de :** T013 (mergée)

## Objectif
Certaines preuves ne se voient pas à l'œil nu. Le joueur les trouve avec une lampe UV, puis les nettoie. La police a la même lampe à ses arrêts : une preuve oubliée peut donc le trahir.

## Règles (D046)

### 1. La lampe
- C'est un outil de la ceinture comme les autres : F pour la ramasser, 1 à 4 ou molette pour la prendre en main, G pour la lâcher.
- **Clic gauche** l'allume et l'éteint quand elle est en main et que le joueur ne porte rien. Quand il porte un objet, le clic gauche garde son rôle : armer le lancer (D019).
- Elle s'éteint quand elle est rangée ou lâchée. Pas de batterie.
- Elle ne nettoie rien et ne change aucun score.
- Une aide à l'écran indique la touche quand la lampe est en main.

### 2. Les preuves « UV seulement »
- **Pas encore découverte :** invisible, et impossible à viser. Aucun prompt ne doit la trahir.
- **Dans le faisceau** (cône et portée réglables, sans mur entre les deux) : elle apparaît nettement et devient **découverte** (`MarquerDecouverte`).
- **Découverte, hors du faisceau :** une marque discrète reste visible, et la preuve peut être visée et nettoyée. C'est nécessaire, car le joueur n'a qu'un outil en main : il doit pouvoir ranger la lampe et prendre le chiffon.
- Une preuve nettoyée ne réapparaît pas, même sous la lampe.
- L'état (découverte) reste dans `UEvidenceComponent` ; l'apparence le suit (GDD §5.2).

### 3. La police
- À ses **arrêts**, et seulement là, le policier éclaire aussi à l'UV : une preuve « UV seulement » dans son champ de vision, à portée de lampe et sans obstacle, est vue et compte dans la suspicion.
- La portée de sa lampe UV est réglable et plus courte que sa vue normale. En marchant, il ne voit pas les preuves UV.
- Elle est vue que le joueur l'ait découverte ou non.
- Le joueur doit comprendre ce qui se passe : à l'arrêt, la lumière du policier devient violette.
- La ronde simulée, sans policier, garde la règle actuelle (elle ne voit pas les preuves UV).

### 4. Le seau se porte et se redresse (ajout demandé par le développeur, 2026-12-23)
- `BP_Seau` se **porte** (clic droit maintenu) au lieu de se tirer, et se lance comme les autres petits objets.
- Quand on le prend, il se **redresse** tout seul : un seau renversé par un objet lancé peut être remis debout.
- Le redressement est un réglage par objet, désactivé par défaut. Les autres objets gardent leur inclinaison.

## Fichiers et assets autorisés
- Code : `Source/Nettoyeur/Outils/*`, `Evidence/*`, `Police/*`, `PreuveNettoyable.*`, `InteractionComponent.*`, `InteractionProfileComponent.*`, `PersonnageNettoyeur.*`, `WidgetInteraction.*`.
- Assets : `Content/Nettoyeur/Outils/` (`BP_Outil_LampeUV`, `DA_Outil_LampeUV`), `Content/Nettoyeur/Materiaux/`, `Content/Nettoyeur/Preuves/`, `BP_Policier`, `Content/Nettoyeur/Props/BP_Seau` (profil d'interaction), placement dans `Lvl_FirstPerson`.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Créer des empreintes ou des traces de pas en jeu (T015).
- Un résidu UV laissé par le sang nettoyé : règle à décider avec le développeur, au plus tôt en T015.
- Placer la lampe et des preuves UV dans `L_Maison`, et l'équilibrage (T019).
- Le modèle 3D définitif de la lampe (piste art).

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] La lampe se ramasse, se prend, s'allume, s'éteint, se range et se lâche. Le clic gauche arme toujours le lancer quand on porte un objet.
- [ ] Une preuve UV non découverte est invisible et n'affiche aucun prompt, même en la visant.
- [ ] Sous la lampe, elle apparaît et devient découverte ; derrière un mur ou hors du cône, non.
- [ ] Une fois découverte, elle se nettoie au chiffon, lampe rangée. Nettoyée, elle ne réapparaît plus.
- [ ] À un arrêt, la police voit une preuve UV à portée, et la suspicion augmente de sa gravité. En marchant, hors de portée, derrière un mur ou nettoyée : non.
- [ ] Allumer la lampe ou découvrir une preuve ne change ni la suspicion ni le score de détection.
- [ ] Le seau se porte. Pris couché ou retourné, il se redresse en main et se repose debout. Il n'affiche plus « Tirer ». Les autres objets portés gardent leur inclinaison.
- [ ] Aucune régression : preuves visibles à l'œil nu, ceinture, nettoyage, lancer, ronde. Dans `L_Maison`, toujours 40 points sans rien faire.
- [ ] Log sans Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de Python sur les delegates de jeu, pas de `set_editor_property` en PIE, le fichier enregistré fait foi.
- Ronde à vitesse 1. L'éditeur en arrière-plan tourne à environ 3 images/s : préférer un processus de jeu séparé pour les mesures.
- Trois processus de jeu en parallèle au maximum.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
