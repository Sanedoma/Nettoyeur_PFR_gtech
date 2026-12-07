# Definition partagee des formes de la tache (mesh ET textures utilisent la meme silhouette)
import math

# Recadrage (mesure sur la 1re construction : 0,556 x 0,401 m, centre (0,0169 ; -0,0060))
DX, DY = 0.01693, -0.00600
SX, SY = 0.600 / 0.55622, 0.450 / 0.40123

# Flaque principale : centre, demi-axes, angle, harmoniques du contour, hauteur max
FLAQUE = dict(cx=-0.035, cy=0.010, a=0.215, b=0.165, rot=0.12, H=0.0028,
              harm=[(2, 0.05, 0.9), (3, 0.09, 0.5), (5, 0.055, 1.3), (7, 0.035, 2.1), (11, 0.018, 0.4)])
# Gouttes satellites (eclaboussures vers +X / -Y principalement)
GOUTTES = [
    dict(cx=0.235, cy=0.075, a=0.026, b=0.019, rot=0.35, H=0.0020, harm=[(3, 0.06, 0.2), (5, 0.04, 1.0)]),
    dict(cx=0.262, cy=-0.050, a=0.018, b=0.012, rot=-0.30, H=0.0017, harm=[(3, 0.05, 1.1)]),
    dict(cx=0.205, cy=-0.150, a=0.022, b=0.013, rot=-0.75, H=0.0018, harm=[(2, 0.05, 0.3), (5, 0.04, 2.0)]),
    dict(cx=0.070, cy=-0.195, a=0.014, b=0.011, rot=0.2, H=0.0015, harm=[(3, 0.06, 0.7)]),
    dict(cx=-0.215, cy=0.180, a=0.016, b=0.012, rot=0.9, H=0.0016, harm=[(3, 0.05, 1.7)]),
    dict(cx=0.285, cy=0.150, a=0.010, b=0.008, rot=0.0, H=0.0013, harm=[(3, 0.05, 0.1)]),
]

def rayon(f, th):
    """Rayon normalise du contour (1 = ellipse de base) a l'angle local th."""
    r = 1.0
    for k, amp, ph in f['harm']:
        r += amp * math.sin(k * th + ph)
    return r

def contour(f, th, rho):
    """Point (x, y) a l'angle th et au rayon relatif rho (0 centre, 1 bord)."""
    r = rayon(f, th) * rho
    x, y = f['a'] * r * math.cos(th), f['b'] * r * math.sin(th)
    c, s = math.cos(f['rot']), math.sin(f['rot'])
    X, Y = f['cx'] + c * x - s * y, f['cy'] + s * x + c * y
    # recadrage global : boite englobante totale centree sur l'origine, 0,60 x 0,45 m
    return (X - DX) * SX, (Y - DY) * SY

def centre(f):
    return (f['cx'] - DX) * SX, (f['cy'] - DY) * SY

def hauteur(f, rho, skirt=0.0005):
    """Profil bombe a bords arrondis : z = skirt + (H-skirt)*sqrt(1-rho^2)."""
    if rho >= 1.0:
        return 0.0
    return skirt + (f['H'] - skirt) * math.sqrt(max(0.0, 1.0 - rho * rho))

# ---------------------------------------------------------------------------
# Generation des textures T_TacheSang_BC / _ORM / _Masque (1024 x 1024, PNG 8 bits)
# Principe : pour chaque pixel, on retrouve le point (x, y) de la tache qu'il couvre
# (projection UV vue de dessus : u = 0,5 + x / 0,62 ; v = 0,5 + y / 0,62), puis son
# "rayon relatif" rho dans la flaque ou dans une goutte (0 = centre, 1 = bord).
# Les trois textures sont des fonctions de rho et d'un bruit fractal.
# ---------------------------------------------------------------------------
import numpy as np, zlib, struct, os

RES = 1024
K_UV = 0.62
DOSSIER = r"C:\Users\ouz_s\Documents\Unreal Projects\Nettoyeur_PFR_gtech\Art\Textures"

def rho_champ(f, x, y):
    X = x / SX + DX - f['cx']
    Y = y / SY + DY - f['cy']
    c, s = np.cos(-f['rot']), np.sin(-f['rot'])
    xl, yl = c * X - s * Y, s * X + c * Y
    th = np.arctan2(yl / f['b'], xl / f['a'])
    r = np.ones_like(th)
    for k, amp, ph in f['harm']:
        r += amp * np.sin(k * th + ph)
    return np.sqrt((xl / f['a'])**2 + (yl / f['b'])**2) / r

