# Exporte chaque pièce imprimée en STL, la pose sur sa face d'impression et le vérifie.
# Usage : python export_stl.py <script cad .mjs> <dossier projet> <dossier de sortie>
import math, os, struct, subprocess, sys

cad, project, out = sys.argv[1], sys.argv[2], sys.argv[3]
tmp = os.path.join(os.path.dirname(os.path.abspath(cad)), "stl_tmp")
os.makedirs(tmp, exist_ok=True)
names = {"tray": "socle", "lid": "couvercle", "fork": "fourche", "head": "tete-coque-basse", "head_top": "tete-coque-haute",
         "shell_left": "bras-coque-gauche", "shell_right": "bras-coque-droite"}


def load(path):
    d = open(path, "rb").read()
    n = struct.unpack("<I", d[80:84])[0]
    return [struct.unpack("<12f", d[84 + i * 50 : 84 + i * 50 + 48]) for i in range(n)]


def flats(tris):
    """Surface plane tournée vers le bas au niveau du plateau, et tournée vers le haut au sommet."""
    zs = [t[k] for t in tris for k in (5, 8, 11)]
    zmin, zmax = min(zs), max(zs)
    lo = hi = 0.0
    for t in tris:
        a, b, c = t[3:6], t[6:9], t[9:12]
        u = [b[i] - a[i] for i in range(3)]
        w = [c[i] - a[i] for i in range(3)]
        cx, cy, cz = u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]
        area = 0.5 * math.sqrt(cx * cx + cy * cy + cz * cz)
        if area < 1e-9 or abs(cz) / (2 * area) < 0.99:
            continue
        zc = (a[2] + b[2] + c[2]) / 3
        if zc - zmin < 0.05 and cz < 0:
            lo += area
        if zmax - zc < 0.05 and cz > 0:
            hi += area
    return lo, hi, zmin, zmax


def flipped(tris, zmin, zmax):
    # Rotation de 180 degrés autour de X : ce n'est pas un miroir.
    res = []
    for t in tris:
        r = [t[0], -t[1], -t[2]]
        for k in range(3):
            r += [t[3 + 3 * k], -t[4 + 3 * k], zmax + zmin - t[5 + 3 * k]]
        res.append(tuple(r))
    return res


raw = {}
for body in names:
    path = os.path.join(tmp, body + ".stl")
    if os.path.exists(path):
        os.remove(path)
    subprocess.run(["node", cad, project, "--stl", path, "--body", body, "--on-bed"], capture_output=True, text=True)
    raw[body] = load(path)

# Le couvercle est presque symétrique : on suit le sens des quatre autres pièces.
votes = sum(1 for b in names if b != "lid" and flats(raw[b])[1] > flats(raw[b])[0])
flip_all = votes >= 3
for body, fr in names.items():
    tris = raw[body]
    lo, hi, zmin, zmax = flats(tris)
    if flip_all:
        tris = flipped(tris, zmin, zmax)
        lo, hi, zmin, zmax = flats(tris)
    head = ("Tourelle laser - " + fr).encode("ascii").ljust(80, b" ")
    with open(os.path.join(out, fr + ".stl"), "wb") as f:
        f.write(head + struct.pack("<I", len(tris)))
        for t in tris:
            f.write(struct.pack("<12f", *t) + b"\0\0")
    xs = [t[k] for t in tris for k in (3, 6, 9)]
    ys = [t[k] for t in tris for k in (4, 7, 10)]
    print("%-18s %5.1f x %5.1f x %5.1f mm | a plat sur le plateau %6.0f mm2, au sommet %6.0f mm2 %s" % (
        fr, max(xs) - min(xs), max(ys) - min(ys), zmax - zmin, lo, hi, "" if lo >= hi or body == "lid" else "<-- A VERIFIER"))
print("retournement applique :", flip_all)
