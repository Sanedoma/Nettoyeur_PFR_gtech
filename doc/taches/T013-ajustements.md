# T013 — Ajustements du Sprint 1

**Statut :** En cours (démarrée le 2026-12-22)
**Agents :** `gameplay-cpp`, puis `editeur-contenu` seulement si un asset doit changer, puis `qa`
**Branche :** `tache/T013-ajustements`, depuis `master`
**Sprint :** 2 — Plus de façons de dissimuler (D042)
**Étape du GDD :** §5.5 (score), §5.6 (réactions en chaîne), §9.4 (résultat) ; D025, D029, D030, D034, D037, D043
**Dépend de :** Sprint 1 (mergé)

## Objectif
Reprendre les remarques laissées de côté à la fin du Sprint 1, avant d'ajouter de nouvelles mécaniques.

## Règles

### 1. Score de la police en points (D043, choix du développeur)
- **Suspicion** = somme, pour les preuves **vues** par la police, de gravité × intensité au moment où elles sont vues. On ne divise plus par rien.
- Réussite si la suspicion est **inférieure ou égale au seuil en points** et que le joueur n'est pas arrêté.
- Le seuil est un réglage de `UMissionDataAsset`. Pour `DA_Mission_Maison` : **13 points** (25 % de 53 = 13,25).
- Les preuves non vues ne comptent ni pour ni contre le joueur. Créer des traces ne peut donc plus faire baisser le score.
- L'écran de résultat, le verdict (D034), le tableau des objectifs, les journaux et les commandes parlent en points. Exemple : « Suspicion : 17 points (seuil : 13) ». Les preuves non vues restent listées à part, sans laisser croire qu'elles comptent.
- Le **score de détection** en pourcentage (risque en cours de partie, toutes les preuves actives) est un autre indicateur : il ne change pas.

### 2. Housse ouverte déplacée maladroitement
Seulement si la housse est **ouverte, non vide et portée** :
- **Elle fuit** : du sang tombe à intervalle de distance réglable, avec le composant de saignement existant (preuves d'origine Joueur, plafonnées).
- **Une secousse fait sortir un élément**, à côté de la housse, avec sa physique et sa preuve de nouveau actives.
  - Une secousse est un choc contre le décor, ou un balancement brusque **par rapport au porteur**. Marcher normalement n'en est pas une.
  - Un seul élément sort à la fois, avec un délai minimum entre deux. Il ne doit pas être ravalé aussitôt.
- Fermée ou vide : rien de tout cela.

### 3. Limites relevées par la QA de T011
- **N2** : une housse (ou un objet) reprise puis relâchée **sans sortir** d'une zone Dehors doit être réexaminée au moment où on la lâche.
- **N4** : le corps tiré doit pouvoir être rangé dans la housse ouverte sans la pousser devant lui.
- **N3**, à examiner seulement : à bas nombre d'images par seconde, un objet lancé vite a traversé une zone Dehors sans être évacué. Le corriger si c'est simple, sinon l'expliquer.

### 4. Corps cloué
Le prompt « R (maintenir) : Tirer » ne s'affiche pas sur un corps cloué. Il apparaît une fois le corps décroché.

## Fichiers et assets autorisés
- `Source/Nettoyeur/Corps/*`, `Mission/*`, `Evidence/*`, `InteractionComponent.*`, `InteractionProfileComponent.*`, `WidgetInteraction.*`.
- `DA_Mission_Maison` (seuil), et les widgets de mission si un texte y est écrit en dur.
- Doc : la fiche, les journaux, `doc/notions.md`.

## Hors périmètre
- Le composant contenant générique (T016), la lampe UV (T014), les gants et les traces de pas (T015).
- Modifier `L_Maison` ou son équilibrage (T019).

## Critères d'acceptation
- [ ] Compilation sans erreur ni avertissement.
- [ ] La suspicion ne dépend que des preuves vues : à preuves vues identiques, ajouter des preuves non vues ne change rien.
- [ ] Dans `L_Maison` : sans rien faire, 40 points → échec ; scénario de réussite joué avec les vrais gestes → 13 points ou moins.
- [ ] Le résultat, le verdict et le tableau affichent des points. Aucun ancien texte en « % » ne reste pour le score de la police.
- [ ] Housse ouverte et pleine : elle fuit quand on la porte et perd un élément sur une secousse. Fermée ou vide : rien. Une marche normale ne fait rien sortir.
- [ ] N2 et N4 corrigés. N3 corrigé ou expliqué.
- [ ] Pas de prompt « Tirer » sur un corps cloué ; il revient après le décrochage.
- [ ] Aucune régression : housse, évacuation, saignement du corps, ronde, fuite en 3e personne, arrestation. Log sans Warning ni Error du jeu.
- [ ] Journaux, notions et **Fil pédagogique** conformes.

## Consignes QA (rappel)
- Pas de Python sur les delegates de jeu, pas de `set_editor_property` en PIE, le fichier enregistré fait foi.
- Tester avec les vrais gestes. Touches : D019 (porter = clic droit maintenu).
- Ronde à vitesse 1 pour les arrestations.

## Fil pédagogique
*(Rempli à la validation — modèle dans `doc/sprints/README.md` §4.)*
