# T005 — Fin de mission : inspection, écran de résultat, recommencer

**Statut :** À faire (dépend de T004)
**Agents :** `gameplay-cpp` (manager + logique), puis `editeur-contenu` (widget, terminal, input, niveau)
**Branche :** `tache/T005-fin-de-mission` (créée depuis `tache/T004-nettoyage-preuves`, voir D011)
**Étape du GDD :** §7.2 (inspection version initiale), §9.2–9.4 (échec, réussite, écran de résultat), §11 étape 9 points 6 à 9, §13.4

## Demande du développeur (2026-12-08) — à intégrer
L'état de la mission (objectifs, progression, fin de mission) doit être affiché sur un **tableau dans le van**, le véhicule qu'on conduira pour aller sur le lieu de la mission (GDD §8.1). Le « terminal » ci-dessous devient donc ce tableau ; la fiche sera réécrite après validation par le développeur de la description du déroulement d'une mission (orchestrateur, 2026-12-08).

## Objectif
Fermer la première boucle : le joueur déclenche lui-même l'inspection, le jeu calcule le résultat à partir du registre de preuves, affiche réussite ou échec avec la liste des preuves, et permet de recommencer.

## Travail attendu
### `gameplay-cpp`
1. **`AInspectionManager`** (`Source/Nettoyeur/Mission/`), un par niveau :
   - `SeuilReussite` (score de détection en %, défaut **25**, `EditAnywhere`) ;
   - `LancerInspection()` : verrouille les interactions du joueur (relâche l'objet tenu, désactive les entrées d'interaction), demande au `UEvidenceSubsystem` le score et la liste des preuves **courantes** (pas de copie gardée), mémorise le temps de mission, diffuse `OnInspectionTerminee(FResultatMission)` ;
   - `FResultatMission` (USTRUCT, BlueprintType) : score de détection, score de discrétion (100 − détection), réussite, preuves restantes (nom affichable + type + intensité), preuves neutralisées, temps de mission ;
   - `RecommencerMission()` : recharge le niveau courant (`OpenLevel` sur le nom du niveau) — tout revient à l'état connu (§13.4).
2. Un acteur **terminal** `ATerminalFinMission` avec profil d'interaction : nouvel `EInteractionType::Use` (« Utiliser ») ; l'interaction appelle `LancerInspection()`. Ajouter la ligne « E : Terminer le nettoyage » au prompt (texte réglable dans le profil ou la table du widget).
3. Supprimer la cause du faux « Mission terminée » : le personnage ne décide plus de la fin de mission (dette n° 14).

### `editeur-contenu`
1. `WBP_Resultat` (parent C++ `UWidgetResultat` si une logique est nécessaire, sinon UMG simple) : score, réussite/échec, liste des preuves restantes et neutralisées, temps, boutons **Recommencer** et **Quitter**. Mode d'entrée UI + curseur visible pendant l'écran.
2. Retirer le bloc Blueprint « Mission terminée » de `BP_FirstPersonCharacter` (décrit nœud par nœud au développeur).
3. Placer `BP_InspectionManager` et `BP_TerminalFinMission` dans `Lvl_FirstPerson`.

## Fichiers / assets autorisés
`Source/Nettoyeur/Mission/*`, `InteractionTypes.h` (ajout de `Use`), `InteractionComponent.h/.cpp` (verrouillage), `WidgetInteraction.*` (texte `Use`), `BP_FirstPersonCharacter` (retrait du bloc), nouveaux `BP_InspectionManager`, `BP_TerminalFinMission`, `WBP_Resultat`, `Lvl_FirstPerson`.

## Critères d'acceptation (GDD §13.4)
- [ ] Viser le terminal affiche « E : Terminer le nettoyage » ; E lance l'inspection.
- [ ] Pendant et après l'inspection, plus aucune interaction (Grab, Pull, Essuyer) n'est possible.
- [ ] Le score affiché est celui du `UEvidenceSubsystem` au moment de l'inspection (preuves nettoyées entre-temps prises en compte).
- [ ] Tout nettoyer → réussite ; ne rien nettoyer → échec : les deux issues existent.
- [ ] L'écran liste les preuves restantes et neutralisées, le temps de mission.
- [ ] « Recommencer » remet toutes les preuves et tous les objets à leur état et position de départ.
- [ ] Plus aucun « Mission terminée » après la première preuve.
- [ ] Compilation sans nouvel avertissement ; journaux conformes (notions : `USTRUCT`, `OpenLevel`, mode d'entrée UI).
