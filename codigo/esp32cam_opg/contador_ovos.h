#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef OVOS_ALLOC
#define OVOS_ALLOC(n) malloc(n)
#endif
#ifndef OVOS_FREE
#define OVOS_FREE(p) free(p)
#endif
#ifndef OVOS_CEDER
#define OVOS_CEDER() ((void)0)
#endif

#define OVOS_L 539
#define OVOS_A 403
#define OVOS_MAX_CAND 24
#define OVOS_PILHA 65536

struct OvosPesos {
  const float *w1, *b1, *w2, *b2, *w3, *b3, *w4, *b4, *wl;
  float bl;
};

struct OvosCandidato {
  int cx, cy, w, h;
  float nota;
};

struct OvosResultado {
  int candidatos;
  int ovos;
  int erro;
  OvosCandidato c[OVOS_MAX_CAND];
};

static int ovos_inundar(const uint8_t *mascara, uint8_t *visitado, int ini, int W, int H, int32_t *pilha, int *bx0, int *by0, int *bx1,
                        int *by1, const uint8_t *conta, int *qtd_conta, int *estourou) {
  unsigned int ini_fila = 0, fim_fila = 0;
  int tam = 0, cc = 0;
  int x0 = W, y0 = H, x1 = -1, y1 = -1;
  pilha[fim_fila++ & (OVOS_PILHA - 1)] = ini;
  visitado[ini] = 1;
  while (ini_fila != fim_fila) {
    int p = pilha[ini_fila++ & (OVOS_PILHA - 1)];
    int x = p % W, y = p / W;
    tam++;
    if (x < x0) x0 = x;
    if (x > x1) x1 = x;
    if (y < y0) y0 = y;
    if (y > y1) y1 = y;
    if (conta && conta[p]) cc++;
    int viz[4], nv = 0;
    if (x > 0) viz[nv++] = p - 1;
    if (x < W - 1) viz[nv++] = p + 1;
    if (y > 0) viz[nv++] = p - W;
    if (y < H - 1) viz[nv++] = p + W;
    for (int k = 0; k < nv; k++) {
      int q = viz[k];
      if (mascara[q] && !visitado[q]) {
        if (fim_fila - ini_fila >= OVOS_PILHA) {
          *estourou = 1;
          return tam;
        }
        visitado[q] = 1;
        pilha[fim_fila++ & (OVOS_PILHA - 1)] = q;
      }
    }
  }
  if (bx0) { *bx0 = x0; *by0 = y0; *bx1 = x1; *by1 = y1; }
  if (qtd_conta) *qtd_conta = cc;
  return tam;
}

static void ovos_dist(uint8_t *d, int W, int H, int fora) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      int i = y * W + x, v = d[i];
      int a = (y > 0 ? d[i - W] : fora) + 1;
      int b = (x > 0 ? d[i - 1] : fora) + 1;
      if (a < v) v = a;
      if (b < v) v = b;
      if (v > 255) v = 255;
      d[i] = (uint8_t)v;
    }
    if ((y & 15) == 0) OVOS_CEDER();
  }
  for (int y = H - 1; y >= 0; y--) {
    for (int x = W - 1; x >= 0; x--) {
      int i = y * W + x, v = d[i];
      int a = (y < H - 1 ? d[i + W] : fora) + 1;
      int b = (x < W - 1 ? d[i + 1] : fora) + 1;
      if (a < v) v = a;
      if (b < v) v = b;
      if (v > 255) v = 255;
      d[i] = (uint8_t)v;
    }
    if ((y & 15) == 0) OVOS_CEDER();
  }
}

static void ovos_erodir1(const uint8_t *e, uint8_t *s, int W, int H) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      s[i] = e[i] && x > 0 && x < W - 1 && y > 0 && y < H - 1 && e[i - 1] && e[i + 1] && e[i - W] && e[i + W];
    }
    if ((y & 15) == 0) OVOS_CEDER();
  }
}

static void ovos_dilatar1(const uint8_t *e, uint8_t *s, int W, int H) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      s[i] = e[i] || (x > 0 && e[i - 1]) || (x < W - 1 && e[i + 1]) || (y > 0 && e[i - W]) || (y < H - 1 && e[i + W]);
    }
    if ((y & 15) == 0) OVOS_CEDER();
  }
}

