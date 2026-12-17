# T000 — Vérifier la config éditeur et documenter l'existant

**Statut :** Terminé — validé par le développeur le 2026-11-12
**Agents :** `editeur-contenu` (partie A), puis `gameplay-cpp` (partie B)
**Branche :** `tache/T000-verification-existant`
**Étape du GDD :** préalable (§10.1 : « le code actuel doit être examiné avant de choisir les signatures définitives »)

## Objectif
Savoir exactement comment le prototype actuel est câblé, et amorcer la documentation (`doc/notions.md`) à partir du code déjà écrit, pour que les tâches suivantes partent d'une base connue.

## Partie A — `editeur-contenu` (lecture seule, aucune modification d'asset)
Vérifier et documenter :
1. La classe parente de `BP_FirstPersonCharacter` (est-ce `APersonnageNettoyeur` ?).
2. Les composants présents dans `BP_FirstPersonCharacter` (y a-t-il `UComposantNettoyage` ? `UInteractionComponent` ?), et dans quel ordre.
3. Le graphe d'événements de `BP_FirstPersonCharacter` : comment `IA_Essuyer`, `IA_Grab`, `IA_Pull` sont reliés (nœud par nœud).
4. Comment `WBP_Interaction` est créé, ajouté à l'écran et passé à `DefinirWidgetInteraction` ; le contenu de sa fonction `AfficherInteraction` et de l'événement lié à `OnProgressionNettoyageChanged`.
5. Les touches associées dans `IMC_Default`.
6. Les réglages de `BP_PreuveNettoyable`, `BP_ObjetGrab_Test1`, `BP_ObjetPull_Test` (mesh, physique, profil d'interactions).
7. Le Game Mode et la map par défaut (Project Settings → Maps & Modes) ; à quoi sert `L_Maison01`.
8. Le rôle de `BP_FirstPersonCharacter_Backup` (à garder ? — ne pas supprimer, signaler).

## Partie B — `gameplay-cpp`
1. Documenter **rétroactivement** le code existant (`PersonnageNettoyeur`, `InteractionComponent`, `InteractionProfileComponent`, `InteractionTypes`, `ComposantNettoyage`, `PreuveNettoyable`) : comment chaque classe fonctionne et comment elles collaborent.
2. Expliquer toutes les notions rencontrées et remplir `doc/notions.md` (ex. `UCLASS`/`UPROPERTY`/`UFUNCTION`, `GENERATED_BODY`, `TObjectPtr`, `CreateDefaultSubobject`, Actor Component, Tick, Line Trace vs Sweep, canaux de collision, Physics Handle, interpolation `VInterpTo`, `UENUM`, delegate dynamique multicast, `ProcessEvent`).
3. **Seule modification de code autorisée :** réenregistrer `InteractionTypes.h` en UTF-8 pour corriger l'affichage de « Traîner ». Aucun autre changement.

## Hors périmètre
Toute correction de la dette technique (traitée en T001+).

## Critères d'acceptation
- [x] `doc/agents/editeur-contenu.md` décrit les 8 points de la partie A, graphes nœud par nœud. *(QA 2026-11-12)*
- [x] `doc/agents/gameplay-cpp.md` explique chaque classe existante et leurs liens. *(QA 2026-11-12)*
- [x] `doc/notions.md` contient au moins les notions listées en B.2, chacune avec un lien. *(QA 2026-11-12 : 40/40 ancres résolues)*
- [x] `InteractionTypes.h` est en UTF-8 ; le projet compile ; « Traîner » s'affiche correctement dans l'éditeur. *(QA : UTF-8 ✔ et compilation ✔ ; affichage « Traîner » validé par le développeur 2026-11-12)*
- [x] Non-régression : nettoyage, Grab et Pull fonctionnent comme avant. *(nettoyage et Pull validés par le développeur 2026-11-12 ; Grab non testable en l'état — aucun objet [Grab], voir partie A point 6, reporté)*
- [x] L'orchestrateur a mis à jour `doc/00_etat-projet.md` (lignes ❓ / 🟡 levées). *(2026-11-12)*

## À vérifier par `qa` (partie B)
1. **Éditeur fermé**, compiler avec Build.bat (`CLAUDE.md` §6) : 0 erreur, 0 nouvel avertissement.
2. `git diff Source/` : seule la ligne 14 de `InteractionTypes.h` change (`Drag … "Traîner"`), octet `EE` → `C3 AE` ; `file` indique UTF-8, CRLF conservé.
3. Dans l'éditeur : `BP_ObjetPull_Test` → `InteractionProfile` → *Allowed Interactions* → la liste déroulante affiche « Traîner » (ne rien enregistrer).
4. Non-régression en jeu (`Lvl_FirstPerson`) : 4 × E sur `BP_PreuveNettoyable` → barre par quarts puis disparition ; R maintenu sur `BP_ObjetPull_Test` → glisse au sol, relâcher R → lâché.
5. Relecture : `doc/agents/gameplay-cpp.md` (entrée T000 partie B) couvre les 6 classes et leur collaboration ; `doc/notions.md` section C++ contient les 14 notions de B.2 ; les ancres des liens fonctionnent ; cliquer quelques liens de doc officielle (non vérifiables automatiquement).

## Fil pédagogique
- **Ce que le joueur voit :** rien de nouveau en jeu : on nettoie toujours la plaque grise avec E et on tire le cube avec R, comme avant. Le seul changement visible est dans l'éditeur : le mot « Traîner » s'affiche enfin correctement, au lieu de « Tra�ner ».
- **L'idée en mots simples :** avant de réparer une vieille voiture, on ouvre le capot et on note chaque pièce : à quoi elle sert, à quoi elle est branchée, ce qui est cassé. Ici, on fait l'inventaire du projet (Blueprints, touches, classes C++) avant de toucher à quoi que ce soit. On répare une seule chose, toute petite : un mot mal écrit.
- **Ce qu'on apprend :** lire un projet existant avant de le modifier ; trouver la classe C++ parente d'un Blueprint ; les composants d'acteur (Actor Component) ; `UCLASS` / `UPROPERTY` / `UFUNCTION` ; le Tick ; Line Trace contre Sweep ; le Physics Handle ; les delegates ; Input Action et Mapping Context ; l'encodage UTF-8. Voir `doc/notions.md` (sections C++ Unreal, Moteur, Physique, Entrées).
- **Étapes à refaire :** 1) ouvrir `BP_FirstPersonCharacter` → Class Settings → noter la classe parente ; 2) lister ses composants ; 3) suivre les graphes d'`IA_Essuyer`, `IA_Grab`, `IA_Pull` ; 4) lire les touches d'`IMC_Default` ; 5) lire chaque classe C++ et dessiner qui appelle qui ; 6) réenregistrer `InteractionTypes.h` en UTF-8 ; 7) compiler (éditeur fermé) et retester E et R. Détail : journaux `editeur-contenu.md` (T000 partie A) et `gameplay-cpp.md` (T000 partie B).
- **Pièges rencontrés :** le « î » de « Traîner » s'affichait mal parce que le fichier `.h` n'était pas en UTF-8 → le réenregistrer en UTF-8, sans rien changer d'autre ; `Build.bat` lancé depuis Git Bash échouait à cause de l'espace dans « Program Files » → le lancer depuis PowerShell ; Grab impossible à tester : aucun objet n'avait [Saisir], la caisse de test avait une racine vide (Geometry Collection) et le relâchement du clic n'était branché à rien → noté comme dette et réglé en T002. Leçon : un inventaire honnête trouve les problèmes avant qu'ils ne surprennent.
- **Pour aller plus loin :** choisis une classe (par exemple `InteractionProfileComponent`) et dessine sur papier qui l'utilise et ce qu'elle utilise ; ou trouve dans `IMC_Default` quelle touche fait sauter le joueur.
