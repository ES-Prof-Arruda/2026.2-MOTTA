"""Prepara os recortes (patches 64x64 em tons de cinza) para o treino proprio.

1) Microscopio de bolso: acha os objetos escuros dentro do campo claro de cada uma das 20 capturas.
   Um candidato e "ovo provavel" se o centro dele cai dentro da caixa apontada pela veterinaria.
2) AI-KFM: recortes dos ovos rotulados (positivos) e de pontos aleatorios longe dos ovos (negativos).
"""
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy import ndimage as ndi

BASE = Path(r"C:\Users\brian.motta\Documents\Brian\TCC_OPG_Bovino")
MICRO = BASE / "fotos_microscopio" / "capturas_visor"
ROTULOS_MICRO = BASE / "fotos_microscopio" / "ei_teste" / "bounding_boxes.labels"
AIKFM = BASE / "dataset_kfm" / "edge_impulse" / "train"
SAIDA = BASE / "treino_proprio"
T = 64

def recorte(cinza, cx, cy, t=T):
    h = t // 2
    p = np.pad(cinza, h, mode="edge")
    return p[cy:cy + t, cx:cx + t]

def candidatos(cinza):
    """objetos escuros e pequenos dentro do campo claro: (x, y, largura, altura)"""
    claro = cinza > 140
    rot, k = ndi.label(claro)
    tam = ndi.sum(claro, rot, range(1, k + 1))
    campo = ndi.binary_fill_holes(rot == (1 + int(np.argmax(tam))))
    miolo = ndi.binary_erosion(campo, iterations=10)
    escuro = ndi.binary_opening((cinza < 120) & miolo, iterations=1)
    rot2, _ = ndi.label(ndi.binary_dilation(escuro, iterations=3))
    saida = []
    for i, sl in enumerate(ndi.find_objects(rot2), 1):
        ys, xs = sl
        area = int((escuro[sl] & (rot2[sl] == i)).sum())
        w, h = xs.stop - xs.start, ys.stop - ys.start
        if area < 12 or max(w, h) > 120 or max(w, h) / max(1, min(w, h)) > 3:
            continue
        saida.append((xs.start, ys.start, w, h))
    return saida

def dados_microscopio():
    rot = json.loads(ROTULOS_MICRO.read_text(encoding="utf-8"))["boundingBoxes"]
    X, y, img, geom = [], [], [], []
    for n in range(1, 21):
        nome = f"visor_{n:02d}.jpg"
        cinza = np.asarray(Image.open(MICRO / nome).convert("L"))
        caixas = rot[nome]
        for (x0, y0, w, h) in candidatos(cinza):
            cx, cy = x0 + w // 2, y0 + h // 2
            ovo = any(b["x"] - 4 <= cx <= b["x"] + b["width"] + 4 and b["y"] - 4 <= cy <= b["y"] + b["height"] + 4 for b in caixas)
            X.append(recorte(cinza, cx, cy)); y.append(int(ovo)); img.append(n); geom.append((cx, cy, w, h))
    return np.array(X, np.uint8), np.array(y, np.int8), np.array(img, np.int8), np.array(geom, np.int16), rot

def dados_aikfm(negativos_por_foto=3, semente=0):
    rng = np.random.default_rng(semente)
    rot = json.loads((AIKFM / "bounding_boxes.labels").read_text(encoding="utf-8"))["boundingBoxes"]
    X, y = [], []
    for arq in sorted(AIKFM.glob("*.jpg")):
        cinza = np.asarray(Image.open(arq).convert("L"))
        H, W = cinza.shape
        centros = []
        for b in rot.get(arq.name, []):
            cx, cy = b["x"] + b["width"] // 2, b["y"] + b["height"] // 2
            centros.append((cx, cy))
            X.append(recorte(cinza, min(max(cx, 0), W - 1), min(max(cy, 0), H - 1))); y.append(1)
        for _ in range(negativos_por_foto):
            for _tentativa in range(30):
                cx, cy = int(rng.integers(32, W - 32)), int(rng.integers(32, H - 32))
                if all((cx - ex) ** 2 + (cy - ey) ** 2 > 50 ** 2 for ex, ey in centros):
                    X.append(recorte(cinza, cx, cy)); y.append(0)
                    break
    return np.array(X, np.uint8), np.array(y, np.int8)

if __name__ == "__main__":
    Xm, ym, im, gm, rot = dados_microscopio()
    np.savez_compressed(SAIDA / "patches_micro.npz", X=Xm, y=ym, img=im, geom=gm)
    print(f"microscopio: {len(ym)} candidatos | ovo provavel: {int(ym.sum())} | outros (bolhas etc.): {int((ym == 0).sum())}")
    for n in range(1, 21):
        m = im == n
        print(f"  visor_{n:02d}: {int(m.sum())} candidatos, {int(ym[m].sum())} ovo(s)")
    for nome, caixas in rot.items():
        for b in caixas:
            n = int(nome[6:8])
            achou = ((im == n) & (ym == 1)).sum()
            print(f"  caixa de {nome}: candidatos positivos achados = {int(achou)}")

    Xa, ya = dados_aikfm()
    np.savez_compressed(SAIDA / "patches_aikfm.npz", X=Xa, y=ya)
    print(f"AI-KFM: {len(ya)} recortes | ovos: {int(ya.sum())} | fundo: {int((ya == 0).sum())}")