static int ovos_achar_candidatos(const uint8_t *g, OvosCandidato *out, int max, int *total, int *erro) {
  const int W = OVOS_L, H = OVOS_A, N = W * H;
  uint8_t *A = (uint8_t *)OVOS_ALLOC(N), *B = (uint8_t *)OVOS_ALLOC(N), *C = (uint8_t *)OVOS_ALLOC(N), *D = (uint8_t *)OVOS_ALLOC(N);
  int32_t *pilha = (int32_t *)OVOS_ALLOC(sizeof(int32_t) * OVOS_PILHA);
  *total = 0;
  if (!A || !B || !C || !D || !pilha) {
    *erro = 1;
    if (A) OVOS_FREE(A);
    if (B) OVOS_FREE(B);
    if (C) OVOS_FREE(C);
    if (D) OVOS_FREE(D);
    if (pilha) OVOS_FREE(pilha);
    return 0;
  }
  int estourou = 0;

  for (int i = 0; i < N; i++) { A[i] = g[i] > 140; D[i] = 0; }
  int melhor = 0, semente = -1;
  for (int i = 0; i < N; i++) {
    if (A[i] && !D[i]) {
      int tam = ovos_inundar(A, D, i, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);
      if (tam > melhor) { melhor = tam; semente = i; }
    }
    if ((i % W) == 0) OVOS_CEDER();
  }
  if (semente >= 0 && !estourou) {
    memset(B, 0, N);
    ovos_inundar(A, B, semente, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);

    for (int i = 0; i < N; i++) { A[i] = !B[i]; D[i] = 0; }
    for (int x = 0; x < W && !estourou; x++) {
      if (A[x] && !D[x]) ovos_inundar(A, D, x, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);
      int j = (H - 1) * W + x;
      if (A[j] && !D[j]) ovos_inundar(A, D, j, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);
    }
    for (int y = 0; y < H && !estourou; y++) {
      int j = y * W;
      if (A[j] && !D[j]) ovos_inundar(A, D, j, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);
      j = y * W + W - 1;
      if (A[j] && !D[j]) ovos_inundar(A, D, j, W, H, pilha, 0, 0, 0, 0, 0, 0, &estourou);
    }
    for (int i = 0; i < N; i++) if (!B[i] && !D[i]) B[i] = 1;

    for (int i = 0; i < N; i++) D[i] = B[i] ? 255 : 0;
    ovos_dist(D, W, H, 0);
    for (int i = 0; i < N; i++) B[i] = D[i] > 10;

    for (int i = 0; i < N; i++) C[i] = (g[i] < 120) && B[i];
    ovos_erodir1(C, D, W, H);
    ovos_dilatar1(D, A, W, H);
    memcpy(C, A, N);

    for (int i = 0; i < N; i++) D[i] = C[i] ? 0 : 255;
    ovos_dist(D, W, H, 255);
    for (int i = 0; i < N; i++) A[i] = D[i] <= 3;
    memset(B, 0, N);
    for (int i = 0; i < N && !estourou; i++) {
      if (A[i] && !B[i]) {
        int x0, y0, x1, y1, area = 0;
        ovos_inundar(A, B, i, W, H, pilha, &x0, &y0, &x1, &y1, C, &area, &estourou);
        int w = x1 - x0 + 1, h = y1 - y0 + 1;
        int maior = w > h ? w : h, menor = w < h ? w : h;
        if (area < 12 || maior > 120 || maior > 3 * (menor < 1 ? 1 : menor)) continue;
        if (*total < max) {
          out[*total].cx = x0 + w / 2;
          out[*total].cy = y0 + h / 2;
          out[*total].w = w;
          out[*total].h = h;
          out[*total].nota = 0;
        }
        (*total)++;
      }
      if ((i % W) == 0) OVOS_CEDER();
    }
  }
  if (estourou) *erro = 2;
  OVOS_FREE(A); OVOS_FREE(B); OVOS_FREE(C); OVOS_FREE(D); OVOS_FREE(pilha);
  return *total;
}

static void ovos_conv(const float *in, int cin, int h, int w, const float *W, const float *B, int cout, float *out) {
  for (int co = 0; co < cout; co++) {
    for (int y = 0; y < h; y++) {
      for (int x = 0; x < w; x++) {
        float acc = B[co];
        for (int ci = 0; ci < cin; ci++) {
          const float *k = W + (co * cin + ci) * 9;
          const float *p = in + ci * h * w;
          for (int ky = 0; ky < 3; ky++) {
            int yy = y + ky - 1;
            if (yy < 0 || yy >= h) continue;
            for (int kx = 0; kx < 3; kx++) {
              int xx = x + kx - 1;
              if (xx < 0 || xx >= w) continue;
              acc += k[ky * 3 + kx] * p[yy * w + xx];
            }
          }
        }
        out[(co * h + y) * w + x] = acc > 0 ? acc : 0;
      }
    }
    OVOS_CEDER();
  }
}

static void ovos_pool(const float *in, int c, int h, int w, float *out) {
  int h2 = h / 2, w2 = w / 2;
  for (int ch = 0; ch < c; ch++)
    for (int y = 0; y < h2; y++)
      for (int x = 0; x < w2; x++) {
        const float *p = in + (ch * h + 2 * y) * w + 2 * x;
        float m = p[0];
        if (p[1] > m) m = p[1];
        if (p[w] > m) m = p[w];
        if (p[w + 1] > m) m = p[w + 1];
        out[(ch * h2 + y) * w2 + x] = m;
      }
}

