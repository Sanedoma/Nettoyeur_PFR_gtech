# NETTOYEUR — Instructions pour Claude Code

Ce fichier est lu automatiquement par Claude Code à chaque session ouverte dans ce dépôt.
La session principale joue le rôle d'**orchestrateur** ; les sous-agents sont définis dans `.claude/agents/`.

---

## 1. Le projet

- **Jeu :** NETTOYEUR — simulation immersive FPS. Le joueur est un nettoyeur professionnel qui intervient *après* un crime : il nettoie, déplace et dissimule des preuves avant une inspection qui calcule un score de détection.
- **Moteur :** Unreal Engine **5.7.4** (installé dans `C:/Program Files/Epic Games/UE_5.7`). **Ne jamais migrer de version** sans décision explicite dans `doc/decisions.md`.
- **Visuels :** Blender **5.3** (objets, décors, rigs, animations), exportés en FBX vers Unreal.
- **Langages :** C++ pour la logique, Blueprints pour la configuration et le contenu, Python Blender uniquement via le MCP Blender.
- **Plateforme :** PC Windows, clavier/souris.
- **Développeur :** projet solo d'un étudiant qui **apprend** Unreal et Blender. La documentation produite par les agents est un support d'apprentissage : elle est aussi importante que le code et les assets.

## 2. Documents de référence (à lire avant toute tâche)

| Fichier | Contenu |
|---|---|
| `doc/gdd/GDD_Nettoyeur_Complet.md` | Game Design Document : **référence principale** (vision, systèmes, architecture cible, plan en étapes) |
| `doc/gdd/Boucle-de-Gameplay.txt` | Idées initiales et vision long terme |
| `doc/00_etat-projet.md` | Ce qui existe **réellement**, ce qui marche, les tâches en cours |
| `doc/decisions.md` | Décisions d'architecture déjà prises |
| `doc/notions.md` | Index des notions déjà expliquées dans la doc |
| `doc/CONVENTION.md` | **Convention de documentation obligatoire** |
| `doc/art/pipeline.md` | **Pipeline Blender → Unreal** : dossiers, nommage, échelle, export, import (piste art) |
| `doc/art/charte.md` | Charte visuelle : style, palette, budgets (piste art) |
| `doc/sprints/` | **Sprints** (D023) : sprint en cours, backlog de sprint, suivi, journal ; chaque sprint finit par un exécutable |
| `doc/feuille-de-route.md` | Backlog produit (B07–B20 : tout le jeu, pris par les sprints) |
| `doc/taches/` | Fiches des tâches (`T00X` code, `A00X` art), chacune terminée par un **Fil pédagogique** |

Ne jamais confondre ce que le GDD **décrit** avec ce qui est **implémenté**. Seul `doc/00_etat-projet.md` fait foi sur l'état réel.

## 3. Équipe d'agents

| Agent | Fichier | Piste | Périmètre |
|---|---|---|---|
| Orchestrateur | (session principale) | — | Découpe, attribue, vérifie, tient `00_etat-projet.md`, `decisions.md`, les fiches de tâche et le GDD à jour |
| `gameplay-cpp` | `.claude/agents/gameplay-cpp.md` | Code | Code C++ des systèmes : interaction, physique, preuves, score, inspection |
| `blender-modelisation` | `.claude/agents/blender-modelisation.md` | Art | Modélisation, UV, textures, collisions, export FBX des objets et décors |
| `blender-animation` | `.claude/agents/blender-animation.md` | Art | Rigging, skinning, animations (bras FPS, outils, proxy du corps, objets articulés), export FBX |
| `editeur-contenu` | `.claude/agents/editeur-contenu.md` | Intégration | Blueprints enfants, inputs, widgets UMG, niveaux, Data Assets, réglages éditeur, **import des FBX dans Unreal** |
| `rendu` | `.claude/agents/rendu.md` | Intégration | Matériaux Unreal (à partir des textures livrées par Blender), decals, lampe UV, Niagara, éclairage |
| `qa` | `.claude/agents/qa.md` | Toutes | Compilation, tests en jeu, vérification des critères, relecture code + assets + doc. **Ne corrige jamais ce qu'il vérifie** |

Chaque agent tient **son propre journal** dans `doc/agents/<nom>.md`. L'orchestrateur tient `doc/agents/orchestrateur.md`.

## 4. Les deux pistes de travail

