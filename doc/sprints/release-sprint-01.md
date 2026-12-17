# Nettoyeur — Sprint 1 : MVP « la maison »

Premier exécutable jouable de **Nettoyeur**, une simulation FPS où l'on joue un nettoyeur professionnel. Il arrive **après** un crime et doit faire disparaître les preuves avant le passage de la police.

> Projet étudiant (Unreal Engine 5.7). Version de développement en formes grises (greybox) : pas encore de graphismes finaux ni de son.

## Installer et lancer
1. Télécharger `Nettoyeur-sprint-01-win64.zip` et le décompresser.
2. Lancer `Nettoyeur.exe`.

**Configuration** : Windows 10 ou 11 64 bits, carte graphique compatible DirectX 12. Le jeu occupe environ 720 Mo une fois décompressé.

## Le jeu
- **Menu principal** : Jouer ou Quitter.
- **La maison** : six pièces (entrée, salon, cuisine, couloir, chambre, salle de bain). On y trouve un corps démembré, ses morceaux éparpillés, du sang, un couteau caché, une lampe et une chaise renversées.
- **Le spawn** : dans l'entrée, on trouve les outils (éponge, serpillière, chiffon, pied-de-biche), **une seule** housse mortuaire, le tableau des objectifs et le bouton « S'échapper ».
- **8 minutes de nettoyage**. Pour chaque preuve, on peut :
  - la **nettoyer** (taches) ;
  - la **jeter dehors** par une fenêtre ou une porte : elle est alors évacuée ;
  - la **ranger dans la housse**, puis sortir la housse de la maison.

  Le corps et ses morceaux ne sortent que dans la housse. Sans housse, ils laissent des traces de sang qu'il faut aussi nettoyer.
- **La ronde de police** : à la fin du chrono, un policier fait le tour de la maison. Sa **zone de vision est dessinée au sol**. Il note chaque preuve qu'il voit ; s'il te voit, tu es arrêté. Cache-toi.
- **S'échapper** : le bouton termine ta partie. Tu regardes ensuite la ronde en troisième personne, derrière le policier.
- **Résultat** :
  - le score des preuves vues par la police ;
  - le détail : preuves vues, évacuées, emportées, restantes, et les traces que tu as laissées ;
  - réussite si le score est sous 25 % et que tu n'as pas été arrêté.

## Contrôles
| Action | Touche |
|---|---|
| Se déplacer / regarder | ZQSD / souris |
| Porter un objet | **clic droit maintenu** (relâcher = poser) |
| Lancer | en portant : **clic gauche** pour viser (arc), **molette** pour la puissance, **relâcher le clic droit** pour lancer |
| Tourner l'objet porté ou tiré | **molette** |
| Tirer (corps) | **R maintenu** |
| Nettoyer / utiliser (bouton, ouvrir ou fermer la housse) | **E** |
| Ramasser / lâcher un outil | **F** / **G** |
| Choisir un outil | **1 à 4** ou **molette** (sans objet en main) |
| Plein écran / fenêtre | Alt+Entrée |

## Limites connues
- Graphismes en formes grises, sans son ni animation.
- La police voit par les fenêtres. Sa zone de vision se dessine donc aussi dehors.
- Une housse reprise puis reposée dans la zone de dehors n'est pas réexaminée : il faut la ressortir de la zone puis l'y remettre.
- Un corps tiré pousse la housse ouverte au lieu d'entrer dedans. Il faut le lâcher par-dessus.
- Le score se calcule sur le total de toutes les preuves du niveau. Une évolution est prévue.