static float ovos_rede(const OvosPesos *p, const float *x, float *a, float *b) {
  ovos_conv(x, 1, 48, 48, p->w1, p->b1, 8, a);
  ovos_pool(a, 8, 48, 48, b);
  ovos_conv(b, 8, 24, 24, p->w2, p->b2, 16, a);
  ovos_pool(a, 16, 24, 24, b);
  ovos_conv(b, 16, 12, 12, p->w3, p->b3, 32, a);
  ovos_pool(a, 32, 12, 12, b);
  ovos_conv(b, 32, 6, 6, p->w4, p->b4, 32, a);
  ovos_pool(a, 32, 6, 6, b);
  float s = p->bl;
  for (int c = 0; c < 32; c++) {
    float m = 0;
    for (int k = 0; k < 9; k++) m += b[c * 9 + k];
    s += p->wl[c] * (m / 9.0f);
  }
  return 1.0f / (1.0f + expf(-s));
}

static int ovos_analisar_539(const uint8_t *g, const OvosPesos *p, OvosResultado *r) {
  memset(r, 0, sizeof(*r));
  int total = 0;
  ovos_achar_candidatos(g, r->c, OVOS_MAX_CAND, &total, &r->erro);
  if (r->erro == 1) return 1;
  r->candidatos = total;
  int n = total < OVOS_MAX_CAND ? total : OVOS_MAX_CAND;
  float *a = (float *)OVOS_ALLOC(sizeof(float) * 8 * 48 * 48);
  float *b = (float *)OVOS_ALLOC(sizeof(float) * 8 * 48 * 48);
  float *x = (float *)OVOS_ALLOC(sizeof(float) * 48 * 48);
  if (!a || !b || !x) {
    if (a) OVOS_FREE(a);
    if (b) OVOS_FREE(b);
    if (x) OVOS_FREE(x);
    r->erro = 1;
    return 1;
  }
  for (int k = 0; k < n; k++) {
    int cx = r->c[k].cx, cy = r->c[k].cy;
    float soma = 0;
    for (int i = 0; i < 48; i++) {
      int yy = cy - 24 + i;
      yy = yy < 0 ? 0 : (yy >= OVOS_A ? OVOS_A - 1 : yy);
      for (int j = 0; j < 48; j++) {
        int xx = cx - 24 + j;
        xx = xx < 0 ? 0 : (xx >= OVOS_L ? OVOS_L - 1 : xx);
        float v = g[yy * OVOS_L + xx];
        x[i * 48 + j] = v;
        soma += v;
      }
    }
    float media = soma / 2304.0f, dp = 0;
    for (int i = 0; i < 2304; i++) dp += (x[i] - media) * (x[i] - media);
    dp = sqrtf(dp / 2303.0f);
    for (int i = 0; i < 2304; i++) x[i] = (x[i] - media) / (dp + 4.0f);
    r->c[k].nota = ovos_rede(p, x, a, b);
    if (r->c[k].nota >= 0.5f) r->ovos++;
  }
  OVOS_FREE(a); OVOS_FREE(b); OVOS_FREE(x);
  return 0;
}

static int ovos_analisar_cinza(const uint8_t *g, int w, int h, const OvosPesos *p, OvosResultado *r) {
  if (w == OVOS_L && h == OVOS_A) return ovos_analisar_539(g, p, r);
  uint8_t *dst = (uint8_t *)OVOS_ALLOC(OVOS_L * OVOS_A);
  if (!dst) {
    memset(r, 0, sizeof(*r));
    r->erro = 1;
    return 1;
  }
  for (int y = 0; y < OVOS_A; y++) {
    float fy = (y + 0.5f) * h / OVOS_A - 0.5f;
    int y0 = (int)floorf(fy);
    float wy = fy - y0;
    int ya = y0 < 0 ? 0 : (y0 >= h ? h - 1 : y0), yb = y0 + 1 < 0 ? 0 : (y0 + 1 >= h ? h - 1 : y0 + 1);
    for (int x = 0; x < OVOS_L; x++) {
      float fx = (x + 0.5f) * w / OVOS_L - 0.5f;
      int x0 = (int)floorf(fx);
      float wx = fx - x0;
      int xa = x0 < 0 ? 0 : (x0 >= w ? w - 1 : x0), xb = x0 + 1 < 0 ? 0 : (x0 + 1 >= w ? w - 1 : x0 + 1);
      float v = (1 - wy) * ((1 - wx) * g[ya * w + xa] + wx * g[ya * w + xb]) + wy * ((1 - wx) * g[yb * w + xa] + wx * g[yb * w + xb]);
      dst[y * OVOS_L + x] = (uint8_t)(v + 0.5f);
    }
    if ((y & 15) == 0) OVOS_CEDER();
  }
  int res = ovos_analisar_539(dst, p, r);
  OVOS_FREE(dst);
  return res;
}