def bruit(res, graine, octaves=(6, 12, 24, 48, 96), poids=(0.45, 0.25, 0.15, 0.10, 0.05)):
    """Bruit de valeur fractal dans [0, 1] (grilles aleatoires interpolees en douceur)."""
    rng = np.random.default_rng(graine)
    t = np.linspace(0, 1, res, endpoint=False) + 0.5 / res
    total = np.zeros((res, res))
    for f, w in zip(octaves, poids):
        g = rng.random((f + 1, f + 1))
        p = t * f
        i0 = np.floor(p).astype(int); fr = p - i0
        fr = fr * fr * (3 - 2 * fr)
        i1 = np.minimum(i0 + 1, f)
        a = g[np.ix_(i0, i0)]; b = g[np.ix_(i0, i1)]; c_ = g[np.ix_(i1, i0)]; d = g[np.ix_(i1, i1)]
        fy = fr[:, None]; fx = fr[None, :]
        total += w * ((a * (1 - fx) + b * fx) * (1 - fy) + (c_ * (1 - fx) + d * fx) * fy)
    return total / sum(poids)

def lisse(e0, e1, v):
    t = np.clip((v - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)

def ecrire_png(chemin, tab, gris=False):
    """PNG 8 bits sans compression de perte. tab : (H, W) ou (H, W, 3) en 0..1, ligne 0 = bas (convention UV)."""
    a = np.clip(np.round(tab * 255), 0, 255).astype(np.uint8)[::-1]  # PNG : ligne 0 = haut
    h, w = a.shape[:2]
    brut = b''.join(b'\x00' + a[y].tobytes() for y in range(h))
    def bloc(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 0 if gris else 2, 0, 0, 0)
    with open(chemin, 'wb') as fh:
        fh.write(b'\x89PNG\r\n\x1a\n' + bloc(b'IHDR', ihdr) + bloc(b'IDAT', zlib.compress(brut, 9)) + bloc(b'IEND', b''))

# Coordonnees monde de chaque pixel (ligne = v, colonne = u)
t = (np.arange(RES) + 0.5) / RES
U, V = np.meshgrid(t, t)
x, y = (U - 0.5) * K_UV, (V - 0.5) * K_UV

rF = rho_champ(FLAQUE, x, y)
rG = np.min([rho_champ(g, x, y) for g in GOUTTES], axis=0)
tF = np.clip(1 - rF, 0, 1)          # 0 au bord de la flaque, 1 au centre
tG = np.clip(1 - rG, 0, 1)
dansF, dansG = rF < 1.0, rG < 1.0
n1, n2, n3 = bruit(RES, 7), bruit(RES, 21), bruit(RES, 42, octaves=(32, 64, 128, 256), poids=(0.4, 0.3, 0.2, 0.1))

# --- Masque d'effacement : 0 = s'efface en premier, 1 = en dernier ---
base = np.clip(1.0 - rF * rF, 0, 1)   # 1 - rho^2 : la surface restante ~ (1 - Progression), effacement regulier
bruite = np.clip(base + 0.45 * (n1 - 0.5) * np.sin(np.pi * base), 0, 1)   # bord irregulier, 0 et 1 conserves
masqueF = 0.02 + 0.97 * bruite
masqueG = 0.02 + 0.10 * lisse(0.0, 0.7, tG) * (0.7 + 0.6 * n2)
masque = np.zeros_like(x)
masque = np.where(rG < 1.06, 0.02, masque)            # marge de 6 % autour des formes (filtrage)
masque = np.where(rF < 1.06, 0.02, masque)
masque = np.where(dansG, masqueG, masque)
masque = np.where(dansF, np.maximum(masqueF, masque), masque)

# --- Couleur de base (sRGB) : centre epais sombre, bords plus clairs et un peu bruns (seches) ---
coeur = np.array([0.26, 0.012, 0.016]); bord = np.array([0.44, 0.045, 0.035])
epais = np.maximum(lisse(0.0, 0.30, tF + 0.12 * (n2 - 0.5)), 0.6 * lisse(0.0, 0.8, tG))[..., None]
bc = bord * (1 - epais) + coeur * epais
bc *= (0.92 + 0.16 * n3)[..., None]                  # leger grain
bc = np.clip(bc, 0, 1)

# --- ORM : R = AO (1), G = rugosite (0,18 humide au centre -> 0,55 seche au bord), B = metal (0) ---
rug = 0.55 - 0.37 * np.maximum(lisse(0.0, 0.45, tF), 0.6 * lisse(0.0, 0.6, tG))
rug = np.clip(rug + 0.06 * (n3 - 0.5), 0, 1)
orm = np.stack([np.ones_like(rug), rug, np.zeros_like(rug)], axis=-1)

os.makedirs(DOSSIER, exist_ok=True)
ecrire_png(os.path.join(DOSSIER, 'T_TacheSang_BC.png'), bc)
ecrire_png(os.path.join(DOSSIER, 'T_TacheSang_ORM.png'), orm)
ecrire_png(os.path.join(DOSSIER, 'T_TacheSang_Masque.png'), masque, gris=True)
print('masque coeur', float(masque[dansF].max()), 'bord flaque', float(masque[dansF & (tF < 0.03)].mean()),
      'gouttes', float(masqueG[dansG].min()), float(masqueG[dansG].max()),
      'rug centre', float(rug[dansF & (tF > 0.8)].mean()), 'rug bord', float(rug[dansF & (tF < 0.05)].mean()))
