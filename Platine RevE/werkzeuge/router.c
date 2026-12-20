// Einfacher 2-Lagen-Rasterrouter (Dijkstra mit Richtungszustand), Raster 0,1 mm
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define NX 1081
#define NY 801
#define NL 2
#define NC (NX*NY)
#define G 0.05
typedef int16_t g_t;

static inline void put(g_t *a, g_t *b, int i, int net) {
    if (a[i] == 0) a[i] = (g_t)net;
    else if (a[i] != net) { if (b[i] == 0) b[i] = (g_t)net; else if (b[i] != net) b[i] = 32001; }
}
// Kapsel: alle Zellen mit Abstand <= r zur Strecke (x0,y0)-(x1,y1), Koordinaten in mm relativ zum Rasterursprung
void paint_seg(g_t *a, g_t *b, double x0, double y0, double x1, double y1, double r, int net) {
    double minx = fmin(x0, x1) - r, maxx = fmax(x0, x1) + r, miny = fmin(y0, y1) - r, maxy = fmax(y0, y1) + r;
    int ix0 = (int)floor(minx / G), ix1 = (int)ceil(maxx / G), iy0 = (int)floor(miny / G), iy1 = (int)ceil(maxy / G);
    if (ix0 < 0) ix0 = 0; if (iy0 < 0) iy0 = 0; if (ix1 >= NX) ix1 = NX - 1; if (iy1 >= NY) iy1 = NY - 1;
    double dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
    for (int y = iy0; y <= iy1; y++) for (int x = ix0; x <= ix1; x++) {
        double px = x * G, py = y * G, t = 0;
        if (l2 > 0) { t = ((px - x0) * dx + (py - y0) * dy) / l2; if (t < 0) t = 0; if (t > 1) t = 1; }
        double qx = x0 + t * dx - px, qy = y0 + t * dy - py;
        if (qx * qx + qy * qy <= r * r + 1e-9) put(a, b, y * NX + x, net);
    }
}
// Rechteck mit Aufweitung r (runde Ecken)
void paint_rect(g_t *a, g_t *b, double x0, double y0, double x1, double y1, double r, int net) {
    int ix0 = (int)floor((x0 - r) / G), ix1 = (int)ceil((x1 + r) / G), iy0 = (int)floor((y0 - r) / G), iy1 = (int)ceil((y1 + r) / G);
    if (ix0 < 0) ix0 = 0; if (iy0 < 0) iy0 = 0; if (ix1 >= NX) ix1 = NX - 1; if (iy1 >= NY) iy1 = NY - 1;
    for (int y = iy0; y <= iy1; y++) for (int x = ix0; x <= ix1; x++) {
        double px = x * G, py = y * G;
        double dx = px < x0 ? x0 - px : (px > x1 ? px - x1 : 0), dy = py < y0 ? y0 - py : (py > y1 ? py - y1 : 0);
        if (dx * dx + dy * dy <= r * r + 1e-9) put(a, b, y * NX + x, net);
    }
}

typedef struct { int32_t c; int32_t n; } hn;
static hn *heap; static int hsz, hcap;
static void hpush(int c, int n) {
    if (hsz == hcap) { hcap = hcap ? hcap * 2 : 1 << 16; heap = realloc(heap, hcap * sizeof(hn)); }
    int i = hsz++; while (i > 0) { int p = (i - 1) / 2; if (heap[p].c <= c) break; heap[i] = heap[p]; i = p; }
    heap[i].c = c; heap[i].n = n;
}
static hn hpop(void) {
    hn top = heap[0]; hn last = heap[--hsz]; int i = 0;
    for (;;) { int l = 2 * i + 1; if (l >= hsz) break; if (l + 1 < hsz && heap[l + 1].c < heap[l].c) l++;
        if (heap[l].c >= last.c) break; heap[i] = heap[l]; i = l; }
    heap[i] = last; return top;
}
static const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static int32_t *dist, *prev;

