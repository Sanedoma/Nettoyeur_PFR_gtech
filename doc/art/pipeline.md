# Pipeline Blender → Unreal — NETTOYEUR

> Tenu par l'orchestrateur. Les agents de la piste art et `editeur-contenu` **suivent ce document à la lettre**.
> **Version 1 — 2026-12-22.** L'export et l'import d'un **mesh statique sans texture** ont été essayés sur un vrai objet, le seau (A001, D044). **Pas encore essayé**, donc valeurs de départ à vérifier au premier cas réel : les textures (§6), tout ce qui concerne les meshes squelettés (colonne SK des §7 et §8, §9, préréglage `Nettoyeur_SK`, qui n'existe pas encore) et l'installation du préréglage sur un autre poste.

## 1. Outils

| Outil | Version | Remarque |
|---|---|---|
| Blender | 5.3.0 | Ne pas changer de version en cours de projet sans décision dans `decisions.md` |
| Add-on « Blender MCP » | protocole 16 | Permet aux agents de lire la scène, d'exécuter du Python `bpy` et de capturer le viewport |
| Unreal Engine | 5.7.4 | Import FBX standard (Interchange) |

## 2. Dossiers

```
Art/
  Sources/                ← fichiers .blend (la source de vérité)
    Props/                ← petits objets (seau, serpillière, vase, couteau…)
    Mobilier/             ← meubles (chaise, table, armoire, canapé…)
    Architecture/         ← kit modulaire de l'appartement (murs, sols, portes, fenêtres)
    Personnages/          ← bras FPS, proxy du corps, rigs
  Textures/               ← textures sources et bakes (.png, .tga, .exr ; .psd si besoin)
  Presets/                ← préréglages d'export Blender (copie versionnée)
  Export/                 ← fichiers .fbx produits (régénérables à partir des .blend)
    Props/  Mobilier/  Architecture/  Personnages/  Animations/
Content/Nettoyeur/
  Props/  Mobilier/  Architecture/  Personnages/  Animations/   ← assets Unreal importés
  Materiaux/                                                    ← matériaux Unreal (agent rendu)
```

Un asset garde **le même nom** du `.blend` à l'asset Unreal : `Art/Sources/Props/SM_Seau.blend` → `Art/Export/Props/SM_Seau.fbx` → `Content/Nettoyeur/Props/SM_Seau`.

## 3. Nommage

| Élément | Préfixe | Exemple |
|---|---|---|
| Mesh statique | `SM_` | `SM_Seau`, `SM_Mur_300x270` |
| Mesh squeletté | `SK_` | `SK_BrasFPS` |
| Squelette (Unreal) | `SKEL_` | `SKEL_BrasFPS` |
| Collision personnalisée | `UCX_<NomDuMesh>_00`, `_01`… | `UCX_SM_Seau_00` |
| Texture couleur de base | `T_<Nom>_BC` | `T_Seau_BC` |
| Texture de normales | `T_<Nom>_N` | `T_Seau_N` |
| Texture AO/Roughness/Metallic regroupés | `T_<Nom>_ORM` | `T_Seau_ORM` |
| Animation | `A_<Sujet>_<Action>` | `A_BrasFPS_Essuyer`, `A_Porte_Ouvrir` |
| Matériau / instance (Unreal, agent rendu) | `M_` / `MI_` | `MI_Seau` |
| Matériau dans Blender | même nom que le `MI_` visé | `MI_Seau` |

Noms sans accents ni espaces. Mots en PascalCase séparés par `_` pour les variantes.

## 4. Règles de modélisation

