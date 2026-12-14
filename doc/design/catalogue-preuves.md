# Catalogue des preuves et architecture cohérente

> Note de conception de l'orchestrateur (2026-12-08), à la demande du développeur. **Proposition** : elle sera reportée dans le GDD (§5) après validation du développeur.

## 1. Ce qu'est une « preuve » dans NETTOYEUR

Une preuve n'est **pas une classe d'objet** : c'est une **étiquette avec un état**, posée sur n'importe quel acteur de la scène. Elle dit : « l'inspection peut retenir ceci contre le joueur ». Elle représente donc à la fois :
- les **objectifs** du joueur (ce qu'il doit neutraliser, remettre, cacher) ;
- le **compte rendu** de l'inspection (ce qui a été détecté ou non).

Une tache, un corps, un vase cassé, une porte ouverte, une trace de pas, un couteau : ce sont des acteurs très différents qui portent tous la même étiquette `UEvidenceComponent`.

```
Acteur quelconque (tache, corps, chaise, porte, trace de pas…)
 ├─ son apparence et sa physique (mesh, matériau, collision)
 ├─ UEvidenceComponent        ← l'étiquette : type, gravité, intensité, état, visibilité
 └─ 0..n composants de règle  ← ce qui fait varier l'intensité ou l'état
       Nettoyable (Wipe)       → baisse l'intensité
       PositionReference       → intensité = écart à la place d'origine
       Cassable                → crée des preuves « débris » quand il casse
       Ouvrable                → intensité 1 si ouvert, 0 si fermé
       (Contenant, sur un AUTRE acteur → met les preuves dedans en Masquée)
```

**Règle de cohérence :** la preuve ne sait pas *pourquoi* son intensité change ; les composants de règle ne savent rien du score. Le registre (`UEvidenceSubsystem`) ne connaît que les étiquettes. Ajouter une famille de preuve = ajouter une donnée et, si besoin, un composant de règle — jamais modifier le personnage ni le registre.

## 2. Ce qui peut servir de preuve

### 2.1 Présent sur la scène au début (le crime)
| Preuve | Famille | Comment la neutraliser | Règle / composant |
|---|---|---|---|
| Flaque, gouttes de sang au sol | Sang | Nettoyer (serpillière) | Nettoyable ✅ (T004) |
| Éclaboussures murales | Sang | Nettoyer (éponge), repeindre (plus tard) | Nettoyable, outil requis |
| Sang sur textile (tapis, drap) | Sang / Textile | Retirer le textile, le cacher, le laver | Saisissable + Contenant |
| Corps | Corps | Cacher dans un contenant, évacuer | Contenant ✅ (T007) |
| Arme (couteau, douille) | Objet compromettant | Ramasser et cacher / emporter | Saisissable + Contenant |
| Meuble renversé, chaise déplacée | Objet déplacé | Remettre en place | PositionReference ✅ (T006) |
| Objet cassé (vase, verre, lampe) | Objet cassé | Ramasser les débris, remplacer | Cassable + débris saisissables |
| Empreintes digitales (poignée, verre) | Empreinte | Essuyer avec le bon outil | Nettoyable, visible à l'UV |
| Traces de pas ensanglantées | Empreinte | Nettoyer | Nettoyable, visible à l'UV |
| Porte / fenêtre forcée ou ouverte | Ouverture | Refermer (forcée : reste suspecte) | Ouvrable |
| Impact de balle | Dégât | Boucher / cacher derrière un cadre | Recouvrable (plus tard) |
| Téléphone, portefeuille de la victime | Objet compromettant | Emporter | Saisissable |

### 2.2 Laissé par le nettoyeur (les réactions en chaîne, GDD §5.6)
C'est ce qui rend le jeu systémique : **chaque action peut créer une nouvelle preuve**.
| Action du joueur | Preuve créée | Déclencheur proposé |
|---|---|---|
| Marcher dans le sang frais | Traces de pas sanglantes | Semelle « contaminée » quelques pas après avoir marché sur une preuve Sang humide |
| Traîner le corps (Pull) | Traînée de sang | Points échantillonnés sous le corps pendant le Pull |
| Toucher sans gants | Empreintes digitales sur l'objet saisi | Grab sans gants équipés |
| Lancer un objet fort | Objet cassé + débris, bruit | Impact au-dessus d'un seuil sur un objet Cassable |
| Déplacer un meuble | Objet déplacé + marque au sol (poussière) | PositionReference (+ empreinte au sol plus tard) |
| Nettoyer trop / avec le mauvais produit | Zone « trop propre », odeur de javel | Résidu visible à l'UV ; nettoyage partiel ≠ nettoyage parfait |
| Renverser le seau | Flaque d'eau sale | Seau Cassable / renversable |
| Oublier un outil sur place | Objet compromettant | Outil = preuve active tant qu'il n'est pas rangé |
| Laisser une porte ouverte | Ouverture | Ouvrable |

### 2.3 Plus tard (Version C/D)
Cheveux et fibres, ADN, bruit entendu par les voisins, caméras, témoins, véhicule vu, traces à l'extérieur.

## 3. Données à porter par l'étiquette

Ce qui existe après T003 : **Type** (famille), **NomAffiche**, **Gravité**, **Intensité**, **État** (Active, Neutralisée, Masquée, Invalide).

Ce qu'il faudra ajouter, dans l'ordre où un cas concret le demande :
1. **`UEvidenceTypeDataAsset`** (dès qu'il y a 3 familles réelles, donc T006–T007) : nom, gravité par défaut, visibilité, outils compatibles, feedback. L'acteur garde seulement une référence au Data Asset + ses valeurs propres. L'enum `EEvidenceType` reste comme famille large pour les règles de code.
2. **Visibilité** : Directe / UV seulement / Invisible à l'inspection standard → facteur du score (GDD §5.5) et cible de la lampe UV (Version B).
3. **Origine** : `bCreeParJoueur` pour que l'écran de résultat sépare « traces du crime » et « nouvelles traces créées par le joueur » (GDD §9.4).
4. **Créer une preuve en jeu** : une seule fonction `UEvidenceSubsystem::CreerPreuve(DataAsset, Transform, Acteur support)` qui fait apparaître le Blueprint de la famille (decal de pas, traînée, débris). Tous les déclencheurs du §2.2 passent par elle.

## 4. Proposition de tâches après la Version A
| Tâche | Contenu |
|---|---|
| T010 | `UEvidenceTypeDataAsset` + visibilité + `bCreeParJoueur` + `CreerPreuve()` |
| T011 | Objets cassables (lancer → casse → débris preuves) |
| T012 | Traces de pas (semelle contaminée → decals de pas) |
| T013 | Traînée de sang du corps en Pull |
| T014 | Empreintes digitales + gants (premier outil équipable) |
| T015 | Lampe UV / mode détection (Version B) |

La Version A (T003–T009) n'est pas modifiée : elle a déjà sang, objet déplacé, corps + contenant et porte la structure ci-dessus.
