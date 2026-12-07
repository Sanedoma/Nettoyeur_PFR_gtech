# J001 — Journal des prompts

> Tenu par l'orchestrateur. Sert de base aux « captures d'écran de prompt » du compte rendu : le développeur fait les captures dans l'application Claude ; ce fichier garde le texte et l'ordre.

## 1. Demande du développeur à l'orchestrateur (2026-11-16)
> « Je veux qu'on s'occupe de ce jalon avec l'implémentation d'une tache de sang avec des animations pour la progression du nettoyage qui sera implémentée dans Unreal comme objet essuyable. »

## 2. Découpage par l'orchestrateur
Fiche `doc/taches/J001-jalon-tache-de-sang.md` : trois pistes.
- **Blender** (`blender-modelisation`) : mesh, textures, masque d'effacement, aperçu animé, export FBX, captures.
- **C++** (`gameplay-cpp`), en parallèle : animation du paramètre `Progression` du matériau à chaque essuyage.
- **Unreal par MCP** (`editeur-contenu` + `rendu`), après les deux : import, matériau, Blueprint, placement, captures.

## 3. Prompts envoyés aux agents (résumés)
| # | Agent | Résumé du prompt |
|---|---|---|
| 1 | `blender-modelisation` | Modéliser `SM_TacheSang` (flaque 0,60 × 0,45 m + gouttes, ≤ 3 mm d'épaisseur, ≤ 2 000 triangles), produire BC / ORM / Masque en 1024², matériau d'aperçu avec Progression animée 0 → 1, exporter le FBX selon le pipeline, enregistrer des captures numérotées. |
| 2 | `gameplay-cpp` | Dans `APreuveNettoyable` : créer un Material Instance Dynamic, animer `Progression` en ~0,4 s à chaque essuyage, masquer la preuve à la fin de l'animation ; ne rien casser si le matériau n'a pas le paramètre. |

| 3 | `blender-modelisation` (reprise) | Reprendre après une interruption, sans refaire ce qui existe : terminer textures, export, captures, journal. |
| 4 | `editeur-contenu` | Par le MCP Unreal : importer le FBX et les 3 textures selon le pipeline, créer `BP_TacheSang` (enfant de la preuve nettoyable), placer 2 taches dans `Lvl_FirstPerson`, faire les captures de chaque étape et le tableau « demande MCP → résultat → équivalent manuel ». |

| 5 | `rendu` | Par le MCP Unreal : créer `M_TacheSang` (Masked, paramètre `Progression`, bande de bord sombre et mate comme l'aperçu Blender) et `MI_TacheSang`, l'assigner à `BP_TacheSang`, tester l'effacement à 0 / 25 / 50 / 75 / 100 % puis en Play, faire les captures et noter des extraits du code `ue_python` exécuté. |

_(complété au fil du jalon)_