- **Unités** : Propriétés de la scène → Unités → Système **Métrique**, Échelle d'unité **1,0**, Longueur **Mètres**. 1 unité Blender = 1 m = 100 unités Unreal.
- **Taille réelle** : un objet a ses vraies dimensions (porte ≈ 0,90 × 2,10 m, hauteur sous plafond ≈ 2,50–2,70 m, plan de travail ≈ 0,90 m). Vérifier avec le panneau `N` → **Élément** → Dimensions.
- **Orientation** : l'avant de l'objet regarde vers **−Y** dans Blender, le haut vers **+Z**. Dans Unreal, l'avant arrive vers **+X** si *Offset Rotation* a un lacet de −90° à l'import (§8) ; sans ce réglage, il arrive vers **+Y** (mesuré avec l'anse du seau).
- **Repère d'avant** : un objet presque symétrique garde un détail visible du côté de son avant (l'anse du seau), pour contrôler l'orientation après l'import.
- **Pivot (origine)** :
  - objet posé au sol (meuble, seau) : au **centre de la base** ;
  - pièce d'architecture modulaire : à un **coin**, sur la grille ;
  - porte, tiroir, couvercle : sur l'**axe de rotation** (charnière).
- **Transformations appliquées** avant export : `Ctrl+A` → **Toutes les transformations** (échelle 1, rotation 0).
- **Topologie** : pas de faces dupliquées, pas de normales inversées (vérifier avec l'overlay **Orientation des faces**), n-gones tolérés seulement sur des faces planes.
- **Lissage** : ombrage lisse et arêtes nettes réglés dans Blender ; ils sont exportés avec le mesh.
- **Grille modulaire de l'architecture** : multiples de **0,5 m** (murs de 1, 2 ou 3 m de large), épaisseur des murs **0,15 m**. **[À fixer A003]**
- **Budgets** : voir `doc/art/charte.md`.

## 5. Collisions

- Objet interactif (Grab, Pull, contenant) : **collision simple obligatoire**. Une à quatre boîtes ou volumes convexes `UCX_<NomDuMesh>_00…` modélisés dans le même `.blend`, exportés **avec** le mesh.
- **Petit objet physique** (que le joueur porte ou tire) : dans son Blueprint, réponse de collision **Pawn = Ignore** et *Can Character Step Up On* = **No** (D045). Sinon, le joueur le pousse à travers les murs ou sous le sol.
- Architecture : boîtes `UCX_` simples, ou collision générée par Unreal si la forme est une boîte.
- Jamais de collision « Use Complex as Simple » sur un objet qui simule la physique.

## 6. UV et textures

- **UV0** : dépliage des textures, sans chevauchement sauf textures répétées volontairement (murs, sols).
- **Pas d'UV de lightmap** : l'éclairage statique est désactivé dans le projet (Lumen).
- Textures : **PNG 8 bits** pour BC et ORM, **PNG 16 bits** pour les normales si possible.
- Résolutions : voir `doc/art/charte.md` (par défaut 1024 pour un petit objet, 2048 pour un meuble).
- **Normales** : Blender produit des normales au format **OpenGL** (vert vers le haut), Unreal attend le format **DirectX**. À l'import de `T_*_N` dans Unreal, cocher **Flip Green Channel**. **[À valider avec la première texture de normales]** (le seau n'en a pas)
- **ORM** : R = occlusion ambiante, G = rugosité, B = métallique. À l'import dans Unreal : décocher **sRGB**, compression **Masks**.
- **BC** : sRGB coché (par défaut).

## 7. Export FBX (Blender)

Fichier → Exporter → **FBX (.fbx)**, avec **uniquement l'objet et ses `UCX_` sélectionnés** :

| Section | Option | Valeur |
|---|---|---|
| Inclure | Limiter à | **Objets sélectionnés** ✅ |
| Inclure | Types d'objets | **Mesh** (+ **Armature** pour un SK) |
| Transformation | Échelle | **1,00** |
| Transformation | Appliquer les échelles | **Échelle d'unités FBX** (FBX Units Scale) |
| Transformation | Avant / Haut | **−Y avant**, **Z haut** (validé : objet debout, à la bonne taille) |
| Transformation | Appliquer l'unité | ✅ |
| Transformation | Appliquer la transformation (expérimental) | ❌ |
| Géométrie | Lissage | **Face** |
| Géométrie | Appliquer les modificateurs | ✅ |
| Armature (SK) | Ajouter des os feuilles | ❌ |
| Animation | Animation précalculée | ❌ pour un SM ; ✅ uniquement pour un export d'animation (SK) |

