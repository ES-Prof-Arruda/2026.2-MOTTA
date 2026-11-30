"""Exporta os modelos A e B para C (modelo_ovo.h) e gera os valores de referencia do Python para conferir o C.

- Junta a normalizacao (BatchNorm) nos pesos da convolucao, o que da o mesmo resultado e sobra menos conta.
- Grava imagens em cinza cruas (.gray) e referencia.json em teste_c\\ para o teste do codigo em C no PC.
"""
import json
from pathlib import Path

import numpy as np
import torch
from PIL import Image

from dados import MICRO, candidatos, recorte
from treinar_cv import BASE, Rede, normalizar

SKETCH = BASE.parent / "esp32cam_opg"
TESTE = BASE / "teste_c"
TESTE.mkdir(exist_ok=True)

def carregar(versao):
    rede = Rede()
    rede.load_state_dict(torch.load(BASE / f"modelo_ovo_bolha_{versao}.pt"))
    return rede.eval()

def dobrar(rede):
    """(w, b) de cada convolucao ja com a BatchNorm incorporada, mais a camada final"""
    camadas = []
    for bloco in rede.f:
        conv, bn = bloco[0], bloco[1]
        k = bn.weight / torch.sqrt(bn.running_var + bn.eps)
        w = conv.weight * k.view(-1, 1, 1, 1)
        b = bn.bias - bn.running_mean * k
        camadas.append((w.detach().numpy().astype(np.float32), b.detach().numpy().astype(np.float32)))
    wl = rede.c.weight.detach().numpy().astype(np.float32).reshape(-1)
    bl = float(rede.c.bias.detach().numpy()[0])
    return camadas, wl, bl

def vetor_c(nome, v):
    v = v.reshape(-1)
    corpo = ", ".join(f"{x:.9g}f" for x in v)
    return f"static const float {nome}[{len(v)}] = {{{corpo}}};\n"

linhas = ["// Gerado por treino_proprio/exportar_pesos.py. NAO edite a mao.\n",
          "// Rede pequena: ovo provavel x bolha. Entrada: recorte 48x48 em cinza, normalizado por recorte.\n",
          "#pragma once\n#include \"contador_ovos.h\"\n\n"]
for versao in ("A", "B"):
    camadas, wl, bl = dobrar(carregar(versao))
    for i, (w, b) in enumerate(camadas, 1):
        linhas.append(vetor_c(f"OVO_{versao}_W{i}", w))
        linhas.append(vetor_c(f"OVO_{versao}_B{i}", b))
    linhas.append(vetor_c(f"OVO_{versao}_WL", wl))
    linhas.append(f"static const OvosPesos OVO_PESOS_{versao} = {{OVO_{versao}_W1, OVO_{versao}_B1, OVO_{versao}_W2, OVO_{versao}_B2, "
                  f"OVO_{versao}_W3, OVO_{versao}_B3, OVO_{versao}_W4, OVO_{versao}_B4, OVO_{versao}_WL, {bl:.9g}f}};\n\n")
(SKETCH / "modelo_ovo.h").write_text("".join(linhas), encoding="utf-8")
print("modelo_ovo.h:", round((SKETCH / "modelo_ovo.h").stat().st_size / 1024), "KB")

redes = {v: carregar(v) for v in ("A", "B")}
ref = {}
for n in range(1, 21):
    nome = f"visor_{n:02d}.jpg"
    im = Image.open(MICRO / nome)
    cinza = np.asarray(im.convert("L"))
    cinza.tofile(TESTE / f"visor_{n:02d}_539.gray")
    qvga = np.asarray(im.convert("L").resize((320, 240), Image.BOX))
    qvga.tofile(TESTE / f"visor_{n:02d}_qvga.gray")
    cands = candidatos(cinza)
    item = {"candidatos": []}
    for (x0, y0, w, h) in cands:
        cx, cy = x0 + w // 2, y0 + h // 2
        patch = recorte(cinza, cx, cy)[8:56, 8:56].astype(np.float32)
        x = torch.from_numpy(patch.copy()).unsqueeze(0).unsqueeze(0)
        notas = {}
        with torch.no_grad():
            for v, r in redes.items():
                notas[v] = float(torch.sigmoid(r(normalizar(x))).item())
        item["candidatos"].append({"cx": cx, "cy": cy, "w": w, "h": h, "A": notas["A"], "B": notas["B"]})
    ref[nome] = item
(TESTE / "referencia.json").write_text(json.dumps(ref, indent=1), encoding="utf-8")
print("referencia do Python gravada:", sum(len(v["candidatos"]) for v in ref.values()), "candidatos")
