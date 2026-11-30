"""Treina o modelo final (todas as capturas + AI-KFM, versao B por padrao), mede o tamanho da rede e
desenha o resultado nas imagens. ATENCAO: como o modelo viu essas imagens no treino, os desenhos
sao "em amostra" (nao provam nada); a prova honesta e a validacao cruzada do treinar_cv.py."""
import sys
from pathlib import Path

import numpy as np
import torch
from PIL import Image, ImageDraw

from treinar_cv import BASE, Rede, prever, treinar

VERSAO = sys.argv[1] if len(sys.argv) > 1 else "B"
MICRO = BASE.parent / "fotos_microscopio" / "capturas_visor"

m = np.load(BASE / "patches_micro.npz")
a = np.load(BASE / "patches_aikfm.npz")
Xm, ym, img, geom = m["X"], m["y"], m["img"], m["geom"]
rep, epocas = (8, 25) if VERSAO == "B" else (10, 60)
Xt, yt = np.repeat(Xm, rep, axis=0), np.repeat(ym, rep)
if VERSAO == "B":
    Xt, yt = np.concatenate([a["X"], Xt]), np.concatenate([a["y"], yt])

rede = treinar(Xt, yt, epocas, semente=0)
torch.save(rede.state_dict(), BASE / f"modelo_ovo_bolha_{VERSAO}.pt")

params = sum(p.numel() for p in rede.parameters())
macs = 0
lado, canais = 48, 1
for bloco in rede.f:
    conv = bloco[0]
    macs += lado * lado * conv.in_channels * conv.out_channels * 9
    lado //= 2
print(f"parametros: {params} (~{params * 4 / 1024:.0f} KB em float32, ~{params / 1024:.0f} KB em int8) | multiplicacoes por recorte: ~{macs / 1e6:.1f} milhoes")

try:
    dummy = torch.zeros(1, 1, 48, 48)
    torch.onnx.export(rede.eval(), dummy, str(BASE / f"modelo_ovo_bolha_{VERSAO}.onnx"), opset_version=17, dynamo=False)
    print("onnx exportado")
except Exception as e:
    print("onnx nao exportado:", type(e).__name__, str(e)[:120])

score = prever(rede, Xm)
saida = BASE / "exemplos_em_amostra"
saida.mkdir(exist_ok=True)
for n in (3, 4, 6, 14, 18, 8, 12, 15, 20):
    im = Image.open(MICRO / f"visor_{n:02d}.jpg").convert("RGB")
    d = ImageDraw.Draw(im)
    for (cx, cy, w, h), s, real in zip(geom[img == n], score[img == n], ym[img == n]):
        cor = (255, 40, 40) if s >= 0.5 else (60, 200, 90)
        r = max(w, h) // 2 + 6
        d.rectangle([cx - r, cy - r, cx + r, cy + r], outline=cor, width=2)
        d.text((cx - r, cy - r - 12), f"{s:.2f}", fill=cor)
    im.save(saida / f"visor_{n:02d}_modelo{VERSAO}.jpg", quality=90)
print("exemplos gravados em", saida)
print("notas (em amostra) dos ovos:", {int(n): round(float(score[(img == n) & (ym == 1)].max()), 2) for n in sorted(set(img[ym == 1].tolist()))})