Les réglages sont enregistrés comme **préréglage d'opérateur** nommé `Nettoyeur_SM` (et `Nettoyeur_SK`) — bouton **+** en haut de la fenêtre d'export — pour ne jamais les ressaisir. Une copie du préréglage est versionnée dans `Art/Presets/`. Pour l'installer sur un autre poste, copier le fichier dans `%APPDATA%/Blender Foundation/Blender/5.3/scripts/presets/operator/export_scene.fbx/`, puis redémarrer Blender.

## 8. Import Unreal (agent `editeur-contenu`)

Content Browser → dossier cible → **Import** → choisir le `.fbx` :

| Option | Mesh statique | Mesh squeletté / animation |
|---|---|---|
| Skeletal Mesh | ❌ | ✅ |
| Skeleton | — | **SK_Mannequin** existant pour les personnages (voir `decisions.md`), sinon créer |
| Offset Rotation | lacet (Yaw / Z) **−90°** : l'avant arrive sur +X, et l'asset garde ce réglage (D044) | **[À valider avec le premier SK]** |
| Force Front X Axis | ❌ (même effet, mais l'asset ne le mémorise pas : un réimport remettrait l'avant sur +Y) | ❌ |
| Import Collisions | ✅ (mesuré : décochée, les `UCX_` ne sont pas importées) | — |
| Fallback Collision Type | **None** si `UCX_` présent, sinon une forme simple (boîte ou convexe) | — |
| Recompute Normals | ❌ (coché par défaut : il efface les arêtes nettes réglées dans Blender) | **[À valider avec le premier SK]** |
| Combine Meshes | ✅ | — |
| Import Materials | ❌ (les matériaux sont faits par `rendu`) — un matériau uni déjà présent dans `Content/Nettoyeur/` est assigné en attendant | ❌ |
| Import Textures | ❌ (importées à part depuis `Art/Textures/`) | ❌ |
| Nanite | ❌ pour les petits objets (à décocher : la case est cochée par défaut). À revoir pour un mesh très dense | ❌ |

Après import : ouvrir le mesh, vérifier **dimensions** (onglet Details → Approx Size), **orientation** (avant vers +X), **collision** (bouton Show → Simple Collision), **nombre de triangles**, puis **Save**.

**Réimport** après une modification Blender : clic droit sur l'asset → **Reimport**. Jamais supprimer puis réimporter (cela casse les références des Blueprints). Après un réimport, contrôler que l'avant est toujours vers +X avant d'enregistrer.

## 9. Personnages et animations

- **Squelette de référence** : celui du **Mannequin UE5** (`SK_Mannequin`, déjà dans le projet). Les bras FPS et le proxy du corps sont rigués sur ce squelette (exporté d'Unreal vers Blender une fois, dans `Art/Sources/Personnages/SKEL_Mannequin_Reference.blend`), pour réutiliser les animations et l'Anim Blueprint existants.
- Proxy du corps : mesh simple, **pas de ragdoll** dans la première version (GDD §6.2).
- Objets articulés simples (porte, tiroir, couvercle) : **pas d'os**, l'animation est faite dans Unreal (Timeline ou rotation en C++/Blueprint) ; Blender fournit seulement le bon pivot.
- Cadence : **30 images/s** dans Blender. Une action Blender = une animation Unreal (`A_...`).

## 10. Contrôles avant de passer la main (checklist de l'agent Blender)

- [ ] Nom conforme au §3, fichier rangé au §2.
- [ ] Dimensions réelles vérifiées (valeurs notées dans la doc).
- [ ] Transformations appliquées, pivot conforme au §4.
- [ ] Normales correctes (overlay Orientation des faces).
- [ ] Collisions `UCX_` présentes si objet interactif.
- [ ] Triangles et textures dans le budget de la charte (valeurs notées).
- [ ] Export avec le préréglage `Nettoyeur_SM` / `Nettoyeur_SK`.
- [ ] Capture du viewport jointe ou décrite dans la doc.
