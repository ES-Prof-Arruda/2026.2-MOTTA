"""Treino proprio: rede pequena que classifica o recorte de um candidato como "ovo provavel" ou "outro" (bolha etc.).

Validacao: "deixa uma imagem de fora". Para cada uma das 20 capturas do microscopio, treina sem ela e testa nela.
  Versao A: so com os candidatos das outras 19 capturas.
  Versao B: AI-KFM (301 ovos + 927 fundos) + candidatos das outras 19 capturas (repetidos 8x).
"""
import json
import time
from pathlib import Path

import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

BASE = Path(r"C:\Users\brian.motta\Documents\Brian\TCC_OPG_Bovino\treino_proprio")
torch.set_num_threads(6)
SEMENTES = [0, 1]

class Rede(nn.Module):
    def __init__(self):
        super().__init__()

        def bloco(i, o):
            return nn.Sequential(nn.Conv2d(i, o, 3, padding=1, bias=False), nn.BatchNorm2d(o), nn.ReLU(), nn.MaxPool2d(2))

        self.f = nn.Sequential(bloco(1, 8), bloco(8, 16), bloco(16, 32), bloco(32, 32))
        self.c = nn.Linear(32, 1)

    def forward(self, x):
        return self.c(self.f(x).mean(dim=(2, 3))).squeeze(1)

def normalizar(x):
    """tira o brilho e o contraste de cada recorte (as duas cameras tem cores diferentes)"""
    m = x.mean(dim=(1, 2, 3), keepdim=True)
    s = x.std(dim=(1, 2, 3), keepdim=True)
    return (x - m) / (s + 4.0)

def aumentar(x):
    """espelhos, giros de 90 graus, deslocamento de ate 4 px, ruido e variacao de brilho"""
    B = x.shape[0]
    xp = F.pad(x, (4, 4, 4, 4), mode="replicate")
    saida = torch.empty_like(x)
    for i in range(B):
        dx, dy = np.random.randint(0, 9, 2)
        p = xp[i:i + 1, :, dy:dy + 48, dx:dx + 48]
        if np.random.rand() < 0.5:
            p = torch.flip(p, dims=[3])
        p = torch.rot90(p, int(np.random.randint(4)), dims=[2, 3])
        saida[i] = p[0]
    saida = saida * float(np.random.uniform(0.85, 1.15)) + float(np.random.uniform(-15, 15))
    return saida + torch.randn_like(saida) * 3.0

def treinar(Xtr, ytr, epocas, semente):
    torch.manual_seed(semente)
    np.random.seed(semente)
    rede = Rede()
    opt = torch.optim.AdamW(rede.parameters(), lr=3e-3, weight_decay=1e-4)
    X = torch.from_numpy(Xtr[:, 8:56, 8:56].copy()).float().unsqueeze(1)
    y = torch.from_numpy(ytr).float()
    N = len(y)
    pw = torch.tensor(float(min(max((N - y.sum().item()) / max(y.sum().item(), 1), 1.0), 10.0)))
    passos = epocas * ((N + 63) // 64)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=3e-3, total_steps=passos)
    rede.train()
    for _ in range(epocas):
        perm = torch.randperm(N)
        for i in range(0, N, 64):
            idx = perm[i:i + 64]
            if len(idx) < 2:
                continue
            xb = normalizar(aumentar(X[idx]))
            perda = F.binary_cross_entropy_with_logits(rede(xb), y[idx], pos_weight=pw)
            opt.zero_grad()
            perda.backward()
            opt.step()
            sched.step()
    return rede

@torch.no_grad()
def prever(rede, X):
    rede.eval()
    x = torch.from_numpy(X[:, 8:56, 8:56].copy()).float().unsqueeze(1)
    ps = []
    for k in range(4):
        for espelho in (False, True):
            v = torch.rot90(x, k, dims=[2, 3])
            if espelho:
                v = torch.flip(v, dims=[3])
            ps.append(torch.sigmoid(rede(normalizar(v))))
    return torch.stack(ps).mean(0).numpy()

def auc(y, s):
    pos, neg = s[y == 1], s[y == 0]
    return float((pos[:, None] > neg[None, :]).mean() + 0.5 * (pos[:, None] == neg[None, :]).mean())

def avaliar(nome, score, y, img, limiar=0.5):
    ovos_img = sorted(set(img[y == 1].tolist()))
    achados = [n for n in ovos_img if score[(img == n) & (y == 1)].max() >= limiar]
    fp = (score >= limiar) & (y == 0)
    img_sem_ovo = [n for n in range(1, 21) if n not in ovos_img]
    img_com_fp = [n for n in img_sem_ovo if fp[img == n].any()]
    return {
        "versao": nome, "limiar": limiar, "auc": round(auc(y, score), 3),
        "ovos_achados": f"{len(achados)} de {len(ovos_img)}", "ovos_achados_imagens": achados,
        "falsos_ovos_candidatos": int(fp.sum()), "de_candidatos_nao_ovo": int((y == 0).sum()),
        "imagens_sem_ovo_com_falso_ovo": f"{len(img_com_fp)} de {len(img_sem_ovo)}", "imagens_com_falso_ovo": img_com_fp,
        "notas_dos_ovos": {int(n): round(float(score[(img == n) & (y == 1)].max()), 3) for n in ovos_img},
        "maiores_notas_de_nao_ovo": sorted([round(float(s), 3) for s in score[y == 0]], reverse=True)[:6],
    }

if __name__ == "__main__":
    m = np.load(BASE / "patches_micro.npz")
    a = np.load(BASE / "patches_aikfm.npz")
    Xm, ym, img = m["X"], m["y"], m["img"]
    Xa, ya = a["X"], a["y"]
    resultados = {}
    t0 = time.time()
    for versao, rep, epocas in (("A", 10, 60), ("B", 8, 25)):
        score = np.zeros(len(ym))
        for n in range(1, 21):
            teste = img == n
            if not teste.any():
                continue
            Xt, yt = np.repeat(Xm[~teste], rep, axis=0), np.repeat(ym[~teste], rep)
            if versao == "B":
                Xt, yt = np.concatenate([Xa, Xt]), np.concatenate([ya, yt])
            ps = [prever(treinar(Xt, yt, epocas, s), Xm[teste]) for s in SEMENTES]
            score[teste] = np.mean(ps, axis=0)
            print(f"[{time.time() - t0:5.0f}s] versao {versao}: imagem {n:02d} testada", flush=True)
        resultados[versao] = avaliar(versao, score, ym, img)
        np.save(BASE / f"scores_{versao}.npy", score)
        print(json.dumps(resultados[versao], ensure_ascii=False, indent=1), flush=True)
    (BASE / "resultado_cv.json").write_text(json.dumps(resultados, ensure_ascii=False, indent=1), encoding="utf-8")
    print("FIM")