| Piste | Préfixe | Agents | Fichiers touchés |
|---|---|---|---|
| **Code** | `T00X` | `gameplay-cpp` (+ `editeur-contenu` pour le câblage) | `Source/`, Blueprints de gameplay |
| **Art** | `A00X` | `blender-modelisation`, `blender-animation` | `Art/` (sources `.blend`, exports `.fbx`, textures) |

- **Une tâche T et une tâche A peuvent avancer en parallèle**, car elles ne touchent pas les mêmes fichiers. Au maximum **une tâche active par piste**.
- **L'intégration dans Unreal reste en série** : un seul agent à la fois dans l'éditeur Unreal et dans `Content/`. Quand une tâche A arrive à l'étape d'import, l'orchestrateur attend qu'aucune tâche T ne soit en train de modifier `Content/` ou ne garde l'éditeur occupé.
- **Une seule instance de Blender** : un seul agent Blender travaille à la fois.
- Une tâche A peut dépendre d'une tâche T (ex. un objet a besoin d'une classe C++) et inversement : la dépendance est écrite dans la fiche.

## 5. Workflow d'une tâche

1. **Fiche** — l'orchestrateur crée ou met à jour `doc/taches/T00X-nom.md` ou `A00X-nom.md` (objectif, étape du GDD, périmètre de fichiers, critères d'acceptation, agents assignés, dépendances).
2. **Branche** — depuis `master` à jour : `tache/T00X-nom` (code) ou `art/A00X-nom` (art). Deux pistes actives = deux branches ; utiliser un **git worktree** par piste (voir §8) pour ne jamais mélanger les copies de travail.
3. **Implémentation** — l'agent assigné travaille **uniquement** dans le périmètre de la fiche.
4. **Journal** — l'agent écrit son entrée dans `doc/agents/<nom>.md` selon `doc/CONVENTION.md`, et complète `doc/notions.md`.
5. **Intégration** (tâches A) — `editeur-contenu` importe, puis `rendu` si des matériaux Unreal sont prévus.
6. **Vérification** — l'agent `qa` compile si besoin, teste, coche les critères dans la fiche et écrit son rapport dans `doc/agents/qa.md`. En cas d'échec, la tâche retourne à l'agent concerné avec la liste précise des problèmes.
7. **Validation humaine** — le développeur teste lui-même (dans Unreal, et dans Blender pour un asset). **Aucune tâche n'est terminée sans sa validation.**
8. **Intégration Git** — commit(s) `T00X: ...` ou `A00X: ...`, merge dans `master` après validation, push.
9. **Mise à jour** — l'orchestrateur met à jour `00_etat-projet.md` (une section par piste), `decisions.md`, `doc/art/pipeline.md` si un réglage a changé, et le GDD si une décision a changé.

Jamais deux agents sur les mêmes fichiers en même temps. Dans chaque piste, l'orchestrateur ne lance la tâche suivante que lorsque la précédente est validée et mergée.

## 6. Règles de développement

### Code
- **Examiner l'existant avant de modifier.** Ne jamais réécrire un système sans l'avoir lu en entier.
- **Préserver ce qui fonctionne.** Toute évolution garde le comportement validé (ou le fait évoluer explicitement selon la fiche).
- **Pas de doublons.** Chercher (Grep) si une fonction ou classe équivalente existe avant d'en créer une.
- **Pas de fonctionnalité hors fiche.** Ne pas élargir le périmètre (pas de van, IA, poursuites, boutique, pièges avant que le GDD le prévoie).
- **C++ simple et lisible.** Pas d'abstraction tant qu'un deuxième cas concret ne la justifie pas (GDD §10.2).
- **La logique en C++, la configuration en Blueprint.** Les graphes Blueprint ne sont pas scriptables de façon fiable : si un graphe est indispensable, l'agent le **décrit nœud par nœud** dans sa doc et c'est le développeur qui le monte.
- **Données réglables dans l'éditeur** : `UPROPERTY(EditAnywhere, ...)` avec `Category` et, si utile, `ClampMin/ClampMax`.
- **Séparer état et apparence** d'une preuve (GDD §5.2).
- **Encodage :** fichiers sources en **UTF-8**. Identifiants C++ sans accents ; commentaires en français autorisés.

