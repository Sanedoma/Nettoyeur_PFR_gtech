# Journal — orchestrateur

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

## T001 — Unifier la visée, nettoyage par le profil, prompt par interaction — 2026-11-13 → 2026-11-16

### 1. Fichiers créés / modifiés
- `doc/taches/T001-unifier-visee.md` : statut « En cours » → « Terminé » ; section « Extension demandée par le développeur (2026-11-16) » ajoutée (prompt par interaction) ; critères cochés après validation en jeu.
- `doc/00_etat-projet.md` : T001 terminée, dette n° 1, 2, 4, 5, 7, 13, 16 et B1 soldées, n° 15 partielle ; remarques QA reportées pour T003/T004 ; T002 en cours.
- `doc/decisions.md` : D007 (prompt = widget à parent C++).
- `doc/agents/gameplay-cpp.md` : deux corrections factuelles (« 5 notions », compilation faite par QA).
- Ce journal.

### 2. Implémentation du code
Aucune par l'orchestrateur : voir `doc/agents/gameplay-cpp.md` (T001 et T001 extension).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur
Aucune par l'orchestrateur. Le développeur a : nettoyé les graphes (B1) de `BP_FirstPersonCharacter` et `WBP_Interaction` ; reparenté `WBP_Interaction` vers `WidgetInteraction` (Graph → Class Settings → Parent Class) ; supprimé la fonction `AfficherInteraction`.

### 5. Compilation et tests
- QA ×2 : Build.bat éditeur fermé, 0 erreur, 0 avertissement (2026-11-13 et 2026-11-16).
- Validation humaine en jeu : OK le 2026-11-16. Non testables : Grab (aucun objet [Grab], T002) et l'affichage multi-lignes (aucun objet à deux interactions).

### 6. Git
- Branche `tache/T001-unifier-visee` depuis `master`.
- Commits : partie principale (commit de sauvegarde avant l'extension), extension + B1 (commit de sécurité avant reparentage), reparentage de `WBP_Interaction` + documentation de clôture.
- Merge `--no-ff` dans `master`, push. Exclu volontairement : le PointLight non suivi (`Content/__ExternalActors__/.../I6/`), décision du développeur attendue.

### 7. Résultat et points ouverts
- T001 terminée. Tâche suivante lancée : T002.
- Toujours en attente du développeur : le PointLight non suivi, `BP_FirstPersonCharacter_Backup`.

## T000 — Vérifier la config éditeur et documenter l'existant — 2026-11-12

### 1. Fichiers créés / modifiés
- `doc/taches/T000-verification-et-doc-existant.md` : statut « En cours » puis « Terminé » ; trois derniers critères cochés après la validation du développeur.
- `doc/00_etat-projet.md` : réécrit avec les constats de T000 (lignes ❓ / 🟡 levées, dette n° 1 à 16 + B1/B2 répartie par tâche, points en attente du développeur).
- `doc/taches/T001-unifier-visee.md`, `T002-lancer-objet.md`, `T003-preuves-et-score.md` : section « Hérité de T000 » ajoutée en fin de fiche (quelle dette chaque tâche reprend).
- Ce journal.

### 2. Implémentation du code
Aucune par l'orchestrateur. Seule modification de code de la tâche : `InteractionTypes.h` réenregistré en UTF-8 par `gameplay-cpp` (voir son journal §3).

### 3. Configuration
Aucune.

### 4. Étapes dans l'éditeur
Aucune par l'orchestrateur. Le développeur a fait les tests A, B, C de la procédure QA (`doc/agents/qa.md`) : affichage de « Traîner », nettoyage 4 × E, Pull avec R → tous OK.

### 5. Compilation et tests
- Compilation faite par `qa` éditeur fermé : succès, 0 erreur, 0 warning.
- Validation humaine : OK le 2026-11-12. Grab non testable (aucun objet [Grab]) → reporté en T002.

### 6. Git
- Branche `tache/T000-verification-existant` créée depuis `master`.
- Commit `T000: documenter l'existant et passer InteractionTypes.h en UTF-8`, puis merge dans `master` et push.
- **Volontairement exclus du commit** (décision du développeur attendue) : la modification de `Nettoyeur.uproject` (version `"5.7"` + plugin EngineWire) et le fichier non suivi `Content/__ExternalActors__/.../I6/M8RK6YKWGV6E3Q8C5UHZX3.uasset` (PointLight). Ils restent dans la copie de travail.
- Équivalent manuel : `git checkout -b tache/T000-verification-existant`, `git add doc/ Source/Nettoyeur/InteractionTypes.h`, `git commit`, `git checkout master`, `git merge --no-ff tache/T000-verification-existant`, `git push`.

### 7. Résultat et points ouverts
- T000 terminée. Prochaine tâche : T001.
- En attente du développeur : `Nettoyeur.uproject`, le PointLight non suivi, `BP_FirstPersonCharacter_Backup`.
- Remarques mineures de la QA laissées en l'état (non bloquantes) : 4 notions sans lien vers la doc officielle, §5 de `gameplay-cpp.md` qui dit « compilation non réalisée » (faite ensuite par QA).
- Pour la QA : depuis Git Bash, Build.bat échoue à cause de l'espace dans « Program Files » ; le lancer depuis PowerShell (`& "C:/Program Files/.../Build.bat" ...`).

---

## T011 — Corrections R6 / R7 de la revérification QA n° 2 — 2026-12-14
- **R7 (touches dans la doc)** : depuis D019, porter = **clic droit maintenu**, armer le lancer = clic gauche pendant le port, lancer ou poser = relâcher le clic droit. Corrigé dans la fiche T011 (Q7, Q9, tests 5, 7, 8, 9, 11), les journaux `gameplay-cpp.md` (entrée D037) et `editeur-contenu.md` (entrées T011), `00_etat-projet.md` (inputs), et dans les commentaires de `Housse.cpp/.h`, `InteractionComponent.cpp`. Texte par défaut C++ du prompt Grab (`WidgetInteraction.cpp`) aligné sur celui de `WBP_Interaction` : « Clic droit (maintenir) : Porter » (sans effet en jeu tant que le widget le surcharge ; `.cpp` seul → Live Coding suffit).
- **R6 (scénario de réussite)** : pas de rééquilibrage. Le saignement du corps traîné et des morceaux portés est voulu (D024, D029) : le scénario de réussite inclut maintenant **nettoyer les traces laissées** (QA : 27,1 % sans, 20,3 % en en nettoyant 2). Valeurs attendues réécrites (Q14, test du développeur 15).
- **N1** : Q13 précise « vitesse de ronde 1 ». N2–N4 laissés en limites connues (dépôt non réexaminé si la housse est reprise dans la zone ; lancer très rapide à bas FPS ; corps tiré qui pousse la housse ouverte).
