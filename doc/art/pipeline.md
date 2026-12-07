# Pipeline Blender → Unreal — NETTOYEUR

> Tenu par l'orchestrateur. Les agents de la piste art et `editeur-contenu` **suivent ce document à la lettre**.
> Version 0 — 2026-11-16. Les réglages marqués **[À valider A001]** sont des valeurs de départ : la tâche A001 les teste sur un vrai objet et les corrige si besoin. Après A001, ce document passe en version 1 et devient la référence.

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
- **Orientation** : l'avant de l'objet regarde vers **−Y** dans Blender, le haut vers **+Z**. **[À valider A001]** : l'objet doit apparaître dans Unreal avec son avant vers **+X**.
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
- Architecture : boîtes `UCX_` simples, ou collision générée par Unreal si la forme est une boîte.
- Jamais de collision « Use Complex as Simple » sur un objet qui simule la physique.

## 6. UV et textures

- **UV0** : dépliage des textures, sans chevauchement sauf textures répétées volontairement (murs, sols).
- **Pas d'UV de lightmap** : l'éclairage statique est désactivé dans le projet (Lumen).
- Textures : **PNG 8 bits** pour BC et ORM, **PNG 16 bits** pour les normales si possible.
- Résolutions : voir `doc/art/charte.md` (par défaut 1024 pour un petit objet, 2048 pour un meuble).
- **Normales** : Blender produit des normales au format **OpenGL** (vert vers le haut), Unreal attend le format **DirectX**. À l'import de `T_*_N` dans Unreal, cocher **Flip Green Channel**. **[À valider A001]**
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
| Transformation | Avant / Haut | **−Y avant**, **Z haut** **[À valider A001]** |
| Transformation | Appliquer l'unité | ✅ |
| Géométrie | Lissage | **Face** |
| Géométrie | Appliquer les modificateurs | ✅ |
| Armature (SK) | Ajouter des os feuilles | ❌ |
| Animation (SK) | Animation précalculée | ✅ (uniquement pour un export d'animation) |

Les réglages sont enregistrés comme **préréglage d'opérateur** nommé `Nettoyeur_SM` (et `Nettoyeur_SK`) — bouton **+** en haut de la fenêtre d'export — pour ne jamais les ressaisir.

## 8. Import Unreal (agent `editeur-contenu`)

Content Browser → dossier cible → **Import** → choisir le `.fbx` :

| Option | Mesh statique | Mesh squeletté / animation |
|---|---|---|
| Skeletal Mesh | ❌ | ✅ |
| Skeleton | — | **SK_Mannequin** existant pour les personnages (voir `decisions.md`), sinon créer |
| Generate Missing Collision | ❌ si `UCX_` présent, ✅ sinon | — |
| Combine Meshes | ✅ | — |
| Import Materials | ❌ (les matériaux sont faits par `rendu`) — un matériau provisoire `MI_Gris` est assigné | ❌ |
| Import Textures | ❌ (importées à part depuis `Art/Textures/`) | ❌ |
| Nanite | **[À décider A001]** | ❌ |

Après import : ouvrir le mesh, vérifier **dimensions** (onglet Details → Approx Size), **collision** (bouton Show → Simple Collision), **nombre de triangles**, puis **Save**.

**Réimport** après une modification Blender : clic droit sur l'asset → **Reimport**. Jamais supprimer puis réimporter (cela casse les références des Blueprints).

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
