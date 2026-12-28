# Journal — rendu

> Entrées selon `doc/CONVENTION.md`, la plus récente en haut.

## T015 — Traces de pas : la semelle de sang — 2026-12-23

**Objectif :** donner aux traces de pas une forme de semelle, de plus en plus pâle à chaque pas ; vérifier l'empreinte de main laissée sur les objets.
**Étape du GDD :** §3, §5.3 ; décision D047.
**Branche :** `tache/T015-traces-joueur` (**aucun commit**, consigne de l'orchestrateur).

> Fait par script, sans ouvrir la fenêtre de l'éditeur. Le §4 donne les gestes équivalents ; je ne les ai pas rejoués à la souris.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Materiaux/M_TracePas` — **créé** — dessine la semelle par calcul, sans texture.
- `Content/Nettoyeur/Materiaux/MI_TracePas` — **créé** — instance sans surcharge, posée sur le mesh.
- `Content/Nettoyeur/Preuves/BP_Preuve_TracePas` — **modifié** — matériau et ombre de **MeshPreuve**.
- `Content/Nettoyeur/Materiaux/M_Empreinte` — **modifié** — une petite empreinte montre la main entière (§4.4).
- Non touchés : le C++, les niveaux, `BP_Gants` (§7).

### 2. Implémentation du code
Aucun C++. Le contrat est respecté : élément 0, paramètre `Progression`, défaut 0.

**Pourquoi un nouveau matériau parent ?** `M_TacheSang` est *Masked* : un pixel y est présent ou absent, donc la trace serait trouée au lieu de pâlir. `M_Empreinte` est *Unlit* : du sang doit réagir à la lumière. Ces réglages ne se changent pas dans une instance.

> <a id="notion-mesh-decal"></a>**Notion nouvelle — Decal posé sur un mesh (*Mesh Decal*)**
> Un decal est un dessin appliqué **sur la surface qui est derrière lui**, comme un autocollant. D'habitude, on utilise un acteur *Decal*. Mais si un matériau de domaine *Deferred Decal* est posé sur un mesh ordinaire, ce mesh devient l'autocollant : il modifie la couleur et la rugosité du sol **avant** l'éclairage. La trace reçoit donc les mêmes lumières et ombres que le sol, et l'épaisseur du cube ne se voit pas. Le mesh garde sa collision : la visée ne change pas. (Ajoutée à `doc/notions.md`.)

**La forme.** Cinq ronds reliés par des traits effilés : orteils, avant du pied, deux pour la cambrure, talon. C'est un [champ de distance signé](#notion-sdf), comme la main. On retire ensuite une bande vide devant le talon et des rainures en chevrons, moins couvertes de sang.

**Le pied gauche.** L'échelle Y négative retourne tout le cube, dessin compris. Il n'y a rien à faire dans le matériau.

**La pâleur.** Opacité = `(1 − Progression) ^ 0,35`. Un sol clair se voit vite à travers le sang : avec une baisse régulière, le sixième pas serait presque invisible.

| Pas | 1 | 2 | 3 | 4 | 5 | 6 | nettoyé |
|---|---|---|---|---|---|---|---|
| `Progression` | 0 | 0,17 | 0,33 | 0,5 | 0,67 | 0,83 | 1 |
| Opacité | 1 | 0,94 | 0,87 | 0,78 | 0,68 | 0,54 | 0 |

### 3. Configuration
Aucun réglage de projet. Les decals utilisent le *DBuffer*, laissé à sa valeur par défaut.

### 4. Étapes dans l'éditeur
#### 4.1 Créer `M_TracePas`
1. `Contenu/Nettoyeur/Materiaux` → clic droit → **Matériau (Material)** → `M_TracePas` → double-clic.
2. Clic dans le vide du graphe → **Détails** : *Material Domain* = **Deferred Decal** ; *Blend Mode* = **Translucent**.
3. Pose ces nœuds :

| Nœud | Réglages |
|---|---|
| **LocalPosition** | — |
| **Constant2Vector** « taille » | X = 28, Y = 11 (cm) |
| **Scalar Parameter** `PeriodeRainures` | 2 (cm) ; curseur 0 à 5 ; groupe `Aspect` |
| **Custom** « Semelle » | *Output Type* = CMOT Float 2 ; *Inputs* : `Position`, `Taille`, `Periode` ; *Code* ci-dessous |
| **ComponentMask** « forme » | R coché seulement |
| **ComponentMask** « quantité » | G coché seulement |
| **Scalar Parameter** `Progression` | **0** ; curseur 0 à 1 ; groupe `Nettoyage` |
| **OneMinus** (`1-x`) | — |
| **Scalar Parameter** `ExposantPaleur` | 0,35 ; curseur 0 à 2 ; groupe `Nettoyage` |
| **Power** | — |
| **Scalar Parameter** `OpaciteFranche` | 1 ; groupe `Aspect` |
| **Multiply** « dessin », « force » et « opacité » | — |
| **Vector Parameter** `CouleurFranche` | (0,08 ; 0,0016 ; 0,0016) : couleur moyenne de `T_TacheSang_BC` ; groupe `Aspect` |
| **Vector Parameter** `CouleurPale` | (0,14 ; 0,004 ; 0,003) ; groupe `Aspect` |
| **Lerp** « couleur » | — |
| **Scalar Parameter** `RugositeFranche` / `RugositePale` | 0,32 (comme la tache) / 0,7 ; groupe `Aspect` |
| **Lerp** « rugosité » | — |

Code de « Semelle » :
```hlsl
// Position : -50 a +50 dans le cube du moteur, quelle que soit son echelle. P = la meme, en cm de semelle.
// Orteils vers +X, bord exterieur vers +Y (pied droit). Une echelle Y negative retourne le tout : pied gauche.
float2 P = Position.xy / 100.0 * Taille;
// Chaque ligne : centre (x,y) et rayon d'un rond ; deux ronds voisins sont relies par un trait effile
const float3 C[5] = {
  float3( 8.7,-0.9, 4.0), float3( 4.6, 0.0, 4.75),   // orteils, avant du pied
  float3(-3.0, 0.9, 2.9), float3(-6.5, 0.4, 2.9),    // cambrure
  float3(-9.6, 0.0, 3.5) };                          // talon

float D = 100.0;                          // D < 0 : dans la semelle
for (int i = 0; i < 4; i++)
{
  float2 A = C[i].xy, B = C[i+1].xy - A;
  float T = saturate(dot(P - A, B) / dot(B, B));
  D = min(D, length(P - A - B * T) - lerp(C[i].z, C[i+1].z, T));
}
D = max(D, 0.9 - abs(P.x + 5.4 - 0.06 * P.y * P.y));   // vide entre l'avant et le talon

// Bruit doux : bord irregulier
float N = 0.5 + 0.25 * (sin(P.x * 1.1 + 1.4 * sin(P.y * 1.5)) + sin(P.y * 1.9 + 1.7 * sin(P.x * 0.7)));
D += (N - 0.5) * 0.3;

// Taille d'un pixel en cm : adoucit les bords et fait fondre les rainures de loin
float Pix = max(length(DDX(P)), length(DDY(P)));
float Bord = max(Pix, 0.12);
float Forme = 1.0 - smoothstep(-Bord, Bord * 0.5, D);

// Rainures en chevrons, a l'interieur d'un lisere plein de 0,8 cm
float U = (P.x + 0.45 * abs(P.y)) / Periode;
float R = max(abs(frac(U) - 0.5) * Periode - 0.28, D + 0.8);
float Rainure = 1.0 - smoothstep(-Bord * 0.5, Bord, R);
Rainure = lerp(Rainure, 0.15 * step(D, -0.8), saturate(Pix / (Periode * 0.35)));

// X = forme (0 ou 1, bord doux) ; Y = quantite de sang (un peu moins dans les rainures)
return float2(Forme * step(49.0, Position.z), 1.0 - 0.25 * Rainure);
```
4. Connexions :
   - LocalPosition → Semelle `Position` ; taille → `Taille` ; PeriodeRainures → `Periode`.
   - Semelle → ComponentMask forme **et** ComponentMask quantité.
   - Masque forme → Multiply dessin **A** ; masque quantité → **B**.
   - Progression → OneMinus → Power **Base** ; ExposantPaleur → Power **Exp**.
   - OpaciteFranche → Multiply force **A** ; Power → **B**.
   - Multiply dessin → Multiply opacité **A** ; Multiply force → **B** ; Multiply opacité → **Opacité (Opacity)**.
   - CouleurFranche → Lerp couleur **A** ; CouleurPale → **B** ; Progression → **Alpha** ; Lerp → **Couleur de base (Base Color)**.
   - RugositeFranche → Lerp rugosité **A** ; RugositePale → **B** ; Progression → **Alpha** ; Lerp → **Rugosité (Roughness)**.
5. **Appliquer**, **Enregistrer**. 20 nœuds, 387 instructions de pixel annoncées (256 pour `M_Empreinte`).

La taille 28 × 11 est écrite dans le graphe : si l'échelle du mesh change, le dessin s'étire avec lui.

#### 4.2 Créer `MI_TracePas`
Clic droit sur `M_TracePas` → **Créer une instance de matériau** → `MI_TracePas`, rien à cocher. **Enregistrer**.

#### 4.3 Régler `BP_Preuve_TracePas`
**MeshPreuve** : *Matériaux → Élément 0* : `M_Tache` → **`MI_TracePas`** ; *Cast Shadow* : coché → **décoché**. **Compiler**, **Enregistrer**.

#### 4.4 Corriger `M_Empreinte` pour les petits objets
La main était dessinée en centimètres réels. Sur la plaque de 6 cm du couteau, on ne voyait qu'un morceau de paume coupé net. Ouvre `M_Empreinte` → nœud « CoordonneesPlaque » → remplace *Code* par :
```hlsl
// Cm centres (X, Y) ; Z reste 0 a 1 (1 = dessus)
float3 UVW = (Position - Mini) / max(Taille, 0.001);
float2 Cm = Taille.xy * abs(Echelle.xy);
// La main est dessinee pour une plaque de 25 cm : sur une plaque plus petite, on la reduit au lieu de la couper
float Reduction = max(1.0, 25.0 / max(min(Cm.x, Cm.y), 0.1));
return float3((UVW.xy - 0.5) * Cm * Reduction, UVW.z);
```
**Appliquer**, **Enregistrer**. Une empreinte de 25 cm ne change pas.

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
Aucune compilation C++. Jeu lancé dans un processus séparé, captures 1920 × 1080 regardées une par une. Joueur piloté par script ; pour les photos, sa caméra est placée à la main.

| Pas | Observé |
|---|---|
| Six pas, `Lvl_FirstPerson`, vers l'ouest | tous visibles, même dans le reflet presque blanc, où les pas sont délavés |
| Six pas, `L_Maison`, de la tache du salon vers l'ouest | tous lisibles ; le sixième reste net à 2 m |
| Pied gauche et pied droit | gros orteil vers l'intérieur des deux côtés, même éclairage |
| Vue rasante | aucun bord de cube |
| Éponge sur le deuxième pas | pâlit à chaque passage sans se trouer, disparaît au quatrième |
| Marche de 10 cm et rampe | la trace suit le sol, même à cheval sur le bord de la marche |

**Pâleur mesurée** (six pas déplacés côte à côte sous la même lumière, `L_Maison`) : la semelle est plus sombre que le sol de **87, 82, 76, 69, 59 puis 45 %**.

| Empreinte sur objet | Sens des doigts | Collée à la surface | Lueur et marque |
|---|---|---|---|
| Caisse portée, flanc | **couchés, vers la droite** | oui | bonnes |
| Caisse tirée, flanc | **couchés, vers la droite** | oui | lueur bonne, marque pâle mais visible sur le jaune |
| Couteau, dessus | **de travers** | oui | coupée avant §4.4, entière après ; petite |
| Seau visé d'en haut | **de travers** | **non : posée sur le vide de l'ouverture** | visibles, mais en l'air |
| Seau visé de côté | **couchés** | oui de face ; plaque plate sur une paroi ronde | bonnes |

**Pièges réels :**
- `Object Local Bounds` est refusé dans le domaine *Deferred Decal*. Le matériau ne compile pas et Unreal montre le matériau gris par défaut. D'où la taille écrite dans le graphe.
- Une opacité de 0,85 paraît orange, pas rouge, sur un sol très éclairé : il faut 1 pour un pas franc.
- `Shot` n'écrase pas une capture du même nom, il en crée une numérotée `00001`. J'ai d'abord jugé une vieille image.
- Comparer deux pas sous deux lumières différentes ne prouve rien : il faut les mettre côte à côte.

### 6. Git
Aucun commit (consigne). Tout est enregistré.

### 7. Résultat et points ouverts
- *Les deux défauts suivants, et le tableau du §5, décrivent l'état avant correction : l'orchestrateur les a corrigés le 2026-12-23 (voir `gameplay-cpp.md`, « Retouches »).*
- **Défaut 1, C++ (`gameplay-cpp`) : doigts couchés.** `LaisserEmpreinte` met l'axe **+X** de la plaque dans le sens des doigts, mais `M_Empreinte` les dessine vers **+Y**. Correction proposée, non essayée : passer `FVector::CrossProduct(Doigts, Point.ImpactNormal)` à `PoserAPlat` au lieu de `Doigts`. Je n'ai pas tourné le dessin : les quatre empreintes déjà placées dans `Lvl_FirstPerson` tourneraient aussi.
- **Défaut 2, C++ : empreinte en l'air sur le seau.** Le rayon touche la collision, qui semble fermer l'ouverture comme un couvercle. Piste non essayée : tester le vrai mesh (*Trace Complex*), ou ne poser l'empreinte que sur un flanc pour un objet creux.
- **`BP_Gants` reste en `MI_Policier_Bleu`.** Essayés en jeu : `MI_Maison_Literie` (bleu clair) et `MI_Maison_Blanc`. Sous la lumière orange, les deux ressemblent aux outils blancs voisins.
- **Pas testé :** serpillière sur un pas, chiffon sur une empreinte réduite, plus de six pas ou deux pas superposés, trace sous la lampe UV, coût en jeu (`stat gpu`), rendu fluide en temps réel, jeu empaqueté.

## T014 — Lampe UV : empreintes et lumières — 2026-12-23

**Objectif :** sous la lampe UV, une empreinte de main verte brille ; hors du faisceau, il reste une marque discrète. La lampe du policier est blanche en marche et violette à l'arrêt.
**Étape du GDD :** §11 étape 8, §7.1 (D046).
**Branche :** `tache/T014-lampe-uv` (aucun commit de ma part, consigne de l'orchestrateur).

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Materiaux/M_Empreinte` — **créé** — dessine la main par calcul, sans texture.
- `Content/Nettoyeur/Materiaux/MI_Empreinte` — **créé** — instance sans surcharge ; c'est elle qu'on pose sur le mesh.
- `Content/Nettoyeur/Preuves/BP_Preuve_Empreinte` — **créé** — enfant de `BP_PreuveNettoyable` : le réglage unique de toutes les empreintes.
- `Content/Nettoyeur/Preuves/Types/DA_TypePreuve_Empreinte` — **modifié** — *Classe A Apparaitre* : vide → `BP_Preuve_Empreinte`.
- `Content/Nettoyeur/Outils/BP_Outil_LampeUV`, `Content/Nettoyeur/Police/BP_Policier` — **modifiés** — réglages de lumière (§3).
- `Lvl_FirstPerson` — les 4 empreintes placées sont **remplacées** par des `BP_Preuve_Empreinte` (mêmes noms, positions et tailles). Dans Git : 4 fichiers supprimés et 4 créés dans `__ExternalActors__`.
- Non touchés : le C++, `M_Tache`, `BP_PreuveNettoyable`, `L_Maison` (essais en mémoire, jamais enregistrés), l'éclairage des niveaux.

### 2. Implémentation du code
Aucun C++. Contrat de `gameplay-cpp` respecté : slot 0, paramètres `Revelation` (défaut 1) et `Progression` (défaut 0).

**Pourquoi un nouveau matériau parent ?** `M_TacheSang` est *Masked* et *Default Lit* : il est éclairé par le niveau et ne sait pas être à moitié transparent. Une empreinte a besoin de *Translucent* et *Unlit*, et ces modes ne se changent pas dans une instance. J'ai repris l'idée de `M_TacheSang` : un pixel disparaît quand `Progression` dépasse sa valeur d'ordre (voir [Masque d'effacement par seuil](blender-modelisation.md)).

**Comment la main est dessinée.** Elle est faite de 8 traits arrondis (4 doigts, le pouce, 3 morceaux de paume). Pour chaque pixel, on calcule la distance au trait le plus proche : négative, on est dans la main.

> <a id="notion-sdf"></a>**Notion nouvelle — Champ de distance signé (SDF)**
> Au lieu de stocker une image, on calcule pour chaque pixel sa **distance au bord d'une forme** : négative dedans, positive dehors. Le bord reste net à toute taille, et on assemble des formes en gardant la plus petite distance. Exemple : `longueur(P − centre) − rayon` dessine un disque. (Ajoutée à `doc/notions.md`.)

> <a id="notion-noeud-custom"></a>**Notion nouvelle — Nœud Custom (HLSL)**
> Nœud de matériau dans lequel on écrit quelques lignes de **HLSL**, le langage des cartes graphiques. On déclare ses entrées par leur nom et le type de sa sortie. Il est utile quand il faudrait des dizaines de nœuds, ici à cause de la boucle sur 8 traits. À garder pour ces cas : Unreal optimise moins bien ce code que ses propres nœuds. (Ajoutée à `doc/notions.md`.)

> <a id="notion-eye-adaptation-inverse"></a>**Notion nouvelle — EyeAdaptationInverse**
> La caméra s'adapte à la lumière comme un œil ([exposition automatique](editeur-contenu.md)). Une couleur émissive fixe paraîtrait donc éblouissante dans une pièce sombre et invisible en plein soleil. Ce nœud divise la couleur par l'exposition en cours : à l'écran, elle garde presque la même clarté partout. (Ajoutée à `doc/notions.md`.)

**Lueur et marque.** `Revelation` mélange `CouleurMarque` et `CouleurLueur`, et règle l'opacité par `Revelation ^ 0,35` : 1 → 1 ; 0,25 → 0,62 ; 0 → 0. L'opacité de la marque reste assez haute, sinon un mur très éclairé la noie ; elle est discrète par sa couleur terne.

### 3. Configuration
| Où | Réglage | Avant → après | Raison |
|---|---|---|---|
| `BP_Outil_LampeUV` → **LumiereUV** | *Light Color* | (0,35 ; 0,05 ; 1) → **R 108, G 39, B 255** (linéaire 0,15 ; 0,02 ; 1) | l'ancien violet devenait rose sur les murs beiges |
| | *Intensity* | 60 → **120 cd** | net à 2 m dans `L_Maison`, sans blanchir le mur |
| | *Inner Cone Angle* | 12 → **0** | bord doux |
| `BP_Policier` → *Policier \| Lampe* | *Couleur Lampe UV* | (0,35 ; 0,05 ; 1) → **(0,15 ; 0,02 ; 1)** | même violet que le joueur |
| | *Intensite Lampe UV* | 120 → **350 cd** | visible de loin |
| | *Couleur Lampe Marche* | (1 ; 0,95 ; 0,85) → **(0,8 ; 0,9 ; 1)** | blanc froid, distinct de l'éclairage chaud de la maison |
| | *Intensite Lampe Marche* | 30 → **80 cd** | le rond blanc se voit sur les murs |

*Portee Lampe UV* (500 cm) n'a pas changé : c'est une règle de jeu.

### 4. Étapes dans l'éditeur
#### 4.1 Créer `M_Empreinte`
1. `Contenu/Nettoyeur/Materiaux` → clic droit → **Matériau (Material)** → `M_Empreinte` → double-clic.
2. Clic dans le vide du graphe → **Détails** : *Blend Mode* = **Translucent** ; *Shading Model* = **Unlit**.
3. Pose ces nœuds (clic droit dans le graphe → tape le nom) :

| Nœud | Réglages |
|---|---|
| **LocalPosition** | — |
| **ObjectLocalBounds** | — |
| **ObjectScale** (fonction de matériau) | — |
| **Custom** « CoordonneesPlaque » | *Output Type* = CMOT Float 3 ; *Inputs* : `Position`, `Mini`, `Taille`, `Echelle` ; *Code* ci-dessous |
| **Scalar Parameter** `Progression` | 0 ; curseur 0 à 1 ; groupe `Nettoyage` |
| **Scalar Parameter** `PeriodeCretes` | 0,55 (cm) ; groupe `Aspect` |
| **Custom** « Main » | *Output Type* = CMOT Float 2 ; *Inputs* : `P`, `Progression`, `Periode` ; *Code* ci-dessous |
| **ComponentMask** « forme » | R coché seulement |
| **ComponentMask** « crêtes » | G coché seulement |
| **Scalar Parameter** `Revelation` | **1** ; curseur 0 à 1 ; groupe `Lampe UV` |
| **Scalar Parameter** `ExposantMarque` | 0,35 ; groupe `Lampe UV` |
| **Power** | — |
| **Multiply** « opacité » | — |
| **Vector Parameter** `CouleurMarque` | (0,14 ; 0,10 ; 0,24) ; groupe `Aspect` |
| **Vector Parameter** `CouleurLueur` | (0,02 ; 1 ; 0,25) ; groupe `Aspect` |
| **Scalar Parameter** `IntensiteLueur` | 1,5 ; curseur 0 à 5 ; groupe `Aspect` |
| **Multiply** « lueur » | — |
| **Lerp** « couleur » | — |
| **Scalar Parameter** `ClarteCreux` | 0,35 ; groupe `Aspect` |
| **Lerp** « clarté » | *Const B* = 1 |
| **Multiply** « couleur × clarté » | — |
| **EyeAdaptationInverse** | — |

Code de « CoordonneesPlaque » (position sur la plaque en cm, quelle que soit la taille de l'acteur) :
```hlsl
// 0 a 1 sur la plaque, puis cm centres (X, Y) ; Z reste 0 a 1 (1 = dessus)
float3 UVW = (Position - Mini) / max(Taille, 0.001);
return float3((UVW.xy - 0.5) * Taille.xy * Echelle.xy, UVW.z);
```
Code de « Main » :
```hlsl
// P = point de la plaque en cm, centre au milieu, doigts vers +Y
// Chaque ligne : debut (x,y) et fin (x,y) d'un trait arrondi ; R = son demi-epaisseur
const float4 S[8] = {
  float4(-2.6, 2.2,-3.5, 7.8), float4(0.0, 2.8,-0.1, 9.1),   // index, majeur
  float4( 2.4, 2.2, 3.2, 7.8), float4(4.3, 0.8, 5.9, 5.0),   // annulaire, auriculaire
  float4(-4.6,-3.6,-7.2, 0.9),                               // pouce
  float4(-2.4,-0.9, 3.2,-1.4),                               // haut de la paume
  float4(-2.7,-4.4,-1.3,-7.4), float4(2.9,-4.6, 2.0,-7.6) }; // bas de la paume
const float R[8] = { 0.95, 1.0, 0.92, 0.78, 1.1, 1.9, 2.0, 1.9 };

float D = 100.0, Axe = 0.0;               // D < 0 : dans la main
for (int i = 0; i < 8; i++)
{
  float2 A = S[i].xy, B = S[i].zw - S[i].xy;
  float T = saturate(dot(P.xy - A, B) / dot(B, B));
  float L = length(P.xy - A - B * T);
  float Di = L - R[i];
  if (i < 4)                              // plis entre les phalanges
    Di = max(Di, 0.14 - min(abs(T - 0.34), abs(T - 0.68)) * length(B));
  if (Di < D) { D = Di; Axe = L; }
}

// Bruit doux : bord irregulier et ordre d'effacement
float N = 0.5 + 0.25 * (sin(P.x * 1.7 + 1.4 * sin(P.y * 1.3)) + sin(P.y * 2.1 + 1.7 * sin(P.x * 0.9)));
D += (N - 0.5) * 0.3;

// Taille d'un pixel en cm : adoucit le bord et fait fondre les cretes de loin
float Pix = max(length(DDX(P.xy)), length(DDY(P.xy)));
float Bord = max(Pix, 0.12);
float Forme = 1.0 - smoothstep(-Bord, Bord * 0.5, D);
float Cretes = smoothstep(-0.5, 0.5, sin((Axe + 0.12 * sin(P.y * 2.0 + P.x)) * 6.2832 / Periode));
Cretes = lerp(Cretes, 0.55, saturate(Pix / (Periode * 0.4)));

// Effacement : disparait quand Progression depasse Ordre (0,10 a 0,98)
float Ordre = lerp(0.10, 0.98, smoothstep(0.25, 0.85, 0.6 * N + 0.4 * saturate(-D / 1.5)));
float Reste = smoothstep(Progression, Progression + 0.10, Ordre);

// X = forme (0 ou 1, bord doux) ; Y = cretes (creux sombres, bosses claires)
return float2(Forme * Reste * step(0.99, P.z), Cretes);
```
4. Connexions :
   - LocalPosition → CoordonneesPlaque `Position` ; ObjectLocalBounds **Min** → `Mini` ; ObjectLocalBounds **Extents** → `Taille` ; ObjectScale → `Echelle`.
   - CoordonneesPlaque → Main `P` ; Progression → `Progression` ; PeriodeCretes → `Periode`.
   - Main → ComponentMask forme **et** ComponentMask crêtes.
   - Revelation → Power **Base** ; ExposantMarque → Power **Exp**.
   - Masque forme → Multiply opacité **A** ; Power → **B** ; Multiply opacité → **Opacité (Opacity)**.
   - CouleurLueur → Multiply lueur **A** ; IntensiteLueur → **B**.
   - CouleurMarque → Lerp couleur **A** ; Multiply lueur → **B** ; Revelation → **Alpha**.
   - ClarteCreux → Lerp clarté **A** ; masque crêtes → **Alpha**.
   - Lerp couleur → Multiply couleur × clarté **A** ; Lerp clarté → **B**.
   - Multiply couleur × clarté → EyeAdaptationInverse **LightValueInput** → **Couleur émissive (Emissive Color)**.
5. **Appliquer**, **Enregistrer**. 22 nœuds, 253 instructions de pixel annoncées.
6. Clic droit sur `M_Empreinte` → **Créer une instance de matériau** → `MI_Empreinte`, rien à cocher.

#### 4.2 Créer `BP_Preuve_Empreinte`
1. `Contenu/Nettoyeur/Preuves` → clic droit sur `BP_PreuveNettoyable` → **Créer une classe Blueprint enfant** → `BP_Preuve_Empreinte`.
2. **MeshPreuve** : *Échelle* = 0,25 / 0,25 / 0,005 (plaque de 25 × 25 × 0,5 cm) ; *Matériaux → Élément 0* = `MI_Empreinte` ; *Cast Shadow* décoché ; ***Disallow Nanite*** **coché** ; collision : canal **Pawn** = Ignore.
3. **ComposantPreuve** : *Type Preuve* = `DA_TypePreuve_Empreinte`.
4. **Compiler**, **Enregistrer**.
5. Ouvre `DA_TypePreuve_Empreinte` → *Classe A Apparaitre* = `BP_Preuve_Empreinte` → **Enregistrer**. `CreerPreuve` (T015) fera donc apparaître la bonne empreinte.

#### 4.3 Remplacer les empreintes de `Lvl_FirstPerson`
1. Sélectionne `BP_Preuve_Empreinte` dans le Navigateur de contenu et les 4 empreintes dans l'Organiseur.
2. Clic droit sur les acteurs → **Remplacer les acteurs sélectionnés par** → `BP_Preuve_Empreinte`.
3. **Piège :** l'échelle est multipliée par celle du Blueprint. Remets 0,25 / 0,25 / 0,005 (et 0,8 / 0,8 / 0,02 pour `BP_PreuveNettoyable`). Enregistre.

#### 4.4 Régler les lampes
Ouvre `BP_Outil_LampeUV` → **LumiereUV**, puis `BP_Policier` → **Class Defaults** → *Policier | Lampe*, et mets les valeurs du §3. Ne règle pas *LumiereLampe* : le code l'écrase.

### 4 bis. Export / import (tâches art)
Aucun.

### 5. Compilation et tests
Aucune compilation C++. Essais en Play dans l'éditeur, joueur téléporté par script.

| Essai | Obtenu |
|---|---|
| Mur, sol, table basse, table de cuisine, plan de travail blanc (`L_Maison`) | main reconnaissable, verte sous la lampe, gris-vert ensuite |
| Mur à 3,8 m, lampe allumée | main lisible ; le rond violet, lui, ne se voit presque plus |
| Marque à 2 m sans lampe | trouvable dans les deux niveaux ; faible sur le mur et le sol surexposés de `Lvl_FirstPerson` |
| Mur à l'ombre (`Empreinte_DerriereMur`) | lueur et marque correctes, pas de halo |
| Chiffon | 25, 50, 75 % : la main se troue ; 100 % : plus rien, même sous la lampe |
| `Nettoyeur.TestCreerPreuve` + `DA_TypePreuve_Empreinte` | crée un `BP_Preuve_Empreinte` de 25 cm, invisible puis révélé |
| Ronde `L_Maison` jusqu'à l'arrêt 4 | blanc en marche, violet à l'arrêt, champ jaune lisible, pas d'ombre de tête ni de casquette vue |
| Ronde complète `Lvl_FirstPerson` | `Empreinte_ArretPolice` et `Empreinte_Mur` toujours vues à la lampe UV ; total **44 points, 7 preuves**, inchangé |

**Coût** (`stat gpu`, `Lvl_FirstPerson`, vue 1042 × 550, lampe éteinte puis allumée) : file graphique 69,3 → 68,5 ms, *MegaLights* 3,01 → 2,98 ms. L'écart est plus petit que le bruit : le coût de la lampe n'est pas mesurable ainsi. Ces chiffres sont des moyennes cumulées, prises avec une mémoire vidéo dépassée d'environ 500 Mo : ils ne disent rien de la vitesse du jeu. La lampe du policier n'a pas été mesurée.

> <a id="notion-megalights"></a>**Notion nouvelle — MegaLights**
> Mode d'éclairage d'UE 5 activé dans ce projet (`r.MegaLights.EnableForProject`). Au lieu de calculer chaque lumière et son ombre à part, il tire au sort quelques lumières par pixel et lisse le résultat sur plusieurs images. Une lampe de plus coûte donc peu, mais un bord de faisceau peut être granuleux juste après un changement, surtout à 3 images/s. (Ajoutée à `doc/notions.md`.)

**Pièges réels :**
- `SM_Cube` est un mesh **Nanite**, qui n'accepte pas un matériau translucide : un Warning par empreinte. *Disallow Nanite* le supprime (vérifié).
- Une marque trop transparente disparaît sur un mur surexposé : ce qui est derrière reste plus lumineux que l'écran.
- Le violet (0,35 ; 0,05 ; 1) vire au rose sur du beige : il faut très peu de rouge.
- Disque presque plein : le cache de shaders d'Unreal (Zen) s'est vidé et refuse d'écrire sous 2 Go libres. Un jeu lancé à part recompilait tout ; je l'ai arrêté avant qu'il manque de mémoire.

### 6. Git
Aucun commit (consigne). Tout est enregistré, prêt à commiter.

### 7. Résultat et points ouverts
- **Corrigé le 2026-12-23** (les deux points suivants) : lumière orange à 60 cd, rayon de lumière = 1,5 × portée. Texte d'origine gardé ci-dessous.
- **`Lvl_FirstPerson` :** `PointLight_Orange` fait 8 000 cd, contre 60 cd par pièce dans `L_Maison`. Le violet n'y ressort qu'à l'ombre. Je conseille de baisser cette lumière plutôt que de fausser la lampe ; l'éclairage du niveau est hors fiche.
- **Portée visible du faisceau (C++) :** la lumière s'éteint en douceur avant *Attenuation Radius*, que le code met égal à *Portee Faisceau*. Entre 3 et 4 m, la lampe trouve encore mais n'éclaire presque plus. Idée pour `gameplay-cpp` : un rayon de lumière environ 1,5 fois plus long que la portée.
- **T015 :** le pivot de `SM_Cube` est un coin, donc une empreinte créée est décalée de 12,5 cm par rapport au point visé. Les doigts suivent l'axe +Y local.
- Un `BP_PreuveNettoyable` réglé à la main sur le type Empreinte garde l'ancien aspect : il faut poser `BP_Preuve_Empreinte`. En **T019**, remettre `Empreinte_TableCuisine` avec ce Blueprint. `DA_TypePreuve_TracePas` n'a pas changé.
- `Empreinte_DerriereMur` a les doigts vers le bas, à cause de sa rotation.
- **Pas testé :** le rendu fluide à 60 images/s (bords des faisceaux, passage lueur → marque), une ronde complète dans `L_Maison`, l'empreinte sous la caisse, le jeu empaqueté.

## J001 — Matériau de la tache de sang — 2026-11-16

**Objectif :** donner à `BP_TacheSang` un matériau dont l'effacement suit la progression du nettoyage : à chaque essuyage, la tache disparaît des bords vers le centre, avec une fine bande plus sombre et plus mate au front d'effacement (sang étalé par le chiffon), et plus aucun pixel visible à 100 %.
**Étape du GDD :** §5.3 « Sang statique — flaque sur carrelage — nettoyage », §6 nettoyage partiel, étape 6 du plan. Lancement de `rendu` avant le Bloc 2 : décision du développeur pour ce jalon.
**Branche :** `tache/J001-tache-de-sang` (non changée, **aucun commit**, consigne de l'orchestrateur).

> Tout a été fait dans l'éditeur **ouvert**, par le MCP Unreal (`ue_python` = Python exécuté dans l'éditeur, `ue_set_camera`, `ue_screenshot`, `ue_play`). Chaque action est retraduite en clics au §4. Le tableau du §8 résume « demande MCP → résultat → équivalent manuel » pour le compte rendu.

### 1. Fichiers créés / modifiés
- `Content/Nettoyeur/Materiaux/M_TacheSang.uasset` — **créé** — matériau parent (Masked) : couleur, rugosité, AO et masque d'effacement piloté par le paramètre `Progression`.
- `Content/Nettoyeur/Materiaux/MI_TacheSang.uasset` — **créé** — instance de `M_TacheSang`, **aucun paramètre surchargé** (toutes les valeurs = défauts du parent). C'est elle qu'on pose sur le mesh.
- `Content/Nettoyeur/Preuves/BP_TacheSang.uasset` — **modifié** — `MeshPreuve` → Matériaux → Élément 0 : `M_Tache` (provisoire) → **`MI_TacheSang`**.
- `Content/__ExternalActors__/FirstPerson/Lvl_FirstPerson/2/O5/…` et `…/B/NR/…` (acteurs `BP_TacheSang_1` / `_2`) — **réenregistrés sans modification de ma part** : la compilation de `BP_TacheSang` les a « ré-instanciés » (Unreal reconstruit les acteurs placés d'un Blueprint recompilé et les marque modifiés). Je les ai enregistrés pour qu'aucune fenêtre « fichiers non enregistrés » ne t'attende ; leurs propriétés n'ont pas changé (pas de surcharge de matériau sur les acteurs, ils suivent le Blueprint).
- `doc/jalons/J001/captures/unreal/11_… à 27_….png` — **créés** — captures (liste au §5).
- `doc/agents/rendu.md` (cette entrée), `doc/notions.md` (4 notions), `doc/taches/J001-jalon-tache-de-sang.md` (critères cochés + état).
- **Non touchés :** le C++, `Art/`, `M_Tache`, `BP_PreuveNettoyable` (le cube), les textures, `SM_TacheSang`, `PointLight_Orange` et tout l'éclairage du niveau, les réglages du projet.

### 2. Implémentation du code
Aucun C++. Le matériau respecte le contrat de `gameplay-cpp` (entrée J001 §4) : Scalar Parameter nommé exactement **`Progression`**, défaut **0**, 0 = sale → 1 = propre, matériau sur le **slot 0**. Le C++ crée un MID (voir [MID](gameplay-cpp.md#notion-mid)) au `BeginPlay` et anime ce paramètre.

#### La logique du graphe (reprise du matériau d'aperçu Blender, journal `blender-modelisation` §4.7)
Pour chaque pixel :
- `écart = Masque − Progression` (Masque = `T_TacheSang_Masque`, 0 hors tache, 0,02 aux gouttes/bords, 0,99 au cœur).
- **Visible si `écart > 0`.** Unreal ne sait pas faire « supérieur à » directement sur l'Opacity Mask ; on écrit `Opacity Mask = saturate(écart × 1000)` avec **Opacity Mask Clip Value = 0,5** : le pixel est gardé si `écart × 1000 > 0,5`, c'est-à-dire si `écart > 0,0005`. C'est la comparaison stricte demandée, avec une marge minuscule.
  - À **Progression = 1** : `écart ≤ 0,99 − 1 < 0` partout → **0 pixel** (vérifié, capture 18). Même si une valeur de masque valait exactement 1 (compression), `1 − 1 = 0` n'est pas `> 0,0005` → masqué aussi.
  - À **Progression = 0** : hors de la tache, `0 − 0 = 0` → masqué (le carré UV autour de la flaque reste invisible) ; dans la tache, `≥ 0,02` → visible.
- **Bande de bord** = `(1 − smoothstep(0 ; LargeurBande ; écart)) × saturate(Progression / 0,02)`, avec `LargeurBande = 0,04` (voir la notion [Smoothstep et bande de bord](#notion-smoothstep-bande)). Elle vaut 1 juste au front d'effacement, 0 au-delà de 0,04 ; le second facteur l'**éteint** tant que Progression < 0,02 (sinon le bord d'une tache intacte serait assombri dès le départ).
- **Couleur de base** = `lerp(BC × TeinteSang ; BC × TeinteSang × 0,35 ; Bande)` → plus sombre dans la bande.
- **Rugosité** = `lerp(ORM.G × RugositeMultiplicateur ; 0,85 ; Bande)` → plus mate dans la bande.
- **Occlusion ambiante** = `ORM.R` ; **Spéculaire** = paramètre `Speculaire` 0,5 (valeur par défaut d'Unreal, exposée pour pouvoir réduire un reflet trop fort sans toucher au parent) ; **Métallique** = 0 (non branché).

Paramètres exposés (tous réglables dans `MI_TacheSang` sans recompiler) :
| Paramètre | Type | Groupe | Défaut | Rôle |
|---|---|---|---|---|
| `Progression` | Scalaire (curseur 0–1) | Nettoyage | 0 | piloté par le C++ ; 0 = sale, 1 = propre |
| `LargeurBande` | Scalaire | Nettoyage | 0,04 | largeur du front assombri (en unités de masque) |
| `AssombrissementBande` | Scalaire | Aspect | 0,35 | multiplicateur de couleur dans la bande |
| `RugositeBande` | Scalaire | Aspect | 0,85 | rugosité dans la bande |
| `RugositeMultiplicateur` | Scalaire | Aspect | 1 | ajuste la rugosité de l'ORM (< 1 = plus brillant) |
| `Speculaire` | Scalaire | Aspect | 0,5 | intensité du reflet spéculaire |
| `TeinteSang` | Vecteur (couleur) | Aspect | blanc (1,1,1,1) | teinte multipliée à la BC (blanc = BC telle quelle) |

**Pourquoi un nouveau matériau parent et pas une instance de `M_Standard` :** `M_Standard` (BC + N + ORM, opaque) n'existe pas encore dans le projet, et la tache a besoin d'un mode de fusion différent (**Masked**) et d'une logique propre (masque d'effacement + bande). Le mode de fusion ne se change pas dans une instance : un parent dédié est donc nécessaire. Il servira de base aux autres traces de sang au sol (Bloc 2) via d'autres instances.

> <a id="notion-masked-opacity-mask"></a>**Notion nouvelle — Blend Mode Masked et Opacity Mask**
> Le **Blend Mode** (mode de fusion) d'un matériau dit comment ses pixels se mélangent à ce qui est derrière. **Opaque** : tout est dessiné. **Translucent** : transparence progressive (coûteuse, tri, pas d'ombres propres). **Masked** : chaque pixel est **soit dessiné, soit jeté**, sans demi-mesure. On branche une valeur sur l'entrée **Masque d'opacité (Opacity Mask)** ; si elle est **supérieure à l'Opacity Mask Clip Value** (0,333 par défaut, ici 0,5), le pixel est gardé, sinon il est jeté. C'est aussi bon marché qu'un opaque et le pixel jeté laisse voir le sol. Exemple : un grillage, des feuilles, ou ici une tache qui « recule » quand on augmente `Progression`. Équivalent Blender : méthode de rendu **Tramé/Clip** avec l'Alpha 0/1.

> <a id="notion-material-instance"></a>**Notion nouvelle — Material vs Material Instance**
> Un **Material** (`M_`) contient le **graphe** : il est compilé en shaders (lent, quelques secondes à chaque modification). Une **Material Instance Constant** (`MI_`) n'a pas de graphe : elle pointe vers un **parent** et ne fait que changer la valeur des **paramètres** que le parent expose (nœuds *Scalar Parameter*, *Vector Parameter*, *Texture Parameter*). Changer une valeur dans une instance est immédiat, sans recompilation. Règle du projet : peu de parents, beaucoup d'instances. En jeu, le C++ fait une copie modifiable de l'instance, un **MID** (voir [MID](gameplay-cpp.md#notion-mid)), pour animer `Progression` tache par tache. Dans l'éditeur d'instance, la **case à cocher** devant un paramètre indique qu'il est surchargé ; décochée, c'est la valeur du parent qui s'applique.

> <a id="notion-smoothstep-bande"></a>**Notion nouvelle — Smoothstep et bande de bord**
> `smoothstep(min ; max ; x)` vaut 0 si `x ≤ min`, 1 si `x ≥ max`, et passe de 0 à 1 **en douceur** (courbe en S) entre les deux. En faisant `1 − smoothstep(0 ; 0,04 ; écart)`, on obtient une valeur qui vaut 1 là où l'écart au seuil est presque nul (le **front** d'effacement) et 0 dès que l'écart dépasse 0,04 : une **bande** qui suit le bord de la tache pendant qu'il recule. On s'en sert comme **Alpha d'un Lerp** pour assombrir la couleur et matifier la rugosité uniquement dans cette bande. Dans Unreal, nœud **SmoothStep** ; dans Blender, **Plage de valeurs** en interpolation **Pas lissé**.

> <a id="notion-sampler-type"></a>**Notion nouvelle — Sampler Type d'un Texture Sample**
> Le nœud **Texture Sample** a un réglage **Sampler Type** qui doit correspondre aux réglages de la texture (sRGB, compression) : `Color` pour une couleur sRGB, `Masks` pour une ORM « Masks (no sRGB) », `Linear Grayscale` pour une texture **Grayscale sans sRGB**. S'il ne correspond pas, le matériau **ne compile pas** et Unreal affiche le matériau par défaut (damier gris). C'est ce qui m'est arrivé avec le masque (§5) : `Grayscale` (réservé aux niveaux de gris **en sRGB**) au lieu de `Linear Grayscale`. Quand tu glisses une texture dans le graphe, Unreal choisit normalement le bon Sampler Type tout seul.

### 3. Configuration
Aucune (pas de Project Settings, pas de `.ini`, pas de post-process ni de lumière modifiés).

### 4. Étapes dans l'éditeur

#### 4.0 Vérifications avant de commencer
- `ue_status` : un seul éditeur, projet *Nettoyeur*, 5.7.4. Seul agent dans l'éditeur.
- `Content/Nettoyeur/Materiaux/` : `M_Tache`, `M_Mur`, `M_Sol`, `Cube2`, les 3 textures `T_TacheSang_*` ; pas de `M_TacheSang` ni de `M_Standard`.
- `BP_TacheSang` → `MeshPreuve` → Élément 0 = `M_Tache` (surcharge héritée de `BP_PreuveNettoyable`) ; les 2 acteurs placés n'ont pas de surcharge.

#### 4.1 Créer `M_TacheSang`
1. **Navigateur de contenu** → `Contenu/Nettoyeur/Materiaux` → clic droit dans le vide → **Matériau (Material)** → nomme-le `M_TacheSang` → double-clic pour l'ouvrir.
2. Clique dans le vide du graphe (rien de sélectionné) → panneau **Détails** → catégorie **Matériau** :
   - **Blend Mode** = **Masked** ;
   - **Shading Model** = **Default Lit** (laisser) ;
   - **Opacity Mask Clip Value** = **0,5** (dans la même catégorie, sous *Avancé* selon l'affichage) ;
   - *Two Sided* : décoché (laisser, la tache n'est vue que de dessus).
3. Pose les nœuds (clic droit dans le graphe → tape le nom, ou raccourcis : `T` + clic = Texture Sample, `S` + clic = Scalar Parameter, `V` + clic = Vector Parameter, `M` + clic = Multiply, `L` + clic = Lerp, `1` + clic = Constant). Positions indicatives (X, Y) pour retrouver la mise en page de la capture 11 :

| Nœud (nom exact) | Réglages (panneau Détails du nœud) | Position |
|---|---|---|
| **Texture Sample** « BC » | Texture = `T_TacheSang_BC` ; Sampler Type = **Color** | (−1800, −700) |
| **Vector Parameter** | Parameter Name = `TeinteSang` ; Default Value = blanc (1, 1, 1, 1) ; Group = `Aspect` | (−1800, −420) |
| **Multiply** « BC×Teinte » | — | (−1450, −650) |
| **Scalar Parameter** | `AssombrissementBande`, Default Value 0,35, Group `Aspect` | (−1450, −480) |
| **Multiply** « assombri » | — | (−1100, −560) |
| **Lerp** « couleur » (*LinearInterpolate*) | — | (−500, −650) |
| **Texture Sample** « ORM » | Texture = `T_TacheSang_ORM` ; Sampler Type = **Masks** | (−1800, −150) |
| **Scalar Parameter** | `RugositeMultiplicateur`, 1, Group `Aspect` | (−1450, −20) |
| **Multiply** « rugosité » | — | (−1100, −130) |
| **Scalar Parameter** | `RugositeBande`, 0,85, Group `Aspect` | (−1100, 20) |
| **Lerp** « rugosité » | — | (−500, −150) |
| **Scalar Parameter** | `Speculaire`, 0,5, Group `Aspect` | (−500, 60) |
| **Texture Sample** « Masque » | Texture = `T_TacheSang_Masque` ; Sampler Type = **Linear Grayscale** | (−1800, 320) |
| **Scalar Parameter** | `Progression`, Default Value **0**, Slider Min 0, Slider Max 1, Group `Nettoyage` | (−1800, 620) |
| **Subtract** « écart » | — | (−1450, 400) |
| **Multiply** « ×1000 » | B (constante du nœud) = **1000** | (−1100, 280) |
| **Saturate** « opacité » | — | (−800, 280) |
| **Scalar Parameter** | `LargeurBande`, 0,04, Group `Nettoyage` | (−1450, 560) |
| **SmoothStep** | Min (constante) = **0** | (−1100, 460) |
| **OneMinus** (s'affiche `1-x`) | — | (−800, 460) |
| **Divide** « interrupteur » | B (constante) = **0,02** | (−1450, 720) |
| **Saturate** « interrupteur » | — | (−1100, 720) |
| **Multiply** « Bande » | — | (−800, 600) |

   (Les positions sont celles de la capture **avant** un décalage global de −150/−150 fait pour le cadrage ; seule la disposition relative compte.)
4. Câble (glisser d'une sortie vers une entrée) :
   - *Couleur* : BC **RGB** → Multiply BC×Teinte **A** ; TeinteSang (sortie du haut, RGBA) → Multiply BC×Teinte **B** ; Multiply BC×Teinte → Multiply assombri **A** ; AssombrissementBande → Multiply assombri **B** ; Multiply BC×Teinte → Lerp couleur **A** ; Multiply assombri → Lerp couleur **B** ; Multiply Bande → Lerp couleur **Alpha** ; Lerp couleur → **Couleur de base** du nœud résultat.
   - *Rugosité* : ORM **G** (vert) → Multiply rugosité **A** ; RugositeMultiplicateur → Multiply rugosité **B** ; Multiply rugosité → Lerp rugosité **A** ; RugositeBande → Lerp rugosité **B** ; Multiply Bande → Lerp rugosité **Alpha** ; Lerp rugosité → **Rugosité**.
   - *AO / Spéculaire* : ORM **R** (rouge) → **Occlusion ambiante** ; Speculaire → **Spéculaire**.
   - *Effacement* : Masque **R** → Subtract **A** ; Progression → Subtract **B** ; Subtract → Multiply ×1000 **A** ; Multiply ×1000 → Saturate opacité ; Saturate opacité → **Masque d'opacité**.
   - *Bande* : Subtract → SmoothStep **Value** ; LargeurBande → SmoothStep **Max** ; SmoothStep → OneMinus ; OneMinus → Multiply Bande **A** ; Progression → Divide **A** ; Divide → Saturate interrupteur ; Saturate interrupteur → Multiply Bande **B**.
5. **Appliquer (Apply)** dans la barre d'outils (compile le matériau), puis **Enregistrer** (`Ctrl+S`). Vérifie qu'il n'y a pas de message rouge dans **Statistiques (Stats)** en bas.

Contrôle fait par MCP après construction : 23 nœuds ; entrées du nœud résultat = Lerp (couleur), Lerp (rugosité), Saturate (masque d'opacité), Texture Sample ORM canal R (AO), Speculaire ; Blend Mode = Masked, Clip = 0,5 ; paramètres = `Progression, LargeurBande, AssombrissementBande, RugositeMultiplicateur, RugositeBande, Speculaire` + `TeinteSang`.

#### 4.2 Créer `MI_TacheSang`
1. **Navigateur de contenu** → clic droit sur `M_TacheSang` → **Créer une instance de matériau (Create Material Instance)** → nomme-la `MI_TacheSang`.
2. Double-clic : panneau **Détails** → **Général → Parent** = `M_TacheSang` (déjà rempli). Les groupes **Aspect** et **Nettoyage** listent les 7 paramètres, **tous décochés** (valeurs du parent). **Rien à modifier** (§4.4).
3. **Enregistrer**.

#### 4.3 Poser `MI_TacheSang` sur `BP_TacheSang`
1. Double-clic sur `Content/Nettoyeur/Preuves/BP_TacheSang`. Comme c'est un Blueprint « de données uniquement », l'éditeur s'ouvre sur **Valeurs par défaut de classe** (capture 13). (Dans l'éditeur complet : panneau **Composants** → **MeshPreuve** → **Détails**.)
2. Catégorie **Matériaux** → **Élément 0** : liste déroulante → choisis **`MI_TacheSang`** (à la place de `M_Tache`). La flèche jaune « réinitialiser » apparaît : c'est une **surcharge** par rapport au parent `BP_PreuveNettoyable`, qui garde `M_Tache` pour le cube.
3. **Compiler** → **Enregistrer**.
4. Vérifié par MCP : `BP_TacheSang_1` et `BP_TacheSang_2` affichent `MI_TacheSang` (ils suivent le Blueprint) ; `BP_PreuveNettoyable` (le cube placé) affiche toujours `M_Tache`.

Pourquoi le Blueprint et pas le mesh : la surcharge du Blueprint passe **devant** le matériau du slot du mesh `SM_TacheSang` (voir journal `editeur-contenu` §7). Je n'ai pas modifié le slot de `SM_TacheSang` (WorldGridMaterial) : c'est seulement l'aperçu du Content Browser, sans effet en jeu ; à faire si on veut une vignette propre (point ouvert).

#### 4.4 Aspect sous l'éclairage du niveau
Vue rapprochée depuis la hauteur des yeux du joueur (370 cm, tache à 1,6 m) et de dessus. Constat : sang **rouge très sombre**, bien lisible sur le sol éclairé en orange par `PointLight_Orange` (non suivi, non touché) ; cœur légèrement plus clair et brillant, pas de reflet bleu du ciel visible à cet angle. **Aucun paramètre d'instance modifié** : les valeurs par défaut conviennent. Les leviers, si l'éclairage final change : `RugositeMultiplicateur` < 1 pour un cœur plus « mouillé », `Speculaire` < 0,5 si un reflet bleuté du ciel apparaît, `TeinteSang` pour corriger la couleur. La lumière orange très forte du niveau empêche de juger la couleur « vraie » : à revoir sous l'éclairage définitif de l'appartement (A003).

#### 4.5 Test visuel de la progression dans l'éditeur (sans Play)
1. Ouvre `MI_TacheSang` → groupe **Nettoyage** → coche **Progression** et mets **0**, puis **0,25**, **0,5**, **0,75**, **1** : le viewport du niveau se met à jour immédiatement.
2. Captures 14 à 18 (caméra en (110, 0, 320), tangage −72°, au-dessus de `BP_TacheSang_1`).
3. **Décoche** Progression (retour à la valeur du parent, 0) → **Enregistrer** : l'instance est revenue exactement à son état de création (vérifié : 0 paramètre surchargé, Progression lue = 0).

Observé : 0 → tache entière + 6 gouttes ; 0,25 → les gouttes ont disparu, le bord a reculé ; 0,5 → environ la moitié, bord irrégulier ; 0,75 → un petit îlot central ; 1 → **plus aucun pixel**.

### 5. Compilation et tests
- **Compilation du matériau.** Premier essai : *« Failed to compile Material … Sampler type is Grayscale, should be Linear Grayscale for T_TacheSang_Masque »* dans l'Output Log → le matériau s'affichait en **damier gris** (matériau par défaut). Correction : Texture Sample du masque → **Sampler Type = Linear Grayscale** (la texture est Grayscale **sans sRGB**). Après correction : compilation sans avertissement, tache rouge sombre affichée. Voir la notion [Sampler Type](#notion-sampler-type).
- `BP_TacheSang` : compilé sans erreur.
- **Test 1 — éditeur** (MI à 0 / 0,25 / 0,5 / 0,75 / 1) : conforme (§4.5).
- **Test 2 — Simuler (Simulate)** : `ue_play` lance en fait le mode **Simuler** (pas de joueur). Au démarrage : chaque tache a un `MID_MI_TacheSang_0` sur son slot 0 (le C++ l'a créé), `ProgressionNettoyage` = 0, Tick désactivé. J'ai appelé `Essuyer()` sur `BP_TacheSang_1` (équivalent : 4 appuis sur E). Mesures image par image (rappel Python à chaque frame) :
  | Essuyage | Valeur `Progression` du MID au fil du temps | Fin | Tick après |
  |---|---|---|---|
  | 2e (0,25 → 0,5) | 0,294 à 0,07 s · 0,363 à 0,18 s · 0,422 à 0,28 s · 0,483 à 0,37 s | **0,5 à 0,41 s** | désactivé |
  | 4e (0,75 → 1) | 0,772 à 0,04 s · 0,858 à 0,17 s · 0,924 à 0,28 s · 0,977 à 0,36 s | **1,0 à 0,42 s** | — |
  Au 4e : jusqu'à 0,36 s l'acteur est visible avec collision *Query Only* ; à 0,42 s, `hidden` = vrai et collision = **No Collision** ; un rayon vertical sur la tache touche le **sol** (`StaticMeshActor_59`). Captures 19–22 (la 20 a été prise **pendant** le fondu du 3e essuyage).
- **Test 3 — Jouer (PIE)** : lancé par `LevelEditorSubsystem → editor_request_begin_play` (= bouton **Jouer**). Le personnage apparaît en (0, 0, 308). J'ai orienté la vue du joueur vers `BP_TacheSang_1` (rotation de contrôle : tangage −45,5°) — la visée réelle (sweep du `InteractionComponent`) donne `GetCurrentFocus() = BP_TacheSang_1` et le prompt **« E : Nettoyer »** s'affiche (capture 23). Puis 4 appels à `ComposantNettoyage.TenterNettoyage()` (la fonction que déclenche la touche E ; **la touche elle-même n'a pas été simulée**) : la barre en haut à gauche avance d'un quart à chaque fois, la tache s'efface en 0,4 s (mesuré au 1er : 0,041 → 0,243 en 0,39 s, 0,25 à 0,44 s), au 4e elle disparaît, la collision est coupée et le focus passe au sol (`SM_Cylinder`) ; captures 24–27.
- **Non testé** : la vraie touche E au clavier, les appuis rapides, le cube `BP_PreuveNettoyable` après mes changements (non modifié), le coût GPU (`stat GPU` non relevé : un seul petit mesh Masked, coût négligeable attendu — à mesurer quand il y aura plusieurs taches).
- Après les tests : Play arrêté, `MI_TacheSang` remis à son état enregistré, **aucun asset modifié pendant les tests n'a été enregistré** (les valeurs du MID et l'état des acteurs en jeu n'existent que pendant le Play).

Captures (`doc/jalons/J001/captures/unreal/`, toutes relues) :
| Fichier | Contenu | Outil |
|---|---|---|
| `11_M_TacheSang_graphe_materiau.png` | Éditeur de matériau : graphe complet (23 nœuds), Blend Mode Masked | `ue_python` (ouvrir l'éditeur) + capture de fenêtre (PrintWindow) |
| `12_MI_TacheSang_parametres.png` | Éditeur d'instance : parent `M_TacheSang`, groupes Aspect / Nettoyage, `Progression` 0 | idem |
| `13_BP_TacheSang_materiau_element0_MI_TacheSang.png` | Valeurs par défaut de `BP_TacheSang` : `SM_TacheSang`, Élément 0 = `MI_TacheSang` (surcharge) | idem |
| `14_` à `18_niveau_progression_000 / 025 / 050 / 075 / 100.png` | Tache 1 vue de dessus, Progression de l'instance à 0 → 1 | `ue_set_camera` + `ue_screenshot` |
| `19_simulate_apres_essuyage_1_sur_4.png` | Mode Simuler, après `Essuyer()` n° 1 (MID à 0,25) | `ue_play` + `ue_screenshot` |
| `20_simulate_essuyage_3_pendant_le_fondu.png` | Pendant le fondu 0,5 → 0,75 | idem |
| `21_simulate_apres_essuyage_3_sur_4.png` | Fin du 3e (0,75) | idem |
| `22_simulate_apres_essuyage_4_sur_4_masquee.png` | Après le 4e : plus rien | idem |
| `23_pie_visee_prompt_E_Nettoyer.png` | En jeu : tache visée, prompt « E : Nettoyer » | Play + capture de fenêtre |
| `24_` à `26_pie_apres_E_1 / 2 / 3_sur_4.png` | En jeu après 1, 2, 3 nettoyages : tache réduite, barre 25 / 50 / 75 % | idem |
| `27_pie_apres_E_4_sur_4_tache_disparue.png` | En jeu après le 4e : tache disparue, plus de prompt, « MISSION TERMINÉE ! » | idem |

Comment les captures ont été faites : `ue_screenshot` ne capture que le viewport de l'éditeur (il ne voit pas l'image du joueur en PIE ni les éditeurs d'assets) et a besoin que la fenêtre d'Unreal soit **au premier plan**. Pour le PIE et les éditeurs, capture de la **fenêtre Windows** (PowerShell `PrintWindow`, l'équivalent de `Win+Maj+S` → Fenêtre). Dans l'éditeur de matériau, le panneau **Substrat** a été fermé (croix de l'onglet ; on le rouvre par **Fenêtre → Substrat**) et le graphe cadré à la molette (zoom −5). Le texte rouge « Video memory has been exhausted » est un avertissement de la carte graphique, sans rapport.

### 6. Git
- Branche `tache/J001-tache-de-sang` (active, non changée). **Aucun commit** (consigne).
- À committer par l'orchestrateur : `M_TacheSang.uasset`, `MI_TacheSang.uasset`, `BP_TacheSang.uasset` (avec les autres fichiers J001), les captures 11–27, ce journal, `doc/notions.md`, la fiche J001. Message proposé : `J001: creer M_TacheSang / MI_TacheSang et les poser sur BP_TacheSang`.

### 7. Résultat et points ouverts
- **Fonctionne (observé)** : effacement des bords vers le centre piloté par `Progression` ; 0 pixel à 1 ; animation 0,4 s par le C++ via le MID ; masquage + collision coupée à la fin du 4e nettoyage ; prompt et barre en jeu.
- **Bande de bord** : présente dans le graphe, mais **peu visible** sur les captures : le sang est déjà très sombre (×0,35 d'un rouge sombre) et la lumière orange écrase les nuances. Sous un éclairage neutre, elle devrait ressortir ; sinon, augmenter `LargeurBande` (0,06) ou remonter `AssombrissementBande` (0,5) dans l'instance.
- **« MISSION TERMINÉE ! » après une seule tache nettoyée** (capture 27) alors que `BP_TacheSang_2` et le cube restent : la logique de mission (hors de mon périmètre) semble se terminer dès qu'une preuve est nettoyée. À signaler à `gameplay-cpp` / l'orchestrateur.
- Le slot de `SM_TacheSang` garde `WorldGridMaterial` (seulement la vignette du Content Browser) : y poser `MI_TacheSang` est un plus facultatif (`editeur-contenu` ou moi, sur demande).
- Les 4 notions ci-dessus ont été ajoutées à `doc/notions.md` (consigne de l'orchestrateur pour ce jalon).

### 8. Tableau pour le compte rendu : demande MCP → résultat → équivalent manuel
| # | Demande MCP (outil + paramètres essentiels) | Résultat | Équivalent manuel |
|---|---|---|---|
| 1 | `ue_status` | 1 éditeur, *Nettoyeur*, 5.7.4 | — |
| 2 | `ue_python` : `AssetTools.create_asset('M_TacheSang', '/Game/Nettoyeur/Materiaux', Material, MaterialFactoryNew)` ; `blend_mode = BLEND_MASKED`, `opacity_mask_clip_value = 0.5` | Matériau vide créé, Masked | Content Browser → clic droit → Matériau ; Détails → Blend Mode Masked, Clip 0,5 |
| 3 | `ue_python` : 23 × `MaterialEditingLibrary.create_material_expression`, `connect_material_expressions`, `connect_material_property` ; `recompile_material` | Graphe complet ; **1re compilation en échec** (Sampler Type) | Poser et câbler les nœuds (§4.1), Appliquer |
| 4 | `ue_python` : Texture Sample du masque `sampler_type = SAMPLERTYPE_LINEAR_GRAYSCALE` + recompilation | Compilation OK, tache rouge | Détails du Texture Sample → Sampler Type → Linear Grayscale |
| 5 | `ue_python` : `create_asset('MI_TacheSang', …, MaterialInstanceConstant)` + `set_material_instance_parent` | Instance créée | Clic droit sur M_TacheSang → Créer une instance de matériau |
| 6 | `ue_python` : composant gabarit `…Default__BP_TacheSang_C:MeshPreuve` → `override_materials = [MI_TacheSang]`, `compile_blueprint`, `save_loaded_asset` | Élément 0 = MI_TacheSang ; les 2 acteurs suivent | BP_TacheSang → MeshPreuve → Matériaux → Élément 0 → MI_TacheSang ; Compiler, Enregistrer |
| 7 | `ue_set_camera` (110, 0, 320 ; tangage −72) + `ue_python` `set_material_instance_scalar_parameter_value('Progression', x)` + `ue_screenshot` ×5 | Captures 14–18 ; 0 pixel à 1 | Ouvrir MI → cocher Progression → 0…1 ; `Win+Maj+S` |
| 8 | `ue_python` `clear_all_material_instance_parameters` + save | MI revenue à l'état de création | Décocher Progression, Enregistrer |
| 9 | `ue_play` (→ mode Simuler) + `ue_python` `actor.call_method('Essuyer')` + rappel par frame (`register_slate_post_tick_callback`) | MID animé 0,4 s ; masquage et collision coupée au 4e | Simuler (`Alt+S`) — à la main on teste plutôt en Play avec E |
| 10 | `ue_python` `LevelEditorSubsystem.editor_request_begin_play()` ; `PlayerController.set_control_rotation` ; `ComposantNettoyage.tenter_nettoyage()` ×4 ; capture de fenêtre | Prompt, barre, effacement, disparition en jeu | Jouer (`Alt+P`), viser la tache, appuyer 4 fois sur E |
| 11 | `ue_python` `editor_request_end_play()` (l'outil `ue_stop_play` a échoué : fonction absente en 5.7) | Play arrêté | Bouton **Arrêter** (`Échap`) |
| 12 | `ue_python` `AssetEditorSubsystem.open_editor_for_assets` + molette/clics simulés + PrintWindow | Captures 11–13 | Double-clic sur l'asset, cadrer, `Win+Maj+S` |

Extraits de code `ue_python` réellement exécutés (raccourcis aux lignes essentielles) :

```python
# (a) Effacement : écart = Masque - Progression ; Opacity Mask = saturate(écart x 1000), Clip 0,5
sub = n(E.MaterialExpressionSubtract, -1000, 500)
MEL.connect_material_expressions(msk, 'R', sub, 'A')
MEL.connect_material_expressions(prog, '', sub, 'B')
mulO = n(E.MaterialExpressionMultiply, -700, 650); mulO.set_editor_property('const_b', 1000.0)
MEL.connect_material_expressions(sub, '', mulO, 'A')
satO = n(E.MaterialExpressionSaturate, -500, 650); MEL.connect_material_expressions(mulO, '', satO, '')
MEL.connect_material_property(satO, '', P.MP_OPACITY_MASK)
```

```python
# (b) Surcharge du slot 0 dans le Blueprint (composant gabarit hérité du C++)
c = unreal.find_object(None, '/Game/Nettoyeur/Preuves/BP_TacheSang.Default__BP_TacheSang_C:MeshPreuve')
c.modify()
c.set_editor_property('override_materials', [mi])
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_loaded_asset(bp)
```

```python
# (c) Mesure de l'animation en jeu : une ligne par image pendant 0,7 s après l'essuyage
def cb(dt):
    t = unreal.GameplayStatics.get_time_seconds(w) - t0
    unreal.J001_LOG.append((round(t, 3), round(mid.get_scalar_parameter_value('Progression'), 3),
                            a.get_editor_property('hidden'), str(c.get_collision_enabled())))
    if t > 0.7:
        unreal.unregister_slate_post_tick_callback(unreal.J001_H)
unreal.J001_H = unreal.register_slate_post_tick_callback(cb)
a.call_method('Essuyer')
```
