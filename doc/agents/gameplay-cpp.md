# Journal — gameplay-cpp

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

---

## T016 — Contenants : housse, sac poubelle, armoire — 2026-12-28

**Objectif :** ranger des preuves ailleurs que dans la housse : dans un sac qu'on jette dehors, ou dans une armoire fixe.
**Étape du GDD :** §5, §10.2 ; décisions D027, D029, D037, D043, D047, D048.
**Branche :** `tache/T016-contenants` (pas de commit : l'orchestrateur commite).

### 1. Fichiers créés / modifiés
Tous les chemins sont sous `Source/Nettoyeur/`.
- `Contenants/ComposantContenant.h/.cpp` — **créé** — tout ce qui est commun : ouvrir, ranger, limites, reprendre, évacuer. Commande `Nettoyeur.Contenant`.
- `Contenants/SacPoubelle.h/.cpp` — **créé** — le sac, qui se porte et se lance.
- `Contenants/Armoire.h/.cpp` — **créé** — l'armoire et ses deux portes.
- `Corps/Housse.h/.cpp` — modifié — utilise le composant ; garde la fuite, les secousses et le passage du corps.
- `Corps/PartieCorps.h` — modifié — un commentaire.
- `Mission/ZoneDehors.h/.cpp` — modifié — évacue tout contenant ; `ContientActeur` ; un objet refusé tombe dans la zone.
- `Mission/MissionSubsystem.h/.cpp` — modifié — `SignalerRestesDehors` au début de la ronde.
- `Evidence/EvidenceComponent.h/.cpp` — modifié — `EstDissimulee()`, lue par la police.
- `PreuveNettoyable.h/.cpp` — modifié — une empreinte rangée se cache elle-même.
- `Outils/InventaireComponent.h/.cpp` — modifié — vitesse selon le contenant porté ; G range l'outil dans le contenant visé.
- `PersonnageNettoyeur.cpp`, `WidgetInteraction.cpp` — modifiés — touches E et F, lignes du prompt.
- `Police/Policier.cpp` — modifié — commentaires seulement.

### 2. Implémentation du code

#### 2.1 Un composant pour trois objets
La housse, le sac et l'armoire rangent des objets de la même façon. Ce code est donc dans un seul [composant réutilisable](#notion-composant-reutilisable), `UComposantContenant`. Chaque classe lui donne ses réglages dans son constructeur : le sac prend 15 kg, l'armoire 40.

Quand quelque chose change (ouvert, fermé, objet entré ou sorti), il diffuse `OnContenantChange`. Le sac montre alors son nœud, l'armoire bouge ses portes, la housse gonfle. Le composant n'a pas à connaître ces détails.

**Les réglages de la housse restent sur la housse.** Unreal enregistre les valeurs [par nom et par objet](#notion-renommer-uproperty). Déplacer `FacteurVitesseCharge` dans le composant aurait effacé sans prévenir une valeur changée dans `BP_Housse`. Je garde donc les propriétés sur `AHousse`, et `ConfigurerContenant()` les recopie dans le composant au `BeginPlay`. Vérifié avant de commencer : ni `BP_Housse` ni les deux niveaux n'ont de valeur modifiée.

#### 2.2 Ranger
`RangerSiPossible` pose les questions dans l'ordre : est-ce accepté ? est-ce libre (ni attaché, ni tenu) ? est-ce ouvert ? est-ce trop grand, trop lourd, est-ce plein ? Ensuite, l'objet est [caché](#notion-cacher-detruire) puis attaché au contenant.

**Les empreintes.** Cacher un objet ne cache pas les acteurs collés dessus. Le composant change donc l'emplacement de **toutes** les preuves : celle de l'objet et celles de ses empreintes. Chaque empreinte se cache en apprenant qu'elle est dans un contenant. À la sortie elle relit son état : découverte ou non, nettoyée ou non. Rien n'est mémorisé à part, donc rien ne peut se dérégler.

**La taille** est celle de l'objet dans son propre repère. Sa boîte dans le monde grandit quand il est penché : un bras de 60 cm aurait été refusé une fois sur deux.

**Un seul message par dépôt.** Un objet refusé rebondit et entre plusieurs fois dans le volume. On retient l'heure du refus. Le message revient si l'objet est repris en main, si le contenant est rouvert, ou après 3 s.

#### 2.3 Reprendre avec F
`TrouverPlace` existait dans la housse ; je l'ai **déplacée**, pas recopiée. Elle essaie les quatre côtés (ou l'avant, pour l'armoire), et refuse une place dans un mur, dans le joueur ou dehors.

Nouveau : l'objet ressort couché, sa longueur en travers du chemin. Il faut alors savoir quelle place il prend dans une direction.

<a id="notion-demi-largeur"></a>
> **Notion nouvelle — Place prise par une boîte tournée dans une direction**
> Une boîte de 60 × 10 × 10 cm prend 30 cm vers l'avant si elle pointe devant, 5 cm si elle est en travers. Pour toutes les positions entre les deux : on regarde la direction **depuis la boîte** (`Rotation.UnrotateVector(Direction)`), on enlève les signes (`GetAbs()`), puis on fait le produit scalaire avec les demi-tailles. Le résultat est la demi-largeur dans cette direction. (Ajoutée à `doc/notions.md`.)

#### 2.4 L'outil et la touche G
Mon premier essai suivait la fiche à la lettre : un outil « posé » dans le sac y entre. En jeu, ça ne marchait presque pas. G pose l'outil à 70 cm **devant le joueur**, quoi qu'il vise. À plus de 90 cm du sac, l'outil tombait à côté, ou G était refusé.

Maintenant, si le joueur **vise un contenant ouvert qui accepte les objets**, G range l'outil dedans. Refusé (« Trop grand pour le sac »), l'outil reste en main. Sinon, G fait exactement comme avant. La housse n'est pas concernée.

#### 2.5 L'armoire et ses portes
Origine au sol, au milieu ; l'avant est **+X**. Extérieur 74 × 110 × 210 cm, intérieur 65 × 100 × 200 cm.

<a id="notion-gond"></a>
> **Notion nouvelle — Un composant vide comme gond**
> Un objet tourne autour de son pivot. Le pivot du cube est en son centre : la porte tournerait comme un tourniquet. On place donc un `USceneComponent` vide sur l'arête, on y attache la porte décalée d'une demi-largeur, et on tourne le composant vide. (Ajoutée à `doc/notions.md`.)

**Les portes ne poussent rien.** Une porte solide qui tourne éjecterait le joueur. Elle n'est solide que **fermée et immobile**. Avant de la rendre solide, on vérifie que l'encadrement est libre, sinon on réessaie toutes les 0,25 s. Elle arrête toujours le canal *Visibility* : la visée du joueur et le regard du policier.

<a id="notion-overlap-type-objet"></a>
> **Notion nouvelle — `OverlapAnyTestByObjectType` : chercher par type d'objet**
> Le [test de chevauchement](#notion-overlap-test) par canal demande « qu'est-ce qui me **bloquerait** ? ». Le sac ignore le joueur : il ne le verrait pas. Par **type d'objet**, on demande « y a-t-il un pion ou un objet physique ici ? », quelles que soient les réponses de collision. (Ajoutée à `doc/notions.md`.)

Le [Tick](#notion-tick) ne tourne que pendant le mouvement des portes.

#### 2.6 Ce que voit la police
`UEvidenceComponent::EstDissimulee()` répond vrai si la preuve est dans un contenant fermé qui dissimule. Une empreinte cherche aussi le contenant de l'objet qui la porte. `PeutEtreVueParPolice` lit cette fonction : la vraie ronde, la ronde simulée et la lampe UV du policier passent toutes par là. La housse a *Dissimule Si Ferme* décoché : elle reste vue (D029).

#### 2.7 Les restes dehors
Au début de la ronde, `SignalerRestesDehors` marque comme vue toute preuve active, visible à l'œil nu, qui se trouve dans une zone Dehors. L'appel vient après le départ du joueur, donc ce qu'il emporte n'est plus là.

**Un piège trouvé en testant :** lancé à pleine puissance, un bras traversait la zone et finissait 12 m plus loin. Refusé, mais plus jamais vu. `RetenirDansZone` annule maintenant sa vitesse horizontale : il tombe sur place, dans la zone.

### 3. Configuration
Aucune (ni `.Build.cs`, ni `.ini`). Réglages exposés, dans le composant **Contenant** :

| Réglage | Sac | Armoire |
|---|---|---|
| *Masse Max* / *Nombre Max* / *Taille Max* | 15 kg / 4 / **88 cm** | 40 kg / 8 / 120 cm |
| *Masse Reference* | 30 kg | sans effet (jamais portée) |
| *Accepte Corps* / *Accepte Objets* | non / oui | non / oui |
| *Sortie* | Autour | Devant |

Sur le sac : *Masse Kg* = 2. Sur l'armoire : *Angle Ouverture* = 100°, *Duree Mouvement* = 0,5 s.

**Pourquoi 88 cm ?** Une jambe mesure 85 cm. Avec 80 cm, elle n'entrait pas, alors que la fiche demande que les parties tiennent. La chaise (90 cm) reste refusée.

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi. Celles qui restent sont dans la fiche T016, section « Réalisation gameplay-cpp ».

### 5. Compilation et tests
**Compilation :** éditeur fermé, `Build.bat` → `Result: Succeeded`, 0 erreur, 0 avertissement.

**Essais :** jeu lancé dans un processus séparé, sans image, à 60 images/s fixes. Le sac et l'armoire ont été créés pendant la partie. Aucun asset ni niveau enregistré.

| Sac | Obtenu |
|---|---|
| Fermé, on dépose dessus | rien n'entre |
| Bras, couteau (porter puis lâcher), chiffon (G), puis fermer et lancer par la fenêtre | tout est évacué, empreintes comprises, le sac disparaît |
| Corps, caisse, serpillière, 5e objet | refusés, avec le bon message |
| Chaise qui rebondit sur le sac pendant 2,5 s | un seul message |
| Ouvert / vide dans la zone | « Ferme le sac d'abord », puis évacué dès qu'on le ferme / « Le sac est vide » |
| Vide mais marqué d'une empreinte | évacué |
| Ouvert et secoué | ne perd rien, ne fuit pas |
| S'échapper sac en main | 4 preuves emportées, non vues |

| Armoire | Obtenu |
|---|---|
| Joueur qui avance vers la porte fermée | arrêté |
| Joueur ou caisse dans l'encadrement à la fermeture | pas déplacés ; portes solides seulement après leur départ |
| Caisse lancée dessus à 1500 cm/s | l'armoire ne bouge pas |
| Sac posé dedans | refusé, sans message |

| Reprendre (F) et outils (G) | Obtenu |
|---|---|
| F, plusieurs fois | le dernier rangé sort en premier ; pas ravalé après 2 s |
| Mur, fenêtre, porte extérieure, joueur collé | jamais dans un mur, dans le joueur, ni dans une zone Dehors |
| Entouré de quatre armoires ; jambe dans un angle de pièce | « Pas de place pour le ressortir ici », l'objet reste dedans |
| Outil repris | se ramasse avec F |
| G en visant le contenant ouvert, de 60 à 170 cm (chiffon, éponge) | rangé |
| G avec la serpillière (100 cm) | refusée par le sac et gardée en main ; acceptée par l'armoire |
| Outils à la ceinture et en main, joueur sur le sac ouvert | jamais avalés |

| Police, empreintes, vitesse | Obtenu |
|---|---|
| Lampe et couteau dans l'armoire **fermée** / **ouverte**, vraie ronde | non vus / vus (31 points au lieu de 22) |
| Bras dans un sac fermé, vraie ronde / ronde simulée | non vu / non vu |
| Empreinte à six mains sur la chaise : cachée, découverte, nettoyée | après rangement et reprise, état identique dans les trois cas |
| Lampe UV du joueur sur un contenu rangé | rien n'est révélé |
| Bras jeté dehors, ou dans un sac **ouvert** laissé dehors | vu au début de la ronde (vraie ; le bras seul aussi en simulée) |
| Sac porté, contenu qui change | 480, 432 puis 426 cm/s : égal au calcul |
| Housse portée qui perd le corps, puis le bras | 333,6 → 585,6 → 600 cm/s : égal au calcul |

**Non-régression.** Sans rien faire : **47** points dans `L_Maison`, **44** dans `Lvl_FirstPerson`. Essai complet des secousses de la housse : résultats identiques avant et après le changement. Corps cloué, housse vide, ouverte et pleine : comme avant. Aucun Warning ni Error du jeu dans le log.

**Erreurs de mes essais, pas du jeu :** plusieurs scripts posaient l'objet au mauvais endroit (sac dans un mur, housse derrière un mur). Refaits et relus dans le log.

### 6. Git
Aucun commit.

### 7. Résultat et points ouverts
- **Pas testé :** le visuel (tailles, portes, nœud, prompts à l'écran), les vrais Blueprints, les touches physiques, une ronde complète avec un sac et une armoire hors du trajet, une armoire tournée d'un angle quelconque ou redimensionnée. La lampe UV du policier sur un contenant n'a été vérifiée que par la fonction qui décide de ce qu'il voit.
- **L'armoire bloque la ronde si elle est sur son trajet.** Posée en travers dans mon essai, elle a arrêté le policier. À prévoir pour T019.
- **Écart :** taille maximale du sac 88 cm au lieu de 80.
- **Ajout non écrit dans la fiche :** G vers le contenant visé (§2.4) et l'objet refusé qui tombe dans la zone (§2.7).
- Un contenant posé dans un autre est refusé **sans message**.
- Un reste qui roule hors de la zone Dehors n'est pas vu d'office.
- Le contenu d'une armoire ouverte est vu dès que le regard touche l'armoire, même par l'arrière.
- Une empreinte rangée dans un contenant n'est jamais vue par la police, même ouvert (mesuré par la QA en vraie ronde). L'objet, lui, est vu si le contenant est ouvert.

#### Retouches de l'orchestrateur (2026-12-28)
- **`MeshOuverture`** (`SacPoubelle.h/.cpp`) : plaque de 36 × 36 × 1 cm sur le dessus du sac, sans collision. `MettreAJourApparence` la montre quand le sac est ouvert, et montre le nœud quand il est fermé.
- **`UComposantContenant::TrouverVise`** : le contenant visé, même à travers une empreinte collée dessus. Il réutilise `GetCibleSaisie` (T015), devenue publique. E, F, G et le prompt passent tous par lui. Avant, viser la main d'un sac le rendait impossible à ouvrir.
- **E ne fait qu'une chose à la fois :** si l'outil en main peut nettoyer l'empreinte, E nettoie. Sinon, E ouvre ou ferme.
- **Prompt pendant la ronde :** `GetTextePrompt` et `GetTexteReprendre` renvoient un texte vide quand les actions sont interdites. `UWidgetInteraction` écoute `OnPhaseChange` pour relire ses lignes au bon moment.
- **`AjouterMarque`** recopie `bDisallowNanite` : sans cela, le moteur répétait un avertissement pour chaque main ajoutée.

- **Pièges utiles au Fil pédagogique :** la boîte dans le monde qui grandit quand l'objet penche ; la porte solide qui éjecte ; le bras qui traverse la zone.

---

## T015 — Traces du joueur : pas dans le sang, gants, empreintes — 2026-12-23

**Objectif :** le joueur peut se trahir (marcher dans le sang, toucher à mains nues), l'éviter ou réparer.
**Étape du GDD :** §3, §5.3 ; décisions D014, D027, D043, D045, D046, D047.
**Branche :** `tache/T015-traces-joueur` (pas de commit : l'orchestrateur commite).

### 1. Fichiers créés / modifiés
Tous les chemins sont sous `Source/Nettoyeur/`.
- `Evidence/ComposantTracesJoueur.h/.cpp` — **créé** — les pas, les empreintes et la commande `Nettoyeur.Traces`.
- `Outils/Gants.h/.cpp` — **créé** — la paire de gants posée dans le niveau.
- `Evidence/EvidenceSubsystem.h/.cpp` — modifié — `CreerPreuve` accepte une intensité de départ (1 par défaut).
- `PreuveNettoyable.h/.cpp` — modifié — une preuve évacuée se cache.
- `InteractionComponent.h/.cpp` — modifié — porter ou tirer un objet à travers son empreinte.
- `Mission/ZoneDehors.h/.cpp` — modifié — les empreintes sortent avec leur objet ; `Contient(Point)`.
- `Mission/MissionTypes.h`, `MissionSubsystem.cpp`, `WidgetResultat.h/.cpp` — modifiés — détail des traces dans le bilan.
- `Mission/MissionDataAsset.h` — modifié — case « Le joueur commence avec des gants ».
- `Outils/InventaireComponent.h/.cpp`, `WidgetCeinture.h/.cpp`, `WidgetInteraction.cpp` — modifiés — mettre les gants, l'afficher, le proposer.
- `PersonnageNettoyeur.h/.cpp` — modifié — ajoute le composant `TracesJoueur`.

### 2. Implémentation du code

#### 2.1 Les pas (`UComposantTracesJoueur`)
Une [minuterie](#notion-timer) mesure le chemin parcouru 20 fois par seconde. À chaque mesure, si le joueur est au sol :
1. **Sang sous les pieds ?** Les semelles sont chargées : `PasRestants = NombrePas`.
2. **Sinon**, on avance le compteur de distance et on pose un pas tous les 70 cm.

**Chercher le sang avec une boîte, pas un point.** À 600 cm/s, le joueur avance de 30 cm entre deux mesures. Un seul point pourrait sauter par-dessus une petite tache. La boîte couvre tout le trajet des deux pieds.

<a id="notion-overlap-multi"></a>
> **Notion nouvelle — `OverlapMultiByChannel` : lister ce qui touche une forme**
> Le [test de chevauchement](#notion-overlap-test) déjà vu répond seulement oui ou non. `OverlapMultiByChannel` remplit un tableau avec **tous** les objets touchés par la forme (ici une boîte plate tournée dans le sens de la marche). On parcourt ensuite le tableau pour garder ce qui nous intéresse. En Blueprint : *Box Overlap Actors*. (Ajoutée à `doc/notions.md`.)

Ne comptent que les taches (`APreuveNettoyable`) de la famille Sang, encore actives. Un outil souillé est aussi de la famille Sang : il est exclu. Une trace de pas est de la famille Empreinte : elle ne recontamine pas.

**Où poser le pas ?** Sur le segment parcouru, à la distance exacte, et non là où se trouve le joueur au moment de la mesure. Les pas sont donc bien espacés, quelle que soit la vitesse.

<a id="notion-produit-vectoriel"></a>
> **Notion nouvelle — Produit vectoriel (*cross product*)**
> Avec deux directions, `FVector::CrossProduct(A, B)` donne une troisième direction, perpendiculaire aux deux. Dans Unreal, « haut × avant = droite ». On obtient ainsi le côté du pied à partir du seul sens de la marche, même si le joueur marche de travers. (Ajoutée à `doc/notions.md`.)

<a id="notion-echelle-negative"></a>
> **Notion nouvelle — Échelle négative = miroir**
> Une échelle de −1 sur un axe retourne l'objet comme dans un miroir. Un seul dessin de pied droit suffit : avec Y = −1, il devient un pied gauche. (Ajoutée à `doc/notions.md`.)

**Le sol.** Un rayon part 20 cm au-dessus du pied, vers le bas. Il traverse les autres traces. S'il touche un objet du jeu (physique ou profil d'interaction), il n'y a pas de trace : elle serait dessous. Même chose dans une `ZoneDehors`. Le pas est quand même compté : le sang s'use.

**L'intensité** vaut `PasRestants / NombrePas` : 1 ; 0,83 ; 0,67 ; 0,5 ; 0,33 ; 0,17. Elle est donnée à `CreerPreuve` avant le `BeginPlay` de la trace. La baisser après coup aurait lancé l'animation d'essuyage sur chaque pas.

**À savoir :** la distance du premier pas est comptée depuis la dernière mesure faite dans le sang. À pleine vitesse, il tombe donc à 70–100 cm du bord de la tache.

#### 2.2 Les gants
F passe déjà par `RamasserOutilVise`. J'y ajoute un cas : si la cible est `AGants`, on met les gants au lieu de remplir la ceinture. Aucune touche ni action nouvelle. L'acteur est [caché, pas détruit](#notion-cacher-detruire), comme un objet évacué.

L'état est dans `UInventaireComponent` (`PorteGants()`), car la barre et le prompt écoutent déjà son événement. L'affichage est ajouté au bloc de texte du poids : « Poids : 2,3 kg  |  Gants mis ».

**Gants dès le départ.** L'ordre des `BeginPlay` n'est pas garanti : la mission peut démarrer avant ou après le joueur. L'inventaire regarde donc la phase tout de suite, **et** s'abonne à `OnPhaseChange`.

#### 2.3 Les empreintes
`UInteractionComponent` diffuse `OnHoldChanged(true)` quand un objet est vraiment saisi. Le composant écoute cet événement : `Grab` et `Pull` n'ont pas à connaître les empreintes.

**Le point visé.** Un rayon part de la caméra vers **l'objet tenu seulement** (`LineTraceComponent`). La visée est une sphère de 10 cm : on peut saisir un objet que le centre de l'écran frôle. Dans ce cas, on prend le point de l'objet le plus proche du regard (`GetClosestPointOnCollision`).

<a id="notion-repere-objet"></a>
> **Notion nouvelle — Passer un point du monde au repère d'un objet (`InverseTransformPosition`)**
> Une caisse tournée de 30° a ses propres axes. `Transform.InverseTransformPosition(Point)` donne la position du point **vue depuis la caisse**. Là, « est-ce dans la caisse ? » devient trois comparaisons simples. `TransformPosition` fait le chemin inverse. La version `NoScale` ignore l'échelle : on reste en centimètres. (Ajoutée à `doc/notions.md`.)

On s'en sert pour garder l'empreinte entière sur la face, et pour `ZoneDehors::Contient`. Sur un petit objet, l'empreinte est réduite : 6 cm sur le couteau.

**Elle ne gêne rien :**

| Risque | Réponse |
|---|---|
| Pousser l'objet ou le joueur | collision *Query Only*, tout en Ignore sauf Visibility |
| Changer la masse de l'objet | `bAutoWeld = false` (voir [soudure](#notion-soudure-physique)) |
| Bloquer la visée avant sa découverte | pas de collision tant qu'elle n'est pas trouvée (T014) |
| Empêcher de prendre l'objet, une fois découverte | `GetCibleSaisie()` : pour porter et tirer, viser l'empreinte revient à viser son objet |
| Faire monter l'objet tiré sur sa propre empreinte | le rayon qui cherche le sol ignore les preuves collées |

**Le sort de l'objet :**

| Cas | Ce qui arrive à l'empreinte | Total du score |
|---|---|---|
| Jeté dans une zone Dehors | évacuée et cachée avec lui | gravité gardée (D014) |
| Emporté en s'échappant | « emportée », car attachée à l'objet tenu (code existant) | gravité gardée |
| Détruit | détruite avec lui (événement `OnDestroyed`) | gravité gardée |
| Rangé dans la housse | **impossible aujourd'hui** : la housse n'accepte que le corps et ses parties, qui ne reçoivent pas d'empreinte | — |

Cacher un acteur **ne cache pas** les acteurs qui lui sont attachés. Sans ce travail, l'empreinte d'une caisse évacuée serait restée en l'air, visible par la police.

<a id="notion-ondestroyed"></a>
> **Notion nouvelle — `OnDestroyed` : réagir à la destruction d'un acteur**
> Chaque acteur diffuse `OnDestroyed` quand il est détruit en jeu. Détruire un parent ne détruit pas ses enfants attachés : Unreal les détache et ils restent sur place. On s'abonne donc à l'événement de l'objet pour détruire aussi son empreinte. (Ajoutée à `doc/notions.md`.)

**Choix à valider :** une caisse sans preuve n'était jamais évacuée (T008). Si elle porte une empreinte active, elle l'est maintenant, sinon l'empreinte resterait dehors et compterait. Sans empreinte, rien ne change.

#### 2.4 L'écran de résultat
Pour chaque sorte (pas, empreintes, sang répandu), `FBilanTraces` compte les traces encore dans la maison et, parmi elles, celles que la police a vues. Pas et empreintes sont de la même famille ; je les distingue par leur visibilité : à l'œil nu, ou UV seulement.

La phrase remplace la valeur de `{Traces}`, avec le [pluriel](#notion-ftext-plural) automatique. Rien à changer dans `WBP_Resultat`. Le premier nombre compte **toutes** les traces créées, nettoyées et outil souillé compris.

### 3. Configuration
Aucune (ni `.Build.cs`, ni `.ini`). Réglages exposés :

| Où | Réglage | Défaut |
|---|---|---|
| Joueur → **TracesJoueur** → *Traces \| Pas* | *Type Preuve Trace Pas* | vide (à régler) |
| idem | *Distance Entre Pas* / *Nombre Pas* / *Ecart Pied* | 70 cm / 6 / 9 cm |
| idem | *Max Traces Pas* / *Intervalle Mesure* | 40 / 0,05 s |
| Joueur → **TracesJoueur** → *Traces \| Empreintes* | *Type Preuve Empreinte* | vide (à régler) |
| Fiche de mission → *Mission \| Regles* | *Le joueur commence avec des gants* | décoché |
| `WBP_Ceinture` → *Ceinture* | *Texte Gants* | « Gants mis » |
| `WBP_Resultat` → *Resultat \| Textes* | *Format Traces* / *Texte Aucune Trace* | phrase / « aucune » |

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi. Celles qui restent sont dans la fiche T015, section « Réalisation gameplay-cpp ».

### 5. Compilation et tests
**Compilation :** éditeur fermé, `Build.bat` → `Result: Succeeded`, 0 erreur, 0 avertissement.

**Essais :** jeu lancé dans un processus séparé, sans image, à 60 images/s fixes, avec les vraies actions du joueur. Les deux types de preuve ont été réglés **en mémoire**, et `BP_Preuve_Empreinte` a servi de forme provisoire aux pas. Aucun asset enregistré.

| Pas (`Lvl_FirstPerson`, 600 cm/s) | Obtenu |
|---|---|
| Traverser une tache | 6 pas, un tous les 70 cm, gauche et droit alternés à ±9 cm, cap 90° pour une marche à 90° ; intensités 1 → 0,17 |
| Marcher de travers | les pas suivent la marche, pas le regard |
| Remarcher sur ses traces ; contourner à 1 m ; sauter par-dessus ; tache nettoyée avant | 0 nouvelle trace, quatre fois |
| Sortir du sang en sautant | 0 trace en l'air |
| Housse sur le chemin / zone Dehors | pas de trace à cet endroit |
| Plafond réglé à 13 / réglage 3 pas à 100 cm | 13 créées / intensités 1 et 0,33 (la 2e tombait sous la housse) |
| Éponge sur une trace | nettoyée en 4 essuyages |

| Empreintes et gants | Obtenu |
|---|---|
| Porter une caisse, puis lancer, puis reprendre | 1 empreinte, immobile dans le repère de la caisse, masse inchangée (25 kg) |
| Tirer une caisse | 1 empreinte ; visée sur elle, la caisse se tire encore sans monter |
| Viser l'empreinte avant découverte | la visée touche la caisse |
| L'éclairer à la lampe UV | découverte |
| Découverte | « Il faut : Chiffon » **et** « Clic droit (maintenir) : Porter » ; saisie et lancer possibles |
| Chiffon, puis reprise sans gants | nettoyée en 4 essuyages ; une nouvelle apparaît, une seule active |
| Couteau / seau | empreinte de 6 cm / posée sur l'ouverture du seau (avant correction : elle est maintenant sur le flanc, voir « Retouches ») |
| Housse, tête, bras, corps | aucune empreinte |
| F sur les gants | mis et cachés ; ceinture, poids et vitesse inchangés ; « \| Gants mis » |
| Gants mis : porter, tirer | aucune empreinte |
| Caisse et couteau jetés dehors | objets et empreintes évacués ; total inchangé (87) |
| Caisse détruite | empreintes détruites ; total inchangé (80) |

| Ronde complète à vitesse 1 | Suspicion |
|---|---|
| `L_Maison`, case des gants cochée en mémoire | **40** ; gants mis dès le départ |
| `Lvl_FirstPerson`, sans rien faire | **44** |
| `Lvl_FirstPerson`, 8 pas, 1 tache ajoutée, 3 empreintes (caisse laissée, seau évacué, couteau emporté) | **63**, recalculé à la main ; seule l'empreinte de la caisse est vue |

L'écran de ce dernier essai donnait : 12 traces, 8 pas (8 vus), 1 empreinte (1 vue), 1 tache (1 vue).

**Non-régression :** quatre scripts de la QA de T014 rejoués (nettoyage et ceinture, lampe UV, seau, housse dans `L_Maison`). Résultats identiques ligne à ligne.

**Journal :** un seul avertissement du jeu, voulu : il signale les deux types de preuve vides. Il disparaît une fois l'étape B de la fiche faite.

### Retouche « main au bon endroit » (orchestrateur, 2026-12-23)
Deux défauts signalés par `rendu`, corrigés dans `ComposantTracesJoueur.cpp` :
1. **Doigts couchés.** Le dessin de la main pointe vers +Y, alors que `PoserAPlat` oriente +X. On lui donne donc la direction perpendiculaire aux doigts, dans le plan de la surface : `FVector::CrossProduct(Doigts, Normale)`. Le produit vectoriel de deux directions donne une troisième direction, perpendiculaire aux deux.
2. **Main flottant au-dessus du seau.** La collision simple du seau est fermée en haut. `EstSurSurfaceVisible` retrace un court rayon (3 cm de part et d'autre) contre les **triangles du mesh** (*Trace Complex*). S'il ne touche rien, `ChercherFlancVisible` pose la main sur le côté de l'objet, à mi-hauteur, d'abord du côté du joueur.

**Mesuré** (jeu séparé, sans image) : caisse portée, caisse tirée et seau, doigts vers le haut ; couteau posé, doigts vers l'avant du joueur ; seau visé d'en haut, main sur le flanc face au joueur (normale 0 / −0,99 / −0,15). Compilé sans erreur ni avertissement. Pas encore vu en image, sauf la caisse.

Limite acceptée : l'empreinte reste une plaque plate, donc ses bords s'écartent un peu d'une paroi ronde.

### Retouches après la première QA (orchestrateur, 2026-12-23)
**1. La main dépassait du seau (D1).** On ne vérifiait que le centre de l'empreinte. Maintenant :
- `EstMainEntiere` teste cinq points contre le mesh : le centre, le bout des doigts, le poignet et les deux côtés ;
- si un point tombe dans le vide, `ChercherPlaceEntiere` glisse par quarts vers le milieu de l'objet, et essaie aussi les doigts couchés à gauche ou à droite ;
- toujours rien : `TrouverFlanc` essaie les quatre côtés de l'objet.

*Mesuré :* 48 prises du seau, debout et couché, tout autour : 48 mains entières, écart maximal au mesh 3,3 cm (paroi ronde, plaque plate). Caisses, couteau, chaise et lampe : inchangés ou mieux placés.

**2. Un clic droit très bref projetait l'objet (O1).** Le *Physics Handle* tire l'objet vers une **cible**, comme un ressort. `Grab` plaçait cette cible tout de suite à 150 cm devant la caméra : l'objet partait à plus de 15 m/s, et le relâcher à ce moment le laissait filer. La cible part maintenant de la position de l'objet, comme pour `Pull`, et `UpdateHold` l'avance peu à peu.

*Mesuré par la QA*, pire cas à 60 images/s, avant → après : le seau montait de 17 m, il monte de 60 cm ; la caisse, de 8,5 m → 39 cm ; le couteau, de 5,6 m → 28 cm. L'objet arrive en main en 0,15 à 0,43 s, au lieu de 0,02 à 0,25 s. (Mon propre essai « couteau » visait en fait la caisse : je l'ai retiré.)

**3. Accord avec zéro (D3).** `|plural` suit la langue du texte source, l'anglais, où 0 prend un pluriel. On lui passe donc un nombre à part, `{PasVusAccord}`, qui vaut 1 quand le compte vaut 0.

### Retouche « une main sur chaque côté » (orchestrateur, 2026-12-28)
**Défaut signalé par le développeur :** « les empreintes ne se posent pas sur les objets portés ». Le journal de sa partie montre qu'elles étaient posées (lampe, chaise), mais introuvables : une seule main, d'un seul côté, et l'objet lâché **roule**. Rejoué sur `Lampe_Renversee` : 2 prises sur 5 sans aucune découverte, la main étant dessous ou derrière.

**Correction :**
- `LaisserEmpreinte` (étape 4) essaie les six directions de l'objet (avant, droite, dessus et leurs opposés) et note chaque face où une main tient en entier, avec les fonctions déjà là (`TrouverFace`, `ChercherPlaceEntiere`).
- `APreuveNettoyable::AjouterMarque` ajoute une copie du mesh à la **même** preuve. Une gravité (7), un nettoyage pour toutes : elles partagent le même matériau dynamique, donc pâlissent ensemble.
- `LigneDeVue::CalculerPointsVises` vise aussi un point 3 cm devant chaque marque. La lampe du joueur et celle de la police en profitent toutes les deux.
- Message à la prise : « Sans gants : tu laisses tes empreintes ».

**Mesuré après correction dans `L_Maison`** (lampe, chaise, seau, couteau ; 6 essais chacun) :
- 23 prises, 23 découvertes à la lampe UV. Le 24e essai visait un mur : rien n'a été saisi.
- Mains par objet : lampe 6 ou 7, chaise 6, seau 4 ou 5, couteau 2 (ses tranches sont trop fines).
- Un seul nettoyage au chiffon les efface toutes.
- Ronde sans rien faire : toujours 47 points. Seau de `Lvl_FirstPerson` : 48 prises sur 48.
- Quatre captures regardées. Sur le couteau, la main est petite et peu visible. Compilation réussie, aucun avertissement du jeu dans le journal.

**Pourquoi pas plusieurs preuves ?** Six empreintes de 7 points feraient 42 points pour une seule lampe déplacée, avec un seuil de 13.

<a id="notion-composant-en-jeu"></a>
> **Notion : créer un composant pendant le jeu.** `CreateDefaultSubobject` ne marche que dans un constructeur. Ensuite, on utilise `NewObject<UStaticMeshComponent>(this)`, puis `SetupAttachment`, puis **`RegisterComponent()`** : sans cette dernière ligne, le composant existe mais ne s'affiche pas et n'a pas de collision.

### 6. Git
- Branche : `tache/T015-traces-joueur`. Commits : aucun (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
- La logique des quatre règles fonctionne avec des formes provisoires.
- **Pas testé :** tout le visuel (pâleur, dessin gauche/droit, place du texte des gants, longueur de la ligne du bilan), la touche F physique, un pas sur un escalier ou une pente, l'objet tiré qui passe au-dessus d'une empreinte collée, les pas en Shipping.
- **Contradiction à trancher :** `Lvl_FirstPerson` utilise aussi `DA_Mission_Maison`. Cocher la case y gantera le joueur, et les empreintes ne s'y testeront plus. Proposition dans la fiche.
- **Limite visuelle :** l'empreinte est une plaque plate ; sur une paroi ronde, ses côtés s'écartent d'environ 3 cm. L'ancien défaut du seau est corrigé, voir « Retouches ».
- **Hors de mon périmètre :** le rayon du saignement ne connaît pas les empreintes collées. Un corps qui saigne au-dessus d'une caisse pourrait poser une tache sur une empreinte découverte. Rare, non essayé.

---

## T014 — Lampe UV, découverte des preuves, seau qui se redresse — 2026-12-23

**Objectif :** trouver des preuves invisibles avec une lampe UV, laisser la police faire pareil à ses arrêts, et pouvoir remettre debout un seau renversé.
**Étape du GDD :** étape 8, §7.1, §5.5 ; décisions D014, D019, D025, D043, D046.
**Branche :** `tache/T014-lampe-uv` (pas de commit : l'orchestrateur commite).

### 1. Fichiers créés / modifiés
Tous les chemins sont sous `Source/Nettoyeur/`.
- `Outils/OutilLampeUV.h/.cpp` — **créé** — la lampe : lumière, interrupteur, recherche des preuves, commande `Nettoyeur.LampeUV`.
- `Evidence/LigneDeVue.h/.cpp` — **créé** — le test « voit-on cet acteur ? » (cône, portée, rayon), partagé par la lampe et la police.
- `Outils/Outil.h` — modifié — `Ranger`, `PrendreEnMain`, `Poser` deviennent virtuelles.
- `Outils/InventaireComponent.h/.cpp` — modifié — `BasculerOutilEnMain()`.
- `Evidence/EvidenceComponent.h/.cpp` — modifié — `EstNonRevelee`, `PeutEtreReveleeParUV`, `DefinirSousLampeUV`, et un paramètre `bAvecLampeUV` pour la police.
- `Evidence/EvidenceTypes.h` — modifié — commentaires seulement.
- `PreuveNettoyable.h/.cpp` — modifié — une seule fonction décide de l'état visible ; paramètre de matériau `Revelation`.
- `Police/Policier.h/.cpp` — modifié — lampe du policier, preuves UV vues à ses arrêts.
- `PersonnageNettoyeur.h/.cpp` — modifié — `ActionAllumerOutil` ; l'outil en main est rangé quand le joueur quitte la maison.
- `WidgetInteraction.h/.cpp` — modifié — ligne d'aide de la lampe.
- `InteractionProfileComponent.h`, `InteractionComponent.cpp` — modifiés — réglage `bRedresserEnMain`.

### 2. Implémentation du code

#### 2.1 La lampe (`AOutilLampeUV`)
Elle hérite d'`AOutil` : ramasser, ranger, lâcher et peser marchent sans rien réécrire. Elle ajoute une Spot Light et un interrupteur.

<a id="notion-spot-light"></a>
> **Notion nouvelle — Spot Light (lumière en cône)**
> Une `USpotLightComponent` éclaire comme une lampe torche. *Outer Cone Angle* est le **demi-angle** du cône : 20 donne 40° d'ouverture. Entre *Inner Cone Angle* et lui, la lumière s'affaiblit jusqu'à 0. *Attenuation Radius* est la distance au-delà de laquelle elle n'éclaire plus rien. Une lumière qui bouge doit être en mobilité **Movable**. (Ajoutée à `doc/notions.md`.)

**Un seul réglage pour la lumière et la détection.** Au `BeginPlay`, le C++ copie `DemiAngleFaisceau` dans la lumière, et `PorteeFaisceau` × 1,5 dans son *Attenuation Radius* (400 → 600 cm).

*Retouche de l'orchestrateur, 2026-12-23 :* au départ, les deux portées étaient égales. Mais Unreal affaiblit la lumière jusqu'à **zéro** à l'*Attenuation Radius* : entre 3 et 4 m, l'empreinte brillait sans rond violet visible. La marge garde le faisceau visible jusqu'à la limite de détection. Contrepartie : entre 4 et 6 m, une lueur faible éclaire sans rien trouver.

**Le faisceau part de la caméra, pas du mesh.** Le mesh est tenu 25 cm à droite et 25 cm plus bas : son faisceau ne viserait pas le centre de l'écran. `PrendreEnMain` place donc la lumière 20 cm devant les yeux, dans l'axe. Elle est assez proche pour ne pas passer à travers un mur.

**La recherche** (`ChercherPreuves`) tourne 10 fois par seconde avec une [minuterie](#notion-timer), seulement lampe allumée : pas de `Tick`. Pour chaque preuve « UV seulement » active :
1. test du [cône](#notion-produit-scalaire), de la portée et du rayon ;
2. dedans : `DefinirSousLampeUV(true)` et `MarquerDecouverte()` ;
3. sortie du faisceau : `DefinirSousLampeUV(false)`.

`bSousLampeUV` est un état passager. Il prévient l'apparence de la preuve, mais pas le registre : le score n'a pas à être recalculé.

**Le clic gauche** sert déjà à armer le lancer (`IA_Lancer`, dans le graphe). J'ai lié la même action une deuxième fois en C++, comme `ActionUtiliser` en T007 : aucun nouvel Input Action, aucun graphe. Pas de conflit : prendre un objet range l'outil en main, et `BasculerOutilEnMain` ne fait rien si un objet est tenu.

#### 2.2 Une preuve invisible… mais présente (`APreuveNettoyable`)
`MettreAJourVisibilite()` est la seule fonction qui décide :

| État | Acteur | Composants | Collision |
|---|---|---|---|
| Nettoyée | caché | — | coupée |
| UV non découverte | **non caché** | cachés | coupée |
| Sinon | visible | visibles | active |

<a id="notion-cacher-composant-acteur"></a>
> **Notion nouvelle — Cacher un acteur ou cacher ses composants**
> `SetActorHiddenInGame(true)` cache tout l'acteur et met son drapeau `IsHidden()` à vrai. `Composant->SetHiddenInGame(true, true)` cache ce composant et ses enfants, mais l'acteur reste « non caché ». À l'écran, c'est pareil. Pour le code, non : ici `IsHidden()` veut dire « cet objet n'est plus là » (nettoyé, rangé dans une housse). (Ajoutée à `doc/notions.md`.)

La police utilise `GetActeurVisible()`, qui rend `nullptr` pour un acteur caché : cacher l'acteur aurait rendu l'empreinte invisible pour elle aussi. Sans collision, la visée du joueur traverse la preuve : aucun prompt ne la trahit.

La fonction réagit à `OnEvidenceChanged`. Une preuve créée en jeu, ou qui change de type avec `DefinirTypePreuve`, suit donc la règle toute seule (utile pour T015).

**Apparence.** Si le matériau a un paramètre scalaire `Revelation`, il reçoit 1 dans le faisceau (et pour toute preuve visible à l'œil nu) ou `IntensiteMarqueUV` (0,25) hors du faisceau. Sans ce paramètre, la preuve découverte s'affiche normalement : pas joli, mais jouable.

#### 2.3 Le test de vue partagé (`LigneDeVue`)
Le policier avait déjà ce test. La lampe en est le deuxième cas concret : je l'ai déplacé dans un fichier commun au lieu de le copier. Pour les preuves visibles, le calcul est le même qu'avant.

<a id="notion-tolerance-surface"></a>
> **Notion nouvelle — Tolérance de surface dans un test de ligne de vue**
> Une empreinte est posée à plat sur un mur, parfois un demi-millimètre **dedans**. Comme elle n'a pas de collision, le rayon qui la vise touche le mur et conclut « caché ». On accepte donc un point situé juste sous la surface touchée. La profondeur se mesure perpendiculairement à la surface : c'est le [produit scalaire](#notion-produit-scalaire) entre « point − impact » et la normale. (Ajoutée à `doc/notions.md`.)

Ici : 2 cm de profondeur au plus pour chaque point visé, et 15 cm le long du rayon. Mais le second point visé est 3 cm au-dessus de la preuve : une empreinte posée à plat peut donc être trouvée jusqu'à environ **5 cm** sous un sol (défaut D1 de la QA, à corriger avant T018). L'autre face d'un mur de 20 cm reste donc cachée. La tolérance vaut 0 pour les preuves visibles.

#### 2.4 La police (D046)
`Regarder()` accepte les preuves UV seulement si `Etat == Arret`, avec `PorteeLampeUV` (500 cm) au lieu de `PorteeVision` (1500 cm). Une preuve UV rangée dans une housse n'est pas vue.

`MettreAJourLampe()` est appelée à chaque changement d'état : blanche en marche, violette à l'arrêt, éteinte hors de la ronde. Son cône et sa portée sont ceux du regard. La ronde simulée n'a pas changé : le paramètre `bAvecLampeUV` vaut faux par défaut.

#### 2.5 Le seau se redresse (`bRedresserEnMain`)
`Grab` garde l'orientation de l'objet comme **cible** du [Physics Handle](#notion-physics-handle). Si le réglage est coché, la cible devient une orientation droite ; la prise, elle, se fait avec l'orientation réelle. Le ressort redresse donc l'objet progressivement, sans saut.

<a id="notion-fquat-findbetween"></a>
> **Notion nouvelle — `FQuat` et `FindBetweenNormals` : tourner par le plus court chemin**
> Un `FRotator` décrit une orientation par trois angles, mais la même orientation peut s'écrire de plusieurs façons : un tangage de 180° se lit aussi « lacet + 180, roulis 180 ». Garder seulement le lacet peut alors faire faire un demi-tour à l'objet. Un `FQuat` (quaternion) décrit l'orientation sans cette ambiguïté. `FQuat::FindBetweenNormals(A, B)` donne la plus petite rotation qui amène la direction A sur la direction B. (Ajoutée à `doc/notions.md`.)

On cherche la plus petite rotation qui amène « le haut du seau » vers le haut du monde, puis on garde le lacet obtenu. **Cas particulier :** complètement retourné, il y a une infinité de plus courts chemins. On bascule alors autour de l'avant du seau, qui garde sa direction.

Conséquence : pour un objet très penché, le lacet final n'est pas le `Yaw` affiché avant la prise (essai : 26,6° avant, −20,3° après). C'est voulu : c'est le trajet le plus court.

### 3. Configuration
Aucune (ni `.Build.cs`, ni `.ini`). Réglages exposés :

| Où | Réglage | Défaut |
|---|---|---|
| Lampe → *Lampe UV* | *Portee Faisceau* / *Demi Angle Faisceau* / *Intervalle Detection* | 400 cm / 20° / 0,1 s |
| Lampe → *Lampe UV \| Debug* | *Afficher Debug Faisceau* | décoché |
| `BP_Policier` → *Policier \| Lampe* | *Portee Lampe UV* | 500 cm |
| `BP_Policier` → *Policier \| Lampe* | *Intensite Lampe UV* / *Intensite Lampe Marche* | 120 / 30 cd |
| `BP_Policier` → *Policier \| Lampe* | *Couleur Lampe UV* / *Couleur Lampe Marche* | violet / blanc chaud |
| Preuve → *Nettoyage \| Apparence* | *Nom Parametre Revelation* / *Intensite Marque UV* | `Revelation` / 0,25 |
| Profil d'interaction → *Interactions* | *Redresser En Main* | décoché |

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi. Celles qui restent pour `editeur-contenu` et `rendu` sont dans la fiche T014, section « Réalisation gameplay-cpp ».

### 5. Compilation et tests
**Compilation :** éditeur fermé, `Build.bat` → `Result: Succeeded`, 0 erreur, 0 avertissement.

**Essais :** jeu lancé dans un processus séparé, sans image (`-nullrhi`), à 60 images/s fixes. À la main : Play, puis les mêmes gestes avec `Nettoyeur.LampeUV` dans la console. La lampe était la classe C++ seule, sans Blueprint ni matériau UV.

| Essai (`Lvl_FirstPerson`) | Obtenu |
|---|---|
| Viser une preuve UV non découverte | la visée touche le sol derrière, aucun prompt |
| Clic gauche, lampe en main | allumée ; la preuve apparaît, `Decouverte=oui` ; score et suspicion inchangés |
| Regarder ailleurs / éteindre | reste découverte et visable, `SousLampe=non` |
| Derrière un mur / décalée de 28° / à 522 cm | non trouvée, trois fois |
| À 335 cm | trouvée |
| Empreinte 0,6 mm sous la surface d'un mur / sur l'autre face | trouvée / non trouvée |
| Preuve créée en jeu puis changée en empreinte | devient aussitôt invisible et non visable |
| Chiffon en main | lampe rangée et éteinte, « E : Nettoyer (Chiffon) », preuve nettoyée ; la lampe ne la fait pas réapparaître |
| Porter une caisse, lampe allumée | la lampe s'éteint et se range ; le clic gauche arme le lancer |
| G (lâcher) | lampe éteinte |

| Seau (réglages posés en mémoire, `BP_Seau` non modifié) | *Redresser En Main* décoché | coché |
|---|---|---|
| Couché (90°), 2 sens | reste à 94° en main, posé couché | 0,7° en main, posé debout |
| Retourné (180°), 2 sens | reste retourné | 0,7° en main, posé debout, avant conservé |
| Penché à 115° | reste à 119° | 0,7° en main, posé debout |

Le redressement prend environ 1 s.

**Police, `L_Maison`, ronde complète à vitesse 1 (69 s).** J'ai semé 220 paires de petites preuves, une visible et une UV à 25 cm, et 36 preuves UV nettoyées :
- 113 preuves UV vues, **0 en marche**, la plus loin à 477 cm (portée 500) ;
- 0 preuve nettoyée vue ;
- 100 preuves visibles vues au-delà de 550 cm : la vue normale n'a pas raccourci ;
- 4 preuves UV vues sans leur voisine : vérifié, la voisine était derrière un mur, pas elle.

**`L_Maison` sans rien faire : 47 points, et non 40.** Les preuves visibles donnent toujours 40. Les 7 points de plus viennent d'`Empreinte_TableCuisine`, vue à la lampe UV à l'arrêt du point 6. Voir §7.

**Piège rencontré :** pendant une partie, `set_editor_property` sur un acteur reconstruit ses composants. La caméra était remplacée et la lampe éclairait au mauvais endroit. Le défaut venait de mon essai, pas du jeu. La commande console `setnopec Classe Propriete Valeur` change la valeur sans reconstruire l'acteur.

**Non testé :** tout ce qui se voit (couleur, intensité, ombres, marque discrète, lampe violette du policier), le paramètre `Revelation` (aucun matériau ne l'a), le vrai Blueprint de la lampe, la touche physique de la souris, quitter la maison lampe **allumée**, une ronde dans `Lvl_FirstPerson`, une preuve UV dans une housse.

### Ajout « nouveau réticule » (demande du développeur, fait par l'orchestrateur) — 2026-12-23
**Fichiers :** `WidgetReticule.h/.cpp`. **Objectif :** remplacer le petit carré de T010 par la forme donnée en image : deux arcs, un petit cercle vide, deux pointes horizontales, quatre traits en diagonale.

**Comment.** Les proportions ont été mesurées sur l'image, puis écrites en **fraction du rayon des arcs**. Le réglage `Rayon` (64) agrandit donc tout le dessin d'un coup ; il remplace `Taille`. Le dessin est tracé deux fois : une fois plus épais en noir (contour), une fois en blanc. Le modèle est noir, mais un trait noir disparaîtrait dans une pièce sombre.

<a id="notion-slate-makelines"></a>
> **Notion nouvelle — `FSlateDrawElement::MakeLines` : tracer des lignes**
> Relie une liste de points par des traits, d'une seule épaisseur. Un **arc** est donc une suite de petits segments : chaque point vaut `centre + (cos angle, sin angle) × rayon`. Avec 24 segments, l'œil voit une courbe. Une **pointe** qui s'affine se fait avec des lignes emboîtées qui partent du même point : la plus longue est la plus fine. (Premier essai : des morceaux de plus en plus fins mis bout à bout. Le contour laissait un trou à chaque raccord, et la pointe sortait en pointillés.) (Ajoutée à `doc/notions.md`.)

**Équivalent manuel :** aucun élément dans un Concepteur. Pour changer la taille ou la couleur sans C++, créer un Widget Blueprint enfant de `WidgetReticule` et le choisir dans *Classe Widget Reticule* du personnage.

### 6. Git
Aucun commit (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
1. **À décider : `L_Maison` passe de 40 à 47 points.** La règle 3 de la fiche et le critère « toujours 40 points » se contredisent, car une empreinte UV est déjà placée dans la cuisine. Elle est désormais invisible, et ce niveau n'a pas de lampe : le joueur perd 7 points sur un seuil de 13 sans pouvoir l'éviter. Je n'ai rien contourné dans le code.
2. Tant que `ActionAllumerOutil` n'est pas réglée, le journal affiche l'avertissement « une ou plusieurs actions d'outils ne sont pas renseignees ».
3. Une preuve **sans type**, ou dont la liste *Outils Compatibles* est vide, accepte n'importe quel outil, donc aussi la lampe (`ComposantNettoyage`, hors de la fiche). Les empreintes demandent le chiffon : elles ne sont pas concernées.

---

## T013 — Ajustements du Sprint 1 — 2026-12-22

**Objectif :** score de la police en points, housse ouverte qui fuit et perd son contenu quand on la malmène, dépôts fiables (N2, N3), corps tiré au-dessus de la housse (N4), plus de « Tirer » sur un corps cloué.
**Étape du GDD :** §5.5, §5.6, §9.4 ; décisions D025, D029, D030, D034, D037, D043.
**Branche :** `tache/T013-ajustements` (pas de commit : l'orchestrateur commite).

### 1. Fichiers créés / modifiés
Aucun fichier créé. Tous les chemins sont sous `Source/Nettoyeur/`.
- `Evidence/EvidenceSubsystem.h/.cpp` — `GetScoreVuParPolice()` (%) devient `GetSuspicion()` (points).
- `Evidence/EvidenceComponent.h/.cpp` — commentaires seulement.
- `Mission/MissionDataAsset.h` — `SeuilReussite` (25 %) devient `SeuilSuspicion` (13 points).
- `Mission/MissionTypes.h`, `Mission/MissionSubsystem.cpp` — `FResultatMission::Suspicion` et `SeuilSuspicion`, journaux et commandes en points.
- `Mission/WidgetResultat.h/.cpp` — verdict et bilan en points.
- `Mission/WidgetTableauObjectifs.h/.cpp` — nouvelle ligne « Suspicion maximale : 13 points » (`FormatSeuil`).
- `Mission/ComposantDepot.h/.cpp` — écoute la prise et le lâcher du joueur (N2, N3) ; `MontrerActeur`, l'inverse de `CacherActeur`.
- `Corps/ComposantSaignement.h/.cpp` — `bActifAuDepart` et `Reprendre()`.
- `Corps/Housse.h/.cpp` — fuite, secousses, sortie d'un élément, passage du corps (N4).
- `WidgetInteraction.h/.cpp` — pas de ligne Pull sur un corps cloué.
- `Police/Policier.cpp` — **hors de la liste de la fiche** : une ligne de journal de la commande de ronde affichait le score de la police en % et appelait la fonction renommée.

### 2. Implémentation du code

#### 2.1 Suspicion en points (D043)
`GetSuspicion()` additionne `GetContributionVueParPolice()` (gravité × intensité au moment de la vue, 0 si la preuve n'est pas vue) et ne divise plus. Une preuve non vue ne peut donc plus rien changer. Le score de **détection** (%) garde sa formule.

**Pourquoi un nouveau nom pour le seuil ?** Voir la notion ci-dessous. `DA_Mission_Maison` n'enregistrait d'ailleurs pas `SeuilReussite` (il était égal au défaut du C++) : il lit maintenant 13 sans aucun geste dans l'éditeur.

<a id="notion-renommer-uproperty"></a>
> **Notion nouvelle — Renommer une `UPROPERTY` déjà enregistrée dans un asset**
> Un asset enregistre ses propriétés **par leur nom**, et seulement celles qui diffèrent de la valeur par défaut. Si tu renommes la variable en C++, l'ancienne valeur n'est plus reconnue : elle est ignorée et la nouvelle variable prend son défaut. C'est un piège quand on veut garder les réglages (il faut alors une redirection `CoreRedirects` dans `DefaultEngine.ini`). Ici c'est voulu : un 25 qui voulait dire « 25 % » ne doit pas être relu comme « 25 points ». (Ajoutée à `doc/notions.md`.)

**Écran de résultat.** Les arguments `{Score}` et `{Seuil}` reçoivent maintenant le **nombre**, plus un texte déjà mis en forme : « 17 » s'écrit sans décimale, « 3,5 » en garde une.

<a id="notion-ftext-plural"></a>
> **Notion nouvelle — Pluriel dans un `FText` (`|plural`)**
> `"{Score} {Score}|plural(one=point,other=points)"` : le premier `{Score}` écrit le nombre, le second choisit le **mot** selon ce nombre et la langue. Il faut passer un nombre à l'argument, pas un texte. (Ajoutée à `doc/notions.md`.)

**Tableau des objectifs.** Il ne parlait pas du score. La ligne ajoutée lit le seuil dans le Data Asset : elle ne peut pas contredire la vraie règle.

#### 2.2 N2 et N3 — le même défaut dans `UComposantDepot`
**Cause de N2.** Le dépôt ne surveillait un objet tenu que s'il était **entré** tenu : tout partait de `OnComponentBeginOverlap`. Un objet déjà dans la zone et repris sur place n'envoie aucun nouvel événement d'entrée, donc le lâcher ne réveillait personne.

**Cause de N3 (la plus probable).** Le même défaut donne exactement le symptôme de la QA. Essai à 9 images/s ; pour la colonne « Ancien code », j'ai neutralisé provisoirement la nouvelle fonction `GererTenue`, puis je l'ai remise :

| Jambe lancée par F3, 9 images/s | Ancien code | Nouveau code |
|---|---|---|
| Posée dans la zone, **reprise sur place**, puis lancée | 3 lancers sur 3 sans aucun événement, retombée à y ≈ 1988, au-delà de la zone | 3 sur 3 détectés |
| Tenue à l'intérieur, lancée à travers la zone | 3 sur 3 détectés | 3 sur 3 détectés |

L'idée « l'objet saute par-dessus la zone entre deux images » ne tient pas : le moteur limite un pas de physique à 1/30 s (`MaxPhysicsDeltaTime`), soit 50 cm à 1500 cm/s, et la zone fait 300 cm. Ce qui reste incertain : le rapport de la QA dit qu'une jambe a été posée dans la zone et qu'une jambe a été lancée, mais pas dans quel ordre. Je ne peux donc pas prouver que son lancer partait d'une reprise sur place.

**Correction.** Le dépôt s'abonne à `OnHoldChanged` du joueur (`EcouterJoueur`) :
- **prise** : ce qui est tenu et déjà dans le volume entre dans `ObjetsTenus` ;
- **lâcher ou lancer** : ce qui est dans le volume à cet instant est mis dans `EntreesAExaminer`, sans attendre la minuterie de 0,2 s (en 0,2 s, un objet à 1500 cm/s fait 300 cm).

L'examen reste **différé** ([`SetTimerForNextTick`](#notion-timer)) : `OnHoldChanged` part avant que `ReleaseGrab` donne sa vitesse à l'objet lancé. Conséquence voulue : un objet lancé depuis la zone est déposé, même lancé vers la maison.

#### 2.3 N4 — le corps poussait la housse
**Cause.** Le corps (70 kg) et la housse (5 kg) sont deux objets physiques qui se bloquent (canal *PhysicsBody*). Tant que R est maintenu, le corps est « porté », donc pas rangé : il poussait la housse devant lui.

**Correction.** Quand un corps non cloué entre dans `ZoneDepot` d'une housse **ouverte**, la housse passe en *Ignore* sur *PhysicsBody* (`MettreAJourPassageCorps`). `ZoneDepot` dépasse la housse de 15 à 20 cm : le réglage change avant le contact. Le sol et les murs (*WorldStatic*) la portent toujours. Elle redevient *Block* quand le corps sort ou est rangé. Si on la ferme avec un corps dessus, on attend qu'il sorte : sinon la physique séparerait violemment deux objets imbriqués.

#### 2.4 Housse portée ouverte
`MettreAJourPort()` calcule une seule condition, `bPortMaladroit` = **ouverte + non vide + portée**. Elle est recalculée à chaque événement (prise, lâcher, ouverture, fermeture, rangement, sortie) et allume ou éteint tout le reste.

**La fuite** est un `UComposantSaignement` de plus (`Fuite`), éteint au départ (`bActifAuDepart = false`). `Reprendre()` le relance depuis la position actuelle sans remettre à zéro le nombre de taches : ouvrir et fermer ne contourne pas le plafond. Le type de sang vient du premier élément rangé qui en a un : rien à régler dans `BP_Housse`.

**Les secousses** : deux mesures, dans un [Tick allumé à la demande](#notion-tick-a-la-demande).
- **Balancement** = vitesse à laquelle le joueur **tourne le regard**, mesurée sur 0,1 s. La housse est tenue au bout du regard ; dans le repère du joueur, seul ce mouvement la balance. Marcher, démarrer et s'arrêter net donnent 0, la molette aussi. J'ai écarté « vitesse de la housse moins vitesse du joueur » : un arrêt net depuis 600 cm/s donne alors un grand écart sans aucune maladresse.
- **Choc** = vitesse d'**approche** du décor, c'est-à-dire la part de la vitesse perpendiculaire à la surface ([produit scalaire](#notion-produit-scalaire) avec la normale). Longer un mur donne presque 0. La vitesse est relevée par le Tick juste avant la physique, car dans l'événement le choc l'a déjà changée. L'impulsion fournie par l'événement n'est pas utilisée : elle contient aussi la poussée du Physics Handle.

<a id="notion-hit-event"></a>
> **Notion nouvelle — Événement de choc (`OnComponentHit`, *Simulation Generates Hit Events*)**
> `OnComponentHit` prévient qu'un objet en **bloque** un autre (le chevauchement, lui, prévient qu'il le traverse). Pour un objet piloté par la physique, il faut l'activer : `SetNotifyRigidBodyCollision(true)`, la case *Simulation Generates Hit Events* des Détails → *Collision*. L'événement donne l'autre composant, l'impulsion et un `FHitResult` (point et normale du contact). Il revient **à chaque pas de physique tant que les objets se touchent** : à toi de distinguer un vrai choc d'un simple appui. (Ajoutée à `doc/notions.md`.)

**La sortie** (`SortirElement`, différée hors de l'événement physique) :
1. Le dernier élément rangé sort en premier ; s'il n'a pas la place, on essaie le précédent.
2. `TrouverPlace` teste les deux côtés puis les deux bouts, puis les mêmes directions 75 cm plus loin (corrigé après la QA, voir §8) : pas de mur entre la housse et la place, et la place est libre ([test de chevauchement](#notion-overlap-test)). Aucune place : rien ne sort, l'élément ne traverse jamais un mur.
3. L'élément est détaché, montré, sa physique rallumée ; sa preuve repasse à l'emplacement *Scène* et il saigne à nouveau.
4. Il est noté dans `SortisRecemment` **avant** de retrouver sa collision : il apparaît dans la zone de dépôt, qui le proposerait tout de suite.

**Piège rencontré.** À la saisie, le ressort du Physics Handle amène la housse devant le joueur à plus de 2000 cm/s. Près d'un mur, la ramasser suffisait à faire sortir un bras (choc mesuré : 2587 cm/s). D'où `DelaiApresSaisie`.

#### 2.5 Corps cloué
Le profil garde Pull, pour que R affiche toujours « Il est cloué au sol » (`OnPullRefuse`). Le prompt saute seulement cette ligne tant que `EstCloue()` est vrai ; elle revient au décrochage, car l'appui sur E rafraîchit déjà le prompt.

### 3. Configuration
Réglages nouveaux, tous modifiables dans l'éditeur :

| Où | Réglage | Défaut | Rôle |
|---|---|---|---|
| `DA_Mission_*` → *Mission / Regles* | `SeuilSuspicion` | 13 points | remplace `SeuilReussite` = 25 % |
| `BP_Housse` → *Housse / Secousse* | `VitesseChocSecousse` | 250 cm/s | mur pris de face avec un corps de 70 kg : environ 350 |
| | `VitesseBalancementSecousse` | 450 °/s | demi-tour en 1 s = 180 |
| | `DelaiEntreSorties` | 2 s | entre deux éléments qui sortent |
| | `DelaiApresSaisie` | 0,5 s | rien ne sort juste après la prise |
| | `DelaiAvantRerangement` | 1,5 s | l'élément sorti n'est pas ravalé |
| `BP_Housse` → composant `Fuite` | `DistanceEntreTaches`, `MaxTachesCreees` | 150 cm, 20 | comme le corps |
| `WBP_Tableau` → *Tableau* | `FormatSeuil` | « Suspicion maximale : … » | vide = pas de ligne |

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune étape obligatoire. Les `.uasset` ont été lus sans être modifiés : ni `WBP_Resultat` ni `WBP_Tableau` ne surchargent les textes du C++, et `DA_Mission_Maison` ne contient aucun texte en %.

Pour changer le seuil : **Content Browser** → `Content/Nettoyeur/Mission` → double-clic sur `DA_Mission_Maison` → **Détails (Details)** → *Mission* → *Regles* → **Seuil Suspicion** → `Ctrl+S`.

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
- **Compilation :** éditeur fermé, `Build.bat` depuis PowerShell → `Result: Succeeded`, 0 erreur, 0 avertissement.
- **Essais :** le jeu lancé **sans rendu** en ligne de commande (`UnrealEditor-Cmd … L_Maison -game -nullrhi`), avec un script Python jetable, hors du dépôt, qui appelle `Pull`, `Grab`, `ReleaseGrab`, tourne le regard et fait marcher le personnage. À la main, c'est la procédure de la fiche.

| Essai | Obtenu |
|---|---|
| S'échapper sans rien faire (`L_Maison`) | `ECHEC`, suspicion **40,00** (seuil 13,00), 11 vues, 2 restantes |
| Corps tiré sur la housse ouverte | housse déplacée de **0 cm**, corps rangé au relâcher |
| Housse ouverte portée à 586 cm/s, départs et arrêts nets, virage à 180 °/s | elle fuit, rien ne sort |
| 6 crans de molette | rien ne sort |
| Mur pris de face | choc 408 cm/s, un élément sort ; appui prolongé ensuite : rien. *Un seul cas essayé : la QA a montré que les autres échouaient (Q1, §8)* |
| Regard tourné à 600 °/s, 3 fois | un élément par secousse, le corps en dernier ; aucun ravalé aussitôt |
| Jambe, puis housse ouverte, reprises et relâchées dans la zone | réexaminées à chaque fois |
| Corps cloué (`Lvl_FirstPerson`) | « Il faut un pied-de-biche » seul ; après décrochage : « R (maintenir) : Tirer » |

Aucun Warning ni Error des journaux du jeu dans les deux essais contrôlés (`L_Maison` et `Lvl_FirstPerson`).

### 6. Git
Aucun commit (fait par l'orchestrateur).

### 7. Résultat et points ouverts
- **Pas testé :** le rendu (écran de résultat, place de la nouvelle ligne sur le tableau), la souris réelle, le scénario de réussite à 13 points ou moins, l'arrestation, la fuite de l'extérieur avec la housse.
- **`VitesseBalancementSecousse`** est à régler à la main par le développeur : la vitesse du regard dépend de sa souris.
- **Limite :** la vitesse de marche n'est recalculée qu'à la prise et au lâcher (`UInventaireComponent`, hors périmètre). Un élément qui sort n'allège le joueur qu'à la prise suivante.
- **Équilibrage (T019) :** la fuite crée des preuves de gravité 2. Porter la housse ouverte sur 10 m coûte environ 12 points si la police voit tout.
- **T016 :** `MontrerActeur`, `TrouverPlace` et `SortisRecemment` pourront servir aux contenants génériques. Rien n'a été généralisé ici.

### 8. Correction Q1 (retour de QA, 2026-12-22)
**Défaut.** Avec un bras ou une jambe dans la housse ouverte, un choc de face contre un mur était détecté (573 cm/s), mais rien ne sortait : « pas de place autour ».

**Cause, confirmée par une trace provisoire dans `TrouverPlace` (retirée ensuite).** L'objet tenu suit la main avec du retard, d'autant plus que le joueur va vite. Contre un mur, le centre de la housse finit **dans** la capsule du joueur (20 à 31 cm de son axe, pour 34 cm de rayon). Le rayon qui cherche un mur partait donc de l'intérieur du joueur et le touchait toujours : les quatre côtés étaient refusés. Pourtant, avec un bras ou une jambe, la trace montrait à chaque fois au moins une place libre. Avec un corps, le joueur marche moins vite et reste plus loin : le défaut se voyait rarement.

**Correction, dans `Corps/Housse.cpp` seulement.** Deux questions, deux jeux de paramètres :
- **le trajet** (y a-t-il un mur entre la housse et la place ?) ignore le joueur ;
- **la place** (est-elle libre ?) ne l'ignore toujours pas. Sinon l'élément apparaîtrait dans sa capsule et la physique les séparerait violemment.

Si les quatre côtés sont pris (un corps dans un angle de pièce), les mêmes directions sont essayées `ReculSortie` = 75 cm plus loin : l'élément tombe alors au-delà du joueur. Le trajet est vérifié jusque-là, il ne peut pas traverser un mur.

**Pourquoi ne pas ignorer le joueur partout ?** C'était plus court, mais la place du côté du joueur aurait été acceptée. La trace montre qu'elle est prise par lui dans la plupart des chocs de face.

**Essais** (sans rendu, touches injectées, pas fixe de 1/60 s, `L_Maison`) : 4 contenus × 8 situations (mur de face avec la housse à 0, 45 et 90°, angle de pièce, mur ouest, mur longé).

| Contenu | Avant | Après |
|---|---|---|
| 1 bras | 2 sorties sur 8 | 8 sur 8 |
| 1 jambe | 2 sur 8 | 8 sur 8 |
| 2 bras | 2 sur 8 | 8 sur 8 (un seul bras à la fois) |
| corps | 5 sur 8 | 7 sur 8 |

- Le huitième essai du corps est normal : en diagonale dans l'angle, aucun choc n'atteint 250 cm/s, donc il n'y a pas de secousse.
- Après chaque sortie, l'élément est dans la pièce et visible depuis le joueur. Le joueur n'est ni projeté (jamais plus vite que sa marche ou sa chute, 25 cm de déplacement au plus) ni coincé : il repart à chaque fois.
- Script de la QA (`O.py`) : les 6 contenus perdent un élément, dont les 3 qui échouaient.
- Marche, 24 crans de molette et virages de 90° en 0,8 s, avec 1, 2 puis 3 éléments : rien ne sort.
- Compilation : `Succeeded`, 0 erreur, 0 avertissement.

**Reste connu.** Si vraiment aucune place n'existe, rien ne sort et le délai de 2 s court quand même : c'est voulu, sinon le journal se répéterait à chaque contact.

### 9. Correction Q4 : jamais dehors (retour de QA, 2026-12-22)
**Défaut.** Près d'une fenêtre ouverte, une secousse pouvait faire tomber le corps dehors, où la police ne le voit plus. `TrouverPlace` ne cherchait que des obstacles, et une ouverture est libre.

**Règle (orchestrateur).** Un élément qui sort d'une secousse reste dans la maison. Une place dehors, sur un rebord ou dans une porte extérieure est refusée et on essaie la suivante. Si aucune ne convient, rien ne sort.

**Correction, dans `Corps/Housse.cpp`.** Chaque fenêtre et chaque porte extérieure de `L_Maison` a déjà sa `AZoneDehors`, qui commence à 30 cm de la pièce (20 cm de mur, puis 10 cm). La fonction `EstPlaceDehors` refuse une place dans deux cas :
1. **L'élément élargi de 25 cm (`MargeDehors`) touche une zone.** La marge couvre l'épaisseur du mur, donc le rebord et le seuil. Elle s'arrête 5 cm avant la face intérieure du mur : un élément posé contre un mur plein n'est pas refusé.
2. **La ligne joueur → place, prolongée de 1 m (`MargePoussee`), traverse une zone.** Cela écarte une place au-delà de la zone, et une place juste devant une porte ouverte.

**Pourquoi le prolongement de 1 m ?** Sans lui, un essai a échoué : à 15 images/s, le bras sortait bien dans l'entrée, mais entre la housse et la porte. Le joueur avançait encore, et la housse le poussait dehors.

**Pourquoi pas un test de hauteur du sol ?** Il aurait écarté le rebord, mais aussi les tables et le canapé, et il n'aurait rien vu à une porte, où le sol est au même niveau. Les zones répondent aux deux cas.

**La housse déjà dehors.** Le joueur ne peut pas sortir (bloqueurs aux ouvertures), mais la housse tenue peut dépasser : son centre va jusqu'à 90 cm derrière le mur. La ligne part donc du **joueur**, pas de la housse : une place dans la pièce reste acceptée, une place dehors est refusée. Si un jour le joueur se tient lui-même dans une zone Dehors, toutes les places seront refusées et rien ne sortira.

**Essais** (sans rendu, touches injectées, `L_Maison`) :

| Essai | Résultat |
|---|---|
| Bras, jambe, corps × 4 fenêtres et 2 portes extérieures (de face, coup sec) × 60, 30 et 15 images/s : 261 cas | **0 dehors, 0 sur un rebord** ; 197 sorties dans la maison, 59 sans sortie, 5 éléments sortis avant le geste |
| Housse tenue à travers l'ouverture, puis coup sec (60 et 15 images/s) : 60 cas | **0 dehors** ; 59 sorties dans la maison, 1 sans sortie |
| Q1 rejoué : mur, angle, mur longé | inchangé : 8, 8, 8 et 7 sur 8 |
| Banc de la QA (coin, passage de l'armoire, portes intérieures, couloir) | mêmes résultats qu'avant ; les 4 fenêtres, qui échouaient, passent |

- Sur les 59 cas sans sortie, 52 n'ont pas eu de secousse (la housse passe en longueur dans l'ouverture sans rien toucher) et 7 ont donné « pas de place autour ».
- Compilation : `Succeeded`, 0 erreur, 0 avertissement.

**À retenir pour les prochains niveaux.** La règle repose sur les zones : une ouverture vers l'extérieur sans `ZoneDehors` juste derrière ne serait pas protégée.

**Hors de cette correction.** Un élément déjà au sol que le joueur pousse plus tard par une porte ouverte, et les objets lancés volontairement.

---

## T011 — D038 champ de vision visible, D039 fuite en 3e personne — 2026-12-13

**Objectif :**
- **D038** : pendant la ronde, la zone que voit chaque policier est **dessinée au sol** (translucide), coupée par les murs et les meubles, et suit son regard (balayage compris). Rien avant ni après la ronde. Doit marcher dans un exécutable Shipping (pas de `DrawDebug`).
- **D039** : **S'échapper** (pendant le nettoyage ou pendant la ronde) dans un niveau avec policiers : le personnage quitte la maison (caché, sans collision, sans touches, ce qu'il porte est **emporté**), la **vraie ronde** se joue, vue **en troisième personne** derrière le premier policier, jusqu'à l'écran de résultat (`Echappe`). Seules les preuves réellement touchées par les rayons comptent. Niveau sans policier : ronde simulée comme avant.

**Étape du GDD :** §9 (inspection) ; décisions D031–D033, D038, D039 (et D026 / D028 pour « emporté »).
**Branche :** `tache/T011-maison` (pas de commit : l'orchestrateur commite).

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Nettoyeur.Build.cs` — **modifié** : dépendance privée vers le module `ProceduralMeshComponent`.
- `Nettoyeur.uproject` — **modifié** : le plugin `ProceduralMeshComponent` est déclaré `Enabled: true` (il l'était déjà par défaut ; voir §3).
- `Source/Nettoyeur/Police/Policier.h` / `.cpp` — **modifiés** :
  - 3 composants nouveaux : `ChampVision` (`UProceduralMeshComponent`), `BrasCamera` (`USpringArmComponent`), `CameraSuivi` (`UCameraComponent`) ;
  - 7 `UPROPERTY` nouvelles (catégories *Policier | Champ de vision* et *Policier | Camera*) ;
  - `SuivreAvecCamera` (nouvelle `UFUNCTION`) ; `DemarrerChampVision`, `ArreterChampVision`, `MettreAJourChampVision` (privées) ;
  - `Regarder` ignore les preuves emportées et le joueur échappé ; `LoguerEtat` affiche l'état du champ de vision.
- `Source/Nettoyeur/Mission/MissionSubsystem.h` / `.cpp` — **modifiés** : `Echapper`, `LancerRonde`, `SignalerArrestation`, `CalculerResultat`, `LoguerEtat` ; nouveaux `EstJoueurEchappe` (`UFUNCTION`), `EstPreuveEmportee`, `FaireQuitterMaison`, membres `bJoueurEchappe` et `PreuvesEmportees` ; texte d'aide de `Nettoyeur.Mission.Echapper`.
- `Source/Nettoyeur/PersonnageNettoyeur.h` / `.cpp` — **modifiés** : nouvelle `UFUNCTION` `QuitterMaison()`.
- `Source/Nettoyeur/InteractionComponent.h` / `.cpp` — **modifiés** : nouvelle `UFUNCTION` `DesactiverVisee()`.
- **Pourquoi aussi le personnage et la visée** (hors `Police/` et `Mission/`) : cacher le réticule et la ceinture, couper les touches et le mouvement sont des affaires du personnage (il crée ces widgets) ; vider la cible visée (pour cacher le prompt) n'est possible que dans `UInteractionComponent` (`SetCurrentFocus` est privée). Une fonction publique de plus dans chacun, rien d'autre ne change.
- **Non modifiés :** la marche, le regard (cône, rayons, arrestation), `ACheminRonde`, la zone Dehors, la housse, le bilan hors fuite, l'écran de résultat, aucun asset.

### 2. Implémentation du code

#### 2.1 D038 — le champ de vision au sol (`Policier.cpp`)
**Idée.** On ne peut pas « peindre » le cône de vision tel quel : il traverserait les murs. On fait comme les jeux d'infiltration : un **éventail de rayons** horizontaux part des yeux ; chaque rayon s'arrête au premier obstacle ; on relie les bouts des rayons à la pointe de l'éventail par des **triangles** posés au sol. La forme obtenue est exactement la zone « libre » vue depuis les yeux, coupée aux murs.

<a id="notion-eventail-rayons"></a>
> **Notion nouvelle — Éventail de rayons (champ de vision coupé par les obstacles)**
> On répartit N directions à angles égaux entre −demi-angle et +demi-angle autour du regard. Pour chaque direction, un [Line Trace](#notion-line-trace-sweep) de la portée maximale ; la distance utile est celle de l'impact (`Impact.Distance`) ou la portée s'il n'y a rien. Les N bouts + la pointe forment un polygone en éventail. Plus N est grand, plus le contour suit finement les coins (32 rayons sur 90° = un rayon tous les 2,9°). Coût : N rayons à chaque recalcul (32 × 10 par seconde = 320 rayons/s, négligeable). (Ajoutée à `doc/notions.md`.)

**Le composant.** `ChampVision` est un `UProceduralMeshComponent`, un composant de rendu dont on fournit soi-même les sommets et les triangles en C++.

<a id="notion-procedural-mesh"></a>
> **Notion nouvelle — Maillage procédural (`UProceduralMeshComponent`) : sommets, triangles, ordre des sommets**
> Un maillage, c'est une liste de **sommets** (positions `FVector`) et une liste de **triangles**, chacun donné par **trois indices** de sommets (`TArray<int32>`, 3 entrées par triangle). On peut y ajouter une **normale** par sommet (direction « dehors » de la surface, ici `FVector::UpVector`) et des **UV** (coordonnées de texture, `FVector2D`).
> - `CreateMeshSection_LinearColor(Section, Sommets, Triangles, Normales, UV, Couleurs, Tangentes, bCollision)` crée (ou remplace) une **section** (un morceau du maillage, avec son propre matériau, `SetMaterial(Section, …)`). `bCollision = false` : pas de collision à calculer.
> - `UpdateMeshSection_LinearColor(...)` déplace seulement les sommets d'une section existante, **même nombre de sommets**, triangles inchangés : moins coûteux, bon pour une forme recalculée souvent.
> - **Ordre des sommets d'un triangle** : il décide quelle face est la face **avant** (seule dessinée si le matériau n'est pas *Two Sided*). Pour le moteur, le dessus d'une boîte (`UKismetProceduralMeshLibrary::GenerateBoxMesh`, source du plugin) est donné dans un ordre tel que `(B − A) × (C − A)` (produit vectoriel) pointe vers le **bas**. On a suivi le même ordre.
> - Le plugin **ProceduralMeshComponent** fournit ce composant : il faut son module dans le `.Build.cs` (voir [module d'un plugin](#notion-module-plugin)). Il fonctionne dans un exécutable Shipping (ce n'est pas un outil de debug). (Ajoutée à `doc/notions.md`.)

**Où sont les sommets ?** En **coordonnées du monde** : le composant est attaché à la capsule (pour le ranger dans l'arbre des composants de `BP_Policier`) mais en [transformation absolue](#notion-transform-absolue), à l'origine, sans rotation ni échelle (`SetUsingAbsoluteLocation/Rotation/Scale(true)` + `SetRelativeTransform(Identity)`). Un sommet calculé en coordonnées du monde se dessine donc tel quel. C'est plus simple que de tout convertir dans le repère du policier, qui tourne et avance : la zone n'est pas « emportée » par le policier entre deux recalculs, c'est le recalcul (toutes les 0,1 s) qui la déplace. Décalage maximal entre deux recalculs : 15 cm à 150 cm/s, invisible (la pointe reste sous le corps, rayon 30 cm).

**`MettreAJourChampVision` pas à pas :**
1. **Origine** : la position de `PivotRegard` (les yeux, 160 cm du sol), abaissée de `AbaissementRayonsChampVision` (0 par défaut). **Direction centrale** : le seul **lacet** de `PivotRegard` (gauche / droite, balayage des arrêts compris). L'inclinaison de 15° vers le bas est ignorée : les rayons restent horizontaux.
2. **Hauteur de la zone** : bas de la capsule (`GetActorLocation().Z − GetScaledCapsuleHalfHeight()`, le policier est posé au sol) + `HauteurChampVisionAuSol` (2 cm, pour ne pas [scintiller avec le sol](editeur-contenu.md#notion-z-fighting)).
3. **Rayons** : `NombreRayonsChampVision` (32) directions `FRotator(0, Lacet + Angle, 0).Vector()`, angle de −`DemiAngleVision` à +`DemiAngleVision` (`FMath::Lerp`), longueur `PorteeVision` (15 m) : **les mêmes réglages que le vrai regard** (un seul endroit à changer). Canal **Visibility**, seul le policier est ignoré — exactement comme `VoitActeur` : un mur, un meuble, un objet (même déplaçable) ou le joueur coupent la zone là où ils coupent le regard. Les murs invisibles « Pawn seulement » ne la coupent pas (ils ignorent Visibility), comme pour le regard.
4. **Sommets** : sommet 0 = pointe (sous les yeux), sommets 1..N = bouts des rayons, tous ramenés à la hauteur de la zone. **UV** : U = position dans l'éventail (0 à gauche, 1 à droite), V = distance / portée (0 à la pointe) : le matériau peut s'estomper avec la distance s'il le veut (facultatif).
5. **Triangles** : `(0, i+1, i)` pour i = 1..N−1 → 31 triangles (voir l'ordre des sommets ci-dessus). Normales : toutes vers le haut.
6. **Création ou mise à jour** : si le nombre de sommets n'a pas changé depuis la fois précédente (`NombreSommetsChampVision`), `UpdateMeshSection_LinearColor` ; sinon (premier calcul, ou `NombreRayonsChampVision` changé) `CreateMeshSection_LinearColor`. Les tableaux sont des membres (`SommetsChampVision`…) vidés par `Reset` : pas d'allocation dix fois par seconde.

**Quand c'est visible.**
- `BeginPlay` : caché (`SetVisibility(false)`), et le policier lui-même est caché jusqu'à la ronde.
- `DemarrerRonde` → `DemarrerChampVision` : si `bAfficherChampVision` et `MateriauChampVision` sont remplis, matériau posé, premier calcul, visible, puis une [minuterie](#notion-timer) qui se répète toutes les `IntervalleChampVision` (0,1 s). **Pas de Tick en plus** : 10 calculs par seconde suffisent, et le Tick de marche ne tourne pas dans tous les états. Sans matériau : un message *Display* (« aucun MateriauChampVision… »), rien n'est dessiné, la ronde marche (pas de Warning : ce n'est pas une erreur de jeu).
- `ArreterRonde` (fin du chemin, arrestation, fin de mission, `EndPlay`) → `ArreterChampVision` : minuterie coupée, caché. Sur l'écran de résultat, la zone n'existe donc plus.

**Réglages du composant** (constructeur) : profil *NoCollision*, pas d'événements de chevauchement, pas d'effet sur la navigation, **pas d'ombre** (`SetCastShadow(false)`), ne reçoit pas les decals (les taches de sang ne se projettent pas dessus).

**Limite connue (voulue par la règle « rayons horizontaux depuis les yeux »)** : à 160 cm, seuls les meubles **plus hauts que les yeux** (armoire, colonne, murs) coupent la zone ; un canapé ou une table ne la coupent pas. C'est cohérent pour le joueur (sa tête, à 160 cm, serait vue au-dessus d'un canapé), mais une preuve **au sol** derrière un canapé peut être dans la zone dessinée sans être vue. Le réglage `AbaissementRayonsChampVision` (ex. 100 cm) fait couper la zone par les meubles bas : à décider en jeu par le développeur.

#### 2.2 D039 — la caméra du policier (`Policier.cpp`)
<a id="notion-spring-arm"></a>
> **Notion nouvelle — Spring Arm (bras de caméra) et caméra en troisième personne**
> `USpringArmComponent` est un « bras » : son bout (la *socket* `USpringArmComponent::SocketName`) se trouve à `TargetArmLength` cm **derrière** son origine, dans la direction de sa rotation. On attache une `UCameraComponent` à ce bout. Avec `bDoCollisionTest = true`, il fait glisser à chaque image une petite sphère (`ProbeSize`, canal `ProbeChannel` = *Camera*) de son origine vers la caméra : si un mur coupe le trajet, la caméra se place **devant** le mur au lieu de passer derrière (sinon on verrait l'extérieur de la maison). Le propriétaire (le policier) est ignoré. `bEnableCameraLag` / `CameraLagSpeed` et `bEnableCameraRotationLag` / `CameraRotationLagSpeed` font suivre la caméra avec un léger retard (mouvement adouci). `bUsePawnControlRotation = false` : le bras suit la rotation de l'acteur, pas celle d'une souris. (Ajoutée à `doc/notions.md`.)

Réglages (modifiables dans `BP_Policier`, composant `BrasCamera`, *Détails*) :
- attaché à la **capsule**, pas à la tête : il suit la marche et les demi-tours, pas le balayage du regard (sinon la caméra tournerait de ±60° à chaque arrêt) ;
- origine à **+60 cm** du centre (150 cm du sol), rotation **−20°** (plonge vers le policier), longueur **320 cm** → caméra ≈ 3 m derrière et ≈ 2,6 m au-dessus du sol, sous le plafond de 3 m ;
- collision : sphère de **12 cm**, canal *Camera* ; retard : position 8, rotation 5.

<a id="notion-view-target"></a>
> **Notion nouvelle — Cible de vue (`SetViewTarget`, `SetViewTargetWithBlend`)**
> L'image vient du **gestionnaire de caméra** du `PlayerController` (`APlayerCameraManager`), qui filme sa **cible de vue** (*view target*) : par défaut le pion possédé. `Controleur->SetViewTargetWithBlend(Acteur, Duree, VTBlend_Cubic)` change cette cible : le gestionnaire cherche alors une **caméra active** sur cet acteur et filme par elle, avec un **fondu** de `Duree` secondes (cubique : départ et arrivée doux). Le contrôleur **garde** son pion : seule l'image change. Attention : `GetPlayerViewPoint` (utilisé par la visée) rend désormais le point de vue de la nouvelle caméra. (Ajoutée à `doc/notions.md`.)

`SuivreAvecCamera(Controleur)` fait exactement cela, avec `DureeTransitionCamera` (1 s). La mission l'appelle sur le **premier** policier en route (pas de changement de policier ensuite, comme demandé).

#### 2.3 D039 — S'échapper (`MissionSubsystem.cpp`)
**Nouveau chemin :**
```
Echapper()  phase Nettoyage -> RaisonFin = Echappe, chrono arrete, LancerRonde()
            phase Ronde     -> deja parti ? rien. Sinon RaisonFin = Echappe et, s'il y a
                               des policiers en route, FaireQuitterMaison() (ils continuent)
LancerRonde()  phase Ronde ; TOUS les policiers prets partent (avant : seulement si le joueur
               ne s'etait pas echappe) ; s'il y en a ET que le joueur s'echappe ->
               FaireQuitterMaison() ; s'il n'y en a aucun -> SimulerRonde() + TerminerRonde()
               (chemin T007 inchange, joueur echappe ou non)
```
`SimulerRonde` ne sert donc plus que dans un niveau **sans policier prêt**. Le cas « s'échapper pendant la ronde sans aucun policier en route » ne devrait pas exister (la ronde se termine quand le dernier policier finit) ; il garde l'ancien comportement par sécurité.

**`FaireQuitterMaison()`** (privée), dans l'ordre :
1. `bJoueurEchappe = true` ; la vue passe sur le premier policier en route (`SuivreAvecCamera`), même s'il n'y a pas de personnage.
2. **Liste de ce que le joueur porte**, *avant* de lâcher quoi que ce soit — la même règle que `EstPorteParJoueur` (D028), sous forme de liste :
   - `Joueur->GetAttachedActors(Liste, true, true)` : les acteurs attachés au joueur **et ceux attachés à eux** (le dernier `true` = récursif) : outils de la ceinture et en main ;
   - l'objet tenu par le Physics Handle (`GrabbedComponent->GetOwner()`, Grab ou Pull) et ce qui lui est attaché (contenu de la housse).
3. **Preuves emportées** : les `UEvidenceComponent` de ces acteurs ([`TInlineComponentArray`](#notion-cacher-detruire)), rangés dans `PreuvesEmportees` ([pointeurs faibles](#notion-tweakobjectptr)). **Pourquoi une liste figée ?** Juste après, le personnage lâche l'objet tenu : `EstPorteParJoueur` ne le dirait plus « porté », et le bilan le compterait « restant ». La liste garde la vérité du moment du départ.
4. **Le personnage part** : `APersonnageNettoyeur::QuitterMaison()` (§2.4). Pour un autre pion (niveau de test), le minimum : touches coupées, sans collision, caché.
5. **Ce qu'il emporte disparaît avec lui** : pour chaque acteur de la liste, physique coupée sur la racine (`SetSimulatePhysics(false)`), collision coupée, caché — voir [cacher plutôt que détruire](#notion-cacher-detruire). Sans collision, un objet qui simule encore tomberait sous le sol jusqu'à la limite basse du monde, serait **détruit** et sortirait du bilan. Caché et sans collision, il n'est ni vu (`GetActeurVisible` rend `nullptr` pour un acteur caché sans parent visible), ni évacué par une zone Dehors (pas de chevauchement), ni rangé dans la housse.
6. Log : `Le joueur quitte la maison : N objet(s) emporte(s), dont M preuve(s).`

**Qui lit quoi :**
- `EstJoueurEchappe()` (`UFUNCTION BlueprintPure`) : le policier ne regarde plus le joueur ; `SignalerArrestation` est ignorée (`Arrestation ignoree : le joueur s'est echappe.`), donc même `Nettoyeur.Mission.Arreter` ne peut plus l'arrêter.
- `EstPreuveEmportee(Preuve)` : `Preuve && bJoueurEchappe && PreuvesEmportees.Contains(Preuve)` (un `TWeakObjectPtr` se compare directement à un pointeur brut). Le policier saute ces preuves (en plus de `EstPorteParJoueur`, toujours vrai pour les outils attachés).
- **Bilan** (`CalculerResultat`) : une preuve est « Emportée » si le joueur s'est échappé, qu'elle est Active, ni évacuée ni vue, et `EstPorteParJoueur(...) || EstPreuveEmportee(...)`. L'ordre exclusif Vue > Évacuée > Emportée > Restante (D028) ne change pas. Vues = seulement ce que les rayons ont touché ; Restantes = le reste laissé dans la maison (couteau caché, empreinte UV…). Le **verdict D034** reste juste : raison `Echappe`, pas `Arrete`, donc il dépend du score.
- `LoguerEtat` (commande `Nettoyeur.Mission.Etat`) ajoute la ligne `Joueur echappe (D039) : oui | Preuves emportees en partant = M`.

**Remise à zéro** : `Initialize` remet `bJoueurEchappe` et `PreuvesEmportees` à zéro (un nouveau monde = un nouveau sous-système, comme le reste).

#### 2.4 Le personnage quitte la maison (`PersonnageNettoyeur.cpp`, `InteractionComponent.cpp`)
`UInteractionComponent::DesactiverVisee()` :
1. coupe le mode lancer **puis** relâche l'objet (dans cet ordre, sinon `ReleaseGrab` le **lancerait**, D019) ;
2. vide la cible visée (`SetCurrentFocus(nullptr)` → `OnFocusChanged(nullptr)` → le prompt « E : S'échapper » disparaît) ;
3. coupe le Tick du composant : sinon `UpdateFocus` viserait depuis `GetPlayerViewPoint`… qui est maintenant la caméra du policier, et des prompts apparaîtraient selon ce que filme le policier.

`APersonnageNettoyeur::QuitterMaison()` :
1. `InteractionComponent->DesactiverVisee()` ;
2. `GetCharacterMovement()->StopMovementImmediately()` puis `DisableMovement()` ;
3. `DisableInput(Controleur)` ;
4. `SetActorEnableCollision(false)`, `SetActorHiddenInGame(true)` ;
5. réticule et ceinture `Collapsed` (vue en troisième personne). Le HUD de mission reste : en phase Ronde il affiche déjà « La police inspecte… » (`UWidgetHudMission::Rafraichir`, T010).

<a id="notion-retirer-joueur"></a>
> **Notion nouvelle — Retirer le joueur de la partie sans le détruire (`DisableMovement`, `DisableInput`, Kill Z)**
> - `UCharacterMovementComponent::DisableMovement()` met le mouvement en mode *None* : ni marche, ni **chute**. Indispensable si on coupe aussi la collision : sinon la gravité fait tomber le personnage à travers le sol jusqu'au **Kill Z** (altitude minimale du monde, *World Settings*), où le moteur **détruit** l'acteur — et avec lui les widgets qu'il a créés.
> - `APawn::DisableInput(Controleur)` : le pion ne reçoit plus les touches (son composant d'entrée n'est plus consulté par le contrôleur). Les liaisons C++ et celles du graphe Blueprint sont coupées ensemble. Le contrôleur, lui, continue (l'écran de résultat passe ensuite en mode « UI seulement », [voir](#notion-pause-modes-entree)).
> - Le personnage reste possédé et en mémoire : le bilan, le HUD et l'écran de résultat continuent de fonctionner. (Ajoutée à `doc/notions.md`.)

**Ce qui marche comme avant à la fin :** `Terminer` → `OnMissionTerminee` → `GererFinMission` (rien n'est tenu : le relâchement ne fait rien), écran de résultat, pause, curseur, entrées « UI seulement ». La vue reste sur le policier derrière l'écran de résultat. « Retour au menu » recharge un niveau : tout repart de zéro.

#### 2.5 Le regard du policier (`Policier.cpp`, `Regarder`)
- Preuves : on saute aussi `Mission->EstPreuveEmportee(Preuve)`.
- Joueur : `if (!Joueur || Mission->EstJoueurEchappe())` → `HeureDebutJoueurVu = −1`, on ne regarde pas. **Indispensable** : le personnage caché est toujours à sa place, sans collision ; un rayon vers lui ne toucherait rien, et `VoitActeur` considère « rien touché » comme une vue libre.
- `LoguerEtat` (`Nettoyeur.Ronde.Etat`) : `… | Champ de vision = affiche / cache`.

### 3. Configuration
- `Source/Nettoyeur/Nettoyeur.Build.cs` : `PrivateDependencyModuleNames` + `"ProceduralMeshComponent"` (avant : absent). Privée : seul `Policier.cpp` inclut `ProceduralMeshComponent.h` ; `Policier.h` n'a qu'une [déclaration anticipée](#notion-declaration-anticipee).
- `Nettoyeur.uproject`, section `Plugins` : ajout de `{ "Name": "ProceduralMeshComponent", "Enabled": true }` (avant : absent ; le plugin est `EnabledByDefault` dans le moteur, il était donc déjà actif). Pourquoi l'écrire : le code en dépend maintenant ; la ligne empêche qu'on le désactive par erreur dans *Edit → Plugins* et documente la dépendance.

<a id="notion-module-plugin"></a>
> **Notion nouvelle — Utiliser le module d'un plugin du moteur**
> Certaines classes ne sont pas dans les modules de base (Engine…) mais dans un **plugin** (ici `Engine/Plugins/Runtime/ProceduralMeshComponent`). Il faut : (1) que le plugin soit **actif** (fenêtre *Edit → Plugins*, ou section `Plugins` du `.uproject`) ; (2) ajouter **son module** aux dépendances du `.Build.cs` ([module et Build.cs](#notion-modules-build-cs)), sinon l'`#include` est introuvable ou l'édition de liens échoue. Un plugin *Runtime* est embarqué dans l'exécutable du jeu. (Ajoutée à `doc/notions.md`.)

Nouveaux réglages de `APolicier` (tous visibles dans `BP_Policier` → *Class Defaults* ou sur l'instance) :

| Catégorie | Propriété | Défaut | Bornes | Rôle |
|---|---|---|---|---|
| Policier \| Champ de vision | `MateriauChampVision` | vide | — | matériau de la zone (à remplir : `M_ChampVision`) |
| | `bAfficherChampVision` | vrai | — | faux = jamais dessinée |
| | `NombreRayonsChampVision` | 32 | 3–128 | finesse du contour |
| | `IntervalleChampVision` | 0,1 s | 0,02–1 | fréquence du recalcul |
| | `HauteurChampVisionAuSol` | 2 cm | 0,5–20 | hauteur au-dessus du sol |
| | `AbaissementRayonsChampVision` | 0 cm | 0–150 | rayons plus bas que les yeux (meubles bas) |
| Policier \| Camera | `DureeTransitionCamera` | 1 s | 0–5 | fondu vers la caméra du policier |

### 4. Étapes dans l'éditeur — procédure pour `editeur-contenu`
Le code est compilé éditeur fermé ; à la réouverture, les nouveaux composants apparaissent seuls dans `BP_Policier`.

**4.1 Créer le matériau `M_ChampVision`**
1. **Content Browser** → dossier de `BP_Policier` (ex. `Content/Nettoyeur/Police/`) → clic droit dans le vide → **Material** → nommer `M_ChampVision` → double-clic.
2. Clic sur le nœud résultat (*M_ChampVision*) → panneau **Détails** :
   - **Blend Mode** = **Translucent** ;
   - **Shading Model** = **Unlit** ;
   - **Two Sided** = coché (la zone reste visible quel que soit l'ordre des triangles) ;
   - catégorie *Translucency* : décocher **Apply Fogging** si le brouillard la ternit (facultatif).
   - Voir la notion [matériau translucide non éclairé](editeur-contenu.md#notion-translucent-unlit-usage). Si la zone s'affiche avec le matériau gris par défaut en jeu, lire le log : un drapeau *Usage* manquant y est nommé.
3. Graphe : touche **3** + clic → *Constant3Vector* couleur **jaune-orangé** (R 1, G 0,6, B 0,1) → relier à **Emissive Color**. Touche **1** + clic → *Constant* **0,25** → relier à **Opacity**.
4. Facultatif (zone qui s'estompe au loin) : *TexCoord* (UV0) → *Component Mask* (G seulement) → *OneMinus* → *Multiply* par 0,35 → **Opacity** (V = 0 à la pointe, 1 à la portée maximale).
5. **Apply** puis **Save**.

**4.2 Régler `BP_Policier`**
1. Ouvrir `BP_Policier` → **Class Defaults** → catégorie **Policier | Champ de vision** → **Materiau Champ Vision** = `M_ChampVision`. Les autres valeurs : défauts.
2. Panneau **Composants** : `BrasCamera` (enfant de `Capsule`) et `CameraSuivi` (au bout du bras) existent déjà (hérités du C++). Pour régler la caméra : sélectionner `BrasCamera` → **Détails** → *Camera* : **Target Arm Length** (320) ; *Transform* : **Location Z** (60), **Rotation Y** (−20) ; *Camera Collision* : **Do Collision Test** coché, **Probe Size** 12, **Probe Channel** *Camera* ; *Lag* : **Enable Camera Lag** (vitesse 8), **Enable Camera Rotation Lag** (vitesse 5). Ne changer que si le développeur le demande après essai.
3. Vérifier l'instance `Policier_1` posée dans `L_Maison` : ses *Détails* ne doivent pas surcharger `MateriauChampVision` (pas de flèche jaune « réinitialiser »).
4. **Compile**, **Save**.

### 5. Compilation et tests
- **Compilation** : éditeur fermé (`Get-Process UnrealEditor` : aucun), `Build.bat NettoyeurEditor Win64 Development` → **Succeeded**, 0 erreur, 0 avertissement (UHT en `-WarningsAsErrors`). Après la correction de l'ordre des triangles et la réorganisation de `FaireQuitterMaison` : recompilé → **Succeeded**, 0 avertissement.
- **Compilation Shipping** (vérification « marche dans un exécutable ») : `Build.bat Nettoyeur Win64 Shipping` → **Succeeded** en 86 s, 0 avertissement. Les commandes console restent dans `#if !UE_BUILD_SHIPPING` ; le champ de vision n'en dépend pas.
- **Tests en jeu** : **non faits par moi** (tâche de la QA, et le matériau n'existe pas encore). Procédure ci-dessous.

#### Procédure de test QA (valeurs attendues)
Préalable : §4 fait (matériau assigné). Éditeur au premier plan. Les scores ci-dessous sont ceux de la maison **actuelle** (16 × 11 m, total 53) ; si `editeur-contenu` a déjà agrandi la maison (D040), reprendre ses valeurs d'équilibrage — les **relations** restent vraies.

| # | Procédure | Attendu |
|---|---|---|
| V1 | `L_Maison`, Play, pendant le nettoyage | aucune zone au sol ; `Nettoyeur.Ronde.Etat` → `Etat = Cache … Champ de vision = cache` |
| V2 | `Nettoyeur.Mission.FinChrono`, regarder le policier | une zone jaune translucide au sol, en éventail de 90°, devant lui ; coupée net par les murs et l'armoire / la colonne ; elle suit ses demi-tours et **balaie ±60° aux arrêts** ; `Ronde.Etat` → `Champ de vision = affiche` |
| V3 | Pendant la ronde, `Nettoyeur.Ronde.Debug 1` | le cône jaune du debug et la zone au sol pointent dans la même direction (la zone est horizontale, le cône penche de 15°) |
| V4 | Fin de la ronde (ou arrestation) | zone disparue sur l'écran de résultat ; `Ronde.Etat` → `Champ de vision = cache` |
| V5 | Sans matériau (vider le champ dans BP_Policier, ne pas sauver) | aucune zone, log `aucun MateriauChampVision…` (Display), ronde normale, aucun crash |
| E1 | Partie neuve, ne rien faire, **bouton S'échapper** (E) | fondu (1 s) vers une vue **derrière et au-dessus** du policier ; plus de réticule, de ceinture ni de prompt ; HUD « La police inspecte… » ; la zone au sol est visible ; logs `Le joueur s'echappe…`, `Ronde de police : 1 policier(s) en route.`, `Camera : la vue suit le policier Policier_1…`, `Le personnage … quitte la maison…`, `Le joueur quitte la maison : 0 objet(s) emporte(s), dont 0 preuve(s).` |
| E2 | Laisser la ronde finir (≈ 75–81 s) | jamais `voit le joueur` ; près des murs, la caméra se rapproche au lieu de traverser ; résultat **`ECHEC | Raison = Echappe | 75.5 % | Vues = 11 | Restantes = 2 | Emportees = 0`** (couteau caché et empreinte non vus ; avant D039 : 12 vues, 86,8 %) ; verdict « trop de preuves vues », pas « la police t'a vu » ; curseur visible ; **Retour au menu** fonctionne |
| E3 | Partie neuve, prendre la **lampe** (Grab), aller au bouton, S'échapper | la lampe disparaît avec le joueur ; log `… 1 objet(s) emporte(s), dont 1 preuve(s)` ; fin : `Vues = 10 | Emportees = 1`, score 37 / 53 = **69,8 %** |
| E4 | Partie neuve, ramasser 2 outils (F) puis S'échapper | les outils ne restent pas dans la maison ; log `2 objet(s) emporte(s)` |
| E5 | Partie neuve, FinChrono, se cacher (cachette 1), après ~20 s `Nettoyeur.Mission.Echapper` | la vue passe sur le policier, qui continue son chemin là où il était ; ce qu'il avait déjà vu reste vu ; fin `Raison = Echappe` |
| E6 | Après E1 ou E5 : `Nettoyeur.Mission.Echapper` puis `Nettoyeur.Mission.Arreter` | `S'echapper : le joueur est deja parti.` puis `Arrestation ignoree : le joueur s'est echappe.` ; la ronde continue |
| E7 | `Nettoyeur.Mission.Etat` pendant la ronde après la fuite | ligne `Joueur echappe (D039) : oui | Preuves emportees en partant = …` |
| E8 | Niveau **sans policier prêt** : partie neuve, `DestroyAll Policier` (avant la ronde), puis S'échapper | ronde **simulée** immédiate comme avant D039 (`Ronde simulee : N preuve(s) vue(s)`), pas de changement de caméra, résultat tout de suite |
| E9 | Non-régression : FinChrono sans fuite, joueur au milieu de la chambre ; puis cachettes 1 et 2 | arrestation comme avant (`Raison = Arrete`) ; en cachette : jamais vu |
| E10 | Log | aucun Warning ni Error de `LogPolice` / `LogMission` |

### 6. Git
- Aucun commit (consigne : l'orchestrateur commite). Fichiers à committer : ceux du §1, cette entrée et `doc/notions.md`. Message proposé : `T011: dessiner le champ de vision des policiers et montrer la ronde en 3e personne quand on s'echappe (D038, D039)`.

### 7. Résultat et points ouverts
- **Compilé** (Editor Development et Game Shipping), **non testé en jeu**.
- **À faire par `editeur-contenu`** : `M_ChampVision` + assignation dans `BP_Policier` (§4).
- **Pièges / gestes clés (pour le Fil pédagogique)** :
  - un joueur sans collision **tombe** et se fait détruire par le Kill Z si on ne coupe pas son mouvement ;
  - la visée part de `GetPlayerViewPoint`, qui suit la **cible de vue** : changer de caméra sans couper la visée ferait apparaître des prompts « vus » par le policier ;
  - « rien touché » = « vu » dans le test de ligne de vue : un joueur caché sans collision serait vu partout s'il n'était pas exclu explicitement ;
  - l'ordre des sommets d'un triangle décide de la face visible (vérifié dans la source du moteur, et matériau *Two Sided* par sécurité).
- **Questions pour l'orchestrateur / le développeur** :
  1. Rayons à hauteur des yeux : les meubles bas ne coupent pas la zone (§2.1, limite). Garder 0, ou régler `AbaissementRayonsChampVision` (≈ 100 cm) ?
  2. Ceinture cachée en vue 3e personne en plus du réticule (la fiche ne demandait que le réticule) : à confirmer.
  3. Un outil propre emporté (pas une preuve) disparaît de la maison sans rien compter : cohérent avec D026, à confirmer.
  4. Plusieurs policiers : la caméra suit le premier ; s'il finit avant les autres, elle reste sur lui à l'arrêt.

---

## T011 — D037 housse portée, intangible, poids selon le contenu — 2026-12-13

**Objectif :** appliquer D037, qui reprend les remarques 1 et 3 du développeur (`doc/00_etat-projet.md`) :
1. la housse est **intangible pour le joueur** ;
2. elle se **porte avec Grab** au lieu d'être tirée avec R ;
3. son **poids dépend de son contenu**, et ralentit le joueur en conséquence.

**Étape du GDD :** §5 (interaction physique), corps et housse (T009). **Décision :** D037.
**Branche :** `tache/T011-maison`

> Remarque sur la touche *(corrigée après la QA, R7)* : D019 remplace D018. **Grab = clic droit maintenu** (porter), relâcher = poser ; le clic gauche pendant le port arme le mode lancer, refusé pour la housse (pas de Launch). La housse se porte donc en **maintenant le clic droit**.

### 1. Fichiers modifiés
- `Source/Nettoyeur/Corps/Housse.h` — **modifié** :
  - `FacteurVitessePleine` est **retiré** ;
  - deux `UPROPERTY` sont **ajoutées** (catégorie `Housse|Poids`) : `MasseContenuReference` (100 kg) et `FacteurVitesseChargee` (0,4) ;
  - nouvelle fonction `GetMasseContenu()` ;
  - commentaires de classe et de `GetFacteurVitesse` mis à jour.
- `Source/Nettoyeur/Corps/Housse.cpp` — **modifié** :
  - constructeur : profil Grab + Utiliser (au lieu de Pull + Utiliser), canal Pawn ignoré ;
  - `BeginPlay` : canal Pawn ignoré une seconde fois ;
  - `GetMasseContenu` (nouvelle fonction) et `GetFacteurVitesse` (nouveau calcul) ;
  - `LoguerEtat` affiche la masse du contenu.
- `Source/Nettoyeur/Outils/InventaireComponent.cpp` — **modifié** : deux commentaires seulement. Le code qui applique `GetFacteurVitesse()` à l'objet tenu ne change pas.
- **Non modifiés :**
  - ouvrir / fermer avec E, rangement, refus vide / ouverte, évacuation dehors, sang hors housse ;
  - le corps (toujours tiré avec R) ;
  - `UInteractionComponent` (Grab tient déjà la housse ; voir §2.2) ;
  - aucun asset.

### 2. Implémentation

#### 2.1 Intangible pour le joueur
```cpp
CorpsPhysique->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
```
- Le profil `PhysicsActor` bloque tous les canaux, dont **Pawn**, celui de la capsule du joueur (et des policiers). En ignorant Pawn, la capsule **traverse** la housse ; elle ne la pousse plus. C'est le réglage des outils (`AOutil`, QA T006 P3) et des parties de corps. Voir [canaux de collision](#notion-canaux-collision).
- **Pourquoi c'était grave :** un objet léger (5 kg) coincé contre une capsule de personnage reçoit une poussée énorme. Il part à grande vitesse et peut traverser un mur fin entre deux pas de simulation : c'était la housse qui « disparaissait ».
- **Ce qui ne change pas :** WorldStatic et WorldDynamic (murs, sol, meubles) et PhysicsBody (caisses, corps) restent en **Block** : la housse bute toujours contre le décor et les objets. **Visibility** reste en Block : la visée la trouve toujours, et la police la voit toujours.
- **Écrit deux fois** :
  - dans le constructeur, pour que les valeurs par défaut de `BP_Housse` affichent Pawn = Ignore ;
  - dans `BeginPlay`, comme `AOutil`. Une instance posée dans un niveau peut garder une **surcharge** de collision enregistrée avant ce changement (voir [valeur surchargée](editeur-contenu.md#notion-valeur-surchargee)). Le `BeginPlay` passe après le chargement des valeurs de l'instance, il a donc le dernier mot.
- `CanCharacterStepUpOn = ECB_No`, déjà fixé dans le constructeur, est redit au même endroit : le joueur ne « monte » pas sur un objet qu'il traverse.

#### 2.2 Portée avec Grab, jamais lancée
```cpp
ProfilInteractions->AllowedInteractions.Add(EInteractionType::Grab);     // au lieu de Pull
ProfilInteractions->AllowedInteractions.Add(EInteractionType::Utiliser);
```
- Le prompt affiche donc « Clic droit (maintenir) : Porter » (texte de `WBP_Interaction`, D019) et « E : Ouvrir la housse » ; « R (maintenir) : Tirer » disparaît. R sur la housse ne fait plus rien, car `Pull()` vérifie le profil.
- **Pas de Launch** : `GetObjetLancable()` lit le profil de l'objet **tenu** et rend `nullptr`. Le clic gauche (armer le lancer) ne fait rien, et relâcher le clic droit **pose** simplement la housse (`ReleaseGrab` hors mode lancer).
- **La molette** (D036) la fait tourner de 15° par cran autour de la verticale. En Grab, l'objet ne suit pas le lacet du joueur : c'est la molette qui l'aligne sur une porte.
- **Un objet lourd en Grab ?** J'ai vérifié trois choses :
  1. `UInteractionComponent::Grab` n'a **aucune limite de masse**. Il vérifie seulement le profil et que l'objet simule la physique.
  2. Le Physics Handle tire l'objet par un ressort (`LinearStiffness` 750, `AngularStiffness` 1500). Sous Chaos, ce ressort est en **mode accélération** : dans le code du moteur, `FPBDJointSettings` règle `LinearDriveForceMode` et `AngularDriveForceMode` sur `EJointForceMode::Acceleration` par défaut. L'objet est donc tenu **de la même façon quelle que soit sa masse**. Voir [notion ressort en mode accélération](#notion-drive-acceleration).
  3. La masse physique de la housse reste **5 kg** (`MasseKg`). Le contenu ne s'y ajoute pas, car ce ne serait pas utile au Grab (point 2). Une housse physique de 75 kg tirée par le même ressort pousserait en revanche les caisses et s'enfoncerait davantage dans un mur quand le joueur la presse contre. Le poids du contenu est donc rendu **par la vitesse du joueur** (§2.3), simple et sans effet de bord.
- `UMissionSubsystem::EstPorteParJoueur` (contenu emporté si le joueur s'échappe) et la zone Dehors (« tenue par le joueur → rien ») lisent le Physics Handle. Ils marchent pareil en Grab et en Pull, sans changement.

#### 2.3 Poids selon le contenu
```cpp
float AHousse::GetMasseContenu() const      // somme des MasseKg des ACorps / APartieCorps rangés
float AHousse::GetFacteurVitesse() const
{
    const float Charge = Min(GetMasseContenu() / Max(MasseContenuReference, 1), 1);
    return 1 - (1 - Clamp(FacteurVitesseChargee, 0.1, 1)) * Charge;
}
```
- **« Envergure » = masse** : on additionne le réglage `MasseKg` de chaque objet rangé (corps 70 kg, tête ≈ 5, bras ≈ 4, jambe ≈ 10). On ne lit pas la masse physique (`GetMass()`) : un objet rangé est caché, sans physique ni collision, et sa masse physique n'est plus fiable.
- **Calcul :** même forme que la charge des outils (`UInventaireComponent::MettreAJourVitesse`). C'est une interpolation linéaire entre 1 (vide) et `FacteurVitesseChargee` (à `MasseContenuReference` et au-delà).

| Contenu | Charge | Facteur | Vitesse (base 600 cm/s, sans outil) |
|---|---|---|---|
| vide | 0 | 1 | 600 |
| une tête 5 kg | 0,05 | 0,97 | 582 |
| corps entier 70 kg | 0,70 | 0,58 | 348 |
| corps + parties ≥ 100 kg | 1 | 0,40 | 240 |

- Avec un corps entier, on retombe près de l'ancien 0,6 fixe : le jeu ne change pas brutalement.
- **Ouverte ou fermée** : le facteur s'applique dans les deux cas, car ce qui est dedans pèse pareil. Avant, seule une housse **fermée et pleine** ralentissait. Les règles de rangement (ouverte) et d'évacuation (fermée) ne changent pas.
- **Qui l'applique :** la ceinture (`UInventaireComponent::MettreAJourVitesse`, seule source de `MaxWalkSpeed`) multiplie la vitesse par `GetFacteurVitesse()` quand l'objet tenu par le Physics Handle est une housse. Elle recalcule au début et à la fin de chaque tenue. Le contenu ne peut pas changer pendant qu'on porte la housse : un objet porté n'est jamais rangé (`RangerSiPossible`), et le joueur ne tient qu'un objet à la fois.
- Remplacer `FacteurVitessePleine` est sans risque pour les assets. Je l'ai vérifié en lecture seule (MCP Unreal, puis recherche du nom dans les fichiers) : ni `BP_Housse`, ni `L_Maison.umap`, ni l'instance de `Lvl_FirstPerson` n'enregistrent cette propriété.

#### 2.4 Vérification de `BP_Housse` et des instances (lecture seule)
- Je n'ai rien modifié ni sauvegardé. J'ai lu le CDO de `BP_Housse_C` par `ue_python` :
  - `MasseKg` 5, `FacteurVitessePleine` 0,6 ;
  - interactions [Pull, Utiliser] ;
  - `CorpsPhysique` : profil `PhysicsActor`, Pawn = Block, Visibility = Block.
  
  Ces valeurs sont **celles du C++ actuel** (avant compilation).
- Je n'ai trouvé dans le fichier `BP_Housse.uasset` aucun nom de propriété `AllowedInteractions`, `BodyInstance`, `CollisionResponses`, `MasseKg` ni `FacteurVitessePleine`. Le Blueprint ne **surcharge** donc ni les interactions ni la collision. Il enregistre seulement les différences avec le C++ (voir [notion delta](editeur-contenu.md#notion-tmap-delta)), et prendra les nouvelles valeurs C++ tout seul.
- Dans `L_Maison.umap`, il n'y a pas de `AllowedInteractions` (le profil de l'instance n'est pas surchargé). Il y a **un** `CollisionResponses`, que je ne peux pas attribuer sans ouvrir le niveau : un autre acteur ou l'instance de housse. Le `BeginPlay` (§2.1) rend la housse intangible dans tous les cas. Contrôle visuel conseillé : procédure, étape 2.

### 3. Notions
<a id="notion-drive-acceleration"></a>
> **Notion nouvelle — Ressort du Physics Handle en « mode accélération » (masse indifférente)**
> - Le [Physics Handle](#notion-physics-handle) relie l'objet tenu à un point cible par une contrainte (*joint*) munie d'un **ressort** (*drive*) : raideur (`Stiffness`) et amortissement (`Damping`).
> - Un ressort peut fonctionner de deux façons :
>   - en **force** : il applique une force F = raideur × écart ; un objet deux fois plus lourd accélère deux fois moins, il traîne et pend ;
>   - en **accélération** : il impose directement une accélération a = raideur × écart, et le moteur calcule la force nécessaire (F = masse × a). Tout objet suit la cible de la même façon, qu'il pèse 1 kg ou 100 kg.
> - Sous Chaos (UE5), le joint du Physics Handle est en mode **accélération** par défaut (`EJointForceMode::Acceleration`). Conséquence pratique : on ne règle pas « ce qu'on peut porter » par la masse physique. Pour qu'un objet lourd se sente lourd, il faut agir ailleurs : vitesse du joueur (ce que fait la housse), refus de saisie au-delà d'une masse, ou raideur plus faible.
> - Revers : un objet très lourd tenu de force contre un mur pousse le mur avec une force proportionnelle à sa masse. C'est une raison de ne pas gonfler la masse physique sans besoin.

### 4. Configuration
- Sur `BP_Housse` (ou une instance), Details → **Housse | Poids** :
  - `Masse Contenu Reference` : 100 kg (bornes 1 à 300 dans le curseur) ;
  - `Facteur Vitesse Chargee` : 0,4 (bornes 0,1 à 1).
- `Facteur Vitesse Pleine` disparaît du panneau. Aucun `.ini`.

### 5. Compilation
**Non faite par moi : l'éditeur est ouvert.** Les `.h` changent (une `UPROPERTY` retirée, deux ajoutées, une `UFUNCTION` ajoutée) : il faut **fermer l'éditeur**, puis lancer `Build.bat` depuis PowerShell (commande dans `CLAUDE.md` §7). Attendu : 0 erreur, 0 nouvel avertissement.

### 6. Procédure de test (humain)
1. Éditeur fermé, compiler ; vérifier « Result: Succeeded ». Rouvrir le projet.
2. **Contrôle éditeur**, sans rien modifier :
   - ouvrir `L_Maison` et sélectionner la housse ; Details → composant `CorpsPhysique` → Collision → Collision Presets → déplier. **Pawn** doit être sur **Ignore** ;
   - si Pawn est sur Block avec une **flèche jaune** à côté (surcharge d'instance), cliquer la flèche jaune pour revenir à la valeur par défaut, puis sauvegarder le niveau. Même contrôle dans `BP_Housse` (Class Defaults) ;
   - le composant `ProfilInteractions` doit lister **Grab** et **Utiliser**.
3. **Play** dans `L_Maison`. Viser la housse : le prompt montre « Clic droit (maintenir) : Porter » et « E : Ouvrir la housse », sans ligne « R ».
4. **Intangible :**
   - marcher sur la housse posée au sol : on la traverse, elle ne bouge pas ;
   - courir dedans (plusieurs passages, de face et de biais) : elle reste en place et ne traverse aucun mur ;
   - la viser après coup : toujours saisissable.
5. **Elle bloque toujours le décor :** la porter contre un mur (elle bute), la poser sur une caisse ou contre une caisse physique (elle la pousse ou repose dessus, sans la traverser).
6. **R sur la housse** : rien ne se passe. **Clic gauche** en la tenant : pas d'arc de lancer. **Relâcher le clic droit** : elle est posée (lâchée), pas lancée.
7. **Molette** en la tenant : elle tourne de 15° par cran. L'aligner sur la porte P1 et la passer.
8. **Poids :**
   - porter la housse **vide** et traverser une pièce : vitesse normale ;
   - l'ouvrir (E), y ranger le corps (le tirer avec R dans la housse) ;
   - la porter de nouveau (ouverte puis fermée) : le joueur est **nettement plus lent**, autour de 58 % de sa vitesse ;
   - console `Nettoyeur.Housse` : la ligne montre `Masse contenu = 70.0 kg | Facteur de vitesse = 0.58` (avec le corps par défaut) ;
   - ajouter une partie (tête, bras) : facteur un peu plus bas ;
   - la poser : la vitesse redevient normale.
9. **Sortie par la porte arrière, portée :** housse fermée et pleine, la porter dehors (porte arrière / P2), puis la lâcher dans la zone Dehors (relâcher le clic droit). Le contenu est évacué et la housse disparaît, comme avant.
10. **Refus inchangés :**
    - housse **vide** fermée lâchée dehors : refus « vide » ;
    - housse **ouverte** et pleine lâchée dehors : refus, puis la fermer (E) dans la zone : elle est évacuée ;
    - un corps hors de la housse saigne toujours quand on le traîne.
11. Log (`Saved/Logs/Nettoyeur.log`) : aucun Warning ni Error nouveau.

### 7. Points ouverts
- **Gestes éditeur :** aucun n'est obligatoire. Seul le contrôle de l'étape 2 est à faire (surcharge de collision éventuelle de l'instance dans `L_Maison`, inoffensive grâce au `BeginPlay`).
- **Touche de Grab :** *(réglé)* D037 est juste : D019 s'applique (clic droit maintenu) ; le code ne dépend pas de la touche.
- **Hauteur de port :** en Grab, la housse est tenue à `HoldDistance` (150 cm) devant la caméra, à hauteur des yeux quand on regarde droit devant. Pour passer une porte, regarder un peu vers le bas la garde sous le linteau. Si ça gêne, il faudra une distance ou une hauteur de port propres à la housse, hors fiche.
- La fiche T009 et le GDD parlent encore de housse « traînée (Pull) » et de `FacteurVitessePleine` : mise à jour à faire par l'orchestrateur.
- Le policier (Pawn) traverse aussi la housse : sans effet au MVP, car il ne la déplace pas.

---

## T011 — correctif R5 : l'objet tiré tourne avec le joueur, et la molette tourne l'objet tenu — 2026-12-11

**Objectif :** corriger R5 du rapport QA T011 (revérification n° 1) : en Pull (**R**), la housse (190 × 70 cm) et le corps (162 cm) gardaient l'orientation de la saisie et ne passaient que les portes (100 cm) alignées avec cette orientation. Le trajet entrée → salon → cuisine → dehors de `L_Maison` était impossible.
**Étape du GDD :** §5 (interaction physique, traîne). **Décision :** D036 (`doc/decisions.md`), option (b) du rapport QA, révisée par le développeur.
**Branche :** `tache/T011-maison`

**Historique du correctif (deux versions) :**
1. **Version 1** (commit `35b74bd`) : en Pull, l'objet tourne automatiquement avec le joueur autour de la verticale (§2.1 à 2.3).
2. **Version 2** (cette révision, demandée par le développeur) : la version 1 est **gardée et complétée** par la **molette**. Pendant qu'on tient un objet (Pull, ou Grab hors mode lancer), chaque cran le fait tourner de 15° autour de la verticale (§2.4). Une étape intermédiaire, qui remplaçait le suivi automatique par la molette seule, a été écartée avant d'être finie : le développeur veut les deux. Tourner sur soi reste le geste naturel pour traîner ; la molette permet d'ajuster l'angle sans se retourner.

### 1. Fichiers modifiés
- `Source/Nettoyeur/InteractionComponent.h` — **modifié** :
  - nouveau membre privé `double PullYawOffset` (version 1). Pas d'`UPROPERTY` : c'est un état interne, comme `bIsGrabbing` et `HeldTargetRotation` juste au-dessus ; rien à régler dans l'éditeur, rien à garder pour le ramasse-miettes ;
  - nouvelle `UPROPERTY` `PasRotationMolette` (15°, bornes 1 à 90, catégorie `Interaction|Tenir`) (version 2) ;
  - nouvelle `UFUNCTION` `TournerObjetTenu(float ValeurMolette)` (version 2).
- `Source/Nettoyeur/InteractionComponent.cpp` — **modifié** :
  - `Pull()` mémorise l'écart ;
  - `UpdateHold()`, partie Pull, réapplique l'écart ;
  - nouvelle fonction `TournerObjetTenu`.
- `Source/Nettoyeur/PersonnageNettoyeur.cpp` / `.h` — **modifiés** (version 2) : l'aiguillage de la molette `UtiliserMolette` gagne un cas « objet tenu → rotation », et son commentaire est mis à jour.
- **Non modifiés :** la saisie Grab et le lancer, la recherche du sol (D035), le prompt (`WidgetInteraction`), aucun asset, aucun `.ini`.

### 2. Implémentation

#### 2.1 Avant / après
| | Avant (T002 → D035) | Après (D036) |
|---|---|---|
| Orientation visée par le Physics Handle | figée à la saisie (`HeldTargetRotation` fixé dans `Pull()`) | lacet = lacet de la vue + écart mémorisé ; tangage et roulis de la saisie |
| Le joueur tourne de 90° | l'objet est déplacé autour du joueur **sans tourner** | l'objet est déplacé **et tourne de 90°** : il garde la même orientation **par rapport au joueur** |

```
Vue de dessus. Joueur ☺ regarde vers le haut ; housse ▭ en long devant lui.

AVANT : il tourne à droite de 90°        APRÈS : il tourne à droite de 90°
         ▭▭▭                                      ▭▭▭
          ☺   →   ☺ ▭▭▭ (toujours                  ☺   →   ☺ ▮  (la housse a tourné :
                        en travers)                            ▮   elle reste « en travers »
                                                               ▮   du regard, comme au départ)
```
Le joueur garde donc la main sur l'orientation : pour passer une porte, il oriente la housse en tournant sur lui-même, puis la tire à travers.

#### 2.2 À la saisie (`Pull()`)
```cpp
FVector ViewLocation;
FRotator ViewRotation;
GetViewPoint(ViewLocation, ViewRotation);
PullYawOffset = FRotator::NormalizeAxis(HeldTargetRotation.Yaw - ViewRotation.Yaw);
```
- `HeldTargetRotation` reste fixée à la rotation actuelle de l'objet (inchangé) : c'est elle qui garde **le tangage et le roulis** de la saisie (un corps couché sur le côté reste couché sur le côté).
- `PullYawOffset` est l'**écart de lacet** entre l'objet et le regard du joueur : « la housse est tournée de 90° par rapport à moi ». Voir [notion angle relatif et normalisation](#notion-angle-relatif-normalize).
- [Point de vue du joueur](#notion-player-view-point) : `GetViewPoint` (déjà utilisé par Grab et `UpdateHold`).

#### 2.3 À chaque image (`UpdateHold`, branche Pull)
```cpp
HeldTargetRotation.Yaw = FRotator::NormalizeAxis(ViewRotation.Yaw + PullYawOffset);
PhysicsHandle->SetTargetLocationAndRotation(HeldTargetLocation, HeldTargetRotation);
```
- Seul le **lacet** (Yaw) de la cible est réécrit ; Pitch et Roll ne bougent pas.
- **Pourquoi changer le Yaw d'un `FRotator` tourne bien autour de la verticale du monde :** un `FRotator` s'applique dans l'ordre roulis, puis tangage, puis **lacet autour de l'axe Z du monde** en dernier. Modifier le Yaw revient donc à faire pivoter l'objet tel quel autour de la verticale, sans toucher à son inclinaison.
- **Pas de lissage ajouté :** le Physics Handle n'impose pas la rotation d'un coup, il tire l'objet vers elle par un ressort angulaire ([Physics Handle](#notion-physics-handle)). Un `RInterpTo` en plus ferait un second lissage, ce que la dette n° 10 a justement retiré pour la position.
- **Passage de 180° à −180° :** la cible est normalisée, et le Physics Handle travaille en quaternions (il prend toujours le plus court chemin) : pas de tour complet parasite quand le joueur passe ce cap.

#### 2.4 Version 2 : la molette tourne l'objet tenu
**Aiguillage unique de la molette** (`APersonnageNettoyeur::UtiliserMolette`, D021 / D022). Il est testé dans cet ordre :

| Situation | Effet d'un cran |
|---|---|
| Mode lancer armé (clic droit maintenu) | puissance du lancer (`AjusterPuissanceLancer`, inchangé) |
| Objet tenu (Grab hors mode lancer, ou Pull) | **rotation de l'objet** (`TournerObjetTenu`, nouveau) |
| Rien de tenu | outil précédent / suivant (inchangé) |

Avant, la molette ne faisait rien avec un objet tenu hors mode lancer : l'inventaire refuse de changer d'outil quand on porte quelque chose.

**`TournerObjetTenu`** :
```cpp
if (!IsHoldingObject() || bModeLancer || FMath::IsNearlyZero(ValeurMolette)) return;
const double Pas = FMath::Sign(ValeurMolette) * PasRotationMolette;
if (bIsGrabbing)
    HeldTargetRotation.Yaw = FRotator::NormalizeAxis(HeldTargetRotation.Yaw + Pas);
else
    PullYawOffset = FRotator::NormalizeAxis(PullYawOffset + Pas);
```
- **Un cran = un pas** de `PasRotationMolette`, quelle que soit la souris : seul le **signe** de la valeur compte (`FMath::Sign`), comme pour `AjusterPuissanceLancer`. Molette vers le haut (+1) = lacet qui augmente = rotation **vers la droite vue de dessus** (sens des aiguilles d'une montre). Dans Unreal, X pointe devant, Y à droite et Z en haut, donc un lacet de +90° pointe vers +Y, à droite.
- **Grab** : l'objet ne suit pas le lacet du joueur (inchangé), donc on tourne directement la rotation tenue `HeldTargetRotation`. La branche Grab d'`UpdateHold` la renvoie au Physics Handle à chaque image.
- **Pull** : `UpdateHold` **recalcule** le lacet à chaque image (lacet de la vue + écart). Changer `HeldTargetRotation.Yaw` serait écrasé à l'image suivante : on change donc **l'écart** `PullYawOffset`. L'objet tourne de 15° par rapport au joueur et continue de le suivre quand il tourne.
- **Mode lancer** : la fonction ne fait rien, la molette règle la puissance. La double vérification (aiguillage + fonction) protège un appel direct depuis un Blueprint.
- Pas de lissage : le ressort angulaire du Physics Handle tourne l'objet progressivement (voir §2.3).

**`PasRotationMolette`** : `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Tenir", meta = (ClampMin = "1.0", ClampMax = "90.0", Units = "deg"))`.
- Catégorie `Interaction|Tenir`, à côté de `HoldDistance` et `HoldInterpSpeed`, car elle règle l'objet tenu. `PasMolette` (puissance) reste dans `Interaction|Lancer vise`.
- `Units = "deg"` fait afficher « ° » dans le panneau Details.
- Pour la régler : `BP_PersonnageNettoyeur` → composant `InteractionComponent` → Details → Interaction → Tenir.

**Prompt :** aucun texte « Molette : Tourner » n'a été ajouté. Le prompt C++ (`UWidgetInteraction::RafraichirPrompt`) n'affiche **aucune ligne pendant qu'on tient un objet** (il ne liste que les interactions possibles sur la cible visée quand on a les mains libres). Il n'existe donc pas de prompt de l'objet tenu à compléter. En créer un est une nouvelle fonctionnalité (point ouvert §7).

#### 2.5 Ce qui ne change pas
- **D035** : le rayon de sol part toujours du bas de l'objet + 50 cm (`PullStepHeight`). Le bas de l'objet est lu dans ses `Bounds` (boîte alignée sur les axes du monde) : quand l'objet tourne, cette boîte change en X/Y mais **pas son bas en Z** tant que l'objet reste à plat.
- **Évitement des objets simulés** (dette n° 9), **lâcher au bord du vide**, **lissage unique** de la position (dette n° 10) : intacts.
- **Grab** : sans molette, l'objet garde l'orientation de sa saisie (la branche Grab d'`UpdateHold` ne lit pas `PullYawOffset`). **Lancer** et **puissance** : inchangés.
- **Position** de l'objet : toujours `HoldDistance` devant le joueur, à l'horizontale.

#### 2.6 Effet à connaître
L'objet tourne autour de **son origine** (point saisi par le Physics Handle), pas autour du joueur. En tournant vite sur place avec une housse de 190 cm, ses extrémités balaient un cercle et peuvent pousser un meuble ou buter contre un mur (le Physics Handle n'est qu'un ressort : un mur l'emporte, l'objet n'est pas téléporté à travers).

### 3. Notions
<a id="notion-angle-relatif-normalize"></a>
> **Notion nouvelle — Angle relatif (écart de lacet) et normalisation d'angle (`FRotator::NormalizeAxis`)**
> - **Lacet (Yaw)** : rotation autour de l'axe vertical, en degrés (voir [Pitch / Yaw / Roll](#notion-player-view-point)). C'est le « cap » : 0° = vers +X, 90° = vers +Y.
> - **Angle relatif** : au lieu de retenir l'orientation absolue de l'objet (« la housse regarde vers 90° »), on retient son orientation **par rapport à autre chose** (« la housse est tournée de 90° par rapport au regard du joueur »). Écart = lacet de l'objet − lacet du joueur ; puis, à chaque image, lacet voulu = lacet du joueur + écart. Si le joueur tourne, l'objet tourne d'autant : l'écart reste constant. C'est le même principe qu'un objet « attaché » à un autre, mais limité à un seul axe. Pour tourner l'objet **par rapport au joueur** (ici avec la molette), on modifie l'écart, pas l'angle final, qui est recalculé à chaque image.
> - **Normalisation** : un angle a une infinité d'écritures (10°, 370°, −350° désignent le même cap). Une soustraction de deux lacets peut donc donner 350° alors que l'écart réel est −10°. `FRotator::NormalizeAxis(Angle)` ramène n'importe quelle valeur dans l'intervalle **(−180°, 180°]** : 350 → −10, −190 → 170, 540 → 180. On normalise pour lire et comparer des valeurs simples, et pour éviter que les nombres grossissent à chaque tour.
> - `NormalizeAxis` est une fonction **statique** de `FRotator` (on l'appelle sur le type, `FRotator::NormalizeAxis(...)`, pas sur une variable). Pour normaliser les trois angles d'un rotator : `MonRotator.Normalize()` ou `MonRotator.GetNormalized()`.
> - **`double` plutôt que `float`** : depuis UE5, `FRotator` stocke ses angles en `double`. Garder l'écart en `double` évite une conversion (et un éventuel avertissement de perte de précision).

### 4. Configuration
- `PasRotationMolette` = 15° par défaut, réglable sur le composant `InteractionComponent` du personnage : Details → Interaction → Tenir.
- Aucun `.ini`, aucune Input Action nouvelle : la molette (`IA_PuissanceLancer`, `ActionMolette`) est déjà liée en C++ à `UtiliserMolette`.

### 5. Compilation
**Non faite par moi : l'éditeur Unreal était ouvert** (`UnrealEditor`) aux deux versions du correctif. Le `.h` gagne un membre, une `UPROPERTY` et une `UFUNCTION` : la **taille et la réflexion de la classe changent**, ce que Live Coding ne sait pas appliquer. Il faut **fermer l'éditeur**, puis compiler depuis PowerShell :
```
& "C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat" NettoyeurEditor Win64 Development -Project="C:/Users/ouz_s/Documents/Unreal Projects/Nettoyeur_PFR_gtech/Nettoyeur.uproject" -WaitMutex
```
Attendu : 0 erreur, 0 nouvel avertissement.

### 6. Procédure de test (humain)
1. Éditeur fermé, lancer la commande ci-dessus ; vérifier « Result: Succeeded ». Rouvrir le projet.
2. Ouvrir `L_Maison`, **Play**. Dans l'entrée, viser la housse, **maintenir R**.
3. **Tourner sur place** (souris à gauche / à droite) : la housse tourne avec le joueur et garde la même orientation par rapport à lui (si on l'a saisie par le côté, elle reste « en travers » du regard). Lever / baisser la souris : la housse ne se soulève pas, elle ne s'incline pas.
4. **Molette en Pull** : toujours en tenant R, sans bouger la souris, faire un cran de molette. La housse tourne de 15° sur place, vers la droite pour un cran vers le haut. Six crans font un quart de tour. Tourner ensuite sur soi : elle suit toujours le joueur, avec ce nouvel angle.
5. **Porte entrée → salon (P1)** : devant la porte, tourner la housse **cran par cran** pour mettre sa longueur dans l'axe de la porte, puis la tirer à travers en reculant. Elle doit passer. Variante : s'aligner en tournant sur soi.
6. Continuer jusqu'au corps (salon), puis tirer le corps de même vers P3 → cuisine → P2 → dehors, en le réorientant devant chaque porte (molette ou rotation sur soi).
7. Faire un tour complet (360°) en tenant R, puis une douzaine de crans de molette dans le même sens : l'objet ne doit ni sauter ni faire un tour en trop au passage de 180° / −180°.
8. **Molette en Grab** : saisir un petit objet (clic gauche), puis faire des crans de molette. Il tourne de 15° par cran autour de la verticale, sans s'incliner. En tournant sur soi, il ne change pas d'orientation (comportement Grab inchangé).
9. **Molette en mode lancer** : objet en main, maintenir le clic droit (arc affiché), puis molette. La **puissance** change (arc plus long ou plus court) et l'objet ne tourne pas.
10. **Molette sans objet** : avec au moins deux outils dans la ceinture, mains libres, molette. L'outil en main passe au précédent ou au suivant, comme avant.
11. Non-régression du Pull : la housse reste au sol (D035), passe contre une caisse physique sans être lâchée, et est lâchée au bord du vide (`Lvl_FirstPerson`).
12. Réglage : dans `BP_PersonnageNettoyeur` → `InteractionComponent` → Details → Interaction → Tenir, `Pas Rotation Molette` vaut 15 et refuse 0 ou 120 (bornes 1 à 90).
13. Log (`Saved/Logs/Nettoyeur.log`) : aucun Warning ni Error nouveau.

### 7. Points ouverts
- Le comportement de Pull change pour tous les objets tirés (D036), y compris `BP_ObjetPull_Test` de `Lvl_FirstPerson`. Le test de non-régression T002 « l'objet tiré garde son orientation » devient « l'objet tiré tourne avec le joueur ; la molette l'ajuste ».
- **Prompt « Molette : Tourner »** : aucun prompt n'existe pendant qu'un objet est tenu (§2.4). S'il en faut un, c'est une évolution de `UWidgetInteraction::RafraichirPrompt`, côté C++ : une ligne quand `IsHoldingObject()` et hors mode lancer. Elle est à décider par l'orchestrateur, car elle est hors de ce correctif.
- Si tourner une housse de 190 cm dans un couloir s'avère gênant (§2.6), une piste possible plus tard : limiter la vitesse de rotation de la cible. Hors fiche pour l'instant.

---

## T011 — correctif R1 : le Pull ne monte plus au plafond — 2026-12-11

**Objectif :** corriger R1 du rapport QA T011 : dans `L_Maison`, un objet tiré (**R**, Pull), comme la housse ou le corps, était posé **sur le plafond** au lieu de rester au sol.
**Étape du GDD :** §5 (interaction physique, traîne) ; correctif demandé par l'orchestrateur (option (a) du rapport QA).
**Branche :** `tache/T011-maison`

### 1. Fichiers modifiés
- `Source/Nettoyeur/InteractionComponent.cpp` — **modifié** — `UpdateHold`, partie Pull : point de départ du rayon qui cherche le sol.
- **Non modifiés :** `InteractionComponent.h` (aucune `UPROPERTY` / `UFUNCTION` ajoutée : **Live Coding suffit**), aucun asset, aucun `.ini`.

### 2. Implémentation

#### 2.1 Le défaut
Pendant un Pull, à chaque image, le code lance un rayon vertical (Line Trace, canal Visibility) pour trouver le sol sous la position voulue de l'objet, puis pose l'objet dessus. Le rayon partait de **500 cm au-dessus de la position voulue** (qui est à la hauteur du joueur, environ 96 cm au-dessus du sol). Un Line Trace s'arrête au **premier** objet bloquant qu'il rencontre : dans une maison, c'est le dessus du plafond.

```
AVANT                                   APRÈS
 z ≈ 596  ● départ du rayon               
          │                              
 z = 330  ┃ ← dessus du plafond : TOUCHÉ  ═══════ plafond (non atteint)
          ┃   l'objet est posé ici        
 z ≈ 96   ┃   (position voulue, joueur)   
 z ≈ 75   ┃   (plateau de table : idem)  ─────── table (non atteinte)
 z ≈ 58   ┃                               ● départ = bas de l'objet + 50
 z ≈ 8    ┃   [objet]                       │ [objet]
 z = 0    ▀▀▀ sol (jamais atteint)         ▀▀▀ sol : TOUCHÉ → objet posé au sol
          fin du rayon : position voulue − 1500 cm (inchangée)
```

#### 2.2 La correction
```cpp
const double HeldBottomZ = HeldBounds.Origin.Z - HeldBounds.BoxExtent.Z;
constexpr double PullStepHeight = 50.0;
const FVector TraceStart(DesiredLocation.X, DesiredLocation.Y, HeldBottomZ + PullStepHeight);
const FVector TraceEnd = DesiredLocation - FVector(0.f, 0.f, 1500.f); // inchangé
```
- Le rayon part toujours **à la verticale de la position voulue** (X, Y inchangés), mais sa hauteur de départ est **le bas actuel de l'objet + 50 cm**.
- Le bas de l'objet se lit dans ses `Bounds` (boîte englobante, déjà utilisée juste au-dessous pour `OriginToBottom` ; voir [notion Bounds](#notion-bounds)). J'ai simplement sorti `HeldBottomZ` dans une variable pour l'utiliser deux fois.
- `PullStepHeight` est une constante locale `constexpr` (voir [notion constexpr](#notion-constexpr)), pas une `UPROPERTY` : la consigne était de ne pas toucher le `.h` pour rester compatible avec Live Coding. Si le réglage doit devenir modifiable dans l'éditeur plus tard, il suffira d'en faire une `UPROPERTY` (éditeur fermé).

**Pourquoi 50 cm ?** C'est l'équivalent, pour l'objet tiré, de la **marche maximale du personnage** (`MaxStepHeight`, 45 cm par défaut) : l'objet peut monter une marche ou une rampe que le joueur monte lui-même, puisque le rayon part au-dessus de cette marche et retombe sur son dessus. Mais 50 cm au-dessus du sol, on reste sous un plateau de table (~75 cm) et très loin sous un plafond (z 320) : le rayon ne peut plus les toucher.

**Pourquoi partir du bas de l'objet et pas de la position voulue (hauteur du joueur) ?** La position voulue est à ~96 cm du sol : 96 + 50 dépasserait une table. Le bas de l'objet, lui, est au sol tant que l'objet glisse.

#### 2.3 Ce qui ne change pas
- **Ignorer les objets simulés** (dette n° 9) : la boucle qui relance le rayon en ignorant les caisses physiques est intacte.
- **Lâcher au bord du vide** : si le rayon ne touche rien, `ReleaseGrab()` comme avant.
- **Lissage** : un seul `VInterpTo` pour X, Y, Z (dette n° 10), intact.
- **Descente d'une marche ou d'une plateforme** : l'objet est encore en haut (bas à z 20, par exemple), la position voulue est déjà au-dessus du niveau inférieur. Le rayon part de 20 + 50 = 70 et descend jusqu'à la position voulue − 1500 cm : il touche le sol inférieur (z 0), l'objet descend. Inchangé.
- **Grab** (objet tenu devant la caméra) : non concerné, il ne lance aucun rayon de sol.

#### 2.4 Changement de comportement assumé
L'objet tiré **ne monte plus** sur une plateforme plus haute que ~50 cm au-dessus de son bas. Avant, il « sautait » sur tout ce qui était sous la position +500 cm. Contre une marche trop haute, le rayon part de l'intérieur du bloc (un Line Trace ne touche pas une surface qu'il quitte de l'intérieur), trouve le sol au pied du bloc, et l'objet bute contre le bloc : il est retenu, comme le joueur devant un muret. C'est le comportement voulu par la correction (même raison que la table), mais il touche le test de non-régression de T002 « montée sur plateforme » dans `Lvl_FirstPerson` si la plateforme mesure plus de 50 cm.

### 3. Notions
Aucune nouvelle : Line Trace, `constexpr` et `Bounds` sont déjà expliqués (index de `doc/notions.md`).

### 4. Configuration
Aucune.

### 5. Compilation
Non faite par moi : l'éditeur est ouvert. Le développeur lance **Live Coding** (`Ctrl+Alt+F11`) ; aucun `.h` modifié, donc pas besoin de fermer l'éditeur.

### 6. Procédure de test (humain)
1. Dans l'éditeur, `Ctrl+Alt+F11` (Live Coding) ; attendre « Live coding succeeded » en bas à droite.
2. Ouvrir `L_Maison` (ou passer par le menu → Jouer), **Play**.
3. Aller dans l'entrée, viser la housse, **maintenir R** et reculer jusqu'au salon : la housse **reste au sol** (z ≈ 8), elle ne monte pas au plafond.
4. Tourner sur place en tenant R : la housse suit au sol, sans saut.
5. Tirer un objet (housse ou corps) **sous une table** puis l'en ressortir : il reste au sol, il ne se pose pas sur le plateau.
6. Non-régression dans `Lvl_FirstPerson` : tirer `BP_ObjetPull_Test` : il glisse au sol, passe contre une caisse physique sans être lâché, est **lâché au bord du vide**, descend d'une plateforme. Le monter sur une marche basse (≤ 50 cm) ; contre une plateforme plus haute, il doit buter (nouveau comportement, voir §2.4).
7. Log (`Saved/Logs/Nettoyeur.log`) : aucun Warning ni Error nouveau.

### 7. Points ouverts
- Valider avec l'orchestrateur que l'objet tiré ne monte plus les plateformes de plus de 50 cm (§2.4) ; sinon, faire de `PullStepHeight` une `UPROPERTY` réglable (éditeur fermé).
- Si un meuble a un plateau **plus bas que 50 cm au-dessus du bas de l'objet** (table basse, lit bas), le rayon le touchera et l'objet montera dessus. Un lit ou une table basse sont plus proches d'une marche que d'une table : acceptable, à surveiller dans `L_Maison`.

---

## T010 — Ronde de police (code) — 2026-12-11

**Objectif :** remplacer la ronde simulée de T007 par de **vrais policiers** qui suivent un chemin dans la maison, s'arrêtent, balaient du regard, voient les preuves (score final) et le joueur (arrestation), puis terminent la mission au bout de leur chemin.
**Étape du GDD :** §9 (inspection) ; D024, D025, D026, D031 ; Sprint 1.
**Branche :** `tache/T010-ronde-police`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Police/CheminRonde.h/.cpp` — **créés** — `ACheminRonde` : liste de points (`FPointRonde` : position relative + case « arrêt ») déplaçables à la souris dans le viewport ; icône d'éditeur ; dessin de debug.
- `Source/Nettoyeur/Police/Policier.h/.cpp` — **créés** — `APolicier` (pion) : capsule + formes de base (corps, tête, casquette), marche au sol point par point, arrêts et balayage, regard (cône + rayons) vers les preuves et le joueur, tolérance avant arrestation ; catégorie de log `LogPolice` ; enum `EEtatPolicier` ; commandes `Nettoyeur.Ronde.Etat`, `Nettoyeur.Ronde.Debug [0|1]`, `Nettoyeur.Ronde.Vitesse <x>`.
- `Source/Nettoyeur/Mission/MissionSubsystem.h/.cpp` — **modifiés** — `LancerRonde` fait partir les policiers du niveau (sinon ronde simulée T007) ; nouveaux `SignalerFinChemin`, `GetNombrePoliciersEnRonde`, `ArreterPoliciers` (appelé par `Terminer`) ; liste `PoliciersEnRonde`.
- `Source/Nettoyeur/Mission/WidgetHudMission.h/.cpp` — **modifiés** — visible aussi pendant la Ronde ; le texte du chrono affiche alors `TexteRonde` (« La police inspecte… »).
- `Source/Nettoyeur/Evidence/EvidenceComponent.h/.cpp` — **modifiés** — `GetActeurVisible()` : l'acteur à regarder pour voir la preuve (la housse pour son contenu).
- **Non modifiés :** `PersonnageNettoyeur.*` (le joueur est visé par `GetPawnViewLocation` / `GetActorLocation`, rien à ajouter), `SimulerRonde`, `CalculerResultat`, `EstPorteParJoueur`, `PeutEtreVueParPolice`, `MarquerVueParPolice`, `Corps/*`, `Nettoyeur.Build.cs`, aucun asset, aucun `.ini`.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
Fin du chrono -> UMissionSubsystem::LancerRonde (phase Ronde)
   ├ joueur déjà échappé, ou aucun APolicier prêt -> SimulerRonde + TerminerRonde (T007, inchangé)
   └ sinon : chaque APolicier::DemarrerRonde() -> apparaît, se pose au sol, Tick allumé, minuterie du regard
APolicier::Tick       : Marche -> Arret (balayage) -> Marche ... ; Bloque -> attend -> réessaie
APolicier::Regarder   : (toutes les 0,2 s)
   preuves : PeutEtreVueParPolice && !EstPorteParJoueur -> GetActeurVisible -> cône + rayons -> MarquerVueParPolice
   joueur  : cône + rayons (tête, centre), vu >= 0,5 s d'affilée -> SignalerArrestation
Fin du dernier chemin -> SignalerFinChemin -> TerminerRonde (raison RondeTerminee)
S'échapper pendant la ronde -> SimulerRonde (le reste) + TerminerRonde (raison Echappe)
Terminer (toute fin) -> ArreterPoliciers
```

#### 2.2 Choix 1 — le chemin : une liste de points, pas une spline
`ACheminRonde::Points` est un `TArray<FPointRonde>` ; chaque point a une `Position` (relative à l'acteur) et une case `bArret`. La position porte la méta **`MakeEditWidget`** : quand le chemin est sélectionné, chaque point apparaît dans le viewport comme un losange qu'on déplace à la souris (voir la notion ci-dessous).
Pourquoi pas une spline (`USplineComponent`) ? Le policier marche **en ligne droite** d'un point à l'autre (règle de la fiche) : une spline dessine des courbes qui ne correspondraient pas au trajet réel, et marquer un point « arrêt » demanderait une liste d'index à part. Avec la liste, la case « arrêt » est **sur le point** : on la coche dans les Détails à côté de sa position. Inconvénient accepté : le trait du chemin ne se voit qu'en jeu, avec `Nettoyeur.Ronde.Debug 1` (lignes cyan, sphères orange aux arrêts) ; dans l'éditeur, on voit les losanges quand le chemin est sélectionné.
J'ai vérifié dans le moteur 5.7 (`LegacyEdModeWidgetHelpers.cpp`, fonction `RecursiveGet`) que `MakeEditWidget` fonctionne **dans une structure rangée dans un tableau** : le moteur descend dans les tableaux de structures pour chercher les vecteurs marqués.

<a id="notion-make-edit-widget"></a>
> **Notion nouvelle — `meta = (MakeEditWidget = true)` : un vecteur qu'on déplace dans le viewport**
> Sur une propriété `FVector` (ou `FTransform`) d'un acteur, `UPROPERTY(EditAnywhere, meta = (MakeEditWidget = true))` dessine, quand l'acteur est sélectionné, un **losange** à cette position, avec son nom, qu'on attrape et déplace avec le gizmo habituel (W). La valeur est **relative à l'acteur** : déplacer l'acteur déplace tous ses points. En C++, on la convertit en position monde avec `GetActorTransform().TransformPosition(Position)`. Marche aussi pour un tableau de vecteurs ou un champ d'une structure dans un tableau (un losange par élément). (Ajoutée à `doc/notions.md`.)

`ACheminRonde` a aussi une icône **seulement dans l'éditeur** (`UBillboardComponent`) pour cliquer l'acteur dans le viewport : sinon un acteur sans forme ne se sélectionne que dans l'Organiseur.

<a id="notion-editor-only"></a>
> **Notion nouvelle — Composant « éditeur seulement » (`WITH_EDITORONLY_DATA`, `CreateEditorOnlyDefaultSubobject`)**
> Certaines choses ne servent qu'à l'éditeur (une icône, un repère). On les déclare entre `#if WITH_EDITORONLY_DATA` … `#endif` et on les crée avec `CreateEditorOnlyDefaultSubobject<T>()`, qui rend `nullptr` dans le jeu exporté : il faut donc tester le pointeur. Le jeu final ne contient ni la variable ni le composant. (Ajoutée à `doc/notions.md`.)

#### 2.3 Choix 2 — policiers posés dans le niveau et cachés, plutôt qu'apparus
Le policier est **posé à la main** à l'entrée de la maison : c'est son point de départ, visible dans le viewport (le level designer voit où il partira). Au `BeginPlay`, il se cache (`SetActorHiddenInGame(true)`) et coupe ses collisions (`SetActorEnableCollision(false)`) — voir [cacher plutôt que détruire](#notion-cacher-detruire). `DemarrerRonde()` le remontre, rallume ses collisions et le pose au sol.
Pourquoi pas le faire apparaître (`SpawnActor`) à la ronde ? Il faudrait une référence de classe (`BP_Policier`) dans chaque chemin ou dans la mission, et le départ deviendrait une donnée de plus (un point sans corps). Posé et caché : aucune classe à référencer, chaque instance se règle dans les Détails (son chemin, sa vitesse…), et le départ est exactement là où on le voit.
`AutoPossessAI = EAutoPossessAI::Disabled` : un pion posé dans le niveau reçoit sinon un contrôleur d'IA par défaut, inutile ici (pas d'IA au MVP).

<a id="notion-apawn"></a>
> **Notion nouvelle — `APawn` (pion) et `AutoPossessAI`**
> Un **pion** (`APawn`) est un acteur qui peut être **contrôlé** (par le joueur ou par une IA) ; `ACharacter` (le joueur) en est une version avec Character Movement. Le policier est un `APawn` simple : il se déplace lui-même (Tick), personne ne le contrôle. `AutoPossessAI` dit si le moteur lui donne un contrôleur d'IA tout seul (`PlacedInWorld` par défaut : à chaque pion posé dans le niveau) ; on le met à `Disabled`. `GetPawnViewLocation()` donne la position des yeux d'un pion (position + `BaseEyeHeight`) : c'est le point « tête » visé sur le joueur. (Ajoutée à `doc/notions.md`.)

#### 2.4 Choix 3 — le déplacement : Tick (justifié) et balayage de capsule
**Pourquoi un Tick ?** Un déplacement fluide se calcule à **chaque image** (position = vitesse × temps de l'image). Une minuterie qui se répèterait toutes les 0,016 s serait un Tick déguisé, sans être synchronisée avec l'affichage. Le Tick est [allumé à la demande](#notion-tick-a-la-demande) : éteint au départ (`bStartWithTickEnabled = false`), allumé par `DemarrerRonde`, éteint à la fin du chemin ou de la mission. Le **regard**, lui, n'a pas besoin de chaque image : une [minuterie](#notion-timer) toutes les `IntervalleRegard` (0,2 s).

**Machine à états** ([notion](#notion-machine-etats)) : `Cache → Marche ⇄ Arret`, `Marche ⇄ Bloque`, `→ Fini`. Le Tick ne fait que l'état courant.

**Marcher « au sol, sans traverser les objets »** (`Avancer`, à chaque pas) — le geste classique « monter, glisser, redescendre » :
1. On **soulève** la capsule de `HauteurMarche` (20 cm), puis on la fait **glisser à l'horizontale** du pas voulu avec `SweepSingleByChannel` (voir [Line Trace vs Sweep](#notion-line-trace-sweep)), sur le canal et avec les réponses de la capsule elle-même (profil *Pawn*) : murs, décor et joueur la bloquent (**correctif D033, §2.10 : les objets déplaçables sont traversés**) ; les volumes *Trigger* (zone Dehors, dépôt de la housse) non. Le sol, une marche ou une rampe **plus basse que 20 cm** passent dessous ; ce qui est plus haut bloque.
2. Si rien ne bloque, on **redescend** la capsule (second balayage vers le bas, 120 cm au plus) : pour un balayage, `Hit.Location` est **le centre de la forme au moment du contact**, donc exactement la position « posée sur le sol ». Le policier suit ainsi les rampes (la rampe `SM_Ramp11` monte de 1,3 cm par pas de 2,5 cm) et la marche de 10 cm du disque central.
3. Si quelque chose bloque : rien ne bouge, état **Bloque** ; il attend `DureeAttenteBloque` (1 s), réessaie, etc. Bloqué plus de `DureeMaxBloque` (8 s) sur le même point, **il renonce à ce point** et passe au suivant (log `il renonce au point N`). Sans pathfinding, c'est ce qui garantit que la ronde **se termine toujours** (le joueur qui bloque le passage ne gèle pas la mission).
- Seuls X et Y des points comptent : la hauteur vient du sol. On peut poser les points n'importe où au-dessus du sol.
- Un trajet d'une image est découpé en pas de 25 cm au plus (`PasMaximal`) : à vitesse ×20 (commande), on ne saute pas par-dessus un mur fin.
- Au départ, `PoserAuSol` descend la capsule sur le sol (de 100 cm au-dessus à 300 cm en dessous) : un policier posé un peu en l'air ou un peu enfoncé démarre bien.

**Se tourner** : `SetActorRotation(FMath::RInterpConstantTo(Actuelle, Cap, Dt, VitesseRotation))`, 360 °/s.

<a id="notion-rinterp"></a>
> **Notion nouvelle — Interpolation d'une rotation (`FMath::RInterpConstantTo` / `RInterpTo`)**
> Même idée que [`FInterpConstantTo`](#notion-finterpconstantto) / [`FInterpTo`](#notion-vinterpto), mais pour un `FRotator` : `RInterpConstantTo` tourne d'**au plus** `Vitesse × DeltaTime` degrés par image vers la cible (rotation régulière, durée connue), `RInterpTo` d'une fraction de l'écart restant (rapide puis lent). L'intérêt par rapport à une interpolation « à la main » des angles : elle prend **le plus court chemin** (de 350° vers 10°, elle tourne de 20°, pas de 340°). (Ajoutée à `doc/notions.md`.)

**Balayage aux arrêts** : pendant `DureeArret`, la tête tourne de `AngleBalayage × sin(2π × t / DureeArret)` : 0 → +60° → 0 → −60° → 0. Elle commence et finit en regardant devant elle, sans à-coup. Seul `PivotRegard` (tête + casquette) tourne ; le corps garde son cap. Le regard est aussi penché de `InclinaisonRegard` (15°) vers le bas, en permanence : c'est l'axe X de `PivotRegard` qui **est** la direction du regard, et la casquette (enfant du pivot) la montre.

#### 2.5 Choix 4 — le regard : cône, rayons, cibles
`Regarder()` (minuterie) ne fait rien hors phase Ronde. Pour chaque cible, `VoitActeur(Cible, Points)` :
1. **Portée** : distance yeux → point ≤ `PorteeVision` (1500 cm).
2. **Cône** : `DotProduct(direction vers le point, direction du regard) ≥ cos(DemiAngleVision)`.
3. **Rayon** : `LineTraceSingleByChannel(yeux → point, ECC_Visibility)` en ignorant le policier ([canaux](#notion-canaux-collision)). Le rayon est **libre** s'il ne touche rien, ou s'il touche la cible elle-même, ou un acteur attaché à elle (outil en main du joueur). Un seul rayon libre suffit.

<a id="notion-produit-scalaire"></a>
> **Notion nouvelle — Produit scalaire (*dot product*) et cône de vision**
> Le produit scalaire de deux vecteurs `A·B = Ax·Bx + Ay·By + Az·Bz`. Si les deux sont de **longueur 1**, il vaut le **cosinus de l'angle** entre eux : 1 = même direction, 0 = à angle droit, −1 = opposés. Un point est dans un cône de demi-angle 45° si l'angle entre « devant moi » et « vers le point » est ≤ 45°, donc si `cos(angle) ≥ cos(45°) ≈ 0,707`. En code : `FVector::DotProduct(VersPoint / Distance, Regard) >= FMath::Cos(FMath::DegreesToRadians(45))`. Pas d'angle à calculer (pas d'`acos`), et la même formule marche en 3D (haut / bas compris). Exemple : un point devant à droite à 30° donne 0,866 ≥ 0,707 → vu ; à 60°, 0,5 → pas vu. (Ajoutée à `doc/notions.md`.)

**Cibles « preuves »** — une seule source pour chaque règle, pas de copie de `SimulerRonde` :
- « la police peut-elle la voir ? » : `UEvidenceComponent::PeutEtreVueParPolice()` (Active, Directe, pas évacuée, pas déjà vue) — UV seulement : jamais vue ;
- « le joueur la porte-t-il ? » : `UMissionSubsystem::EstPorteParJoueur` (D028/D030) — ce qu'il porte n'est **pas** vu à part : on voit le joueur, et cela suffit ;
- « quel acteur regarder ? » : nouveau `UEvidenceComponent::GetActeurVisible()` — le propriétaire, sauf s'il est **caché et attaché** : on remonte jusqu'au premier parent visible. Un corps rangé dans la housse (caché, attaché à elle) → la housse (D029 : la housse pleine dans la maison est vue). Placée dans la preuve parce que c'est une règle sur **où se trouve** la preuve, que la fiche autorise (« aide à la visée ») ;
- « vue » : `MarquerVueParPolice()` (intensité figée, T007).
Deux points visés : le **centre** de la forme principale (la racine de la cible, ses [`Bounds`](#notion-bounds)), et un point **au-dessus** d'elle (`Bounds.Origin.Z + BoxExtent.Z + MargeAuDessusPreuve`, 3 cm). Pour une tache plate : le rayon vers le centre touche la tache elle-même (libre), celui du dessus s'arrête 3 cm au-dessus du sol (le sol ne le bloque pas). Une tache recouverte d'un objet (tapis, caisse) est cachée : l'objet arrête les deux rayons. On prend la **racine** et pas tout l'acteur : la housse a une grande boîte de dépôt invisible au-dessus d'elle qui fausserait le « dessus ».

**Cible « joueur »** : deux points, la tête (`GetPawnViewLocation`) et le centre (`GetActorLocation`). Vu → on note l'heure de jeu (`GetTimeSeconds`) du premier regard ; vu à chaque regard suivant jusqu'à `TempsAvantArrestation` (0,5 s) d'affilée → `SignalerArrestation()` ; un seul regard sans le voir remet à zéro. Avec un regard toutes les 0,2 s : vu à 0 ; 0,2 ; 0,4 ; 0,6 → arrêté à 0,6 s. Le temps est mesuré en secondes (pas en nombre de regards) : changer `IntervalleRegard` ne change pas la tolérance. Chaque policier a sa propre tolérance.

**Debug** (`bAfficherDebugVision`, commande `Nettoyeur.Ronde.Debug`) : à chaque regard, cône jaune (`DrawDebugCone` : origine, direction, longueur, demi-angles en **radians**, nombre de côtés), rayons verts (libres) ou rouges (bloqués, jusqu'au point touché), et chemin ; durée de vie = `IntervalleRegard`, donc rien de permanent. Voir [`DrawDebugLine`](#notion-ue-log-drawdebug).

Pas de lumière, d'ombre, de bruit ni de poursuite (hors MVP).

#### 2.6 Choix 5 — branchement sur la mission
- `LancerRonde` : phase Ronde, puis si le joueur **ne** s'est **pas** échappé, `DemarrerRonde()` sur chaque `APolicier` du niveau ([`TActorIterator`](#notion-tactoriterator), une seule fois par partie) ; ceux qui démarrent (un chemin avec au moins un point) vont dans `PoliciersEnRonde` ([pointeurs faibles](#notion-tweakobjectptr)). **Aucun** policier prêt → `SimulerRonde()` + `TerminerRonde()`, **exactement** le code de T007 : un niveau sans policier se comporte comme avant. S'échapper **avant** la ronde : ronde simulée entière, comme en T007 (les policiers ne partent pas).
- `SignalerFinChemin(Policier)` : retire ce policier (et ceux qui n'existent plus) ; liste vide → `TerminerRonde()` → raison `RondeTerminee`.
- Arrestation : `SignalerArrestation()` (inchangé) → `Terminer(Arrete)`.
- S'échapper **pendant** la ronde : `Echapper()` (inchangé) → `SimulerRonde()` fait voir ce que les policiers n'ont pas encore vu, sans ce que le joueur emporte → `TerminerRonde()` → `Echappe`.
- `Terminer` (toute fin) appelle `ArreterPoliciers()` : minuterie du regard coupée, Tick éteint ; ils restent visibles là où ils sont.
- Pendant la ronde, `ActionsJoueurPermises` reste **faux** (T009, inchangé) : rien ne s'évacue, la housse ne range plus, le sang ne coule plus. Le **nettoyage**, lui, n'a jamais consulté la phase : le joueur peut continuer à nettoyer, comme le veut la fiche. Une preuve nettoyée **avant** d'être vue n'est plus `Active` : elle ne sera pas vue. Nettoyée **après** : elle reste vue avec l'intensité du moment où elle a été vue (règle T007).

#### 2.7 Choix 6 — HUD
`UWidgetHudMission` est maintenant visible pendant le Nettoyage **et** la Ronde. En Ronde, le même `TexteChrono` affiche `TexteRonde` (« La police inspecte… », réglable dans le Blueprint). Pas de nouveau widget ni de graphe : `WBP_HudMission` n'a rien à changer. `GererChangementChrono` n'écrit le chrono que pendant le Nettoyage (prudence : il ne peut pas écraser le texte de la ronde).

#### 2.8 Apparence du policier (créée en C++, couleurs dans le Blueprint)
Comme le corps et la housse (D030), les formes sont créées dans le constructeur, en **NoCollision** (décor : ni la visée, ni les rayons, ni le balayage ne les voient) :
| Composant | Forme du moteur | Position relative (cm) | Échelle | Taille réelle |
|---|---|---|---|---|
| `Capsule` (racine) | capsule | — | 1 | rayon 35, hauteur 180 (demi-hauteur 90) |
| `MeshCorps` | `Cylinder` | (0 ; 0 ; −17,5) | (0,6 ; 0,6 ; 1,45) | Ø 60, 145 de haut, du sol à 55 au-dessus du centre |
| `PivotRegard` (yeux) | — | (0 ; 0 ; 70) = 160 cm du sol | — | tourne : balayage + 15° vers le bas |
| `MeshTete` (enfant du pivot) | `Sphere` | (0 ; 0 ; 0) | 0,3 | Ø 30 |
| `MeshCasquette` (enfant du pivot) | `Cube` | (8 ; 0 ; 13) | (0,4 ; 0,32 ; 0,08) | 40 × 32 × 8, dépasse de 13 cm devant le visage |
Le Blueprint `BP_Policier` ne règle que les **matériaux** (bleu). Formes et tailles restent modifiables dans le Blueprint si besoin.

#### 2.9 Commandes console (hors Shipping)
- `Nettoyeur.Ronde.Etat` : phase, nombre de policiers (« ronde simulée » s'il n'y en a pas), une ligne par policier (état, point courant / total, arrêt, position, preuves vues, joueur vu, vitesse, debug), puis chaque preuve vue par la police et le score vu.
- `Nettoyeur.Ronde.Debug [0|1]` : cône, rayons et chemin (sans argument : bascule).
- `Nettoyeur.Ronde.Vitesse <x>` : marche × x et arrêts ÷ x (borné 0,1 – 20). Utilisable avant la ronde (les policiers existent déjà, cachés). Le regard garde son rythme réel (0,2 s) et la tolérance d'arrestation aussi.
- Existantes : `Nettoyeur.Mission.FinChrono` (lance la ronde), `Nettoyeur.Mission.Duree <s>`, `Nettoyeur.Mission.Echapper`, `Nettoyeur.Mission.Etat`, `Nettoyeur.ListePreuves`, `Nettoyeur.Housse`, `Nettoyeur.TestRanger`.

### 3. Configuration
Aucune. `UCapsuleComponent`, `UBillboardComponent`, `DrawDebugHelpers.h`, `EngineUtils.h` sont dans le module Engine déjà lié ; aucun `.ini`.

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi (éditeur ouvert par le développeur, consigne). La procédure pour `editeur-contenu` (`BP_Policier`, chemin, mur-cachette, valeurs) et la procédure de test sont dans la fiche `doc/taches/T010-ronde-police.md`. **Aucun geste non scriptable pour le développeur** : pas de graphe Blueprint, pas de Concepteur de widget (le HUD garde son texte).

### 5. Compilation et tests
- Compilation : **non faite** (éditeur ouvert, consigne : pas de Build.bat). La tâche **ajoute des classes** (`APolicier`, `ACheminRonde`, `FPointRonde`, `EEtatPolicier`), des `UPROPERTY`/`UFUNCTION` (`TexteRonde`, `GetActeurVisible`, `GetNombrePoliciersEnRonde`) : Live Coding ne suffit pas, **fermer l'éditeur puis `Build.bat`** (`CLAUDE.md` §7).
- `.h` modifiés : `EvidenceComponent.h`, `MissionSubsystem.h`, `WidgetHudMission.h` ; créés : `Policier.h`, `CheminRonde.h`.
- Vérifié dans les sources du moteur 5.7 : `MakeEditWidget` dans un tableau de structures (`LegacyEdModeWidgetHelpers.cpp`), `APawn::AutoPossessAI` (défaut `PlacedInWorld`), `DrawDebugCone` (angles en radians), `FMath::RInterpConstantTo`, `UBillboardComponent` (icône par défaut `S_Actor`).
- Fichiers sources en UTF-8, fins de ligne CRLF comme le reste du dépôt (diff sans bruit).
- Tests : à faire par `qa` (procédure et valeurs attendues dans la fiche).

### 6. Git
- Branche `tache/T010-ronde-police`. Pas de commit de ma part (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
- Code **écrit, non compilé**. Statut de la fiche : « Code écrit, à compiler ».
- **Comportement validé préservé** : niveau sans policier → ronde simulée T007 (même code) ; S'échapper avant la ronde → T007 ; bilan, score, `EstPorteParJoueur`, zone Dehors, housse, outils, Grab / Pull / lancer non touchés.
- **Pour l'orchestrateur — proposition D :** « chemin = liste de points `MakeEditWidget` avec case arrêt (pas de spline) ; policiers posés dans le niveau, cachés jusqu'à la ronde ; déplacement par Tick allumé à la demande + balayage de capsule soulevée de 20 cm (marches et rampes), bloqué → attente 1 s, renonce au point après 8 s ; regard par minuterie, 2 rayons (centre + 3 cm au-dessus) vers l'acteur visible de la preuve (`GetActeurVisible` : la housse pour son contenu), regard penché de 15° ; tolérance joueur mesurée en secondes, par policier ; HUD = même texte. »
- Choix ajoutés à la fiche, à valider : `InclinaisonRegard` (15°, sinon une tache à moins de 1,6 m des pieds est hors du cône), `DureeMaxBloque` (8 s, pour que la ronde finisse toujours), `HauteurMarche` (20 cm). *Mis à jour par D033 : les objets déplaçables sont traversés, voir le correctif ci-dessous.*
- Risques de compilation : voir le rapport ; aucun connu.

### Pièges / gestes clés (pour le Fil pédagogique)
- **Geste clé** : un cône de vision = un **produit scalaire** comparé au cosinus du demi-angle, puis un **rayon** pour savoir si rien ne cache la cible.
- **Piège** : viser le **centre** d'une tache plate au sol peut faire toucher le sol avant elle ; geste : viser aussi un point quelques centimètres **au-dessus**.
- **Piège** : un objet caché et attaché (corps dans la housse) ne se voit pas lui-même ; geste : regarder son **premier parent visible**.
- **Geste clé** : marcher « au sol » sans NavMesh = soulever, glisser (sweep), redescendre ; ce qui dépasse la hauteur de marche bloque.
- **Piège** : sans pathfinding, un policier bloqué pour toujours gèle la mission ; geste : un temps maximal après lequel il renonce au point.
- **Geste clé** : Tick seulement pour ce qui change à chaque image (la marche), minuterie pour le reste (le regard, 5 fois par seconde).
- **Piège** : une tolérance comptée en **nombre de regards** changerait avec l'intervalle ; geste : la mesurer en **secondes** de jeu.
- **Piège** : un pion posé dans le niveau reçoit un contrôleur d'IA par défaut ; geste : `AutoPossessAI = Disabled`.
- **Piège (R1, QA)** : si les objets que le joueur peut déplacer arrêtent le policier, une caisse posée sur son chemin sabote la ronde. Geste : un balayage qui **ignore** ce qui simule la physique (`IsSimulatingPhysics` → `AddIgnoredComponent`, puis on recommence).
- **Piège (R5, QA)** : ignorer un objet dans ses propres **requêtes** ne suffit pas : si la capsule existe aussi dans la **physique**, le moteur pousse l'objet qu'elle traverse. Geste : `Collision Enabled = QueryOnly` pour un acteur déplacé « à la main » qui ne doit rien pousser.
- **Piège (R2, QA)** : un acteur attendu par un autre (la mission attend chaque policier) qui disparaît doit le **prévenir** dans son `EndPlay`, sinon l'attente ne finit jamais ; seulement pour `EEndPlayReason::Destroyed`, pas à la fermeture du jeu.

### Correctif après QA (R1, R2, R4, R5 ; décision D033) — 2026-12-11
**Fichier modifié :** `Source/Nettoyeur/Police/Policier.cpp` **seulement**. Aucun `.h`, aucune `UPROPERTY`/`UFUNCTION` : **Live Coding suffit** (`Ctrl+Alt+F11`, éditeur ouvert).

**R1 → D033 : le policier traverse les objets déplaçables.** Constat QA : une caisse posée sur le chemin bloquait le policier 8 s puis lui faisait sauter un point (ronde « sabotable »). Décision du développeur : seuls les murs et le décor fixe l'arrêtent.
- Nouvelle fonction locale `BalayerSansObjetsDeplacables` (namespace anonyme de `Policier.cpp`) qui remplace les trois `SweepSingleByChannel` de la marche (`Avancer` : balayage horizontal **et** descente vers le sol ; `PoserAuSol`) :
  ```cpp
  for (int32 Essai = 0; Essai <= MaxObjetsTraverses; ++Essai)
  {
      if (!Monde.SweepSingleByChannel(Impact, Depart, Arrivee, Rotation, Canal, Forme, Parametres, Reponses))
          return false;                                   // libre
      UPrimitiveComponent* Touche = Impact.GetComponent();
      if (!Touche || !Touche->IsSimulatingPhysics())
          return true;                                    // mur, sol, décor, joueur : bloqué
      Parametres.AddIgnoredComponent(Touche);             // objet déplaçable : traversé, on recommence
  }
  return true;
  ```
- **Critère « déplaçable » = le composant simule la physique** (`IsSimulatingPhysics`) : caisses de test, corps, parties, housse, outils posés, couteau. C'est la définition même d'« objet qu'on peut pousser ou porter » dans le jeu ; pas de liste de classes à tenir à jour. `FCollisionQueryParams::AddIgnoredComponent` ajoute un composant à ignorer **pour cette requête seulement** (les paramètres sont copiés dans la fonction). Une requête « Multi » ne servirait pas : elle s'arrête elle aussi au premier objet bloquant.
- Descente au sol : elle ignore aussi ces objets, donc le policier ne **monte** pas sur une caisse, il la traverse en restant au sol.
- Conséquences : le **corps cloué** ne simule pas (il est fixé), mais sa boîte fait 21,5 cm de haut : le policier l'**enjambe** (pas de 20 cm + bas arrondi de la capsule, constaté par la QA). Ce n'est donc pas un obstacle. `DureeAttenteBloque` / `DureeMaxBloque` restent pour les vrais obstacles (le joueur qui barre le passage, un mur mal placé). ~~Un objet traversé peut être légèrement repoussé~~ : **faux**, voir R5 ci-dessous.
- **Le regard ne change pas** (D033) : un objet entre le policier et une preuve la cache toujours ; l'objet tenu par le joueur peut le cacher (R3, voulu).

**R2 : policier détruit pendant la ronde.** `EndPlay` : si l'état était Marche, Arrêt ou Bloqué **et** `EndPlayReason == EEndPlayReason::Destroyed` ([notion](#notion-endplay-reason)), il appelle `UMissionSubsystem::SignalerFinChemin(this)` (log `detruit pendant la ronde`) : s'il était le dernier, la ronde se termine (`RondeTerminee`). Pas à l'arrêt du PIE ni au changement de niveau (on ne termine pas une mission pendant que le monde se ferme). `EndPlay` appelle aussi `ArreterRonde()`.

**R4 : « Joueur vu = oui » après l'arrestation.** `ArreterRonde()` remet `HeureDebutJoueurVu` à −1 : après la fin de la mission, `Nettoyeur.Ronde.Etat` affiche `Joueur vu = non`. Cosmétique.

**R5 (QA) : le policier poussait les objets au lieu de les traverser.** Constat : la housse déplacée de ≈ 2,2 m, le corps traîné de ≈ 1,5 m, la caisse basculée. Cause : le balayage ignorait bien ces objets, mais la capsule (profil *Pawn*, collision *QueryAndPhysics*) existait aussi **dans la simulation physique** ; `SetActorLocation` la plaçait dans l'objet, et le moteur physique repoussait cet objet à chaque image.
- Correctif (`Policier.cpp` seulement) : `Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly)`, dans le constructeur **et** au `BeginPlay`. Le `BeginPlay` est la garantie : il s'applique à l'instance déjà posée dans `Lvl_FirstPerson` et à un Blueprint qui aurait surchargé le réglage, sans dépendre de la propagation du défaut C++ (et Live Coding ne refait pas les objets par défaut).
- Pourquoi *QueryOnly* plutôt que « *PhysicsBody* → *Ignore* » : les objets déplaçables n'ont pas tous le même type d'objet (profil *PhysicsActor* = *PhysicsBody* pour le corps et la housse, mais certains objets de test ont une collision *Custom* dont le type d'objet peut différer ; je ne l'ai pas relevé un par un). Couper un canal aurait demandé de les vérifier un par un, et le moindre nouvel objet aurait pu être oublié. *QueryOnly* retire la capsule de la physique **quel que soit** le type de l'objet : aucun objet simulé ne peut plus la heurter ni être poussé.
- Ce qui ne change pas : les **réponses par canal** du profil *Pawn* restent les mêmes. Les balayages de marche (des requêtes) bloquent toujours sur les murs, le décor et le joueur. Le **Character Movement** du joueur fait lui aussi des requêtes : le joueur bute toujours sur le policier. Les rayons du regard (canal *Visibility*) ne sont pas touchés. `SetActorEnableCollision` (caché / visible) agit au niveau de l'acteur et ne remet pas la physique.

<a id="notion-collision-enabled"></a>
> **Notion nouvelle — *Collision Enabled* : `QueryOnly`, `PhysicsOnly`, `QueryAndPhysics`**
> La collision d'un composant a deux usages séparés : les **requêtes** (rayons, balayages, chevauchements, et le Character Movement, qui avance par balayages) et la **simulation physique** (objets qui tombent, se heurtent, se poussent). `ECollisionEnabled::QueryOnly` garde le premier et retire le second : le composant arrête les rayons et le joueur, mais les objets physiques le traversent sans le sentir et sans être poussés. Le profil *Trigger* est d'ailleurs en *QueryOnly*. Dans l'éditeur : Détails → *Collision* → *Collision Presets* → *Custom* → *Collision Enabled*. (Ajoutée à `doc/notions.md`.)

**R3 : rien** (D033 : se cacher derrière l'objet tenu est voulu).


### Correctif « texte du verdict » (demande du développeur) — 2026-12-11
**Problème.** Le développeur, resté caché toute la ronde, a lu « MISSION ÉCHOUÉE », « La police a terminé sa ronde. » et « Score final (vu par la police) : 66,7 % » et a cru avoir été **vu**. La logique était juste (échec car 66,7 % > seuil 25 %, D025), mais l'écran ne disait pas **pourquoi**.

**Fichiers :** `Source/Nettoyeur/Mission/WidgetResultat.h` et `.cpp`. **Un `.h` change** (trois `UPROPERTY` nouvelles) : **fermer l'éditeur et compiler avec `Build.bat`**, Live Coding ne suffit pas.

**Ce qui change.**
- Trois textes réglables (*Resultat | Textes*, comme les autres, modifiables dans les *Class Defaults* de `WBP_Resultat`) :
  - `TexteVerdictArrete` : « Échec : la police t'a vu. » ;
  - `TexteVerdictEchecScore` : « Échec : la police a trouvé trop de preuves ({Score} % > seuil {Seuil} %). » + à la ligne « Toi, elle ne t'a pas vu. » ;
  - `TexteVerdictSucces` : « Réussite : la police n'a pas trouvé assez de preuves ({Score} % ≤ seuil {Seuil} %). »
- `AfficherResultat` choisit le verdict avec **la même règle** que `UMissionSubsystem::CalculerResultat` (D025) : raison `Arrete` → verdict « vu » ; sinon `bSucces` → réussite, sinon échec sur le score. Rien n'est recalculé : on lit `Raison` et `bSucces` du bilan. Le verdict est lui-même un format : on le remplit avec les mêmes arguments (`{Score}`, `{Seuil}`, une décimale), puis il devient l'argument `{Verdict}` de `FormatDetails`.
- `FormatDetails` : nouvelle ligne `{Verdict}` juste sous `{Raison}` ; « Score final (vu par la police) » devient « **Score des preuves vues par la police** » ; « Preuves vues par la police » ne change pas. La raison « Tu as été arrêté par la police. » est gardée.
- Une seule phrase de cause par cas : l'arrestation garde sa raison **et** son verdict (« la police t'a vu ») ; une fuite qui échoue sur le score reçoit le verdict « trop de preuves… Toi, elle ne t'a pas vu » (vrai : il est parti sans être vu).

**Vérifications dans l'éditeur (lecture seule, MCP).**
- Les valeurs de `WBP_Resultat` (objet par défaut de `WBP_Resultat_C`) sont **identiques** aux valeurs du C++ ; dans le fichier `WBP_Resultat.uasset`, ni le nom `FormatDetails`, ni les textes, ni « Score final » n'apparaissent : **le Blueprint ne surcharge aucun texte**, les nouveaux défauts C++ s'appliqueront tels quels. Équivalent manuel : ouvrir `WBP_Resultat` → **Class Defaults** → *Resultat | Textes* : aucune flèche jaune « Réinitialiser » à côté des textes.
- Place : `TexteDetails` est en police **26** dans une Vertical Box centrée (fiche T007, G3). Avec le verdict sur une ligne, ou sur deux en cas d'échec sur le score, l'écran a 11 lignes de détails (≈ 11 × 36 px) + titre 56 + bouton : environ 600 px, ce qui tient en 1080 et en 720 (Unreal réduit l'interface avec la hauteur de la fenêtre). La ligne la plus longue (~75 caractères, verdict d'échec) fait environ 1100 px en police 26 : elle tient en 1920. **Si elle déborde en fenêtré**, geste du développeur : `WBP_Resultat` → Concepteur → `TexteDetails` → *Apparence → Police → Taille* = **22**, ou cocher *Retour à la ligne automatique (Auto Wrap Text)*. Je ne l'ai pas changé (non constaté).

**Piège / geste clé (Fil pédagogique).** Un écran de résultat doit dire **pourquoi**, pas seulement **quoi** : « échoué » + un pourcentage laisse le joueur deviner la cause, et il devine souvent mal. Geste : une phrase de verdict qui nomme la cause et la compare au seuil.


### Ajout « réticule » (demande du développeur) — 2026-12-11
**Objectif :** un petit carré au centre de l'écran pour savoir où l'on vise.
**Fichiers :** `Source/Nettoyeur/WidgetReticule.h/.cpp` (**créés**, `UWidgetReticule`) ; `Source/Nettoyeur/PersonnageNettoyeur.h/.cpp` (**modifiés** : création, retrait, masquage). **Deux `.h`** (un nouveau, `PersonnageNettoyeur.h` modifié) : fermer l'éditeur, `Build.bat`.

**Où et pourquoi.** Un widget à part, **dessiné entièrement par le C++**, créé par le personnage avec la ceinture et le HUD (`PreparerInterfaceJoueur` → `CreerWidgetReticule`) :
- `WBP_Interaction` est créé par le graphe Blueprint du personnage et cache ses éléments quand rien n'est visé ; `UWidgetHudMission` se cache hors des phases Nettoyage / Ronde, donc dans un niveau de test sans mission. Y ajouter le réticule aurait obligé à changer leurs règles d'affichage, ou à poser un élément dans leur Concepteur.
- Un widget à lui : présent en mission **et** sans mission (le personnage le crée toujours), aucun Concepteur, aucun Widget Blueprint (`ClasseWidgetReticule` = la classe C++ par défaut, réglée dans le constructeur du personnage), et une seule règle de masquage : `GererFinMission` le passe en *Collapsed* quand l'écran de résultat s'affiche. Le menu principal n'a pas de personnage : pas de réticule. `EndPlay` le retire comme les autres widgets. En *HitTestInvisible* : il ne prend jamais un clic.
- *(Forme et réglage `Taille` remplacés en T014, voir plus haut.)* Réglages (`UPROPERTY`, catégorie *Reticule*) : `Taille` 5, `Couleur` blanc à 0,8 d'opacité, `EpaisseurContour` 1, `CouleurContour` noir à 0,5 (lisible sur un mur clair). Pour les changer sans C++ : Widget Blueprint enfant de `WidgetReticule` (Class Defaults), choisi dans *Classe Widget Reticule* du personnage.

<a id="notion-nativepaint"></a>
> **Notion nouvelle — Dessiner un widget en C++ : `NativePaint` et `FSlateDrawElement::MakeBox`**
> Un `UUserWidget` peut se dessiner lui-même, sans élément dans le Concepteur, en redéfinissant `NativePaint(Args, AllottedGeometry, …, OutDrawElements, LayerId, …) const`. `AllottedGeometry` est la zone du widget (tout l'écran pour un widget ajouté au viewport : `GetLocalSize() × 0,5` = le centre). `FSlateDrawElement::MakeBox(OutDrawElements, Couche, AllottedGeometry.ToPaintGeometry(Taille, FSlateLayoutTransform(Position)), Pinceau, ESlateDrawEffect::None, Couleur)` ajoute un rectangle à la liste de dessin ; le pinceau `FCoreStyle::Get().GetBrush("WhiteBrush")` est un blanc uni que la couleur teinte. Chaque élément dessiné au-dessus d'un autre prend une **couche** de plus (`++Couche`), et la fonction rend la dernière couche utilisée. C'est appelé à chaque image d'affichage : n'y mettre que du dessin, aucun calcul de jeu. Une classe C++ de widget sans Widget Blueprint se crée normalement avec `CreateWidget<UWidgetReticule>(Controleur, UWidgetReticule::StaticClass())`. (Ajoutée à `doc/notions.md`.)

**Piège / geste clé (Fil pédagogique).** Pour un élément d'interface qui doit être là « tout le temps », ne pas le greffer sur un widget qui a ses propres règles d'apparition (prompt, chrono) : lui donner son propre widget, et une seule règle pour le cacher.

---

## T009 — Corps et housse mortuaire (code) — 2026-12-10

**Objectif :** mettre le corps dans le jeu (proxy en formes de base, état en données : poignardé, décapité, démembré, cloué), ses parties éparpillées, le sang qui coule quand on les déplace hors housse, **une** housse qu'on ouvre / ferme / traîne et qui évacue tout son contenu dehors, et le décrochage d'un corps cloué au pied-de-biche.
**Étape du GDD :** §5.3, §5.4, §6, §8 ; D024, D027, D029 ; Sprint 1.
**Branche :** `tache/T009-corps-housse`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Corps/EtatCorpsDataAsset.h` — **créé** — `UEtatCorpsDataAsset` (`DA_EtatCorps_*`) : nom, description, `bCloue`, `GraviteSupplementaire`, visibilité tête / bras / jambes.
- `Source/Nettoyeur/Corps/Corps.h/.cpp` — **créés** — `ACorps` : proxy (boîte physique + 8 formes décoratives), état, cloué, `Decrocher`, gravité de l'état ; catégorie de log `LogCorps` ; commandes `Nettoyeur.Corps`, `Nettoyeur.TestDecrocher`.
- `Source/Nettoyeur/Corps/PartieCorps.h/.cpp` — **créés** — `APartieCorps` : objet physique [Grab, Launch], preuve, saignement, masse réglable.
- `Source/Nettoyeur/Corps/ComposantSaignement.h/.cpp` — **créés** — `UComposantSaignement` : une tache de sang (preuve créée par le joueur) tous les 150 cm parcourus, plafond 20, arrêt dans la housse.
- `Source/Nettoyeur/Corps/Housse.h/.cpp` — **créés** — `AHousse` : ouvrir / fermer (E), ranger un corps ou une partie déposé dedans, facteur de vitesse pleine, `EvacuerContenu` ; commandes `Nettoyeur.Housse [ouvrir|fermer]`, `Nettoyeur.TestRanger <nom>`. **Correctif R1 (après QA)** : `Housse.cpp` seul — `Fermer()` redemande aux zones Dehors chevauchées d'appliquer leurs règles (voir 2.10).
- `Source/Nettoyeur/Mission/ComposantDepot.h/.cpp` — **créés** — `UComposantDepot` : **la mécanique de dépôt de T008, extraite de `AZoneDehors`** (entrée examinée au passage suivant des minuteries, surveillance des objets tenus, `CacherActeur`), partagée par la zone Dehors et la housse.
- `Source/Nettoyeur/Mission/ZoneDehors.h/.cpp` — **modifiés** — la détection passe par `UComposantDepot` (code déplacé, comportement identique) ; la propriété `IntervalleVerification` de la zone est maintenant sur le composant `Depot` ; housse fermée → contenu évacué, housse ouverte → refus « Ferme la housse d'abord » (`TexteHousseOuverte`) ; housse vide → refus « La housse est vide » (`TexteHousseVide`, D030) ; une preuve n'est candidate que si elle est **transportable** (profil Grab ou Pull).
- `Source/Nettoyeur/Mission/MissionSubsystem.h/.cpp` — **modifiés** — `EstPorteParJoueur` compte aussi un objet **attaché à l'objet tenu** (contenu de la housse traînée) ; nouvelle règle commune `ActionsJoueurPermises` (phase Aucune ou Nettoyage).
- `Source/Nettoyeur/InteractionTypes.h` — **modifié** — valeur `Decrocher` ajoutée **à la fin** de `EInteractionType`.
- `Source/Nettoyeur/InteractionComponent.h/.cpp` — **modifiés** — délégué `OnPullRefuse` (Pull refusé car la cible ne simule pas : corps cloué) et `SignalerChangementCible()` (rediffuse `OnFocusChanged` quand la cible change d'état sans que la visée bouge).
- `Source/Nettoyeur/PersonnageNettoyeur.h/.cpp` — **modifiés** — E : Décrocher (corps cloué) ou Utiliser (bouton, **housse**) ; abonnement à `OnPullRefuse` → message « Il est cloué au sol ».
- `Source/Nettoyeur/WidgetInteraction.h/.cpp` — **modifiés** — ligne Utiliser de la housse, ligne Décrocher (« E : Décrocher (Pied-de-biche) » / « Il faut un pied-de-biche ») avec secours si la table de `WBP_Interaction` n'a pas la ligne, barre de progression du décrochage.
- `Source/Nettoyeur/Outils/InventaireComponent.cpp` — **modifié** — la vitesse de marche est multipliée par `AHousse::GetFacteurVitesse()` quand on traîne la housse ; recalculée au début et à la fin de chaque tenue.
- **Non modifiés :** `Evidence/*` (aucun nouveau champ : `bEvacuableSeul`, `Contenant`, `HorsZone`, `CreerPreuve` suffisent), `Outils/Outil.*`, `Outils/ToolDataAsset.h`, `ComposantNettoyage.*`, `Nettoyeur.Build.cs`, aucun asset, aucun `.ini`.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
ACorps (Pull, Decrocher)      APartieCorps (Grab, Launch)
  ├ UEvidenceComponent (Corps 10 + état)   ├ UEvidenceComponent (PartieCorps 4)
  └ UComposantSaignement ──────────────────┴─> CreerPreuve(DA_TypePreuve_Sang) tous les 150 cm
AHousse (Pull, Utiliser)
  └ ZoneDepot + UComposantDepot ──OnObjetDepose──> RangerSiPossible : caché, attaché, Contenant, ne saigne plus
AZoneDehors
  └ Boite + UComposantDepot ──OnObjetDepose──> EvacuerSiPossible
        housse fermée → EvacuerContenu (HorsZone pour chaque preuve) + housse cachée
        housse ouverte → « Ferme la housse d'abord »
E  → corps cloué : Decrocher (3 appuis, pied-de-biche) | bouton / housse : Utiliser
R  → corps cloué : Pull refusé → OnPullRefuse → « Il est cloué au sol »
```

#### 2.2 Le proxy du corps : une boîte physique, des formes décoratives
Le corps est **un seul corps physique** : `CorpsPhysique`, un `UBoxComponent` racine de 162 × 60 × 22 cm (demi-taille 81 × 30 × 11) qui simule la physique (masse imposée `MasseKg` = 70 kg au `BeginPlay`, profil *PhysicsActor*). Huit `UStaticMeshComponent` lui sont attachés : tronc (cube), tête (sphère), deux bras, deux jambes (cylindres couchés), deux clous (cylindres debout). Tous en **NoCollision** : la visée, la physique et les volumes ne voient que la boîte.

Pourquoi une boîte invisible et pas le tronc comme racine ? Deux raisons :
1. Les formes ont chacune leur échelle (tronc 0,55 × 0,38 × 0,20, bras 0,1 × 0,1 × 0,6…). Si le tronc mis à l'échelle était la racine, ses enfants hériteraient de **son** échelle : un bras à 0,6 dans un tronc à 0,2 deviendrait minuscule (voir la notion ci-dessous).
2. La boîte couvre le corps **entier** (tête et pieds compris) : on vise le corps n'importe où, il ne passe pas à moitié dans un mur, et il entre dans la housse dès que n'importe quelle partie y est.

Mesures (cm, repère du corps : tête vers +X, dos au sol, Y− = gauche) : tête sphère 22 au centre X = +70 ; tronc 55 × 38 × 20 au centre X = +31,5 ; bras 60 × Ø10 au centre (27 ; ±24) ; jambes 85 × Ø14 au centre (−38,5 ; ±10) ; clous 30 × Ø3 debout dans chaque main (−3 ; ±24 ; +5). Le cylindre du moteur est debout (axe Z) : un tangage (*Pitch*) de 90° le couche le long de X.

<a id="notion-echelle-heritee"></a>
> **Notion nouvelle — L'échelle d'un parent est transmise à ses enfants**
> Un composant attaché exprime sa position, sa rotation et son échelle **dans le repère de son parent**. Si le parent a une échelle (0,55 ; 0,38 ; 0,2), un enfant à l'échelle 1 apparaît lui aussi écrasé, et son décalage de 70 cm devient 70 × 0,55 = 38,5 cm. Règle pratique : la **racine** d'un acteur fait de plusieurs formes garde l'échelle **1** (une boîte de collision dont la taille se règle par *Box Extent*, pas par l'échelle), et chaque forme visible porte sa propre échelle. (Ajoutée à `doc/notions.md`.)

<a id="notion-soudure-physique"></a>
> **Notion nouvelle — Formes attachées à un corps physique : « soudées » ou non (*weld*)**
> Quand un composant **avec collision physique** est attaché à un composant qui simule, Unreal le **soude** (*weld*) : ses formes de collision s'ajoutent au corps physique du parent (même masse, même mouvement). Un composant en **NoCollision** ou **QueryOnly** (ex. profil *Trigger*) n'est **jamais** soudé (vérifié dans `UPrimitiveComponent::WeldToImplementation` du moteur 5.7) : il suit simplement la position du parent, sans masse ni contact. C'est ce qu'on veut pour les formes décoratives du corps (NoCollision) et pour la boîte de dépôt de la housse (Trigger). De même, `AttachToComponent` avec `FAttachmentTransformRules::KeepWorldTransform` ne soude pas (`bWeldSimulatedBodies` = faux) : le corps rangé dans la housse ne change pas sa masse. (Ajoutée à `doc/notions.md`.)

#### 2.3 L'état en données et `OnConstruction`
`UEtatCorpsDataAsset` est une donnée seule ([Data Asset](#notion-data-asset)). `ACorps` en lit :
- la visibilité de la tête, des bras et des jambes (`AppliquerApparence` : `SetVisibility`) ;
- `bCloue`, **recopié** dans la variable propre du corps. Le Data Asset n'est **jamais** modifié en jeu : il est partagé par tous les corps de cet état, et une modification faite en PIE resterait dans l'asset ouvert dans l'éditeur ;
- `GraviteSupplementaire` : ajoutée **avant** `Super::BeginPlay()`. `Super::BeginPlay` lance le `BeginPlay` des composants, donc l'enregistrement de la preuve au registre ; la gravité doit être juste dès la première valeur du score. On passe la preuve en `bSurchargerGravite` (sinon la recopie du type, D020, remettrait 10).

<a id="notion-onconstruction"></a>
> **Notion nouvelle — `OnConstruction` (le *Construction Script* en C++)**
> `virtual void OnConstruction(const FTransform& Transform) override;` est appelée **dans l'éditeur** chaque fois qu'on place l'acteur, qu'on le déplace ou qu'on change une propriété dans les Détails, et à l'apparition de l'acteur en jeu. C'est l'équivalent C++ du graphe *Construction Script* d'un Blueprint. Ici, changer *Etat Corps* dans les Détails montre **tout de suite** un corps sans tête ou avec des clous : le level designer voit ce qu'il place. On n'y met que de l'apparence (pas de minuterie, pas de registre : on est peut-être dans l'éditeur). (Ajoutée à `doc/notions.md`.)

#### 2.4 Le sang qui coule : un composant, écrit une fois
`UComposantSaignement` est ajouté par le constructeur de `ACorps` **et** de `APartieCorps` : même comportement, données différentes (on peut régler distance et plafond dans chaque Blueprint).
- Une [minuterie](#notion-timer) qui se répète (0,1 s) mesure le chemin parcouru par l'acteur depuis la mesure précédente. Un déplacement de moins de 1 cm (`DeplacementMinimal`) est ignoré : c'est un tremblement de la physique, pas un déplacement.
- Au-delà de `DistanceEntreTaches` (150 cm) : rayon vers le bas depuis le centre de l'objet (on ignore l'objet, le joueur, et les objets physiques touchés, comme la recherche du sol du Pull), puis `UEvidenceSubsystem::CreerPreuve(TypePreuveSang, …, bCreeParJoueur = vrai)` à 1 cm au-dessus du point touché. Pas de sol (objet lancé haut) : on garde la distance et on réessaie à la mesure suivante.
- Remise à 0 de la distance après chaque tache (pas `-= 150`) : un grand saut d'un coup ne pose jamais plusieurs taches au même endroit.
- Au plafond `MaxTachesCreees` (20) ou au rangement dans la housse (`Arreter`), la minuterie s'arrête pour de bon. Si `CreerPreuve` échoue (type sans classe), on s'arrête aussi, pour ne pas répéter le même Warning toutes les 0,1 s.
- Ronde et résultat : rien (`UMissionSubsystem::ActionsJoueurPermises`).

Règle choisie : **tout déplacement compte** (traîné, porté, lancé, poussé en marchant dessus). La fiche dit « qu'on déplace » ; distinguer « tenu par le joueur » de « poussé » compliquerait la règle sans intérêt de jeu. Pourquoi une minuterie et pas un événement ? Il n'existe pas d'événement « l'objet a parcouru 150 cm » ; la minuterie (quelques mesures par seconde, pour quelques objets) est le moyen le plus simple, sans Tick.

#### 2.5 Le dépôt partagé : `UComposantDepot` (extraction justifiée)
La housse a besoin **exactement** de la mécanique de la zone Dehors de T008 : un volume en *Trigger*, l'entrée examinée au passage suivant des minuteries ([`SetTimerForNextTick`](#notion-next-tick)), un objet tenu qui entre surveillé jusqu'à ce qu'on le relâche dedans. Deux cas concrets (GDD §10.2) : j'ai **extrait** ce code (≈ 120 lignes) de `AZoneDehors` dans un composant, au lieu de le copier dans la housse.

Le composant ne connaît **aucune** règle : il diffuse `OnObjetDepose(AActor*)` quand un objet est déposé (pas un pion, pas son propriétaire, pas déjà attaché à son propriétaire, pas porté par le joueur). Le propriétaire décide : la zone évacue, la housse range. `CacherActeur` (l'ancien `AZoneDehors::FaireDisparaitre`, inchangé) devient une fonction `static` du composant : la zone et la housse « font sortir du jeu » un objet de la même façon.

Ce qui change pour la zone : rien de visible. La seule différence de code est l'ordre des tests (la zone vérifiait « candidat » et « phase » avant de surveiller un objet tenu ; maintenant elle les vérifie au moment du dépôt) : le résultat est le même, un objet relâché pendant la ronde n'est pas évacué.

<a id="notion-composant-reutilisable"></a>
> **Notion nouvelle — Composant réutilisable qui prévient son propriétaire**
> Quand deux acteurs différents (la zone, la housse) ont besoin du même comportement, on le met dans un **composant** (`UActorComponent`) que chacun crée dans son constructeur. Le composant fait le travail commun et **diffuse un délégué** ([delegate](#notion-delegate-dynamique-multicast)) ; chaque propriétaire s'y abonne avec sa propre fonction (`Depot->OnObjetDepose.AddUniqueDynamic(this, &AHousse::GererDepot)`). Le composant ne dépend ni de la zone ni de la housse : on peut en ajouter un troisième (le van, T015) sans le toucher. On ne le fait **qu'au deuxième cas concret** : avant, ce serait une abstraction prématurée. Un composant qui doit connaître un autre composant de son acteur (ici, le volume à surveiller) le reçoit par une fonction (`DefinirVolume`) appelée dans le constructeur **et** au début du `BeginPlay` du propriétaire, avant `Super::BeginPlay()` (même prudence que `SetPhysicsHandle` du personnage). (Ajoutée à `doc/notions.md`.)

#### 2.6 La housse
- Racine : boîte physique 190 × 70 × 16 cm, 5 kg (`MasseKg`), profil [Pull, Utiliser]. Apparence : cube aplati (NoCollision) + bande « fermeture éclair » visible seulement quand elle est fermée. Fermée au départ (`bOuverteAuDepart`).
- `ZoneDepot` : boîte *Trigger* de 220 × 110 × 100 cm posée au-dessus, plus grande que la housse, pour que le corps traîné y entre **avant** de toucher la housse (deux corps physiques se repoussent).
- `RangerSiPossible` : housse ouverte, objet = `ACorps` non cloué ou `APartieCorps`, pas porté, mission en cours → `CacherActeur`, `AttachToComponent(CorpsPhysique, KeepWorldTransform)` (voir [attacher un acteur](#notion-attacher-acteur)), `Saignement->Arreter()`, `DefinirEmplacement(Contenant)`. Le score ne change pas : dans la maison, la police voit encore le contenu (D029, pas de cachette).
- Rouvrir : `Ouvrir` appelle `Depot->ExaminerObjetsPresents()` : une partie posée sur la housse fermée est rangée dès qu'on l'ouvre (elle n'enverra pas de nouvel événement d'entrée). Les objets rangés restent dedans (MVP).
- Plus lente pleine : `GetFacteurVitesse()` = `FacteurVitessePleine` (0,6) si fermée **et** pleine. C'est la ceinture (`UInventaireComponent::MettreAJourVitesse`, seule source de `MaxWalkSpeed`) qui l'applique quand l'objet tenu par le Physics Handle est une housse ; elle recalcule au début et à la fin de chaque tenue. Le Pull suit le joueur : ralentir le joueur ralentit la housse.
- Évacuation (`AZoneDehors::EvacuerHousse`) : ouverte → refus + message « Ferme la housse d'abord » ; **vide** → refus + message « La housse est vide » (décision de l'orchestrateur, D030 : la housse est unique, la perdre bloquerait la partie ; même test `bOuverte || EstVide()`, le message choisi selon le cas) ; fermée et pleine → `EvacuerContenu` (chaque preuve Active passe `HorsZone`, le registre recalcule le score à chaque fois) puis `CacherActeur(housse)`. Le contenu reste attaché à la housse cachée.
- Emportée : `EstPorteParJoueur` remonte maintenant la chaîne des parents d'attache : un corps attaché à la housse que le joueur traîne est « porté ». S'il s'échappe ainsi (commande `Nettoyeur.Mission.Echapper`), la housse **et** son contenu sont emportés (D028). Pour un outil, la réponse ne change pas.

#### 2.7 Corps cloué, Pull refusé, Décrocher
- **Cloué** : `SetSimulatePhysics(false)` au `BeginPlay`. Le Pull (validé, D019) exige déjà un objet qui simule : il refuse sans rien changer. Pour afficher « Il est cloué au sol », il fallait **une accroche** : R est lié dans le graphe Blueprint, le C++ du personnage ne voit pas l'appui. J'ai ajouté le délégué `UInteractionComponent::OnPullRefuse`, diffusé dans la branche « ne simule pas » de `Pull()` (aucune autre ligne de `Pull` ne change). Le personnage s'y abonne et, si la cible est un corps cloué, affiche `TexteCloue` par `Inventaire->AfficherMessage` (canal de D028). Alternative écartée : lier R une seconde fois en C++ (comme E en T007) — il aurait fallu une propriété de plus à régler dans `BP_FirstPersonCharacter`.
- **Routage de E** : nouvelle interaction **`Decrocher`** dans le profil (plutôt que `Utiliser` conditionné par l'outil). Raisons : le prompt a sa propre ligne (texte de la table + nom de l'outil, ou « Il faut un pied-de-biche ») et sa barre, sans toucher à la ligne Utiliser du bouton et de la housse ; la règle reste « le profil de la cible dit ce que fait E » (D026). E garde ses deux liaisons : le bloc Essuyer du graphe (sans effet sur un corps : pas de Wipe) et `EntreeUtiliser` en C++, qui essaie Décrocher puis Utiliser. La valeur est ajoutée **à la fin** de l'enum (les profils déjà enregistrés ne changent pas).
- **Décrocher** (`ACorps::Decrocher`) : l'outil en main doit être `OutilDecrocher` (`DA_Outil_PiedDeBiche`, réglé dans `BP_Corps`). Sinon message `TexteOutilManquant`. Chaque appui ajoute `ProgressionParAppui` (0,34) ; à 1 (3 appuis, 3 × 0,34 = 1,02 borné à 1) : `bCloue` faux, clous cachés, physique rallumée et `WakeRigidBody` : on peut le traîner tout de suite.
- **Prompt à jour sans bouger la visée** : après Décrocher ou Utiliser (housse), le personnage appelle `UInteractionComponent::SignalerChangementCible()`, qui rediffuse `OnFocusChanged` avec la même cible ; `WBP_Interaction` recalcule texte et barre. Seul abonné C++ : `UWidgetInteraction` (vérifié par Grep). Plus simple qu'un délégué de plus sur le corps et sur la housse.

#### 2.8 Zone Dehors : candidates transportables (remarque 3 de la QA T008)
Le corps traîné **à travers** la zone y crée des taches (preuves avec collision). En T008, toute preuve qui entrait était candidate : une tache créée dans la zone aurait été « évacuée ». `EstCandidat` exige maintenant une preuve **transportable** (profil Grab ou Pull), ce qui est la définition de D027 (« preuve portable »). Couteau (Grab), outils, corps (Pull, refusé), parties (Grab, refusées), housse : inchangés. Seules les preuves fixes (taches, empreintes) ne sont plus candidates : aucun test validé ne les jetait dehors.

#### 2.10 Correctif R1 (QA T009) : fermer la housse dans la zone Dehors
**Problème (rapport QA).** Une housse ouverte traînée dans la zone est refusée (« Ferme la housse d'abord »). Le joueur la ferme sur place avec E… et rien ne se passe : `UComposantDepot` ne réagit qu'à une **entrée** dans la boîte (ou au relâchement d'un objet tenu entré dedans), et la housse est déjà dedans. Il fallait la ressortir et la remettre.

**Correctif (dans `AHousse::Fermer()`, `Housse.cpp` seulement).** Après la fermeture, la housse demande la liste des zones Dehors qu'elle chevauche, puis appelle pour chacune `AZoneDehors::EvacuerSiPossible(this)`, la fonction publique **déjà existante** (celle qu'utilisent `OnObjetDepose` et `Nettoyeur.TestEvacuer`) :
```cpp
TArray<AActor*> Zones;
GetOverlappingActors(Zones, AZoneDehors::StaticClass());
for (AActor* Acteur : Zones)
{
    AZoneDehors* Zone = Cast<AZoneDehors>(Acteur);
    if (Zone && Zone->EvacuerSiPossible(this)) { break; }
}
```
- `AActor::GetOverlappingActors(Liste, Classe)` remplit la liste des acteurs **de cette classe** dont un composant chevauche **en ce moment** un composant de la housse (voir [chevauchements](#notion-overlap) : c'est le geste « chercher ce qui est déjà là » quand aucun événement d'entrée n'arrivera). Aucune requête physique en plus : le moteur tient déjà cette liste à jour, puisque les deux côtés génèrent les événements de chevauchement.
- **Aucune règle dupliquée** : c'est la zone qui décide, avec ses règles habituelles. Housse pleine → contenu `HorsZone`, housse cachée. Housse vide → refus « La housse est vide ». Housse tenue (fermée pendant un Pull) → `EstPorteParJoueur` refuse, sans message, et la zone l'examinera quand le joueur relâchera R (surveillance du composant de dépôt, comme en T008). Mission en phase Ronde ou Résultat → rien.
- `break` après une évacuation réussie : la housse est cachée, la donner à une deuxième zone n'aurait pas de sens.
- Appel direct, sans attendre l'image suivante : `EvacuerSiPossible` est faite pour être appelée n'importe quand (déjà le cas avec `TestEvacuer`). La commande `Nettoyeur.Housse fermer` passe par le même `Fermer()` : elle déclenche aussi le réexamen.
- Pas de `.h` modifié (l'include de `ZoneDehors.h` est dans le `.cpp`), aucune `UPROPERTY` ni `UFUNCTION` nouvelle : **Live Coding suffit**.
- Alternative écartée : faire réexaminer **toute** la boîte de la zone (`Depot->ExaminerObjetsPresents()`) à chaque fermeture. Elle aurait aussi traité les autres objets posés dans la zone, ce qui dépasse ce qu'on demande.

#### 2.9 Commandes console (hors Shipping)
- `Nettoyeur.Corps` : une ligne par corps et par partie (état, cloué + %, dans la housse, gravité, emplacement, taches créées / plafond, distance depuis la dernière).
- `Nettoyeur.Housse [ouvrir|fermer]` : état (ouverte / fermée, contenu, facteur de vitesse, cachée).
- `Nettoyeur.TestDecrocher [nom]` : décroche sans outil (premier corps cloué, ou celui nommé).
- `Nettoyeur.TestRanger <nom>` : applique les règles de la housse à un corps ou une partie, où qu'il soit.
- Existantes et utiles : `Nettoyeur.Score`, `Nettoyeur.ListePreuves [joueur|Contenant|HorsZone]`, `Nettoyeur.TestEvacuer <housse>`, `Nettoyeur.Mission.Etat`, `Nettoyeur.Inventaire` (vitesse).

### 3. Configuration
Aucune (`UBoxComponent`, `UPhysicsHandleComponent`, `EngineUtils.h` sont dans le module Engine déjà lié ; aucun `.ini`).

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi. La procédure pour `editeur-contenu` (Data Assets, Blueprints, placement, ligne Décrocher de `WBP_Interaction`) et la procédure de test sont dans la fiche `doc/taches/T009-corps-housse.md`. **Aucun geste non scriptable** pour le développeur : pas de Concepteur de widget à remplir (la barre et le texte existent déjà), pas de graphe Blueprint.

### 5. Compilation et tests
- Compilation : **compilé par l'orchestrateur avec `Build.bat` sur le commit `7112d68`, `Succeeded`, 0 erreur / 0 warning** (vérifié aussi par la QA dans le journal UBT). Le correctif R1 (2.10) ne touche que `Housse.cpp` : il est **à compiler par Live Coding** (`Ctrl+Alt+F11`, éditeur ouvert), car aucun `.h` ne change. Au moment de l'écriture du code, la compilation n'était pas faite : l'éditeur était ouvert (consigne : ne pas lancer Build.bat). La tâche ajoute des classes (`ACorps`, `APartieCorps`, `AHousse`, `UComposantSaignement`, `UComposantDepot`, `UEtatCorpsDataAsset`), des `UPROPERTY`/`UFUNCTION`, une valeur d'enum et **retire** une `UPROPERTY` (`AZoneDehors::IntervalleVerification`, déplacée sur `Depot`) : Live Coding ne suffit pas, **fermer l'éditeur** puis `Build.bat` (`CLAUDE.md` §7). Vérifié dans les sources du moteur 5.7 : `WeldToImplementation` (NoCollision / QueryOnly jamais soudés), `FBodyInstance::bAutoWeld`, `AActor::OnConstruction`, `UPrimitiveComponent::SetMassOverrideInKg`, `WakeRigidBody`, `CanCharacterStepUpOn`, `FAttachmentTransformRules::KeepWorldTransform`.
- Fichiers sources normalisés en UTF-8, fins de ligne CRLF comme le reste du dépôt.
- Tests : à faire par `qa` (procédure et valeurs attendues dans la fiche).

### 6. Git
- Branche `tache/T009-corps-housse`. Pas de commit de ma part (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
- Code **compilé** (Build.bat sur `7112d68`, Succeeded, 0 warning) et **validé QA**. Le correctif R1 (`Housse.cpp`) est à compiler par Live Coding puis à vérifier (test Q5c de la fiche).
- **Comportement validé préservé** : score d'un niveau sans corps identique (aucune règle de score modifiée) ; nettoyage, outils, Grab / Pull / lancer (D019) inchangés hors l'accroche `OnPullRefuse` ; zone Dehors identique sauf les preuves non transportables (2.8) ; bouton S'échapper inchangé.
- **Pour l'orchestrateur :**
  1. Proposition D : « dépôt = `UComposantDepot` partagé (zone, housse) ; corps = boîte physique + formes NoCollision ; E sur un corps cloué = nouvelle interaction `Decrocher` ; refus du Pull signalé par `OnPullRefuse` ; housse pleine = facteur appliqué par la ceinture ; zone : seules les preuves transportables (Grab / Pull) sont candidates ; un objet attaché à l'objet tenu est porté. »
  2. ~~Housse vide fermée jetée dehors~~ → **tranché (D030)** : refusée, message « La housse est vide » (`AZoneDehors::TexteHousseVide`, réglable). Fait ; test Q5b ajouté à la fiche.
  3. Une partie ou un corps relâché sur la housse **fermée** reste posé ; il sera rangé si on rouvre la housse pendant qu'il est encore dans `ZoneDepot`.
  4. Le préréglage de la ligne Pull « R (maintenir) : Tirer » reste affiché sur un corps cloué (appuyer donne le message). **Tranché (D030)** : accepté pour le MVP, rien changé ; noté en « Limites connues » dans la fiche.
  5. Valeurs de référence : voir la fiche (total 21 → 45 avec les états proposés).
  6. **R1 (QA)** : housse fermée sur place dans la zone Dehors → **corrigé** (2.10), test Q5c.

### Pièges / gestes clés (pour le Fil pédagogique)
- **Piège (conception)** : une racine mise à l'échelle déforme tous ses enfants. Geste : racine = boîte de collision à l'échelle 1 (taille par *Box Extent*), formes visibles en enfants avec leur propre échelle.
- **Piège** : ne jamais écrire dans un Data Asset en jeu (`EtatCorps->bCloue = false`) : il est partagé par tous les corps de cet état, et en PIE la modification reste dans l'asset de l'éditeur. Geste : recopier la valeur dans l'acteur au `BeginPlay`.
- **Piège** : régler la gravité de la preuve **après** `Super::BeginPlay()` serait trop tard (elle est déjà enregistrée au registre). Geste : avant `Super::BeginPlay()`.
- **Piège** : une forme attachée **avec** collision à un corps qui simule est soudée à lui (masse, contacts). Geste : formes décoratives en NoCollision, volumes en Trigger.
- **Geste clé** : deux cas concrets → on extrait un composant qui prévient son propriétaire par un délégué ; un seul cas → on attend.
- **Geste clé** : pour qu'un prompt suive un changement d'état de la cible sans que la visée bouge, on rediffuse l'événement de visée (`SignalerChangementCible`).
- **Piège (R1)** : un volume qui ne réagit qu'aux **entrées** ne voit pas un objet qui **change d'état** alors qu'il est déjà dedans (housse fermée sur place). Geste : au moment où l'état change, l'objet demande ce qu'il chevauche (`GetOverlappingActors`) et rappelle la règle existante (`EvacuerSiPossible`), sans la copier. C'est le même geste que `Ouvrir()` → `ExaminerObjetsPresents()` dans l'autre sens.

---


## T008 — Évacuer dehors (code) — 2026-12-10

**Objectif :** une preuve qu'on peut porter (outil souillé, couteau…) jetée ou posée **dehors** (volume `AZoneDehors` derrière une porte ou une fenêtre) est **traitée** : elle ne compte plus dans le score, la police ne la voit pas, elle garde sa gravité dans le total, et l'objet disparaît. Le corps et ses parties sont **refusés** (message « Il faut le mettre dans la housse »). Le bilan gagne les lignes **Emportées** et **Évacuées**.
**Étape du GDD :** §5 (preuves, emplacements) ; D024, D026, D027 ; Sprint 1.
**Branche :** `tache/T008-evacuer-dehors`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Mission/ZoneDehors.h/.cpp` — **créés** — `AZoneDehors` : une boîte (`UBoxComponent`, profil *Trigger*) qui détecte les objets qui entrent, applique les 4 conditions de D027, fait disparaître l'objet évacué, refuse le corps avec un message ; commande `Nettoyeur.TestEvacuer`.
- `Source/Nettoyeur/Evidence/EvidenceTypeDataAsset.h` — **modifié** — `bEvacuableSeul` (vrai par défaut), catégorie *Type de preuve | Evacuation*.
- `Source/Nettoyeur/Evidence/EvidenceComponent.h/.cpp` — **modifiés** — `EstEvacuee()` (= emplacement `HorsZone`), `PeutEtreEvacueeSeule()` ; `GetContributionScore()` vaut 0 pour une preuve évacuée ; `PeutEtreVueParPolice()` est faux pour une preuve évacuée.
- `Source/Nettoyeur/Evidence/EvidenceTypes.h` — **modifié** — commentaires de `EEvidenceEmplacement` (HorsZone a maintenant une règle).
- `Source/Nettoyeur/Evidence/EvidenceSubsystem.cpp` — **modifié** — `Evacuee=oui/non` ajouté **à la fin** des lignes de `Nettoyeur.ListePreuves` ; exemple chiffré dans le commentaire du score. Le calcul du score n'est **pas** modifié.
- `Source/Nettoyeur/Mission/MissionTypes.h` — **modifié** — `NombrePreuvesEmportees`, `NombrePreuvesEvacuees` dans `FResultatMission` ; définitions de « Restantes » et « Traitées » précisées.
- `Source/Nettoyeur/Mission/MissionSubsystem.h/.cpp` — **modifiés** — règle unique `EstPorteParJoueur(Objet, Joueur)` (attaché **ou** tenu par le Physics Handle) utilisée par la ronde, le bilan et la zone ; bilan en cases exclusives ; `Nettoyeur.Mission.Etat` affiche Emportées et Évacuées.
- `Source/Nettoyeur/Mission/WidgetResultat.h/.cpp` — **modifiés** — arguments `{Emportees}` et `{Evacuees}`, texte par défaut du bilan à 9 lignes.
- `Source/Nettoyeur/Outils/InventaireComponent.h/.cpp` — **modifiés** — `RetirerOutil(AOutil*)` (libère l'emplacement d'un outil évacué) et `AfficherMessage(FText)` (message au joueur par la zone de message de la ceinture).
- **Non modifiés :** `InteractionComponent.*` (aucune accroche nécessaire, voir 2.4), `Outils/Outil.*`, `Outils/WidgetCeinture.*` (le message passe par le canal existant), `PersonnageNettoyeur.*`, `Nettoyeur.Build.cs`, aucun asset, aucun `.ini`.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
objet lancé / posé / relâché ──> entre dans Boite (AZoneDehors)
   OnComponentBeginOverlap ──> GererEntree : candidat ? (preuve ou outil, pas un pion)
                                  └─ liste EntreesAExaminer ──image suivante──> ExaminerObjet
ExaminerObjet : mission en Ronde / Résultat ? → rien
                porté par le joueur (EstPorteParJoueur) ? → ObjetsTenus + minuterie 0,2 s
                                                        (relâché dans la boîte → EvacuerSiPossible)
                sinon → EvacuerSiPossible
EvacuerSiPossible : déjà évacuée / porté / sans collision → non
                    preuve Active : type refusé ? → Refuser (log + message) → non
                    preuve non Active et pas un outil → non
                    → FaireDisparaitre (physique, collision, caché)
                    → Preuve->DefinirEmplacement(HorsZone) → registre : score recalculé
                    → outil : Inventaire->RetirerOutil
```

#### 2.2 L'état « évacuée » : une règle sur l'emplacement, pas un nouvel état
La fiche proposait d'ajouter « un état ou une règle ». J'ai choisi une **règle** : une preuve dont l'emplacement est `HorsZone` est **évacuée** (`EstEvacuee()`), et trois fonctions déjà existantes la lisent :

| Fonction | Avant | Après (T008) |
|---|---|---|
| `GetContributionScore()` (numérateur du score) | gravité × intensité si Active | idem, **sauf si évacuée** → 0 |
| `GetContributionMaximale()` (total) | gravité (sauf Invalide) | **inchangée** : la gravité reste au total |
| `PeutEtreVueParPolice()` | Active, Directe, pas déjà vue | idem **et pas évacuée** |

Pourquoi pas une valeur `Evacuee` dans `EEvidenceState` ? L'état dit **ce qu'on a fait à la trace** (nettoyée, cachée), l'emplacement dit **où elle est**. Un couteau jeté dehors n'est pas nettoyé : il est ailleurs. L'emplacement `HorsZone` existait déjà (T005, « sortie de la zone de mission ») et la fiche demandait de le réutiliser. Ajouter un état aurait obligé à le traiter partout où l'état est lu (nettoyage, prompt, bilan), pour rien.

**Le score avant toute évacuation est identique** : toutes les preuves du niveau ont l'emplacement `Scene`, la condition ajoutée est toujours vraie. Seule la commande de test `Nettoyeur.TestEmplacement <n> HorsZone` (T005) change désormais le score — c'est voulu, c'est la même règle.

Pourquoi la gravité reste au total : c'est la règle D014 (preuve détruite). Exemple : 2 taches (2) + empreinte (7) + couteau (6), tout actif → 100 × 17 / 17 = 100 %. Si l'évacuation retirait aussi les 6 du total, on aurait 100 × 11 / 11 = 100 % : jeter le couteau n'aurait servi à rien. Avec la règle : 100 × 11 / 17 = **64,7 %**.

#### 2.3 Garder le comptage : cacher l'acteur au lieu de le détruire
La QA de T007 a montré qu'un acteur détruit fait sortir sa preuve du registre (`EndPlay` → `DesenregistrerPreuve`) : elle n'est plus dans aucune ligne du bilan. Deux solutions :
1. détruire l'acteur et ajouter au registre des compteurs « évacuées » (nombre, gravité) ;
2. **cacher** l'acteur (plus de physique, plus de collision, invisible) : il reste en mémoire, donc sa preuve reste dans le registre, avec `Emplacement = HorsZone`.

J'ai pris **la 2** : aucun compteur de plus, aucune modification du registre ni de D014. `Nettoyeur.ListePreuves` montre encore la preuve (`Emplacement=HorsZone … Contribution=0.00/6.00 … Evacuee=oui`), le bilan la compte dans « Évacuées » en la lisant comme les autres. Le coût (un acteur caché en mémoire par objet jeté) est négligeable : quelques objets par mission.

<a id="notion-cacher-detruire"></a>
> **Notion nouvelle — Cacher plutôt que détruire un acteur**
> `Destroy()` retire l'acteur du monde : ses composants font leur `EndPlay`, tout ce qui le désignait doit s'en passer. **Cacher** le laisse exister, mais hors du jeu. Il faut trois gestes, dans cet ordre :
> 1. `SetSimulatePhysics(false)` sur chaque composant physique — sinon, une fois la collision coupée, il tomberait sans fin à travers le sol ;
> 2. `SetActorEnableCollision(false)` — plus de collision : la visée, les objets et les volumes ne le trouvent plus (et les volumes reçoivent « fin de chevauchement ») ;
> 3. `SetActorHiddenInGame(true)` — plus dessiné.
> Pour parcourir les composants physiques d'un acteur : `TInlineComponentArray<UPrimitiveComponent*> Primitives(Acteur);` — un petit tableau rempli avec tous les composants de ce type (« inline » : rangé sur la pile, sans allocation pour quelques éléments). On cache quand on veut **garder la trace** de l'objet (ici : la preuve reste comptée) ; on détruit quand plus personne n'en a besoin. Voir aussi [Attacher un acteur](#notion-attacher-acteur) pour `SetActorHiddenInGame` / `SetActorEnableCollision`. (Ajoutée à `doc/notions.md`.)

#### 2.4 La détection : un volume qui prévient quand on y entre
<a id="notion-box-component"></a>
> **Notion nouvelle — Composant de forme `UBoxComponent`**
> Une boîte invisible (famille des « shape components » : boîte, sphère, capsule) qui n'a pas de mesh, seulement une forme de collision. `BoxExtent` est la **demi-taille** en cm : `(100, 150, 150)` = une boîte de 2 m × 3 m × 3 m. Dans un constructeur on écrit `InitBoxExtent(...)` (le composant n'est pas encore dans le monde) ; en jeu, `SetBoxExtent(...)`. `ShapeColor` est la couleur du contour dans l'éditeur ; le contour est **caché en jeu** par défaut (`SetHiddenInGame`). (Ajoutée à `doc/notions.md`.)

<a id="notion-overlap"></a>
> **Notion nouvelle — Événements de chevauchement (*overlap*)**
> Quand deux composants se recouvrent et que leurs réponses de collision mutuelles valent **Overlap** (et non Block), le moteur appelle les fonctions abonnées à `OnComponentBeginOverlap` au moment où le recouvrement **commence**, et à `OnComponentEndOverlap` quand il **finit**. Conditions : les **deux** composants doivent avoir la case **Generate Overlap Events** cochée (`SetGenerateOverlapEvents(true)`) — vraie par défaut pour un composant ajouté dans un Blueprint, mais **fausse** pour un *Static Mesh Actor* glissé dans le niveau. La fonction abonnée est une `UFUNCTION()` avec exactement 6 paramètres :
> ```cpp
> void GererEntree(UPrimitiveComponent* ComposantZone, AActor* AutreActeur, UPrimitiveComponent* AutreComposant,
>                  int32 IndexCorps, bool bParBalayage, const FHitResult& Balayage);
> // abonnement au BeginPlay, desabonnement a l EndPlay :
> Boite->OnComponentBeginOverlap.AddUniqueDynamic(this, &AZoneDehors::GererEntree);
> ```
> (Abonnement : voir [AddDynamic / EndPlay](#notion-adddynamic-endplay).) Le profil de collision **Trigger** du moteur est fait pour ça : requêtes seulement (pas de physique), réponse **Overlap** à tous les canaux sauf **Visibility** (Ignore) — la boîte ne bloque ni le joueur ni les objets, et la visée du joueur la traverse. Un objet physique qui tombe ou qui est lancé déclenche l'événement (le moteur recalcule ses chevauchements quand la physique le déplace). Attention : un objet déjà dans la boîte au début de la partie **n'envoie pas** d'événement (le calcul a eu lieu avant l'abonnement) — on demande alors `GetOverlappingActors`. (Ajoutée à `doc/notions.md`.)

Choix du dossier : `Source/Nettoyeur/Mission/`. La zone lit la **phase de mission** (rien pendant la ronde ni sur l'écran de résultat), le **joueur** (porte-t-il l'objet ?) et la **ceinture** (outil, message) : c'est une règle du déroulement de la mission, pas une donnée de preuve. `Evidence/` reste générique (registre, score, types).

#### 2.5 Pourquoi on examine l'objet un peu plus tard (`SetTimerForNextTick`)
Premier jet : évacuer **dans** l'événement d'entrée. En relisant `AOutil::Poser` (touche G), j'ai vu le piège : `Poser` rend la collision à l'outil (`SetActorEnableCollision(true)`), ce qui **déclenche tout de suite** l'événement d'entrée… puis, **après**, `Poser` remet la physique (`SetSimulatePhysics(true)`). Un outil évacué pendant l'événement aurait donc été caché, sans collision, mais avec la physique rallumée : il serait tombé sans fin, invisible. Même risque pour un objet lancé : l'événement part pendant la mise à jour de la physique.

Solution : `GererEntree` ne fait que **noter** l'objet (liste `EntreesAExaminer`) et demande un appel à l'image suivante. Quand l'appel arrive, `Poser` est terminé (et la physique a été rallumée) : on examine sereinement. *(Correction QA T008 : le moteur exécute ces appels « pour l'image suivante » au prochain passage du gestionnaire de minuteries, qui peut avoir lieu **dans la même image**, juste après la fonction en cours — pas forcément ≈ 16 ms plus tard. Ce qui compte ici, c'est que `Poser` soit fini, et il l'est.)*

<a id="notion-next-tick"></a>
> **Notion nouvelle — `SetTimerForNextTick` : attendre une image**
> `GetWorldTimerManager().SetTimerForNextTick(this, &AZoneDehors::ExaminerEntrees);` appelle la fonction **une seule fois, au prochain passage du gestionnaire de minuteries** — en pratique juste après la fonction en cours, parfois encore dans la même image (correction QA T008). C'est une [minuterie](#notion-timer) de durée « une image ». Utile quand un événement arrive **au milieu** d'une autre fonction (ici `AOutil::Poser`) et qu'agir tout de suite gênerait la suite de cette fonction. On ne programme l'appel qu'une fois par image (`bPremiereEntree`) même si plusieurs objets entrent. (Ajoutée à `doc/notions.md`.)

#### 2.6 « Relâcher dans la zone » : une minuterie courte, seulement si besoin
Un objet tenu (Grab / Pull) qui entre dans la boîte **n'est pas évacué** (condition 2). S'il est relâché ou lancé alors qu'il est **déjà** dedans, aucun nouvel événement d'entrée ne part. La fiche laissait le choix : vérification par la zone, ou appel depuis `InteractionComponent`.

J'ai choisi **la vérification par la zone** : l'objet tenu est mis dans `ObjetsTenus`, et une minuterie qui se répète toutes les `IntervalleVerification` secondes (0,2 s, réglable) regarde chaque objet de la liste :
- sorti de la boîte (`Boite->IsOverlappingActor`), détruit, ou mission finie → oublié ;
- encore tenu → on attend ;
- relâché dans la boîte → `EvacuerSiPossible`.
Quand la liste est vide, la minuterie s'arrête : **aucun coût** tant qu'on ne tient rien dans la boîte (pas de Tick).

Pourquoi pas une accroche dans `InteractionComponent::ReleaseGrab` ? Elle aurait fait dépendre la visée/la tenue (code validé et utilisé partout) de la mission, et le relâchement en mode lancer **donne la vitesse après** avoir relâché l'objet : évacuer dans l'accroche aurait appliqué une vitesse à un objet caché. La minuterie n'oblige à toucher à rien de validé, couvre aussi Pull, Grab, le lancer et toute future façon de lâcher un objet (housse T009). Le délai (≤ 0,2 s) est invisible pour le joueur.

#### 2.7 « Porté par le joueur » : une seule règle, `UMissionSubsystem::EstPorteParJoueur`
<a id="notion-porte-par-joueur"></a>
> **Notion nouvelle — Savoir si le joueur porte un objet (`IsAttachedTo`, `GrabbedComponent`)**
> Un objet peut être sur le joueur de deux façons très différentes :
> - **attaché** (outil rangé ou en main) : il suit la caméra du joueur. `Objet->IsAttachedTo(Joueur)` remonte toute la chaîne des parents (outil → caméra → capsule → joueur). `GetAttachParentActor()` (utilisé en T007) ne regarde que le parent **direct** ; pour les outils les deux donnent la même réponse ;
> - **tenu par le ressort** du Physics Handle (Grab, Pull) : l'objet simule la physique, il n'est **pas** attaché. Il faut demander à la poignée ce qu'elle tient : `Joueur->FindComponentByClass<UPhysicsHandleComponent>()->GrabbedComponent` (le composant tenu, ou nul).
> (Ajoutée à `doc/notions.md`.)

La fonction est `static` (elle ne dépend que de ses paramètres, voir [fonction membre static](#notion-static-membre)) et rangée dans `UMissionSubsystem` parce que trois endroits de la mission la lisent : la ronde simulée, le bilan et la zone. **Conséquence voulue** (remarque 1 de la QA T007, D026 « objet en main ») : une preuve tenue en Grab quand le joueur s'échappe est maintenant **emportée** (pas vue par la ronde), comme un outil de la ceinture. Aujourd'hui seule la commande `Nettoyeur.Mission.Echapper` le permet : le bouton refuse E quand on tient un objet (T007).

#### 2.8 Les règles, dans l'ordre (`EvacuerSiPossible`)
1. `EstCandidat` : pas un pion (le joueur ne déclenche rien), et une preuve **ou** un outil. Une caisse sans preuve est ignorée sans log (la zone voit passer le joueur souvent : le journal reste lisible).
2. `EvacuationPermise` : phase `Aucune` (niveau de test) ou `Nettoyage`. Rien pendant la ronde ni sur l'écran de résultat.
3. Déjà évacuée → rien (un acteur à plusieurs composants envoie un événement par composant).
4. Porté par le joueur → rien (log *Display* si on passe par la commande).
5. Sans collision → rien (outil propre déjà jeté, ou outil de la ceinture).
6. Preuve **Active** : si son type a `bEvacuableSeul = faux` → **refus** : log `Evacuation refusee …` (*Display* : c'est une règle du jeu, pas une erreur) et message à l'écran ; l'objet reste là, sa preuve compte toujours.
7. Preuve non Active et pas un outil → rien (elle ne compte déjà plus).
8. Sinon : `FaireDisparaitre`, puis `DefinirEmplacement(HorsZone)` (le registre recalcule le score), puis `RetirerOutil` si c'est un outil. Log `Preuve evacuee dehors : …` ou `Outil jete dehors : …`.

#### 2.9 Réponses aux deux questions de la fiche
1. **Outil propre jeté dehors → il disparaît et sort de la ceinture, sans compter comme une preuve** (recommandation suivie). Pour le joueur, « dehors » doit avoir le même effet sur tous les objets qu'il peut y lancer ; laisser l'éponge propre posée dehors serait incohérent. Rien n'est compté : il n'a pas de preuve. Limite connue : un outil n'a que le profil **[Ramasser]** (T006) ; on peut le **poser** dehors avec **G**, mais pas le **lancer** (il faudrait ajouter Grab et Launch à son profil — décision à prendre, voir points ouverts).
2. **Message → on réutilise le canal de la ceinture**, par une nouvelle fonction publique `UInventaireComponent::AfficherMessage(FText)` qui diffuse `OnMessageInventaire` (déjà affiché par `WBP_Ceinture`, texte `TexteMessage`, pendant `DureeMessage`). Un canal générique (nouveau widget, nouveau délégué) serait une abstraction pour un seul cas de plus ; si T009/T010 ajoutent d'autres messages, on pourra renommer ce canal. **Aucun geste dans un Concepteur.** Le texte est réglable : `AZoneDehors` → *Zone dehors | Textes* → *Texte Refus Housse*.

#### 2.10 Le bilan : des cases qui ne se chevauchent pas
`CalculerResultat` range chaque preuve dans **une seule** case : **Vue** (vue par la police) → **Évacuée** (HorsZone) → **Emportée** (Active, sur le joueur, seulement si la raison de fin est `Echappe`) → **Restante** (Active, dans la maison, pas vue) ; à part, **Traitées = Neutralisées + Évacuées**. « Restantes » veut donc dire « **laissées dans la maison** » (remarque 2 de la QA T007). Une preuve Masquée ou Invalide n'entre dans aucune case (comme en T007). Les traces du joueur (`bCreeParJoueur`) sont comptées à part, qu'elles soient évacuées ou non.

Texte par défaut de l'écran (`FormatDetails`, modifiable dans les *Class Defaults* de `WBP_Resultat`) :
```
{Raison}
Score final (vu par la police) : {Score} % (seuil : {Seuil} %)
Preuves vues par la police : {Vues}
Preuves restantes dans la maison (non vues) : {Restantes}
Preuves emportées avec toi : {Emportees}
Preuves évacuées dehors : {Evacuees}
Preuves traitées (nettoyées + évacuées) : {Traitees}
Traces laissées par toi : {Traces}
Temps utilisé : {Temps}
```

#### 2.11 Commande console (hors Shipping)
- `Nettoyeur.TestEvacuer <numéro de preuve | nom d'acteur>` : applique les règles de la **première** `AZoneDehors` du niveau à l'objet, **où qu'il soit** (raccourci de test : ne vérifie pas qu'il est dans la boîte). Écrit `… -> evacue` ou `non evacue`, puis le score (`Nettoyeur.Score`). Le numéro est celui de `Nettoyeur.Score` ; le nom sert pour un outil propre (ex. `BP_Outil_Chiffon`).
- Existantes et utiles : `Nettoyeur.ListePreuves HorsZone` (preuves évacuées), `Nettoyeur.Mission.Etat` (bilan avec Emportées / Évacuées), `Nettoyeur.Inventaire`.

<a id="notion-tactoriterator"></a>
> **Notion nouvelle — `TActorIterator<T>`**
> `for (TActorIterator<AZoneDehors> It(Monde); It; ++It) { AZoneDehors* Zone = *It; }` parcourt **tous** les acteurs de la classe `T` présents dans le monde (`#include "EngineUtils.h"`). Pratique pour une commande de test ; à éviter à chaque image (on parcourt tout le monde). Équivalent Blueprint : *Get All Actors Of Class*. (Ajoutée à `doc/notions.md`.)

### 3. Configuration
Aucune (ni `.Build.cs` — `UBoxComponent` et `EngineUtils.h` sont dans le module Engine déjà lié —, ni `.ini`).

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi. La procédure pour `editeur-contenu` (types et Blueprints de test, placement de la zone) est dans la fiche `doc/taches/T008-evacuer-dehors.md`, section « Procédure éditeur ». **Aucun Concepteur de widget ne change** (le bilan est un seul texte `TexteDetails` qui grandit de 2 lignes ; le message réutilise la ceinture).

### 5. Compilation et tests
- Compilation : *(mise à jour orchestrateur : **compilé** au commit `7eed06a`, Build.bat Succeeded, 0 erreur / 0 warning.)* Au moment de l'écriture : pas faite. L'éditeur était ouvert, et la tâche ajoute une classe (`AZoneDehors`), des `UPROPERTY` (`bEvacuableSeul`, 2 champs de `FResultatMission`) et des `UFUNCTION` : Live Coding ne suffit pas. **Fermer l'éditeur** puis lancer `Build.bat` (`CLAUDE.md` §7). Relecture faite des signatures UE 5.7 dans les sources du moteur : `OnComponentBeginOverlap` (6 paramètres), `UBoxComponent::InitBoxExtent`, `UShapeComponent::ShapeColor` (public), `UPrimitiveComponent::IsOverlappingActor` / `GetOverlappingActors(TArray<AActor*>&)`, `FTimerManager::SetTimerForNextTick(UserClass*, Méthode)`, `TInlineComponentArray(const AActor*)`, `TActorIterator` (`explicit operator bool`), `AActor::IsAttachedTo`, `UPhysicsHandleComponent::GrabbedComponent` (public), profil `Trigger` (BaseEngine.ini).
- Tests : à faire par `qa` (procédure et valeurs attendues dans la fiche).

### 6. Git
- Branche `tache/T008-evacuer-dehors`. Pas de commit de ma part (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
- Code écrit, **à compiler** (éditeur fermé).
- **Comportement validé préservé** : score avant évacuation identique (emplacement `Scene` partout) ; nettoyage, outils, Grab / Pull / lancer (D019) non modifiés ; ronde T007 : seul ajout, un objet **tenu** est emporté si le joueur s'échappe (D026, remarque QA T007).
- **Pour l'orchestrateur :**
  1. Lancer un outil : les outils n'ont que le profil [Ramasser]. Les poser (G) dans la zone fonctionne. Faut-il ajouter Grab + Launch à leur profil (ce qui change le clic gauche sur un outil au sol) ? Hors fiche, je ne l'ai pas fait.
  2. `EEvidenceType` n'a pas de famille « Arme » : je propose *Famille = Corps* pour le couteau (GDD §5.3 « corps / objet compromettant »). *(**Tranché par D028 : famille ObjetDeplace** ; Corps est réservé au corps et à ses parties.)* Ajouter une valeur à l'enum est possible plus tard (à la **fin** de la liste).
  3. Une preuve refusée (partie de corps) déjà posée dans la zone, reprise puis relâchée **sans sortir** de la boîte, ne réaffiche pas le message (pas de nouvel événement d'entrée). Elle reste refusée : seul le message manque. Acceptable pour le MVP.
  4. Les preuves de test ajoutées au niveau changent les valeurs de référence des tests T007 (total 11 → 21).
  5. Proposition D : « évacuée = emplacement HorsZone ; l'acteur est caché, pas détruit ; un objet tenu (Grab / Pull) compte comme porté (emporté s'il s'échappe) ».

### Pièges / gestes clés (pour le Fil pédagogique)
- **Piège réel (relecture)** : un événement d'entrée peut partir **au milieu** d'une autre fonction (`AOutil::Poser` rend la collision, puis remet la physique). Agir tout de suite = l'outil caché retombe sans fin. Geste : noter l'objet, agir **à l'image suivante** (`SetTimerForNextTick`).
- **Piège** : *Generate Overlap Events* doit être coché **des deux côtés** (la zone **et** l'objet). Un *Static Mesh Actor* glissé dans le niveau l'a décoché par défaut.
- **Piège** : un objet déjà dans la boîte au début, ou relâché dedans, n'envoie **pas** d'événement d'entrée : il faut le chercher (`GetOverlappingActors`) ou le surveiller.
- **Geste clé** : pour qu'un objet « disparaisse » sans perdre ce qu'il représente, on le **cache** (physique, collision, visibilité) au lieu de le détruire.
- **Geste clé** : « tenu » ≠ « attaché ». Un objet porté par le ressort du Grab n'a pas de parent ; on le reconnaît en demandant au Physics Handle ce qu'il tient.
- **Idée** : une règle simple sur une donnée existante (`Emplacement == HorsZone`) plutôt qu'un nouvel état : trois fonctions changent d'une ligne, et le score avant évacuation ne bouge pas.

---

## T007 — Mission MVP, menus et écran de résultat (code) — 2026-12-09

> **Ajout orchestrateur (2026-12-09, D026)** : dans `UMissionSubsystem::SimulerRonde`, si la raison de fin est `Echappe`, les preuves dont l'acteur est **attaché au joueur** (`GetAttachParentActor() == Pawn` : outils rangés ou en main) sont ignorées — le joueur les a emportées. Réponse à la « question de règle » ci-dessous.


**Objectif :** le jeu a un début et une fin. Menu principal (Jouer / Quitter) → mission avec un chrono → fin par le chrono, le bouton « S'échapper » ou une arrestation → ronde de police (simulée) → écran de résultat (succès / échec) → retour au menu. Le faux « Mission terminée » Blueprint disparaît (dette n° 14).
**Étape du GDD :** §4.6, §9 (résultat), §10.5 ; `doc/sprints/sprint-01-mvp-maison.md` ; D024, D025.
**Branche :** `tache/T007-mission-menus`

### 1. Fichiers créés / modifiés
Nouveau dossier `Source/Nettoyeur/Mission/` :
- `MissionTypes.h` — **créé** — enums `EPhaseMission` (Aucune, Nettoyage, Ronde, Resultat), `ERaisonFinMission` (Aucune, RondeTerminee, Echappe, Arrete) et la structure `FResultatMission` (le bilan).
- `MissionDataAsset.h` — **créé** — `UMissionDataAsset` : `NomMission`, `Briefing`, `Objectifs`, `DureeNettoyage` (480 s), `SeuilReussite` (25 %), `NiveauMenu`.
- `MissionSubsystem.h/.cpp` — **créés** — `UMissionSubsystem` (`UWorldSubsystem`) : machine à états, chrono par minuteries, fin de mission, ronde simulée, bilan ; catégorie de log `LogMission` ; 5 commandes console `Nettoyeur.Mission.*`.
- `ConfigMission.h/.cpp` — **créés** — `AConfigMission`, acteur posé dans le niveau de mission qui démarre la mission à son `BeginPlay`.
- `BoutonEchapper.h/.cpp` — **créés** — `ABoutonEchapper` : mesh + profil [Utiliser] + `TextePrompt` (« E : S'échapper ») + `Utiliser()` → `Echapper()`.
- `TableauObjectifs.h/.cpp` — **créés** — `ATableauObjectifs` : racine, planche (cube aplati), `UWidgetComponent` « Ecran ».
- `WidgetTableauObjectifs.h/.cpp` — **créés** — `UWidgetTableauObjectifs`, parent de `WBP_Tableau` (nom, briefing, objectifs, chrono).
- `WidgetHudMission.h/.cpp` — **créés** — `UWidgetHudMission`, parent de `WBP_HudMission` (chrono en haut de l'écran).
- `WidgetResultat.h/.cpp` — **créés** — `UWidgetResultat`, parent de `WBP_Resultat` (titre, bilan, bouton « Retour au menu »).
- `WidgetMenuPrincipal.h/.cpp` — **créés** — `UWidgetMenuPrincipal`, parent de `WBP_MenuPrincipal` (Jouer, Quitter, `NiveauMission`).
- `ControleurMenu.h/.cpp` — **créés** — `AControleurMenu` (`APlayerController` du menu : affiche le menu, curseur, entrées UI seulement).

Fichiers existants :
- `Evidence/EvidenceComponent.h/.cpp` — **modifiés** — indicateur `bVueParPolice` + `IntensiteVueParPolice`, règle `PeutEtreVueParPolice()`, `MarquerVueParPolice()`, `GetContributionVueParPolice()`.
- `Evidence/EvidenceSubsystem.h/.cpp` — **modifiés** — `GetScoreVuParPolice()` (score final) et `GetTotalMaximal()` ; `VuePolice=oui/non` ajouté **à la fin** des lignes de `Nettoyeur.Score` / `Nettoyeur.ListePreuves`. Le score de détection et son calcul ne changent pas.
- `InteractionTypes.h` — **modifié** — valeur `Utiliser` ajoutée **à la fin** de `EInteractionType` (les valeurs déjà enregistrées dans les assets ne bougent pas).
- `WidgetInteraction.h/.cpp` — **modifiés** — ligne Utiliser : texte de la cible (« E : S'échapper »), entrée par défaut « E : Utiliser ».
- `PersonnageNettoyeur.h/.cpp` — **modifiés** — `ActionUtiliser` (E), `ClasseWidgetHudMission`, `ClasseWidgetResultat` ; création du chrono ; écran de résultat + pause à la fin ; remise en mode d'entrée « jeu ».
- **Non modifiés :** `Nettoyeur.Build.cs` (UMG, Slate, SlateCore y sont déjà), `InteractionComponent.*`, `ComposantNettoyage.*`, `Outils/*`, aucun asset, aucun `.ini`.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
L_MenuPrincipal ── BP_GameModeMenu ── BP_ControleurMenu (AControleurMenu) ── WBP_MenuPrincipal
                                                                  Jouer ──OpenLevel──┐
Lvl_FirstPerson                                                                      v
  AConfigMission (DA_Mission_Maison) ──BeginPlay──> UMissionSubsystem::DemarrerMission
                                                    phase Nettoyage + 2 minuteries
  APersonnageNettoyeur ── crée WBP_HudMission <── OnChronoChange (chaque seconde) ──┤
  ATableauObjectifs ── Ecran (WBP_Tableau)    <── OnPhaseChange / OnChronoChange ───┤
  ABoutonEchapper ── E ──> Echapper() ─┐                                            │
  fin du chrono ──> TerminerNettoyage()┴─> LancerRonde() ─> SimulerRonde() ─> TerminerRonde()
                                                       ─> Terminer() ─> CalculerResultat()
                                                       ─> phase Resultat + OnMissionTerminee
  APersonnageNettoyeur::GererFinMission ─> WBP_Resultat + pause + curseur ─ Retour au menu ─> OpenLevel(NiveauMenu)
```

#### 2.2 La machine à états (`EPhaseMission`, `UMissionSubsystem`)
<a id="notion-machine-etats"></a>
> **Notion nouvelle — Machine à états (une variable « phase » + des transitions gardées)**
> Une mission passe par des étapes qui ne se mélangent pas : Nettoyage, puis Ronde, puis Résultat. On range l'étape actuelle dans **une seule variable** (`Phase`, de type enum) et chaque fonction qui fait avancer la mission **vérifie d'abord la phase** : `TerminerNettoyage()` ne fait rien si on n'est pas en Nettoyage, `TerminerRonde()` rien hors Ronde, etc. Grâce à ces « gardes », un appel en double (fin du chrono **et** bouton pressé à la même seconde, commande tapée deux fois) ne peut pas terminer la mission deux fois. Le changement de phase passe par **une seule fonction** (`DefinirPhase`) qui prévient les abonnés (`OnPhaseChange`). C'est comme les feux d'un carrefour : un seul état allumé à la fois, et des règles précises pour passer de l'un à l'autre. (Ajoutée à `doc/notions.md`.)

`Aucune` est une phase en plus de celles de la fiche : c'est l'état d'un monde **sans mission** (menu principal, niveau de test sans `AConfigMission`) ou d'une mission pas encore démarrée. Les widgets s'en servent pour se cacher.

Transitions (toutes dans `MissionSubsystem.cpp`) :
| Appel | Phase requise | Effet |
|---|---|---|
| `DemarrerMission(DA)` | Aucune | Nettoyage, chrono lancé |
| `TerminerNettoyage()` (minuterie, `FinChrono`) | Nettoyage | raison = RondeTerminee, chrono figé, `LancerRonde()` |
| `Echapper()` (bouton, commande) | Nettoyage | raison = Echappe, chrono figé, `LancerRonde()` |
| `Echapper()` | Ronde (T010) | raison = Echappe, `SimulerRonde()` puis `TerminerRonde()` |
| `TerminerRonde()` | Ronde | `Terminer(raison retenue)` |
| `SignalerArrestation()` | Nettoyage ou Ronde | `Terminer(Arrete)` **sans** ronde |

**Point d'accroche de T010 :** `LancerRonde()` contient deux lignes, `SimulerRonde(); TerminerRonde();`, encadrées d'un commentaire. T010 les remplacera par le départ des policiers ; les policiers appelleront `MarquerVueParPolice()` sur ce qu'ils voient, `SignalerArrestation()` s'ils voient le joueur, et `TerminerRonde()` au bout de leur chemin. Rien d'autre à changer.

#### 2.3 Démarrage : un acteur `AConfigMission` dans le niveau (et pas le GameMode)
Choix : **le niveau porte sa mission**. On pose un `AConfigMission` dans `Lvl_FirstPerson` (puis `L_Maison`), on lui donne `DA_Mission_Maison` ; à son `BeginPlay` il appelle `DemarrerMission`. Pourquoi pas le GameMode :
- le GameMode actuel est le **Blueprint du modèle** (`BP_FirstPersonGameMode`), sans classe C++ à nous : il faudrait le **reparenter**, geste risqué (cf. `CLAUDE.md` §8) ;
- un même GameMode pourra servir à plusieurs niveaux de mission (sprints suivants) : c'est au niveau de dire *quelle* mission il contient ;
- le menu n'a pas de `AConfigMission` : il reste en phase Aucune sans aucun code spécial.
Deux `AConfigMission` dans un niveau → le second est refusé avec un Warning (pas deux chronos).

#### 2.4 Le chrono : deux minuteries, pas de Tick
Voir [Minuterie](#notion-timer). `LancerChrono(Secondes)` pose :
- `MinuterieChrono` : **une fois**, dans `Secondes` → `TerminerNettoyage()` ;
- `MinuterieSeconde` : **toutes les secondes** (dernier paramètre `true` = répéter) → `DiffuserChrono()`, qui diffuse `OnChronoChange(TempsRestant)`.
`GetTempsRestant()` lit `GetTimerRemaining(MinuterieChrono)` pendant le Nettoyage (le moteur rend −1 pour une minuterie inconnue et 0 pendant son propre appel : on borne à 0), puis une valeur **figée** par `ArreterChrono()` ensuite. Le HUD et le tableau n'ont donc aucun Tick : ils réécrivent leur texte une fois par seconde, quand on les prévient.

<a id="notion-temps-de-jeu"></a>
> **Notion nouvelle — Temps de jeu (`UWorld::GetTimeSeconds`) et minuterie qui se répète (`GetTimerRemaining`)**
> `GetWorld()->GetTimeSeconds()` donne le nombre de secondes **de jeu** écoulées depuis le début du niveau. Ce temps **s'arrête pendant la pause** (et suit le ralenti s'il y en a un), contrairement à l'horloge de l'ordinateur. Pour mesurer une durée de jeu, on note l'heure au début et à la fin et on soustrait : c'est ce que fait le bilan (`TempsUtilise = HeureFinNettoyage − HeureDebutNettoyage`), juste même si la commande `Duree` a changé le chrono en route. Une minuterie posée avec `bLoop = true` est rappelée à intervalle régulier jusqu'à `ClearTimer` ; `GetTimerRemaining(Poignee)` dit combien de secondes il reste avant son prochain appel. Équivalent Blueprint : *Get Game Time in Seconds*, *Set Timer by Function Name* (case *Looping*), *Get Timer Remaining Time by Handle*. (Ajoutée à `doc/notions.md`.)

Affichage : `FormaterTemps(Secondes)` (statique, `BlueprintPure`) écrit « mm:ss » en arrondissant **au-dessus** (479,4 s → « 08:00 », comme un compte à rebours qui n'affiche 00:00 qu'à la fin). Petite marge de 0,05 s avant l'arrondi : la minuterie de chaque seconde tombe sur des valeurs comme 479,00002, qu'on veut voir « 07:59 », pas « 08:00 ».

#### 2.5 « Vue par la police » : un indicateur **distinct** de `bDecouverte`
`bDecouverte` (T005) veut dire « le **joueur** a repéré cette preuve » (tableau du van). « Vue par la **police** » est une autre information, sur une autre personne : la mélanger casserait T008 (tableau) le jour où le joueur repère une preuve que la police ne voit pas. D'où, dans `UEvidenceComponent` :
- `bVueParPolice` et `IntensiteVueParPolice` : `VisibleInstanceOnly` (lisibles dans les Détails pendant le jeu, pas réglables), `Transient` (jamais enregistrés dans le niveau : c'est l'état d'une partie) — voir [VisibleInstanceOnly](#notion-visibleinstanceonly-units), [Transient](#notion-transient) ;
- `PeutEtreVueParPolice()` : **la règle unique** — Active, visibilité **Directe**, pas déjà vue. Les preuves « UV seulement » et Invisibles échappent donc à la police (D024). T010 relira la même règle ;
- `MarquerVueParPolice()` : applique la règle, **fige l'intensité du moment**, diffuse `OnEvidenceChanged` ;
- `GetContributionVueParPolice()` = `Gravite × IntensiteVueParPolice` si vue, sinon 0.

#### 2.6 Le score final et le bilan
`UEvidenceSubsystem::GetScoreVuParPolice()` (le registre reste la **source unique** des scores, voir [source unique](#notion-source-unique-evenement)) :

  score final = 100 × Σ (gravité × intensité **au moment où la police l'a vue**) / total

Le total est **le même** que celui du score de détection (`GetTotalMaximal()` : gravités des preuves enregistrées sauf Invalides + gravité retirée D014). Exemple du niveau de test : 2 taches (gravité 2, intactes, vues) + empreinte (gravité 7, UV, pas vue) → 100 × 4 / 11 = **36,4 %**.

`CalculerResultat()` parcourt une fois le registre :
- **vues** : `bVueParPolice` ;
- **restantes** : Active, pas vue, pas évacuée (UV seulement, ou ronde interrompue par une arrestation) ;
- **traitées** : Neutralisée **ou** emplacement `HorsZone` (préparé pour T008) ;
- **traces du joueur** : `bCreeParJoueur` (outils souillés) ;
- **temps utilisé** : durée de jeu du Nettoyage (2.4) ;
- **succès** = raison ≠ Arrete **et** score ≤ seuil (+ une marge de 0,0001 pour qu'un 25,000001 % issu du calcul en `float` ne rate pas un seuil de 25 %).
`Terminer()` calcule, passe en Resultat, écrit le bilan dans le log, **puis** diffuse `OnMissionTerminee` : l'écran reçoit un bilan complet.

<a id="notion-ustruct"></a>
> **Notion nouvelle — `USTRUCT(BlueprintType)` : une structure de données exposée**
> Une **structure** (`struct`, préfixe `F`) regroupe plusieurs valeurs sous un seul nom, sans comportement : `FResultatMission` contient la raison, le succès, le score, les compteurs, le temps. Avec `USTRUCT(BlueprintType)` + `GENERATED_BODY()` et des champs `UPROPERTY`, Unreal la connaît : on peut la passer dans un événement (`OnMissionTerminee`), la lire en Blueprint (nœud *Break ResultatMission*) et l'afficher dans le débogueur. Différence avec une classe `U…` : une structure se **copie** (passer `Resultat` à une fonction donne une copie, ou une référence `const FResultatMission&` pour éviter la copie) ; elle n'est pas gérée par le ramasse-miettes et n'a pas besoin de `NewObject`. Équivalent éditeur : *Structure* (clic droit → Blueprint → Structure) — ici définie en C++. (Ajoutée à `doc/notions.md`.)

#### 2.7 La touche E : Nettoyer **ou** Utiliser, la cible décide
Aujourd'hui, E (`IA_Essuyer`) est branchée **dans le graphe** de `BP_FirstPersonCharacter` → `TenterNettoyage`. Choix : **lier la même Input Action une deuxième fois, en C++**, à `EntreeUtiliser()` (propriété `ActionUtiliser` = `IA_Essuyer`, sortie *Started*). Les deux liaisons se déclenchent à chaque appui ([coexistence C++ / graphe](#notion-entrees-cpp)) ; chacune ne fait quelque chose que si **la cible visée** l'autorise :
- sur une preuve : `TenterNettoyage` nettoie ; `EntreeUtiliser` ne fait rien (pas d'`Utiliser` dans le profil d'une preuve) ;
- sur le bouton : `EntreeUtiliser` appelle `ABoutonEchapper::Utiliser` ; `TenterNettoyage` ne fait rien (le bouton n'a pas `Wipe`, ce n'est pas une `APreuveNettoyable`).
Pourquoi ce choix : **aucune seconde visée** (on lit `GetCurrentFocus()` / `CanFocusPerform(Utiliser)` de l'unique `UInteractionComponent`), **rien à retoucher** dans le bloc Essuyer validé du graphe, **pas de nouvel asset** d'entrée (pas de 2ᵉ action sur la même touche dans `IMC_Default`). Écarté : une fonction C++ « E » qui aiguillerait vers Nettoyer ou Utiliser — plus propre à terme, mais elle exigeait de débrancher le bloc Essuyer du graphe (geste du développeur, risque de double nettoyage si oublié, cf. piège de la molette en T006).
`EntreeUtiliser` suit la règle du prompt : rien si un objet est tenu. Le `Cast<ABoutonEchapper>` est volontaire : un seul objet utilisable existe ; une **interface** commune viendra avec le deuxième (porte, interrupteur), pas avant.

Prompt : `UWidgetInteraction` affiche pour `Utiliser` le texte **de la cible** (`ABoutonEchapper::TextePrompt` = « E : S'échapper »), sinon celui de la table. La table de `WBP_Interaction` est surchargée dans le Blueprint ([valeur surchargée](editeur-contenu.md#notion-valeur-surchargee)) : la nouvelle entrée C++ « E : Utiliser » n'y arrive pas. Pour ne pas dépendre de ce réglage, si la table n'a pas de ligne Utiliser, la ligne de la cible est **ajoutée à la fin** quand même.

#### 2.8 Le tableau dans le monde (`ATableauObjectifs`, `UWidgetComponent`)
Racine vide + `Panneau` (cube du moteur à l'échelle 0,05 × 2,1 × 1,5 → planche de 5 × 210 × 150 cm) + `Ecran`. La racine est vide pour que l'échelle de la planche ne déforme pas l'écran. Écran : 1000 × 700 px, échelle 0,2 → 200 × 140 cm, 3,5 cm devant la planche, sans collision (la planche bloque déjà joueur et visée). La face avant est l'**axe X** de l'acteur (flèche rouge).

<a id="notion-widgetcomponent"></a>
> **Notion nouvelle — `UWidgetComponent` : un widget UMG affiché dans le monde**
> Un widget est d'habitude collé à l'écran (*Add to Viewport*). Le composant **Widget** (`UWidgetComponent`, module UMG) le dessine à la place **sur un rectangle placé dans le niveau**, comme une affiche ou un écran de télévision : on le voit de loin, en perspective, caché par les murs. Réglages (Détails → *User Interface*) : **Widget Class** (le Widget Blueprint à afficher), **Space** = *World* (dans le monde ; *Screen* le collerait à l'écran au-dessus d'un point), **Draw Size** (taille en pixels du widget ; 1 pixel = 1 cm avant l'échelle du composant). Le widget est créé par le composant au début de la partie : son `NativeConstruct` s'exécute comme pour un widget d'écran, mais il n'a pas forcément de joueur propriétaire, d'où `GetWorld()` plutôt que `GetOwningPlayerPawn()`. Équivalent Blueprint : *Add Component* → *Widget*. (Ajoutée à `doc/notions.md`.)

`UWidgetTableauObjectifs` : 4 textes `BindWidget` ([BindWidget](#notion-bindwidget)). Au `NativeConstruct` ([cycle de vie](#notion-nativeconstruct)) il s'abonne à `OnPhaseChange` et `OnChronoChange` puis lit l'état actuel : l'ordre des `BeginPlay` entre le tableau et `AConfigMission` n'est pas garanti, donc il doit marcher dans les deux ordres. Textes réglables : `FormatObjectif` (« - {0} »), `FormatChrono` (« Temps restant : {Temps} »), `TexteSansMission`.

#### 2.9 HUD : créé par le personnage (pas par le PlayerController)
Même raison que la ceinture (T006) : le PlayerController du niveau de mission est le **Blueprint du modèle**, sans classe C++ à nous (le reparenter est risqué) ; le personnage sait déjà créer ses widgets au bon moment (`BeginPlay` / `NotifyControllerChanged`, [notion](#notion-createwidget-cpp)). Dans le menu il n'y a pas de personnage, donc pas de HUD. `PreparerInterfaceJoueur()` regroupe : ceinture, chrono, mode d'entrée « jeu » (2.11). `UWidgetHudMission` se montre (`HitTestInvisible` : visible mais ne capte pas la souris) en phase Nettoyage seulement, `Collapsed` sinon.

#### 2.10 Écran de résultat, pause, retour au menu
`APersonnageNettoyeur::GererFinMission` (abonnée à `OnMissionTerminee` au `BeginPlay`, désabonnée à l'`EndPlay`) :
1. coupe le mode lancer **puis** `ReleaseGrab()` — dans cet ordre, sinon `ReleaseGrab` **lancerait** l'objet tenu (D019) ; cas « fin du chrono en portant une caisse » ;
2. crée `WBP_Resultat`, `AfficherResultat(Resultat)`, `AddToViewport(100)` (au-dessus de tout), retire le HUD ;
3. entrées **UI seulement**, focus sur l'écran, curseur visible ;
4. `UGameplayStatics::SetGamePaused(true)`.
`UWidgetResultat` : textes réglables (titres, 3 raisons, `FormatDetails` avec `{Raison} {Score} {Seuil} {Vues} {Restantes} {Traitees} {Traces} {Temps}`), une décimale pour les % ([FText::Format](#notion-ftext-format)). Le bouton désactive son clic (un seul compte), lève la pause, puis `OpenLevelBySoftObjectPtr(NiveauMenu)`. Si `NiveauMenu` est vide : Warning et **relance du niveau** plutôt que de laisser le joueur bloqué en pause.

<a id="notion-pause-modes-entree"></a>
> **Notion nouvelle — Pause (`SetGamePaused`) et modes d'entrée (`FInputModeGameOnly` / `FInputModeUIOnly`, curseur)**
> `UGameplayStatics::SetGamePaused(this, true)` **arrête le monde** : physique, minuteries, Tick des acteurs. L'interface (UMG) continue, elle, de répondre à la souris : c'est ce qui permet de cliquer « Retour au menu » pendant la pause. Le **mode d'entrée** dit qui reçoit clavier et souris : `FInputModeGameOnly` = tout va au jeu (souris captée pour tourner la caméra, curseur caché) ; `FInputModeUIOnly` = tout va à l'interface (les touches de jeu ne font plus rien ; `SetWidgetToFocus(Widget->TakeWidget())` donne le focus clavier au widget, `SetLockMouseToViewportBehavior(DoNotLock)` laisse la souris sortir de la fenêtre) ; `FInputModeGameAndUI` mélange les deux. On l'applique avec `PlayerController->SetInputMode(...)` et on montre le curseur avec `SetShowMouseCursor(true)`. **Piège :** ces réglages sont rangés dans la **fenêtre du jeu** (le viewport), qui **survit** au changement de niveau ; venant du menu (UI seulement), le niveau de mission recevrait encore ses touches comme un menu. Il faut donc remettre `FInputModeGameOnly` au début de la mission (c'est fait dans `PreparerInterfaceJoueur`). Pour qu'un widget puisse recevoir le focus, il doit être *focusable* : `SetIsFocusable(true)` **dans son constructeur** (le réglage n'est plus lu ensuite). Équivalent Blueprint : *Set Game Paused*, *Set Input Mode Game Only* / *UI Only*, *Set Show Mouse Cursor*. (Ajoutée à `doc/notions.md`.)

<a id="notion-openlevel"></a>
> **Notion nouvelle — Changer de niveau : `OpenLevel`, `TSoftObjectPtr<UWorld>`**
> `UGameplayStatics::OpenLevel(this, NomDuNiveau)` (ou `OpenLevelBySoftObjectPtr(this, Niveau)`) **décharge** le niveau actuel et en charge un autre à l'image suivante. Tout le monde actuel est détruit : acteurs, personnage, PlayerController, Game Mode **et sous-systèmes de monde** (le registre des preuves, la mission). Le nouveau niveau recrée tout à neuf : c'est pour ça qu'une mission relancée repart **de zéro** (chrono, preuves, ceinture) sans aucun code de « remise à zéro ». Pour désigner un niveau dans une propriété, on utilise `TSoftObjectPtr<UWorld>` : une **référence « molle »** qui garde le chemin de l'asset sans le charger en mémoire (un niveau est gros ; on ne le charge qu'au moment de l'ouvrir). Dans les Détails, elle s'affiche comme un sélecteur de niveau. `IsNull()` dit si elle est vide. Équivalent Blueprint : *Open Level (by Object Reference)* / *Open Level (by Name)*. (Ajoutée à `doc/notions.md`.)

#### 2.11 Menu principal : `AControleurMenu` + `UWidgetMenuPrincipal`
Un niveau `L_MenuPrincipal` vide, dont le Game Mode (`BP_GameModeMenu`, simple Blueprint de *Game Mode Base*, [Game Mode](editeur-contenu.md#notion-game-mode)) a **Default Pawn Class = None** (pas de personnage, donc pas de HUD ni de touches de jeu) et **Player Controller Class = `BP_ControleurMenu`**. Pas de GameMode C++ : il n'apporterait que deux réglages par défaut, faisables dans le Blueprint.

<a id="notion-playercontroller-cpp"></a>
> **Notion nouvelle — Un PlayerController en C++ (`APlayerController`, `BeginPlay`, `UKismetSystemLibrary::QuitGame`)**
> Le **PlayerController** représente le joueur humain (ses entrées, sa caméra, son écran) ; le personnage (pawn) n'est que le corps qu'il contrôle. Un menu n'a pas de corps : c'est donc le PlayerController qui affiche le widget du menu. On écrit une classe enfant d'`APlayerController` ; dans son `BeginPlay`, `IsLocalController()` vérifie qu'il s'agit du joueur de cette machine, puis `CreateWidget<…>(this, Classe)` (le contrôleur est lui-même le « joueur propriétaire »), `AddToViewport()`, mode d'entrée UI seulement et curseur. On en fait un Blueprint enfant pour choisir le widget dans les Class Defaults, et le Game Mode du niveau le désigne. Pour fermer le jeu : `UKismetSystemLibrary::QuitGame(this, Controleur, EQuitPreference::Quit, false)` (en *Play In Editor*, cela arrête seulement la partie). Équivalent Blueprint : *Quit Game*. (Ajoutée à `doc/notions.md`.)

<a id="notion-bouton-onclicked"></a>
> **Notion nouvelle — Réagir au clic d'un bouton UMG en C++ (`UButton::OnClicked`, `SetIsEnabled`)**
> Un *Button* du Concepteur diffuse l'événement `OnClicked` quand on clique dessus (le nœud vert *On Clicked (BoutonJouer)* du Graphe). En C++, on récupère le bouton par `BindWidget` ([notion](#notion-bindwidget)), puis au `NativeConstruct` : `BoutonJouer->OnClicked.AddUniqueDynamic(this, &UMaClasse::GererClicJouer);` — la fonction abonnée est une `UFUNCTION()` sans paramètre ([AddDynamic](#notion-adddynamic-endplay)) ; on se désabonne au `NativeDestruct`. Le texte « Jouer » est un *Text* **enfant** du bouton dans la Hiérarchie. `SetIsEnabled(false)` grise le bouton et ignore les clics suivants (utile quand l'action, comme un changement de niveau, n'a lieu qu'à l'image suivante). (Ajoutée à `doc/notions.md`.)

#### 2.12 Commandes console (hors Shipping)
Dans `MissionSubsystem.cpp`, sur le modèle de T003/T005 ([commande console](#notion-commande-console), [namespace anonyme](#notion-namespace-anonyme) ; noms vérifiés uniques dans `Source/` pour l'*unity build*, d'où `NomEnumMission` et non `NomValeurEnum`, déjà pris par `EvidenceSubsystem.cpp`) :
- `Nettoyeur.Mission.Etat` → `LoguerEtat()` : mission, phase, chrono (« 07:42 » et secondes), seuil, score de détection (risque), score vu par la police, total ; en phase Résultat, la ligne du bilan ;
- `Nettoyeur.Mission.FinChrono` → `TerminerNettoyage()` (Warning hors Nettoyage) ;
- `Nettoyeur.Mission.Echapper` → `Echapper()` ;
- `Nettoyeur.Mission.Arreter` → `SignalerArrestation()` ;
- `Nettoyeur.Mission.Duree <secondes>` → `DefinirTempsRestant()` : relance la minuterie avec ce temps (≥ 1 s), pendant le Nettoyage seulement.

### 3. Configuration
- `Nettoyeur.Build.cs` : **inchangé** (UMG en public depuis T001, Slate / SlateCore en privé depuis T006 : `UWidgetComponent`, `UButton`, `FInputModeUIOnly` sont couverts).
- Aucun `.ini` modifié par moi. À faire par `editeur-contenu` : *Game Default Map* = `L_MenuPrincipal` (`Config/DefaultEngine.ini`, clé `GameDefaultMap`) ; *Editor Startup Map* inchangée.

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi (éditeur ouvert, assets hors périmètre). Procédures pas à pas dans la fiche `doc/taches/T007-mission-menus.md` : « Procédure éditeur pour `editeur-contenu` » (A à J) et « Geste du développeur : retirer le faux « Mission terminée » » (nœud par nœud).

### 5. Compilation et tests
- **Compilation : non faite** (consigne : éditeur ouvert, l'orchestrateur compile éditeur fermé). Nouvelles classes, `UPROPERTY`, `UFUNCTION`, valeur d'enum : **Live Coding ne suffit pas**. Relecture faite : `.generated.h` en dernier include de chaque `.h` ; chemins d'include depuis `Mission/` en `"Nettoyeur/Evidence/…"` ([chemins d'include](#notion-chemins-include)) ; signatures vérifiées dans les en-têtes UE 5.7 (`OpenLevelBySoftObjectPtr`, `SetGamePaused`, `GetCurrentLevelName`, `QuitGame`, `FInputModeUIOnly::SetWidgetToFocus` / `SetLockMouseToViewportBehavior`, `UWidgetComponent::SetWidgetSpace` / `SetDrawSize`, `UUserWidget::SetIsFocusable`, `UWorld::GetTimeSeconds` (double), `UWorld::GetTimerManager() const`, `FTimerManager::GetTimerRemaining`) ; aucune fonction `UFUNCTION` qui rend une référence (`GetResultat` rend une copie).
- **Risques de compilation relevés** : (1) délégué dynamique avec une structure en paramètre `const FResultatMission&` (forme standard, mais première fois dans le projet) ; (2) `PersonnageNettoyeur.h` inclut maintenant `Mission/MissionTypes.h` (nécessaire au paramètre de `GererFinMission`) ; (3) `TSoftObjectPtr<UWorld>` avec `UWorld` seulement annoncé dans les `.h` ; (4) constantes `FVector` / `FVector2D` globales dans un namespace anonyme (`TableauObjectifs.cpp`).
- **Tests : non faits** (code non compilé, assets à créer). Procédure M1–M15 avec valeurs attendues dans la fiche.

### 6. Git
- Aucun commit (consigne de l'orchestrateur). Message proposé : `T007: ajouter la mission (phases, chrono, ronde simulée, résultat), le bouton S'échapper, le tableau, le HUD et le menu (code, avant compilation)`.

### 7. Résultat et points ouverts
- Code des points 1 à 9 écrit, **non compilé, non testé**.
- **Pour T010** : remplacer le contenu de `UMissionSubsystem::LancerRonde()` (2 lignes) ; la règle `PeutEtreVueParPolice()` et `MarquerVueParPolice()` sont prêtes ; `Echapper()` pendant la Ronde est déjà prévu.
- **Pour T008** : une preuve évacuée qui est **détruite** quitte le registre ; elle ne sera plus comptée dans « traitées » (seulement dans le total, D014). T008 devra soit la passer `HorsZone` avant de la détruire **et** compter les preuves détruites évacuées, soit ne pas la détruire.
- **Question de règle pour l'orchestrateur** : la ronde simulée suit la fiche à la lettre (toute preuve Active + Directe est vue). Un **outil souillé rangé dans la ceinture** du joueur est donc « vu » même quand le joueur s'échappe avec. Faut-il exclure les preuves portées par le joueur quand il s'échappe ? (Pas implémenté.)
- `TexteObjectifMission` (« Mission 1 — Première maison ») et la fonction `AfficherMissionTerminee` de `WBP_Interaction` deviennent inutiles après le geste du développeur : à supprimer par `editeur-contenu` / le développeur (fiche, section K, étape 7).
- Propositions pour `decisions.md` : (a) démarrage par `AConfigMission` posé dans le niveau ; (b) E lié deux fois (graphe : Essuyer ; C++ : Utiliser), la cible décide ; (c) indicateur `bVueParPolice` distinct de `bDecouverte` ; (d) HUD et écran de résultat créés par le personnage, menu par `AControleurMenu` ; (e) phase `Aucune` en plus des trois phases de D025.

### Pièges / gestes clés (pour le Fil pédagogique)
- **Le mode d'entrée survit au changement de niveau.** Le menu passe la fenêtre en « UI seulement » ; sans `SetInputMode(FInputModeGameOnly)` au début de la mission, le joueur arriverait dans le niveau avec le curseur et des touches mortes. Geste clé : chaque écran remet le mode d'entrée **qu'il veut**, il ne compte pas sur le précédent.
- **Relâcher n'est pas lâcher en mode lancer.** À la fin du chrono, appeler seulement `ReleaseGrab()` aurait **lancé** la caisse tenue (D019) : il faut couper le mode lancer d'abord. Leçon : avant de réutiliser une fonction existante, relire ce qu'elle fait dans **tous** ses états.
- **Une touche, deux liaisons, la cible décide.** Plutôt que de débrancher le bloc Essuyer validé, on lie la même action en C++ et on laisse le profil de la cible choisir. À l'inverse de la molette de T006 (deux liaisons qui faisaient la **même** chose = double effet), ici les deux liaisons font des choses **exclusives**.
- **Rien à remettre à zéro.** Relancer la mission = `OpenLevel` : le monde, ses acteurs et ses sous-systèmes sont recréés. Pas besoin d'écrire une fonction « Reset » (qui oublierait toujours quelque chose).
- **Un widget qui écoute doit d'abord lire.** Les événements ne partent qu'aux **changements** : le tableau et le HUD lisent l'état actuel à leur construction, puis écoutent ; sinon ils rateraient la mission démarrée avant eux (l'ordre des `BeginPlay` n'est pas garanti).
- **Deux sens pour « découvert ».** « Le joueur l'a vue » et « la police l'a vue » sont deux informations : deux variables. Réutiliser `bDecouverte` aurait été plus court et faux.

---

## T006 — Outils en main et inventaire (ceinture) (code) — 2026-12-09

> **Ajout orchestrateur (2026-12-09) — teinte de l'outil souillé.** Le développeur a constaté que l'éponge se salit bien (log) mais que rien ne le montre. Ajout dans `AOutil` :
> - Remarque QA D3 : la couleur de départ de `BasicShapeMaterial` est un gris à 0,9, pas un blanc pur.
> - `CouleurSouillure` (rouge foncé par défaut) et `NomParametreCouleur` (« Color », le paramètre de `BasicShapeMaterial`), réglables dans le Blueprint de l'outil, catégorie *Outil | Souillure* ;
> - `MettreAJourTeinte()`, appelée après chaque souillure : au premier appel, `CreateAndSetMaterialInstanceDynamic(0)` remplace le matériau partagé par une copie propre à l'outil ([MID](#notion-mid)) et lit la couleur d'origine avec `GetVectorParameterValue` (Warning unique si le paramètre manque) ; ensuite `SetVectorParameterValue` avec `FMath::Lerp(CouleurOrigine, CouleurSouillure, Intensite)` ([Lerp](#notion-lerp-clamp-sign)). La couleur passe donc de la couleur d'origine du matériau (gris clair à 0,9) au rouge foncé en 4 essuyages de sang (0,25 par essuyage, éponge comme serpillière).
> - **Pourquoi une copie du matériau :** `BasicShapeMaterial` est partagé par beaucoup de formes ; le teinter directement rougirait tout le niveau.
> - Apparence seulement (GDD §5.2) : la donnée reste l'intensité de la preuve.
> - Équivalent manuel : dans un Blueprint, nœud *Create Dynamic Material Instance* (Element Index 0) puis *Set Vector Parameter Value* (Parameter Name `Color`) avec un *Lerp (LinearColor)*.

> **Correction orchestrateur (2026-12-09) — QA T006, P2 : outil lâché qui traverse le sol.** Sur 3 lâchers, l'éponge a traversé 2 fois la dalle de 10 cm (chute d'environ 1,3 m, objet petit, pas de physique de 1/30 s). Deux changements :
> - `AOutil` (constructeur) : `MeshOutil->BodyInstance.bUseCCD = true`. **CCD** (*Continuous Collision Detection*, détection de collision continue) : au lieu de regarder seulement où est l'objet à chaque pas de physique, le moteur vérifie aussi le trajet entre deux pas ; un objet rapide ne peut plus « sauter » par-dessus un mur fin. Coût un peu plus élevé, négligeable pour quelques outils. Équivalent manuel : Blueprint de l'outil → composant *MeshOutil* → *Physics* → (options avancées) **Use CCD** ✓.
> - `UInventaireComponent::LacherOutilEnMain` : l'outil est **posé sur le sol** au lieu d'être lâché à hauteur des yeux — un tracé de rayon vers le bas (500 cm) trouve le sol sous le point de dépôt, et l'outil est placé à `sol + demi-hauteur + 1 cm`. La demi-hauteur vient des dimensions du mesh (`GetStaticMesh()->GetBounds().BoxExtent` × échelle). Un outil plus haut que large (la serpillière) est **couché** (Pitch 90) : remarque QA C1.
> - **Piège pour le fil pédagogique :** la physique ne voit le monde qu'image par image ; un objet petit et rapide peut passer « entre deux images » à travers un sol. Réponses classiques : CCD, sols plus épais, ou ne pas faire tomber de haut.

> **Correction orchestrateur (2026-12-09) — QA T006, P2-bis : lâcher en regardant vers le bas.** Le point de dépôt suivait le regard ; vers le bas, il tombait contre la capsule du joueur (rayon 34 cm), la physique séparait violemment les deux corps et l'éponge était éjectée hors du niveau. `LacherOutilEnMain` est réécrite :
> 1. **Seul le cap (Yaw) compte** : l'outil est posé *devant* le joueur, à plat, quel que soit le regard.
> 2. **Distance minimale** = rayon de la capsule (`GetSimpleCollisionRadius`) + demi-longueur de l'outil vers l'avant + 10 cm ; la serpillière est couchée **en travers** (Pitch 90, Yaw + 90) pour que son grand côté ne pointe pas vers le joueur.
> 3. Un mur plus proche fait reculer le point de dépôt devant lui ; un tracé vers le bas pose l'outil **sur** le sol (P2).
> 4. **Vérification de place libre** : `OverlapBlockingTestByProfile` avec la boîte de l'outil (profil *PhysicsActor*, joueur **non** ignoré) à sa place finale. Si la place est prise (mur trop près, meuble, autre outil, joueur), **l'outil reste en main** et la barre affiche « Pas de place pour poser l'outil ici ».
> <a id="notion-overlap-test"></a>
> - **Notion — test de chevauchement (*overlap test*)** : au lieu de tirer un rayon (une ligne), on demande au moteur « si je mettais cette forme (boîte, sphère, capsule) ici, toucherait-elle quelque chose de bloquant ? ». C'est la bonne question avant de faire apparaître ou poser un objet. Équivalent Blueprint : *Box Overlap Actors* ou *Box Trace* sur place.
> - **Piège pour le fil pédagogique** : on avait testé le lâcher en regardant devant, pas vers le bas. Un bon test essaie aussi les cas extrêmes (regard aux pieds, au plafond, collé à un mur).
> - Remarque QA D2 : la phrase « si la progression a changé » du §2.4 est juste — le test est fait dans `ComposantNettoyage.cpp` (`FMath::IsNearlyEqual(Progression, ProgressionAvant)` → `return` avant `Souiller()`).

> **Correction orchestrateur (2026-12-09) — QA T006, P3 : un outil coincé sous le joueur explose.** Un objet léger (0,2 à 2 kg) coincé sous le bord de la capsule du personnage était projeté à 20–80 m/s, et une pile d'outils sans amortissement tournait sans fin jusque sous le joueur. Fonction `ReglerPhysiqueAuSol` (dans `Outil.cpp`, appelée au `BeginPlay` et dans `Poser`) :
> - `SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore)` : le joueur **traverse** les outils au sol au lieu de les écraser ; la visée (canal *Visibility*) les trouve toujours. Équivalent manuel : composant *MeshOutil* → *Collision Presets* = **Custom** → ligne **Pawn** = **Ignore**.
> - `CanCharacterStepUpOn = ECB_No` : le personnage ne tente pas de monter dessus (*Can Character Step Up On* = No).
> - `SetLinearDamping(0.5)` et `SetAngularDamping(2.0)` : l'**amortissement** freine le déplacement et la rotation (une sorte de frottement de l'air), donc un outil qui roule finit par s'arrêter. Équivalent manuel : *Physics* → *Linear Damping* / *Angular Damping*.
> - **Piège pour le fil pédagogique :** la physique d'un personnage (capsule poussée par le code de déplacement) et celle des petits objets ne s'entendent pas bien ; dans beaucoup de jeux, les petits objets ignorent le joueur, ou le joueur les pousse avec une force limitée.
> - Le test de place libre du lâcher (P2-bis) utilise le **profil** *PhysicsActor*, qui bloque toujours le Pawn : il continue donc de refuser de poser un outil dans le joueur.





**Objectif :** les outils deviennent des objets physiques qu'on ramasse (F), qu'on choisit (1–4, molette), qu'on tient devant la caméra et qu'on lâche (G) ; une ceinture de 4 emplacements s'affiche en bas de l'écran ; le poids porté ralentit la marche ; **nettoyer exige l'outil compatible** avec le type de preuve ; un outil souillable qui essuie du sang devient lui-même une preuve créée par le joueur.
**Étape du GDD :** §6 (outils), §4.6 ; `doc/design/deroulement-mission.md` (« une action n'est proposée qu'avec le bon outil en main ») ; D021.
**Branche :** `tache/T006-outils-inventaire`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Outils/ToolDataAsset.h` — **créé** — `UToolDataAsset` (Data Asset d'un outil) : `NomAffiche`, `Icone`, `Poids`, `ProgressionParEssuyage`, `bDevientSouille`, `TypePreuveSouillure`, `IntensiteSouillureParEssuyage`, et `GetNomOutil()`. Pas de `.cpp` (que des données).
- `Source/Nettoyeur/Outils/Outil.h` / `.cpp` — **créés** — `AOutil` (acteur outil : mesh physique racine, profil [Ramasser], `DonneesOutil`, décalage en main) et l'enum `EEtatOutil` (AuSol, Range, EnMain). Fonctions `Ranger`, `PrendreEnMain`, `Poser`, `Souiller`.
- `Source/Nettoyeur/Outils/InventaireComponent.h` / `.cpp` — **créés** — `UInventaireComponent` (la ceinture), la catégorie de log `LogOutils`, les événements `OnInventaireChange` / `OnMessageInventaire`, la formule de vitesse, et deux commandes console : `Nettoyeur.Inventaire`, `Nettoyeur.TestDonnerOutil`.
- `Source/Nettoyeur/Outils/WidgetCeinture.h` / `.cpp` — **créés** — `UWidgetCeinture`, parent C++ de `WBP_Ceinture` : construit une case par emplacement, surligne l'outil en main, affiche le poids et les messages.
- `Source/Nettoyeur/Evidence/EvidenceTypeDataAsset.h` — **modifié** — champ `OutilsCompatibles` (le champ reporté par T005).
- `Source/Nettoyeur/ComposantNettoyage.h` / `.cpp` — **modifiés** — règles `EstOutilCompatible` et `DecrireOutilsRequis` ; `TenterNettoyage` vérifie l'outil, utilise son efficacité et salit l'outil sur du sang ; le composant trouve la ceinture au BeginPlay.
- `Source/Nettoyeur/PreuveNettoyable.h` / `.cpp` — **modifiés** — `EssuyerAvecProgression(Quantite)` ; `Essuyer()` l'appelle avec la valeur de la preuve (comportement T004 identique).
- `Source/Nettoyeur/PersonnageNettoyeur.h` / `.cpp` — **modifiés** — composant `Inventaire` ; propriétés des Input Actions des outils ; `SetupPlayerInputComponent` (F, G, 1–4, molette) ; `UtiliserMolette` (aiguillage) ; création de la barre (`ClasseWidgetCeinture`, `BeginPlay`, `NotifyControllerChanged`, `EndPlay`).
- `Source/Nettoyeur/WidgetInteraction.h` / `.cpp` — **modifiés** — ligne Wipe selon l'outil en main (« E : Nettoyer (Éponge) » ou « Il faut : Éponge ou Serpillière »), ligne Ramasser avec le nom de l'outil ou « ceinture pleine », abonnement à `OnInventaireChange`, texte réglable `TexteOutilRequis`, entrée par défaut `Ramasser`.
- `Source/Nettoyeur/InteractionTypes.h` — **modifié (hors liste de la fiche, signalé)** — valeur `Ramasser` ajoutée **à la fin** de `EInteractionType`.
- `Source/Nettoyeur/Nettoyeur.Build.cs` — **modifié** — `Slate` et `SlateCore` en dépendances privées (voir §3).
- **Non modifiés :** `InteractionComponent.*` (aucune ligne : voir §2.5), `Evidence/EvidenceComponent.*`, `Evidence/EvidenceSubsystem.*`, `Carry/*`, aucun `.uasset`.
- Docs : cette entrée, `doc/notions.md` (10 notions), `doc/taches/T006-outils-inventaire.md` (statut, procédure éditeur A–H, tests Q1–Q12).

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
DA_Outil_Eponge (UToolDataAsset)   <── DonneesOutil ──  BP_Outil_Eponge (AOutil)  [profil : Ramasser]
   Poids, ProgressionParEssuyage, souillure                      ^ Ranger / PrendreEnMain / Poser
                                                                 |
APersonnageNettoyeur ── F, G, 1-4, molette (C++) ──> UInventaireComponent  (Emplacements[4], IndexEnMain)
        |                                                |  OnInventaireChange ──> UWidgetCeinture (barre)
        |                                                |                    └──> UWidgetInteraction (prompt)
        └─ UInteractionComponent (visée, Grab/Pull) ─ OnHoldChanged(true) ──> RangerOutilEnMain
UComposantNettoyage::TenterNettoyage (E)
   preuve visée ─> EstOutilCompatible(preuve, outil en main) ─> EssuyerAvecProgression(efficacité de l'outil)
                                                            └─> famille Sang ? AOutil::Souiller()
DA_TypePreuve_Sang.OutilsCompatibles = [Éponge, Serpillière]   (vide = mains nues acceptées)
```
Le score (`UEvidenceSubsystem`) n'a pas changé d'une ligne : un outil souillé est une preuve comme les autres (un `UEvidenceComponent` de plus dans le registre).

#### 2.2 Le Data Asset `UToolDataAsset`
Même schéma que `UEvidenceTypeDataAsset` (T005) : voir [Data Asset](#notion-data-asset). Un fichier par **sorte** d'outil ; chaque exemplaire posé dans le niveau pointe vers lui.
- `Poids` sert deux fois : la charge de la ceinture (vitesse) et la **masse physique** de l'outil posé (`SetMassOverrideInKg` au BeginPlay d'`AOutil`) — une seule valeur à régler ([masse imposée](editeur-contenu.md#notion-masse-override)).
- `ProgressionParEssuyage` **remplace**, pour cet outil, la valeur de la preuve : une serpillière à 0,5 nettoie en 2 passes, une éponge à 0,25 en 4.
- `IntensiteSouillureParEssuyage` n'était pas dans la liste de la fiche : il faut bien un pas pour « une intensité qui augmente avec chaque essuyage ». Le ranger dans le DA permet qu'une serpillière se salisse plus vite qu'une éponge si on le veut.
- `GetNomOutil()` est écrite directement dans le `.h` (`{ return ...; }`) : fonction d'une ligne qui ne lit que les champs de la classe. Si `NomAffiche` est vide, elle rend le nom de l'asset : un oubli de réglage reste lisible.
- `EditCondition = "bDevientSouille"` grise les deux champs de souillure pour le chiffon ([EditCondition](#notion-editcondition)).

#### 2.3 La compatibilité dans le type de preuve
```cpp
UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve|Outils")
TArray<TObjectPtr<UToolDataAsset>> OutilsCompatibles;
```
La règle vit dans **le type de preuve** (« le sang se nettoie à l'éponge ou à la serpillière ») et non dans l'outil : quand on ajoutera une preuve, on règle un seul DA. `class UToolDataAsset;` suffit dans le `.h` ([déclaration anticipée](#notion-declaration-anticipee)).

La règle elle-même est une fonction `static` de `UComposantNettoyage` ([fonction static](#notion-static-membre)), utilisée par l'appui sur E **et** par le prompt, comme `TrouverPreuveEssuyable` en T001 :
```cpp
bool UComposantNettoyage::EstOutilCompatible(const APreuveNettoyable* Preuve, const UToolDataAsset* Outil)
{
    // pas de type -> vrai (mains nues, comme T004)
    // on parcourt la liste : une case remplie = un outil est requis ; si c'est Outil -> vrai
    // aucune case remplie (liste vide) -> vrai : aucun outil requis
}
```
- **Préserver T004** : une preuve **sans type**, ou dont le type a une liste vide, se nettoie à mains nues (`Outil == nullptr`) **et** avec n'importe quel outil.
- Une case vide dans la liste (oubli de réglage) est ignorée : elle ne rend pas la preuve impossible à nettoyer.
- `Compatible.Get() == Outil` : on compare les **adresses** des Data Assets. Deux éponges du niveau pointent vers le même `DA_Outil_Eponge`, donc la même adresse.
- `DecrireOutilsRequis` construit « Éponge ou Serpillière » avec `FText::Join` ([FText](#notion-ftext-loctext)) ; le séparateur `" ou "` est un `NSLOCTEXT` ([NSLOCTEXT](#notion-nsloctext)), donc traduisible.

#### 2.4 `TenterNettoyage` filtré par l'outil
Ordre des vérifications (touche E) :
1. `TrouverPreuveEssuyable(cible)` — profil Wipe, preuve active avec de l'intensité (inchangé).
2. Outil en main lu dans la ceinture (`Inventaire->GetOutilEnMain()`, `nullptr` = mains vides). Si `!EstOutilCompatible` → **return** : E ne fait rien, le prompt dit déjà ce qu'il faut.
3. `Quantite = outil ? outil->ProgressionParEssuyage : preuve->ProgressionParEssuyage`, puis `Preuve->EssuyerAvecProgression(Quantite)`.
4. Si la progression a changé **et** que la preuve est de famille `Sang` et qu'un outil est en main → `Outil->Souiller()`. Un appui « dans le vide » (preuve déjà neutralisée) ne salit donc pas l'outil.

`APreuveNettoyable::Essuyer()` garde sa signature (elle est `BlueprintCallable`) et appelle `EssuyerAvecProgression(ProgressionParEssuyage)`. Une `UFUNCTION` ne peut pas être **surchargée** (deux fonctions de même nom avec des paramètres différents) : la réflexion identifie les fonctions par leur seul nom, d'où le nom distinct.

#### 2.5 Le ramassage dans le système d'interaction — choix et justification
Le système existant (T001) : **une** visée (`UInteractionComponent`, sweep par image → `CurrentFocus`), un **profil** par objet (`UInteractionProfileComponent`, liste d'`EInteractionType`), et un **prompt** qui affiche une ligne par interaction autorisée par le profil (`UWidgetInteraction`, table `TextesInteractions`).

**Choix : une nouvelle valeur `Ramasser` dans `EInteractionType`**, que le constructeur d'`AOutil` met dans son profil.
- La touche F appelle `UInventaireComponent::RamasserOutilVise()`, qui lit **la même visée** (`GetCurrentFocus`) et **la même règle** (`CanFocusPerform(Ramasser)`), puis `Cast<AOutil>`. Pas de deuxième rayon, pas de deuxième système de prompt.
- Le prompt affiche la ligne « F : Ramasser » sans code nouveau (boucle générique) ; le seul ajout est le **nom de l'outil** entre parenthèses, et « ceinture pleine » quand il n'y a plus de place.
- Rejeté : un « profil spécial outil » détecté par `Cast<AOutil>` dans le prompt (doublon du système de profils) ; réutiliser `Grab` (l'outil ne se porte pas au Physics Handle, il va dans la ceinture ; et le clic droit est déjà pris par D019).
- La valeur est ajoutée **à la fin** de l'enum : les valeurs existantes gardent leur numéro, rien ne change pour les profils déjà réglés dans les Blueprints.

**Saisir range l'outil (D021, point 8)** : `UInteractionComponent` diffuse déjà `OnHoldChanged(true)` quand un Grab ou un Pull **réussit**. La ceinture s'y abonne au BeginPlay et appelle `RangerOutilEnMain()`. `InteractionComponent.*` n'a donc **pas été modifié** : il n'a pas besoin de connaître la ceinture, et Grab / Pull / Lancer (D019) restent exactement ceux validés. Le refus inverse (pas de ramassage ni de changement d'outil en portant un objet) est dans la ceinture : `MainsOccupees()` lit `IsHoldingObject()`.

#### 2.6 `AOutil` : trois états, une seule racine
```
AuSol  : physique oui, collision oui, visible   — Poser(position, rotation)
Range  : physique non, collision non, caché     — Ranger(camera)         attaché à la caméra
EnMain : physique non, collision non, visible   — PrendreEnMain(camera)  attaché à la caméra, au DecalageEnMain
```
- Le **mesh est la racine** (comme `APreuveNettoyable`) : c'est lui qui simule au sol, et c'est lui qu'on attache. Constructeur : préréglage `PhysicsActor` (bloque aussi le canal Visibility, donc la visée le trouve) et `SetSimulatePhysics(true)`.
- `AttacherA(Support)` : **d'abord** `SetSimulatePhysics(false)` (un corps simulé n'obéit pas à son parent), puis `SetActorEnableCollision(false)` (l'outil en main ne pousse pas le joueur et ne bloque pas la visée), puis `AttachToComponent(caméra, SnapToTargetNotIncludingScale)` et enfin la position **relative** `DecalageEnMain` / `RotationEnMain`. Voir [Attacher un acteur](#notion-attacher-acteur).
- Rangé, l'outil reste attaché à la caméra mais caché : il voyage avec le joueur, et sa preuve de souillure aussi.
- `Poser` : `DetachFromActor(KeepWorldTransform)`, téléportation au point de dépôt (`ETeleportType::TeleportPhysics` : pas de vitesse déduite du saut de position), visible, **collision puis physique** (un corps simulé a besoin de sa collision), vitesses remises à zéro ([SetPhysicsLinearVelocity](#notion-setphysicslinearvelocity)).
- `DecalageEnMain` est sur l'acteur (réglable par Blueprint d'outil) : une serpillière d'un mètre ne se tient pas comme une éponge.
- Sans `DonneesOutil`, un Warning le dit au BeginPlay ; l'outil se ramasse quand même et se comporte comme les mains (efficacité de la preuve, pas de souillure).

#### 2.7 L'outil souillé : un composant ajouté à l'outil lui-même
Au premier essuyage de sang, `AOutil::Souiller()` **ajoute un `UEvidenceComponent` à l'outil** (méthode de l'étape 4b de `CreerPreuve`, voir [composant à l'exécution](#notion-composant-execution)) :
1. `NewObject<UEvidenceComponent>(this, TEXT("PreuveSouillure"))` ;
2. réglages **avant** l'enregistrement : `bCreeParJoueur = true`, `Intensite = IntensiteSouillureParEssuyage`, `DefinirTypePreuve(TypePreuveSouillure)` ;
3. `AddInstanceComponent` puis `RegisterComponent` → son BeginPlay recopie le type (gravité 3) et l'inscrit au registre → le score est recalculé.
Ensuite, à chaque essuyage de sang : `DefinirIntensite(Intensite + pas)` (bornée à 1 par le composant), qui prévient le registre.

**Pourquoi pas `CreerPreuve`** (pourtant « toute preuve créée en jeu passe par CreerPreuve », D020) : `CreerPreuve` **fait apparaître un nouvel acteur** (`ClasseAApparaitre`). Ici la preuve **est** l'outil : avec le composant sur l'outil, elle le suit partout (ceinture, sol, et plus tard contenant T009 ou van T015, qui chercheront le `UEvidenceComponent` de l'objet rangé), et `Nettoyeur.ListePreuves joueur` affiche le nom de l'outil. Un acteur marqueur attaché à l'outil aurait demandé un Blueprint de plus, et les contenants ne l'auraient pas trouvé. `EvidenceSubsystem.cpp` n'étant pas dans le périmètre, l'étape 4b est reproduite (6 lignes) ; **proposition à l'orchestrateur** : une petite fonction `UEvidenceSubsystem::AjouterPreuveA(Acteur, Type, bJoueur)` partagée par `CreerPreuve` et `Souiller` (et nuance à D020).

**Pourquoi pas un composant prévu dès le constructeur** : il s'enregistrerait au BeginPlay comme preuve **active d'intensité 1** — le score compterait un outil propre comme une preuve. Le registre n'a pas d'état « pas encore une preuve ».

**Famille proposée pour `DA_TypePreuve_OutilSouille` : Sang** (gravité 3, Directe, classe vide, aucun outil compatible). C'est du sang sur un objet ; la lampe UV (T013) et le rinçage (T012) testeront la famille. Aucun risque de boucle : seul un `APreuveNettoyable` s'essuie, pas un outil.

#### 2.8 `UInventaireComponent` : la ceinture
- `Emplacements` : `TArray<TObjectPtr<AOutil>>` de taille `NombreEmplacements` (créé au BeginPlay par `Init(nullptr, N)`), `nullptr` = case libre ; `IndexEnMain` (`INDEX_NONE` = −1 = mains vides). `Find(nullptr)` donne le premier emplacement libre ([TArray](#notion-tarray)).
- `Ramasser(Outil)` refuse (false) : outil invalide ou pas au sol, déjà dans la ceinture, mains occupées, **ceinture pleine** (diffuse `OnMessageInventaire(TexteCeinturePleine)` et écrit une ligne `Display` dans `LogOutils` ; l'outil reste au sol). Sinon : case libre, `Outil->Ranger(caméra)`, diffusion.
- `SelectionnerEmplacement(Index)` : emplacement vide **ou** déjà en main → mains vides (seule façon de libérer les mains sans saisir un objet : « appuyer deux fois sur 1 range l'éponge ») ; sinon l'outil de la case passe en main. `ChangerOutilEnMain` range l'ancien puis montre le nouveau.
- `SelectionSuivante/Precedente` : prochain emplacement **occupé** dans le sens voulu, en boucle :
  ```cpp
  const int32 Index = ((Depart + Pas * Decalage) % Nombre + Nombre) % Nombre;
  ```
  `%` (modulo) donne le reste de la division : `5 % 4 = 1`, donc après la case 3 on revient à la case 0. En C++, `-1 % 4` vaut **−1** (le signe suit le nombre divisé) ; ajouter `Nombre` puis refaire `% Nombre` ramène tout résultat dans 0…`Nombre`−1. Mains vides : on part « avant la première case » (Suivante → premier outil) ou « après la dernière » (Précédente → dernier outil).
- `LacherOutilEnMain` : point de dépôt `DistanceLacher` (70 cm) devant les **yeux** (`GetActorEyesViewPoint` : pour un pawn, position des yeux et rotation du contrôleur, voir [point de vue](#notion-player-view-point)). Un Line Trace vers ce point ([Line Trace](#notion-line-trace-sweep)) : si un mur est plus près, l'outil est posé 15 cm avant le mur pour ne pas passer au travers.
- `GererChangementTenue(true)` → `RangerOutilEnMain()` (voir 2.5). Abonnement `AddUniqueDynamic` au BeginPlay, `RemoveDynamic` à l'EndPlay ([abonnement C++](#notion-adddynamic-endplay)).
- `OublierOutilsDetruits()` vide une case dont l'outil a été détruit ([IsValid](#notion-isvalid)) : aucune action ne plante si un outil disparaît.
- **Support des outils** : la `UCameraComponent` du personnage (trouvée par `FindComponentByClass`), sinon la racine.

**Vitesse** — appliquée après chaque changement (`NotifierChangement` → `MettreAJourVitesse` puis `OnInventaireChange.Broadcast()`) :
```
MaxWalkSpeed = VitesseBase × (1 − ReductionVitesseMax × Min(PoidsTotal / PoidsDeReference, 1))
ex. base 600, réf. 5 kg, −30 % : éponge 0,3 + serpillière 2 = 2,3 kg → charge 0,46 → 600 × 0,862 = 517,2 cm/s
    10 kg → charge plafonnée à 1 → 420 cm/s (jamais moins)
```
`VitesseBase` est **lue** sur le Character Movement au BeginPlay (valeur réglée dans le Blueprint du personnage) au lieu d'être recopiée : une seule source. Elle est visible (grisée) sur l'instance en jeu ([VisibleInstanceOnly](#notion-visibleinstanceonly-units)). Voir [Character Movement](#notion-character-movement). Limite : si une autre mécanique change `MaxWalkSpeed` plus tard (accroupi, course), il faudra combiner les deux (point ouvert).

#### 2.9 Les entrées liées en C++ — choix et justification
Les blocs existants (Grab, Lancer, Pull, Essuyer) sont des nœuds *EnhancedInputAction* du graphe de `BP_FirstPersonCharacter`. Pour F, G, 1–4 et la molette, j'ai choisi une **liaison en C++** dans `APersonnageNettoyeur::SetupPlayerInputComponent` ([notion](#notion-entrees-cpp)) :
- **pas de graphe à monter à la main** (les graphes ne se scriptent pas de façon fiable, CLAUDE.md §6) : `editeur-contenu` n'a qu'à remplir des cases de Class Defaults (faisable par MCP) ;
- l'erreur « Triggered au lieu de Started » est impossible : `ETriggerEvent::Started` est écrit dans le code ;
- les 4 touches d'emplacement passent par **une seule** fonction, avec le numéro en « charge utile » ;
- les liaisons C++ et les nœuds du graphe **coexistent** sur le même composant d'entrée : rien ne change pour les blocs existants.
Seule action dans le graphe : **supprimer le bloc molette** (*IA_PuissanceLancer → Ajuster Puissance Lancer*). Sinon, en lancer armé, la puissance changerait de deux pas par cran (graphe **et** C++).

**Aiguillage de la molette** (point 7) — une seule fonction, `APersonnageNettoyeur::UtiliserMolette(float)`, `BlueprintCallable` :
```cpp
if (InteractionComponent && InteractionComponent->IsModeLancer())
    InteractionComponent->AjusterPuissanceLancer(ValeurMolette);    // T002b inchangée
else if (Inventaire)
    ValeurMolette > 0 ? SelectionPrecedente() : SelectionSuivante(); // cran vers le haut = précédent
```
Elle est dans le personnage parce que c'est lui qui possède les deux composants ; `AjusterPuissanceLancer` reste disponible telle quelle. Pendant un port **non armé**, la ceinture refuse elle-même le changement (mains occupées).

#### 2.10 La barre : `UWidgetCeinture`, construite en C++
- Trois éléments facultatifs du Concepteur (`BindWidgetOptional`, [notion](#notion-bindwidget)) : `BoiteCases` (Horizontal Box), `TextePoids`, `TexteMessage`.
- `ConstruireCases(N)` crée **dans le C++** une case par emplacement : `Border` (fond coloré) › `SizeBox` (64 × 64) › `Overlay` (empile) › `Image` (icône) + `Text` (nom) + `Text` (numéro). Voir [widgets en C++](#notion-widget-cpp). Avantage : l'éditeur n'a que 3 éléments à poser au lieu d'une douzaine, et changer `NombreEmplacements` change la barre sans retoucher le Concepteur.
- `Rafraichir()` (à chaque `OnInventaireChange`) : fond `CouleurCaseActive` pour l'outil en main ; icône si le DA en a une, sinon le nom (la piste art n'a pas encore d'icônes) ; poids avec une décimale (`FText::FormatNamed` + `FNumberFormattingOptions`, [notion](#notion-ftext-format)).
- Message « ceinture pleine » : affiché puis effacé par une **minuterie** de 2,5 s ([minuterie](#notion-timer)). Un nouveau message relance la même minuterie.
- **Création par le personnage** : `ClasseWidgetCeinture` (Class Defaults) ; `CreerWidgetCeinture()` est appelée au `BeginPlay` et à `NotifyControllerChanged` (la première des deux où un `PlayerController` **local** contrôle le personnage la crée ; les suivantes ne font rien) ; `DefinirInventaire` est appelé **avant** `AddToViewport` ; `EndPlay` retire la barre. Voir [CreateWidget en C++](#notion-createwidget-cpp). Pas de nœuds *Create Widget* à ajouter au graphe.

#### 2.11 Le prompt (`UWidgetInteraction`)
Dans la boucle sur `TextesInteractions` :
- **Wipe** (preuve essuyable visée) : mauvais outil ou mains vides alors qu'un outil est requis → `FText::FormatNamed(TexteOutilRequis, "Outils", DecrireOutilsRequis(...))` = « Il faut : Éponge ou Serpillière » ; outil compatible en main → « E : Nettoyer (Éponge) » (`FText::Format("{0} ({1})")`) ; mains nues acceptées → « E : Nettoyer » comme avant. La barre de progression reste visible dans les trois cas.
- **Ramasser** (outil visé) : ceinture pleine → `Inventaire->TexteCeinturePleine` (même texte que le message : une seule source) ; sinon « F : Ramasser (Éponge) ».
- Abonnement à `OnInventaireChange` : changer d'outil en visant une tache met la ligne à jour sans bouger la souris.
- La nouvelle entrée `Ramasser` du constructeur **n'arrive pas** dans `WBP_Interaction` : sa table a été modifiée dans le Blueprint (D019), donc le Blueprint garde **toute** sa table ([valeur surchargée](editeur-contenu.md#notion-valeur-surchargee)). `editeur-contenu` l'ajoute à la main (fiche, étape F).

#### 2.12 Commandes console (hors Shipping)
Dans `InventaireComponent.cpp`, sur le modèle de T003/T005 ([commande console](#notion-commande-console), [namespace anonyme](#notion-namespace-anonyme) ; noms vérifiés uniques dans `Source/`) :
- `Nettoyeur.Inventaire` → `UInventaireComponent::LoguerEtat()` : `Inventaire : 2/4 emplacement(s) | En main = [1] BP_Outil_Eponge | Poids = 2.30 kg (reference 5.00 kg) | Vitesse = 517.2 cm/s (base 600.0, reduction 13.8 %)`, puis une ligne par case avec nom, poids et `Souillure=0.50` / `non`.
- `Nettoyeur.TestDonnerOutil <chemin du BP>` : transforme le chemin du Blueprint en chemin de sa **classe générée** (`.../BP_Outil_Eponge.BP_Outil_Eponge_C`), `LoadClass<AOutil>` ([notion](#notion-classe-blueprint-c)), `SpawnActor` 1 m devant les yeux ([SpawnActor](#notion-spawnactor-differe)), puis `Ramasser` (qui peut refuser : l'outil reste alors au sol).

<a id="notion-entrees-cpp"></a>
> **Notion nouvelle — Lier des entrées en C++ (`SetupPlayerInputComponent`, `UEnhancedInputComponent::BindAction`, `ETriggerEvent`, charge utile, `FInputActionValue`)**
> Quand un `PlayerController` prend le contrôle d'un pawn, le moteur crée son composant d'entrée et appelle `SetupPlayerInputComponent(PlayerInputComponent)` : c'est l'équivalent C++ des nœuds rouges *EnhancedInputAction IA_X* du graphe. Avec Enhanced Input (réglé dans `DefaultInput.ini`), ce composant est un `UEnhancedInputComponent` : on le `Cast` ([Cast](#notion-cast)) puis on écrit `Entrees->BindAction(IA, ETriggerEvent::Started, this, &AMaClasse::MaFonction);`. `ETriggerEvent` correspond aux broches du nœud ([sorties d'un nœud d'Input Action](editeur-contenu.md#notion-evenements-input)) : `Started` (une fois à l'appui), `Triggered` (à chaque image tant que c'est actif — bon pour un axe comme la molette), `Completed`… La fonction liée a la forme `void F()` ou `void F(const FInputActionValue& Valeur)` ; `Valeur.Get<float>()` lit la valeur d'un axe 1D (+1 / −1 pour la molette). **Charge utile** : `BindAction(IA, Started, this, &AMaClasse::Entree, Index)` passe en plus `Index` à `void Entree(int32 Index)` — une seule fonction pour quatre touches. L'Input Action elle-même est une `UPROPERTY(EditAnywhere) TObjectPtr<UInputAction>` remplie dans les Class Defaults du Blueprint. Les liaisons C++ et celles du graphe **coexistent** : une même action liée aux deux endroits se déclenche deux fois. (Ajoutée à `doc/notions.md`.)

<a id="notion-attacher-acteur"></a>
> **Notion nouvelle — Attacher un acteur (`AttachToComponent`, `FAttachmentTransformRules`, `DetachFromActor`, position relative, `SetActorHiddenInGame`, `SetActorEnableCollision`)**
> Attacher un acteur à un composant (ex. la caméra) le fait **suivre** ce composant : sa racine a alors une position **relative** au parent (`SetRelativeLocationAndRotation`, exprimée dans le repère du parent : X avant, Y droite, Z haut pour une caméra). Les règles disent quoi faire de la position au moment de l'attache : `SnapToTargetNotIncludingScale` = se coller sur le parent (position et rotation du parent, échelle gardée), `KeepWorldTransform` = rester où l'on est. `DetachFromActor(FDetachmentTransformRules::KeepWorldTransform)` défait l'attache sans faire bouger l'objet. Piège : un composant qui **simule la physique** n'obéit plus à son parent ; il faut `SetSimulatePhysics(false)` avant d'attacher. `SetActorHiddenInGame(true)` cache tous les composants de l'acteur en jeu, `SetActorEnableCollision(false)` coupe toutes ses collisions (traces comprises) ; les réglages de collision de chaque composant sont gardés et reviennent avec `SetActorEnableCollision(true)`. Équivalent Blueprint : nœuds *Attach Actor To Component*, *Detach From Actor*, *Set Actor Hidden In Game*, *Set Actor Enable Collision*. (Ajoutée à `doc/notions.md`.)

<a id="notion-character-movement"></a>
> **Notion nouvelle — Character Movement (`UCharacterMovementComponent`, `MaxWalkSpeed`)**
> Un `ACharacter` est déplacé par son composant **Character Movement** (créé par la classe `ACharacter`, visible dans le panneau Composants du Blueprint). Il porte les réglages de marche : `MaxWalkSpeed` est la vitesse maximale au sol, en cm/s (*Max Walk Speed* dans les Détails, catégorie *Character Movement: Walking*). On l'obtient en C++ par `Personnage->GetCharacterMovement()` et on peut changer `MaxWalkSpeed` en jeu : l'effet est immédiat. Équivalent Blueprint : *Get Character Movement* → *Set Max Walk Speed*. (Ajoutée à `doc/notions.md`.)

<a id="notion-timer"></a>
> **Notion nouvelle — Minuterie (`FTimerManager::SetTimer`, `FTimerHandle`, `ClearTimer`)**
> Pour faire quelque chose « dans 2,5 secondes » sans `Tick`, on le demande au **gestionnaire de minuteries** du monde : `GetWorld()->GetTimerManager().SetTimer(Poignee, this, &UMaClasse::MaFonction, 2.5f, false);`. `false` = une seule fois (`true` = répéter). La **poignée** (`FTimerHandle`, gardée en membre) désigne la minuterie : rappeler `SetTimer` avec la même poignée la **redémarre** au lieu d'en créer une seconde, et `ClearTimer(Poignee)` l'annule (à faire quand l'objet disparaît, ex. `NativeDestruct`). La fonction appelée n'a pas besoin d'être une `UFUNCTION`. Équivalent Blueprint : *Set Timer by Function Name* / *Set Timer by Event*, *Clear and Invalidate Timer by Handle*. (Ajoutée à `doc/notions.md`.)

<a id="notion-widget-cpp"></a>
> **Notion nouvelle — Construire des widgets en C++ (`WidgetTree->ConstructWidget`, slots, `FMargin`, `FSlateFontInfo`)**
> Le Concepteur d'un Widget Blueprint n'est qu'un arbre de widgets (`WidgetTree`). Le C++ peut y ajouter des éléments en jeu : `WidgetTree->ConstructWidget<UBorder>()` crée un *Border* comme si on le glissait depuis la Palette. On le range ensuite dans un panneau : `Boite->AddChildToHorizontalBox(Widget)` (ou `Overlay->AddChildToOverlay`, `Border->SetContent`) rend un **slot**, l'objet qui porte les réglages de *placement* dans le parent (marges `SetPadding(FMargin(...))`, alignements `HAlign_Center`, `VAlign_Top`…) — ce sont les réglages de la section *Slot* des Détails. `ClearChildren()` vide un panneau. La police d'un texte est une structure `FSlateFontInfo` : on la copie (`GetFont()`), on change `Size`, on la remet (`SetFont`). Ces types viennent des modules Slate / SlateCore, d'où leur ajout au `.Build.cs`. (Ajoutée à `doc/notions.md`.)

<a id="notion-createwidget-cpp"></a>
> **Notion nouvelle — Créer et afficher un widget en C++ (`CreateWidget`, `AddToViewport`, `RemoveFromParent`, `IsLocalController`, `NotifyControllerChanged`)**
> `CreateWidget<UMaClasse>(PlayerController, Classe)` = nœud *Create Widget* (avec *Owning Player*) ; la classe vient d'une propriété `TSubclassOf<UWidgetCeinture>` ([TSubclassOf](#notion-tsubclassof)) remplie avec le Widget Blueprint. `AddToViewport()` = *Add to Viewport* (c'est là que `NativeConstruct` s'exécute) ; `RemoveFromParent()` retire le widget de l'écran. Seul un contrôleur **local** a un écran (`IsLocalController()`). Le pawn ne sait pas toujours au `BeginPlay` s'il est déjà contrôlé : `NotifyControllerChanged()` est une fonction virtuelle d'`APawn` appelée **à chaque changement de contrôleur** (prise de contrôle, abandon) ; on y crée le widget si ce n'est pas déjà fait. (Ajoutée à `doc/notions.md`.)

<a id="notion-ftext-format"></a>
> **Notion nouvelle — `FText::Format`, `FText::FormatNamed`, `FNumberFormattingOptions`**
> Pour fabriquer un texte traduisible avec des valeurs : `FText::Format(LOCTEXT("Cle", "{0} ({1})"), TexteA, TexteB)` remplace `{0}`, `{1}` dans l'ordre ; `FText::FormatNamed(Format, TEXT("Outils"), Liste)` remplace `{Outils}` par son nom — plus lisible dans un texte réglable par le développeur (« Il faut : {Outils} »). `FText::AsNumber(2.3f, &Options)` écrit un nombre **selon la langue** (« 2,3 » en français) ; `FNumberFormattingOptions` fixe le nombre de décimales (`MinimumFractionalDigits` / `MaximumFractionalDigits`). Équivalent Blueprint : nœud *Format Text*. (Ajoutée à `doc/notions.md`.)

<a id="notion-classe-blueprint-c"></a>
> **Notion nouvelle — Classe générée d'un Blueprint (`_C`) et `LoadClass`**
> Un fichier Blueprint (`BP_Outil_Eponge`) contient l'asset `UBlueprint` (le graphe, pour l'éditeur) **et** la classe qu'il produit, nommée avec le suffixe `_C` : `/Game/Nettoyeur/Outils/BP_Outil_Eponge.BP_Outil_Eponge_C`. C'est cette classe qu'on fait apparaître. `LoadClass<AOutil>(nullptr, Chemin, {}, LOAD_NoWarn)` la charge et rend `nullptr` si elle n'existe pas **ou** n'hérite pas d'`AOutil` (sécurité gratuite). Voir aussi [chemin d'un asset](#notion-loadobject). (Ajoutée à `doc/notions.md`.)

<a id="notion-chemins-include"></a>
> **Notion nouvelle — Chemins d'`#include` dans un sous-dossier du module**
> `#include "X.h"` cherche d'abord **à côté du fichier qui l'écrit**, puis dans les dossiers donnés au compilateur (`/I`). Pour le module `Nettoyeur`, UBT donne `Source/` (vérifié dans les fichiers `.rsp` d'`Intermediate`), **pas** `Source/Nettoyeur/`. Conséquences : un fichier à la racine du module écrit `"Evidence/EvidenceComponent.h"` (relatif à lui) ; un fichier de `Outils/` écrit `"InventaireComponent.h"` pour un voisin, mais `"Nettoyeur/Evidence/EvidenceComponent.h"` pour un autre dossier (trouvé via `Source/`). Écrire `"Evidence/..."` depuis `Outils/` ne compilerait pas. (Ajoutée à `doc/notions.md`.)

<a id="notion-dependance-liaison"></a>
> **Notion nouvelle — Dépendance de module : inclure ≠ lier**
> Utiliser un type d'un autre module demande deux choses : trouver son `.h` (chemins d'include) et, si l'on appelle une de ses fonctions compilées, **lier** sa bibliothèque (`.lib`). UBT ne lie **que** les modules listés dans *notre* `.Build.cs` (vérifié : `UnrealEditor-Nettoyeur.dll.rsp` ne contient ni Slate ni SlateCore, alors qu'UMG en dépend). Un en-tête peut donc se compiler puis échouer à l'édition de liens (erreur `LNK2019 unresolved external symbol`). Règle : tout module dont on utilise directement des types va dans `PublicDependencyModuleNames` (si nos `.h` publics l'exposent) ou `PrivateDependencyModuleNames` (seulement nos `.cpp`). Voir [Module et .Build.cs](#notion-modules-build-cs). (Ajoutée à `doc/notions.md`.)

### 3. Configuration
- `Source/Nettoyeur/Nettoyeur.Build.cs` : `PrivateDependencyModuleNames` `{ }` → `{ "Slate", "SlateCore" }` (le commentaire « Uncomment if you are using Slate UI » du modèle est retiré). Raison : `UWidgetCeinture` manipule `FSlateFontInfo`, `ETextJustify`, `EHorizontalAlignment`, `FSlateColor` (modules SlateCore / Slate) ; sans eux l'édition de liens peut échouer (notion ci-dessus). Privé : aucun `.h` du module n'expose ces types.
- Aucun `.ini` modifié. `DefaultInput.ini` contient déjà `DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent` (nécessaire au `Cast` de `SetupPlayerInputComponent`).

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi (éditeur ouvert, assets hors de mon périmètre). La procédure pas à pas pour `editeur-contenu` est dans la fiche `doc/taches/T006-outils-inventaire.md`, section « Procédure éditeur » (A : DA outils ; B : BP outils ; C : `DA_TypePreuve_OutilSouille` et compatibilités ; D : IA et `IMC_Default`, dont les touches AZERTY `&é"'` ; E : Class Defaults de `BP_FirstPersonCharacter` et **suppression du bloc molette** ; F : ligne Ramasser de `WBP_Interaction` ; G : `WBP_Ceinture` ; H : outils posés dans `Lvl_FirstPerson`).

### 5. Compilation et tests
- **Compilation : non faite** — l'éditeur est ouvert (Live Coding bloque Build.bat) et la tâche ajoute des classes, des `UPROPERTY` / `UFUNCTION`, une valeur d'enum et modifie `Build.cs` : il faut **fermer l'éditeur** et lancer Build.bat (`CLAUDE.md` §7). Relecture faite : chemins d'include (vérifiés dans les `.rsp`), signatures UE 5.7 vérifiées dans les en-têtes du moteur (`BindAction` avec charge utile, `LoadClass(FStringView)`, `NotifyControllerChanged`, `SetMassOverrideInKg`, `UTextBlock::GetFont`, `WidgetTree->ConstructWidget`, `FSlateFontInfo::Size` en `float`), `.generated.h` en dernier include de chaque `.h`, aucune surcharge de `UFUNCTION`.
- **Risques de compilation relevés** : (1) `BindAction(..., &APersonnageNettoyeur::EntreeEmplacement, Index)` — forme à charge utile, type `int32` déduit ; (2) `TArray<TObjectPtr<UToolDataAsset>>` avec une classe seulement annoncée dans `EvidenceTypeDataAsset.h` (inclus par plusieurs `.cpp`) ; (3) `Units = "kg"` (méta d'affichage, sans effet sur la compilation).
- **Tests : non faits** (code non compilé, assets à créer). Procédure Q1–Q12 avec valeurs attendues dans la fiche.

### 6. Git
- Aucun commit (consigne de l'orchestrateur : il compile puis commite). Message proposé : `T006: ajouter les outils, la ceinture et le nettoyage filtré par l'outil (code, avant compilation)`.

### 7. Résultat et points ouverts
- Code complet des points 1 à 11, **non compilé, non testé** au moment de l'écriture. *(Mise à jour orchestrateur : compilé `c1cb991`, Build.bat Succeeded 0/0 ; QA T006 dans `doc/agents/qa.md`.)*
- **Hors liste** : `InteractionTypes.h` (valeur `Ramasser`) et, pour `editeur-contenu`, `WBP_Interaction` (ligne Ramasser).
- **Propositions pour `decisions.md`** : (a) famille Sang pour `DA_TypePreuve_OutilSouille` ; (b) nuance à D020 — une preuve qui **est** un objet existant (outil souillé) s'ajoute comme composant à cet objet, pas par `CreerPreuve` ; factoriser l'étape 4b dans le registre à la prochaine tâche qui touche `EvidenceSubsystem` ; (c) entrées des nouvelles mécaniques liées en C++ dans `APersonnageNettoyeur` (le graphe garde les blocs existants).
- **À vérifier en jeu** : les touches du haut en AZERTY (`&é"'`) ; si Unreal reçoit autre chose, ajuster les mappings (fiche D.3).
- `MaxWalkSpeed` est maintenant écrit par la ceinture : une future mécanique de vitesse (accroupi, course) devra passer par une formule commune.
- L'outil tenu en main est un acteur normal : il peut traverser un mur proche de la caméra (pas de rendu « première personne » dédié) ; sans importance tant que la piste art n'a pas livré les bras.
- `Essuyer()` (mains nues) reste disponible en Blueprint ; seul `TenterNettoyage` applique la règle des outils.

---

## T005 — Types de preuve en données (code) — 2026-12-09

> **Mise à jour orchestrateur (2026-12-09)** : compilé par Build.bat éditeur fermé (Succeeded, 0 erreur / 0 avertissement, commit `1885270`) ; Data Assets créés par `editeur-contenu` (`4298d21`) ; validé QA (voir `doc/agents/qa.md`, « QA T005 »). Les mentions « non compilé / non testé » ci-dessous sont périmées.


**Objectif :** décrire chaque famille de preuve par un **Data Asset** réglé dans l'éditeur (nom, gravité, visibilité, classe à faire apparaître) au lieu de valeurs tapées acteur par acteur ; donner à chaque preuve les informations dont les tâches suivantes auront besoin (visibilité, origine crime/joueur, découverte, emplacement) ; offrir **une seule fonction** pour créer une preuve en jeu. Le score ne change pas.
**Étape du GDD :** §5.2 (état / apparence), §5.5 (visibilité), §5.6 (réactions en chaîne), §9.4 (traces du joueur) ; `doc/design/catalogue-preuves.md` §1 et §3.
**Branche :** `tache/T005-types-preuve`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Evidence/EvidenceTypeDataAsset.h` — **créé** — `UEvidenceTypeDataAsset` (enfant de `UPrimaryDataAsset`) : `Famille`, `NomAffiche`, `Description`, `GraviteParDefaut`, `Visibilite`, `ClasseAApparaitre`. Pas de `.cpp` : la classe ne contient que des données (UHT génère tout le code nécessaire).
- `Source/Nettoyeur/Evidence/EvidenceTypes.h` — **modifié** — deux enums nouveaux : `EEvidenceVisibilite` (Directe, UVSeulement, Invisible) et `EEvidenceEmplacement` (Scene, Contenant, Van, Enterree, HorsZone) ; commentaire de `EEvidenceType` mis à jour (le Data Asset existe maintenant).
- `Source/Nettoyeur/Evidence/EvidenceComponent.h` / `.cpp` — **modifiés** — champs `TypePreuve`, `bSurchargerGravite`, `Visibilite`, `bCreeParJoueur`, `bDecouverte`, `Emplacement` ; fonctions `DefinirTypePreuve`, `MarquerDecouverte`, `DefinirEmplacement` ; recopie du type au `BeginPlay` et dans l'éditeur (`PostEditChangeProperty`) ; petite fonction privée `GetRegistre()` qui remplace trois copies du même code.
- `Source/Nettoyeur/Evidence/EvidenceSubsystem.h` / `.cpp` — **modifiés** — `CreerPreuve`, trois requêtes (`GetPreuvesDecouvertes`, `GetPreuvesCreeesParJoueur`, `GetPreuvesParEmplacement`), événement `OnPreuveDecouverte`, `LoguerListeComplete`, ligne de debug enrichie, 4 commandes console (`Nettoyeur.ListePreuves`, `Nettoyeur.TestCreerPreuve`, `Nettoyeur.TestDecouvrir`, `Nettoyeur.TestEmplacement`) ; la lecture d'un nom d'enum de `Nettoyeur.TestEtat` devient une fonction réutilisable (`LireValeurEnum`), même comportement.
- **Non modifiés :** `PreuveNettoyable.*` (le type par défaut se règle dans `BP_PreuveNettoyable`, pas en C++ : fiche point 5), `WidgetInteraction.*` (le prompt n'affiche aucun nom de preuve), `ComposantNettoyage.*`, `InteractionComponent.*`, `Nettoyeur.Build.cs` (tout est dans `Core`, `CoreUObject`, `Engine`), aucun `.uasset`.
- Docs : cette entrée, `doc/notions.md` (8 notions), `doc/taches/T005-types-preuve.md` (statut, procédure éditeur, procédure de test).

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
DA_TypePreuve_Sang (UEvidenceTypeDataAsset)      ← réglé une fois dans l'éditeur
   Famille=Sang, Nom="Tache de sang", Gravite=2, Visibilite=Directe, Classe=BP_TacheSang
        ▲ TypePreuve (référence)
UEvidenceComponent (sur chaque acteur preuve)
   BeginPlay : AppliquerTypePreuve()  → Type, NomAffiche, Gravite (sauf surcharge), Visibilite
               puis EnregistrerPreuve → score calculé avec la gravité du DA
   + bCreeParJoueur, bDecouverte, Emplacement   (données pour T007…T015)

UEvidenceSubsystem::CreerPreuve(Type, Transform, Support, bCreeParJoueur)
   SpawnActorDeferred(Type->ClasseAApparaitre) → composant réglé → FinishSpawning → (attache)
```
Le score lui-même (`RecalculerScore`, `GetContributionScore`, `GetContributionMaximale`) **n'a pas changé d'une ligne** : il lit toujours `Gravite`, `Intensite` et `Etat`. Le Data Asset ne fait que **remplir** `Gravite` avant l'enregistrement.

#### 2.2 Le Data Asset `UEvidenceTypeDataAsset`
```cpp
UCLASS(BlueprintType)
class NETTOYEUR_API UEvidenceTypeDataAsset : public UPrimaryDataAsset
{
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Type de preuve") EEvidenceType Famille;
    ... FText NomAffiche; FText Description (MultiLine); float GraviteParDefaut (ClampMin 0);
    ... EEvidenceVisibilite Visibilite; TSubclassOf<AActor> ClasseAApparaitre;
};
```
- **Pourquoi un Data Asset** : la gravité « sang = 2 » était recopiée dans le C++ d'`APreuveNettoyable`, dans `BP_TacheSang`, et à la main sur chaque instance. Avec un DA, la règle est écrite **une fois** : changer `GraviteParDefaut` dans `DA_TypePreuve_Sang` change toutes les taches au lancement suivant ([source unique de vérité](#notion-source-unique-evenement)).
- **Pourquoi `UPrimaryDataAsset` plutôt que `UDataAsset`** : c'est la classe recommandée par Epic pour un DA de gameplay ; elle sait donner un identifiant à l'*Asset Manager* (chargement à la demande, listes de tous les types) si on en a besoin plus tard (tableau du van). Elle ne coûte rien si on ne s'en sert pas.
- `EEvidenceType` est **gardé** comme `Famille` : les règles de code (« un outil nettoie le Sang ») testeront la famille, plusieurs DA peuvent la partager (empreinte digitale et trace de pas sont deux types de la famille Empreinte, catalogue §3).
- **Outils compatibles** : pas de champ vide en attendant T006 (consigne de la fiche).
- `class AActor;` suffit dans le `.h` : `TSubclassOf<AActor>` n'a besoin que du nom de la classe pour être déclaré ([déclaration anticipée](#notion-declaration-anticipee)).

<a id="notion-data-asset"></a>
> **Notion nouvelle — Data Asset (`UDataAsset`, `UPrimaryDataAsset`)**
> Un Data Asset est un **fichier de données** dans le Content Browser (comme un matériau ou un mesh), dont les champs sont définis par une classe C++. On crée la classe une fois (`UEvidenceTypeDataAsset`), puis autant d'assets qu'on veut (`DA_TypePreuve_Sang`, `DA_TypePreuve_Empreinte`…), chacun avec ses valeurs. Création dans l'éditeur : clic droit dans le Content Browser → **Divers (Miscellaneous)** → **Data Asset** → choisir la classe. Les acteurs gardent seulement une **référence** vers l'asset : dix taches de sang partagent les mêmes réglages. Différence avec un Blueprint : un Data Asset n'a ni graphe, ni position, ni BeginPlay ; ce n'est **que** de la donnée. `UPrimaryDataAsset` est la version « repérable par l'Asset Manager » (identifiant de type + nom) ; on l'utilise par défaut pour les données de gameplay. (Ajoutée à `doc/notions.md`.)

<a id="notion-tsubclassof"></a>
> **Notion nouvelle — `TSubclassOf<T>`**
> Une variable qui contient une **classe** (pas un objet) : `TSubclassOf<AActor> ClasseAApparaitre` peut valoir `BP_PreuveNettoyable` ou `BP_TacheSang`, mais pas un mesh ou un widget. Dans les Détails, c'est une liste déroulante qui ne propose que les classes enfants de `T`. On s'en sert pour dire « quoi faire apparaître » : `SpawnActor` attend une classe. `.Get()` rend le `UClass*` (ou `nullptr` si le champ est vide). Équivalent Blueprint : une variable de type *Class Reference* (violette). (Ajoutée à `doc/notions.md`.)

#### 2.3 `UEvidenceComponent` : la référence au type et la recopie
Champs nouveaux (tous `EditAnywhere, BlueprintReadOnly`) :

| Champ | Rôle | Utilisé en |
|---|---|---|
| `TypePreuve` | référence vers le DA ; vide = valeurs propres (T003/T004) | T005 |
| `bSurchargerGravite` | avec un type : garder la `Gravite` de cet acteur | T005 |
| `Visibilite` | Directe / UV seulement / Invisible | T013, T014 |
| `bCreeParJoueur` | origine : trace du joueur (vrai) ou du crime | T007, T011 |
| `bDecouverte` | repérée par le joueur | T008 |
| `Emplacement` | Scène / Contenant / Van / Enterrée / Hors zone | T009, T015 |

**La recopie** est faite par une seule fonction privée :
```cpp
void UEvidenceComponent::AppliquerTypePreuve()
{
    if (!TypePreuve) return;                       // sans type : rien ne change (compatibilité)
    Type = TypePreuve->Famille;
    Visibilite = TypePreuve->Visibilite;
    if (!TypePreuve->NomAffiche.IsEmpty()) NomAffiche = TypePreuve->NomAffiche;
    if (!bSurchargerGravite) Gravite = FMath::Max(TypePreuve->GraviteParDefaut, 0.0f);
}
```
- On **recopie** dans les champs existants au lieu de faire lire le DA par le score : `Gravite` reste la seule valeur lue par le score, le calcul T003/T004 est intact, et une preuve sans type marche exactement comme avant.
- **Surcharge** : j'ai réutilisé le champ `Gravite` existant plutôt que d'ajouter une deuxième valeur (`GraviteSurchargee`). Avec `bSurchargerGravite` coché, la recopie ne touche pas `Gravite` : la valeur réglée sur l'acteur est gardée. Un champ de moins, et `Gravite` est toujours « la gravité effective ».
- **Nom vide dans le DA** : on garde le nom du composant (oubli de réglage, pas une intention).

**Quand la recopie a lieu — et pourquoi :**
1. **`BeginPlay`, avant l'enregistrement** (fait foi). Le DA est relu à chaque partie : changer `GraviteParDefaut` change le score au lancement suivant **sans toucher aux acteurs** (critère de la fiche). Comme la recopie précède `EnregistrerPreuve`, le tout premier score utilise déjà la bonne gravité (pas de recalcul en deux temps).
2. **`DefinirTypePreuve(NouveauType)`** (en jeu, et dans `CreerPreuve`) : change la référence, recopie, puis `NotifierChangement()`. Avant le `BeginPlay`, personne n'écoute encore et le registre ignore une preuve non enregistrée : la diffusion est sans effet ; après, le score est recalculé.
3. **`PostEditChangeProperty`** (éditeur seulement, `#if WITH_EDITOR`) quand on change `TypePreuve` ou `bSurchargerGravite` dans les Détails : simple confort, les champs grisés montrent tout de suite les valeurs du type. Ce n'est **pas** cette recopie qui compte en jeu (si on modifie le DA ensuite, les valeurs affichées sur l'acteur deviennent périmées, mais le `BeginPlay` les remplace).

**Pourquoi pas `OnRegister`** (appelé aussi dans l'éditeur, à chaque chargement du niveau et à chaque modification) : il réécrirait silencieusement les valeurs de tous les acteurs du niveau à chaque ouverture, et ne s'exécute pas sur les valeurs par défaut d'un Blueprint (Class Defaults). Le `BeginPlay` suffit pour le jeu, `PostEditChangeProperty` pour l'affichage.

<a id="notion-posteditchangeproperty"></a>
> **Notion nouvelle — `PostEditChangeProperty`, `WITH_EDITOR`, `GET_MEMBER_NAME_CHECKED`**
> `PostEditChangeProperty(FPropertyChangedEvent& Event)` est appelée **dans l'éditeur** juste après qu'on a modifié une propriété dans le panneau Détails. `Event.GetPropertyName()` dit laquelle. On l'entoure de `#if WITH_EDITOR … #endif` (déclaration **et** définition) : ce code n'existe pas dans le jeu final, qui n'a pas d'éditeur. `GET_MEMBER_NAME_CHECKED(UEvidenceComponent, TypePreuve)` rend le nom `"TypePreuve"` sous forme de `FName` **et vérifie à la compilation** que ce membre existe : si on renomme la variable, la compilation échoue au lieu de laisser un test qui ne marche plus. Toujours appeler `Super::PostEditChangeProperty` (le parent s'en sert, par exemple pour réenregistrer le composant). (Ajoutée à `doc/notions.md`.)

<a id="notion-editcondition"></a>
> **Notion nouvelle — `meta = (EditCondition = "...")`**
> Grise une propriété dans les Détails tant qu'une condition est fausse. Exemples de T005 : `Type`, `NomAffiche`, `Visibilite` ont `EditCondition = "TypePreuve == nullptr"` (modifiables seulement sans Data Asset) ; `Gravite` a `"TypePreuve == nullptr || bSurchargerGravite"` ; `bSurchargerGravite` a `"TypePreuve != nullptr"`. La condition peut tester un booléen, comparer un pointeur à `nullptr`, combiner avec `||` / `&&`. Ce n'est qu'une aide d'affichage : le C++ et les Blueprints peuvent toujours écrire la valeur. (Variante `EditConditionHides` : cacher au lieu de griser.) (Ajoutée à `doc/notions.md`.)

#### 2.4 Découverte et emplacement : quel événement ?
```cpp
void UEvidenceComponent::MarquerDecouverte()
{
    if (bDecouverte) return;            // une seule annonce par preuve
    bDecouverte = true;
    NotifierChangement();               // OnEvidenceChanged + registre (affichage de debug)
    if (UEvidenceSubsystem* Registre = GetRegistre()) Registre->NotifierPreuveDecouverte(this);
}
```
`DefinirEmplacement` est construite pareil (sans effet si l'emplacement ne change pas), sans l'annonce globale.

- **On réutilise `OnEvidenceChanged`** pour la découverte et l'emplacement : ses abonnés actuels (apparence d'`APreuveNettoyable`, prompt de `UWidgetInteraction`) **relisent** l'état de la preuve à chaque appel ; une découverte ne change ni l'intensité ni l'état, donc ils recalculent la même chose, sans effet visible (vérifié dans le code : `SuivreProgression` prend le chemin immédiat quand la progression n'a pas changé ; `RafraichirPrompt` refait le même calcul). Un nouveau delegate par preuve n'apporterait rien.
- **On ajoute `OnPreuveDecouverte` sur le registre** (`UEvidenceSubsystem`) : le tableau du van (T008) doit savoir quand **n'importe quelle** preuve est découverte. S'abonner à chaque preuve une par une (et à celles qui apparaissent en cours de partie) serait fragile ; le registre les connaît déjà toutes, il diffuse une fois par découverte. Même modèle que `OnScoreChanged`.
- La diffusion de `OnPreuveDecouverte` n'a lieu que pour une preuve **enregistrée** (même règle que `NotifierChangementPreuve`). Une preuve réglée « découverte » dans l'éditeur commence découverte sans annonce : c'est un état de départ, pas un événement.
- Le passage par `NotifierChangement` recalcule le score (inchangé, donc pas de diffusion de `OnScoreChanged`) et **rafraîchit l'affichage de debug** : la colonne `Decouverte` change à l'écran sans code de plus.

#### 2.5 Les requêtes du registre
```cpp
TArray<UEvidenceComponent*> UEvidenceSubsystem::GetPreuvesParEmplacement(EEvidenceEmplacement EmplacementCherche) const
{
    return GetPreuves().FilterByPredicate([EmplacementCherche](const UEvidenceComponent* Preuve)
    {
        return Preuve->Emplacement == EmplacementCherche;
    });
}
```
Les trois requêtes partent de `GetPreuves()` (qui écarte déjà les composants détruits) et gardent l'ordre d'enregistrement. Elles sont `BlueprintCallable` et `const`, donc des nœuds **purs** en Blueprint, comme `GetPreuves`. Pas de liste séparée à tenir à jour : on filtre au moment de la demande (quelques dizaines de preuves au plus, et ces requêtes ne sont pas appelées à chaque image).

<a id="notion-filterbypredicate"></a>
> **Notion nouvelle — `TArray::FilterByPredicate` et capture d'une lambda (`[Variable]`)**
> `Tableau.FilterByPredicate(Lambda)` rend un **nouveau** tableau qui ne contient que les éléments pour lesquels la [lambda](#notion-lambda) rend `true` ; le tableau d'origine n'est pas modifié. Les crochets de la lambda disent quelles variables extérieures elle peut utiliser : `[]` aucune, `[EmplacementCherche]` une **copie** de ce paramètre (pour le comparer à chaque élément). Équivalent Blueprint : une boucle *For Each* avec un *Branch* et un *Add* dans un tableau local. (Ajoutée à `doc/notions.md`.)

#### 2.6 `CreerPreuve` : faire apparaître une preuve
Signature : `UEvidenceComponent* CreerPreuve(UEvidenceTypeDataAsset* Type, const FTransform& Transform, AActor* Support = nullptr, bool bCreeParJoueur = true)` ([paramètres par défaut](#notion-parametre-defaut)). Étapes :
1. **Vérifications** — type absent, type sans `ClasseAApparaitre`, classe abstraite, pas de monde : un `Warning` clair dans `LogPreuves` et `nullptr`, sans rien créer (critère « log clair, sans crash »). La classe abstraite est testée avant, sinon c'est `SpawnActor` qui écrirait une **erreur** du moteur.
2. **Apparition différée** : `Monde->SpawnActorDeferred<AActor>(Classe, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn)`. L'acteur et ses composants créés en C++ existent, mais son `BeginPlay` n'a pas encore eu lieu. `AlwaysSpawn` : une trace au sol doit apparaître même si elle touche un meuble (sinon l'apparition peut être refusée).
3. **Composant C++ trouvé** (cas d'`APreuveNettoyable` et de ses Blueprints) : on règle `bCreeParJoueur` et `DefinirTypePreuve(Type)` **avant** `FinishSpawning`. Son `BeginPlay` recopie le type puis enregistre la preuve **une seule fois, déjà avec les bonnes valeurs** (un seul calcul de score, pas de valeur intermédiaire avec le type par défaut du Blueprint).
4. `Acteur->FinishSpawning(Transform, false, nullptr, ESpawnActorScaleMethod::MultiplyWithRoot)` : construction Blueprint puis `BeginPlay`. `MultiplyWithRoot` est le même mode que celui de `SpawnActorDeferred` ; sans lui, la valeur par défaut de `FinishSpawning` (`OverrideRootScale`) remplacerait l'échelle du composant racine réglée dans le Blueprint par celle du `Transform` (1).
5. **Sinon** : (a) composant **ajouté dans le Blueprint** (il n'existe qu'après `FinishSpawning` et s'est enregistré avec ses propres valeurs) → on le règle après coup, `DefinirTypePreuve` prévient le registre, et un `NotifierChangementPreuve` de plus couvre le cas « même type » (où `DefinirTypePreuve` ne fait rien) ; (b) **aucun composant** → on en ajoute un à l'exécution (notion ci-dessous).
6. **Support** : `AttachToActor(Support, FAttachmentTransformRules::KeepWorldTransform)` ; la preuve suit le support s'il bouge (une trace sur un meuble déplacé). `KeepWorldTransform` : elle ne saute pas au moment de l'attache.
7. Log `Display` « Preuve creee : … », renvoi du composant.

<a id="notion-spawnactor-differe"></a>
> **Notion nouvelle — `SpawnActor` et apparition différée (`SpawnActorDeferred` + `FinishSpawning`)**
> `GetWorld()->SpawnActor<T>(Classe, Transform)` fait apparaître un acteur **en une fois** : constructeur, construction Blueprint, puis `BeginPlay` (de l'acteur et de ses composants), avant même que la fonction ne rende la main. Impossible donc de régler une valeur **avant** le `BeginPlay`. `SpawnActorDeferred<T>(...)` s'arrête après le constructeur : on règle ce qu'on veut, puis `Acteur->FinishSpawning(Transform)` termine (construction Blueprint + `BeginPlay`). Attention : les composants ajoutés dans le **Blueprint** (panneau Composants, bouton *Ajouter*) ne sont créés que pendant `FinishSpawning` ; seuls ceux du constructeur C++ existent avant. Équivalent Blueprint : le nœud *Spawn Actor from Class* avec des broches *Expose on Spawn*. (Ajoutée à `doc/notions.md`.)

<a id="notion-composant-execution"></a>
> **Notion nouvelle — Ajouter un composant à l'exécution (`NewObject`, `AddInstanceComponent`, `RegisterComponent`)**
> Dans un constructeur on utilise [`CreateDefaultSubobject`](#notion-createdefaultsubobject) ; **en jeu**, on crée un composant avec `NewObject<UEvidenceComponent>(Acteur)` (l'acteur en est le propriétaire). Il n'existe alors qu'en mémoire : `Acteur->AddInstanceComponent(C)` le déclare comme composant de cette instance (il apparaît dans les Détails de l'acteur pendant le PIE), et `C->RegisterComponent()` le met en service dans le monde. Si l'acteur a déjà commencé à jouer, `RegisterComponent` appelle aussi le `BeginPlay` du composant : ici, c'est ce qui recopie le type et enregistre la preuve. Équivalent Blueprint : le nœud *Add Component by Class*. (Ajoutée à `doc/notions.md`.)

> Notion utilisée, déjà proche : `AttachToActor` et `FAttachmentTransformRules` (*KeepWorldTransform* garde la position actuelle, *SnapToTarget* colle au parent). C'est l'équivalent C++ du nœud Blueprint *Attach Actor To Actor* et de ses règles *Keep World / Snap to Target*. Expliqué ici sur place, sans entrée séparée.

#### 2.7 Affichage de debug et commandes console
- **Ligne de debug** (`Nettoyeur.Score` et `Nettoyeur.AfficherScore 1`) : le **début est identique** à T003/T004, on ajoute à la fin `Visibilite=… Origine=Crime|Joueur Decouverte=oui|non` (fiche : « montre en plus l'origine, la découverte et la visibilité »).
- `DecrirePreuveComplete` (nouvelle, pour `Nettoyeur.ListePreuves`) : tous les champs, y compris le nom du DA (`TypePreuve=DA_TypePreuve_Sang` ou `aucun`), `(surchargee)` après la gravité si la surcharge est active, et l'emplacement. Le numéro affiché est **celui du registre** même dans une liste filtrée, pour pouvoir le réutiliser tel quel dans `TestDecouvrir`, `TestEtat`…
- Commandes (toutes dans `#if !UE_BUILD_SHIPPING`, comme celles de T003 ; voir [commande console](#notion-commande-console)) :

| Commande | Effet |
|---|---|
| `Nettoyeur.ListePreuves` | toutes les preuves, tous les champs |
| `Nettoyeur.ListePreuves decouvertes` / `joueur` / `Scene` / `Contenant` / `Van` / `Enterree` / `HorsZone` | liste filtrée par la requête correspondante du registre (c'est le test des requêtes) |
| `Nettoyeur.TestCreerPreuve <chemin du DA>` | fait apparaître la preuve devant le joueur (150 cm, posée au sol), `bCreeParJoueur` = vrai |
| `Nettoyeur.TestDecouvrir <numero|nom|all>` | `MarquerDecouverte` sur une preuve ou toutes ; écrit combien sont **nouvelles** |
| `Nettoyeur.TestEmplacement <numero|nom> <Emplacement>` | `DefinirEmplacement` (ajoutée pour pouvoir tester la requête « par emplacement », qui sinon renverrait toujours tout en `Scene`) |

- **Chemin du DA** : `TestCreerPreuve` accepte `/Game/Nettoyeur/Preuves/Types/DA_TypePreuve_TracePas` (le `.DA_TypePreuve_TracePas` final est ajouté s'il manque) ou le texte complet de **Copier la référence** du Content Browser (`FPackageName::ExportTextPathToObjectPath` en retire le préfixe de classe et les apostrophes). `LoadObject<UEvidenceTypeDataAsset>(nullptr, Chemin, {}, LOAD_NoWarn)` charge l'asset ; `LOAD_NoWarn` évite l'avertissement du moteur en cas de faute de frappe, remplacé par notre message.
- **Position devant le joueur** (`CalculerTransformDevantJoueur`) : [point de vue du joueur](#notion-player-view-point), point à 150 cm dans la direction du regard **à l'horizontale** (seul le Yaw compte, pour que la preuve reste à plat), puis [Line Trace](#notion-line-trace-sweep) vers le bas sur 5 m en ignorant le personnage ; la preuve est posée 1 cm au-dessus du point touché ([Z-fighting](#notion-z-fighting)). Pas de sol : elle reste à hauteur des yeux.
- `LireValeurEnum<TEnum>(Texte, OutValeur)` ([template, réflexion des enums](#notion-uenum-reflexion)) : la boucle de `Nettoyeur.TestEtat` sortie dans une fonction, réutilisée pour l'emplacement. `Nettoyeur.TestEtat` garde exactement ses messages et son comportement.

<a id="notion-loadobject"></a>
> **Notion nouvelle — Chemin d'un asset et `LoadObject<T>`**
> Chaque asset a un chemin d'objet de la forme `/Game/Dossier/NomAsset.NomAsset` : `/Game/` = le dossier `Content/` du projet, puis le **paquet** (le fichier `.uasset`, sans extension), un point, puis le **nom de l'objet** dans ce paquet (le même, pour un asset normal). **Copier la référence** (clic droit sur l'asset → *Copier la référence*, *Copy Reference*) donne la forme longue `/Script/Nettoyeur.EvidenceTypeDataAsset'/Game/…/DA_X.DA_X'` (classe + chemin entre apostrophes). `LoadObject<T>(nullptr, Chemin)` charge l'asset s'il ne l'est pas déjà et le rend, ou `nullptr` s'il n'existe pas ou n'est pas du type `T`. Pratique pour un outil de test ; pour le jeu lui-même, on préfère une référence réglée dans les Détails (le moteur charge alors l'asset tout seul et le renommage suit). (Ajoutée à `doc/notions.md`.)

### 3. Configuration
Aucune. `Nettoyeur.Build.cs` inchangé : `UPrimaryDataAsset` (`Engine`), `FPackageName` et `LoadObject` (`CoreUObject`) étaient déjà en dépendance. Fichiers en UTF-8 sans BOM, fins de ligne LF conservées (tous les fichiers de `Evidence/` sont en LF sur le disque).

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi (aucun asset modifié). La procédure pas à pas pour `editeur-contenu` (création des 3 Data Assets, réglage de `BP_PreuveNettoyable`, du cube « Empreinte (test) », vérification de `BP_TacheSang`) est dans la fiche `doc/taches/T005-types-preuve.md`, section « Procédure éditeur pour editeur-contenu ».

Nouveaux nœuds Blueprint disponibles après compilation : sur une preuve (*Evidence Component*) — *Definir Type Preuve*, *Marquer Decouverte*, *Definir Emplacement* ; sur *Get EvidenceSubsystem* — *Creer Preuve*, *Get Preuves Decouvertes*, *Get Preuves Creees Par Joueur*, *Get Preuves Par Emplacement*, et l'événement *On Preuve Decouverte* (avec *Bind Event to*, voir [Bind Event](#notion-bind-event)).

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
- **Compilation : non lancée** — l'éditeur est ouvert et la tâche ajoute une classe, des `UPROPERTY`, des `UFUNCTION` et deux `UENUM` : il faut **fermer l'éditeur** puis lancer `Build.bat` (commande de `CLAUDE.md` §7). Live Coding ne suffit pas.
- Vérifié sans compiler, dans les en-têtes de UE 5.7 installé : `UWorld::SpawnActorDeferred` (paramètres `Owner`, `Instigator`, `CollisionHandlingOverride`, `TransformScaleMethod` = `MultiplyWithRoot`), `AActor::FinishSpawning(Transform, bIsDefaultTransform, InstanceDataCache, TransformScaleMethod)` (défaut `OverrideRootScale`, d'où le paramètre explicite), `AActor::AttachToActor` (rend `bool`), `AActor::AddInstanceComponent`, `UWorld::GetSubsystem<T>() const`, `UWorld::GetFirstPlayerController() const`, `LoadObject<T>(UObject*, FStringView, FStringView = {}, uint32 LoadFlags, …)` (d'où `{}` et non `nullptr` pour le nom de fichier), `FPackageName::ExportTextPathToObjectPath(const FString&)` et `GetShortName(const TCHAR*)` (appel avec `*Chemin` pour éviter une ambiguïté entre surcharges), `TArray::FilterByPredicate`, `UPrimaryDataAsset` (`UCLASS(abstract, …)` : notre classe enfant n'est pas abstraite, elle apparaît dans la liste des Data Assets). Les `EditCondition` avec `== nullptr`, `!= nullptr` et `||` existent dans les en-têtes du moteur (ex. `SoundSubmix.h`, `BoundsCopyComponent.h`).
- Noms des fonctions ajoutées dans le `namespace` anonyme vérifiés uniques dans `Source/` (le *unity build* peut regrouper plusieurs `.cpp`, voir [namespace anonyme](#notion-namespace-anonyme)).
- **Tests en jeu : non faits** (pas de compilation possible). Procédure et valeurs attendues : fiche T005, « Procédure de test pour qa ».

### 6. Git
- Branche `tache/T005-types-preuve`. **Aucun commit** de ma part (consigne de l'orchestrateur). Message proposé : `T005: decrire les types de preuve par Data Asset, ajouter visibilite, origine, decouverte, emplacement et CreerPreuve`.

### 7. Résultat et points ouverts
- Code écrit, **non compilé**, **non testé**.
- **Comportement préservé** : sans `TypePreuve`, rien ne change (recopie sautée) ; le calcul du score n'a pas été modifié ; avec `DA_TypePreuve_Sang` (2) et `DA_TypePreuve_Empreinte` (7), les scores T004 doivent être identiques (100 → 94,4 → 88,9 → 83,3 → 77,8 → 58,3 → 38,9 → 19,4 → 0 %).
- **Changement visible voulu** : une preuve avec un type prend le **nom** du DA. Le cube du niveau ne s'appellera donc plus « Empreinte (test) » mais du nom réglé dans `DA_TypePreuve_Empreinte` (sauf s'il reste sans type). Les commandes qui désignent une preuve par son nom affiché suivent ce nouveau nom ; le numéro reste le plus sûr.
- **Pour `editeur-contenu`** : procédure dans la fiche. Je propose `ClasseAApparaitre` = `BP_TacheSang` pour le sang, **vide** pour l'empreinte (aucun acteur « empreinte » n'existe encore, et cela fournit le cas de test « type sans classe »), `BP_PreuveNettoyable` pour la trace de pas (fiche).
- **Limite connue** : dans le cas rare d'un composant de preuve ajouté **dans un Blueprint** (et non en C++), `CreerPreuve` le règle après son `BeginPlay` : la preuve est d'abord enregistrée avec ses valeurs propres, puis corrigée (deux recalculs du score, même résultat final). Aucun asset actuel n'est dans ce cas.
- **Proposition pour `decisions.md`** : « Le type d'une preuve (Data Asset) est recopié dans le composant au `BeginPlay`, avant l'enregistrement ; le score continue de lire `Gravite`. La surcharge réutilise `Gravite` (`bSurchargerGravite`). La découverte et l'emplacement réutilisent `OnEvidenceChanged` ; le registre ajoute `OnPreuveDecouverte` (une diffusion par preuve). »
- **Proposition pour `00_etat-projet.md`** : la note du catalogue §4 qui place `UEvidenceTypeDataAsset` en T010 est dépassée (fait en T005).

---

## T002b — Lancer visé : trajectoire transparente et puissance à la molette (code) — 2026-12-08

> **Mise à jour orchestrateur (2026-12-08)** : compilé par l'orchestrateur (`aeff390`, Build.bat Succeeded, 0 erreur / 0 avertissement). Testé par `qa` par MCP : validé QA avec réserves R1 (arc masqué par l'objet tenu), R2 (`stat unit` à relever), R3 (nœud Launch orphelin) — voir `doc/agents/qa.md`. Les mentions « non compilé / non testé » ci-dessous datent de l'écriture du code.


**Objectif :** pendant qu'il porte un objet (clic gauche maintenu), le joueur peut passer en **mode lancer** (clic droit) : un arc de petites sphères et un marqueur d'impact montrent où l'objet va retomber, la molette règle la puissance, et relâcher le clic gauche lance l'objet exactement sur cet arc. Hors mode lancer, relâcher le clic gauche lâche simplement l'objet (inchangé).
**Étape du GDD :** §6.2 (« Lancer : impulsion limitée et prévisible »), §11 étape 3.
**Branche :** `tache/T002b-lancer-vise` (créée depuis `tache/T004-nettoyage-preuves`, D016).

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Carry/TrajectoireLancerComponent.h` / `.cpp` — **créés** — `UTrajectoireLancerComponent`, enfant de `UInstancedStaticMeshComponent` : dessine l'arc (instances d'une petite sphère) et le marqueur d'impact (la même sphère aplatie). Ne calcule rien, affiche ce qu'on lui donne. Nouveau dossier `Carry/` (« porter ») prévu par le GDD pour ce qui concerne la tenue et le lancer.
- `Source/Nettoyeur/InteractionComponent.h` / `.cpp` — **modifiés** :
  - 5 réglages nouveaux, catégorie *Interaction | Lancer vise* : `PuissanceLancer` (0,6), `PuissanceMinimale` (0,2), `PasMolette` (0,1), `TempsMaxPrediction` (3 s), `RayonPredictionMax` (15 cm) ;
  - 2 delegates : `OnModeLancerChanged(bool bActif)`, `OnPuissanceLancerChanged(float Puissance)` ;
  - 3 fonctions Blueprint : `BasculerModeLancer()`, `AjusterPuissanceLancer(float ValeurMolette)`, `IsModeLancer()` ;
  - `ReleaseGrab()` lance l'objet si le mode lancer est actif ; son ancien corps devient la fonction privée `RelacherObjet()` ;
  - `Launch()` garde **exactement** son comportement T002 (lancer direct à pleine vitesse), réécrit avec deux fonctions partagées : `GetObjetLancable()` et `CalculerVitesseMaxLancer()` ;
  - `UpdateHold()` appelle la prédiction en mode lancer et coupe le mode si l'objet est perdu ;
  - `SetTrajectoireLancer()` + secours `FindComponentByClass` au `BeginPlay` (même schéma que le Physics Handle).
- `Source/Nettoyeur/PersonnageNettoyeur.h` / `.cpp` — **modifiés** — le constructeur crée le composant `TrajectoireLancer` et le donne à l'`InteractionComponent`.
- **Non modifiés :** `WidgetInteraction.*` (le prompt reste masqué pendant la tenue, §2.8), `Nettoyeur.Build.cs` (tout est dans le module `Engine`), aucun `.uasset`.
- Docs : cette entrée, `doc/notions.md` (6 notions), `doc/taches/T002b-lancer-vise.md` (statut, travail `editeur-contenu`, « À vérifier par qa »).

### 2. Implémentation du code

#### 2.1 Vue d'ensemble
```
Clic gauche maintenu (IA_Grab Started)      → Grab()                  (inchangé)
Clic droit (IA_Lancer Started)              → BasculerModeLancer()    entre / annule le mode
Molette (IA_PuissanceLancer Triggered)      → AjusterPuissanceLancer(±1)
Chaque image (TickComponent → UpdateHold)   → en mode lancer : MettreAJourTrajectoire()
                                                 ├─ PredictProjectilePath (vitesse = CalculerVitesseLancerVise)
                                                 └─ TrajectoireLancer->AfficherTrajectoire(points, impact)
Relâcher clic gauche (IA_Grab Completed)    → ReleaseGrab()
                                                 ├─ mode lancer + objet lançable : vitesse = CalculerVitesseLancerVise → lancé
                                                 └─ sinon : simple lâcher (RelacherObjet)
```
Répartition : **`UInteractionComponent` décide** (état du mode, vitesse, prédiction), **`UTrajectoireLancerComponent` dessine**. La vitesse n'est calculée qu'à un seul endroit (`CalculerVitesseLancerVise`), appelé par la prédiction **et** par le lancer : ils ne peuvent pas diverger (voir [Source unique de vérité](#notion-source-unique-evenement)).

#### 2.2 Le mode lancer : un booléen et une seule porte d'entrée/sortie
- `bModeLancer` est **privé** ; on le lit par `IsModeLancer()` et on ne le change **que** par `DefinirModeLancer(bool)`. Cette fonction ne fait rien si l'état ne change pas ; sinon elle range l'état, **efface l'arc** quand le mode se coupe, puis diffuse `OnModeLancerChanged`. Un seul endroit = pas d'arc oublié à l'écran, pas de diffusion en double.
- `BasculerModeLancer()` : si le mode est actif → il se coupe (2e clic droit = annuler). Sinon il ne s'active que si `GetObjetLancable()` rend un objet, c'est-à-dire **un objet tenu en Grab dont le profil autorise *Lancer*** (Pull ou objet sans *Lancer* : rien ne se passe, critère « un objet sans Launch n'entre pas en mode lancer »).
- Le mode se coupe tout seul :
  - **au lâcher et au lancer** : `RelacherObjet()` commence par `DefinirModeLancer(false)` (il sert à `ReleaseGrab`, à `Launch` et au lâcher au bord du vide en Pull) ;
  - **si l'objet est perdu** sans relâchement (détruit, retiré du Physics Handle) : `UpdateHold` voit qu'il n'y a plus d'objet tenu et coupe le mode ; `MettreAJourTrajectoire` fait de même si l'objet n'est plus lançable ;
  - **en Pull** : `Pull()` ne saisit que si rien n'est tenu, donc le mode est déjà coupé ; et `BasculerModeLancer` refuse un objet tiré en Pull. Aucune ligne de plus n'est nécessaire.
- La puissance n'est **pas** remise à zéro entre deux lancers : le joueur retrouve le réglage qu'il vient de choisir. La valeur de départ (0,6) se règle dans les Détails.

#### 2.3 La formule de vitesse (identique pour la prédiction et le lancer)
```cpp
// Vitesse max propre à l'objet = formule T002 inchangée
float CalculerVitesseMaxLancer(Objet) = Masse > 0 ? Min(LaunchImpulse / Masse, MaxLaunchSpeed) : MaxLaunchSpeed;

// Lancer visé : la puissance (0..1) choisit entre un minimum et ce maximum
float CalculerVitesseLancerVise(Objet)
{
    VitesseMax = CalculerVitesseMaxLancer(Objet);
    VitesseMin = VitesseMax * PuissanceMinimale;          // 20 % par défaut
    return Lerp(VitesseMin, VitesseMax, PuissanceLancer); // 0 → min, 1 → max
}
```
Pourquoi cette formule :
- **La masse compte toujours** (GDD §6.2, choix validé en T002) : le maximum est celui de l'objet. Exemples avec les valeurs par défaut (`LaunchImpulse` 15000, `MaxLaunchSpeed` 1500) : un objet de 5 kg va de 300 à 1500 cm/s ; la caisse de test de 25 kg va de 120 à 600 cm/s. Avec la formule « fraction de `MaxLaunchSpeed` » (l'autre option de la fiche), la molette aurait été sans effet sur une bonne partie de sa course pour un objet lourd (toute puissance au-dessus de 40 % donnerait 600 cm/s pour 25 kg), ce qui contredit « la molette allonge / raccourcit l'arc ».
- **Puissance 1 = exactement le lancer direct de T002** (`Launch()`), donc rien de nouveau à régler : `LaunchImpulse` et `MaxLaunchSpeed` restent les deux seuls réglages de force.
- `PuissanceMinimale` évite un lancer à vitesse nulle (l'objet tomberait à tes pieds, ce que fait déjà le simple lâcher).
- `Clamp(PuissanceLancer, 0, 1)` dans la formule : ceinture de sécurité si une valeur hors bornes arrivait par un Blueprint (les bornes `ClampMin/ClampMax` ne protègent que la saisie dans les Détails).

<a id="notion-lerp-clamp-sign"></a>
> **Notion nouvelle — `FMath::Lerp`, `FMath::Clamp`, `FMath::Sign`**
> - `FMath::Lerp(A, B, Alpha)` (« interpolation linéaire ») rend `A + (B − A) × Alpha` : Alpha = 0 → A, Alpha = 1 → B, Alpha = 0,5 → le milieu. Marche avec des nombres **et** des vecteurs (un point entre deux positions). Ici : une vitesse entre min et max, et (§2.6) un point sur un segment. ≠ [`VInterpTo`](#notion-vinterpto), qui rapproche une valeur de sa cible **au fil des images**.
> - `FMath::Clamp(Valeur, Min, Max)` ramène une valeur dans un intervalle (en dessous de Min → Min, au-dessus de Max → Max).
> - `FMath::Sign(Valeur)` rend −1, 0 ou +1 selon le signe.
> Équivalents Blueprint : *Lerp*, *Clamp (float)*, *Sign (float)*. (Ajoutée à `doc/notions.md`.)

#### 2.4 La molette : `AjusterPuissanceLancer(float ValeurMolette)`
```cpp
if (!bModeLancer || FMath::IsNearlyZero(ValeurMolette)) return;
const float NouvellePuissance = FMath::Clamp(PuissanceLancer + FMath::Sign(ValeurMolette) * PasMolette, 0.f, 1.f);
if (FMath::IsNearlyEqual(NouvellePuissance, PuissanceLancer)) return;   // déjà en butée
PuissanceLancer = NouvellePuissance;
OnPuissanceLancerChanged.Broadcast(PuissanceLancer);
```
- **Hors mode lancer, la molette ne fait rien** : elle reste libre pour d'autres usages plus tard.
- On n'utilise que le **signe** de la valeur : un cran = un pas (0,1 par défaut, soit 10 crans de min à max), quelle que soit la souris ou le réglage de Windows.
- Le delegate ne part que si la valeur a **vraiment** changé (pas à chaque cran en butée).

<a id="notion-input-axis1d-molette"></a>
> **Notion nouvelle — Input Action *Axis1D* sur la molette (*Mouse Wheel Axis*)**
> Une Input Action n'est pas forcément un bouton (*Digital (bool)*) : avec le type de valeur **Axis1D (float)**, elle transporte un nombre. Sur la touche **Mouse Wheel Axis** (*Axe de la molette de la souris*), ce nombre vaut **+1** pour un cran vers l'avant et **−1** pour un cran vers l'arrière, pendant **une seule image** ; le reste du temps il vaut 0 et l'action ne se déclenche pas. Dans le graphe, on branche donc la sortie **Triggered** (déclenchée à chaque cran) et on lit la broche **Action Value** (le ±1). On ne met aucun déclencheur (*Trigger*) particulier : le comportement par défaut (« appuyé » = valeur non nulle) convient. Voir aussi [Input Action et IMC](editeur-contenu.md#notion-enhanced-input) et [Sorties d'un nœud d'Input Action](editeur-contenu.md#notion-evenements-input). (Ajoutée à `doc/notions.md`.)

#### 2.5 La prédiction : `MettreAJourTrajectoire(ViewRotation)`
Appelée **dans `UpdateHold`, branche Grab, seulement si `bModeLancer`**, juste après avoir déplacé la cible du Physics Handle : on réutilise le Tick qui existe déjà (aucun nouveau Tick), et hors mode lancer elle ne coûte rien. `ViewRotation` est celle que `UpdateHold` vient de lire : l'arc suit la caméra en direct.
```cpp
const FBoxSphereBounds& HeldBounds = HeldComponent->Bounds;
FPredictProjectilePathParams Params(
    FMath::Min(static_cast<float>(HeldBounds.BoxExtent.GetMin()), RayonPredictionMax), // rayon
    HeldBounds.Origin,                                                               // départ
    ViewRotation.Vector() * CalculerVitesseLancerVise(HeldComponent),                // vitesse
    TempsMaxPrediction,                                                              // 3 s
    HeldComponent->GetCollisionObjectType(),                                         // canal
    GetOwner());                                                                     // ignorer le joueur
Params.SimFrequency = FrequencePrediction;                                           // 30 par seconde
Params.ActorsToIgnore.Add(HeldActor);                                                // ignorer l'objet
const bool bImpact = UGameplayStatics::PredictProjectilePath(this, Params, Result);
```
Choix, paramètre par paramètre :
- **Départ = centre de la boîte englobante** (`Bounds.Origin`, voir [Bounds](#notion-bounds)), pas l'origine du mesh : un objet lancé vole autour de son **centre de masse**, qui est proche du centre de la boîte ; l'origine peut être au pied de l'objet (pivot à la base).
- **Vitesse = direction de la caméra × `CalculerVitesseLancerVise`** : exactement ce que `ReleaseGrab` donnera (§2.7).
- **Rayon = plus petite demi-taille de l'objet, plafonnée à `RayonPredictionMax` (15 cm)** : pour une caisse posée à plat, c'est la demi-hauteur, donc la sphère glissée touche le sol quand le bas de la caisse le touche. Le plafond évite qu'un grand objet (une planche, un tapis roulé) « touche » un mur bien avant qu'il ne le fasse vraiment. Le *plus petit* côté plutôt que le rayon de la sphère englobante (qui est la demi-diagonale, bien plus grande) pour la même raison.
- **Canal de collision = le type d'objet du composant tenu** (`GetCollisionObjectType()`, *PhysicsBody* pour le préréglage *PhysicsActor*) : la trajectoire s'arrête sur ce qui **bloque cet objet-là**, pas sur ce qui bloque la visée (le canal *Visibility* contient aussi des choses que l'objet traverse, et inversement).
- **Ignorés** : le joueur (sa capsule serait touchée dès le départ) et l'objet lui-même (la sphère part de son centre).
- **Gravité du monde** : `OverrideGravityZ` reste à 0, ce qui veut dire « prendre la gravité du niveau » (celle que la physique applique vraiment).
- **3 s de vol simulé** au maximum : à 1500 cm/s ça couvre largement une pièce ; si rien n'est touché, l'arc s'arrête en l'air sans marqueur.
- **30 pas par seconde** (`constexpr`, voir [constexpr](#notion-constexpr)) : un sweep par pas, donc au pire 90 petits sweeps par image en mode lancer, négligeable. Le moteur propose 20 par défaut ; 30 rend l'impact un peu plus précis sur les lancers rapides.

<a id="notion-predictprojectilepath"></a>
> **Notion nouvelle — `UGameplayStatics::PredictProjectilePath` (prédire une trajectoire balistique)**
> Fonction du moteur qui **simule à l'avance** le vol d'un projectile soumis à la gravité, sans rien déplacer : à partir d'un point de départ et d'une vitesse, elle avance par petits pas de temps (`SimFrequency` pas par seconde), applique la gravité à chaque pas, et **glisse une sphère** (un [sweep](#notion-line-trace-sweep)) entre deux positions successives pour détecter le premier obstacle.
> - Entrée : une structure `FPredictProjectilePathParams` (départ, vitesse, rayon de la sphère, durée maximale, canal de collision ou types d'objets, acteurs à ignorer, gravité imposée ou non, dessin de debug).
> - Sortie : `FPredictProjectilePathResult` : `PathData` (la liste des points du vol, chacun avec position, vitesse et temps), `HitResult` (l'impact s'il y en a un : `ImpactPoint` = point de contact sur la surface, `ImpactNormal` = direction perpendiculaire à la surface), et la valeur de retour `true` s'il y a eu un impact.
> - Le moteur sait dessiner la trajectoire lui-même (`DrawDebugType`) : **on ne s'en sert pas** (règle du projet : pas de dessin de debug en jeu), d'où le composant d'affichage (§2.6).
> - Limite à connaître : c'est une sphère qui ne tourne pas et ne rebondit pas ; l'objet réel, lui, a sa vraie forme et peut rouler après l'impact. La prédiction montre **le premier point de contact**.
> Équivalent Blueprint : nœud *Predict Projectile Path By TraceChannel* (ou *Predict Projectile Path (Advanced)*). (Ajoutée à `doc/notions.md`.)
> Doc : [UGameplayStatics::PredictProjectilePath (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Kismet/UGameplayStatics/PredictProjectilePath).

#### 2.6 L'affichage : `UTrajectoireLancerComponent` (dossier `Carry/`)
**Pourquoi des instances plutôt que des Spline Meshes.** Les deux pistes de la fiche :
- *Spline + Spline Mesh* : une courbe (`USplineComponent`) et un tube déformé le long de chaque morceau (`USplineMeshComponent`). Il faut **un composant par morceau**, à créer et détruire en jeu quand la longueur de l'arc change, et le tube se déforme mal sur les petits segments. Plus de code, plus de composants.
- *Un `UInstancedStaticMeshComponent` (ISM)* : **un seul composant** qui dessine le même mesh à N positions. Changer l'arc = changer une liste de transformations. Le marqueur d'impact est simplement **une instance de plus**, aplatie. Code court, un seul appel de dessin.
J'ai pris l'ISM. Le rendu est un pointillé de petites sphères (une ligne continue n'est pas demandée).

<a id="notion-instanced-static-mesh"></a>
> **Notion nouvelle — Instanced Static Mesh (`UInstancedStaticMeshComponent`, instances)**
> Un composant Static Mesh normal dessine **un** mesh à **une** position. Un **Instanced Static Mesh** dessine le **même** mesh (même matériau) à **plusieurs** positions, appelées **instances**, chacune avec sa propre transformation (position, rotation, échelle). La carte graphique les dessine en une seule fois : 60 sphères coûtent à peu près le prix d'une. C'est la technique de la végétation (foliage), des clôtures, des briques…
> - `AddInstance(Transform, bWorldSpace)` / `AddInstances(Liste, bRendreIndices, bWorldSpace, bNavigation)` : ajouter ; `bWorldSpace = true` = la transformation est donnée en coordonnées **monde** (sinon relatives au composant).
> - `BatchUpdateInstancesTransforms(PremierIndex, Liste, bWorldSpace, bMarkRenderStateDirty, bTeleport)` : déplacer des instances existantes ; `bMarkRenderStateDirty = true` pour que l'image suivante les montre.
> - `ClearInstances()` : tout effacer ; `GetInstanceCount()` : combien il y en a.
> - Limites : toutes les instances partagent le mesh et le matériau ; le matériau doit autoriser **Utilisé avec des Instanced Static Meshes (Used with Instanced Static Meshes)** (case cochée automatiquement dans l'éditeur, à vérifier pour un jeu empaqueté).
> Dans l'éditeur : **+ Ajouter → Instanced Static Mesh**, puis la liste **Instances** dans les Détails. (Ajoutée à `doc/notions.md`.)

Le composant **hérite** de `UInstancedStaticMeshComponent` : c'est donc lui-même l'ISM, avec ses réglages habituels dans les Détails (**Static Mesh**, **Materials**), plus 5 réglages à lui (catégorie *Trajectoire*) : `EspacementPoints` (25 cm), `TaillePoint` (4 cm), `TailleMarqueur` (30 cm), `EpaisseurMarqueur` (1 cm), `NombrePointsMax` (64).

**Constructeur** — tout ce qui fait de lui un affichage « pur » :
- **Mesh par défaut = `/Engine/BasicShapes/Sphere`**, trouvé par `ConstructorHelpers::FObjectFinder` (notion ci-dessous) : l'arc s'affiche même si personne ne règle le mesh. Le **matériau** n'a pas de valeur par défaut en C++ : `M_TrajectoireLancer` n'existe pas encore (à créer, voir la fiche) ; en attendant, la sphère garde son matériau blanc opaque.
- **Aucune collision** (`NoCollision`), pas d'événements de chevauchement, pas d'effet sur la navigation, **pas d'ombre**, mobilité *Movable*. Sans collision, l'arc ne bloque ni le joueur, ni la visée, ni la prédiction elle-même.
- **Position, rotation et échelle absolues** (`SetUsingAbsoluteLocation/Rotation/Scale(true)`, notion ci-dessous) : le composant ne suit pas le personnage, ses instances sont des positions **monde** fixes. Sinon l'arc calculé à une image serait d'abord emporté par le déplacement du personnage avant d'être recalculé : il tremblerait quand on marche.

<a id="notion-constructorhelpers"></a>
> **Notion nouvelle — `ConstructorHelpers::FObjectFinder` (trouver un asset depuis un constructeur C++)**
> Pour donner une valeur par défaut qui est un **asset** (mesh, matériau…) à un composant créé en C++, on le cherche par son **chemin** dans le constructeur :
> ```cpp
> static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
> if (SphereMesh.Succeeded()) { SetStaticMesh(SphereMesh.Object); }
> ```
> - Le chemin s'écrit `/Dossier/NomAsset.NomAsset` (`/Engine/...` = contenu du moteur, `/Game/...` = `Content/` du projet). On l'obtient dans le Content Browser : clic droit sur l'asset → **Copier la référence (Copy Reference)**.
> - **Uniquement dans un constructeur** (le moteur refuse ailleurs) ; `static` pour ne chercher qu'une fois.
> - Inconvénient : le chemin est écrit en dur ; si l'asset est déplacé, la recherche échoue (message dans le journal, `Succeeded()` faux). Réservé aux assets **du moteur** qui ne bougent jamais ; pour un asset du projet, on préfère un `UPROPERTY` réglé dans le Blueprint (D003).
> (Ajoutée à `doc/notions.md`.)

<a id="notion-transform-absolue"></a>
> **Notion nouvelle — Transformation absolue d'un composant (`SetUsingAbsoluteLocation/Rotation/Scale`)**
> Normalement, un composant attaché à un parent a une position **relative** : quand le parent bouge, il suit. Avec la position **absolue**, le composant reste attaché (il est rangé sous son parent dans le panneau Composants) mais **ne suit plus** : sa position relative est lue comme une position monde. On peut faire de même pour la rotation et l'échelle, séparément. Usage classique : un bras de caméra qui ne tourne pas avec le personnage, ou ici des repères posés dans le monde. Dans l'éditeur : dans les **Détails** du composant, section **Transformation (Transform)**, petite flèche à côté de *Location* / *Rotation* / *Scale* → **Absolu (Absolute)** au lieu de **Relatif (Relative)**. (Ajoutée à `doc/notions.md`.)

**`AfficherTrajectoire(Points, bImpact, PointImpact, NormaleImpact)`** :
1. **Taille en cm → échelle** : `TailleMesh` = diamètre réel du mesh (`GetBounds()`, 100 cm pour la sphère du moteur) ; échelle d'un point = `TaillePoint / TailleMesh` (4/100 = 0,04). Si quelqu'un choisit un autre mesh, les tailles en cm restent justes.
2. **Rééchantillonnage à pas de distance** : la prédiction rend un point par **pas de temps** ; quand l'objet va vite, ces points sont espacés, quand il ralentit au sommet de l'arc, ils se resserrent. Pour un pointillé régulier, on parcourt la ligne brisée et on pose une sphère tous les `EspacementPoints` cm :
   ```cpp
   float DistanceAvantProchainPoint = EspacementPoints;            // 1er point à 25 cm du départ (le départ est caché dans l'objet)
   for (chaque segment Debut → Fin)
   {
       while (DistanceAvantProchainPoint <= LongueurSegment)       // le prochain point tombe dans ce segment
       {
           Position = Lerp(Debut, Fin, DistanceAvantProchainPoint / LongueurSegment);
           ajouter une sphère à Position ;
           DistanceAvantProchainPoint += EspacementPoints;
       }
       DistanceAvantProchainPoint -= LongueurSegment;              // le reste se reporte sur le segment suivant
   }
   ```
   Un segment de longueur nulle ne pose aucun point (la condition est fausse d'emblée) : pas de division par zéro. Au plus `NombrePointsMax` points.
3. **Marqueur** (s'il y a impact) : la même sphère aplatie en disque (`TailleMarqueur` × `TailleMarqueur` × `EpaisseurMarqueur`), son axe Z tourné vers la **normale** de la surface touchée (`FRotationMatrix::MakeFromZ(Normale)` : « la rotation dont l'axe Z pointe dans cette direction »), et décalée d'1 cm le long de la normale pour ne pas [scintiller avec le sol](editeur-contenu.md#notion-z-fighting). Couché sur un sol, debout contre un mur.
4. **Mise à jour des instances** : si leur nombre n'a pas changé depuis l'image précédente (cas courant : on tourne la caméra), on les **déplace** (`BatchUpdateInstancesTransforms`) ; sinon on les **recrée** (`ClearInstances` + `AddInstances`). La liste de transformations est un membre réutilisé (`Reset()` garde la mémoire) : pas d'allocation à chaque image. Même chose côté `UInteractionComponent` pour la liste des points (`PointsTrajectoire`).

**`Masquer()`** : `ClearInstances()` s'il y en a. Appelé par `DefinirModeLancer(false)`.

Ajout dans `APersonnageNettoyeur` (constructeur), même schéma que le Physics Handle :
```cpp
TrajectoireLancer = CreateDefaultSubobject<UTrajectoireLancerComponent>(TEXT("TrajectoireLancer"));
TrajectoireLancer->SetupAttachment(GetRootComponent());   // rangé sous la capsule (position absolue de toute façon)
InteractionComponent->SetTrajectoireLancer(TrajectoireLancer);
```
`SetupAttachment` est obligatoire pour un composant de scène qui n'est pas la racine. Le nom `TrajectoireLancer` a été cherché dans `Content/` : aucun composant de Blueprint ne le porte déjà (un doublon de nom provoquerait une erreur de chargement de `BP_FirstPersonCharacter`). Le pointeur est `VisibleAnywhere` : `editeur-contenu` règle le matériau sur le composant hérité, dans `BP_FirstPersonCharacter`.

#### 2.7 Le lancer : `ReleaseGrab()`
```cpp
if (bModeLancer)
    if (UPrimitiveComponent* HeldComponent = GetObjetLancable())
    {
        GetViewPoint(ViewLocation, ViewRotation);
        const FVector LaunchVelocity = ViewRotation.Vector() * CalculerVitesseLancerVise(HeldComponent);
        RelacherObjet();                                   // mode coupé, handle libéré, OnHoldChanged(false)
        HeldComponent->SetUseCCD(true);                    // comme T002 : pas de traversée de mur
        HeldComponent->SetPhysicsLinearVelocity(LaunchVelocity);
        return;
    }
RelacherObjet();                                           // simple lâcher, comme avant
```
- **Même direction, même vitesse, même point de départ** que la prédiction : c'est la condition du critère « retombe à moins de 50 cm du point montré ».
- **On remplace la vitesse au lieu d'ajouter une impulsion** (différence volontaire avec `Launch()`, qui garde `AddImpulse` pour ne pas changer T002). Une impulsion **ajoute** une vitesse à celle que l'objet a déjà ; or un objet tenu bouge un peu (il rattrape la caméra, oscille au bout du ressort du Physics Handle). Cette petite vitesse en plus n'est pas dans la prédiction et décalerait le point de chute. `SetPhysicsLinearVelocity` **impose** la vitesse : l'objet part exactement comme prévu.
- Mode lancer actif mais objet plus lançable (cas théorique) : on tombe dans le simple lâcher.
- **Écarts restants** prédiction / réalité, faibles : l'objet réel n'est pas une sphère (un coin peut toucher un peu avant ou après), il peut **rouler ou rebondir** après l'impact (le marqueur montre le premier contact), et la physique applique un léger amortissement de l'air (*Linear Damping*, 0,01 par défaut, quelques cm sur un long lancer).

<a id="notion-setphysicslinearvelocity"></a>
> **Notion nouvelle — `SetPhysicsLinearVelocity` (imposer une vitesse) vs `AddImpulse` (ajouter une vitesse)**
> `Composant->SetPhysicsLinearVelocity(Vitesse)` **remplace** la vitesse d'un objet simulé par `Vitesse` (cm/s), quelle que soit sa vitesse avant et quelle que soit sa masse. [`AddImpulse`](#notion-impulsion-addimpulse) **ajoute** un changement de vitesse à la vitesse actuelle. Le second est plus « physique » (un coup sur un objet déjà en mouvement), le premier plus **prévisible** : on sait exactement comment l'objet part, ce qu'il faut pour qu'il suive une trajectoire calculée à l'avance. Un 2e paramètre facultatif `bAddToCurrent = true` le ferait se comporter comme un ajout. Équivalent Blueprint : *Set Physics Linear Velocity*. (Ajoutée à `doc/notions.md`.)

#### 2.8 Ce qui ne change pas
- `Launch()` : même résultat qu'en T002 (mêmes conditions, vitesse = `CalculerVitesseMaxLancer` = l'ancienne formule, `AddImpulse`, CCD). Il reste appelable (le graphe actuel `IA_Lancer → Launch` continue de marcher tant que `editeur-contenu` ne l'a pas changé) ; en plus, il coupe le mode lancer s'il était actif (via `RelacherObjet`).
- Hors mode lancer, `ReleaseGrab()` fait exactement ce qu'il faisait (son ancien corps est `RelacherObjet()`, plus la ligne qui coupe le mode, sans effet si le mode est déjà coupé).
- Grab, Pull, visée, `OnHoldChanged`, `OnFocusChanged`, saut interdit pendant la tenue, nettoyage, preuves, score : inchangés.
- **Prompt (`UWidgetInteraction`) non modifié** : il est masqué pendant la tenue, donc pendant tout le mode lancer ; l'arc lui-même montre la puissance (il s'allonge). Si le développeur veut un chiffre ou une jauge, les delegates `OnModeLancerChanged` / `OnPuissanceLancerChanged` et `PuissanceLancer` (lisible en Blueprint) suffisent pour un petit widget, sans toucher au C++.

### 3. Configuration
Aucune. `Nettoyeur.Build.cs` non modifié : `UGameplayStatics`, `UInstancedStaticMeshComponent`, `ConstructorHelpers` sont dans les modules `Engine` / `CoreUObject`, déjà en dépendance. Le sous-dossier `Carry/` n'a besoin d'aucun réglage : comme `Evidence/`, on l'inclut avec son chemin depuis la racine du module (`#include "Carry/TrajectoireLancerComponent.h"`).

### 4. Étapes dans l'éditeur
À faire par `editeur-contenu` (et `rendu` pour le matériau) — détail nœud par nœud dans `doc/taches/T002b-lancer-vise.md`, section « À faire par editeur-contenu » :
1. `IA_PuissanceLancer` (Axis1D) sur **Mouse Wheel Axis** dans `IMC_Default`.
2. Graphe de `BP_FirstPersonCharacter` : `IA_Lancer` **Started** → *Basculer Mode Lancer* (à la place de *Launch*) ; `IA_PuissanceLancer` **Triggered** → *Ajuster Puissance Lancer* (Action Value → Valeur Molette) ; `IA_Grab` **Completed** → *Release Grab* (déjà en place, à vérifier).
3. `M_TrajectoireLancer` (translucide, non éclairé) assigné au composant hérité **TrajectoireLancer** de `BP_FirstPersonCharacter`.

### 5. Compilation et tests
- **Compilation : non faite** (éditeur ouvert, consigne de l'orchestrateur : pas de Build.bat). Ajout de classes, `UPROPERTY` et `UFUNCTION` ⇒ **Live Coding ne suffit pas** : fermer l'éditeur et compiler avec Build.bat (commande `CLAUDE.md` §7).
- Vérifications faites sans compiler, dans les en-têtes du moteur installé (5.7) :
  - `Kismet/GameplayStatics.h` : `static bool PredictProjectilePath(const UObject* WorldContextObject, const FPredictProjectilePathParams& PredictParams, FPredictProjectilePathResult& PredictResult)` ;
  - `Kismet/GameplayStaticsTypes.h` : constructeur `FPredictProjectilePathParams(float InProjectileRadius, FVector InStartLocation, FVector InLaunchVelocity, float InMaxSimTime, ECollisionChannel InTraceChannel, AActor* ActorToIgnore = nullptr)`, membres `SimFrequency`, `ActorsToIgnore` (`TArray<TObjectPtr<AActor>>`), `OverrideGravityZ` (0 = gravité du monde, lu dans `GameplayStatics.cpp`) ; `FPredictProjectilePathResult::PathData` / `HitResult` ;
  - `Components/InstancedStaticMeshComponent.h` : `AddInstances(const TArray<FTransform>&, bool, bool, bool)`, `BatchUpdateInstancesTransforms(int32, const TArray<FTransform>&, bool, bool, bool)`, `ClearInstances()`, `GetInstanceCount() const` ; la classe est `MinimalAPI` mais son constructeur et ses fonctions virtuelles sont exportés (`ENGINE_API`, vérifié aussi dans `InstancedStaticMeshComponent.generated.h`) : on peut en hériter depuis notre module ;
  - `Components/PrimitiveComponent.h` : `SetPhysicsLinearVelocity(FVector NewVel, bool bAddToCurrent = false, FName BoneName = NAME_None)`, `GetCollisionObjectType() const`, `GetMass() const` ; `Engine/CollisionProfile.h` : `UCollisionProfile::NoCollision_ProfileName` ;
  - pas de variable locale qui masque un membre hérité (les avertissements de masquage sont des erreurs dans Unreal) ;
  - fichiers en UTF-8 sans BOM, fins de ligne CRLF.
- **Tests en jeu : non réalisés** (compilation et assets nécessaires). Procédure pour `qa` dans la fiche.

### 6. Git
Branche `tache/T002b-lancer-vise`. **Aucun commit** de ma part (consigne de l'orchestrateur). Message proposé : `T002b: ajouter le mode lancer, la prédiction de trajectoire et son affichage par instances`.

### 7. Résultat et points ouverts
- Code écrit, **non compilé**, **non testé**.
- Choix à valider par l'orchestrateur (proposition pour `decisions.md`) : vitesse visée = `Lerp(PuissanceMinimale × Vmax, Vmax, Puissance)` avec `Vmax` = vitesse max **de l'objet** (masse) ; lancer visé par **vitesse imposée** (`SetPhysicsLinearVelocity`) et non par impulsion ; affichage par **Instanced Static Mesh** (pas de spline) ; `Launch()` conservé comme lancer direct.
- `Launch()` n'a plus d'usage prévu une fois le graphe changé ; je le garde (compatibilité, et utile pour un futur « lancer rapide »). À supprimer seulement sur décision.
- Le matériau translucide doit cocher **Used with Instanced Static Meshes** (auto dans l'éditeur).
- Risque de sensation : 64 points × 25 cm = 16 m d'arc maximum ; si un lancer à pleine puissance dépasse, l'arc s'arrête avant l'impact mais le marqueur reste affiché au bon endroit. Réglable (`NombrePointsMax`, `EspacementPoints`).

### Correction après QA (R1) — l'objet tenu se décale en mode lancer — 2026-12-08

> **Mise à jour orchestrateur (2026-12-08)** : compilé (`0b2fd89`, Build.bat Succeeded, 0 / 0) et validé par `qa` (tests o à v ; w et `stat unit` laissés au développeur). Les mentions « non faite / non faits » ci-dessous datent de l'écriture.


**Problème (QA, réserve R1) :** en mode lancer, l'objet tenu reste au centre de la vue et l'arc part de son centre, dans l'axe de la caméra. Le début de l'arc est donc caché derrière l'objet ; pour un lancer court ou une visée vers le sol, l'arc **et** le disque sont entièrement masqués.

**Décision du développeur :** décaler l'objet tenu en mode lancer, comme quand on arme un lancer (piste 2 du rapport QA). Pas de *Disable Depth Test* (l'arc se verrait à travers les murs).

**Fichiers modifiés :** `Source/Nettoyeur/InteractionComponent.h` / `.cpp` uniquement. `TrajectoireLancerComponent.*` inchangé.

**Implémentation :**
```cpp
// InteractionComponent.h — catégorie Interaction | Lancer vise
UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Lancer vise")
FVector DecalageModeLancer = FVector(-40.f, 35.f, -35.f);   // repère caméra : X avant, Y droite, Z haut

// InteractionComponent.cpp — UpdateHold, branche Grab
FVector DesiredLocation = ViewLocation + ViewRotation.Vector() * HoldDistance;
if (bModeLancer)
{
    DesiredLocation += ViewRotation.RotateVector(DecalageModeLancer);
}
HeldTargetLocation = FMath::VInterpTo(HeldTargetLocation, DesiredLocation, DeltaTime, HoldInterpSpeed);
```
- Le décalage est donné **dans le repère de la caméra** (« 35 cm à droite de ce que je regarde »), pas dans celui du monde (« 35 cm vers l'est »). [`FRotator::RotateVector`](#notion-rotatevector-repere-local) le tourne selon l'orientation de la caméra pour obtenir un déplacement en coordonnées du monde, que l'on ajoute à la position de tenue normale. Quand le joueur tourne la tête, l'objet reste donc toujours en bas à droite de son écran.
- **Pas de saut, ni à l'entrée ni à la sortie :** on ne change que la *cible* (`DesiredLocation`). Le [`VInterpTo`](#notion-vinterpto) déjà présent rapproche `HeldTargetLocation` de cette cible d'une fraction par image. À l'entrée du mode, l'objet glisse vers le bas à droite ; à l'annulation (2e clic droit), `bModeLancer` repasse à faux, la cible redevient la position normale et l'objet y revient de la même façon. Avec `HoldInterpSpeed` = 6, environ 95 % du trajet est fait en 0,5 s.
- **Aucun Tick ni `DrawDebug` ajouté :** deux lignes dans `UpdateHold`, déjà appelé par le Tick existant. `Grab()` (position de départ de la saisie) n'est pas modifié : on ne peut pas être en mode lancer avant d'avoir saisi.

**Valeurs choisies (−40, 35, −35) et pourquoi** (caméra du personnage : FOV 90°, écran 16:9 ; objet de test : cube de 40 cm, pivot à la base) :
- **X = −40** : l'objet passe de 150 à **110 cm** devant la caméra, rapproché comme un bras qui arme. À 110 cm, le champ visible fait ±110 cm en largeur et environ ±62 cm en hauteur.
- **Y = +35** : le cube occupe de 15 à 55 cm à droite de l'axe, soit de 8° à 27° à droite du centre (le bord de l'écran est à 45°). Le réticule est dégagé et l'objet reste bien visible.
- **Z = −35** : le Physics Handle tient le **pivot** de l'objet. Pour `SM_Cube`, le pivot est à la base, donc le cube s'étend de −35 à +5 cm (de 18° sous le centre à 3° au-dessus). Pour un objet au pivot centré, il s'étendrait de −55 à −15 cm (de 27° à 8° sous le centre), encore dans l'écran (le bord bas est vers 29°). −30 (la valeur proposée) laissait le haut du cube de test à hauteur du réticule ; −35 dégage un peu mieux pour les deux types de pivot.
- **Effet sur l'arc :** il part du centre du cube (≈ 35 cm à droite, 15 cm sous l'axe), **parallèlement** à l'axe de la caméra. À l'écran, une droite parallèle à l'axe de vue file vers le centre de l'écran (point de fuite) : l'arc sort donc du coin haut-gauche du cube vers le réticule, puis la gravité le courbe vers le bas. Pour une visée vers le sol, le disque tombe à gauche du cube et sous le réticule, là où rien ne le cache.
- Réglable sans recompiler : `BP_FirstPersonCharacter` → composant **InteractionComponent** → **Détails** → *Interaction | Lancer vise* → **Decalage Mode Lancer** (X, Y, Z). Mettre (0, 0, 0) rend le comportement d'avant la correction.

**Cohérence prédiction ↔ lancer (D017) : intacte.**
- *Point de départ :* la prédiction part de `HeldComponent->Bounds.Origin`, c'est-à-dire la position **réelle** de l'objet à cette image (décalage compris, même pendant la transition) ; `ReleaseGrab` impose la vitesse au corps physique là où il se trouve. Les deux partent donc du même endroit, à une image près (la prédiction affichée date du dernier Tick, le lancer arrive à l'image suivante) : écart identique à celui d'avant la correction, de quelques centimètres seulement si l'on relâche pendant la transition.
- *Vitesse :* toujours `ViewRotation.Vector() × CalculerVitesseLancerVise(...)` aux deux endroits. Rien n'a changé ici.

**Direction : on garde celle de la caméra (choix le plus simple).** L'arc réel est donc **décalé parallèlement** d'environ 38 cm (√(35² + 15²) pour le cube de test) par rapport à un arc qui partirait de l'axe du réticule. Ce décalage est **constant** : il ne grandit pas avec la distance. Le point de chute est donc à ≈ 35 cm à droite de « l'axe du réticule ». Je ne corrige pas la direction pour la faire converger vers le réticule : le réticule n'a jamais indiqué le point de chute (la gravité fait tomber l'objet sous le réticule de toute façon). C'est **l'arc et son disque** qui indiquent où l'objet retombe, et ils disent vrai. Une direction convergente obligerait à choisir une « distance de référence » arbitraire (juste à cette distance, fausse ailleurs) et ferait dépendre la direction de la position de l'objet, sans rendre la prédiction plus exacte.

**Risques / cas à surveiller :**
- **Regard tout droit vers le bas :** dans le repère caméra, « Z = −35 » devient alors « 35 cm en arrière, vers le joueur ». L'objet, déjà poussé dans le sol par la tenue normale dans cette position, peut aussi toucher la capsule du joueur. Le Physics Handle n'atteint simplement pas sa cible (aucun plantage) ; à vérifier (test m de la fiche).
- **Mur juste à droite :** l'objet décalé peut toucher le mur avant l'objet non décalé. Il reste bloqué contre le mur (comportement normal du Physics Handle) ; la prédiction part de sa position réelle, donc l'arc reste juste.

**Notion nouvelle :**
<a id="notion-rotatevector-repere-local"></a>
> **Repère local et `FRotator::RotateVector`.** Un même décalage peut s'exprimer dans deux repères. Dans le **repère du monde**, les axes sont fixes (X, Y et Z du niveau). Dans un **repère local**, ici celui de la caméra, les axes suivent l'objet : X = devant lui, Y = à sa droite, Z = au-dessus de lui. `Rotation.RotateVector(V)` prend un vecteur `V` écrit dans le repère local d'un objet orienté par `Rotation` et rend le même vecteur dans le repère du monde. Exemple : caméra tournée vers l'est (Yaw = 90°), `RotateVector(FVector(0, 35, 0))` (« 35 cm à droite ») rend (−35, 0, 0) dans le monde, c'est-à-dire vers le sud, qui est bien à droite quand on regarde l'est. L'opération inverse s'appelle `UnrotateVector` (monde → local). `Rotation.Vector()`, utilisé depuis T002, est un cas particulier : c'est `RotateVector(FVector(1, 0, 0))`, la direction « devant ». (Ajoutée à `doc/notions.md`.)

**Compilation :** non faite (éditeur ouvert, consigne de l'orchestrateur). Ajout d'une `UPROPERTY` ⇒ **Live Coding ne suffit pas** : fermer l'éditeur puis `Build.bat` (`CLAUDE.md` §7). Vérifié dans le moteur installé : `Core/Public/Math/Rotator.h`, `TVector<T> RotateVector(const TVector<T>& V) const` (FRotator = `TRotator<double>`, FVector = `TVector<double>`). Construction `FVector(-40.f, 35.f, -35.f)` : même forme que les `FVector(0.f, 0.f, 500.f)` déjà présents dans le fichier. Aucune variable locale ne masque un membre ; fichiers toujours en UTF-8, fins de ligne CRLF.

**Tests :** non faits (pas de compilation). Cas ajoutés dans la fiche T002b, « À vérifier par qa », §1 bis.

**Git :** aucun commit (consigne de l'orchestrateur). Message proposé : `T002b: décaler l'objet tenu en mode lancer pour dégager l'arc (réserve QA R1)`.

### Changement de contrôles (D018) — 2026-12-09

> **Ajout orchestrateur (2026-12-09)** : nouvelle fonction `RelacherPull()` (lâche seulement un objet tiré en Pull, `IsHoldingObject() && !bIsGrabbing`), à brancher sur *IA_Pull* Completed/Canceled à la place de *Release Grab* : sinon, relâcher R pendant qu'on porte en Grab lâchait l'objet (point ouvert 1 du rapport ci-dessous).


**Problème :** sur le matériel du développeur, l'appui sur le clic droit n'est jamais transmis tant que le clic gauche est enfoncé (D018). Or les contrôles de T002b exigeaient justement « clic gauche maintenu (porter) puis clic droit (armer) ». Le développeur a choisi de nouveaux contrôles où aucun geste ne demande « gauche maintenu puis droit ».

**Nouveaux contrôles :**
| Geste | Effet |
|---|---|
| Clic gauche (appui) sans rien tenir | saisir la cible (Grab) ; l'objet **reste tenu sans maintenir** le bouton |
| Clic gauche (appui), objet tenu en Grab, clic droit maintenu (mode lancer) | **lancer visé** (vitesse de l'arc affiché) |
| Clic gauche (appui), objet tenu en Grab, hors mode lancer | simple lâcher |
| Maintenir clic droit, objet tenu en Grab avec Launch | mode lancer : arc + molette |
| Relâcher clic droit sans avoir lancé | sortie du mode lancer ; l'objet reste tenu (il revient en douceur au centre, R1) |
| Molette | inchangée (`AjusterPuissanceLancer`, seulement en mode lancer) |
| Relâcher clic gauche | **plus rien** (`IA_Grab` Completed / Canceled ne sont plus branchés) |

**Fichiers modifiés :** `Source/Nettoyeur/InteractionComponent.h` / `.cpp` uniquement. `WidgetInteraction.*`, `PersonnageNettoyeur.*`, `TrajectoireLancerComponent.*` inchangés.

**Implémentation : trois fonctions courtes, une par geste.** Chacune ne fait qu'**aiguiller** vers le code existant, qui ne change pas (formule de vitesse, prédiction, décalage R1, `RelacherObjet`, `DefinirModeLancer`).
```cpp
// Clic gauche (IA_Grab Started)
void UInteractionComponent::ActionPrincipale()
{
    if (!IsHoldingObject()) { Grab(); return; }   // rien en main : saisir
    if (!bIsGrabbing)       { return; }           // objet en Pull : ignoré (R le gère)
    ReleaseGrab();                                // Grab : lance en mode lancer, lâche sinon
}

// Clic droit appuyé (IA_Lancer Started)
void UInteractionComponent::EntrerModeLancer()
{
    if (GetObjetLancable()) { DefinirModeLancer(true); }
}

// Clic droit relâché (IA_Lancer Completed et Canceled)
void UInteractionComponent::QuitterModeLancer()
{
    DefinirModeLancer(false);
}
```
- **Pourquoi `ActionPrincipale` appelle `ReleaseGrab` et ne recopie pas le lancer :** `ReleaseGrab` sait déjà « lancer si le mode lancer est actif, lâcher sinon ». Le lancer garde donc **une seule** implémentation (D017 : la vitesse imposée est celle que montre l'arc).
- **Pourquoi l'objet reste tenu sans maintenir :** il n'y a rien à coder. Le Physics Handle garde l'objet tant qu'on n'appelle pas `ReleaseComponent()`. Avant, c'était le fil `IA_Grab` **Completed → Release Grab** du graphe qui le lâchait au relâchement du bouton ; on supprime ce fil. Conséquence voulue : un Grab immédiatement suivi du relâchement du bouton ne lâche plus l'objet.
- **Pourquoi `EntrerModeLancer` / `QuitterModeLancer` plutôt que `BasculerModeLancer` :** « maintenir » se traduit par deux événements distincts (*Started* à l'appui, *Completed* au relâchement). Une bascule (« inverse l'état ») appelée deux fois pourrait se désynchroniser du bouton : par exemple, si le mode a été coupé par un lancer pendant que le clic droit reste enfoncé, la bascule au relâchement **rallumerait** le mode. Deux fonctions à sens unique ne peuvent pas se tromper : au relâchement, le mode est coupé, quel que soit l'état.
- **Pourquoi brancher aussi *Canceled* sur `QuitterModeLancer` :** *Canceled* part quand l'action est interrompue sans aboutir normalement (perte de focus de la fenêtre, changement de contexte d'entrée…). Sans ce fil, le mode lancer pourrait rester actif alors que le bouton n'est plus enfoncé. Voir la notion [Sorties d'un nœud d'Input Action](editeur-contenu.md#notion-evenements-input).

**Cas limites (tous gérés sans code supplémentaire, par les gardes existantes) :**
| Cas | Ce qui se passe | Où c'est garanti |
|---|---|---|
| Clic gauche sur rien, sans objet tenu | rien | `Grab()` sort si la cible n'autorise pas Grab ou ne simule pas la physique |
| Clic gauche pendant un Pull (R maintenue) | **ignoré** : le Pull continue | `ActionPrincipale`, test `!bIsGrabbing`. Choix : le Pull « appartient » à R (il se termine en relâchant R, comme avant) ; le clic gauche ne doit pas le casser, ni le transformer en Grab |
| Clic droit sans objet, en Pull, objet sans Launch, objet perdu | rien | `GetObjetLancable()` rend nullptr dans tous ces cas |
| Clic droit relâché alors que le mode est déjà inactif (après un lancer, après un lâcher, ou jamais entré) | rien, aucune diffusion d'`OnModeLancerChanged` | `DefinirModeLancer` sort si l'état demandé est déjà l'état courant |
| Clic droit appuyé deux fois de suite (sans *Completed* entre les deux) | rien de plus | `DefinirModeLancer(true)` ignore un mode déjà actif |
| Objet perdu (détruit) pendant le mode lancer | mode coupé, arc effacé | `UpdateHold` / `MettreAJourTrajectoire` (inchangés) |
| Clic droit maintenu **avant** de saisir, puis clic gauche | l'objet est saisi mais le mode lancer n'est **pas** actif (le *Started* du clic droit est passé quand rien n'était tenu) ; un nouveau clic gauche le lâcherait. Il faut relâcher puis réappuyer le clic droit pour armer | choix de simplicité (pas de mémoire de l'état du bouton) — voir « Points ouverts » |
| Après un lancer, clic droit toujours maintenu, nouveau clic gauche | nouvelle saisie, hors mode lancer (même raison) | idem |

**Prompt d'interaction : inchangé et toujours juste.** `WidgetInteraction` ne réagit qu'à `OnHoldChanged`, diffusé par `Grab()` (true) et par `RelacherObjet()` (false), lui-même appelé par le lâcher **et** par le lancer (`ReleaseGrab`). Ces deux fonctions ne changent pas, donc : prompt masqué dès la saisie et pendant toute la tenue (même sans maintenir le bouton), réapparition au lâcher ou au lancer. Entrer ou quitter le mode lancer ne diffuse pas `OnHoldChanged` : le prompt reste masqué pendant le mode lancer. Le texte « Clic gauche : Saisir » reste exact.

**Fonctions conservées pour compatibilité (non supprimées, plus branchées par le graphe) :**
- `Grab()` : toujours utilisée, appelée par `ActionPrincipale` ; plus branchée directement.
- `ReleaseGrab()` : toujours utilisée, appelée par `ActionPrincipale` **et** par le bloc *IA_Pull* (Completed / Canceled), qui reste tel quel.
- `BasculerModeLancer()` : **plus utilisée** par le graphe (remplacée par `EntrerModeLancer` / `QuitterModeLancer`).
- `Launch()` : **plus utilisée** depuis la première partie de T002b (lancer direct pleine vitesse, gardé pour un futur usage ou un test).

**Aucun Tick, aucun `DrawDebug` ajouté.** Les trois fonctions ne s'exécutent qu'à un événement d'entrée.

**Notions :** aucune nouvelle. Les sorties *Started / Completed / Canceled* sont déjà expliquées dans [`editeur-contenu.md`](editeur-contenu.md#notion-evenements-input) ; `UFUNCTION(BlueprintCallable)` et les delegates l'ont été en T000 / T001.

**Configuration :** aucune (aucun réglage nouveau, `IMC_Default` inchangé : `IA_Grab` reste sur le clic gauche, `IA_Lancer` sur le clic droit, `IA_PuissanceLancer` sur la molette).

**Étapes dans l'éditeur :** graphe de `BP_FirstPersonCharacter` à remonter par le développeur ; procédure nœud par nœud dans la fiche T002b, section « Changement de contrôles (D018) — à faire par le développeur ».

**Compilation :** non faite (éditeur ouvert, consigne de l'orchestrateur). Ajout de trois `UFUNCTION` ⇒ **Live Coding ne suffit pas** (les nœuds n'apparaîtraient pas dans le Blueprint) : fermer l'éditeur puis `Build.bat` (`CLAUDE.md` §7). Relecture : les trois fonctions sont déclarées dans la partie `public` du `.h` avec les mêmes macros que les fonctions voisines ; elles n'appellent que des membres existants (`IsHoldingObject`, `Grab`, `ReleaseGrab`, `GetObjetLancable`, `DefinirModeLancer`) avec leurs signatures exactes ; aucun include nouveau ; aucun nom en conflit avec un membre existant ; UTF-8, fins de ligne CRLF.

**Tests :** non faits (pas de compilation). Cas ajoutés dans la fiche T002b, « À vérifier par qa », §1 ter.

**Points ouverts :**
1. **R pendant qu'on porte en Grab lâche l'objet (préexistant, devenu plus probable).** Le bloc *IA_Pull* appelle `Release Grab` au relâchement de R, sans distinguer Pull et Grab. Avant D018, il fallait maintenir le clic gauche pour porter, donc appuyer sur R en portant était rare ; maintenant que l'on porte « les mains libres », un appui sur R pendant le transport fait tomber l'objet. Correctif simple proposé (non fait, hors fiche) : une fonction `RelacherPull()` qui ne relâche que si `!bIsGrabbing`, branchée sur *IA_Pull* Completed / Canceled. Décision à l'orchestrateur.
2. **Ordre « clic droit puis clic gauche » sans objet en main** (voir tableau) : le mode lancer ne s'arme pas après coup. Si le développeur veut qu'il s'arme, il faudrait mémoriser que le clic droit est enfoncé (un booléen mis à jour par `EntrerModeLancer` / `QuitterModeLancer`, relu par `Grab`). Non fait : la demande n'en parle pas.

**Git :** aucun commit (consigne de l'orchestrateur). Message proposé : `T002b: passer aux contrôles D018 (porter sans maintenir, armer au clic droit maintenu)`.

---

## T004 — Brancher le nettoyage existant sur l'intensité des preuves — 2026-12-08

> **Mise à jour orchestrateur (2026-12-08)** : code initial compilé par l'orchestrateur (`b9c174f`, Build.bat Succeeded, 0 erreur / 0 avertissement), correction du prompt compilée (`169ad21`, Succeeded, 0 / 0). Testé par `qa` en deux sessions par MCP : **validé QA** (voir `doc/agents/qa.md`, QA T004). Les mentions « non compilé / non testé » ci-dessous datent de l'écriture du code.


**Objectif :** essuyer une tache (E) fait **réellement** baisser le score de détection : la tache porte une preuve (`UEvidenceComponent`), l'essuyage réduit son intensité, l'apparence suit. En plus : une preuve détruite garde sa gravité dans le total (D014), et les défauts du prompt relevés par QA en T001 sont corrigés.
**Étape du GDD :** §11 étape 6 ; §6.3 ; §5.2 (séparer état et apparence) ; §5.5 (total = traces attendues de la mission).
**Branche :** `tache/T004-nettoyage-preuves` (créée depuis `tache/T003-preuves-score`, D011).

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/PreuveNettoyable.h` / `.cpp` — **modifiés** — l'acteur crée un composant `ComposantPreuve` (`UEvidenceComponent`, Sang, gravité 2) ; la variable `ProgressionNettoyage` est **supprimée** et remplacée par la fonction `GetProgressionNettoyage()` (= 1 − intensité) ; `Essuyer()` ne fait plus que `ReduireIntensite` ; l'apparence (animation J001, masquage) est déclenchée par l'événement `OnEvidenceChanged` de la preuve ; nouvelles fonctions `PeutEtreEssuyee()` et `EstNettoyee()` (= Neutralisée).
- `Source/Nettoyeur/ComposantNettoyage.h` / `.cpp` — **modifiés** — nouvelle fonction `static TrouverPreuveEssuyable(Cible)` (règle unique « E a-t-il un effet ? ») ; `TenterNettoyage()` l'utilise et ne diffuse la progression que si elle a changé ; `PeutNettoyerCible()` supprimée (remplacée).
- `Source/Nettoyeur/WidgetInteraction.h` / `.cpp` — **modifiés** — la ligne « E : Nettoyer » et la barre utilisent la même règle ; la barre est remise à la progression de la nouvelle cible à chaque changement de visée.
- `Source/Nettoyeur/Evidence/EvidenceComponent.h` / `.cpp` — **modifiés** — `EndPlay` dit au registre si la preuve est **détruite** ; tolérance « presque 0 = 0 » dans `ReduireIntensite`.
- `Source/Nettoyeur/Evidence/EvidenceSubsystem.h` / `.cpp` — **modifiés** — D014 : cumul `GraviteRetiree` ajouté au total ; `GetGraviteRetiree()` ; `Nettoyeur.Score` et l'affichage à l'écran montrent le total et la gravité retirée.
- `Source/Nettoyeur/PersonnageNettoyeur.h` — **modifié** — dette n° 15 : deux `#include` remplacés par des déclarations anticipées.
- `doc/taches/T004-nettoyage-sur-preuves.md` — statut, réalisé, travail de `editeur-contenu`, « À vérifier par qa ».
- `doc/notions.md` — 3 notions ajoutées.
- **Non modifiés :** `InteractionComponent.*`, `InteractionProfileComponent.*`, `Nettoyeur.Build.cs`, aucun `.uasset`.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble : qui change quoi, dans quel ordre
```
E (touche)
 └─ UComposantNettoyage::TenterNettoyage()
      ├─ TrouverPreuveEssuyable(cible visée) ── nullptr ? → rien (pas de diffusion)
      ├─ APreuveNettoyable::Essuyer()
      │     └─ ComposantPreuve->ReduireIntensite(0,25)        ① DONNÉE : intensité 1 → 0,75
      │           ├─ (à 0 : Etat = Neutralisee)
      │           ├─ OnEvidenceChanged.Broadcast ─────────────② APPARENCE : GererChangementPreuve
      │           │                                              → SuivreProgression → Tick 0,4 s
      │           │                                              → fin : cacher si Neutralisée
      │           └─ Registre->NotifierChangementPreuve ──────③ SCORE recalculé
      └─ OnProgressionNettoyageChanged.Broadcast(0,25) ─────── barre du prompt (Blueprint)
```
L'ordre « donnée d'abord, apparence ensuite » (GDD §5.2, J001) est garanti par construction : `ReduireIntensite` modifie `Intensite`/`Etat` **avant** de diffuser l'événement ; l'apparence ne fait que **lire** la donnée et la rattraper en 0,4 s. Le score (③) ne dépend jamais de l'animation.

#### 2.2 `APreuveNettoyable` : le composant de preuve créé en C++
Dans le constructeur, à la suite des deux composants existants :
```cpp
ComposantPreuve = CreateDefaultSubobject<UEvidenceComponent>(TEXT("ComposantPreuve"));
ComposantPreuve->Type = EEvidenceType::Sang;
ComposantPreuve->Gravite = 2.0f;                 // GDD §5.4 : sang = 2
ComposantPreuve->NomAffiche = NSLOCTEXT("PreuveNettoyable", "NomParDefaut", "Tache de sang");
```
- Même technique que `MeshPreuve` et `ProfilInteractions` (voir [CreateDefaultSubobject](#notion-createdefaultsubobject)) : chaque `BP_PreuveNettoyable`, `BP_TacheSang` et chaque instance du niveau reçoit le composant **automatiquement**, avec ces valeurs par défaut. Un Blueprint enfant peut les changer (panneau **Composants** → `ComposantPreuve` → **Détails** → **Preuve**) ; un réglage non touché suit le C++ (c'est pour cela que `BP_TacheSang` « hérite » de la gravité 2 sans rien faire).
- Le pointeur est `VisibleAnywhere` (on ne peut pas **remplacer** le composant), mais les propriétés **du** composant restent modifiables dans les Détails : c'est le comportement normal d'un composant créé en C++.
- Le nom `ComposantPreuve` : vérifié dans les assets, aucun Blueprint n'avait déjà un composant de ce nom (un doublon de nom entre un composant C++ et un composant ajouté dans le Blueprint provoque une erreur de chargement).
- `#include "Evidence/EvidenceComponent.h"` : chemin relatif au fichier, depuis la racine du module (voir T003 §3).

<a id="notion-nsloctext"></a>
> **Notion nouvelle — `NSLOCTEXT(Namespace, Clé, Texte)`**
> Variante de [`LOCTEXT`](#notion-ftext-loctext) qui prend l'espace de noms **en argument** au lieu de l'avoir défini par `#define LOCTEXT_NAMESPACE` en haut du fichier. Pratique pour **un seul** texte traduisible dans un fichier : pas besoin d'encadrer le fichier par `#define` / `#undef`. Résultat identique : un `FText` traduisible, identifié par le couple (« PreuveNettoyable », « NomParDefaut »). (Ajoutée à `doc/notions.md`.)

#### 2.3 La progression devient une valeur **dérivée**
Avant : `float ProgressionNettoyage` (0 → 1), stockée dans l'acteur. Après : plus de variable, une fonction :
```cpp
float APreuveNettoyable::GetProgressionNettoyage() const
{
    if (!ComposantPreuve) return 0.0f;
    return 1.0f - FMath::Clamp(ComposantPreuve->Intensite, 0.0f, 1.0f);
}
```
Pourquoi supprimer la variable au lieu de la recopier : deux nombres qui disent la même chose (progression et intensité) finissent toujours par se contredire (une commande console change l'intensité, la progression ne suit pas). Avec une fonction, la progression est **calculée** à partir de la seule vérité, l'intensité de la preuve ([source unique de vérité](#notion-source-unique-evenement)). Vérifié avant de la supprimer : aucun Blueprint ne lisait `ProgressionNettoyage` (le personnage reçoit la valeur par le delegate, pas en lisant la variable). Le calcul donne exactement les mêmes valeurs qu'avant : 1 − 0,75 = 0,25 ; 1 − 0,5 = 0,5 ; 1 − 0,25 = 0,75 ; 1 − 0 = 1 (ces nombres sont exacts en `float`, multiples de 1/4).

Deux autres questions, deux fonctions (`BlueprintPure`) :
- `EstNettoyee()` = la preuve est **Neutralisée**. C'est désormais l'**état** de la preuve qui décide, plus un seuil sur un nombre. Conséquence : `Nettoyeur.TestEtat <tache> Neutralisee` cache la tache, comme un nettoyage complet.
- `PeutEtreEssuyee()` = état **Active** **et** intensité > 0. C'est la condition pour qu'un essuyage ait un effet. Elle exclut le cas relevé par QA T003 (« Active à intensité 0 », possible seulement par commande de test) : il n'y a rien à essuyer, donc ni prompt ni effet. `Essuyer()` ne peut pas produire ce cas : `ReduireIntensite` passe la preuve Neutralisée au moment où l'intensité atteint 0.

#### 2.4 `Essuyer()` et l'apparence abonnée à la preuve
`Essuyer()` tient maintenant en deux lignes utiles :
```cpp
if (!PeutEtreEssuyee()) return;
ComposantPreuve->ReduireIntensite(ProgressionParEssuyage);
```
La règle « à 0 → Neutralisée » n'est **plus** dans l'acteur : elle est dans `UEvidenceComponent` (écrite en T003), une seule fois pour toutes les preuves futures (corps, empreintes…).

L'apparence, elle, est branchée sur l'événement de la preuve, au `BeginPlay` :
```cpp
Super::BeginPlay();   // lance aussi le BeginPlay des composants (la preuve s'inscrit au registre)
ComposantPreuve->OnEvidenceChanged.AddDynamic(this, &APreuveNettoyable::GererChangementPreuve);
```
`GererChangementPreuve` est une `UFUNCTION()` (obligatoire pour `AddDynamic`, voir [AddDynamic](#notion-adddynamic-endplay)) qui appelle `SuivreProgression()`. Pas de `RemoveDynamic` dans un `EndPlay` : l'émetteur (le composant) et l'abonné (l'acteur) meurent ensemble ; la règle « débrancher à l'EndPlay » protège d'un émetteur qui **survit** à l'abonné, ce qui n'est pas le cas ici.

**Pourquoi s'abonner plutôt qu'appeler l'animation depuis `Essuyer()` :** l'intensité peut changer par d'autres chemins (commandes `Nettoyeur.TestIntensite/TestReduire/TestEtat`, un Blueprint, plus tard un outil ou une règle de T005+). En écoutant la preuve, la tache bouge **quel que soit** l'auteur du changement : c'est exactement la séparation état / apparence du GDD §5.2 (dette n° 3), annoncée en T003 quand `OnEvidenceChanged` a été créé sans abonné.

`SuivreProgression()` reprend la logique d'animation de J001, avec deux différences :
```cpp
const float Cible = GetProgressionNettoyage();
if (!MateriauDynamique || DureeAnimationEssuyage <= 0.0f || FMath::IsNearlyEqual(ProgressionAffichee, Cible))
{
    SetActorTickEnabled(false);
    ProgressionAffichee = Cible;  AppliquerApparence();  MettreAJourEtatNettoyage();
    return;                                              // chemin immédiat
}
VitesseAnimation = FMath::Abs(Cible - ProgressionAffichee) / DureeAnimationEssuyage;
SetActorTickEnabled(true);                               // chemin animé (Tick inchangé)
```
1. **`FMath::Abs`** : avec E, la progression ne fait que monter ; avec `Nettoyeur.TestIntensite <tache> 1`, elle **redescend** (la tache réapparaît). [`FInterpConstantTo`](#notion-finterpconstantto) avance dans les deux sens, mais il lui faut une vitesse **positive** (vérifié dans `UnrealMathUtility.h` de UE 5.7 : `Current + Clamp(Dist, -Step, Step)` avec `Step = Vitesse × DeltaTime`) ; une vitesse négative la bloquerait.
2. **Cible déjà atteinte** (`IsNearlyEqual`) → chemin immédiat. C'est le cas quand **seul l'état** a changé (ex. `TestEtat Neutralisee` sur une tache intacte : progression 0 avant et après) : on applique tout de suite le masquage, sans animation vide.

Le `Tick` est inchangé sur le fond (il vise `GetProgressionNettoyage()` au lieu de l'ancienne variable) : vitesse constante, valeur exacte à l'arrivée, Tick éteint, puis `MettreAJourEtatNettoyage()`.

#### 2.5 `MettreAJourEtatNettoyage()` : l'apparence suit l'état dans les deux sens
```cpp
const bool bNettoyee = EstNettoyee();
SetActorHiddenInGame(bNettoyee);
SetActorEnableCollision(!bNettoyee);
```
Avant, la fonction ne savait que **cacher**. Maintenant que l'état peut revenir en arrière (commande `TestEtat … Active`), l'apparence doit aussi **réapparaître**, sinon on aurait une preuve Active, comptée dans le score, mais invisible et intraversable par la visée. Au `BeginPlay`, on ne l'appelle que si la preuve est déjà Neutralisée (réglée ainsi dans l'éditeur) : on ne touche pas à la visibilité d'une preuve normale au démarrage. Comme en J001, la collision reste active pendant les 0,4 s du dernier fondu puis est coupée. (Première version : le prompt restait affiché avec la barre à 100 % pendant ce fondu ; corrigé après QA, voir « Correction après QA » plus bas : prompt et barre disparaissent dès le 4e essuyage.)

#### 2.6 Une seule règle « nettoyable » pour l'appui et le prompt (QA T001)
Problème relevé : un acteur dont le profil autorise Wipe mais qui n'est pas une `APreuveNettoyable` affichait « E : Nettoyer », et E ne faisait rien. Même chose pour une tache déjà neutralisée pendant son dernier fondu. La cause : le prompt et l'appui ne posaient **pas la même question** (le prompt : « le profil autorise-t-il Wipe ? » ; l'appui : « … et est-ce une `APreuveNettoyable` ? »).

Solution : **une** fonction, appelée par les deux :
```cpp
// ComposantNettoyage.h
static APreuveNettoyable* TrouverPreuveEssuyable(AActor* Cible);
```
1. profil avec Wipe (D002 : c'est l'objet qui déclare ce qu'il accepte) ;
2. `Cast<APreuveNettoyable>` (seule classe qui sait s'essuyer pour l'instant ; T006 généralisera avec les outils) ;
3. `PeutEtreEssuyee()` (l'appui aura un effet).
Elle renvoie la preuve ou `nullptr`. C'est une [fonction membre `static`](#notion-static-membre) : elle ne dépend d'aucun composant de nettoyage particulier, le widget peut donc l'appeler sans en avoir un. Le prompt n'affiche « Nettoyer » **que si** E fera quelque chose.

Alternatives écartées : (a) exiger seulement un `UEvidenceComponent` sur la cible — un acteur avec une preuve et Wipe, mais qui n'est pas une `APreuveNettoyable`, montrerait encore le prompt sans effet ; (b) faire essuyer n'importe quel acteur avec preuve — c'est une fonctionnalité nouvelle (outils, T006), hors fiche.

Dans `WidgetInteraction.cpp`, la boucle sur la table des textes traite **Wipe à part** :
```cpp
const bool bAutorisee = Entree.Key == EInteractionType::Wipe
    ? PreuveVisee != nullptr                              // règle complète
    : ComposantInteraction->CanFocusPerform(Entree.Key);  // autres : profil seul (inchangé)
```

#### 2.7 La barre remise à la bonne valeur au changement de cible (QA T001)
`RafraichirPrompt()` est déjà appelée à chaque changement de visée (`OnFocusChanged`). On y ajoute :
```cpp
BarProgression->SetPercent(PreuveVisee ? PreuveVisee->GetProgressionNettoyage() : 0.0f);
```
`UProgressBar::SetPercent(float)` règle le remplissage (0 = vide, 1 = plein) ; c'est ce que fait aussi la fonction Blueprint `MettreAJourProgression` du widget. Avant, seule cette fonction Blueprint remplissait la barre, et seulement après un essuyage : en passant d'une tache à 75 % à une tache neuve, la barre restait à 75 %. Maintenant elle prend la progression de la **nouvelle** cible (0 si rien n'est essuyable). Pendant les essuyages, le Blueprint continue de la remplir comme avant.

#### 2.8 Plus de double diffusion de 1.0
```cpp
const float ProgressionAvant = Preuve->GetProgressionNettoyage();
Preuve->Essuyer();
const float Progression = Preuve->GetProgressionNettoyage();
if (FMath::IsNearlyEqual(Progression, ProgressionAvant)) return;   // rien n'a changé
OnProgressionNettoyageChanged.Broadcast(Progression);
```
Double protection : une preuve neutralisée n'est plus « essuyable » (on sort avant même `Essuyer()`), et si un essuyage ne changeait rien quand même, on ne rediffuse pas. Le Blueprint du personnage reçoit donc 0.25, 0.5, 0.75, 1.0, **une fois chacune**. Le « Mission terminée » Blueprint (T007) les reçoit aussi : il continue de s'afficher au 4e essuyage de la **première** preuve (dette n° 14 connue), il ne casse pas.

#### 2.9 D014 : une preuve détruite reste dans le total
Problème (QA T003) : sang (2) neutralisé + empreinte (7) à 0,5 → 100 × 3,5 / 9 = 38,9 %. On détruit le sang (ex. on le jette plus tard dans un broyeur) : il quittait le registre, le total tombait à 7 → 100 × 3,5 / 7 = **50 %**. Détruire une preuve **déjà nettoyée** faisait monter le score.

Solutions possibles : (a) figer le total au début de la mission — mais des preuves peuvent **apparaître** en cours de partie (traces du joueur, T011), il faudrait gérer l'ajout à part ; (b) garder les preuves détruites dans le registre — impossible, le composant n'existe plus ; (c) **retenir la gravité des preuves détruites** dans un compteur. Choix : (c), la plus simple : un `float` de plus.
```cpp
// EvidenceComponent.cpp, EndPlay
Registre->DesenregistrerPreuve(this, EndPlayReason == EEndPlayReason::Destroyed);

// EvidenceSubsystem.cpp, DesenregistrerPreuve
if (bPreuveDetruite && Preuve)
{
    GraviteRetiree += Preuve->GetContributionMaximale();   // 0 si Invalide (D013)
    ++NombrePreuvesDetruites;
}

// RecalculerScore
float SommeMaximale = GraviteRetiree;   // le total commence par les preuves disparues
```
- **Numérateur** : la preuve détruite n'est plus là, elle n'ajoute rien (« retirée de la scène » = 0).
- **Dénominateur** : sa gravité reste. Vérification : 3,5 / (7 + 2) = 38,9 % avant **et** après la destruction.
- **Invalide** : `GetContributionMaximale()` vaut déjà 0 pour elle (règle T003/D013), elle n'ajoute donc rien au compteur — on réutilise la règle au lieu de la réécrire.
- **Quand compter** : uniquement si `EndPlayReason == Destroyed` (notion ci-dessous). À l'arrêt de Play ou au changement de niveau, toutes les preuves partent : ce ne sont pas des destructions de gameplay. La vérification `bIsTearingDown` de T003 reste en plus.
- Le compteur est remis à 0 dans `Initialize` : chaque partie (chaque monde) repart de zéro.
- Le composant est encore lisible dans `DesenregistrerPreuve` : `EndPlay` est appelé **avant** la destruction effective de l'objet.
- Limite : une preuve détruite **sans** `EndPlay` (ne devrait pas arriver) serait seulement nettoyée du registre par `RemoveAll`, sans garder sa gravité. Documenté, sans cas réel aujourd'hui.

<a id="notion-endplay-reason"></a>
> **Notion nouvelle — `EEndPlayReason` (pourquoi `EndPlay` est appelée)**
> `EndPlay(const EEndPlayReason::Type EndPlayReason)` reçoit la **raison** de la fin de vie en jeu de l'acteur ou du composant :
> - `Destroyed` : quelqu'un a appelé `Destroy()` (sur l'acteur) ou `DestroyComponent()` ;
> - `LevelTransition` : on change de niveau ;
> - `EndPlayInEditor` : on arrête Play dans l'éditeur ;
> - `RemovedFromWorld` : le sous-niveau (level streaming) qui contient l'acteur est déchargé ;
> - `Quit` : le jeu se ferme.
> On s'en sert pour distinguer un événement **de gameplay** (la preuve a été détruite pendant la partie) d'une **fin de partie** (tout disparaît). En Blueprint, l'événement *Event End Play* a la même broche *End Play Reason*. (Ajoutée à `doc/notions.md`.)

<a id="notion-parametre-defaut"></a>
> **Notion nouvelle — Paramètre avec valeur par défaut (`bool bPreuveDetruite = false`)**
> Dans la **déclaration** d'une fonction (le `.h`), on peut donner une valeur par défaut à un paramètre : `void DesenregistrerPreuve(UEvidenceComponent* Preuve, bool bPreuveDetruite = false);`. L'appelant peut alors l'omettre : `DesenregistrerPreuve(P)` équivaut à `DesenregistrerPreuve(P, false)`. La valeur par défaut ne s'écrit **que** dans le `.h`, pas dans la définition du `.cpp` (sinon erreur de compilation). Utile pour ajouter un paramètre sans casser les appels existants. (Ajoutée à `doc/notions.md`.)

`Nettoyeur.Score` et l'affichage à l'écran (`Nettoyeur.AfficherScore 1`) partagent maintenant une première ligne écrite par `DecrireScore()` :
```
Score de detection : 38.9 % (1 preuve(s)) | Total maximal = 9.00 dont gravite retiree = 2.00 (1 preuve(s) detruite(s))
```
`TotalMaximal` (le dénominateur du dernier calcul) est gardé dans le registre uniquement pour cet affichage. `GetGraviteRetiree()` est exposée en `BlueprintPure` pour l'écran de résultat (T007 : « preuves retirées de la scène »).

#### 2.10 Tolérance dans `ReduireIntensite`
```cpp
if (Intensite <= UE_KINDA_SMALL_NUMBER) { Intensite = 0.0f; Etat = EEvidenceState::Neutralisee; }
```
Avec le pas par défaut (0,25) les calculs sont exacts. Mais si un designer règle `ProgressionParEssuyage` = 0,1, dix soustractions en `float` laissent environ 0,0000001 (0,1 ne s'écrit pas exactement en binaire) : la preuve n'aurait été neutralisée qu'au **11e** essuyage. Un reste ≤ 0,0001 compte donc comme 0. Le même risque existait avant T004 (somme de 0,1 qui donne 0,99999994).

#### 2.11 Dette n° 15 : includes du `.h` du personnage
`PersonnageNettoyeur.h` incluait `InteractionComponent.h` et `PhysicsHandleComponent.h` alors qu'il ne déclare que des **pointeurs** (`TObjectPtr<…>`) vers ces classes. Remplacés par des [déclarations anticipées](#notion-declaration-anticipee) (`class UInteractionComponent;`), les `#include` complets étant déjà dans `PersonnageNettoyeur.cpp`. Gain : un fichier qui inclut le personnage ne recompile plus quand `InteractionComponent.h` change. Vérifié : aucun autre fichier n'inclut `PersonnageNettoyeur.h` (pas de dépendance cachée à ces includes). Le reste de la dette n° 15 (Clamp sur une propriété non éditable de `PreuveNettoyable.h`) était déjà soldé en J001, et la propriété n'existe plus.

### 3. Configuration
Aucune. `Nettoyeur.Build.cs` inchangé (`UMG` pour `UProgressBar` et `Engine` pour le reste étaient déjà en dépendance). Fichiers en UTF-8 sans BOM ; fins de ligne conservées (CRLF pour les fichiers de la racine, LF pour `Evidence/`).

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune faite par moi (je n'ai modifié aucun asset). Après compilation, `editeur-contenu` vérifie et règle `BP_PreuveNettoyable`, `BP_TacheSang` et le niveau : liste précise dans la fiche T004, section « À faire par editeur-contenu ». En résumé, comme un humain le ferait :
1. Ouvrir `Content/Nettoyeur/Preuves/BP_PreuveNettoyable` (double-clic). Panneau **Composants** : un nouveau composant hérité **ComposantPreuve** apparaît. Le sélectionner → **Détails** → catégorie **Preuve** : `Type` = Sang, `Gravite` = 2 (valeurs du C++). **Compiler**, **Enregistrer**.
2. Même chose dans `BP_TacheSang` : `Gravite` = 2 sans flèche jaune de réinitialisation (hérité).
3. Dans `Lvl_FirstPerson`, sélectionner le cube `BP_PreuveNettoyable` dans l'**Organiseur** → **Détails** → **ComposantPreuve** → `Type` = Empreinte, `Gravite` = 7, `Nom Affiche` = « Empreinte (test) ». Enregistrer le niveau (Ctrl+S).
Nouveaux nœuds Blueprint disponibles : *Get Progression Nettoyage*, *Est Nettoyee*, *Peut Etre Essuyee* (sur une preuve nettoyable), *Get Gravite Retiree* (sur Get EvidenceSubsystem).

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
- **Compilation : non lancée** — l'éditeur était ouvert (Live Coding bloque `Build.bat`) et la tâche ajoute/retire des `UPROPERTY` et `UFUNCTION` : il faut **fermer l'éditeur** puis lancer `Build.bat` (commande de `CLAUDE.md` §7).
- Vérifié sans compiler, dans les en-têtes de UE 5.7 installé : `FMath::FInterpConstantTo` (vitesse positive, avance dans les deux sens), `UProgressBar::SetPercent(float)` (`UMG/Public/Components/ProgressBar.h`), `EEndPlayReason::Destroyed` (`Engine/Classes/Engine/EngineTypes.h`), `UE_KINDA_SMALL_NUMBER`. Une `UFUNCTION()` abonnée a la signature exacte du delegate `FOnEvidenceChanged` (`UEvidenceComponent*`). La valeur par défaut `= false` n'est écrite que dans le `.h`.
- **Tests en jeu : non faits** (pas de compilation possible). Procédure et valeurs attendues : fiche T004, « À vérifier par qa » (ex. preuves 2 et 7 : 100 % → un essuyage du sang 94,4 % → 88,9 % → 83,3 % → 77,8 % ; puis le cube 58,3 % → 38,9 % → 19,4 % → 0 % ; D014 : 38,9 % avant et après la destruction du sang).

### 6. Git
- Branche `tache/T004-nettoyage-preuves`. **Aucun commit** de ma part (consigne de l'orchestrateur). Message proposé : `T004: brancher le nettoyage sur l'intensite des preuves (D014, corrections QA T001)`.

### 7. Résultat et points ouverts
- Code écrit, **non compilé**, **non testé**.
- **Changement de comportement voulu** : la tache **réapparaît** si une commande de test la remet non neutralisée ; « E : Nettoyer » n'est plus proposé sur une preuve neutralisée pendant son dernier fondu si l'on re-vise (la ligne reste affichée tant que la visée ne change pas, comme en J001).
- **Pour `editeur-contenu`** : resauver `BP_PreuveNettoyable` et `BP_TacheSang` ; cube du niveau → Empreinte gravité 7 ; décider avec le développeur du sort de `BP_TacheSang_2` pour le test « 2 et 7 » (sinon `qa` la passe Invalide en PIE).
- **Proposition pour `00_etat-projet.md`** : dette n° 15 soldée ; remarques QA T001 (barre, prompt Wipe sans effet, double 1.0) et QA T003 (Active à 0 par `Essuyer`, D014) traitées. Dette n° 14 (« Mission terminée » à la première preuve) inchangée → T007.
- **Proposition pour `decisions.md`** : « le prompt Wipe et l'appui sur E partagent la règle `TrouverPreuveEssuyable` (profil Wipe + preuve nettoyable Active à intensité > 0) » — à généraliser en T006 quand l'outil tenu entrera dans la règle.

### Correction après QA — prompt et barre suivent la preuve visée — 2026-12-08

**Problème (QA, remarque 1) :** `UWidgetInteraction` ne recalculait le prompt et la barre qu'au **changement de cible** (`OnFocusChanged`) et au changement de tenue (`OnHoldChanged`). Si la preuve visée change d'état **sans que la visée bouge**, l'affichage était périmé :
- pendant le fondu de 0,4 s après le 4e essuyage, « E : Nettoyer » restait affiché alors que E ne faisait plus rien (la preuve est déjà Neutralisée, collision encore active donc la visée ne change pas) ;
- une preuve visée qui passe d'Invalide à Active par `Nettoyeur.TestEtat` gardait le prompt masqué ;
- `Nettoyeur.TestIntensite <preuve> 0.5` laissait la barre à 0 (seul l'appui sur E déclenche `OnProgressionNettoyageChanged`).

**Fichiers modifiés :** `Source/Nettoyeur/WidgetInteraction.h` / `.cpp` uniquement. `ComposantNettoyage.*`, `PreuveNettoyable.*`, `Evidence/*` inchangés.

**Implémentation :** le widget écoute, en plus de la visée, la **preuve de la cible visée**.
```cpp
// WidgetInteraction.h (privé)
TWeakObjectPtr<UEvidenceComponent> PreuveEcoutee;
UFUNCTION() void GererChangementPreuve(UEvidenceComponent* Preuve);   // → RafraichirPrompt()
void EcouterPreuveDe(AActor* Cible);
```
- `EcouterPreuveDe(Cible)` cherche le `UEvidenceComponent` de la cible (`FindComponentByClass`), se **désabonne** de l'ancienne preuve (`RemoveDynamic`) et s'**abonne** à la nouvelle (`AddUniqueDynamic`). Si c'est la même preuve qu'avant, il ne fait rien.
- Appelée dans `GererChangementCible` (avant `RafraichirPrompt`), dans `NativeConstruct` (la cible déjà visée quand le widget apparaît) et dans `NativeDestruct` avec `nullptr` (on débranche : la preuve, elle, survit au widget — c'est exactement le cas où la règle « débrancher à la fin de vie » de [AddDynamic](#notion-adddynamic-endplay) s'applique).
- `GererChangementPreuve` appelle simplement `RafraichirPrompt()` : **même** calcul qu'au changement de visée, donc la **même** règle `UComposantNettoyage::TrouverPreuveEssuyable` décide de la ligne Wipe et de la barre. Aucune nouvelle règle.
- On s'abonne à **toute** preuve visée, même non essuyable sur le moment : sinon une preuve Invalide repassée Active ne préviendrait personne.
- [`TWeakObjectPtr`](#notion-tweakobjectptr) plutôt qu'un `UPROPERTY TObjectPtr` : la preuve peut être détruite pendant qu'on la vise (`Nettoyeur.TestDetruire`, plus tard un broyeur). Le pointeur faible ne la garde pas en vie et `Get()` rend `nullptr` : on ne tente alors pas de `RemoveDynamic` sur un objet mort. Le délégué dynamique ne garde lui aussi qu'une référence faible au widget, donc aucun des deux ne retient l'autre.
- Pas de Tick : tout est piloté par des événements (`OnFocusChanged`, `OnHoldChanged`, `OnEvidenceChanged`).

**Ordre des appels lors d'un appui sur E (qui écrit la barre) :**
```
TenterNettoyage → Essuyer → ReduireIntensite (donnée changée)
   └─ OnEvidenceChanged.Broadcast
        ├─ APreuveNettoyable::GererChangementPreuve   (apparence, fondu)
        └─ UWidgetInteraction::GererChangementPreuve  (prompt + barre : SetPercent(progression), visibilité)
→ OnProgressionNettoyageChanged.Broadcast(progression)
        └─ BP_FirstPersonCharacter → WBP_Interaction.MettreAJourProgression (Set Percent, même valeur)
```
**Qui fait quoi pour la barre :** la **source de vérité** est la preuve (`GetProgressionNettoyage()` = 1 − intensité). Le C++ du widget pose le remplissage **et** la visibilité à chaque changement de visée, de tenue ou de preuve. La fonction Blueprint `MettreAJourProgression` n'écrit que le remplissage, après un essuyage, avec la valeur lue sur la même preuve juste après le C++ : les deux écrivent **la même valeur**, il n'y a pas de contradiction. Elle devient redondante pour la barre ; je ne la supprime pas (elle est dans le Blueprint du personnage, hors périmètre, et le personnage l'appelle toujours). À l'orchestrateur de décider si elle sera retirée plus tard (T007 retouchera ce Blueprint pour « Mission terminée »).

**Comportements préservés :** barre remise à la progression de la nouvelle cible au changement de visée ; `OnProgressionNettoyageChanged` toujours diffusé une seule fois par valeur (0.25, 0.5, 0.75, 1.0 — `ComposantNettoyage` inchangé) ; prompt et barre masqués pendant la tenue d'un objet (`RafraichirPrompt` teste toujours `IsHoldingObject()` en premier, quel que soit l'événement qui l'appelle).

**Changement visible voulu :** au **4e** essuyage, la preuve passe Neutralisée tout de suite (donnée d'abord) : « E : Nettoyer » **et la barre** disparaissent immédiatement, pendant que la tache finit son fondu de 0,4 s. Avant, la barre restait affichée à 100 % pendant le fondu. Le Blueprint écrit ensuite 1.0 dans la barre masquée : sans effet visible. Si le développeur préfère voir la barre pleine pendant le fondu, il faudrait une règle d'affichage distincte de « E a-t-il un effet ? » : non fait (hors demande).

**Notions :** aucune nouvelle (`TWeakObjectPtr`, `AddDynamic`/`RemoveDynamic`, `AddUniqueDynamic`, `NativeConstruct`/`NativeDestruct`, `FindComponentByClass` déjà dans `doc/notions.md`).

**Compilation :** voir le résumé rendu à l'orchestrateur (tentative `Build.bat` refusée : éditeur et Live Coding ouverts). Ajout d'une `UFUNCTION` : **fermer l'éditeur** puis `Build.bat`, Live Coding ne suffit pas.

**Tests :** non faits (pas de compilation). Cas ajoutés dans la fiche T004, « À vérifier par qa », §2 bis.

---

## T003 — Composant de preuve, registre global et score de détection — 2026-12-08

**Objectif :** chaque preuve porte ses données (type, nom, gravité, intensité, état) dans un composant ; un registre unique par monde les rassemble et recalcule le **score de détection** (0 à 100 %) à chaque changement. Des commandes console permettent de tester le tout en Play sans le nettoyage (branché en T004).
**Étape du GDD :** §11 étapes 4 et 5 ; §5.1 à §5.5 ; §10.2 (`UEvidenceComponent`, `UEvidenceSubsystem`) ; §10.5 (le composant notifie, le Subsystem calcule).
**Branche :** `tache/T003-preuves-score` (créée depuis `tache/J001-tache-de-sang`, décision D011).

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/Evidence/EvidenceTypes.h` — **créé** — les deux enums `EEvidenceType` (Sang, Empreinte, ObjetDeplace, Corps, Ouverture) et `EEvidenceState` (Active, Neutralisee, Masquee, Invalide). Fichier à part pour que le composant, le registre et plus tard l'inspection partagent les mêmes listes sans s'inclure les uns les autres.
- `Source/Nettoyeur/Evidence/EvidenceComponent.h` / `.cpp` — **créés** — `UEvidenceComponent` : les données d'**une** preuve, son enregistrement auprès du registre, et les fonctions qui la modifient.
- `Source/Nettoyeur/Evidence/EvidenceSubsystem.h` / `.cpp` — **créés** — `UEvidenceSubsystem` : le registre de toutes les preuves du monde, le calcul du score, l'affichage de debug, la catégorie de log `LogPreuves` et les six commandes console `Nettoyeur.*`.
- `doc/taches/T003-preuves-et-score.md` — modifié : statut « Prêt pour QA », section « À vérifier par qa ».
- `doc/notions.md` — modifié : 7 notions ajoutées, ligne `TArray` complétée.
- **Non modifiés** (volontairement) : `PreuveNettoyable.*` et `ComposantNettoyage.*` (branchés en T004), `Nettoyeur.Build.cs` (voir §3).

Pourquoi un sous-dossier `Evidence/` : le GDD §10.4 range le code par système (`Source/Nettoyeur/Evidence/`, `Interaction/`…). Les fichiers existants restent à la racine (les déplacer casserait des includes et n'est demandé par aucune fiche) ; les nouveaux systèmes commencent dans leur dossier.

### 2. Implémentation du code

#### 2.1 Vue d'ensemble : qui fait quoi
```
APreuveNettoyable, cube de test, futur corps...   (l'acteur : apparence, collision)
   └── UEvidenceComponent      (l'ÉTAT de la preuve : Type, Gravite, Intensite, Etat)
          │ BeginPlay  → Registre->EnregistrerPreuve(this)
          │ changement → Registre->NotifierChangementPreuve(this) + OnEvidenceChanged
          │ EndPlay    → Registre->DesenregistrerPreuve(this)
          ▼
   UEvidenceSubsystem (un par monde)  → RecalculerScore() → ScoreDetection → OnScoreChanged
```
C'est l'application directe du GDD §10.5 : « un composant de trace notifie le Subsystem lorsqu'il change ; le Subsystem calcule le score à partir du registre ; l'interface lit le résultat, elle ne calcule pas le score ». Le score est donc une [source unique de vérité, pilotée par événement](#notion-source-unique-evenement) : aucun Tick, aucun sondage ; il n'est recalculé que lorsqu'une preuve apparaît, change ou disparaît.

#### 2.2 `EvidenceTypes.h` — les deux enums
Même technique que `EInteractionType` (voir [UENUM](#notion-uenum)). Les noms C++ sont sans accent (`Neutralisee`), le texte de l'éditeur en a (`UMETA(DisplayName = "Neutralisée")`). Il n'y a **pas** d'état « Révélée » : le GDD §5.2 précise que c'est une propriété d'affichage (lampe UV), pas un état de la preuve.

| État | Numérateur (ce qui reste visible) | Dénominateur (total maximal) | Pourquoi |
|---|---|---|---|
| Active | Gravite × Intensite | Gravite | cas normal |
| Neutralisee | 0 | Gravite | la neutraliser doit **faire baisser** le score : elle reste dans le total |
| Masquee | 0 (**v1, provisoire**) | Gravite | GDD §5.5 exige une règle explicite ; elle pourra devenir une fraction quand l'inspection (T005+) existera |
| Invalide | 0 | 0 | donnée incohérente (debug) : on l'ignore complètement |

#### 2.3 `UEvidenceComponent`
**Propriétés** (catégorie **Preuve** dans le panneau Détails) : `Type`, `NomAffiche` ([FText](#notion-ftext-loctext), pour l'écran de résultat T005), `Gravite` (≥ 0), `Intensite` (0..1, 1 = intacte), `Etat`. Elles sont `EditAnywhere` pour régler la **valeur de départ** de chaque preuve, et `BlueprintReadOnly` : un Blueprint peut les lire mais doit passer par les fonctions pour les changer, sinon le registre ne serait pas prévenu. Le commentaire du `.h` le dit, comme pour `ProgressionNettoyage` de `APreuveNettoyable`.

**`BeginPlay`** ([notion](#notion-beginplay)) :
1. borne `Intensite` entre 0 et 1 et `Gravite` à 0 minimum. Les `ClampMin/ClampMax` ne s'appliquent qu'à la saisie dans l'éditeur ; un Blueprint ou du C++ peut écrire 3,5. On garantit ainsi le critère « une preuve neuve a une intensité entre 0 et 1 » ;
2. récupère le registre du monde et s'y enregistre :
```cpp
if (UWorld* Monde = GetWorld())
{
    if (UEvidenceSubsystem* Registre = Monde->GetSubsystem<UEvidenceSubsystem>())
    {
        Registre->EnregistrerPreuve(this);
    }
}
```
Les deux `if` protègent de tout plantage : pas de monde (objet modèle de la classe), ou pas de registre (monde de l'éditeur, voir `DoesSupportWorldType` §2.4).

**`EndPlay`** : l'inverse — `DesenregistrerPreuve(this)` puis `Super::EndPlay(...)`. *Ce que BeginPlay branche, EndPlay le débranche* (voir [EndPlay](#notion-adddynamic-endplay)). `EndPlay` est appelée quand l'acteur est **détruit** (`Destroy()`), à l'**arrêt de Play** et au changement de niveau : c'est ce qui remplit le critère « un acteur détruit est retiré du registre et le score se met à jour ».

**Les trois fonctions qui modifient la preuve** (toutes `BlueprintCallable`) :
- `ReduireIntensite(Quantite)` : l'**action de nettoyage**. Ne fait rien si la preuve n'est pas Active ou si `Quantite <= 0`. Retire la quantité, borne à 0 et, à 0, passe la preuve **Neutralisee** (GDD §5.2 : « neutralisée … après nettoyage complet » ; plan §11 étape 6 : « neutraliser à zéro »). C'est la fonction que T004 appellera depuis `Essuyer()`.
- `DefinirIntensite(Valeur)` : réglage **brut** (borné 0..1) qui ne touche **jamais** à l'état. Sert aux tests et à l'initialisation. Séparer les deux évite une règle cachée : si `DefinirIntensite(0)` neutralisait, on ne pourrait plus remettre la preuve à 0,5 pour un test sans aussi rétablir son état.
- `DefinirEtat(NouvelEtat)` : ex. `Masquee` quand on cachera le corps (T007).

Chacune ne prévient les autres **que si la valeur change vraiment** (`IsNearlyEqual` pour un `float`, `==` pour l'enum), puis appelle `NotifierChangement()` :
```cpp
OnEvidenceChanged.Broadcast(this);                       // apparence, son... (plus tard)
Registre->NotifierChangementPreuve(this);               // recalcul du score
```
`OnEvidenceChanged` est un [delegate dynamique multicast](#notion-delegate-dynamique-multicast) déclaré au-dessus de la classe avec `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEvidenceChanged, UEvidenceComponent*, Preuve)`. Personne ne l'écoute encore : il existe pour que l'apparence (matériau de la tache en T004, son, effet) puisse **suivre** l'état sans que le composant connaisse l'apparence — la séparation état / apparence du GDD §5.2 (dette n° 3). Le type `UEvidenceComponent*` est utilisé dans la macro **avant** la classe : d'où la [déclaration anticipée](#notion-declaration-anticipee) `class UEvidenceComponent;` juste au-dessus.

**`GetContributionScore()`** (`BlueprintPure`) : `Gravite × Intensite` si Active, sinon 0. **`GetContributionMaximale()`** : `Gravite`, sauf Invalide (0). Les deux règles du tableau §2.2 sont donc écrites **à un seul endroit**, dans le composant, avec leur commentaire ; le registre ne fait qu'additionner.

#### 2.4 `UEvidenceSubsystem`

<a id="notion-world-subsystem"></a>
> **Notion nouvelle — Subsystem et World Subsystem (`UWorldSubsystem`, `GetSubsystem`, `Initialize` / `Deinitialize`)**
> Un **Subsystem** est un objet qu'Unreal **crée et détruit tout seul**, en un seul exemplaire, en suivant la durée de vie d'autre chose. Il suffit d'écrire une classe qui dérive du bon type : aucun acteur à placer, aucun Blueprint, aucune ligne pour le créer. Il en existe plusieurs familles selon ce qu'ils suivent : `UEngineSubsystem` (tout le moteur), `UGameInstanceSubsystem` (toute la partie, survit aux changements de niveau), `ULocalPlayerSubsystem` (un joueur), et **`UWorldSubsystem`** : **un par monde**, créé quand le monde (le niveau en cours) s'initialise, détruit quand il se ferme.
> - On le récupère avec `GetWorld()->GetSubsystem<UEvidenceSubsystem>()` (renvoie `nullptr` s'il n'existe pas dans ce monde). En Blueprint : nœud **Get EvidenceSubsystem** (catégorie *Subsystems*), sans aucune référence à brancher.
> - `Initialize(Collection)` est appelée à sa création, `Deinitialize()` à sa destruction (toujours appeler `Super::`). Ce sont l'équivalent du constructeur « de jeu » et de l'`EndPlay` pour un Subsystem.
> - `DoesSupportWorldType(Type)` (redéfinie ici) choisit **dans quels mondes** il est créé. Dans l'éditeur il existe plusieurs mondes : le niveau ouvert dans l'éditeur (`EWorldType::Editor`), la copie lancée par Play (`PIE`, *Play In Editor*), le jeu empaqueté (`Game`), des aperçus (miniatures, éditeur de Blueprint). Ici : seulement `Game` et `PIE` — le registre n'a pas de sens quand on édite le niveau.
> - Pourquoi un World Subsystem pour les preuves : les preuves appartiennent au **niveau de la mission** ; au rechargement du niveau (recommencer, T005), l'ancien registre disparaît avec l'ancien monde et un neuf est créé, vide. Aucun risque de garder des preuves d'une partie précédente. C'est ce que le GDD §10.2 décrit (« registre des traces de la mission »).
> Doc : [Programming Subsystems](https://dev.epicgames.com/documentation/en-us/unreal-engine/programming-subsystems-in-unreal-engine). (Ajoutée à `doc/notions.md`.)

**Le registre** est un [TArray](#notion-tarray) de pointeurs **faibles** :
```cpp
TArray<TWeakObjectPtr<UEvidenceComponent>> Preuves;
```

<a id="notion-tweakobjectptr"></a>
> **Notion nouvelle — `TWeakObjectPtr<T>` (pointeur faible)**
> Un [TObjectPtr](#notion-tobjectptr) dans une `UPROPERTY` est une référence **forte** : tant qu'on le garde, le ramasse-miettes ne détruit pas l'objet. Un **`TWeakObjectPtr`** est une référence **faible** : il désigne l'objet **sans le garder en vie**, et il **sait** quand l'objet a été détruit.
> - `Pointeur.Get()` renvoie l'objet, ou `nullptr` s'il n'existe plus ; `Pointeur.IsValid()` répond vrai/faux.
> - On le crée depuis un pointeur normal : `TWeakObjectPtr<UEvidenceComponent>(Preuve)`.
> - Deux `TWeakObjectPtr` vers le même objet sont égaux (`==`), même si l'objet est en cours de destruction : c'est ce qui permet `Preuves.Remove(...)` dans `EndPlay`.
> Pourquoi ici : le registre **observe** les preuves, il ne les **possède** pas (c'est l'acteur qui possède son composant). Avec un pointeur fort, une preuve détruite resterait en mémoire tant que le registre la tient ; avec un pointeur brut (`UEvidenceComponent*`) non déclaré `UPROPERTY`, on garderait une adresse vers un objet détruit et le jeu planterait en la lisant. Le pointeur faible est la seule option sûre et sans fuite. Défense en profondeur : `EndPlay` retire déjà la preuve, mais si un composant disparaissait sans `EndPlay`, `Get()` rendrait simplement `nullptr` et `RecalculerScore` le retire avec `RemoveAll`.
> Doc : [Smart Pointers / Weak Object Pointers](https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-pointers-in-unreal-engine). (Ajoutée à `doc/notions.md`.)

Le tableau n'est **pas** une `UPROPERTY` : un `TWeakObjectPtr` n'a pas besoin du ramasse-miettes, et le registre n'a pas à être sauvegardé ni affiché.

Opérations utilisées sur le `TArray` (complément de la [notion TArray](#notion-tarray)) :
- `AddUnique(x)` : ajoute seulement si `x` n'y est pas déjà → une preuve ne peut pas compter deux fois ;
- `Remove(x)` : retire toutes les occurrences, renvoie le nombre retiré ;
- `RemoveAll(lambda)` : retire tous les éléments pour lesquels la [lambda](#notion-lambda) répond vrai (ici : pointeur devenu invalide) ;
- `Reserve(n)` : réserve la place de `n` éléments d'avance (évite des réallocations, pure optimisation) ;
- `IsValidIndex(i)` : vrai si `0 <= i < Num()` (utilisé par les commandes console avant `Liste[i]`).

**`EnregistrerPreuve`** : `AddUnique` puis `RecalculerScore()`. **`DesenregistrerPreuve`** : `Remove` puis recalcul, **sauf** si le monde se ferme (`Monde->bIsTearingDown`) : à l'arrêt de Play toutes les preuves partent une par une, inutile de recalculer et de diffuser un score à chaque fois. **`NotifierChangementPreuve`** : recalcule seulement si la preuve est enregistrée (une preuve modifiée avant son `BeginPlay` sera comptée à son enregistrement).

**`GetPreuves()`** (`BlueprintCallable`) renvoie un `TArray<UEvidenceComponent*>` des preuves encore valides, dans l'ordre d'enregistrement. C'est ce que liront l'écran de résultat (T005) et les commandes console. Elle est `const` : en Blueprint, une fonction `const` marquée `BlueprintCallable` devient automatiquement un **nœud pur** (sans broche d'exécution), ce qui convient à une lecture. À l'inverse, `LoguerEtat()` est aussi `const` mais **fait** quelque chose (écrire dans le log) : on force `BlueprintPure = false` pour qu'elle garde ses broches d'exécution.

#### 2.5 La formule du score (`RecalculerScore`)
GDD §5.5, formule simple de la v1 (sans facteur de visibilité) :

```
score = 100 × Σ GetContributionScore()     (gravité × intensité des preuves Actives)
            / Σ GetContributionMaximale()   (gravité de toutes les preuves sauf Invalides)
```
- Le **dénominateur** est le « total maximal » : ce que vaudrait le numérateur si toutes les preuves étaient intactes (intensité 1) et Actives. Le résultat est donc toujours entre 0 et 100 ; on le borne quand même avec `FMath::Clamp(…, 0, 100)` par sécurité.
- **Pas de division par zéro** : si le dénominateur est nul (aucune preuve, ou toutes de gravité 0, ou toutes Invalides), le score vaut **0** sans diviser. Le test utilise `UE_KINDA_SMALL_NUMBER` (0,0001) plutôt que `> 0` : avec des `float`, une somme « presque nulle » diviserait par un nombre minuscule et donnerait un résultat absurde.
- **Exemple chiffré** (valeurs du GDD §5.4) : sang gravité 2 à moitié nettoyé (intensité 0,5) + empreinte gravité 7 intacte → numérateur 2 × 0,5 + 7 × 1 = 8 ; dénominateur 2 + 7 = 9 ; score = 100 × 8 / 9 = **88,9 %**. On finit le sang (Neutralisée) → 100 × 7 / 9 = **77,8 %**. On neutralise aussi l'empreinte → 0 / 9 = **0 %**.
- **Pourquoi la gravité et pas « 1 par preuve »** : une empreinte (7) oubliée doit peser plus lourd qu'une petite tache (2). Pourquoi l'intensité : un nettoyage partiel réduit le score, mais pas à zéro (GDD §6, « nettoyage partiel détectable »).

Après le calcul : mise à jour de l'affichage, puis `OnScoreChanged.Broadcast(ScoreDetection)` **seulement si le score a changé** (`IsNearlyEqual`). Un passage de Neutralisée à Masquée, par exemple, ne change pas le score : l'affichage de debug est rafraîchi (l'état a changé) mais aucun abonné n'est dérangé.

#### 2.6 Affichage de debug à l'écran

<a id="notion-onscreen-debug"></a>
> **Notion nouvelle — `GEngine->AddOnScreenDebugMessage` (texte de debug à l'écran)**
> `GEngine` est le pointeur global vers le moteur (toujours tester qu'il n'est pas nul). `GEngine->AddOnScreenDebugMessage(Cle, Duree, Couleur, Texte)` écrit `Texte` en haut à gauche de la fenêtre de jeu pendant `Duree` secondes. La **clé** est importante : un nouveau message avec la **même clé** **remplace** l'ancien au lieu de s'empiler (avec la clé `-1`, chaque appel ajoute une ligne). `GEngine->RemoveOnScreenDebugMessage(Cle)` l'efface. C'est l'équivalent C++ du nœud Blueprint **Print String** (case *Print to Screen*). Ces messages n'apparaissent pas dans un jeu empaqueté en *Shipping*, et la commande console `DisableAllScreenMessages` les masque tous (`EnableAllScreenMessages` pour les rétablir). (Ajoutée à `doc/notions.md`.)

Ici : clé = `GetUniqueID()` du registre (un numéro unique par objet, donc une ligne par monde), durée 100 000 s (le message est remplacé à chaque changement, il n'a pas à expirer), couleur jaune. Le message n'est écrit que si `bAfficherDebug` est vrai (commande `Nettoyeur.AfficherScore 1` ou nœud Blueprint *Definir Affichage Debug*), et il est effacé dans `Deinitialize` pour ne pas rester à l'écran après l'arrêt de Play. Pas de Tick : le texte n'est réécrit qu'au recalcul du score — c'est le « booléen de debug » exigé par les règles du projet.

#### 2.7 Journal : la catégorie `LogPreuves`

<a id="notion-log-category"></a>
> **Notion nouvelle — Catégorie de log (`DECLARE_LOG_CATEGORY_EXTERN` / `DEFINE_LOG_CATEGORY`)**
> Jusqu'ici le code écrivait avec `UE_LOG(LogTemp, ...)` (voir [UE_LOG](#notion-ue-log-drawdebug)). `LogTemp` est une catégorie « fourre-tout ». Une catégorie **à soi** permet de **filtrer** l'Output Log (menu **Filtres → Catégories → LogPreuves**) et de régler sa verbosité séparément. Deux lignes :
> - dans le `.h` : `DECLARE_LOG_CATEGORY_EXTERN(LogPreuves, Log, All);` — **déclare** la catégorie (`Log` = niveau affiché par défaut, `All` = niveau maximal compilé) ; tout fichier qui inclut ce `.h` peut l'utiliser ;
> - dans **un seul** `.cpp` : `DEFINE_LOG_CATEGORY(LogPreuves);` — la **crée** (comme une variable globale : déclarée partout, définie une fois).
> Niveaux utilisés : `Display` (toujours affiché, gris clair), `Warning` (jaune), `Error` (rouge). Changer la verbosité en jeu : commande `Log LogPreuves Verbose`. (Ajoutée à `doc/notions.md`.)

#### 2.8 Commandes console de test

<a id="notion-commande-console"></a>
> **Notion nouvelle — Commande console C++ (`FAutoConsoleCommandWithWorldAndArgs`)**
> La **console** d'Unreal (touche `²` / `` ` `` en jeu, ou champ **Cmd** en bas de l'**Output Log**) exécute des commandes texte (`stat fps`, `slomo 0.5`…). On peut ajouter les siennes en C++ en créant un **objet global** :
> ```cpp
> FAutoConsoleCommandWithWorldAndArgs CommandeScore(
>     TEXT("Nettoyeur.Score"),                     // nom tapé dans la console
>     TEXT("Ecrit le score ..."),                   // aide (affichée par l'autocomplétion)
>     FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ExecuterScore)); // fonction appelée
> ```
> L'objet s'enregistre auprès du gestionnaire de console **dès le chargement du module** et se retire à sa destruction : rien d'autre à faire. La fonction appelée reçoit `const TArray<FString>& Args` (les mots tapés après le nom : `Nettoyeur.TestIntensite 0 0.5` → `Args[0] = "0"`, `Args[1] = "0.5"`) et `UWorld* Monde`, le monde dans lequel la commande a été tapée. `FConsoleCommandWithWorldAndArgsDelegate` est un delegate **non dynamique** (plus léger, invisible des Blueprints) ; `CreateStatic` le relie à une fonction libre (pas à un objet). Variantes : `FAutoConsoleCommand` (sans monde), `TAutoConsoleVariable` (une **variable** console, ex. `r.ScreenPercentage 50`).
> Alternative écartée : `UFUNCTION(Exec)` ne marche que sur certaines classes (PlayerController, CheatManager, GameMode, HUD…), pas sur un Subsystem ni un composant de preuve. (Ajoutée à `doc/notions.md`.)

Les six commandes (détail et exemples dans la fiche T003, section « À vérifier par qa ») :

| Commande | Rôle |
|---|---|
| `Nettoyeur.Score` | log du score + liste numérotée des preuves |
| `Nettoyeur.AfficherScore [0\|1]` | affichage à l'écran (sans argument : bascule) |
| `Nettoyeur.TestIntensite <preuve> <0..1>` | `DefinirIntensite` |
| `Nettoyeur.TestReduire <preuve> <quantité>` | `ReduireIntensite` (simule le nettoyage de T004) |
| `Nettoyeur.TestEtat <preuve> <Active\|Neutralisee\|Masquee\|Invalide>` | `DefinirEtat` |
| `Nettoyeur.TestDetruire <preuve>` | `Destroy()` de l'acteur porteur → teste `EndPlay` |

Détails d'implémentation :
- `<preuve>` est un **numéro** (celui affiché par `Nettoyeur.Score`, via `FString::IsNumeric` puis `FCString::Atoi`) ou un **nom** : nom de l'objet, nom affiché dans l'Organiseur (`GetActorNameOrLabel()`), ou `NomAffiche`, sans tenir compte des majuscules (`Equals(..., ESearchCase::IgnoreCase)`).
- **Trouver le bon monde** (`TrouverRegistre`) : tapée dans la fenêtre de jeu, la commande reçoit le monde PIE. Tapée dans l'Output Log de l'éditeur ou envoyée par MCP, elle peut recevoir le monde **de l'éditeur**, qui n'a pas de registre (§2.4). Dans ce cas, on parcourt `GEngine->GetWorldContexts()` (la liste de tous les mondes ouverts) et on prend le premier monde de jeu (`IsGameWorld()` = PIE ou Game). Sans Play : un avertissement « lancer Play » et rien d'autre.
- Après chaque commande de test, `LoguerEtat()` écrit le nouvel état : le testeur voit l'effet sans retaper `Nettoyeur.Score`.
- Toute erreur d'usage (argument manquant, nom inconnu, état inconnu) écrit un `Warning` explicatif et ne fait **rien** : aucune commande ne peut faire planter le jeu.
- Lire le nom d'une valeur d'enum (`"Neutralisee"`) et retrouver une valeur depuis un texte passe par la réflexion des enums : voir la notion ci-dessous.

<a id="notion-uenum-reflexion"></a>
> **Notion nouvelle — Réflexion des enums : `StaticEnum<T>()`, `GetNameStringByValue`, `NumEnums`, et petite fonction `template`**
> Pour un `UENUM`, UHT génère un objet `UEnum` qui décrit la liste : `StaticEnum<EEvidenceState>()` le renvoie. On peut alors convertir dans les deux sens :
> - valeur → texte : `Enum->GetNameStringByValue(static_cast<int64>(Valeur))` → `"Neutralisee"` (le nom C++, sans accent, pratique pour les logs ; le `DisplayName` avec accent sert à l'éditeur) ;
> - texte → valeur : on parcourt les entrées `0 .. NumEnums() - 2` avec `GetNameStringByIndex(i)` et `GetValueByIndex(i)`. Le `- 1` sur `NumEnums()` vient d'une entrée cachée `EEvidenceState_MAX` qu'UHT ajoute à la fin de chaque enum.
> `static_cast<int64>(Valeur)` convertit explicitement l'enum en nombre (un `enum class` ne se convertit jamais tout seul).
> Pour ne pas écrire deux fois la même fonction (une pour `EEvidenceType`, une pour `EEvidenceState`), `NomValeurEnum` est un **template** : `template <typename TEnum> FString NomValeurEnum(TEnum Valeur)`. `TEnum` est un « type à trous » ; le compilateur fabrique lui-même une version par type utilisé (`NomValeurEnum(Preuve->Type)` → version `EEvidenceType`). C'est le même mécanisme qui fait marcher `TArray<T>` ou `GetSubsystem<T>()`. (Ajoutée à `doc/notions.md`.)

<a id="notion-namespace-anonyme"></a>
> **Notion nouvelle — `namespace { ... }` anonyme et `#if !UE_BUILD_SHIPPING`**
> - Les fonctions d'aide du `.cpp` (`DecrirePreuve`, `TrouverRegistre`, `ExecuterScore`…) sont dans un **namespace anonyme** : `namespace { ... }`. Tout ce qui est dedans n'est visible **que dans ce fichier `.cpp`**. Utile parce qu'Unreal compile souvent plusieurs `.cpp` ensemble (*unity build*) : deux fichiers qui auraient chacun une fonction `TrouverRegistre` entreraient sinon en conflit. C'est la façon C++ de dire « fonction privée au fichier ».
> - `#if !UE_BUILD_SHIPPING ... #endif` : directive du **préprocesseur** (exécutée avant la compilation). Le code entre les deux n'est compilé que si la build n'est **pas** *Shipping* (la version finale distribuée). Les commandes de test n'existent donc ni dans le jeu final ni pour un joueur qui ouvrirait la console. En éditeur et en *Development*, elles sont là. (Ajoutée à `doc/notions.md`.)

### 3. Configuration
- `Nettoyeur.Build.cs` : **inchangé**. Vérification faite : aucun nouveau module n'est nécessaire (`Engine` contient les Subsystems, `Core` la console et les logs).
- **Includes et sous-dossier `Evidence/`** : avec `DefaultBuildSettings = V6` (fichier `NettoyeurEditor.Target.cs`), Unreal ajoute `Source/` aux chemins d'include du projet, mais **pas** `Source/Nettoyeur/` (vérifié dans `Intermediate/.../Nettoyeur.Shared.rsp` : seul `/I ".../Source"` y figure ; les `.gen.cpp` incluent `"Nettoyeur/PreuveNettoyable.h"`). Conséquences :
  - entre fichiers du même dossier, `#include "EvidenceComponent.h"` marche, car le compilateur cherche d'abord à côté du fichier qui inclut (c'est déjà ainsi que `ComposantNettoyage.cpp` inclut `"InteractionComponent.h"`) ;
  - depuis un fichier de la racine (ex. `PreuveNettoyable.cpp` en T004) : `#include "Evidence/EvidenceComponent.h"` (chemin relatif au fichier) ;
  - depuis n'importe où : `#include "Nettoyeur/Evidence/EvidenceComponent.h"` (relatif à `Source/`).
  Aucun `PublicIncludePaths` à ajouter.

### 4. Étapes dans l'éditeur (Unreal et/ou Blender)
Aucune pour le code. Pour **tester**, la fiche T003 (section « À vérifier par qa », §1) décrit comment poser deux cubes de test temporaires avec le composant **Evidence** dans `Lvl_FirstPerson`. On n'ajoute **pas** le composant à `BP_PreuveNettoyable` / `BP_TacheSang` : T004 le crée en C++ dans `APreuveNettoyable`, un composant ajouté à la main dans le Blueprint ferait doublon.

En Blueprint, une fois compilé, on dispose de : **Get EvidenceSubsystem** → *Get Score Detection*, *Get Preuves*, *Definir Affichage Debug*, *Loguer Etat*, *Bind Event to On Score Changed* ; sur un composant Evidence : *Reduire Intensite*, *Definir Intensite*, *Definir Etat*, *Get Contribution Score*, *Bind Event to On Evidence Changed*.

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
- Compilation : **non lancée**. L'éditeur était ouvert pendant la tâche (Live Coding bloque `Build.bat`), et l'ajout de classes, `UPROPERTY` et `UFUNCTION` impose de **fermer l'éditeur** puis de lancer `Build.bat` (commande de `CLAUDE.md` §7). Signatures relues dans les en-têtes du moteur 5.7 installé : `UWorldSubsystem::DoesSupportWorldType` (protégée, `const EWorldType::Type`), `UEngine::AddOnScreenDebugMessage(uint64, float, FColor, const FString&, ...)`, `RemoveOnScreenDebugMessage(uint64)`, `FAutoConsoleCommandWithWorldAndArgs(const TCHAR*, const TCHAR*, const FConsoleCommandWithWorldAndArgsDelegate&, uint32)`, `AActor::GetActorNameOrLabel()`, `UEnum::GetNameStringByIndex` (retire bien le préfixe `EEvidenceState::`), `UE_KINDA_SMALL_NUMBER` (l'ancien `KINDA_SMALL_NUMBER` peut être marqué obsolète et produire un avertissement).
- **Mise à jour orchestrateur (2026-12-08)** : éditeur fermé par le développeur, `Build.bat` lancé par l'orchestrateur → **Result: Succeeded**, 0 erreur, 0 avertissement (11 actions, 23 s). Tests faits par `qa` par MCP : tous les scores attendus obtenus (voir `doc/agents/qa.md`, QA T003).
- Tests : **non faits** par `gameplay-cpp` (pas de compilation possible). Procédure complète et valeurs attendues (0 preuve → 0 % ; 2 et 7 intactes → 100 % ; sang à 0,5 → 88,9 % ; sang neutralisé → 77,8 % ; destruction → registre mis à jour…) : fiche T003, « À vérifier par qa ».

### 6. Git
- Branche `tache/T003-preuves-score`. Pas de commit par `gameplay-cpp` : l'orchestrateur commite (`T003: ajouter le composant de preuve, le registre et le score de détection`).

### 7. Résultat et points ouverts
- Code écrit, compilé (Build.bat, 0 erreur / 0 avertissement) et **validé QA** le 2026-12-08 ; en attente du développeur.
- **À confirmer par l'orchestrateur (proposition pour `decisions.md`)** : règle v1 « Masquée = 0 au numérateur, gravité comptée au dénominateur » (provisoire) ; « Invalide = hors du total ».
- `ReduireIntensite` neutralise à 0, `DefinirIntensite` ne change jamais l'état : T004 doit passer par `ReduireIntensite` depuis `Essuyer()` et faire suivre l'apparence via `OnEvidenceChanged` (ou garder l'animation actuelle de J001).
- La dette n° 14 (progression par preuve → « mission terminée » à la première preuve) n'est **pas** corrigée ici : le score global existe désormais (`OnScoreChanged`), T004/T005 pourront s'y brancher à la place de la progression d'une preuve.
- Aucun asset à créer pour T003 ; rien à faire pour `editeur-contenu` hors des cubes de test temporaires.

---

## J001 — Animation de la progression du nettoyage — 2026-11-16

**Objectif :** à chaque essuyage (E), la preuve s'efface **visiblement et progressivement** (fondu animé ~0,4 s) au lieu de rester identique puis de disparaître d'un coup. La logique est en C++, l'effet visuel (des bords vers le centre) est fait par le matériau `M_TacheSang` (agent `rendu`).
**Étape du GDD :** §5.2 (séparer état et apparence), §5.3 « Sang statique », §6 (nettoyage partiel), plan étape 6 (diminuer l'intensité progressivement, neutraliser à zéro).
**Branche :** `tache/J001-tache-de-sang` (créée depuis `tache/T002-lancer-objet`).

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/PreuveNettoyable.h` — modifié :
  - 3 propriétés nouvelles, catégorie **Nettoyage | Apparence** : `NomParametreProgression` (FName, `Progression`), `DureeAnimationEssuyage` (0,4 s, min 0), `ProgressionAffichee` (lecture seule, non sauvegardée) ;
  - `BeginPlay()` et `Tick()` redéfinis ;
  - membres privés : `MateriauDynamique` (le MID), `VitesseAnimation`, fonction `AppliquerApparence()` ;
  - dette n° 15 (dernier reste dans ce fichier) : `ClampMin/ClampMax` retirés de `ProgressionNettoyage` (§2.6) ;
  - commentaire de classe : quel champ est l'état, lequel est l'apparence.
- `Source/Nettoyeur/PreuveNettoyable.cpp` — modifié : Tick possible mais éteint au départ ; `BeginPlay` crée le MID si le matériau a le paramètre ; `Essuyer()` lance l'animation ; `Tick` la fait avancer et masque la preuve à la fin.
- `ComposantNettoyage`, `WidgetInteraction`, `InteractionComponent` — **non modifiés** (lus : ils n'utilisent que `Essuyer()`, `ProgressionNettoyage` et le profil, qui gardent le même sens).
- `doc/agents/gameplay-cpp.md` (cette entrée), `doc/notions.md` (6 notions ajoutées).

### 2. Implémentation du code

#### 2.1 Principe : l'état change tout de suite, l'apparence suit
La preuve a maintenant **deux nombres** entre 0 (sale) et 1 (propre) :

| Champ | Rôle | Qui le lit | Quand il change |
|---|---|---|---|
| `ProgressionNettoyage` | **État** (la vérité du gameplay) | `EstNettoyee()`, `UComposantNettoyage` (delegate → barre), plus tard le score | **Immédiatement** à l'appui sur E (+0,25, plafonné à 1) — comme avant |
| `ProgressionAffichee` | **Apparence** (ce qu'on voit) | uniquement le matériau | Glisse vers `ProgressionNettoyage` en `DureeAnimationEssuyage` secondes |

C'est la séparation état / apparence du GDD §5.2 (dette n° 3 de T000) : le gameplay ne dépend jamais de l'animation. La barre de progression du prompt, alimentée par `OnProgressionNettoyageChanged` (qui diffuse `ProgressionNettoyage`), saute donc tout de suite à 25 %, 50 %… pendant que la tache s'efface en 0,4 s. On aurait pu faire l'inverse (n'augmenter l'état qu'à la fin de l'animation) : ce serait mélanger l'apparence et la règle, et un score calculé pendant ces 0,4 s serait faux.

#### 2.2 `BeginPlay` — un MID seulement si le matériau a le paramètre
```cpp
UMaterialInterface* MateriauSource = MeshPreuve ? MeshPreuve->GetMaterial(0) : nullptr;
if (!MateriauSource || NomParametreProgression.IsNone()) return;

TArray<FMaterialParameterInfo> InfosParametres;
TArray<FGuid> IdsParametres;
MateriauSource->GetAllScalarParameterInfo(InfosParametres, IdsParametres);

const bool bParametreTrouve = InfosParametres.ContainsByPredicate(
    [this](const FMaterialParameterInfo& Info) { return Info.Name == NomParametreProgression; });
if (!bParametreTrouve) return;

MateriauDynamique = MeshPreuve->CreateDynamicMaterialInstance(0, MateriauSource);
AppliquerApparence();
```
1. `GetMaterial(0)` = le matériau du **slot 0** du mesh, en tenant compte d'un matériau remplacé dans le Blueprint ou sur l'instance du niveau (*Détails → Matériaux → Élément 0*).
2. On **liste** les paramètres scalaires du matériau et on cherche celui qui s'appelle `NomParametreProgression` (lambda, notion ci-dessous). Pourquoi vérifier : le cube de test `BP_PreuveNettoyable` a un matériau sans `Progression`. Si on créait quand même un MID, il ne servirait à rien ; si on envoyait la valeur à un paramètre absent, rien ne se passerait, mais on animerait pour rien et on retarderait la disparition de 0,4 s sans rien montrer. Sans paramètre : **pas de MID, pas de message**, et `Essuyer()` prend le chemin « immédiat » (§2.3) — exactement le comportement d'avant.
3. `CreateDynamicMaterialInstance(0, MateriauSource)` crée la copie modifiable **et la pose sur le slot 0** à la place du matériau d'origine (un seul appel). Elle est gardée dans une `UPROPERTY(Transient)` ([Transient](#notion-transient)) pour que le ramasse-miettes ne la détruise pas.
4. `AppliquerApparence()` pousse la valeur de départ (0 en jeu normal) pour que l'aspect initial ne dépende pas de la valeur par défaut choisie dans le matériau.

<a id="notion-mid"></a>
> **Notion nouvelle — Material Instance Dynamic (MID) : `CreateDynamicMaterialInstance`, `SetScalarParameterValue`**
> Un matériau (`M_...`) est compilé dans l'éditeur ; une **instance de matériau** (`MI_...`, *Material Instance Constant*) en est une variante dont on change des **paramètres** dans l'éditeur, sans recompiler. Mais ces deux-là sont des **assets** partagés : on ne les modifie pas en jeu (toutes les taches changeraient en même temps). Pour changer un paramètre **pendant la partie**, sur **un seul objet**, on crée une **Material Instance Dynamic** : une copie légère, propre à ce mesh, qui n'existe qu'en mémoire.
> - `Mesh->CreateDynamicMaterialInstance(Slot, MateriauSource)` : crée le MID à partir de `MateriauSource` et le met sur le slot donné ; renvoie un `UMaterialInstanceDynamic*` (nul si le slot n'existe pas).
> - `MID->SetScalarParameterValue(TEXT("Progression"), 0.5f)` : change un **paramètre scalaire** (un seul nombre) ; il y a aussi `SetVectorParameterValue` (couleur) et `SetTextureParameterValue`.
> - Le nom doit être **exactement** celui du nœud paramètre du matériau (majuscules comprises). Un nom inexistant ne provoque **aucune erreur** : il ne se passe rien. D'où la vérification au `BeginPlay`.
> - Le **slot** (élément de matériau) : un mesh peut avoir plusieurs matériaux (ex. le bois et le métal d'une caisse), numérotés 0, 1, 2… dans *Détails → Matériaux*. Un mesh simple comme la tache n'en a qu'un : le slot 0.
> Équivalent Blueprint : nœuds *Create Dynamic Material Instance* et *Set Scalar Parameter Value*. (Ajoutée à `doc/notions.md`.)
> Doc : [Instanced Materials](https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-materials-in-unreal-engine), [UMaterialInstanceDynamic (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Materials/UMaterialInstanceDynamic).

<a id="notion-parametre-scalaire"></a>
> **Notion nouvelle — Paramètre scalaire de matériau (`GetAllScalarParameterInfo`)**
> Dans le graphe d'un matériau, un nœud **Scalar Parameter** (touche `S` + clic) est un nombre auquel on donne un **nom** et une valeur par défaut ; c'est la « poignée » que le C++ ou une instance peut tourner. Ici le matériau compare son masque d'effacement à `Progression` : un pixel reste visible tant que `Masque > Progression`. À 0 tout est visible, à 1 plus rien.
> `Materiau->GetAllScalarParameterInfo(Infos, Ids)` remplit deux tableaux avec tous les paramètres scalaires du matériau (`Infos[i].Name` = le nom). On s'en sert pour savoir **si** le paramètre existe avant de créer un MID. (Ajoutée à `doc/notions.md`.)

<a id="notion-lambda"></a>
> **Notion nouvelle — Lambda et `ContainsByPredicate`**
> Une **lambda** est une petite fonction sans nom écrite directement là où on en a besoin : `[this](const FMaterialParameterInfo& Info) { return Info.Name == NomParametreProgression; }`.
> - `[this]` (la **capture**) : ce que la lambda a le droit d'utiliser de l'extérieur ; ici `this`, pour lire `NomParametreProgression` de l'acteur.
> - `(const FMaterialParameterInfo& Info)` : ses paramètres, comme une fonction normale.
> - `{ return ...; }` : son corps.
> `TArray::ContainsByPredicate(Lambda)` appelle la lambda sur chaque élément et renvoie `true` dès qu'elle répond `true` (« le tableau contient-il un élément qui vérifie ceci ? »). C'est l'équivalent d'une boucle `for` avec `if` et `return true`, en une ligne. Même famille : `FindByPredicate` (renvoie un pointeur vers l'élément), `RemoveAll`. (Ajoutée à `doc/notions.md`.)

#### 2.3 `Essuyer()` — l'état d'abord, puis animation ou immédiat
```cpp
if (EstNettoyee()) return;                                    // inchangé
ProgressionNettoyage = FMath::Clamp(ProgressionNettoyage + ProgressionParEssuyage, 0.f, 1.f); // inchangé

if (!MateriauDynamique || DureeAnimationEssuyage <= 0.f)      // rien à animer
{
    ProgressionAffichee = ProgressionNettoyage;
    AppliquerApparence();
    MettreAJourEtatNettoyage();                               // masque tout de suite à 1.0, comme avant
    return;
}
VitesseAnimation = (ProgressionNettoyage - ProgressionAffichee) / DureeAnimationEssuyage;
SetActorTickEnabled(true);
```
- Les deux premières lignes sont **identiques** à avant : +0,25 par appui, plafonné à 1, et un appui sur une preuve déjà nettoyée ne fait rien.
- **Chemin immédiat** (cube de test, ou `DureeAnimationEssuyage = 0`) : on fait exactement ce que faisait l'ancien code.
- **Chemin animé** : on calcule une vitesse (en « progression par seconde ») qui comble l'**écart restant** en `DureeAnimationEssuyage`. Exemple : affiché 0, cible 0,25, durée 0,4 s → 0,625 par seconde. Si on rappuie **pendant** une animation (affiché 0,15, nouvelle cible 0,5), la vitesse est recalculée sur l'écart 0,35 : l'animation repart et se termine 0,4 s après le **dernier** appui, sans saut.
- On allume le Tick (notion ci-dessous) ; c'est lui qui fera avancer l'affichage.

#### 2.4 `Tick` — vitesse constante, puis extinction
```cpp
ProgressionAffichee = FMath::FInterpConstantTo(ProgressionAffichee, ProgressionNettoyage, DeltaSeconds, VitesseAnimation);
if (!FMath::IsNearlyEqual(ProgressionAffichee, ProgressionNettoyage))
{
    AppliquerApparence();                         // animation en cours
    return;
}
ProgressionAffichee = ProgressionNettoyage;       // valeur exacte (pas 0,99999)
AppliquerApparence();
SetActorTickEnabled(false);
MettreAJourEtatNettoyage();                       // masque + coupe la collision si 1.0
```
`IsNearlyEqual` + recopie de la cible : `Actuel + (Cible − Actuel)` en nombres à virgule peut différer de `Cible` d'un chouïa ; on recopie la valeur exacte pour que le matériau reçoive bien 1,0 et non 0,9999999.

**Pourquoi une vitesse constante et pas un « ease out » (`FInterpTo`) ?** [`FInterpTo`](#notion-vinterpto) parcourt une fraction de l'écart **restant** : il ralentit sans fin et n'atteint jamais vraiment la cible. Il faudrait un seuil arbitraire pour décider « c'est fini », et la durée réelle dépendrait de ce seuil et de la vitesse, pas de `DureeAnimationEssuyage`. Avec `FInterpConstantTo`, l'animation dure **exactement** la durée réglée et se termine **exactement** sur la cible : on sait donc précisément quand masquer la preuve et éteindre le Tick. La douceur visuelle vient du matériau (bande assombrie au bord de l'effacement, bord bruité), pas de la courbe de vitesse. Si un ease est voulu plus tard, il suffira de mémoriser la valeur de départ et le temps écoulé et d'utiliser `FMath::InterpEaseOut` : la structure (Tick allumé à la demande, fin exacte) reste la même.

<a id="notion-finterpconstantto"></a>
> **Notion nouvelle — `FMath::FInterpConstantTo` (interpolation à vitesse constante)**
> `FInterpConstantTo(Actuel, Cible, DeltaTime, Vitesse)` avance `Actuel` vers `Cible` d'au plus `Vitesse × DeltaTime` par image, **sans dépasser** la cible, et renvoie exactement `Cible` quand on y est. Différence avec [`FInterpTo`](#notion-vinterpto) : `FInterpTo` fait un pas **proportionnel à l'écart restant** (rapide puis de plus en plus lent, n'arrive jamais tout à fait) ; `FInterpConstantTo` fait des pas **égaux** (mouvement régulier, arrive en un temps connu = écart ÷ vitesse). Exemple : de 0 vers 0,25 à 0,625/s, à 60 FPS : 0,0104 par image, 0,25 atteint en 24 images = 0,4 s. ⚠️ Avec `Vitesse <= 0` la valeur **ne bouge plus** (contrairement à `FInterpTo` qui saute à la cible) : c'est pourquoi `Essuyer()` prend le chemin immédiat quand la durée vaut 0, au lieu de diviser par zéro. (Ajoutée à `doc/notions.md`.)

<a id="notion-tick-a-la-demande"></a>
> **Notion nouvelle — Tick allumé à la demande (`bStartWithTickEnabled`, `SetActorTickEnabled`)**
> La règle du projet est « pas de Tick si un événement suffit » ([Tick](#notion-tick)). Une animation de 0,4 s a pourtant besoin d'une mise à jour à chaque image. La solution : un Tick qui **existe** mais qui est **éteint** la plupart du temps.
> - Dans le constructeur : `PrimaryActorTick.bCanEverTick = true` (« cet acteur *peut* tiquer » : le moteur l'inscrit dans la liste des Ticks ; à `false`, on ne pourra jamais l'allumer) et `PrimaryActorTick.bStartWithTickEnabled = false` (« mais il démarre éteint »).
> - En jeu : `SetActorTickEnabled(true)` quand l'animation commence, `SetActorTickEnabled(false)` dès qu'elle est finie. Éteint, un Tick ne coûte rien.
> Résultat : une preuve au repos ne tique **jamais** ; elle tique au plus 0,4 s après chaque essuyage. Dans un Blueprint enfant, *Class Defaults → Acteur (Actor) → Tick → Start with Tick Enabled* montre ce réglage (décoché ici, à ne pas cocher). Équivalent Blueprint : nœud *Set Actor Tick Enabled*. (Ajoutée à `doc/notions.md`.)

#### 2.5 Fin du dernier essuyage : masquage à la fin de l'animation
`MettreAJourEtatNettoyage()` est inchangée (`SetActorHiddenInGame(true)` + `SetActorEnableCollision(false)` si `EstNettoyee()`), mais elle est maintenant appelée :
- tout de suite dans le chemin immédiat (cube, durée 0) → **comme avant** ;
- **à la fin de l'animation** dans le chemin animé → la tache finit de s'effacer avant de disparaître (sinon le 4e essuyage couperait le fondu au milieu).

**Choix : la collision reste active pendant les 0,4 s du dernier fondu** (la fiche demande « masquage + collision coupée à la fin »). Conséquences, vérifiées en lisant les autres fichiers :
- la visée (sweep de `UInteractionComponent`) touche encore la preuve pendant 0,4 s : le prompt « E : Nettoyer » + barre (à 100 %) reste affiché, puis disparaît quand la collision est coupée ;
- un **5e appui** pendant ces 0,4 s : `UComposantNettoyage::TenterNettoyage()` → `Essuyer()` sort tout de suite, car `EstNettoyee()` est **déjà vrai** (l'état est passé à 1 au 4e appui) ; l'état ne change pas, l'animation n'est pas relancée. Le composant rediffuse simplement `OnProgressionNettoyageChanged(1.0)`, la même valeur qu'au 4e appui : la barre ne bouge pas. Sans conséquence, et `ComposantNettoyage` est hors périmètre ;
- l'alternative (couper la collision au 4e appui, masquer à la fin) ferait disparaître le prompt tout de suite ; elle est possible en déplaçant `SetActorEnableCollision(false)` dans `Essuyer()`, si l'orchestrateur la préfère après le test.

#### 2.6 Dette n° 15 — `ClampMin/ClampMax` sur `ProgressionNettoyage`
`ProgressionNettoyage` est `VisibleAnywhere` (affiché, **non modifiable** dans les Détails) : un `ClampMin/ClampMax` n'y servait à rien (il ne borne que la saisie dans les Détails). Le vrai garde-fou est le `FMath::Clamp` de `Essuyer()`, inchangé. Retirer une `meta` ne change ni la valeur, ni la sauvegarde des Blueprints : **sans risque**. La dette n° 15 de `PreuveNettoyable.h` est soldée (reste ailleurs : les includes du `.h` du personnage).

#### 2.7 Petits spécificateurs nouveaux
<a id="notion-visibleinstanceonly-units"></a>
> **Notion nouvelle — `VisibleInstanceOnly`, `UIMax`, `Units`**
> - `VisibleInstanceOnly` : la propriété est affichée (lecture seule) dans les Détails d'une **instance** placée dans le niveau, mais pas dans les *Class Defaults* du Blueprint. Logique pour `ProgressionAffichee` : c'est une valeur de partie, qui n'a pas de sens comme « valeur de départ ». En jeu (**Play**, puis sélection de la preuve dans l'Organiseur), tu la vois évoluer. (`EditAnywhere` = modifiable partout, `VisibleAnywhere` = visible partout.)
> - `UIMax = "2.0"` : borne seulement le **curseur** quand on glisse la valeur à la souris ; on peut taper plus. `ClampMax` bloquerait vraiment.
> - `Units = "s"` : affiche l'unité (« 0.4 s ») dans les Détails. Purement visuel.
> (Ajoutée à `doc/notions.md`.)

### 3. Configuration
Aucune (`Nettoyeur.Build.cs` non modifié : les matériaux dynamiques sont dans le module `Engine`, déjà en dépendance).

### 4. Étapes dans l'éditeur — contrat pour `rendu` et `editeur-contenu`
Je n'ai touché à aucun asset. Pour que l'animation fonctionne, le matériau et le Blueprint doivent respecter :

1. **Nom du paramètre** : un nœud **Scalar Parameter** nommé exactement **`Progression`** (P majuscule, sans accent, sans espace) dans `M_TacheSang`. Autre nom possible, mais alors il faut le recopier dans `BP_TacheSang` → **Class Defaults** → **Détails** → **Nettoyage | Apparence** → `Nom Parametre Progression`.
2. **Plage** : **0 = sale** (tache entière visible), **1 = propre** (plus aucun pixel visible). Valeur par défaut du paramètre : **0** (le C++ la remplace au `BeginPlay`, mais c'est ce que tu verras dans l'éditeur hors jeu). À 1, le matériau doit vraiment tout masquer (prévoir que `Masque > 1` n'est jamais vrai, ou une petite marge), sinon on verrait un « pop » au masquage final.
3. **Slot 0** : le matériau (ou `MI_TacheSang`, instance de `M_TacheSang`) doit être sur l'**Élément 0** du mesh `MeshPreuve` (*Détails → Matériaux → Élément 0*). Le paramètre doit être déclaré dans le matériau parent : une instance hérite de ses paramètres, c'est bien `MI_TacheSang` qu'on pose. Les autres slots ne sont pas animés.
4. **Durée** : `Duree Animation Essuyage` (0,4 s par défaut) se règle dans la même catégorie ; **0** = pas d'animation (disparition immédiate comme le cube).
5. **Ne pas cocher** *Start with Tick Enabled* dans *Class Defaults → Actor → Tick* de `BP_TacheSang` (inutile : le C++ l'allume quand il faut ; coché, la preuve tiquerait dès le départ pour rien jusqu'au premier essuyage).
6. **Collision** : inchangée par le code ; le mesh doit bloquer le canal *Visibility* pour être visé (cf. fiche). Comme la tache est très plate (≤ 3 mm), une collision simple un peu plus épaisse que le mesh facilite la visée (à voir avec `editeur-contenu`).
7. `BP_PreuveNettoyable` (cube) : **rien à faire** ; son matériau n'a pas `Progression`, il se comporte comme avant.

### 5. Compilation et tests
- **Compilation : faite par l'orchestrateur le 2026-11-16** (éditeur fermé, Build.bat depuis PowerShell, commande de `CLAUDE.md` §7) : `Result: Succeeded`, 0 erreur ; confirmée par `qa` (UHT en `-WarningsAsErrors`, 0 avertissement). Pendant ma tâche l'éditeur était ouvert ; je n'ai fermé ni tué aucun processus.
- Vérifications faites sans compiler, dans les en-têtes du moteur 5.7 : `UMaterialInterface::GetAllScalarParameterInfo(TArray<FMaterialParameterInfo>&, TArray<FGuid>&) const` (`Engine/Source/Runtime/Engine/Public/Materials/MaterialInterface.h`) ; `UPrimitiveComponent::CreateDynamicMaterialInstance(int32, UMaterialInterface*, FName)` (`Classes/Components/PrimitiveComponent.h`) ; `FMath::FInterpConstantTo` (`Core/Public/Math/UnrealMathUtility.h`, qui ne bouge pas si la vitesse est ≤ 0 — d'où le chemin immédiat). Fichiers en UTF-8 sans BOM, fins de ligne CRLF.
- **Tests en jeu : non réalisés.** À faire par `qa` après compilation :
  1. **Cube** `BP_PreuveNettoyable` : 4 × E → disparition **immédiate** au 4e, plus de prompt ; un 5e E ne fait rien. Aucun nouveau message dans l'Output Log.
  2. **Tache** `BP_TacheSang` (matériau avec `Progression`) : chaque E → la barre saute tout de suite à 25/50/75 % et la tache s'efface en ~0,4 s ; au 4e, la barre est à 100 %, la tache finit de s'effacer puis disparaît, le prompt disparaît ~0,4 s après l'appui, la visée passe à travers.
  3. Appuis rapides (E, E en 0,2 s) : pas de saut visuel, l'effacement va jusqu'à 50 % en ~0,4 s après le 2e appui.
  4. 5e E pendant le dernier fondu : rien ne change (état reste 1, pas de relance).
  5. `Duree Animation Essuyage = 0` sur une tache : comportement immédiat, la tache s'efface par paliers sans fondu.
  6. En jeu, sélectionner la tache dans l'Organiseur : `Progression Affichee` suit l'animation ; le Tick n'est actif que pendant les fondus (console `stat game` ou point d'arrêt, facultatif).

### 6. Git
- Branche `tache/J001-tache-de-sang`. **Aucun commit** de ma part (consigne de l'orchestrateur). Message proposé : `J001: animer la progression du nettoyage par un parametre de materiau (MID)`.

### 7. Résultat et points ouverts
- Code écrit, **non compilé**, **non testé**.
- Comportement sans paramètre dans le matériau : **identique** à avant (même code exécuté).
- Choix à valider : collision gardée pendant le dernier fondu (prompt visible 0,4 s de plus, 5e appui sans effet) ; vitesse constante plutôt qu'un ease (fin exacte).
- Dette n° 15 : reste dans `PreuveNettoyable.h` **soldé** (proposition pour `00_etat-projet.md` : ne laisser que « includes du `.h` du personnage »).
- Hors périmètre, remarqué : `UComposantNettoyage` rediffuse la progression même quand `Essuyer()` n'a rien changé (5e appui). Inoffensif aujourd'hui ; à revoir quand le composant de preuve (T003/T004) émettra lui-même ses événements (dette n° 14).
- Si un même `MI_TacheSang` est posé sur plusieurs taches, chacune crée **son** MID : elles s'effacent indépendamment (c'est voulu).

---

## T002 — Lancer un objet tenu (code) — 2026-11-16

**Objectif :** pouvoir lancer un objet saisi avec Grab, vers l'avant de la caméra, avec une force limitée et prévisible ; rendre Grab / Pull réellement testables (dette n° 8, 9) et solder la dette triviale du même fichier (n° 10, 11, 12).
**Étape du GDD :** §11 étape 3 (« Ajouter le lancer avec une impulsion limitée »), §6.2 (« Lancer : impulsion limitée et prévisible »).
**Branche :** `tache/T002-lancer-objet`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/InteractionComponent.h` — modifié :
  - 2 réglages nouveaux, catégorie *Interaction | Lancer* : `LaunchImpulse` (15000, min 0) et `MaxLaunchSpeed` (1500 cm/s, 0 à 5000) ;
  - nouvelle `UFUNCTION(BlueprintCallable) void Launch()` ;
  - nouveau membre privé `CurrentFocusComponent` (composant précis visé, dette n° 8) ;
  - nouvelle fonction privée `static bool ActorAllows(const AActor*, EInteractionType)` ;
  - commentaires de `SetPhysicsHandle`, `bIsGrabbing`, `GetFocusPrimitive` mis à jour.
- `Source/Nettoyeur/InteractionComponent.cpp` — modifié : `Launch()` ; secours du Physics Handle au `BeginPlay` (n° 12) ; `UpdateFocus` mémorise le composant touché et `GetFocusPrimitive` le préfère à la racine (n° 8) ; recherche du sol de Pull qui traverse les objets physiques (n° 9), un seul lissage (n° 10), hauteur de pose calculée depuis l'origine du composant (n° 11) ; `CanFocusPerform` passe par `ActorAllows` (même résultat).
- `PersonnageNettoyeur.h/.cpp` — **non modifiés** : la dette n° 12 se règle entièrement dans le composant (§2.6).
- `doc/agents/gameplay-cpp.md` (cette entrée), `doc/notions.md` (6 notions ajoutées), `doc/taches/T002-lancer-objet.md` (statut).

### 2. Implémentation du code

#### 2.1 `Launch()` — déroulé
```cpp
void UInteractionComponent::Launch()
{
    if (!IsHoldingObject() || !bIsGrabbing) return;              // rien tenu, ou Pull
    UPrimitiveComponent* HeldComponent = PhysicsHandle->GrabbedComponent;
    if (!HeldComponent || !ActorAllows(HeldComponent->GetOwner(), EInteractionType::Launch))
        return;                                                   // pas de Launch : reste tenu
    GetViewPoint(ViewLocation, ViewRotation);
    const FVector LaunchDirection = ViewRotation.Vector();
    ReleaseGrab();                                                // OnHoldChanged(false)
    const float Mass = HeldComponent->GetMass();
    const float LaunchSpeed = Mass > KINDA_SMALL_NUMBER
        ? FMath::Min(LaunchImpulse / Mass, MaxLaunchSpeed) : MaxLaunchSpeed;
    HeldComponent->SetUseCCD(true);
    HeldComponent->AddImpulse(LaunchDirection * LaunchSpeed, NAME_None, true);
}
```
Points importants, dans l'ordre :
1. **Trois cas sans effet**, qui sortent tout de suite sans message ni erreur : rien n'est tenu (`IsHoldingObject()` faux — ça couvre aussi l'absence de Physics Handle) ; l'objet est tenu en **Pull** (`bIsGrabbing` faux) ; le profil de l'objet n'a pas *Lancer*. Le booléen `bIsGrabbing` existait déjà et distingue exactement Grab et Pull : **aucun nouveau booléen**, donc `IsHoldingObject()` et `OnHoldChanged` restent la seule vérité sur « je tiens quelque chose » (le prompt `UWidgetInteraction` en dépend).
2. **Profil sans *Lancer* → l'objet reste tenu** (choix). L'autre option de la fiche était « seulement relâché ». J'ai pris « rien » : une touche « Lancer » qui *lâche* parfois l'objet, alors que le prompt est masqué pendant la tenue (le joueur ne voit pas ce que l'objet accepte), serait une surprise ; relâcher reste le rôle de `ReleaseGrab` (relâcher le clic gauche).
3. **On lit le profil de l'objet tenu**, pas celui de la cible visée (`CanFocusPerform`). Pendant un Grab la visée regarde en général l'objet tenu, mais pas toujours (un autre objet peut passer devant le rayon). C'est pour ce cas que `ActorAllows` (§2.2) existe. Comme demandé par la fiche, **aucune nouvelle trace** : la direction vient de `GetViewPoint` (déjà utilisé par la visée et Grab).
4. **La direction est lue avant de relâcher**, puis on relâche par le **chemin normal** `ReleaseGrab()` : il appelle `PhysicsHandle->ReleaseComponent()`, remet `bIsGrabbing` à faux et diffuse `OnHoldChanged(false)` ⇒ le prompt réapparaît exactement comme après un simple relâchement. On garde un pointeur local `HeldComponent` parce que `ReleaseComponent()` remet `GrabbedComponent` à `nullptr`.
5. **Vitesse de départ** = impulsion ÷ masse, plafonnée (§2.3), puis **CCD** (§2.4), puis `AddImpulse` (notion ci-dessous).
6. La vitesse que l'objet avait déjà en suivant la caméra **s'ajoute** à celle du lancer (c'est ce que fait une impulsion : elle *ajoute* une vitesse). En pratique elle est faible (l'objet est presque immobile devant la caméra) ; si tu lances en te retournant vite, le lancer part un peu « de côté », comme dans la réalité.

<a id="notion-impulsion-addimpulse"></a>
> **Notion nouvelle — Impulsion, masse et `AddImpulse`**
> Pour mettre en mouvement un objet **simulé**, on ne change pas sa position : on lui donne de la vitesse. Deux façons : une **force** (`AddForce`), qui agit un peu à chaque image tant qu'on l'applique (un moteur, le vent), et une **impulsion** (`AddImpulse`), un « coup » instantané, appliqué une seule fois (un lancer, un choc). Physiquement, impulsion = masse × changement de vitesse ; donc **à impulsion égale, un objet deux fois plus lourd part deux fois moins vite**. Unités Unreal : masse en kg, vitesse en cm/s, impulsion en kg·cm/s.
> `Composant->AddImpulse(Vecteur, NomOs, bVelChange)` :
> - `Vecteur` : direction × intensité ;
> - `NomOs` : `NAME_None` pour un mesh simple (un nom d'os pour un squelette, ex. un ragdoll) ;
> - `bVelChange` : **faux** (défaut) = `Vecteur` est une vraie impulsion, la masse est prise en compte par le moteur ; **vrai** = `Vecteur` est directement le **changement de vitesse** voulu, la masse est ignorée.
> L'objet doit simuler la physique, sinon rien ne se passe. `GetMass()` renvoie la masse calculée du corps (kg ; 0 s'il n'y a pas de corps physique). Équivalent Blueprint : nœud *Add Impulse* (case *Vel Change*). (Ajoutée à `doc/notions.md`.)
> Doc : [UPrimitiveComponent::AddImpulse (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Components/UPrimitiveComponent/AddImpulse).

#### 2.2 `ActorAllows` — une seule façon de lire un profil
`CanFocusPerform` contenait la lecture du profil (« l'acteur a-t-il un `UInteractionProfileComponent` qui autorise X ? ») appliquée à la cible visée. `Launch` a besoin de la **même** question sur un autre acteur. Plutôt que recopier ces lignes, je les ai sorties dans une fonction privée `static bool ActorAllows(const AActor* Actor, EInteractionType Interaction)` ; `CanFocusPerform` devient `return ActorAllows(CurrentFocus, Interaction);` — résultat identique (faux si pas d'acteur ou pas de profil). Elle n'est pas une `UFUNCTION` : aucun Blueprint n'en a besoin aujourd'hui.

<a id="notion-static-membre"></a>
> **Notion nouvelle — Fonction membre `static`**
> Une fonction déclarée `static` dans une classe **n'a pas d'objet `this`** : elle ne lit aucune variable membre, elle ne travaille que sur ses paramètres. On l'appelle comme une fonction ordinaire depuis la classe (`ActorAllows(Acteur, Type)`) ou de l'extérieur avec le nom de la classe (`UInteractionComponent::ActorAllows(...)`, si elle était publique). Intérêt : la signature dit d'elle-même « je ne dépends pas de l'état du composant », et le mot `static` n'apparaît que dans le `.h` (pas dans la définition du `.cpp`). En Unreal on en croise beaucoup : `UGameplayStatics::GetPlayerController(...)`, `FMath::Min(...)`. (Ajoutée à `doc/notions.md`.)

#### 2.3 Impulsion dépendante de la masse, avec plafond — pourquoi
La fiche demande une « force réglable (`LaunchImpulse`), indépendante ou non de la masse, et plafonnée ». J'ai choisi **dépendante de la masse + plafond de vitesse** :
```cpp
const float LaunchSpeed = Mass > KINDA_SMALL_NUMBER
    ? FMath::Min(LaunchImpulse / Mass, MaxLaunchSpeed)
    : MaxLaunchSpeed;
HeldComponent->AddImpulse(LaunchDirection * LaunchSpeed, NAME_None, /*bVelChange*/ true);
```
- **Dépendante de la masse** (vitesse = `LaunchImpulse / masse`) : un seau part loin, une caisse lourde tombe presque devant toi. C'est ce que le joueur attend intuitivement et c'est ce qui rend le lancer « prévisible » (GDD §6.2) : *plus c'est lourd, moins ça va loin*, sans surprise. En mode « indépendant de la masse », un frigo partirait aussi vite qu'une tasse.
- **Plafond `MaxLaunchSpeed`** : sans lui, un objet très léger (0,5 kg) partirait à 30 000 cm/s (300 m/s, une balle de fusil). Le plafond garantit qu'**aucun** objet ne dépasse 1500 cm/s (15 m/s, un bon lancer à la main), et c'est aussi la première protection contre le passage à travers les murs (§2.4). Avec les valeurs par défaut, tout objet de moins de 10 kg (15000 ÷ 1500) part au plafond ; au-delà, la vitesse diminue avec la masse (20 kg → 750 cm/s, 50 kg → 300 cm/s).
- **Pourquoi calculer la vitesse moi-même et passer `bVelChange = true`** : pour pouvoir **plafonner la vitesse**, il faut la connaître ; on divise donc par la masse soi-même, on plafonne, puis on donne au moteur un changement de vitesse « tout fait ». Passer `LaunchImpulse` avec `bVelChange = false` aurait le même effet sans plafond possible.
- **Masse nulle** (`GetMass()` ≈ 0, corps sans physique — ne devrait pas arriver puisqu'on vient de le tenir avec le Physics Handle) : on prend `MaxLaunchSpeed` plutôt que de diviser par zéro. `KINDA_SMALL_NUMBER` est une constante du moteur (0,0001) qui sert de « presque zéro » pour comparer des nombres à virgule.
- `LaunchImpulse` et `MaxLaunchSpeed` sont `EditAnywhere` : réglables sur le composant **InteractionComponent** de `BP_FirstPersonCharacter`, sans recompiler (§4).

#### 2.4 Ne pas traverser les murs : CCD activée au lancer
Le moteur physique avance par **pas** (environ une fois par image). Entre deux pas, un objet rapide se « téléporte » : à 1500 cm/s et 60 images/s, il saute 25 cm d'un coup. Si le mur fait moins que ces 25 cm (plus l'épaisseur de l'objet), l'objet peut se retrouver **de l'autre côté** sans qu'aucune collision n'ait été vue : c'est l'**effet tunnel**.

Deux protections possibles : (a) le **plafond de vitesse** seul (il réduit le saut par pas mais ne le supprime pas : petit objet + mur fin + image lente = tunnel possible) ; (b) la **CCD**. J'ai gardé le plafond (demandé par la fiche, utile pour le gameplay) **et** ajouté la CCD, parce qu'elle tient en **une ligne** (`HeldComponent->SetUseCCD(true);`), qu'elle **garantit** le critère « ne traverse pas les murs à force maximale » quelle que soit l'épaisseur du mur, et qu'elle ne dépend d'aucun réglage d'asset (rien à cocher sur chaque objet lançable, donc rien à oublier). La CCD n'est activée que sur un objet **effectivement lancé** et le reste ensuite (pas de minuterie pour la couper : code plus simple) ; son coût est négligeable pour quelques objets.

<a id="notion-ccd"></a>
> **Notion nouvelle — CCD (Continuous Collision Detection, détection de collision continue)**
> Par défaut, la physique vérifie les collisions **à la position** de chaque objet à chaque pas de simulation (détection *discrète*). Un objet rapide et fin peut ainsi passer d'un côté à l'autre d'un mur entre deux pas sans jamais être « dans » le mur : il le traverse (*tunneling*). Avec la **CCD**, le moteur vérifie aussi le **trajet** entre l'ancienne et la nouvelle position, et arrête l'objet au premier contact. Elle coûte un peu plus de calcul, d'où le fait qu'elle soit désactivée par défaut et réservée aux objets rapides (projectiles, objets lancés).
> Deux façons de l'activer : en C++ `Composant->SetUseCCD(true)` ; dans l'éditeur, sur le composant (mesh) → **Détails (Details)** → **Physique (Physics)** → déplier les options avancées (petite flèche) → **Utiliser CCD (Use CCD)**. (Ajoutée à `doc/notions.md`.)
> Doc : [Physics Bodies Reference — Use CCD](https://dev.epicgames.com/documentation/en-us/unreal-engine/physics-bodies-reference-for-unreal-engine).

Cas particulier : si tu tiens l'objet **collé à un mur** (tu es à moins de 150 cm du mur), le Physics Handle l'a déjà arrêté contre le mur ; le lancer le pousse contre le mur, il rebondit et tombe. C'est le test du critère « mur proche ».

#### 2.5 Dette n° 8 — saisir le composant touché, pas la racine
Avant, `GetFocusPrimitive()` renvoyait **toujours le composant racine** de l'acteur visé. Pour un Blueprint dont la racine n'est pas le mesh physique (`BP_ObjetGrab_Test1` : racine *Geometry Collection* vide, mesh en enfant), Pull et Grab sortaient sans rien faire, même avec le bon profil.

Maintenant :
- `UpdateFocus` garde aussi le composant touché par le sweep : `CurrentFocusComponent = bHit ? Hit.GetComponent() : nullptr;` (rangé **avant** `SetCurrentFocus`, pour que les abonnés de `OnFocusChanged` voient un état cohérent). C'est un `UPROPERTY()` `TObjectPtr` (voir [TObjectPtr](#notion-tobjectptr)) : si le composant est détruit, le ramasse-miettes le sait.
- `GetFocusPrimitive()` choisit, dans l'ordre :
  1. le **composant touché**, s'il est encore valide, s'il **appartient bien** à l'acteur visé et s'il **simule la physique** ;
  2. sinon **la racine**, exactement comme avant (Pull / Grab vérifient ensuite qu'elle simule).
- Pour `BP_ObjetPull_Test` (racine = le mesh simulé), on obtient **le même composant** qu'avant : le Pull validé n'est pas changé.
- On ne compare pas le composant à chaque image dans `SetCurrentFocus` : `OnFocusChanged` ne part toujours que quand **l'acteur** visé change (le prompt raisonne par acteur, via le profil).

<a id="notion-isvalid"></a>
> **Notion nouvelle — `IsValid(Objet)`**
> `IsValid(Pointeur)` vaut vrai si le pointeur n'est **pas nul** **et** que l'objet n'est **pas en cours de destruction** (un acteur détruit par `Destroy()` existe encore en mémoire quelques instants, « marqué pour destruction », avant que le ramasse-miettes ne le supprime). Un simple `if (Pointeur)` ne voit que le premier cas. On l'utilise pour un pointeur gardé d'une image à l'autre (ici `CurrentFocusComponent`). Équivalent Blueprint : le nœud *Is Valid* (ou la macro *? Is Valid*). (Ajoutée à `doc/notions.md`.)

Note : la vérification « appartient bien à l'acteur visé » (`GetOwner() == CurrentFocus`) est une ceinture de sécurité : le sweep donne toujours un composant de l'acteur touché, mais cela évite qu'un futur appel désynchronisé saisisse l'objet d'un autre acteur.

#### 2.6 Dette n° 12 — Physics Handle de secours
Le constructeur de `APersonnageNettoyeur` continue de fournir le handle (`SetPhysicsHandle`), **rien ne change** pour `BP_FirstPersonCharacter`. En plus, au `BeginPlay` du composant :
```cpp
if (!PhysicsHandle && GetOwner())
    PhysicsHandle = GetOwner()->FindComponentByClass<UPhysicsHandleComponent>();
if (!PhysicsHandle)
    UE_LOG(LogTemp, Warning, TEXT("InteractionComponent : aucun Physics Handle sur %s, ..."), *GetNameSafe(GetOwner()));
```
Si le composant est un jour ajouté à la main (**+ Ajouter**) sur un autre acteur qui a un Physics Handle, il le trouve seul ; sinon un avertissement explique pourquoi Pull / Grab / Launch ne font rien, au lieu d'un silence. `GetNameSafe(Objet)` renvoie le nom de l'objet, ou « None » s'il est nul (pas de plantage). Le message est sans accents (« desactives ») pour éviter tout souci d'affichage dans le journal. Je n'ai **pas** touché au personnage : la fiche ne l'autorisait que si nécessaire, et ça ne l'est pas.

#### 2.7 Dette n° 9 — la recherche du sol de Pull traverse les objets physiques
Avant : un `LineTraceMultiByChannel`, puis une boucle qui cherchait le premier impact bloquant **non simulé**. Mais un Multi s'arrête au **premier bloquant** (voir [Line Trace vs Sweep](#notion-line-trace-sweep)) : si c'était une autre caisse physique, la liste s'arrêtait là, aucun sol n'était trouvé, et l'objet tiré était **lâché** comme au bord d'un vide.

Maintenant, une boucle de traces **simples**, chacune ignorant les objets physiques déjà rencontrés :
```cpp
constexpr int32 MaxGroundTraces = 8;
for (int32 TraceIndex = 0; TraceIndex < MaxGroundTraces; ++TraceIndex)
{
    FHitResult GroundHit;
    if (!World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
        break;                                         // plus rien dessous : vide
    UPrimitiveComponent* HitPrimitive = GroundHit.GetComponent();
    if (HitPrimitive && HitPrimitive->IsSimulatingPhysics())
    {
        QueryParams.AddIgnoredComponent(HitPrimitive); // objet physique : on l'ignore et on recommence
        continue;
    }
    DesiredLocation.Z = GroundHit.ImpactPoint.Z + OriginToBottom + 2.f;  // sol trouvé
    bFoundGround = true;
    break;
}
```
- `AddIgnoredComponent` : comme `AddIgnoredActor`, mais pour **un seul composant**.
- **8 traces au maximum** par image : une pile de 7 objets physiques sous la position voulue est déjà irréaliste ; la limite garantit que la boucle se termine toujours. Dans le cas courant (sol directement dessous), il n'y a **qu'une** trace, comme avant (un Single coûte même un peu moins qu'un Multi).
- Règle inchangée : le « sol » est le premier objet **bloquant et non simulé** ; pas de sol → `ReleaseGrab()` (bord d'un vide).
- Conséquence voulue : tirer un objet contre / par-dessus une autre caisse ne le lâche plus ; il vise le sol *sous* la caisse et la pousse (c'est la physique qui gère le contact).

<a id="notion-constexpr"></a>
> **Notion nouvelle — `constexpr`**
> `constexpr int32 MaxGroundTraces = 8;` déclare une **constante connue à la compilation** : sa valeur ne peut pas changer et le compilateur la remplace directement dans le code. Comparé à un « nombre magique » écrit dans la boucle (`TraceIndex < 8`), le nom explique ce que représente la valeur. Si on voulait la régler dans l'éditeur, ce serait une `UPROPERTY` ; ici c'est un garde-fou interne, pas un réglage de jeu. (Ajoutée à `doc/notions.md`.)

#### 2.8 Dette n° 10 — un seul lissage en Pull
Avant, après `VInterpTo` sur le vecteur (X, Y **et** Z), un `FInterpTo` relissait Z une deuxième fois : la hauteur rattrapait environ deux fois plus vite que le déplacement au sol, sans que ce soit voulu ni documenté. J'ai retiré la ligne `FInterpTo` : X, Y, Z suivent maintenant la même vitesse `HoldInterpSpeed`. **Effet visible possible** (à vérifier par `qa`) : en montant sur une plateforme, l'objet tiré monte un peu moins vite qu'avant. Si cela le fait accrocher le bord d'une marche, la correction propre est d'augmenter `HoldInterpSpeed` (réglable), pas de remettre un double lissage.

#### 2.9 Dette n° 11 — hauteur de pose calculée depuis l'origine du composant
Avant : hauteur voulue = sol + `Bounds.BoxExtent.Z` (demi-hauteur de la boîte englobante) + 2. Cela suppose que l'**origine** du composant (le point que le Physics Handle tient) est **au centre** de l'objet. Pour un mesh dont le pivot est à la base (fréquent pour les meubles), l'objet flottait d'une demi-hauteur.

Maintenant :
```cpp
const FBoxSphereBounds& HeldBounds = HeldComponent->Bounds;
const double OriginToBottom =
    HeldComponent->GetComponentLocation().Z - (HeldBounds.Origin.Z - HeldBounds.BoxExtent.Z);
```
`HeldBounds.Origin.Z - HeldBounds.BoxExtent.Z` = le **bas** de la boîte ; on mesure la distance entre l'origine du composant et ce bas, et on la remet au-dessus du sol. Pour un objet au pivot centré (cas de `BP_ObjetPull_Test`), `Origin.Z` = position du composant, donc `OriginToBottom` = `BoxExtent.Z` : **exactement l'ancien calcul**. `double` parce que les positions d'Unreal 5 sont en double précision (`FVector` = 3 `double`) : pas de conversion inutile.

<a id="notion-bounds"></a>
> **Notion nouvelle — `Bounds` (`FBoxSphereBounds`) : la boîte englobante d'un composant**
> Chaque composant visible a un `Bounds` : la plus petite boîte **alignée sur les axes du monde** (et une sphère) qui contient l'objet, recalculée quand il bouge. `Bounds.Origin` = le **centre** de cette boîte (en coordonnées monde), `Bounds.BoxExtent` = la **demi-taille** sur X, Y, Z. Donc le bas de l'objet est à `Origin.Z - BoxExtent.Z` et le haut à `Origin.Z + BoxExtent.Z`. Attention : le centre de la boîte n'est pas forcément la position du composant (le pivot) ; et pour un objet tourné, la boîte « alignée monde » est un peu plus grande que l'objet. Dans l'éditeur, **Afficher (Show) → Avancé (Advanced) → Limites (Bounds)** dans la fenêtre 3D dessine ces boîtes. (Ajoutée à `doc/notions.md`.)

Ce qui reste (non traité, assumé) : pour un objet **tourné** (posé en biais), la boîte alignée monde est plus grande que l'objet, il peut flotter de quelques centimètres. En Pull, l'orientation de la saisie est conservée, donc l'écart est constant et faible ; corriger cela demanderait de calculer le point le plus bas de la forme de collision réelle, hors de proportion avec le besoin actuel.

#### 2.10 Ce qui ne change pas
- `Pull()`, `Grab()`, `ReleaseGrab()`, `IsHoldingObject()`, `OnHoldChanged`, `OnFocusChanged`, la visée (`UpdateFocus` : même sweep, même portée) : comportement identique, sauf le choix du composant saisi (§2.5, identique pour les objets actuels).
- `ReleaseGrab` reste le seul endroit qui relâche ; `Launch` passe par lui.
- Le saut reste interdit pendant la tenue (le personnage lit `IsHoldingObject()`).

### 3. Configuration
Aucune (`Nettoyeur.Build.cs` non modifié : `AddImpulse`, `SetUseCCD`, `GetMass` sont dans le module `Engine`, déjà en dépendance).

### 4. Étapes dans l'éditeur
**À faire par `editeur-contenu`** (je n'ai touché à aucun asset) :

a) **Input** — créer `Content/Input/Actions/IA_Lancer` (*Input Action*, type de valeur **Digital (bool)**), l'ajouter à `IMC_Default` sur une touche libre. Touches déjà prises : ZQSD, flèches, Espace, E, R, clic gauche. Suggestion : **clic droit** (geste « lancer » pendant que le clic gauche tient) ou **F**. Déclencheur par défaut (appui).

b) **Graphe de `BP_FirstPersonCharacter`** (à décrire nœud par nœud pour le développeur) :
- *EnhancedInputAction IA_Lancer* → sortie **Started** → nœud **Launch** (cible : *Interaction Component*, la variable héritée du C++, catégorie *Interaction | Lancer*). C'est la fonction `UInteractionComponent::Launch`, affichée « Launch » dans le menu des nœuds.
- Rien d'autre : `Launch` vérifie seul qu'un objet est tenu en Grab avec *Lancer* ; appuyer sans rien tenir ne fait rien.
- (B2, hérité de T000) brancher **Completed** (et **Canceled**) de *IA_Grab* sur **Release Grab** (même cible), pour que relâcher le clic gauche lâche l'objet.
- Attention à l'ordre si le lancer est sur le **clic droit** et que l'on relâche le clic gauche ensuite : `ReleaseGrab` sans objet tenu ne fait rien (déjà prévu). Si au contraire la touche choisie déclenchait aussi Release Grab, le lancer ne partirait pas : garder `IA_Lancer` séparé de `IA_Grab`.

c) **`BP_ObjetGrab_Test1`** — pour qu'il soit saisissable et lançable :
- un composant **Static Mesh** avec un mesh visible et une collision simple (ex. `SM_Cube` du template ou une caisse, échelle ~0,3 à 0,5), de préférence **comme composant racine** (remplacer la *Geometry Collection* vide, ou la supprimer). Grâce à la dette n° 8, un mesh **enfant** fonctionne aussi, mais un mesh racine évite un piège : un composant enfant qui simule la physique se **détache** de son acteur, l'acteur (et sa position dans l'Organiseur) reste alors sur place pendant que le mesh tombe ;
- sur ce mesh, **Détails → Physique (Physics) → Simuler la physique (Simulate Physics)** coché ;
- **Collision → Préréglages de collision (Collision Presets)** = **PhysicsActor** (bloque *Visibility*, donc visable ; voir [Simulate Physics et Collision Presets](editeur-contenu.md#notion-collision-physique)) ;
- masse : laisser la masse calculée ou cocher *Mass (kg)* override ; avec les valeurs par défaut, sous 10 kg l'objet part à 1500 cm/s ;
- composant `ProfilInteractions` (`InteractionProfileComponent`) → **Allowed Interactions** = **[Saisir, Lancer]** (*Grab*, *Launch* ; retirer *Tirer*) ;
- *Use CCD* : **inutile de le cocher**, `Launch()` l'active au lancer ;
- placer une instance dans `Lvl_FirstPerson` près d'un mur, pour le test « mur proche ».

d) **Réglages du lancer** (facultatif) : `BP_FirstPersonCharacter` → panneau **Composants** → **InteractionComponent** → **Détails** → catégorie **Interaction | Lancer** → `Launch Impulse` (15000) et `Max Launch Speed` (1500, max 5000).

### 5. Compilation et tests
- **Compilation : faite par `qa` le 2026-11-16** (éditeur fermé par le développeur, Build.bat depuis PowerShell) : `Result: Succeeded`, 0 erreur, 0 avertissement. Pendant ma tâche l'éditeur était ouvert ; je n'ai fermé ni tué aucun processus.
- Vérifications faites sans compiler : signatures lues dans `Engine/Source/Runtime/Engine/Classes/Components/PrimitiveComponent.h` (5.7) : `virtual void AddImpulse(FVector Impulse, FName BoneName = NAME_None, bool bVelChange = false)`, `virtual float GetMass() const`, `virtual void SetUseCCD(bool InUseCCD, FName BoneName = NAME_None)` ; fichiers en UTF-8 sans BOM, fins de ligne CRLF (vérifié : 0 ligne en LF seul).
- **Tests en jeu : non réalisés** (dépendent de la compilation et des assets de `editeur-contenu`). Procédure pour `qa` dans la fiche.

### 6. Git
- Branche `tache/T002-lancer-objet`. **Aucun commit** de ma part (consigne de l'orchestrateur). Message proposé : `T002: ajouter Launch() et corriger la saisie du composant touché et la recherche du sol (dette 8 à 12)`.

### 7. Résultat et points ouverts
- Code écrit, **non compilé**, **non testé**.
- Dette : n° 8, 9, 10, 12 **soldées** ; n° 11 **soldée pour le pivot décentré**, reste l'écart de quelques cm d'un objet tourné (assumé, §2.9).
- Choix à valider par l'orchestrateur (proposition pour `decisions.md`) : lancer **dépendant de la masse** avec **plafond de vitesse** ; CCD activée par le code au lancer ; profil sans *Lancer* → l'objet **reste tenu**.
- ⚠️ Dette n° 10 corrigée = léger changement de sensation du Pull en montée (§2.8) : à vérifier en jeu.
- ⚠️ La CCD reste active sur un objet après son premier lancer (coût négligeable ; à revoir seulement si des dizaines d'objets lançables apparaissent).
- Le prompt étant masqué pendant la tenue, rien n'indique au joueur qu'un objet est lançable : hors fiche, à prévoir si besoin (le widget a déjà une table `TextesInteractions` où une entrée *Lancer* pourrait être ajoutée, mais il ne s'affiche pas pendant la tenue).

---

## T001 (extension) — Prompt par interaction — 2026-11-16

**Objectif :** le prompt affiche le message qui correspond à **chaque** interaction que l'objet visé autorise (« E : Nettoyer », « R (maintenir) : Tirer », « Clic gauche : Saisir »…), au lieu du seul texte figé « Appuie sur E pour nettoyer ». La barre de nettoyage n'apparaît que sur un objet essuyable. Le prompt se cache pendant qu'on tient un objet.
**Étape du GDD :** §11 étape 2 ; §6.1 « interactions indépendantes et assignables ».
**Branche :** `tache/T001-unifier-visee`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/WidgetInteraction.h` — **créé** — classe C++ `UWidgetInteraction` (parent `UUserWidget`), future classe parente de `WBP_Interaction`. Déclare la table réglable `TextesInteractions`, les deux éléments liés `TexteInteraction` / `BarProgression` et l'abonnement à la visée.
- `Source/Nettoyeur/WidgetInteraction.cpp` — **créé** — remplit la table par défaut, s'abonne / se désabonne, calcule les lignes du prompt et la visibilité de la barre.
- `Source/Nettoyeur/InteractionComponent.h` — modifié — nouveau delegate `FOnHoldChanged` / `OnHoldChanged` (début / fin de tenue d'un objet).
- `Source/Nettoyeur/InteractionComponent.cpp` — modifié — `Pull()` et `Grab()` diffusent `OnHoldChanged(true)` quand la saisie a réussi ; `ReleaseGrab()` diffuse `OnHoldChanged(false)` **seulement** si un objet était tenu. Logique de saisie / tenue inchangée.
- `Source/Nettoyeur/ComposantNettoyage.h` / `.cpp` — modifiés — le composant **ne pilote plus le prompt** : suppression de `MettreAJourTexteInteraction` (et donc du seul `FindFunction` / `ProcessEvent` du projet), de `GererChangementCible`, de l'abonnement à `OnFocusChanged` et de `EndPlay` (il ne servait qu'au désabonnement) ; include `UObject/UnrealType.h` retiré. `DefinirWidgetInteraction` reste (le nœud du Blueprint du personnage n'est pas cassé) mais ne fait plus que mémoriser le widget. `TenterNettoyage`, `OnProgressionNettoyageChanged`, `bAfficherDebug` : inchangés.
- `InteractionProfileComponent.h/.cpp` — **non modifiés** : `CanFocusPerform` (qui lit déjà le profil) suffit, voir §2.2.
- `doc/agents/gameplay-cpp.md` — cette entrée. `doc/notions.md` — 4 notions ajoutées. `doc/taches/T001-unifier-visee.md` — statut de l'extension « Prêt pour QA » + liste pour `qa`.

Dette traitée : **n° 5 soldée** (plus aucun appel de fonction Blueprint par son nom).

### 2. Implémentation du code

#### 2.1 Pourquoi retirer le `ProcessEvent` et donner le prompt au widget
Avant, c'était `UComposantNettoyage` (un composant de **nettoyage**) qui décidait d'afficher le prompt, en appelant la fonction Blueprint `AfficherInteraction` **par son nom** (voir [FindFunction + ProcessEvent](#notion-processevent)). Trois défauts :
- **Mauvais responsable.** Le nettoyage ne connaît que `Wipe`. Pour afficher « Tirer » ou « Saisir », il aurait fallu que le nettoyage connaisse Pull et Grab : absurde.
- **Fragile.** Un nom écrit dans une chaîne (`"AfficherInteraction"`) n'est pas vérifié par le compilateur : renommer la fonction dans le Blueprint cassait le prompt sans erreur (d'où le garde-fou de signature ajouté en T001).
- **Un booléen ne suffit plus.** On a besoin d'un texte différent par interaction, pas d'un simple « afficher / masquer ».

La solution standard d'Unreal : une **classe C++ parente du Widget Blueprint**. Le widget sait lui-même ce qu'il affiche ; il lit la visée (source unique, voir [notion](#notion-source-unique-evenement)) et réagit à ses événements. Le C++ manipule le texte et la barre **directement**, par des pointeurs typés, grâce à `BindWidget` (§2.3) : plus aucun nom de fonction en chaîne.

#### 2.2 Lire les interactions de la cible sans dupliquer de logique
La fiche demandait d'exposer « ce qu'il faut ». Il n'y avait en fait rien à ajouter : `UInteractionComponent::CanFocusPerform(Type)` répond déjà à « la cible visée a-t-elle un profil qui autorise ce type ? » (et renvoie faux si rien n'est visé ou sans profil). Le widget **parcourt sa propre table** et pose la question pour chaque entrée :

```cpp
for (const TPair<EInteractionType, FText>& Entree : TextesInteractions)
{
    if (!Entree.Value.IsEmpty() && ComposantInteraction->CanFocusPerform(Entree.Key))
    {
        Lignes.Add(Entree.Value);
    }
}
```

Conséquences voulues : l'ordre des lignes est **l'ordre de la table** (pas celui du profil de l'objet, qui peut varier d'un objet à l'autre) ; une interaction du profil **absente de la table** (ex. `Open`, pas encore implémentée) n'affiche rien ; une entrée de table au texte **vide** est ignorée (pratique pour couper une ligne sans la supprimer). Je n'ai donc pas touché à `InteractionProfileComponent` : pas de deuxième façon de lire le profil.

#### 2.3 `WidgetInteraction.h` — la classe et ses propriétés
- `UCLASS()` sans `Blueprintable` : un `UUserWidget` est déjà utilisable comme parent de Widget Blueprint (la possibilité est héritée).
- Constructeur `UWidgetInteraction(const FObjectInitializer& ObjectInitializer)` : `UUserWidget` n'a pas de constructeur sans paramètre, on reprend donc cette forme et on appelle `Super(ObjectInitializer)`. C'est là que la table reçoit ses valeurs par défaut (même principe que les valeurs par défaut des acteurs, voir [constructeur / CDO](#notion-createdefaultsubobject)).
- `TextesInteractions` : `UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction|Prompt")`, une [TMap](#notion-tmap) dont la clé est l'énumération `EInteractionType` et la valeur un [FText](#notion-ftext-loctext). Elle apparaît dans les **Class Defaults** de `WBP_Interaction` : on change les textes sans recompiler le C++.
- `TexteInteraction` (`UTextBlock`) et `BarProgression` (`UProgressBar`) : `meta = (BindWidget)`, voir la notion ci-dessous. J'ai vérifié les noms : ils figurent dans la description du Concepteur (`doc/agents/editeur-contenu.md`, T000 point 4.b) **et** dans le fichier `Content/Nettoyeur/WBP_Interaction.uasset` (recherche de texte : `TexteInteraction`, `BarProgression` et les classes `TextBlock` / `ProgressBar` y sont). J'ai donc pris `BindWidget` (obligatoire) et non `BindWidgetOptional` : si un nom ne correspond pas, la compilation du WBP le dit clairement au lieu de laisser un prompt muet.
- `ComposantInteraction` : pointeur privé en [Transient](#notion-transient), trouvé en jeu.
- `GererChangementCible(AActor*)` et `GererChangementTenue(bool)` : `UFUNCTION()` privées, obligatoires pour [AddDynamic](#notion-adddynamic-endplay) ; leur signature recopie celle du delegate.

<a id="notion-bindwidget"></a>
> **Notion nouvelle — `meta = (BindWidget)` / `BindWidgetOptional` : relier un pointeur C++ à un élément du Concepteur**
> Quand un Widget Blueprint a une classe parente C++, une `UPROPERTY` de type widget marquée `meta = (BindWidget)` est **remplie automatiquement** par Unreal avec l'élément du Concepteur qui porte **exactement le même nom** et un type compatible. Exemple : `TObjectPtr<UTextBlock> TexteInteraction;` reçoit le *Text* nommé `TexteInteraction` dans la Hiérarchie. Le C++ peut alors faire `TexteInteraction->SetText(...)` sans aucun nœud Blueprint.
> - **`BindWidget`** : l'élément est **obligatoire**. S'il manque (nom différent, mauvais type), le Widget Blueprint **refuse de compiler**, avec un message du type « A required widget binding "TexteInteraction" of type Text Block was not found ».
> - **`BindWidgetOptional`** : l'élément peut manquer ; le pointeur vaut alors `nullptr` (le code doit le tester).
> Quand l'élément existe déjà dans le WBP (notre cas), le reparentage suffit : le WBP n'a plus besoin de créer sa propre variable, il utilise celle du C++. Les nœuds *Get TexteInteraction* des graphes continuent de fonctionner (même nom). (Ajoutée à `doc/notions.md`.)

<a id="notion-tmap"></a>
> **Notion nouvelle — `TMap<Clé, Valeur>` (et TMap éditable dans les Details)**
> Une `TMap` est un **dictionnaire** : elle associe à chaque **clé** unique une **valeur**. `TMap<EInteractionType, FText>` = « pour chaque type d'interaction, un texte ». Opérations courantes : `Add(Clé, Valeur)` (ajoute ou remplace), `Find(Clé)` (renvoie un pointeur vers la valeur, `nullptr` si absente), `Contains(Clé)`, et la boucle `for (const TPair<K, V>& Entree : Map)` où `Entree.Key` / `Entree.Value` donnent chaque paire. Marquée `UPROPERTY(EditAnywhere)`, elle s'affiche dans les Details sous forme de lignes « clé → valeur » avec un bouton **+** pour ajouter une ligne et un menu à droite de chaque ligne pour la supprimer. Une clé ne peut pas apparaître deux fois : l'éditeur refuse un doublon. L'**ordre de parcours** est en pratique l'ordre d'ajout (celui affiché dans les Details) ; attention, si on supprime une ligne puis en ajoute une autre, la nouvelle peut prendre la place libérée. Comparaison : un [TArray](#notion-tarray) est une liste numérotée (0, 1, 2…), une `TMap` se consulte par clé. (Ajoutée à `doc/notions.md`.)

<a id="notion-ftext-loctext"></a>
> **Notion nouvelle — `FText`, `FString`, `LOCTEXT`**
> Unreal a trois types de texte : `FName` (identifiant, voir [notion](#notion-text-fname)), `FString` (chaîne modifiable, pour le code et les logs) et **`FText`**, le texte **affiché au joueur**. `FText` est prévu pour la **traduction** : chaque texte écrit avec `LOCTEXT("Cle", "Texte")` reçoit un identifiant (un *namespace*, défini par `#define LOCTEXT_NAMESPACE "WidgetInteraction"` en haut du `.cpp` et retiré par `#undef` en bas, plus la clé) que l'outil de localisation d'Unreal sait retrouver. C'est pour cela que les widgets UMG (`UTextBlock::SetText`) prennent un `FText`, et que les textes réglables de l'interface sont des `FText` et pas des `FString`. `FText::Join(Séparateur, Tableau)` colle plusieurs `FText` avec un séparateur ; ici le séparateur est un retour à la ligne créé par `FText::AsCultureInvariant(TEXT("\n"))`, qui signifie « texte qui ne se traduit pas ». (Ajoutée à `doc/notions.md`.)

#### 2.4 `WidgetInteraction.cpp` — cycle de vie et abonnement

<a id="notion-nativeconstruct"></a>
> **Notion nouvelle — `NativeConstruct` / `NativeDestruct` (cycle de vie d'un widget en C++)**
> Un widget n'a pas de `BeginPlay`. Ses équivalents sont **`NativeConstruct()`**, appelée quand le widget est réellement construit pour l'écran (en pratique au moment de **Add to Viewport**), et **`NativeDestruct()`**, appelée quand il est retiré de l'écran (Remove from Parent, fin de partie, changement de niveau). Ce sont les versions C++ des événements Blueprint **Event Construct** / **Event Destruct** : redéfinir la version C++ (avec `override` et `Super::`, voir [notion](#notion-virtual-override-super)) n'empêche pas le Blueprint d'utiliser *Event Construct*. Un même widget peut être retiré puis remis à l'écran : `NativeConstruct` peut donc être appelée **plusieurs fois** ; c'est pourquoi on s'abonne avec **`AddUniqueDynamic`** (comme `AddDynamic`, mais ne fait rien si on est déjà abonné) et qu'on se désabonne dans `NativeDestruct`. Pour retrouver le joueur, un widget dispose de `GetOwningPlayer()` (le PlayerController donné à *Create Widget* en *Owning Player*) et de **`GetOwningPlayerPawn()`** (le pawn que ce PlayerController possède). (Ajoutée à `doc/notions.md`.)

Déroulé :
1. **`NativeConstruct`** : `GetOwningPlayerPawn()` → `FindComponentByClass<UInteractionComponent>()` sur ce pawn. Le personnage crée le widget avec *Owning Player* = *Get Player Controller 0* (T000 point 4.a), donc le pawn propriétaire est bien `BP_FirstPersonCharacter`, qui porte l'`InteractionComponent`. En début de partie, le pawn du joueur est possédé avant que les `BeginPlay` ne soient lancés : il est donc connu quand le personnage fait *Add to Viewport*. Sinon (widget créé ailleurs, sans pawn), un avertissement « WidgetInteraction : aucun InteractionComponent… » part dans l'Output Log et le prompt reste masqué : **pas de plantage**.
2. Abonnement à **deux** événements : `OnFocusChanged` (la cible change) et le nouveau `OnHoldChanged` (on saisit / relâche). Puis **`RafraichirPrompt()` immédiatement** : les événements ne partent qu'aux changements, il faut donc afficher l'état de départ (rien visé → tout masqué). C'est le rôle que jouait avant `DefinirWidgetInteraction`.
3. **`NativeDestruct`** : `RemoveDynamic` des deux abonnements, pointeur remis à `nullptr`. Sans cela, le composant de visée garderait dans sa liste un widget détruit.

`RafraichirPrompt()` (la seule fonction qui écrit à l'écran) :
- si un objet est tenu (`IsHoldingObject()`) ou s'il n'y a pas d'`InteractionComponent` → aucune ligne ;
- sinon, une ligne par entrée de la table autorisée par la cible (§2.2) ;
- au moins une ligne → `SetText(FText::Join("\n", Lignes))` + `Visible` ; aucune → `Hidden` (mêmes visibilités que l'ancienne fonction Blueprint `AfficherInteraction`) ;
- la barre est `Visible` seulement si rien n'est tenu **et** `CanFocusPerform(Wipe)`. Son **remplissage** n'est pas touché : il reste fait par la fonction Blueprint `MettreAJourProgression` (*Set Percent*), appelée depuis le personnage sur `OnProgressionNettoyageChanged`. « MISSION TERMINÉE ! » (`AfficherMissionTerminee`, sur `TexteObjectifMission`) est inchangé ;
- tous les pointeurs (`TexteInteraction`, `BarProgression`, `ComposantInteraction`) sont testés avant usage.

Pourquoi pas de `NativeTick` (l'équivalent du Tick pour un widget) : le prompt ne change que quand la cible change ou quand on saisit / relâche ; deux événements suffisent (voir [Tick](#notion-tick)).

#### 2.5 `InteractionComponent` — le delegate `OnHoldChanged`
`OnFocusChanged` ne suffit pas pour « masquer pendant qu'on tient » : quand on tire un objet avec R, on **continue de le viser**, la cible ne change pas, donc aucun événement ne partirait. D'où un second [delegate dynamique multicast](#notion-delegate-dynamique-multicast), déclaré à côté du premier :

```cpp
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHoldChanged, bool, bIsHolding);
...
UPROPERTY(BlueprintAssignable, Category = "Interaction|Tenir")
FOnHoldChanged OnHoldChanged;
```

- `Pull()` / `Grab()` : à la fin, `if (IsHoldingObject()) OnHoldChanged.Broadcast(true);` — on vérifie que le Physics Handle a vraiment attrapé l'objet avant de l'annoncer.
- `ReleaseGrab()` : le Blueprint l'appelle **à chaque relâchement** de R / du clic, même si on ne tenait rien. On mémorise donc `bWasHolding = IsHoldingObject()` **avant** de relâcher, et on ne diffuse `false` que si un objet était tenu. Cela couvre aussi le relâchement automatique au bord d'un vide (`UpdateHold` appelle `ReleaseGrab`). La condition `PhysicsHandle && PhysicsHandle->GrabbedComponent` est exactement celle de `IsHoldingObject()` : comportement de relâchement identique.
- `BlueprintAssignable` : un futur Blueprint (son de saisie, viseur…) pourra s'y abonner avec *Bind Event to On Hold Changed*.

#### 2.6 `ComposantNettoyage` — ce qui reste
Le composant garde son `BeginPlay` (il trouve toujours l'`InteractionComponent`, nécessaire à `TenterNettoyage`) mais ne s'abonne plus à rien, d'où la suppression de `EndPlay` et de `GererChangementCible`. `DefinirWidgetInteraction(Widget)` ne fait plus que `WidgetInteraction = Widget;` : je l'ai **gardée** parce que l'Event Graph de `BP_FirstPersonCharacter` l'appelle (T000 point 4.a) ; la supprimer casserait ce nœud (erreur de compilation du Blueprint). Elle est désormais **inutile** : on pourra la retirer, ainsi que la propriété `WidgetInteraction`, dans une tâche où le nœud Blueprint sera retiré en même temps (proposition au §7).

#### 2.7 Qui fait quoi, maintenant

| Moment | Qui | Quoi |
|---|---|---|
| BeginPlay du personnage (Blueprint) | Event Graph | *Create Widget* (`WBP_Interaction`) → *Definir Widget Interaction* (simple mémorisation) → *Add to Viewport* |
| *Add to Viewport* | `UWidgetInteraction::NativeConstruct` | trouve l'`InteractionComponent` du pawn, s'abonne à `OnFocusChanged` + `OnHoldChanged`, affiche l'état de départ |
| Cible changée | `UInteractionComponent` → `GererChangementCible` | `RafraichirPrompt` : une ligne par interaction autorisée, barre si Wipe |
| R maintenu / clic sur un objet saisissable | `Pull()` / `Grab()` → `OnHoldChanged(true)` | prompt et barre masqués |
| Relâchement (ou bord d'un vide) | `ReleaseGrab()` → `OnHoldChanged(false)` | prompt recalculé pour la cible actuelle |
| Appui E | `UComposantNettoyage::TenterNettoyage` | inchangé : profil Wipe ? → `Essuyer()` → `OnProgressionNettoyageChanged` → `MettreAJourProgression` (Blueprint) |

### 3. Configuration
Aucune. `Nettoyeur.Build.cs` **non modifié** : le module dépend déjà de `UMG` (pour `UUserWidget`, `UTextBlock`, `UProgressBar`), et `Slate` / `SlateCore` arrivent par le module `Engine`, qui les déclare en dépendances **publiques** (vérifié dans `Engine/Source/Runtime/Engine/Engine.Build.cs`) ; les lignes commentées « Uncomment if you are using Slate UI » restent commentées tant que le compilateur ne les réclame pas.

### 4. Étapes dans l'éditeur (à faire par toi après la compilation)

**Avant de commencer :** le dernier commit avant reparentage est `914ffe9`. Attention, `git status` montre que `BP_FirstPersonCharacter.uasset` a été modifié dans l'éditeur depuis (pas par moi — sans doute ton nettoyage B1) : enregistre-le et fais-le commiter **avec** le code de cette extension avant de reparenter. Le code C++ doit être compilé (éditeur **fermé**, Build.bat, voir §5) avant d'ouvrir l'éditeur : sans la classe `WidgetInteraction` compilée, elle n'apparaît pas dans la liste des parents.

**a) Reparenter `WBP_Interaction` vers `WidgetInteraction`**

> Rappel : [Blueprint enfant et reparentage](editeur-contenu.md#notion-blueprint-enfant).

1. Ouvre l'éditeur, puis dans le **Navigateur de contenu (Content Browser)** le dossier `Content/Nettoyeur` ; double-clique sur **WBP_Interaction**.
2. En haut à droite, passe sur l'onglet **Graphe (Graph)**.
3. Dans la barre d'outils, clique sur **Paramètres de classe (Class Settings)**.
4. Panneau **Détails (Details)** → section **Options de classe (Class Options)** → **Classe parente (Parent Class)** : clique sur la liste (elle affiche *User Widget*), tape `WidgetInteraction` dans la recherche, sélectionne **WidgetInteraction**. Confirme si Unreal demande de reparenter.
5. Clique sur **Compiler (Compile)**. Résultat attendu : coche verte, aucune erreur. Si une erreur « A required widget binding … was not found » apparaît : le nom ou le type d'un élément du Concepteur ne correspond pas (`TexteInteraction` doit être un *Text*, `BarProgression` une *Progress Bar*) ; renomme l'élément dans la **Hiérarchie** (clic droit → **Renommer**) puis recompile, et signale-le.
6. Si des nœuds *Get TexteInteraction* / *Get BarProgression* affichent un avertissement jaune, fais clic droit dans le vide du graphe concerné → **Actualiser tous les nœuds (Refresh All Nodes)**, puis recompile.

**b) Vérifier les textes réglables**
1. Toujours dans `WBP_Interaction`, clique sur **Valeurs par défaut de classe (Class Defaults)** dans la barre d'outils.
2. Panneau **Détails** → catégorie **Interaction | Prompt** → **Textes Interactions** : 3 lignes, *Essuyer* → « E : Nettoyer », *Tirer* → « R (maintenir) : Tirer », *Saisir* → « Clic gauche : Saisir ».
3. Pour changer un texte : clique dans la case du texte et tape le nouveau. Pour ajouter une interaction : bouton **+** à droite de *Textes Interactions*, choisis le type dans la liste de gauche, tape le texte à droite. L'ordre des lignes à l'écran est l'ordre de cette liste.
4. **Compiler** puis **Enregistrer (Save)**.

**c) La fonction Blueprint `AfficherInteraction`**
Elle n'est **plus appelée par personne** (le C++ qui l'appelait par son nom est supprimé). La laisser ne casse rien, mais si quelqu'un l'appelait un jour, elle afficherait / masquerait texte et barre **en concurrence** avec le C++. Je te conseille de la **supprimer** :
1. Onglet **Graphe** → panneau **Mon Blueprint (My Blueprint)** → *Fonctions* → clic droit sur **AfficherInteraction** → **Rechercher les références (Find References)** : aucun appel ne doit apparaître (hors la fonction elle-même).
2. Clic droit sur **AfficherInteraction** → **Supprimer (Delete)**.
3. **Ne touche pas** à `MettreAJourProgression` ni à `AfficherMissionTerminee` : le personnage les appelle toujours.
4. **Compiler** → **Enregistrer**.

Dans `BP_FirstPersonCharacter`, **rien à changer** : le nœud *Definir Widget Interaction* reste valide (il ne fait plus que mémoriser le widget).

**d) Test en jeu** (`Lvl_FirstPerson`, bouton **Jouer (Play)**)
1. Ne rien viser → aucun texte au centre, pas de barre.
2. Viser la preuve `BP_PreuveNettoyable` → « E : Nettoyer » + barre.
3. Appuyer 4 fois sur E → barre 0.25 → 0.5 → 0.75 → 1.0, la preuve disparaît, le prompt et la barre se masquent, « MISSION TERMINÉE ! » s'affiche en haut à gauche (comme avant).
4. Viser `BP_ObjetPull_Test` → « R (maintenir) : Tirer », **pas** de barre. Maintenir R → l'objet glisse et le prompt **disparaît** ; relâcher R → le prompt revient tant que tu vises l'objet.
5. Plusieurs interactions (test sans enregistrer) : quitte le Play, sélectionne `BP_ObjetPull_Test` dans l'**Organiseur (Outliner)** → composant `ProfilInteractions` → *Allowed Interactions* → **+** → *Saisir* (et/ou *Essuyer*). Play → viser l'objet affiche plusieurs lignes, dans l'ordre de la table (*Essuyer* d'abord s'il est présent, avec la barre ; E n'aura pas d'effet car ce n'est pas une preuve, c'est attendu). Annule ensuite (Ctrl+Z ou flèche « réinitialiser » à côté de la liste).
6. Modifier un texte dans les Class Defaults (b.3), Compiler, Play : le nouveau texte s'affiche, **sans** recompiler le C++.
7. **Journal de sortie (Output Log)** (menu Fenêtre) : aucun avertissement « WidgetInteraction : aucun InteractionComponent… ».

### 5. Compilation et tests
- **Compilation : faite par `qa` le 2026-11-16** (éditeur fermé par le développeur, Build.bat depuis PowerShell) : `Result: Succeeded`, 0 erreur, 0 avertissement. Pendant ma tâche l'éditeur était ouvert ; je n'ai fermé ni tué aucun processus.
- Vérifications faites sans compiler : signatures du moteur 5.7 lues dans les en-têtes (`FText::Join(const FText&, const TArray<FText>&)` dans `Text.h`, `UUserWidget::GetOwningPlayerPawn()` dans `UserWidget.h`) ; dépendances Slate (§3) ; aucune classe du moteur ne s'appelle déjà `UWidgetInteraction` (seul `UWidgetInteractionComponent` existe, nom différent) ; `grep` dans `Source/` : plus aucun `ProcessEvent`, `FindFunction`, `MettreAJourTexteInteraction` ; fichiers en UTF-8 sans BOM, fins de ligne CRLF comme le reste du projet.
- **Tests en jeu : non réalisés** (procédure §4.d).

### 6. Git
- Branche : `tache/T001-unifier-visee`. **Aucun commit** de ma part (consigne). Message proposé : `T001: afficher un prompt par interaction autorisée (UWidgetInteraction)`. À commiter **avant** le reparentage du WBP (étape §4.a), pour pouvoir revenir en arrière.

### 7. Résultat et points ouverts
- Code écrit, **non compilé** (éditeur ouvert), **non testé en jeu**.
- Pour le développeur : reparentage + suppression de `AfficherInteraction` (§4.a à c). Aucun asset à créer.
- `BP_FirstPersonCharacter.uasset` apparaît modifié dans `git status` (changement fait dans l'éditeur, hors de cette tâche) : à vérifier / commiter par l'orchestrateur.
- ⚠️ Si un objet tenu est **détruit** pendant qu'on le tient (sans passer par `ReleaseGrab`), `OnHoldChanged(false)` ne part pas : le prompt reste masqué jusqu'au prochain changement de cible, qui le recalcule correctement. Aucun cas aujourd'hui.
- ⚠️ Le prompt est recalculé aux changements de cible / de tenue : si le **profil** d'un objet change pendant qu'on le vise (aucun cas aujourd'hui), l'affichage ne suit qu'au prochain changement de cible.
- ⚠️ Comme avant : un objet avec *Wipe* qui n'est pas une `APreuveNettoyable` affiche « E : Nettoyer » + barre mais E ne fait rien (T003/T004).
- Propositions pour l'orchestrateur : dette n° 5 → **soldée** dans `00_etat-projet.md`. Plus tard (tâche avec Blueprint) : retirer le nœud *Definir Widget Interaction* du personnage puis `DefinirWidgetInteraction` / `WidgetInteraction` du C++. La règle « le prompt est un widget à parent C++ qui écoute la visée, il n'est pas piloté par un composant de gameplay » mériterait une ligne dans `decisions.md`.

---

## T001 — Unifier la visée et faire passer le nettoyage par le profil d'interaction — 2026-11-13

**Objectif :** une seule source de vérité pour « ce que le joueur vise » (`UInteractionComponent`). Le nettoyage n'a plus son propre rayon : il lit cette cible et vérifie que son profil autorise `Wipe`. Le comportement en jeu reste celui d'avant (prompt, 4 essuyages, barre, disparition).
**Étape du GDD :** §11 étape 2 ; §6.1 « interactions indépendantes et assignables ».
**Branche :** `tache/T001-unifier-visee`

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/InteractionComponent.h` — modifié — ajoute le delegate `FOnFocusChanged` / `OnFocusChanged`, `GetCurrentFocus()`, `CanFocusPerform()`, `bAfficherDebug` ; remplace `GetAimDirection()` (inutilisé) par `GetViewPoint()` ; renomme les catégories (`Interaction|Visee`, `Interaction|Tenir`, `Interaction|Debug`).
- `Source/Nettoyeur/InteractionComponent.cpp` — modifié — le sweep de visée devient **le seul** du projet ; il ne prévient les abonnés que quand la cible change ; le calcul du point de vue n'est plus écrit qu'une fois ; Pull/Grab utilisent `CanFocusPerform`. Logique de Pull/Grab/Hold inchangée.
- `Source/Nettoyeur/ComposantNettoyage.h` — modifié — retire `Personnage`, `CameraJoueur`, `TickComponent` ; ajoute `bAfficherDebug`, `EndPlay`, le pointeur privé `ComposantInteraction`, `GererChangementCible`, `PeutNettoyerCible` ; `WidgetInteraction` passe en `BlueprintReadOnly`.
- `Source/Nettoyeur/ComposantNettoyage.cpp` — modifié — plus de Line Trace ni de Tick ; nettoyage décidé par le profil ; prompt mis à jour sur événement ; `ProcessEvent` protégé par une vérification de signature ; log de progression derrière `bAfficherDebug`.
- `Source/Nettoyeur/PersonnageNettoyeur.h` / `.cpp` — modifiés — suppression de `TenterNettoyage()` (vide) et des `BeginPlay` / `Tick` / `SetupPlayerInputComponent` vides du modèle ; include inutile retiré.
- `doc/agents/gameplay-cpp.md` — cette entrée. `doc/notions.md` — 5 notions ajoutées. `doc/taches/T001-unifier-visee.md` — statut « Prêt pour QA ».

Dette traitée (numéros de §2.9 de T000) : **1, 2, 4, 5 (réduite), 7, 13, 16**, et **15 en partie** (voir §7 pour ce qui reste).

### 2. Implémentation du code

#### 2.1 Pourquoi supprimer le double trace
Avant, **trois** rayons pouvaient partir à chaque image ou à chaque appui (T000 §2.8) : le sweep sphère de 10 cm de `UInteractionComponent` (pour Pull/Grab), le Line Trace du Tick de `UComposantNettoyage` (pour le prompt) et un 3ᵉ Line Trace dans `TenterNettoyage` (pour essuyer). Problèmes :
- **Deux vérités possibles.** Les deux traces n'avaient ni la même origine (caméra trouvée par `FindComponentByClass` vs `GetPlayerViewPoint`), ni la même forme (rayon fin vs sphère), ni la même portée (300 en dur vs `TraceDistance` réglable). Au bord d'un objet, l'un pouvait le toucher et l'autre non : le joueur voit un prompt mais E ne fait rien, ou l'inverse.
- **Code copié-collé** : toute correction devait être faite à 2 ou 3 endroits.
- **Coût** : chaque trace interroge la physique ; c'est négligeable avec 2 traces, mais le GDD prévoit d'ajouter des interactions (ouvrir, cacher…) et chacune aurait ajouté la sienne.

Maintenant : **un seul sweep par image** (`UInteractionComponent::UpdateFocus`) ; les autres systèmes **lisent** son résultat (`GetCurrentFocus()`) ou **écoutent** son changement (`OnFocusChanged`). Vérification : `grep -n "Trace\|Sweep" Source/Nettoyeur/*.cpp` ne trouve plus que le sweep de visée et la trace **vers le sol** du Pull (qui n'est pas une visée : elle cherche le sol sous l'objet tenu, et seulement quand on tire un objet).

<a id="notion-source-unique-evenement"></a>
> **Notion nouvelle — Source unique de vérité et « piloté par événement » plutôt que « sondage »**
> Une **source unique de vérité** : une donnée (ici « ce que le joueur vise ») est calculée à **un seul endroit** ; tous les autres la lisent au lieu de la recalculer. Ainsi elle ne peut pas être différente d'un système à l'autre.
> **Sondage (polling)** : chaque image, on recalcule et on renvoie l'information, même si rien n'a changé (l'ancien prompt était renvoyé au widget 60 fois par seconde). **Piloté par événement** : l'émetteur prévient **seulement quand ça change** (`OnFocusChanged`), les abonnés réagissent à ce moment-là. Ici, le sweep reste fait à chaque image (il faut bien savoir si la cible a changé), mais **le reste** (prompt, appel du widget) n'est fait qu'au changement. C'est la règle du projet : « pas de Tick si un événement suffit ».

#### 2.2 `InteractionComponent.h` / `.cpp`

**a) Le delegate `OnFocusChanged`.** Déclaré en tête du `.h` :
```cpp
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFocusChanged, AActor*, NewFocus);
...
UPROPERTY(BlueprintAssignable, Category = "Interaction|Visee")
FOnFocusChanged OnFocusChanged;
```
Même mécanisme que `OnProgressionNettoyageChanged` (voir [Delegate dynamique multicast](#notion-delegate-dynamique-multicast)). Un seul paramètre, la nouvelle cible (`nullptr` = on ne vise plus rien). Je n'ai pas ajouté l'ancienne cible : aucun abonné n'en a besoin aujourd'hui. `BlueprintAssignable` permet à un futur widget ou Blueprint de s'y abonner (nœud *Bind Event to On Focus Changed*), comme pour la progression.

**b) Ne prévenir qu'au changement — `SetCurrentFocus`.**
```cpp
void UInteractionComponent::SetCurrentFocus(AActor* NewFocus)
{
    if (NewFocus == CurrentFocus) { return; }   // même cible qu'à l'image d'avant : rien à dire
    CurrentFocus = NewFocus;
    OnFocusChanged.Broadcast(NewFocus);
}
```
`UpdateFocus()` (appelé chaque image par le Tick) fait le sweep puis appelle `SetCurrentFocus(bHit ? Hit.GetActor() : nullptr)`. Le `Broadcast` n'a donc lieu que quand on passe d'un acteur à un autre (ou à rien). Cas important pour le nettoyage : au 4ᵉ essuyage, la preuve se cache et **coupe sa collision** ; à l'image suivante le sweep ne la touche plus → la cible change (vers le mur derrière, ou rien) → `OnFocusChanged` → le prompt se masque. Même résultat qu'avant, sans calcul permanent.

**c) Lire la cible — `GetCurrentFocus()` et `CanFocusPerform()`.** `GetCurrentFocus()` (`BlueprintPure`) renvoie l'acteur visé. `CanFocusPerform(EInteractionType)` regroupe le test que Pull et Grab faisaient chacun de leur côté (« la cible a-t-elle un `UInteractionProfileComponent` qui autorise cette interaction ? ») ; le nettoyage l'utilise aussi pour `Wipe`. Trois utilisateurs concrets : ce n'est pas une abstraction prématurée. Pull et Grab vérifient toujours ensuite que la racine simule la physique : leur comportement est identique.

**d) `GetViewPoint()` remplace `GetAimDirection()` et 4 copies (dette 7).** `GetAimDirection()` n'était appelée nulle part (grep) : supprimée. Le calcul « point de vue du joueur, sinon position de l'acteur » était recopié dans `UpdateFocus`, `Grab` et deux fois dans `UpdateHold`. Il est maintenant dans une seule fonction privée :
```cpp
bool UInteractionComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
    // valeur de secours : position / rotation de l'acteur propriétaire
    OutLocation = OwnerActor ? OwnerActor->GetActorLocation() : FVector::ZeroVector;
    OutRotation = OwnerActor ? OwnerActor->GetActorRotation() : FRotator::ZeroRotator;
    ... // si un PlayerController possède le pawn : GetPlayerViewPoint, return true
    return false;
}
```
Le `bool` renvoyé permet à `UpdateFocus` de garder son ancien comportement (pas de PlayerController → on ne vise rien), alors que `Grab` / `UpdateHold` utilisent la valeur de secours comme avant.

<a id="notion-parametre-sortie-reference"></a>
> **Notion nouvelle — Paramètre de sortie par référence (`FVector& OutLocation`)**
> Une fonction C++ ne renvoie qu'**une** valeur avec `return`. Pour en rendre plusieurs, on passe des variables **par référence** (le `&` après le type) : la fonction écrit directement dans la variable de l'appelant. Convention Unreal : ces paramètres commencent par `Out`. Exemple : `FVector Pos; FRotator Rot; GetViewPoint(Pos, Rot);` → après l'appel, `Pos` et `Rot` sont remplis, et la valeur de retour (`bool`) dit si c'est la vraie caméra. `GetPlayerViewPoint(OutLocation, OutRotation)` du moteur fonctionne pareil. Sans `&`, la fonction travaillerait sur une **copie** et l'appelant ne verrait rien. Un `const FVector&` (référence constante) sert, lui, à éviter une copie sans permettre la modification.

**e) Debug de la visée (`bAfficherDebug`, faux par défaut).** Quand il est coché, `UpdateFocus` dessine chaque image le trajet du sweep : **vert** jusqu'au point touché + une petite sphère de 10 cm (la taille réelle du sweep), **rouge** jusqu'à la portée maximale si rien n'est touché. Durée 0 = une image, donc le trait suit la caméra (voir [`DrawDebugLine`](#notion-ue-log-drawdebug)). C'est le remplaçant du trait vert permanent qu'affichait `UComposantNettoyage` : il est dessiné là où la trace est faite.

**f) Catégories (dette 15).** Les réglages partagés par Pull et Grab n'étaient rangés que sous « Interaction | Pull ». Dans **Détails** de `InteractionComponent`, ils apparaissent désormais sous : **Interaction | Visee** (`Trace Distance`), **Interaction | Tenir** (`Hold Distance`, `Hold Interp Speed`), **Interaction | Debug** (`Afficher Debug`). Les nœuds `Release Grab` et `Is Holding Object` passent dans la catégorie *Interaction | Tenir* du menu des nœuds. Changer une `Category` ne change **que l'affichage** : les valeurs réglées dans `BP_FirstPersonCharacter` et les nœuds déjà posés dans les graphes restent valides.

#### 2.3 `ComposantNettoyage.h` / `.cpp`

**a) Trouver la visée une fois, au BeginPlay (dette 13).** Avant, chaque image : `Cast<ACharacter>(GetOwner())` + `FindComponentByClass<UCameraComponent>()`, et le composant exigeait un `ACharacter` avec une caméra. Maintenant :
```cpp
ComposantInteraction = Proprietaire ? Proprietaire->FindComponentByClass<UInteractionComponent>() : nullptr;
if (!ComposantInteraction) { UE_LOG(LogTemp, Warning, TEXT("... nettoyage inactif.")); return; }
ComposantInteraction->OnFocusChanged.AddDynamic(this, &UComposantNettoyage::GererChangementCible);
```
Le composant marche sur **n'importe quel acteur** qui a aussi un `UInteractionComponent`. S'il n'y en a pas, un message jaune le dit une fois dans l'**Output Log** et tout le reste ne fait rien (chaque fonction teste `ComposantInteraction`) : pas de plantage. Pourquoi c'est sûr au BeginPlay : `InteractionComponent` est créé dans le **constructeur** du personnage, il existe donc déjà ; et l'ordre des BeginPlay des composants n'a pas d'importance ici, on ne lit pas encore sa cible.
`ComposantInteraction` est une `UPROPERTY(Transient)` **privée** : le ramasse-miettes la voit (voir [TObjectPtr](#notion-tobjectptr)), mais elle n'est ni sauvegardée ni visible en Blueprint. `Personnage` et `CameraJoueur` sont supprimés : ils n'étaient pas visibles en Blueprint (simple `UPROPERTY()`), aucun graphe ne pouvait les utiliser.

<a id="notion-transient"></a>
> **Notion nouvelle — `UPROPERTY(Transient)`**
> `Transient` = « ne jamais sauvegarder cette variable ». Une `UPROPERTY` normale est écrite dans le `.uasset` / la carte quand on enregistre (avec sa valeur par défaut ou réglée). Une donnée qui n'a de sens **qu'en jeu** (un pointeur trouvé au BeginPlay, un cache) est marquée `Transient` : elle repart toujours vide au chargement, et n'encombre pas les fichiers. On garde quand même `UPROPERTY` pour que le **ramasse-miettes** connaisse le pointeur.

<a id="notion-adddynamic-endplay"></a>
> **Notion nouvelle — S'abonner en C++ à un delegate : `AddDynamic` / `RemoveDynamic`, et `EndPlay`**
> En Blueprint on s'abonne avec *Bind Event to* (voir [Bind Event](editeur-contenu.md#notion-bind-event)). En C++, l'équivalent pour un delegate **dynamique** est
> `Emetteur->OnFocusChanged.AddDynamic(this, &UComposantNettoyage::GererChangementCible);`
> - `this` = l'objet qui écoute ; `&UComposantNettoyage::GererChangementCible` = l'**adresse de la fonction** à appeler (syntaxe `&Classe::Fonction`).
> - La fonction doit être une **`UFUNCTION()`** (sinon erreur de compilation ou abonnement qui ne marche pas : le delegate dynamique retrouve la fonction **par son nom** via la réflexion) et avoir **les mêmes paramètres** que le delegate (ici `AActor*`).
> - À chaque `Broadcast(Cible)` de l'émetteur, `GererChangementCible(Cible)` est appelée.
> - **`RemoveDynamic`** (mêmes arguments) **désabonne**. On le fait dans **`EndPlay`**, l'inverse de `BeginPlay` : appelée quand le composant quitte le jeu (fin de partie, acteur détruit, changement de niveau). Un delegate dynamique ne rappelle pas un objet détruit (il garde une référence « faible »), mais se désabonner proprement évite d'être appelé pendant la destruction et rend le code symétrique et lisible : *ce que BeginPlay branche, EndPlay le débranche*.
> - On ne s'abonne **qu'une fois**, au BeginPlay : un double abonnement au même couple objet/fonction est une erreur classique (le moteur le signale ou l'ignore, mais il ne faut jamais compter dessus).
> Doc : [Dynamic Delegates](https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-delegates-in-unreal-engine), [Actor Lifecycle (EndPlay)](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-actor-lifecycle).

**b) Le prompt sur événement (dette 1, 5).** Le Tick est supprimé (`bCanEverTick = false`). `GererChangementCible` appelle `MettreAJourTexteInteraction(PeutNettoyerCible())`, avec
```cpp
bool UComposantNettoyage::PeutNettoyerCible() const
{
    return ComposantInteraction && ComposantInteraction->CanFocusPerform(EInteractionType::Wipe);
}
```
Comme la mise à jour n'a lieu qu'au changement de cible, il faut donner l'état de départ au widget quand il arrive : `DefinirWidgetInteraction` appelle aussi `MettreAJourTexteInteraction(PeutNettoyerCible())`. (Au BeginPlay, rien n'est visé : le prompt est masqué, comme son réglage par défaut *Hidden* dans `WBP_Interaction`.)

**c) Essuyer — décision par le profil (dette 2).**
```cpp
if (!PeutNettoyerCible()) { return; }                         // le profil dit « Wipe autorisé » ?
APreuveNettoyable* Preuve = Cast<APreuveNettoyable>(ComposantInteraction->GetCurrentFocus());
if (!Preuve) { return; }                                      // qui sait s'essuyer, aujourd'hui
Preuve->Essuyer();
... OnProgressionNettoyageChanged.Broadcast(Preuve->ProgressionNettoyage);
```
La **décision** vient du profil : décocher *Wipe* sur une preuve l'empêche d'être nettoyée et masque son prompt. Le `Cast` reste, mais seulement pour **exécuter** : `Essuyer()` n'existe que sur `APreuveNettoyable`. Il disparaîtra quand le composant de preuve (T003/T004) portera l'état de nettoyage. Comportement conservé : `Essuyer()` (+0.25, plafonné à 1, disparition à 1.0) puis `Broadcast` de la progression de la preuve, exactement comme avant. Plus de `GetWorld()` non testé : le composant n'en a plus besoin (dette 16).

**d) Le log de progression (dette 16).** `UE_LOG(LogTemp, Warning, ...)` à chaque essuyage devient `UE_LOG(LogTemp, Log, ...)` **seulement si `bAfficherDebug`** est coché sur `ComposantNettoyage` (catégorie *Nettoyage | Debug*). Niveau `Log` = ligne blanche normale au lieu de jaune « attention ».

**e) `ProcessEvent` moins fragile (dette 5, réduite).** Le remplacement par une vraie interface C++ du widget est hors périmètre (fiche). Deux protections :
1. l'appel n'a plus lieu 60 fois/s mais seulement au changement de cible ;
2. **avant** d'appeler, on vérifie que la fonction Blueprint a bien la signature attendue, et on fabrique le bloc de paramètres **à la taille exacte** que la fonction annonce, au lieu d'une `struct` écrite à la main :
```cpp
const FBoolProperty* ParametreAfficher =
    CastField<FBoolProperty>(Fonction->FindPropertyByName(TEXT("Afficher")));
if (Fonction->NumParms != 1 || !ParametreAfficher || !ParametreAfficher->HasAnyPropertyFlags(CPF_Parm))
{
    UE_LOG(LogTemp, Warning, TEXT("... AfficherInteraction doit avoir un seul parametre booleen 'Afficher'."));
    return;
}
uint8* Parametres = static_cast<uint8*>(FMemory_Alloca(Fonction->ParmsSize));
FMemory::Memzero(Parametres, Fonction->ParmsSize);
ParametreAfficher->SetPropertyValue_InContainer(Parametres, Afficher);
WidgetInteraction->ProcessEvent(Fonction, Parametres);
```
Résultat : si quelqu'un renomme le paramètre ou en ajoute un dans `WBP_Interaction`, le prompt ne s'affiche plus **et un message jaune l'explique** dans l'Output Log, au lieu d'une lecture mémoire hors limites. Renommer la **fonction** elle-même reste silencieux (`FindFunction` renvoie `nullptr`), comme avant.

<a id="notion-signature-ufunction"></a>
> **Notion nouvelle — Lire la signature d'une `UFunction` (`FProperty`, `CastField`, `NumParms`, `ParmsSize`, `FMemory_Alloca`)**
> Grâce à la réflexion, une `UFunction` (la description d'une fonction, renvoyée par `FindFunction`) connaît ses paramètres :
> - `NumParms` = nombre de paramètres (valeur de retour comprise) ; `ParmsSize` = taille en octets du bloc de paramètres que `ProcessEvent` attend.
> - Chaque paramètre est une **`FProperty`** (description d'une variable : nom, type, position dans le bloc). `FindPropertyByName(TEXT("Afficher"))` la retrouve par son nom ; `CastField<FBoolProperty>(...)` vérifie que c'est un booléen (c'est le `Cast` des `FProperty`, qui ne sont pas des `UObject`) ; le drapeau `CPF_Parm` confirme que c'est un paramètre et pas une variable locale de la fonction.
> - `SetPropertyValue_InContainer(Bloc, Valeur)` écrit la valeur **au bon endroit** du bloc, d'après la description de la propriété : on ne devine plus la disposition mémoire.
> - `FMemory_Alloca(Taille)` réserve une zone mémoire temporaire **sur la pile** (libérée automatiquement à la fin de la fonction, aucun `delete` à faire) ; `FMemory::Memzero` la remplit de zéros.
> C'est la façon dont le moteur lui-même prépare les appels de fonctions Blueprint. Ça reste un appel « par nom » : la solution propre (classe C++ parente du widget avec un `BlueprintImplementableEvent`) est prévue avec l'UI de feedback.
> Doc : [UFunction (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObject/UFunction), [FProperty (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObject/FProperty).

`GetNameSafe(Objet)` (utilisé dans les messages) renvoie le nom de l'objet, ou `"None"` s'il est nul, sans planter.

**f) Autres nettoyages (dette 15).** `WidgetInteraction` passe de `BlueprintReadWrite` à **`BlueprintReadOnly`** : on ne peut plus le changer que par `DefinirWidgetInteraction` (qui, elle, pousse l'état du prompt). J'ai vérifié qu'aucun Blueprint n'utilise un nœud *Set Widget Interaction* (le nom de la variable n'apparaît pas dans `BP_FirstPersonCharacter.uasset`, seul `DefinirWidgetInteraction` y est). `#include "Blueprint/UserWidget.h"` passe du `.h` au `.cpp` (déclaration anticipée `class UUserWidget;` dans le `.h`, voir [Déclaration anticipée](#notion-declaration-anticipee)) ; `StructOnScope.h`, `Character.h`, `CameraComponent.h`, `World.h`, `DrawDebugHelpers.h` retirés (plus utilisés) ; commentaires du modèle retirés.

#### 2.4 `PersonnageNettoyeur.h` / `.cpp`
- **`TenterNettoyage()` supprimée (dette 4)** : vide, et T000 a confirmé qu'aucun Blueprint ne l'appelle (le seul « TenterNettoyage » du graphe est celui de `ComposantNettoyage`). Effet visible : dans le menu des nœuds de `BP_FirstPersonCharacter`, il n'y a plus deux « Tenter Nettoyage » (piège T000 §2.9 n° 4).
- **`BeginPlay`, `Tick`, `SetupPlayerInputComponent` supprimées (dette 15)** : elles ne faisaient qu'appeler `Super::`. Sans redéfinition, c'est directement la version du parent `ACharacter` qui s'exécute : **même comportement**. Les entrées sont gérées par l'Event Graph (Enhanced Input), pas par `SetupPlayerInputComponent`. `#include "Components/InputComponent.h"` retiré.
- `CanJumpInternal_Implementation` (pas de saut en tenant un objet) inchangée.

#### 2.5 Nouvelle chronologie (remplace les lignes correspondantes de T000 §2.8)
| Moment | Qui | Fait quoi |
|---|---|---|
| `BeginPlay` des composants | `UComposantNettoyage` | trouve `InteractionComponent`, s'abonne à `OnFocusChanged` |
| `BeginPlay` du personnage (Blueprint) | Event Graph | `DefinirWidgetInteraction(widget)` → pousse l'état initial du prompt (masqué) |
| **Chaque image** | `UInteractionComponent` | **le** sweep → si la cible a changé : `OnFocusChanged.Broadcast(cible)` ; trait de debug si `bAfficherDebug` |
| Cible changée | `UComposantNettoyage::GererChangementCible` | `CanFocusPerform(Wipe)` → `AfficherInteraction(true/false)` du widget |
| Appui **E** | `UComposantNettoyage::TenterNettoyage` | profil `Wipe` ? → `Essuyer()` → `Broadcast(progression)` (log si `bAfficherDebug`) |
| R / clic gauche | `Pull()` / `Grab()` | inchangés (via `CanFocusPerform`) |

### 3. Configuration
Aucune (ni `.Build.cs`, ni `.ini`, ni `.uproject`). Le module dépend déjà de `UMG` pour `UUserWidget`.

### 4. Étapes dans l'éditeur

**a) Vérification du profil de `BP_PreuveNettoyable` (faite, sans éditeur).** L'éditeur était fermé (outils MCP indisponibles). J'ai cherché le texte `AllowedInteractions` dans tous les `.uasset` / `.umap` de `Content/` : il n'apparaît que dans `BP_ObjetPull_Test` et `BP_ObjetGrab_Test1`. Cela veut dire que `BP_PreuveNettoyable` et les preuves placées dans les niveaux **ne modifient pas** la liste : ils héritent de la valeur du constructeur C++ `APreuveNettoyable`, **[Wipe]** (Unreal n'enregistre dans un asset que ce qui diffère du parent). Le nettoyage continue donc de fonctionner. **Pour le vérifier toi-même :** ouvre `Content/Nettoyeur/Preuves/BP_PreuveNettoyable` → panneau **Composants** → `ProfilInteractions` → **Détails** → **Interactions** → *Allowed Interactions* : un élément **Essuyer**. Fais de même sur la preuve placée dans `Lvl_FirstPerson` (sélectionne-la dans l'**Organiseur (Outliner)**, composant `ProfilInteractions`) : pas de flèche jaune « réinitialiser » à côté de la liste = valeur héritée.

**b) B1 — Nettoyer le graphe de `BP_FirstPersonCharacter` (à faire par toi, je ne modifie pas les Blueprints).** Ces nœuds ne sont jamais exécutés ou n'affichent que du debug ; les retirer ne change pas le jeu. Fais un commit avant si tu veux pouvoir revenir en arrière.
1. Ouvre `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` → onglet **Event Graph**.
2. Trouve le nœud rouge **IA_Essuyer** (Ctrl+F → `IA_Essuyer`). **Ne touche pas** à lui, ni à *Get ComposantNettoyage*, ni à *Tenter Nettoyage* : c'est le nettoyage qui marche.
3. À côté se trouve le **bloc mort** : *Get FirstPersonCamera*, *Get World Location*, *Get Forward Vector*, *Multiply* (B = 300), *Add*, **Line Trace By Channel** (sa broche exec d'entrée, à gauche, n'a aucun fil), *Break Hit Result* et **Print String** « Touche E détécter ». Sélectionne ces 8 nœuds : maintiens **Ctrl** et clique sur chacun (ou trace un rectangle de sélection autour s'ils sont groupés, puis **Ctrl+clic** sur un nœud vivant pour le retirer de la sélection s'il a été pris).
4. Vérifie avant de supprimer : aucun des nœuds sélectionnés ne doit être *IA_Essuyer* / *Tenter Nettoyage* / *Get ComposantNettoyage*. Appuie sur **Suppr (Delete)**.
5. Variable `NewVar` (optionnel, recommandé) : panneau **Mon Blueprint (My Blueprint)** → *Variables* → clic droit sur **NewVar** → **Renommer (Rename)** → `WidgetInteraction` → Entrée. Les nœuds *Set* / *Get* qui l'utilisent sont renommés automatiquement.
6. **Compiler** puis **Enregistrer** (boutons en haut à gauche).
7. Ouvre `Content/Nettoyeur/WBP_Interaction` → onglet **Graphe** → **Mon Blueprint** → *Fonctions* → double-clic sur **MettreAJourProgression**.
8. La chaîne est : entrée *MettreAJourProgression* → **Print String** « (Fonction Appelee) » → *Set Percent* → **Print String** (texte ← *To String (Float)*). Il faut retirer les deux Print String **sans couper la chaîne** :
   - Tire un fil de la broche **then** (exec sortie) du nœud d'entrée *MettreAJourProgression* vers la broche **exec d'entrée** de *Set Percent* (ce nouveau fil remplace l'ancien, qui allait au premier Print String).
   - Sélectionne le premier **Print String** → **Suppr**.
   - Sélectionne le second **Print String** et le nœud **To String (Float)** qui l'alimente → **Suppr**. *Set Percent* devient le dernier nœud : c'est normal.
   - Vérifie que *Set Percent* a toujours **Target** ← *BarProgression* et **In Percent** ← *Progression*.
9. **Compiler** → **Enregistrer**.
10. Test rapide : Play, essuie une preuve 4 fois : la barre avance, plus aucun texte bleu en haut à gauche de l'écran.

**c) Réglages de debug (pour QA / toi, ne pas enregistrer cochés).**
- Ligne de visée : `BP_FirstPersonCharacter` → **Composants** → `InteractionComponent` → **Détails** → **Interaction | Debug** → cocher **Afficher Debug**.
- Journal de progression : composant `ComposantNettoyage` → **Détails** → **Nettoyage | Debug** → cocher **Afficher Debug**. Les lignes « Progression nettoyage : 0.250000 » apparaissent dans **Fenêtre (Window) → Journal de sortie (Output Log)**.

### 5. Compilation et tests
- **Compilation :** éditeur fermé, depuis PowerShell : `Build.bat NettoyeurEditor Win64 Development -Project=... -WaitMutex` (commande de `CLAUDE.md` §6). UHT : 7 fichiers générés ; 7 compilations + 2 liens. **Résultat : `Succeeded`, 0 erreur, 0 avertissement** (recherche de « warning » / « error » dans `%LOCALAPPDATA%\UnrealBuildTool\Log.txt` : aucune occurrence hors lignes d'information de la chaîne d'outils). Aucune erreur rencontrée.
- **Tests en jeu : non réalisés par moi** (l'éditeur était fermé, pas d'outil MCP). Procédure pour QA dans la fiche T001.
- Contrôles faits : `grep` — plus aucun `GetAimDirection`, `CameraJoueur`, `Personnage` (membre), `TenterNettoyage` côté personnage ; une seule trace de visée (`SweepSingleByChannel` dans `UpdateFocus`) ; fichiers en UTF-8 sans BOM, fins de ligne CRLF.

### 6. Git
- Branche : `tache/T001-unifier-visee` (déjà active). **Aucun commit** (consigne : l'orchestrateur commite après QA et validation). Message proposé : `T001: unifier la visée et faire passer le nettoyage par le profil`.

### 7. Résultat et points ouverts
- ✅ Compilation propre. Code prêt pour QA ; comportement en jeu **à vérifier** (non testé).
- ⚠️ Différence attendue mais à surveiller : le prompt et l'essuyage utilisent maintenant le **sweep sphère de 10 cm** au lieu d'un rayon fin : au bord d'une preuve, le prompt peut apparaître un peu plus tôt qu'avant. Même portée (300, désormais réglée par `Trace Distance`).
- ⚠️ Un acteur qui a *Wipe* dans son profil mais **n'est pas** un `APreuveNettoyable` affiche le prompt mais E ne fait rien (aucun cas aujourd'hui). Disparaîtra avec le composant de preuve (T003/T004).
- Dette 15 restante (hors fichiers autorisés) : `ClampMin/ClampMax` sur `ProgressionNettoyage` (`PreuveNettoyable.h`). Le `.h` du personnage inclut encore `InteractionComponent.h` / `PhysicsHandleComponent.h` au lieu de déclarations anticipées (sans effet, laissé pour ne pas élargir).
- Pour `editeur-contenu` / le développeur : étapes B1 du §4.b. Aucun asset à créer.
- Proposition pour l'orchestrateur (`00_etat-projet.md`) : dette 1, 2, 4, 7, 13, 16 → traitées ; 5 → réduite (reste le remplacement du `ProcessEvent`, avec l'UI de feedback) ; 15 → partiellement traitée.

---

## T000 (partie B) — Documenter le code C++ existant et corriger l'encodage de `InteractionTypes.h` — 2026-11-11

**Objectif :** expliquer, après coup, comment fonctionne chaque classe C++ du prototype et comment elles collaborent en jeu, pour que les tâches T001+ partent d'une base comprise. Amorcer la section C++ de `doc/notions.md`. Corriger l'affichage de « Traîner » dans l'éditeur.
**Étape du GDD :** préalable (§10.1 : « le code actuel doit être examiné avant de choisir les signatures définitives »).
**Branche :** `tache/T000-verification-existant`

> Cette partie complète la [partie A (editeur-contenu)](editeur-contenu.md#t000-partie-a--vérifier-la-config-éditeur-et-documenter-lexistant--2026-11-11), qui décrit **côté éditeur** comment les Blueprints utilisent ce code (composants, graphes, widget). Je ne la répète pas : je mets des liens vers ses points.
> **Aucune dette technique n'a été corrigée** (hors périmètre, T001+). La seule modification de code est la conversion d'encodage de `InteractionTypes.h`.

### 1. Fichiers créés / modifiés
- `Source/Nettoyeur/InteractionTypes.h` — modifié — **réencodé de Windows-1252 en UTF-8** (sans BOM). Seul le « î » de « Traîner » change d'octets ; aucun caractère de code ne change (détail §3).
- `doc/agents/gameplay-cpp.md` — modifié — cette entrée.
- `doc/notions.md` — modifié — section « C++ Unreal » remplie ; les autres sections (notions éditeur de la partie A) ne sont pas touchées.
- `doc/taches/T000-verification-et-doc-existant.md` — modifié — statut « Prêt pour QA » et liste des vérifications QA.

Fichiers **lus en entier** sans modification : `PersonnageNettoyeur.h/.cpp`, `InteractionComponent.h/.cpp`, `InteractionProfileComponent.h/.cpp`, `InteractionTypes.h/.cpp`, `ComposantNettoyage.h/.cpp`, `PreuveNettoyable.h/.cpp`, `Nettoyeur.Build.cs`.

### 2. Implémentation du code (documentation rétroactive)

#### 2.0 Vue d'ensemble : qui possède quoi

```
BP_FirstPersonCharacter  (Blueprint, parent C++ APersonnageNettoyeur)
├─ PhysicsHandle         UPhysicsHandleComponent   créé en C++ (constructeur du personnage)
├─ InteractionComponent  UInteractionComponent     créé en C++ ; reçoit le PhysicsHandle
└─ ComposantNettoyage    UComposantNettoyage       ajouté dans le Blueprint (pas en C++)
        │ reçoit WBP_Interaction au BeginPlay (DefinirWidgetInteraction)
        │ diffuse OnProgressionNettoyageChanged → Custom Event du Blueprint

BP_PreuveNettoyable      (Blueprint, parent C++ APreuveNettoyable)
├─ MeshPreuve            UStaticMeshComponent      racine, créé en C++
└─ ProfilInteractions    UInteractionProfileComponent  [Wipe], créé en C++

BP_ObjetPull_Test        (Blueprint, parent Actor)
├─ StaticMesh            racine, Simulate Physics
└─ InteractionProfile    UInteractionProfileComponent  [Pull], ajouté en Blueprint
```

Il y a **deux chaînes indépendantes** qui ne se parlent pas :
1. **Nettoyage** : `UComposantNettoyage` → `APreuveNettoyable` (reconnaît la preuve par sa **classe**).
2. **Manipulation physique** (Pull / Grab) : `UInteractionComponent` → `UInteractionProfileComponent` de la cible → `UPhysicsHandleComponent`.

Le seul point commun est l'enum `EInteractionType` : la preuve déclare `Wipe` dans son profil, mais **personne ne lit ce `Wipe`** (dette n° 2).

---

#### 2.1 Anatomie commune d'une classe Unreal (vaut pour les 6 fichiers)

Prenons l'en-tête de `PreuveNettoyable.h` :

```cpp
#pragma once                         // n'inclure ce fichier qu'une fois par compilation
#include "CoreMinimal.h"             // types de base d'Unreal (FVector, TArray, FString…)
#include "GameFramework/Actor.h"     // la classe parente AActor
#include "PreuveNettoyable.generated.h"  // code généré : TOUJOURS le dernier include

class UStaticMeshComponent;          // déclaration anticipée (voir notion)

UCLASS()                             // « cette classe fait partie du système de réflexion »
class NETTOYEUR_API APreuveNettoyable : public AActor
{
    GENERATED_BODY()                 // insère le code généré par UHT
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nettoyage",
        meta = (ClampMin = "0.01", ClampMax = "1.0"))
    float ProgressionParEssuyage = 0.25f;

    UFUNCTION(BlueprintCallable, Category = "Nettoyage")
    void Essuyer();
};
```

<a id="notion-reflexion-uht"></a>
> **Notion nouvelle — Réflexion, Unreal Header Tool (UHT) et `.generated.h`**
> Le C++ ne sait pas, à l'exécution, quelles variables et fonctions possède une classe. Unreal ajoute ce savoir : c'est le **système de réflexion**. Avant le compilateur C++, un outil, **Unreal Header Tool (UHT)**, lit tous les `.h`, repère les macros `UCLASS`, `UPROPERTY`, `UFUNCTION`, `UENUM`… et **génère** du code C++ supplémentaire dans `Intermediate/.../NomDuFichier.generated.h` et `.gen.cpp`. C'est grâce à ce code que l'éditeur affiche tes variables dans **Détails**, que les Blueprints voient tes fonctions, que la sauvegarde et le ramasse-miettes fonctionnent.
> Conséquences pratiques : (1) `#include "X.generated.h"` doit être **le dernier include** du `.h` ; (2) ajouter/retirer une `UPROPERTY`, une `UFUNCTION` ou changer un `UMETA` oblige UHT à régénérer : **Live Coding ne suffit pas, il faut fermer l'éditeur et recompiler** (c'est le cas de la correction d'encodage de cette tâche) ; (3) UHT lit les fichiers en **UTF-8** : un accent mal encodé dans un `UMETA(DisplayName = "...")` se retrouve mal affiché dans l'éditeur.
> Doc : [Reflection System](https://dev.epicgames.com/documentation/en-us/unreal-engine/reflection-system-in-unreal-engine), [Unreal Header Tool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-header-tool-for-unreal-engine).

<a id="notion-uclass-uproperty-ufunction"></a>
> **Notion nouvelle — `UCLASS`, `UPROPERTY`, `UFUNCTION`**
> Ce sont des **macros d'annotation** lues par UHT. Elles ne changent rien au C++ lui-même ; elles disent à Unreal quoi exposer.
> - **`UCLASS(...)`** devant une classe : la rend connue d'Unreal (Blueprint possible, apparaît dans les listes de classes). Exemples de spécificateurs vus ici : `ClassGroup = (Custom)` (rubrique « Custom » du menu **+ Ajouter**) et `meta = (BlueprintSpawnableComponent)` (le composant peut être ajouté dans un Blueprint avec **+ Ajouter** — c'est ce qui a permis d'ajouter `ComposantNettoyage` et `InteractionProfile` à la main).
> - **`UPROPERTY(...)`** devant une variable membre. Spécificateurs rencontrés :
>   - `EditAnywhere` : modifiable dans **Détails**, sur le Blueprint (Class Defaults) **et** sur chaque instance placée dans le niveau. `VisibleAnywhere` : affichée mais grisée (pour un pointeur de composant, cela permet quand même de cliquer le composant et de régler **ses** propriétés).
>   - `BlueprintReadOnly` : lisible dans un graphe (nœud *Get*), pas modifiable. `BlueprintReadWrite` : *Get* et *Set*.
>   - `BlueprintAssignable` : pour un delegate, autorise *Bind Event to…* en Blueprint (voir [delegate](#notion-delegate-dynamique-multicast)).
>   - `Category = "Interaction|Pull"` : rubrique dans **Détails** et dans le menu des nœuds ; `|` crée une sous-rubrique.
>   - `meta = (ClampMin = "1.0", ClampMax = "...")` : bornes imposées à la saisie dans l'éditeur (le C++ peut toujours écrire une autre valeur).
>   - `UPROPERTY()` **vide** (ex. `CurrentFocus`, `PhysicsHandle` privés de `UInteractionComponent`) : rien n'est exposé, mais le **ramasse-miettes** (garbage collector) connaît le pointeur — voir [TObjectPtr](#notion-tobjectptr).
> - **`UFUNCTION(...)`** devant une fonction membre : `BlueprintCallable` = nœud avec broches d'exécution (il « fait » quelque chose, ex. *Tenter Nettoyage*) ; `BlueprintPure` = nœud **sans** broche d'exécution, qui ne doit rien modifier (ex. *Can Perform*, *Is Holding Object*, *Est Nettoyee*) — voir les nœuds purs dans la [notion Event Graph](editeur-contenu.md#notion-event-graph). `UFUNCTION()` vide (ex. `MettreAJourTexteInteraction`) : connue de la réflexion mais pas visible en Blueprint.
> Doc : [Properties](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-uproperties), [Property Specifiers](https://dev.epicgames.com/documentation/en-us/unreal-engine/property-specifiers), [UFunctions](https://dev.epicgames.com/documentation/en-us/unreal-engine/ufunctions-in-unreal-engine), [Class Specifiers](https://dev.epicgames.com/documentation/en-us/unreal-engine/class-specifiers), [Metadata Specifiers](https://dev.epicgames.com/documentation/en-us/unreal-engine/metadata-specifiers-in-unreal-engine).

<a id="notion-generated-body"></a>
> **Notion nouvelle — `GENERATED_BODY()` et la macro `NETTOYEUR_API`**
> `GENERATED_BODY()` est la **première ligne** de toute classe ou struct annotée : UHT la remplace par le code généré (constructeurs internes, informations de type, fonction `StaticClass()` qui permet d'écrire `UInteractionComponent::StaticClass()`…). Sans elle, la compilation échoue.
> `NETTOYEUR_API` (entre `class` et le nom) dit « cette classe est **exportée** par le module `Nettoyeur` » : un autre module (un plugin, un module d'éditeur) pourra l'utiliser. Le nom vient du module (`NOMMODULE_API`).
> Doc : [Objects](https://dev.epicgames.com/documentation/en-us/unreal-engine/objects-in-unreal-engine), [Gameplay Classes](https://dev.epicgames.com/documentation/en-us/unreal-engine/gameplay-classes-in-unreal-engine).

<a id="notion-prefixes"></a>
> **Notion nouvelle — Préfixes des types Unreal (`A`, `U`, `F`, `E`, `T`)**
> Unreal impose un préfixe selon la nature du type : **`A`** = Actor (objet placé dans le monde : `APreuveNettoyable`, `APersonnageNettoyeur`) ; **`U`** = UObject qui n'est pas un acteur (composants : `UInteractionComponent`, widget : `UUserWidget`) ; **`F`** = struct ou type « valeur » (`FVector`, `FHitResult`, `FRotator`, et notre delegate `FOnProgressionNettoyageChanged`) ; **`E`** = enum (`EInteractionType`) ; **`T`** = template (`TArray`, `TObjectPtr`). UHT **refuse** une `UCLASS` dérivée d'`AActor` qui ne commence pas par `A`.
> Doc : [Coding Standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine).

<a id="notion-tobjectptr"></a>
> **Notion nouvelle — `TObjectPtr<T>` et le ramasse-miettes**
> Les objets Unreal (`UObject`, donc acteurs et composants) sont détruits par un **ramasse-miettes** (garbage collector, GC) : périodiquement, Unreal supprime les objets que plus rien ne référence. Il ne « voit » une référence que si elle est dans une **`UPROPERTY`**. Un pointeur membre **sans** `UPROPERTY` vers un `UObject` peut donc pointer vers un objet détruit (pointeur « pendant » → plantage).
> `TObjectPtr<UInteractionComponent>` est, depuis UE5, la façon recommandée d'écrire un **pointeur membre** vers un `UObject` dans une `UPROPERTY`. En jeu packagé, c'est exactement un pointeur brut ; dans l'éditeur, il ajoute du suivi d'accès et du chargement différé. On l'utilise comme un pointeur : `InteractionComponent->SetPhysicsHandle(...)`, `if (!CurrentFocus)`. Pour les **paramètres et variables locales**, on garde des pointeurs bruts (`UPrimitiveComponent* Primitive`).
> Doc : [UE5 Migration Guide (TObjectPtr)](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-migration-guide), [Object Handling / GC](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-object-handling-in-unreal-engine).

<a id="notion-declaration-anticipee"></a>
> **Notion nouvelle — Déclaration anticipée (`class UStaticMeshComponent;`)**
> Dans un `.h`, écrire `class UStaticMeshComponent;` dit au compilateur « ce type existe » **sans inclure** son en-tête. C'est suffisant tant qu'on ne manipule qu'un **pointeur** vers lui. Le vrai `#include` est fait dans le `.cpp`, là où on appelle ses fonctions. Avantage : moins de fichiers recompilés quand un en-tête change. On le voit dans `PreuveNettoyable.h`, `InteractionComponent.h`, `ComposantNettoyage.h` ; `PersonnageNettoyeur.h` inclut au contraire directement `InteractionComponent.h` et `PhysicsHandleComponent.h` (ça marche, c'est juste plus lourd).

<a id="notion-modules-build-cs"></a>
> **Notion nouvelle — Module et `Nettoyeur.Build.cs`**
> Le code du jeu est un **module** nommé `Nettoyeur` (`Source/Nettoyeur/`). Son fichier `Nettoyeur.Build.cs` (en C#) dit à l'outil de compilation (Unreal Build Tool) **de quels autres modules du moteur** il dépend. Ici : `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `UMG`. `UMG` est là parce que `ComposantNettoyage.h` utilise `UUserWidget`. Si on inclut un en-tête d'un module absent de cette liste, on obtient une erreur d'édition de liens (« unresolved external symbol »). Pas de modification dans cette tâche.
> Doc : [Modules](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules), [Module Properties](https://dev.epicgames.com/documentation/en-us/unreal-engine/module-properties-in-unreal-engine).

---

#### 2.2 `InteractionTypes.h` / `.cpp` — la liste des interactions

```cpp
UENUM(BlueprintType)
enum class EInteractionType : uint8
{
    Interact UMETA(DisplayName = "Interagir"),
    Wipe     UMETA(DisplayName = "Essuyer"),
    Grab     UMETA(DisplayName = "Saisir"),
    Pull     UMETA(DisplayName = "Tirer"),
    Drag     UMETA(DisplayName = "Traîner"),
    ...      // Push, Launch, Open, Close, Hide
};
```

- Une simple **liste de noms** : ce que le jeu sait reconnaître comme interaction. Aucune logique.
- Utilisées réellement aujourd'hui : `Wipe` (déclaré par la preuve, jamais testé), `Grab` et `Pull` (testés par `UInteractionComponent`). Les 7 autres ne sont lues par aucun code.
- `InteractionTypes.cpp` est vide (un simple `#include`) : il n'est pas nécessaire pour un enum, mais il est inoffensif.

<a id="notion-uenum"></a>
> **Notion nouvelle — `UENUM`, `enum class` et `UMETA(DisplayName)`**
> Un **enum** est un type qui ne peut prendre qu'une valeur parmi une liste fixe (`EInteractionType::Pull`). `enum class` (C++11) oblige à écrire le préfixe `EInteractionType::` et empêche de le confondre avec un entier. `: uint8` stocke la valeur sur 1 octet (obligatoire pour un enum exposé aux Blueprints).
> `UENUM(BlueprintType)` le rend utilisable en Blueprint et dans **Détails** (liste déroulante, ex. *Allowed Interactions* du profil). `UMETA(DisplayName = "Tirer")` change seulement le **texte affiché** dans l'éditeur : dans le code, la valeur s'appelle toujours `Pull`. C'est ce texte qui s'affichait « Tra�ner » à cause de l'encodage (§3).
> Doc : [Metadata Specifiers (UMETA)](https://dev.epicgames.com/documentation/en-us/unreal-engine/metadata-specifiers-in-unreal-engine), [Reflection System](https://dev.epicgames.com/documentation/en-us/unreal-engine/reflection-system-in-unreal-engine).

---

#### 2.3 `InteractionProfileComponent.h` / `.cpp` — « ce que cet objet accepte »

- Composant **sans position** (`UActorComponent`) qu'on attache à un acteur interactif.
- Une seule donnée : `TArray<EInteractionType> AllowedInteractions` (`EditAnywhere` → on coche les interactions dans **Détails**, catégorie *Interactions*).
- Une seule fonction : `CanPerform(Interaction)` = `AllowedInteractions.Contains(Interaction)`, `BlueprintPure`.
- `PrimaryComponentTick.bCanEverTick = false` : il ne fait rien à chaque image (bonne pratique : pas de Tick si inutile).
- C'est le « mécanisme équivalent » à `IInteractable` retenu par la décision **D002**.
- Utilisé par : `UInteractionComponent::Pull()` et `Grab()` (lu sur la **cible** via `FindComponentByClass`) ; créé en C++ dans `APreuveNettoyable` (avec `Wipe`) ; ajouté en Blueprint sur les objets de test ([partie A, point 6](editeur-contenu.md#point-6--réglages-des-objets-de-test)).

<a id="notion-actor-component"></a>
> **Notion nouvelle — Actor Component (`UActorComponent` vs `USceneComponent`)**
> Un **composant** est une brique de comportement réutilisable qu'on attache à un acteur (voir aussi le [panneau Composants](editeur-contenu.md#notion-composants-herites)). En C++ il y en a deux familles :
> - **`UActorComponent`** : pure logique, **sans position** dans le monde (`UInteractionComponent`, `UComposantNettoyage`, `UInteractionProfileComponent`, `UPhysicsHandleComponent`). Il apparaît sous l'arbre dans le panneau Composants.
> - **`USceneComponent`** (et ses enfants `UPrimitiveComponent`, `UStaticMeshComponent`, `UCameraComponent`…) : **a une position**, peut être attaché à un parent, et pour les « primitives », a une forme visible / une collision / de la physique.
> Un composant connaît son acteur par `GetOwner()`, et on retrouve un composant sur un acteur par `Acteur->FindComponentByClass<UTypeDuComposant>()` (renvoie le **premier** trouvé, ou `nullptr`). Avantage : la même brique (le profil) sert sur une preuve, une caisse, une porte… sans héritage commun.
> Doc : [Components](https://dev.epicgames.com/documentation/en-us/unreal-engine/components-in-unreal-engine).

<a id="notion-tarray"></a>
> **Notion nouvelle — `TArray`**
> Le tableau dynamique d'Unreal (équivalent de `std::vector`) : `Add(x)` ajoute, `Contains(x)` teste la présence, `Num()` donne la taille, on le parcourt avec `for (const FHitResult& Hit : GroundHits)`. Dans une `UPROPERTY`, l'éditeur l'affiche comme une liste avec un bouton **+**.
> Doc : [Array Containers](https://dev.epicgames.com/documentation/en-us/unreal-engine/array-containers-in-unreal-engine).

---

#### 2.4 `PreuveNettoyable.h` / `.cpp` — la tache à nettoyer

**Constructeur** (`APreuveNettoyable()`) :
1. `PrimaryActorTick.bCanEverTick = false` : la preuve ne « tique » pas, elle ne fait que réagir.
2. `MeshPreuve = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshPreuve"))` puis `SetRootComponent(MeshPreuve)` : le mesh devient la **racine** (c'est lui que la trace du nettoyage touche ; son mesh, son matériau et sa collision *BlockAllDynamic* sont réglés dans le Blueprint, [partie A point 6](editeur-contenu.md#point-6--réglages-des-objets-de-test)).
3. `ProfilInteractions = CreateDefaultSubobject<UInteractionProfileComponent>(...)` puis `AllowedInteractions.Add(EInteractionType::Wipe)` : la preuve **déclare** accepter l'essuyage.

**Données :** `ProgressionParEssuyage` (0.25, réglable, bornée 0.01–1) et `ProgressionNettoyage` (0 → 1, `VisibleAnywhere` : on la voit évoluer dans **Détails** pendant le jeu, sur l'instance sélectionnée).

**`Essuyer()`** : si déjà nettoyée, ne fait rien ; sinon `ProgressionNettoyage = FMath::Clamp(Progression + ParEssuyage, 0, 1)` puis `MettreAJourEtatNettoyage()`. `FMath::Clamp(v, min, max)` force `v` à rester entre `min` et `max` : 0.25 × 4 = 1.0, jamais 1.25.

**`MettreAJourEtatNettoyage()`** : à 100 %, `SetActorHiddenInGame(true)` (plus dessinée) et `SetActorEnableCollision(false)` (plus touchée par les traces ni par le joueur). L'acteur **existe toujours** (il n'est pas détruit) : c'est ce qui permettra plus tard de l'interroger pour le score — mais aujourd'hui l'« état » (nettoyée) et l'« apparence » (cachée) sont la même chose (dette n° 3, GDD §5.2).

**`EstNettoyee()`** : `ProgressionNettoyage >= 1.0f`, `BlueprintPure`.

Ce que la preuve **ne fait pas** : elle ne prévient personne quand elle change (pas d'événement propre). C'est `UComposantNettoyage` qui diffuse la progression à sa place.

<a id="notion-createdefaultsubobject"></a>
> **Notion nouvelle — `CreateDefaultSubobject` et le constructeur d'une classe Unreal**
> `CreateDefaultSubobject<UType>(TEXT("Nom"))` crée un **composant par défaut** de l'acteur. Il ne s'appelle **que dans le constructeur**. Le nom doit être unique dans l'acteur : c'est lui qui apparaît dans le panneau Composants (« MeshPreuve », « ProfilInteractions »), marqué *hérité* dans le Blueprint enfant.
> Attention, le constructeur C++ d'une classe Unreal **n'est pas le début de la partie** : Unreal l'exécute aussi au chargement de l'éditeur pour fabriquer l'**objet par défaut de la classe** (CDO, Class Default Object — c'est ce qu'on voit dans *Class Defaults*), puis chaque instance est **copiée** de ce modèle. On y met donc seulement la **construction** (composants, valeurs par défaut), jamais de logique de jeu (pas de trace, pas d'accès au monde) : celle-ci va dans `BeginPlay()`.
> Doc : [CreateDefaultSubobject (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObject/UObject/CreateDefaultSubobject), [Objects](https://dev.epicgames.com/documentation/en-us/unreal-engine/objects-in-unreal-engine).

<a id="notion-text-fname"></a>
> **Notion nouvelle — `TEXT("...")` et `FName`**
> `TEXT("MeshPreuve")` transforme un texte en chaîne de **caractères larges** (le format interne d'Unreal) ; on l'utilise pour toute chaîne littérale passée au moteur (`UE_LOG`, noms de composants). `FName` est un **identifiant** (nom de composant, de fonction, d'os) : stocké une fois dans une table et comparé très vite, mais insensible à la casse et non modifiable. `NAME_None` = « aucun nom » (vu dans `GrabComponentAtLocationWithRotation(Primitive, NAME_None, ...)` : « aucun os particulier »). Pour le texte affiché au joueur, on utilisera `FText` (traduisible).
> Doc : [String Handling](https://dev.epicgames.com/documentation/en-us/unreal-engine/string-handling-in-unreal-engine), [FName](https://dev.epicgames.com/documentation/en-us/unreal-engine/fname-in-unreal-engine).

---

#### 2.5 `PersonnageNettoyeur.h` / `.cpp` — le personnage

Parent C++ de `BP_FirstPersonCharacter` ([partie A, point 1](editeur-contenu.md#point-1--classe-parente-de-bp_firstpersoncharacter)). Il hérite d'`ACharacter` (capsule, mesh, `CharacterMovement` : marche, saut, gravité).

**Constructeur :**
```cpp
PrimaryActorTick.bCanEverTick = false;   // le personnage lui-même ne tique pas
PhysicsHandle        = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));
InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComponent"));
InteractionComponent->SetPhysicsHandle(PhysicsHandle);   // « injection » du handle
```
Le personnage **possède** le Physics Handle et le **prête** au composant d'interaction. Ce lien est fait dans le constructeur, entre deux composants par défaut : Unreal recopie correctement ce genre de référence quand il crée chaque instance à partir du CDO, c'est pourquoi ça marche dans `BP_FirstPersonCharacter`.

**`CanJumpInternal_Implementation()`** : seule vraie logique du personnage.
```cpp
return (!InteractionComponent || !InteractionComponent->IsHoldingObject())
    && Super::CanJumpInternal_Implementation();
```
→ **on ne peut pas sauter en tenant un objet** (Pull ou Grab). `ACharacter::Jump()` appelle `CanJump()`, qui appelle `CanJumpInternal()`. Si on n'a pas de composant d'interaction, on retombe sur la règle normale du moteur (`Super::...` : pas en l'air, etc.).

**Le reste est vide** : `BeginPlay()` et `Tick()` appellent seulement `Super::` (et `Tick` n'est même jamais appelé, `bCanEverTick = false`) ; `SetupPlayerInputComponent()` ne lie aucune touche — **toutes les entrées sont branchées dans l'Event Graph du Blueprint** ([partie A, point 3](editeur-contenu.md#point-3--graphe-dévénements-de-bp_firstpersoncharacter-essuyer-grab-pull)). `TenterNettoyage()` est une fonction vide (« la logique du rayon sera ajoutée à l'étape suivante »), exposée en Blueprint, **jamais appelée** (dette n° 4).

<a id="notion-virtual-override-super"></a>
> **Notion nouvelle — `virtual`, `override` et `Super::`**
> Une fonction `virtual` de la classe parente peut être **remplacée** dans la classe enfant. `override` écrit à la fin demande au compilateur de vérifier qu'on remplace bien une fonction existante (faute de frappe = erreur, au lieu d'une nouvelle fonction jamais appelée). `Super::BeginPlay()` appelle **la version du parent** : on l'appelle presque toujours en premier, sinon le comportement du moteur (déclencher l'événement *BeginPlay* du Blueprint, enregistrer le Tick…) est perdu. `Super` est un alias généré par `GENERATED_BODY()`.

<a id="notion-blueprintnativeevent"></a>
> **Notion nouvelle — `BlueprintNativeEvent` et le suffixe `_Implementation`**
> Certaines fonctions du moteur sont déclarées `UFUNCTION(BlueprintNativeEvent)` : elles ont une version C++ **et** peuvent être redéfinies en Blueprint. Dans ce cas, le C++ ne remplace pas `CanJumpInternal()` directement mais **`CanJumpInternal_Implementation()`** : UHT génère `CanJumpInternal()` qui appelle la version Blueprint si elle existe, sinon `_Implementation`. C'est pour ça que le personnage écrit `virtual bool CanJumpInternal_Implementation() const override;`.
> Doc : [UFunctions (BlueprintNativeEvent)](https://dev.epicgames.com/documentation/en-us/unreal-engine/ufunctions-in-unreal-engine), [Characters](https://dev.epicgames.com/documentation/en-us/unreal-engine/characters-in-unreal-engine).

<a id="notion-beginplay"></a>
> **Notion nouvelle — `BeginPlay()`**
> Appelée **une fois**, quand l'acteur (ou le composant) entre réellement en jeu (début de partie, ou apparition). C'est le premier moment où le monde, le contrôleur et les autres acteurs existent : c'est là qu'on met l'initialisation de jeu (contrairement au [constructeur](#notion-createdefaultsubobject)). En Blueprint, c'est le nœud *Event BeginPlay*, déclenché par le `Super::BeginPlay()` du C++.

---

#### 2.6 `InteractionComponent.h` / `.cpp` — viser, tirer (Pull), saisir (Grab)

**Réglages** (catégorie *Interaction | Pull*, aussi utilisés par Grab) : `TraceDistance` = 300 cm (portée de visée), `HoldDistance` = 150 cm (distance de l'objet tenu devant le joueur), `HoldInterpSpeed` = 6 (vitesse de rattrapage, voir VInterpTo).

**État interne (privé) :** `CurrentFocus` (l'acteur visé, mis à jour à chaque image), `PhysicsHandle` (prêté par le personnage), `bIsGrabbing` (`true` = Grab, `false` = Pull ou rien), `HeldTargetLocation` / `HeldTargetRotation` (la cible lissée vers laquelle on tire l'objet).

##### a) Chaque image : `TickComponent` → `UpdateFocus()` puis `UpdateHold()`
`bCanEverTick = true` dans le constructeur : le composant est appelé à chaque image.

**`UpdateFocus()`** — « qu'est-ce que je regarde ? » :
1. Récupère le `APlayerController` du pawn propriétaire (`Cast<APawn>(GetOwner())->GetController()`). S'il n'y en a pas (pawn pas encore possédé), `CurrentFocus = nullptr`.
2. `PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation)` : position et orientation **de la caméra du joueur** (celles que calcule le Camera Manager).
3. Point d'arrivée : `ViewLocation + ViewRotation.Vector() * TraceDistance` (`Vector()` transforme une rotation en direction de longueur 1).
4. **Sweep** d'une **sphère de rayon 10 cm** sur le canal **Visibility**, en ignorant le personnage (`QueryParams.AddIgnoredActor(GetOwner())`).
5. `CurrentFocus = acteur touché` ou `nullptr`.
Remarque : `BeginPlay()` appelle aussi une fois `UpdateFocus()`.

**`UpdateHold(DeltaTime)`** — « si je tiens quelque chose, où doit-il aller ? » : ne fait rien si le handle ne tient rien. Sinon deux cas, détaillés en c) et d).

##### b) `Pull()` (touche R, *Started*) et `Grab()` (clic gauche, *Started*)
Mêmes vérifications, dans cet ordre — **chaque échec sort sans rien faire**, ce qui évite tout plantage :
1. on ne tient pas déjà un objet, on a un handle, on vise un acteur ;
2. l'acteur visé a un `UInteractionProfileComponent` **et** `CanPerform(Pull)` (resp. `Grab`) ;
3. `GetFocusPrimitive()` = le **composant racine** de l'acteur visé, converti en `UPrimitiveComponent` ; il doit **simuler la physique**.
Puis `PhysicsHandle->GrabComponentAtLocationWithRotation(Primitive, NAME_None, position actuelle, rotation)` : le handle « accroche » l'objet là où il est.
- **Pull** : `bIsGrabbing = false`, la cible de départ = position et rotation actuelles de l'objet.
- **Grab** : `bIsGrabbing = true`, la cible de départ = directement le point à `HoldDistance` devant la caméra ; la rotation de l'objet est mémorisée.

**`ReleaseGrab()`** (R *Completed/Canceled* ; le *Release Grab* du bloc Grab n'est pas relié, [partie A §3.c](editeur-contenu.md#3c--grab-ia_grab-clic-gauche)) : `PhysicsHandle->ReleaseComponent()` si on tient quelque chose, puis `bIsGrabbing = false`. L'objet retombe avec la gravité, sans impulsion. Comme Pull et Grab partagent le même handle, **relâcher R lâche aussi un objet saisi par Grab**.

**`IsHoldingObject()`** : `PhysicsHandle->GrabbedComponent != nullptr`. Utilisé par le personnage pour interdire le saut.

##### c) Tenir en mode Grab (`bIsGrabbing == true`)
À chaque image : point voulu = caméra + direction de visée × `HoldDistance` ; `HeldTargetLocation = FMath::VInterpTo(HeldTargetLocation, Voulu, DeltaTime, HoldInterpSpeed)` ; `PhysicsHandle->SetTargetLocationAndRotation(HeldTargetLocation, HeldTargetRotation)`. L'objet suit **tout** le regard (y compris haut/bas), avec la rotation qu'il avait au moment de la saisie.

##### d) Tenir en mode Pull (`bIsGrabbing == false`) — l'objet glisse au sol
1. On ne garde que le **lacet** (Yaw, rotation gauche/droite) de la caméra : `FRotator(0, Yaw, 0).Vector()` = direction horizontale. Regarder vers le haut ne soulève donc jamais l'objet.
2. Point voulu = position du **personnage** + direction horizontale × `HoldDistance`.
3. **Recherche du sol** sous ce point : `LineTraceMultiByChannel` de +500 cm à −1500 cm à la verticale, canal Visibility, en ignorant le joueur **et** l'objet tenu. On parcourt les impacts et on prend le premier qui **bloque** et qui **ne simule pas** la physique (le sol, un meuble fixe). Hauteur voulue = `ImpactPoint.Z + HeldComponent->Bounds.BoxExtent.Z + 2` (le point d'impact + la demi-hauteur de la boîte englobante de l'objet + 2 cm de marge, pour que l'objet soit posé *sur* le sol et pas dedans).
4. **Pas de sol trouvé** (bord d'un vide) → `ReleaseGrab()` : l'objet tombe.
5. Lissage : `VInterpTo` sur la position, puis `FInterpTo` (la même chose pour un seul nombre) sur Z ; envoi au handle avec la rotation d'origine.

<a id="notion-tick"></a>
> **Notion nouvelle — Tick (`Tick`, `TickComponent`, `DeltaTime`)**
> Le **Tick** est une fonction appelée **à chaque image** (60 fois par seconde à 60 FPS). Un acteur a `Tick(float DeltaTime)`, un composant `TickComponent(DeltaTime, ...)`. Il n'est appelé que si `PrimaryActorTick.bCanEverTick` (acteur) ou `PrimaryComponentTick.bCanEverTick` (composant) vaut `true` **dans le constructeur**. `DeltaTime` = temps écoulé depuis l'image précédente, en secondes : on s'en sert pour que les mouvements aient la même vitesse quel que soit le nombre d'images par seconde.
> Le Tick coûte à chaque image : la règle du projet est **pas de Tick si un événement suffit**. Ici, `UInteractionComponent` en a besoin (la visée change en permanence, l'objet tenu doit suivre) ; `APersonnageNettoyeur`, `APreuveNettoyable` et le profil l'ont désactivé ; `UComposantNettoyage` tique pour mettre à jour le prompt (dette n° 1).
> Doc : [Actor Ticking](https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-ticking-in-unreal-engine).

<a id="notion-cast"></a>
> **Notion nouvelle — `Cast<T>()`**
> `Cast<APawn>(GetOwner())` demande « cet objet est-il un `APawn` (ou un enfant) ? ». Si oui, on obtient un pointeur du bon type ; **sinon `nullptr`**. On teste donc toujours le résultat (`if (OwnerPawn)`, ou l'opérateur `? :` comme dans `OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr`). C'est le même rôle que le nœud Blueprint *Cast To*. Le code l'utilise pour : propriétaire → `APawn`, contrôleur → `APlayerController`, composant racine → `UPrimitiveComponent`, acteur touché → `APreuveNettoyable`.
> Doc : [Objects](https://dev.epicgames.com/documentation/en-us/unreal-engine/objects-in-unreal-engine).

<a id="notion-line-trace-sweep"></a>
> **Notion nouvelle — Line Trace vs Sweep (et `FHitResult`, `FCollisionQueryParams`)**
> Une **trace** est une question posée au moteur physique : « entre le point A et le point B, qu'est-ce que je touche ? ».
> - **Line Trace** (`LineTraceSingleByChannel`) : un **rayon** infiniment fin. Précis, très peu coûteux, mais rate facilement un petit objet ou un bord. Utilisé par `UComposantNettoyage` (visée du nettoyage) et par la recherche du sol de Pull.
> - **Sweep** (`SweepSingleByChannel`) : on fait **glisser une forme** (ici une sphère de 10 cm, `FCollisionShape::MakeSphere(10.f)`) de A à B. Plus « tolérant » : viser à peu près suffit. Utilisé par `UInteractionComponent::UpdateFocus()`.
> - **Single** renvoie le premier objet **bloquant** ; **Multi** (`LineTraceMultiByChannel`) renvoie la liste des objets qui *chevauchent* **jusqu'au** premier bloquant inclus (attention : pas au-delà).
> Le résultat est un **`FHitResult`** : `bBlockingHit` (a-t-on touché ?), `GetActor()` (l'acteur), `GetComponent()` (le composant précis), `ImpactPoint` (le point d'impact). Les réglages passent par **`FCollisionQueryParams`** : `AddIgnoredActor(...)` (ne pas se toucher soi-même), et le 2e paramètre du constructeur `false` = utiliser la collision **simple** (boîtes, sphères) plutôt que les triangles du mesh. `SCENE_QUERY_STAT(PullFocus)` donne juste un nom à la trace pour les outils de profilage.
> L'équivalent Blueprint est le nœud *Line Trace By Channel* (le bloc mort décrit en [partie A §3.a](editeur-contenu.md#3a--essuyer-ia_essuyer-touche-e)).
> Doc : [Traces Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/traces-in-unreal-engine---overview), [Traces with Raycasts](https://dev.epicgames.com/documentation/en-us/unreal-engine/traces-with-raycasts-in-unreal-engine).

<a id="notion-canaux-collision"></a>
> **Notion nouvelle — Canaux de collision (Trace Channel, `ECC_Visibility`)**
> Chaque trace se fait **sur un canal** : `ECC_Visibility` (« ce qui se voit »), `ECC_Camera`, ou des canaux qu'on crée soi-même (Project Settings → Engine → Collision). Chaque objet dit, dans ses *Collision Presets* ([notion éditeur](editeur-contenu.md#notion-collision-physique)), comment il **répond** à chaque canal : *Block* (la trace s'arrête sur lui et le renvoie), *Overlap* (signalé mais la trace continue, seulement en Multi), *Ignore* (invisible pour la trace). `BlockAllDynamic` et `PhysicsActor` bloquent *Visibility* : c'est pour ça que la preuve et les objets Pull sont trouvés. Les **trois** traces du projet utilisent `ECC_Visibility` ; un canal dédié « Interaction » permettrait plus tard de choisir précisément ce qui est visable.
> Doc : [Collision Overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/collision-in-unreal-engine---overview).

<a id="notion-physics-handle"></a>
> **Notion nouvelle — Physics Handle (`UPhysicsHandleComponent`)**
> Un **Physics Handle** est une « poignée » invisible qui tient un objet **simulé** par un ressort, au lieu de le téléporter. On l'utilise en trois appels :
> 1. `GrabComponentAtLocationWithRotation(Composant, Os, Position, Rotation)` : accroche l'objet (il doit simuler la physique, sinon rien ne se passe) ;
> 2. `SetTargetLocationAndRotation(Position, Rotation)` à chaque image : déplace la **cible** ; l'objet est tiré vers elle par la physique, il reste donc soumis aux collisions (il bute contre un mur au lieu de le traverser) ;
> 3. `ReleaseComponent()` : lâche ; `GrabbedComponent` (non nul = on tient quelque chose).
> La raideur du ressort se règle sur le composant dans **Détails** (*Linear/Angular Stiffness*, *Damping*, *Interpolation Speed* — valeurs relevées en [partie A point 2](editeur-contenu.md#point-2--composants-de-bp_firstpersoncharacter-et-ordre)) : plus raide = l'objet colle à la cible, plus amorti = moins d'oscillation.
> Doc : [UPhysicsHandleComponent (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/PhysicsEngine/UPhysicsHandleComponent).

<a id="notion-vinterpto"></a>
> **Notion nouvelle — Interpolation `FMath::VInterpTo` / `FInterpTo`**
> `VInterpTo(Actuel, Cible, DeltaTime, Vitesse)` renvoie un point **entre** `Actuel` et `Cible` : à chaque image, on parcourt une fraction (≈ `Vitesse × DeltaTime`) de la distance **restante**. Résultat : un mouvement rapide quand on est loin, qui ralentit en approchant (« ease out »), et indépendant du nombre d'images par seconde. Avec `HoldInterpSpeed = 6` à 60 FPS, on comble environ 10 % de l'écart à chaque image. `FInterpTo` fait la même chose pour un nombre (`float`) ; il existe aussi `RInterpTo` pour une rotation. Si `Vitesse <= 0`, la fonction renvoie directement la cible.
> Exemple : objet à 100 cm de sa cible → environ 90 cm à l'image suivante, puis 81, 73…
> Doc : [FMath::VInterpTo (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Core/Math/FMath/VInterpTo).

<a id="notion-player-view-point"></a>
> **Notion nouvelle — Point de vue du joueur (`GetPlayerViewPoint`, `FVector`, `FRotator`)**
> `PlayerController->GetPlayerViewPoint(Position, Rotation)` remplit deux variables avec la position et l'orientation de **ce que voit le joueur** (la caméra active, gérée par le *Player Camera Manager*). C'est la source la plus fiable pour viser, quelle que soit la caméra utilisée. `FVector` = un point ou une direction (X, Y, Z en cm, Z vers le haut) ; `FRotator` = une orientation (Pitch = haut/bas, Yaw = gauche/droite, Roll = inclinaison, en degrés) ; `Rotation.Vector()` = la direction « devant » de longueur 1. Les fonctions `GetPlayerViewPoint` et `FindComponentByClass` prennent leurs résultats **par référence** (paramètres de sortie) : on déclare les variables avant l'appel.

---

#### 2.7 `ComposantNettoyage.h` / `.cpp` — viser une preuve, l'essuyer, informer l'interface

Composant **ajouté à la main** dans `BP_FirstPersonCharacter` (et dans le Backup), pas créé en C++ ([partie A point 2](editeur-contenu.md#point-2--composants-de-bp_firstpersoncharacter-et-ordre)).

**Membres :**
- `Personnage` (`ACharacter`) et `CameraJoueur` (`UCameraComponent`) : `UPROPERTY()` publics, **recalculés** à chaque appel (ce ne sont pas de vrais caches).
- `WidgetInteraction` (`UUserWidget`, `BlueprintReadWrite`) : le widget du prompt, donné par le Blueprint via `DefinirWidgetInteraction(Widget)` au BeginPlay ([partie A §4.a](editeur-contenu.md#4a--création-du-widget-event-graph-de-bp_firstpersoncharacter)).
- `OnProgressionNettoyageChanged` : l'événement diffusé (voir notion delegate). Déclaré en tête de fichier par
  ```cpp
  DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnProgressionNettoyageChanged, float, Progression);
  ```

**`TickComponent` (chaque image) — mettre à jour le prompt :**
1. `Personnage = Cast<ACharacter>(GetOwner())`, `CameraJoueur = Personnage->FindComponentByClass<UCameraComponent>()` (la **première** caméra trouvée sur le personnage, ici `FirstPersonCamera`). Sortie si l'un manque.
2. **Line Trace** de la caméra vers l'avant, **300 cm écrits en dur**, canal Visibility, en ignorant le personnage.
3. Si l'acteur touché **est** un `APreuveNettoyable` (`Cast`) → `PeutNettoyer = true`.
4. `MettreAJourTexteInteraction(PeutNettoyer)` → appelle la fonction Blueprint `AfficherInteraction` du widget (voir ProcessEvent).
5. `DrawDebugLine(...)` vert, durée 0 (une image) : **trait de debug dessiné en permanence**, à chaque image.

**`TenterNettoyage()` (touche E, *Started*) — essuyer :**
1. Même préparation et **même Line Trace** que le Tick (le code est copié).
2. Si on touche un `APreuveNettoyable` : `Preuve->Essuyer()`, lecture de `Preuve->ProgressionNettoyage`, `UE_LOG(LogTemp, Warning, TEXT("Progression nettoyage : %f"), Progression)` (ligne jaune dans le journal, c'est elle qui apparaît dans `Saved/Logs/Nettoyeur.log` : 0.25 → 1.0), puis `OnProgressionNettoyageChanged.Broadcast(Progression)`.
3. `DrawDebugLine` vert de 2 secondes.
Le `Broadcast` déclenche le Custom Event `RecevoirProgressionNettoyage` du Blueprint, qui met la barre à jour et affiche « MISSION TERMINÉE ! » à 100 % ([partie A §4.d](editeur-contenu.md#4d--événement-lié-à-onprogressionnettoyagechanged-event-graph-du-personnage)).

**`MettreAJourTexteInteraction(bool Afficher)` — appeler le widget « par son nom » :**
```cpp
UFunction* Fonction = WidgetInteraction->FindFunction(FName("AfficherInteraction"));
if (Fonction)
{
    struct FParametresInteraction { bool Afficher; };   // doit copier exactement les paramètres de la fonction Blueprint
    FParametresInteraction Parametres;
    Parametres.Afficher = Afficher;
    WidgetInteraction->ProcessEvent(Fonction, &Parametres);
}
```
Le C++ ne connaît pas la classe `WBP_Interaction` (elle n'existe qu'en Blueprint) : il cherche donc une fonction **nommée** `AfficherInteraction` et l'exécute avec un bloc de paramètres fabriqué à la main. Si le widget est absent ou si la fonction n'existe pas, rien ne se passe.

<a id="notion-delegate-dynamique-multicast"></a>
> **Notion nouvelle — Delegate dynamique multicast (`DECLARE_DYNAMIC_MULTICAST_DELEGATE_...`, `Broadcast`)**
> Un **delegate** est une variable qui contient « des fonctions à appeler plus tard ». Il permet à un émetteur de **prévenir** sans connaître qui écoute : `UComposantNettoyage` ne sait rien du widget ni de la mission, il dit seulement « la progression a changé ».
> - `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnProgressionNettoyageChanged, float, Progression)` **déclare un type** d'événement à **un** paramètre (`float Progression`). Le suffixe change avec le nombre de paramètres (`_TwoParams`…).
> - **Multicast** : plusieurs écouteurs peuvent s'abonner en même temps. **Dynamic** : il passe par la réflexion, donc il est utilisable en Blueprint et sauvegardable (un peu plus lent qu'un delegate C++ simple).
> - On déclare ensuite une **variable** de ce type marquée `UPROPERTY(BlueprintAssignable)` : c'est elle qui apparaît en Blueprint (*Bind Event to On Progression Nettoyage Changed*, voir la [notion Bind Event](editeur-contenu.md#notion-bind-event)) et dans **Détails** du composant (bouton **+** de l'événement).
> - Côté C++ : `OnProgressionNettoyageChanged.Broadcast(0.5f)` appelle **tous** les abonnés avec 0.5 ; s'il n'y en a aucun, il ne se passe rien (pas de plantage). Un abonnement C++ se ferait avec `AddDynamic(this, &UMaClasse::MaFonction)` (la fonction doit être une `UFUNCTION`).
> C'est le mécanisme prévu par le GDD §10.5 pour que l'interface **lise** les changements sans calculer elle-même.
> Doc : [Dynamic Delegates](https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-delegates-in-unreal-engine), [Multicast Delegates](https://dev.epicgames.com/documentation/en-us/unreal-engine/multicast-delegates-in-unreal-engine), [Delegates](https://dev.epicgames.com/documentation/en-us/unreal-engine/delegates-and-lamba-functions-in-unreal-engine).

<a id="notion-processevent"></a>
> **Notion nouvelle — `FindFunction` + `ProcessEvent` (appeler une fonction par son nom)**
> Grâce à la réflexion, tout `UObject` peut chercher une de ses fonctions par son **nom** : `FindFunction(FName("AfficherInteraction"))` renvoie un `UFunction*` (une description de la fonction) ou `nullptr`. `ProcessEvent(Fonction, &Parametres)` l'**exécute**, en lui passant un bloc mémoire qui doit contenir les paramètres **exactement dans l'ordre, le type et la taille** attendus par la fonction. C'est ce qui permet au C++ d'appeler une fonction écrite en Blueprint sans connaître sa classe.
> Danger : **rien ne vérifie** que la `struct` fabriquée à la main correspond à la fonction. Si quelqu'un renomme `AfficherInteraction` dans le widget, le prompt cesse de marcher **sans aucune erreur** ; si quelqu'un **ajoute un paramètre** (par ex. un texte), `ProcessEvent` lira de la mémoire au-delà de la `struct` → comportement indéfini, plantage possible. La façon propre, prévue pour plus tard, est une classe C++ parente du widget avec une fonction `BlueprintImplementableEvent`, ou un delegate écouté par le widget (dette n° 5).
> Doc : [UObject::ProcessEvent (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObject/UObject/ProcessEvent), [UObject::FindFunction (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/CoreUObject/UObject/UObject/FindFunction).

<a id="notion-ue-log-drawdebug"></a>
> **Notion nouvelle — `UE_LOG` et `DrawDebugLine`**
> `UE_LOG(LogTemp, Warning, TEXT("Progression : %f"), Valeur)` écrit une ligne dans le **journal** (fenêtre **Output Log** de l'éditeur et `Saved/Logs/Nettoyeur.log`). `LogTemp` est une catégorie fourre-tout (on créera une catégorie `LogNettoyeur` plus tard) ; `Warning` l'affiche en jaune ; `%f` est remplacé par un `float` (`%d` entier, `%s` texte avec `*MaChaine`).
> `DrawDebugLine(World, Debut, Fin, Couleur, bPersistant, Duree, Priorite, Epaisseur)` dessine un trait 3D visible en jeu, pour comprendre une trace. Durée 0 = une seule image (donc, appelé dans un Tick, un trait **permanent**). Les dessins de debug sont retirés des builds *Shipping*, mais en développement ils coûtent et encombrent l'écran : la règle du projet est de les mettre **derrière un booléen `bDebug...`** (dette n° 1).
> Doc : [Logging](https://dev.epicgames.com/documentation/en-us/unreal-engine/logging-in-unreal-engine), [DrawDebugLine (API)](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/DrawDebugLine).

---

#### 2.8 Comment les classes collaborent en jeu (chronologie)

| Moment | Qui | Fait quoi |
|---|---|---|
| Chargement de l'éditeur / de la carte | constructeurs C++ | `APersonnageNettoyeur` crée `PhysicsHandle` + `InteractionComponent` et relie les deux ; `APreuveNettoyable` crée `MeshPreuve` (racine) + `ProfilInteractions` [Wipe]. `ComposantNettoyage` vient du Blueprint. |
| Début de partie | Game Mode | fait apparaître `BP_FirstPersonCharacter` ; le PlayerController active `IMC_Default` ([partie A point 5](editeur-contenu.md#point-5--touches-de-imc_default-et-de-imc_mouselook)). |
| `BeginPlay` du personnage (Blueprint) | Event Graph | crée `WBP_Interaction` → `ComposantNettoyage->DefinirWidgetInteraction(widget)` → abonne `RecevoirProgressionNettoyage` à `OnProgressionNettoyageChanged` → affiche le widget. |
| **Chaque image** | `UInteractionComponent::TickComponent` | Sweep sphère 10 cm → `CurrentFocus` ; si un objet est tenu, met à jour la cible du Physics Handle. |
| **Chaque image** | `UComposantNettoyage::TickComponent` | 2e trace (Line Trace) → si preuve visée : `AfficherInteraction(true)` via `ProcessEvent`, sinon `false` ; trait de debug vert. |
| Appui **E** | Blueprint → `UComposantNettoyage::TenterNettoyage()` | 3e trace → `APreuveNettoyable::Essuyer()` → +0.25 ; à 1.0 la preuve se cache et coupe sa collision → `Broadcast(progression)` → Blueprint : barre + « MISSION TERMINÉE ! ». |
| Appui **R** | Blueprint → `UInteractionComponent::Pull()` | `CurrentFocus` → profil `CanPerform(Pull)` → racine simulée → `GrabComponentAtLocationWithRotation`. Ensuite chaque image : glisse au sol devant le joueur. |
| Relâcher **R** | Blueprint → `ReleaseGrab()` | lâche l'objet (même s'il a été pris par Grab). |
| Clic gauche | Blueprint → `UInteractionComponent::Grab()` | idem avec `CanPerform(Grab)`. **Aucun objet n'a [Grab]** aujourd'hui ([partie A point 6](editeur-contenu.md#point-6--réglages-des-objets-de-test)) → ne fait rien. Relâcher le clic n'appelle rien. |
| Saut (Espace) | `ACharacter::Jump` → `CanJumpInternal_Implementation` | refusé tant que `IsHoldingObject()`. |

Qui connaît qui (dépendances `#include` / appels) :
- `APersonnageNettoyeur` → `UInteractionComponent` (crée, interroge `IsHoldingObject`) et `UPhysicsHandleComponent`.
- `UInteractionComponent` → `UInteractionProfileComponent` (lit le profil de la cible), `UPhysicsHandleComponent`, `APlayerController`. Il **ne connaît pas** `APreuveNettoyable`.
- `UComposantNettoyage` → `APreuveNettoyable` (par `Cast` direct), `ACharacter`, `UCameraComponent`, `UUserWidget` (par nom de fonction). Il **ne connaît pas** le profil ni `UInteractionComponent`.
- `APreuveNettoyable` → `UInteractionProfileComponent` (le crée). Il **ne connaît personne** d'autre.

---

#### 2.9 Dette technique observée (constat seulement, rien n'est corrigé)

Les 7 points de `doc/00_etat-projet.md` sont **confirmés**. Ci-dessous, des précisions sur ces points et des points **nouveaux** (marqués 🆕).

| # | Constat | Où | Conséquence |
|---|---|---|---|
| 1 (précisé) | Deux visées : Line Trace dans `UComposantNettoyage` (Tick **et** `TenterNettoyage`, code copié-collé) + Sweep 10 cm dans `UInteractionComponent`. Origine différente (caméra trouvée par `FindComponentByClass` vs `GetPlayerViewPoint`), forme différente, et portée **300 écrite en dur** côté nettoyage alors que `TraceDistance` est réglable côté interaction. `DrawDebugLine` permanent. | `ComposantNettoyage.cpp:55-93`, `:112-156` | Les deux systèmes peuvent désigner des cibles différentes (bord d'objet : le sweep touche, le rayon non). Changer `TraceDistance` ne change pas la portée du nettoyage. |
| 2 | Nettoyage par `Cast<APreuveNettoyable>`, le profil `[Wipe]` n'est jamais lu. | `ComposantNettoyage.cpp:74,130` ; `PreuveNettoyable.cpp:21` | Décocher *Wipe* sur une preuve ne l'empêche pas d'être nettoyée. |
| 3 | État = apparence (cachée + collision coupée à 100 %). | `PreuveNettoyable.cpp:45-52` | — |
| 4 (précisé) | `APersonnageNettoyeur::TenterNettoyage()` vide **et** `BlueprintCallable` dans la même catégorie « Nettoyage » que celle du composant. | `PersonnageNettoyeur.h:33-34` | Dans le menu des nœuds du personnage, deux « Tenter Nettoyage » apparaissent : choisir celui de *Self* donne un E qui ne fait rien, sans erreur. |
| 5 (précisé) | `FindFunction` + `ProcessEvent` avec une `struct` locale, **à chaque image** (recherche par nom + appel Blueprint 60 fois/s, même si l'état n'a pas changé). | `ComposantNettoyage.cpp:82,164-187` | Renommer la fonction du widget casse le prompt silencieusement ; **ajouter un paramètre** au widget = lecture mémoire hors limites (plantage possible). |
| 6 | Encodage de `InteractionTypes.h` | — | **Corrigé dans cette tâche** (§3). |
| 7 | `GetAimDirection()` déclaré et défini mais jamais appelé ; le même calcul « point de vue du joueur » est réécrit 4 fois (`UpdateFocus`, `Grab`, `UpdateHold` ×2). | `InteractionComponent.cpp:34-49` | Code en double. |
| 8 🆕 | Saisie du **composant racine** (`GetFocusPrimitive()` = `GetRootComponent()`), pas du composant réellement touché (`Hit.GetComponent()` n'est pas gardé). | `InteractionComponent.cpp:85-90` | Un objet dont la racine n'est pas le mesh physique (cas de `BP_ObjetGrab_Test1`, racine Geometry Collection vide) ne peut pas être tiré/saisi, même avec le bon profil. |
| 9 🆕 | Recherche du sol de Pull : `LineTraceMulti` sur Visibility **s'arrête au premier objet bloquant**. La boucle qui « saute » les objets physiques ne peut donc jamais trouver le sol *sous* un objet physique. | `InteractionComponent.cpp:239-263` | Tirer un objet par-dessus / contre un autre objet physique (une autre caisse) le fait **lâcher** comme au bord d'un vide. |
| 10 🆕 | En Pull, Z est lissé deux fois (`VInterpTo` sur le vecteur, puis `FInterpTo` sur Z). | `InteractionComponent.cpp:265-268` | La hauteur rattrape plus vite que le déplacement horizontal ; sans gravité, mais déroutant à la lecture. |
| 11 🆕 | Hauteur de pose = `Bounds.BoxExtent.Z` (boîte englobante **alignée sur le monde**). | `InteractionComponent.cpp:250` | Pour un objet tourné, la demi-hauteur change : l'objet peut flotter ou frotter le sol. |
| 12 🆕 | `UInteractionComponent` dépend d'un Physics Handle **injecté par le constructeur du personnage** (`SetPhysicsHandle`, non exposée en Blueprint, pas de recherche de secours en `BeginPlay`). | `InteractionComponent.h:29`, `PersonnageNettoyeur.cpp:13` | Ajouté sur un autre acteur via **+ Ajouter**, le composant serait muet (Pull/Grab sortent sans message). |
| 13 🆕 | `UComposantNettoyage` recalcule `Personnage` et `CameraJoueur` (Cast + `FindComponentByClass`) à chaque image ; ces `UPROPERTY` publiques ressemblent à un cache mais n'en sont pas. Il exige un `ACharacter` et prend **la première** caméra trouvée. | `ComposantNettoyage.cpp:41-53` | Coût inutile ; une 2e caméra sur le personnage pourrait être choisie à la place de la bonne. |
| 14 🆕 | La progression diffusée est celle de **la preuve essuyée**, pas un total ; la preuve n'émet aucun événement elle-même (c'est le composant de nettoyage qui le fait à sa place). | `ComposantNettoyage.cpp:138-142` | Avec plusieurs preuves, la barre saute d'une preuve à l'autre ; c'est la cause côté C++ du « mission terminée à la première preuve » ([partie A §4.d](editeur-contenu.md#4d--événement-lié-à-onprogressionnettoyagechanged-event-graph-du-personnage)). Contraire au GDD §10.5 (la trace notifie). |
| 15 🆕 | Restes de génération / nettoyage : `#include "UObject/StructOnScope.h"` et `"UObject/UnrealType.h"` inutiles ; `BeginPlay`/`Tick`/`SetupPlayerInputComponent` vides dans le personnage ; `ClampMin/ClampMax` sur `ProgressionNettoyage` qui n'est pas éditable (`VisibleAnywhere`) ; catégorie `Interaction|Pull` pour des réglages aussi utilisés par Grab ; `WidgetInteraction` modifiable de deux façons (`BlueprintReadWrite` + `DefinirWidgetInteraction`). | divers | Lisibilité seulement. |
| 16 🆕 | `UE_LOG(LogTemp, Warning, ...)` à chaque essuyage. | `ComposantNettoyage.cpp:140` | Bruit dans le journal (utile en debug, à mettre derrière `bDebug` ou en `Log`/`Verbose`). |

Aucun risque de plantage immédiat n'a été trouvé dans le chemin actuel : tous les pointeurs sont testés avant usage, sauf `GetWorld()` dans `UComposantNettoyage::TenterNettoyage()` (`ComposantNettoyage.cpp:120`) — sans conséquence en jeu (un composant actif a toujours un monde), mais incohérent avec le Tick qui, lui, le teste. Le seul risque réel de corruption mémoire est le n° 5 si la signature Blueprint change.

### 3. Configuration — conversion d'encodage de `InteractionTypes.h`

- **Fichier :** `Source/Nettoyeur/InteractionTypes.h`.
- **Avant → après :** Windows-1252 (« ISO-8859 text » selon `file`) → **UTF-8 sans BOM**, fins de ligne CRLF conservées, pas de saut de ligne final (comme avant).
- **Pourquoi :** UHT et le compilateur (Unreal passe `/utf-8` à MSVC) lisent les sources en UTF-8. En Windows-1252, « î » est l'octet seul `0xEE` ; en UTF-8 cet octet n'est pas un caractère valide, d'où « Tra�ner » dans la liste *Allowed Interactions*. Les autres fichiers accentués du module (`InteractionComponent.cpp`, `PersonnageNettoyeur.cpp`, `InteractionComponent.h`) sont déjà en UTF-8 sans BOM : on s'aligne sur eux.

**Vérification de l'octet avant conversion** (seul octet non-ASCII du fichier) :
```
offset 413 (0x19D) : 0xEE   → « î » en Windows-1252 / ISO-8859-1
00000190: 6179 4e61 6d65 203d 2022 5472 61ee 6e65  ayName = "Tra.ne
```
**Après conversion :**
```
00000190: 6179 4e61 6d65 203d 2022 5472 61c3 ae6e  ayName = "Tra..n
```
`0xEE` est devenu `0xC3 0xAE` (« î » en UTF-8). Taille 603 → 604 octets (le seul octet ajouté). `git diff --stat` : 1 ligne modifiée (ligne 14, `Drag`), aucune autre.

<a id="notion-encodage-utf8"></a>
> **Notion nouvelle — Encodage d'un fichier source (UTF-8 vs Windows-1252)**
> Un fichier texte n'est qu'une suite d'**octets** ; l'**encodage** dit quel caractère correspond à quels octets. Les lettres sans accent (ASCII) s'écrivent pareil partout. Les accents, non : « î » = `EE` en **Windows-1252** (encodage historique de Windows en Europe de l'Ouest), mais `C3 AE` en **UTF-8**. Un programme qui lit en UTF-8 un fichier écrit en Windows-1252 tombe sur un octet invalide et affiche `�`. Règle du projet (`CLAUDE.md` §5) : **tous les sources en UTF-8**. Le **BOM** est une signature optionnelle de 3 octets (`EF BB BF`) au début d'un fichier UTF-8 ; les fichiers du projet n'en ont pas. Pour connaître l'encodage d'un fichier : la barre d'état de Rider / VS Code / Notepad++, ou la commande `file NomDuFichier` dans Git Bash.
> Doc : [Coding Standard (encodage des sources)](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine).

**Comment c'est fait (outil) :** `iconv -f CP1252 -t UTF-8` sur une copie de sauvegarde du fichier, puis remplacement du fichier ; contrôle avec `file`, `xxd` (dump des octets), `cmp -l` et `git diff`.

**Équivalent manuel** (à refaire soi-même si un fichier s'affiche mal) :
- **Visual Studio 2022 :** ouvre `InteractionTypes.h` → vérifie que « Traîner » s'affiche bien **dans VS** (VS a deviné l'ancien encodage ; s'il affiche « Tra�ner », corrige d'abord le caractère à la main) → menu **Fichier (File) → Enregistrer InteractionTypes.h sous… (Save As…)** → petite flèche à droite du bouton **Enregistrer** → **Enregistrer avec encodage… (Save with Encoding…)** → accepte de remplacer → **Encodage : Unicode (UTF-8 sans signature) - Page de codes 65001** ; **Fin de ligne : Windows (CR LF)** → **OK**. (Dans certaines versions, l'option est aussi dans **Fichier → Options d'enregistrement avancées**.)
- **JetBrains Rider :** ouvre le fichier → en bas à droite de la fenêtre, clique sur l'encodage affiché (ex. `windows-1252`) → choisis **UTF-8** → dans la boîte de dialogue, choisis **Convert** (convertir, pas *Reload* qui relirait les mêmes octets autrement) → enregistre.
- **Notepad++ :** menu **Encodage → Convertir en UTF-8** (pas « Encoder en UTF-8 », qui réinterprète sans convertir) → enregistre.
- Ensuite : **fermer l'éditeur Unreal et recompiler** (le texte vient d'un `UMETA`, régénéré par UHT ; Live Coding ne suffit pas).

### 4. Étapes dans l'éditeur
Aucune action dans l'éditeur dans cette partie (l'éditeur est resté ouvert, rien n'a été compilé ni modifié).
Vérification à faire **après** recompilation (QA / développeur) :
1. Ouvre `Content/Nettoyeur/Preuves/BP_ObjetPull_Test`.
2. Panneau **Composants** → clique `InteractionProfile`.
3. **Détails** → catégorie **Interactions** → *Allowed Interactions* → ouvre la liste déroulante de l'élément 0.
4. *Attendu :* la ligne s'affiche **« Traîner »** (et non « Tra�ner »). **Ne change pas** la valeur (laisse *Tirer*), ferme sans enregistrer.

### 5. Compilation et tests
- **Compilation : non réalisée** (consigne : éditeur ouvert, pas de Build.bat ni de Live Coding). La conversion touche un `UMETA` → **fermer l'éditeur puis lancer Build.bat** (commande de `CLAUDE.md` §6). Attendu : compilation sans erreur ni avertissement ; le code C++ n'a pas changé, seul l'octet du « î ».
- **Test en jeu : non réalisé.** Procédure de non-régression : celle de la [partie A §5](editeur-contenu.md#5-compilation-et-tests) (Pull avec R, preuve avec 4 × E) + la vérification « Traîner » du §4 ci-dessus.
- Documentation : les liens vers la doc officielle Epic ont été contrôlés par requête HTTP, mais le site renvoie 200 même pour une page inexistante (application JavaScript) : le contenu des pages **n'a pas pu être vérifié automatiquement**. À cliquer lors de la relecture QA.

### 6. Git
- Branche : `tache/T000-verification-existant` (déjà active, non changée).
- Commits : **aucun** (consigne de l'orchestrateur).

### 7. Résultat et points ouverts
- ✅ Les 6 classes sont documentées (§2.2 à §2.7), leur collaboration aussi (§2.8).
- ✅ `doc/notions.md` : section « C++ Unreal » remplie (26 notions, chacune avec un lien vers son explication ici et, dans l'explication, vers la doc officielle).
- ✅ `InteractionTypes.h` converti en UTF-8, diff limité au seul caractère.
- ⏳ **À faire avec l'éditeur fermé** : compilation Build.bat + vérification de « Traîner » (§4) + non-régression (partie A §5).
- ❓ Pour l'orchestrateur : 9 points de dette **nouveaux** (n° 8 à 16 du §2.9) à ventiler dans T001+ ; les n° 8 (racine vs composant touché) et 9 (sol de Pull sous un objet physique) concernent directement le futur test de Grab/Pull. Le n° 12 rejoint la remarque de la partie A sur `ComposantNettoyage` ajouté en Blueprint : à homogénéiser en T001.
- Aucun asset éditeur nécessaire pour cette partie.