static inline int ok(const g_t *a, const g_t *b, int i, int net) { return a[i] == 0 || (a[i] == net && b[i] == 0); }

/* Gitter je Lage: pa/pb Pads (Leiterbahnabstand), ta/tb Leiterbahnen, pva/pvb, tva/tvb fuer Via-Mittelpunkte,
   vf: Via verboten. src/dst: Masken [NL*NC]. soft: fremde Leiterbahnen duerfen mit Strafe gekreuzt werden.
   Rueckgabe: Pfadlaenge (Zellen, vom Ziel zur Quelle) oder 0. path[i] = l*NC + y*NX + x */
int route(const g_t *pa, const g_t *pb, const g_t *ta, const g_t *tb,
          const g_t *pva, const g_t *pvb, const g_t *tva, const g_t *tvb, const uint8_t *vf,
          const uint8_t *src, const uint8_t *dst, int net, int soft,
          int viacost, int cost_l0, int cost_l1, int softcost, int32_t *path, int maxpath) {
    int NS = NL * NC * 9;
    if (!dist) { dist = malloc(NS * sizeof(int32_t)); prev = malloc(NS * sizeof(int32_t)); }
    for (int i = 0; i < NS; i++) dist[i] = 0x7fffffff;
    hsz = 0;
    for (int i = 0; i < NL * NC; i++) if (src[i]) { dist[i * 9 + 8] = 0; prev[i * 9 + 8] = -1; hpush(0, i * 9 + 8); }
    int goal = -1;
    while (hsz) {
        hn t = hpop(); int n = t.n, c = t.c;
        if (c > dist[n]) continue;
        int cell = n / 9, d = n % 9, l = cell / NC, i = cell % NC, y = i / NX, x = i % NX;
        if (dst[cell]) { goal = n; break; }
        int lc = l == 0 ? cost_l0 : cost_l1;
        for (int k = 0; k < 8; k++) {
            int tc = 0;
            if (d < 8) { int df = abs(k - d); if (df > 4) df = 8 - df; if (df == 4) continue; tc = df == 0 ? 0 : (df == 1 ? 4 : (df == 2 ? 14 : 40)); }
            int nx = x + DX[k], ny = y + DY[k];
            if (nx < 0 || ny < 0 || nx >= NX || ny >= NY) continue;
            int j = ny * NX + nx, cj = l * NC + j;
            if (!ok(pa + l * NC, pb + l * NC, j, net) && !dst[cj] && !src[cj]) continue;
            int extra = 0;
            if (!ok(ta + l * NC, tb + l * NC, j, net)) { if (!soft) continue; extra = softcost; }
            int nc = c + ((k & 1) ? 14 : 10) * lc / 10 + tc + extra, nn = cj * 9 + k;
            if (nc < dist[nn]) { dist[nn] = nc; prev[nn] = n; hpush(nc, nn); }
        }
        // Via
        if (!vf[i]) {
            int o = 1 - l, allowed = 1, extra = 0;
            for (int q = 0; q < NL && allowed; q++) {
                if (!ok(pva + q * NC, pvb + q * NC, i, net)) allowed = 0;
                else if (!ok(tva + q * NC, tvb + q * NC, i, net)) { if (soft) extra = softcost * 3; else allowed = 0; }
            }
            if (allowed && ok(pa + o * NC, pb + o * NC, i, net)) {
                if (!ok(ta + o * NC, tb + o * NC, i, net)) { if (soft) extra += softcost; else allowed = 0; }
                if (allowed) {
                    int nc = c + viacost + extra, nn = (o * NC + i) * 9 + 8;
                    if (nc < dist[nn]) { dist[nn] = nc; prev[nn] = n; hpush(nc, nn); }
                }
            }
        }
    }
    if (goal < 0) return 0;
    int len = 0;
    for (int n = goal; n >= 0 && len < maxpath; n = prev[n]) {
        int cell = n / 9;
        if (len == 0 || path[len - 1] != cell) path[len++] = cell;
    }
    return len;
}