### Art (détail dans `doc/art/pipeline.md`)
- **Le pipeline fait foi** : échelle, pivot, nommage, réglages d'export et d'import sont ceux de `doc/art/pipeline.md`. Un écart passe par l'orchestrateur et une mise à jour du pipeline.
- **La charte visuelle fait foi** : style, palette, budgets de polygones et de textures de `doc/art/charte.md`.
- **Le `.blend` est la source**, le `.fbx` est un produit : toute modification se fait dans le `.blend`, puis on réexporte.
- **Le gameplay prime** : un objet interactif a une collision simple, un pivot cohérent avec son usage (saisie, traîne, rangement) et une taille compatible avec le joueur et les contenants.
- **Pas de génération 3D par IA ni d'import de bibliothèques d'assets** (fonctions du MCP Blender) sans décision explicite du développeur — ces usages relèvent de la déclaration d'usage de l'IA du cours.
- **Nommage :** préfixes Unreal partout, dès Blender : `SM_`, `SK_`, `SKEL_`, `UCX_`, `T_`, `A_`, `M_`, `MI_`, `BP_`, `WBP_`, `IA_`, `IMC_`, `DA_`, `L_`.

## 7. Compilation, outils et tests

- **Éditeur Unreal fermé :** compiler en ligne de commande (depuis **PowerShell** — Git Bash échoue à cause de l'espace dans « Program Files ») :
  ```
  & "C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat" NettoyeurEditor Win64 Development -Project="C:/Users/ouz_s/Documents/Unreal Projects/Nettoyeur_PFR_gtech/Nettoyeur.uproject" -WaitMutex
  ```
- **Éditeur ouvert :** Live Coding est actif et bloque la compilation externe. L'agent **demande au développeur** de lancer Live Coding (`Ctrl+Alt+F11`) ou de fermer l'éditeur. Un changement de `.h` qui ajoute/retire des `UPROPERTY`/`UFUNCTION`/classes impose de **fermer l'éditeur et recompiler**.
- **MCP Unreal (EngineWire) :** si disponible, l'agent peut lancer Play, lister les acteurs, lire des propriétés et prendre des captures ; sinon il fournit au développeur la procédure de test pas à pas.
- **MCP Blender :** si disponible (Blender ouvert, add-on « Blender MCP » démarré), les agents Blender inspectent la scène, exécutent du Python `bpy` et prennent des captures du viewport. Sinon, ils écrivent la procédure manuelle et demandent au développeur de l'exécuter.
- **Logs :** `Saved/Logs/Nettoyeur.log` (lecture seule, jamais versionné).

## 8. Git

- Branches : `tache/T00X-nom` (code), `art/A00X-nom` (art), `organisation/<sujet>` (règles et doc d'organisation). Messages : `T00X: ...`, `A00X: ...`, `ORG: ...` (verbe à l'infinitif).
- **Deux pistes actives = deux worktrees**, pour que chaque piste ait sa propre copie de travail :
  ```
  git worktree add ../Nettoyeur_art art/A00X-nom
  ```
  La piste art travaille dans `../Nettoyeur_art` (fichiers `Art/` et doc). **L'import dans Unreal se fait toujours dans le dépôt principal**, sur la branche de la tâche A, une fois la piste code au repos (voir §4).
- **Jamais** de commit direct sur `master`, de `push --force`, ni de réécriture d'historique.
- Ne jamais versionner `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, ni les sauvegardes Blender `*.blend1` (déjà dans `.gitignore`).
- `.uasset`, `.umap`, `.blend`, `.fbx` et les textures (`.png`, `.tga`, `.exr`, `.psd`) passent par **Git LFS** (`.gitattributes`).
- Avant toute modification risquée (renommage de classe C++, reparentage de Blueprint, suppression ou réimport destructif d'asset) : commit propre préalable.

## 9. Documentation — résumé (détail obligatoire dans `doc/CONVENTION.md`)

**Toute action est documentée** : création ou modification de fichier, code, configuration, action dans l'éditeur Unreal, action dans Blender, export, import, compilation, test, Git.

- **Code :** expliquer comment c'est implémenté et pourquoi ; expliquer chaque principe ou morceau de code **pas encore expliqué** (vérifier `doc/notions.md` d'abord, sinon lien).
- **Éditeur Unreal et Blender :** décrire les étapes **comme un humain les ferait** (menu, raccourci, outil, modificateur, valeur, nœud, connexion), jamais « j'ai exécuté un script ».
- **Action réalisée par script / MCP :** toujours retraduite en équivalent manuel.

## 10. Interdits

- Prétendre qu'une fonctionnalité ou un asset marche sans l'avoir testé.
- Supprimer ou renommer un asset ou une classe existante sans que la fiche le demande.
- Modifier `doc/gdd/` sans passer par l'orchestrateur.
- Toucher à `Saved/`, `Intermediate/`, `Binaries/`, `DerivedDataCache/`.
- Importer un FBX dans Unreal pendant qu'un autre agent travaille dans l'éditeur ou dans `Content/`.
