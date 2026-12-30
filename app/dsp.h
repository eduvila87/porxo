/* PORXO: el motor de so. Tot en float simple; les cordes, l'orgue i la caixa de ritmes es calculen, la resta son
 * gravacions en ADPCM. S'executa a la interrupcio d'audio; el panell hi parla per una cua (px_push). */
#include "samples.h"
#define PX_SR 44100.0f
#define CH 32                       /* mostres per volta de control */
#define NPRE 20
#define NV 46                       /* veus; les 8 primeres tenen memoria de corda */
#define NSTR 16
#define DLEN 1024
enum { P_BRUTA, P_TRENC, P_NETA, P_ACO, P_DOTZE, P_STEEL, P_STBRUT, P_DOBRO, P_VIOLI, P_ASPRE, P_PIZZ, P_BANJO, P_EBOW,
       P_RASG, P_OOH, P_AAH, P_PIANO, P_BAIX, P_ORGUE, P_BAT,
       P_BGT, P_BBX, P_BCO, P_BEL, P_BST, P_BBJ };                /* la guitarra i el baix de la banda */
enum { E_STR, E_SMP, E_ORG, E_DRM };
enum { K2_TO, K2_BEND, K2_ARC, K2_ATAC, K2_NAS };
typedef struct { uint8_t eng, nb, amp /*0 net amb EQ, 1 ampli directe, 2 EQ i ampli*/, k2; const smp_t *b; float damp, t60, pk, bright, pos,
                 vib, vr, glide, att, rel, off; uint8_t def[4]; } pre_t;
#define SM(x) N_##x
static const pre_t PRE[NPRE + 6] = {
 {E_STR,0,1,K2_TO,0,.18f,7,.17f,.75f,.13f,.12f,5.2f,.0005f,1,.0007f,0,{91,100,30,12}},
 {E_STR,0,1,K2_TO,0,.16f,6,.17f,.8f,.12f,.08f,5.2f,.0005f,1,.0007f,0,{46,100,20,20}},
 {E_STR,0,1,K2_TO,0,.20f,6,.28f,.7f,.15f,0,5,.0005f,1,.0007f,0,{10,100,17,45}},
 {E_SMP,SM(aco),0,K2_TO,B_aco,0,0,0,0,0,0,5,.0005f,1,.0009f,0,{0,100,0,16}},
 {E_SMP,SM(aco),0,K2_TO,B_aco,0,0,0,0,0,0,5,.0005f,1,.0009f,0,{0,100,0,22}},
 {E_STR,0,0,K2_BEND,0,.12f,11,.11f,.6f,.1f,.10f,4.6f,.00016f,.00009f,.0007f,0,{0,0,42,40}},
 {E_STR,0,1,K2_BEND,0,.12f,11,.12f,.7f,.1f,.12f,4.6f,.00016f,.00009f,.0007f,0,{69,0,58,35}},
 {E_STR,0,0,K2_BEND,0,.14f,3.2f,.08f,.95f,.08f,.12f,5.5f,.0009f,1,.0010f,0,{0,20,0,20}},
 {E_SMP,SM(vln),2,K2_ARC,B_vln,0,0,0,0,0,0,5,.0009f,.003f,.0007f,0,{34,35,17,42}},
 {E_SMP,SM(vln),2,K2_ARC,B_vln,0,0,0,0,0,0,5,.0007f,.004f,.0008f,0,{49,60,17,30}},
 {E_STR,0,0,K2_TO,0,.3f,1,.17f,.5f,.2f,0,5,.0005f,1,.0007f,0,{0,100,0,30}},   /* (pizzicato: retirat) */
 {E_SMP,SM(bjo),0,K2_TO,B_bjo,0,0,0,0,0,0,5,.002f,1,.0030f,0,{0,100,0,12}},
 {E_STR,0,0,K2_TO,0,.2f,6,.09f,.3f,.07f,.04f,.7f,.0004f,1,.0002f,0,{0,100,33,50}},
 {E_SMP,SM(bjo),0,K2_TO,B_bjo,0,0,0,0,0,0,5,.002f,1,.0006f,0,{0,100,0,30}},
 {E_SMP,SM(ooh),0,K2_ATAC,B_ooh,0,0,0,0,0,0,4.7f,.0009f,.0004f,.00016f,-5.553f,{0,40,0,75}},
 {E_SMP,SM(aah),0,K2_ATAC,B_aah,0,0,0,0,0,0,4.9f,.0009f,.0004f,.00016f,-5.553f,{0,40,0,75}},
 {E_SMP,SM(pno),0,K2_TO,B_pno,0,0,0,0,0,0,5,.0005f,1,.0006f,0,{0,100,0,20}},
 {E_SMP,SM(bas),0,K2_TO,B_bas,0,0,0,0,0,0,5,.0005f,1,.0016f,-5.553f,{0,100,0,8}},
 {E_ORG,0,0,K2_NAS,0,0,0,0,0,0,.11f,6.6f,.001f,.02f,.004f,0,{0,40,0,30}},
 {E_DRM,0,0,K2_TO,0,0,0,0,0,0,0,5,.001f,1,.001f,0,{10,100,0,16}},
 {E_SMP,SM(aco),0,K2_TO,B_aco,0,0,0,0,0,0,5,.0005f,1,.0014f,0,{0}},
 {E_SMP,SM(bas),0,K2_TO,B_bas,0,0,0,0,0,0,5,.0005f,1,.0020f,-5.553f,{0}},
 {E_SMP,SM(ooh),0,K2_TO,B_ooh,0,0,0,0,0,0,5,.0009f,.0002f,.0002f,-5.553f,{0}},
 {E_STR,0,1,K2_TO,0,.18f,6,.17f,.7f,.13f,0,5,.0006f,1,.0009f,0,{0}},
 {E_STR,0,0,K2_TO,0,.12f,10,.11f,.6f,.1f,.09f,4.7f,.00016f,.00007f,.0004f,0,{0}},
 {E_SMP,SM(bjo),0,K2_TO,B_bjo,0,0,0,0,0,0,5,.002f,1,.0016f,0,{0}}};
/* EQ de cada preset: tipus (0 baixos, 1 aguts, 2 pic, 3 res), Hz, Q, dB */
typedef struct { uint8_t t; float f, q, db; } eq_t;
static const eq_t EQ[NPRE][4] = {
 {{3}},{{3}},{{3}},
 {{2,230,1,-2},{2,110,1.4f,3},{2,4200,.8f,5},{1,75,.7f,0}}, {{2,250,1,-4},{2,2500,1,2},{2,5000,.8f,6},{1,120,.7f,0}},
 {{0,3400,.7f,0},{1,120,.7f,0},{2,1500,.8f,2},{2,300,1,-2}}, {{3}},
 {{2,380,3,8},{2,950,2.5f,8},{2,2100,2,6},{1,170,.7f,0}},
 {{1,200,.7f,0},{2,1300,1,2},{2,400,1,-1},{0,7000,.7f,0}}, {{1,220,.7f,0},{2,1400,1,3},{2,400,1,-2},{0,6500,.7f,0}},
 {{1,120,.7f,0},{3},{3},{3}}, {{1,130,.7f,0},{2,3000,.8f,3},{2,700,1,1},{2,250,1,-1.5f}},
 {{1,150,.7f,0},{2,640,2,7},{2,1300,2,6},{2,2500,1.5f,7}}, {{1,110,.7f,0},{2,330,1,2},{2,1700,.8f,-2.5f},{0,6500,.7f,0}},
 {{1,140,.7f,0},{2,320,1,-1.5f},{2,2600,.9f,1},{0,7000,.7f,0}}, {{1,140,.7f,0},{2,320,1,-1.5f},{2,2600,.9f,2.5f},{0,7000,.7f,0}},
 {{1,90,.7f,0},{2,2200,.9f,3},{2,260,1,-3},{0,6000,.7f,0}}, {{1,30,.7f,0},{2,115,.9f,2.5f},{2,950,.9f,4},{0,5200,.7f,0}},
 {{1,150,.7f,0},{2,1900,.8f,4},{2,350,1,-1},{0,5200,.7f,0}}, {{3},{3},{3},{3}}};
#include "calib.h"                  /* CAL[NPRE][5]: guany de cada preset amb BRUT a 0, 25, 50, 75 i 100 (calib.c) */

static uint32_t rs = 12345;
static inline float rnd(void) { rs = rs * 1664525u + 1013904223u; return (float)(int32_t)rs * 4.6566129e-10f; }
static inline float sat(float x) { x = fm_clampf(x, -3, 3); return x * (27 + x * x) / (27 + 9 * x * x); }
/* sortida: neta fins a .7 i un genoll suau fins a 1 (els MP3 de prova no saturaven aqui) */
static inline float lim(float x) { float a = fm_fabsf(x), t; if (a <= .7f) return x; t = (a - .7f) * 3.3333333f; a = .7f + .3f * t / (1 + t); return x < 0 ? -a : a; }
static inline float hzs(float m) { return 440.0f / PX_SR * fm_exp2f((m - 69) * .083333333f); }   /* cicles per mostra */
typedef struct { float b0, b1, b2, a1, a2, z1, z2; } bq_t;
static inline float bq(bq_t *q, float x) { float y = q->b0 * x + q->z1; q->z1 = q->b1 * x - q->a1 * y + q->z2; q->z2 = q->b2 * x - q->a2 * y; return y; }
static void bqset(bq_t *q, int t, float f, float Q, float db)
{
    float w, c, s, al, A, a0;
    if (t == 3) { q->b0 = 1; q->b1 = q->b2 = q->a1 = q->a2 = 0; return; }
    w = FM_TWO_PI * f / PX_SR; c = fm_cosf(w); s = fm_sinf(w); al = s / (2 * Q); A = fm_exp2f(db * .0830482f);
    if (t == 2) { a0 = 1 + al / A; q->b0 = (1 + al * A) / a0; q->b1 = -2 * c / a0; q->b2 = (1 - al * A) / a0; q->a1 = q->b1; q->a2 = (1 - al / A) / a0; return; }
    a0 = 1 + al; q->b1 = (t ? -(1 + c) : 1 - c) / a0; q->b0 = q->b2 = (t ? 1 + c : 1 - c) / 2 / a0; q->a1 = -2 * c / a0; q->a2 = (1 - al) / a0;
}

/* ---------------------------------------------------------------- veus --- */
typedef struct {
    uint8_t on, p, drone, amb;      /* amb: la nota es del rasguejat o del cor (moltes veus, una tecla) */
    int8_t key;                     /* la nota que l'ha engegat */
    uint8_t held;
    int32_t wait;                   /* mostres abans de comencar */
    uint32_t born;
    float m, mt, gl, det, v, g, gt, att, rel, dec, ph, age;
    const smp_t *s; int32_t i; float fr; int32_t pred, idx; float h[4];
    int32_t w; float lp, D, env, scr, clk, op0, op1;
    uint8_t ly; float k2;           /* capa (0 en directe) i la roda 2 de quan ha nascut */
    float wd, wr, wp, bow, fine, pm;   /* pm: on anira la nota al cap de mig segon (el pedal) */          /* gest: fine, el desafinat de la corda buida; deriva d'afinacio (semitons, Hz, fase) i rascada d'entrada */
} voice_t;
static voice_t V[NV];
static float strbuf[NSTR][DLEN] PLAT_POOL, tmpa[DLEN] PLAT_POOL, tmpb[DLEN] PLAT_POOL;
static int16_t echo[16384] PLAT_POOL;
static float rv0[1423] PLAT_POOL, rv1[1811] PLAT_POOL, rv2[2333] PLAT_POOL, rv3[3163] PLAT_POOL;
static uint32_t births; static uint8_t cly;   /* la capa que toca ara */
#define VL(i) (V[i].on && V[i].ly == cly)
/* estat que fixa el panell */
static struct { uint8_t pre, k[4], groove, play, arp, vib; int8_t key; uint8_t bpm, dk[4], gest, banda, roda; } st = {0, {91,100,30,12}, 0, 0, 0, 1, 7, 84, {10,100,0,16}, 1, 0, 0};
static volatile uint8_t part, part_want;           /* 0 estrofa, 1 tornada: la que sona i la que hem demanat */
/* play: 0 parat, 1 sona, 2 fa el final al compas que ve */
static volatile uint8_t st_newpre = 1;
static volatile float vu[4], px_level, dr_level;
static volatile uint32_t beat_now;

#include "steps.h"                  /* la taula de passos exacta amb que s'han codificat */
static const int8_t STIX[8] = {-1,-1,-1,-1,2,4,6,8};
static inline float adp(int32_t *pred, int32_t *idx, uint32_t c)
{
    int32_t s = PSTEP[*idx], q = s >> 3, p = *pred;
    if (c & 4u) q += s;
    if (c & 2u) q += s >> 1;
    if (c & 1u) q += s >> 2;
    p = clamp(c & 8u ? p - q : p + q, -32768, 32767);
    *idx = clamp(*idx + STIX[c & 7u], 0, 88); *pred = p;
    return (float)p;
}
static inline int smp_next(voice_t *x)   /* una mostra mes a l'historial; 0 = s'ha acabat */
{
    const smp_t *s = x->s;
    if (x->i >= s->n) {
        if (s->ls < 0) return 0;
        x->i = s->ls; x->pred = s->lp.pred; x->idx = s->lp.idx;
    }
    x->h[0] = x->h[1]; x->h[1] = x->h[2]; x->h[2] = x->h[3];
    x->h[3] = adp(&x->pred, &x->idx, (uint32_t)(s->d[x->i >> 1] >> ((x->i & 1) * 4)) & 15u);
    x->i++;
    return 1;
}
static const smp_t *nearest(const pre_t *q, float m, int step)
{
    int i, k = 0; float b = 999;
    for (i = 0; i < q->nb; i++) { float d = fm_fabsf(q->b[i].m - m); if (d < b) { b = d; k = i; } }
    if (step) { int k2 = k + (m > q->b[k].m ? 1 : -1); if (k2 >= 0 && k2 < q->nb && fm_fabsf(q->b[k2].m - m) < 5.0f) k = k2; }
    return &q->b[k];
}
static voice_t *freev(int str)
{
    int a = str ? 0 : NSTR, b = str ? NSTR : NV, i; voice_t *best = 0;
    for (i = a; i < b; i++) if (!V[i].on) return &V[i];
    for (i = a; i < b; i++) if (V[i].gt == 0 && (!best || V[i].g < best->g)) best = &V[i];
    if (!best) for (i = a; i < b; i++) if (!best || V[i].born < best->born) best = &V[i];
    return best;
}
static void pluck(voice_t *x, float *d, float m, float vel, float bright, float pos)
{
    float l = 0, mean = 0, pw = 0; int n, i, p;
    if (m < 30.5f) m = 30.5f;
    n = (int)(1.0f / hzs(m));
    for (i = 0; i < n; i++) { l += (rnd() - l) * bright; tmpa[i] = l; mean += l; }
    mean /= (float)n; p = (int)(pos * (float)n); if (p < 1) p = 1;
    for (i = 0; i < n; i++) { float o = tmpa[i] - tmpa[i >= p ? i - p : i - p + n]; tmpb[i] = o; pw += o * o; }
    pw = vel * .25f / fm_sqrtf(pw / (float)n + 1e-9f);
    for (i = 0; i < DLEN; i++) d[i] = 0;
    for (i = 0; i < n; i++) d[(uint32_t)(x->w - n + i) & (DLEN - 1)] = tmpb[i] * pw;
    x->lp = 0;
}
static voice_t *start1(int p, int key, float m, float vel, int d, float wait)
{
    const pre_t *q = &PRE[p]; voice_t *x = freev(q->eng == E_STR); int32_t w = x->w; float k2 = (float)st.k[1] * .01f;
    memset(x, 0, sizeof *x);
    x->w = w; x->on = 1; x->p = (uint8_t)p; x->key = (int8_t)key; x->held = 1; x->ly = cly; x->k2 = k2; x->born = ++births; x->wait = (int32_t)(wait * PX_SR);
    x->m = x->mt = m; x->gl = q->glide; x->v = vel; x->gt = 1; x->g = q->att >= 1 ? 1 : 0; x->att = q->att; x->rel = q->rel; x->dec = 1;
    if (q->eng == E_STR) {
        if (q->k2 == K2_BEND && k2 > .01f) x->m = m - 3.0f * k2;
        pluck(x, strbuf[x - V], x->m, p == P_EBOW ? .05f : vel, q->bright * (.6f + .4f * vel), q->pos);
    } else if (q->eng == E_SMP) {
        int e = 0; x->s = nearest(q, m, d && (p == P_OOH || p == P_AAH));
        if (p == P_PIANO) { x->det = d ? .075f : -.06f; x->v *= .7f; }
        if (p == P_OOH || p == P_AAH) { x->det = (d ? .07f : -.06f) + rnd() * .03f; x->v *= d ? .55f : .65f; x->att = .00012f * fm_exp2f(k2 * 4.3f); e = d ? 2 : 0; }
        if (p == P_ACO || p == P_RASG || p == P_BGT) x->det = rnd() * .025f;
        if ((p == P_BAIX || p == P_BBX) && st.gest && rnd() > .1f) { const smp_t *a = nearest(q, m, 1); if (fm_fabsf(a->m - m) < 3.6f) x->s = a; }   /* dues preses diferents de la mateixa nota */
        if (p == P_DOTZE) { x->det = d ? (m < 60 ? 12.06f : .08f) : -.03f; if (d) { x->v *= .6f; x->s = nearest(q, m + x->det, 0); } }
        if (p == P_VIOLI || p == P_ASPRE) { x->att = .0008f * fm_exp2f(k2 * 4.3f); e = p == P_ASPRE || k2 > .7f ? 2 : 1; }
        x->i = x->s->e[e].at; x->pred = x->s->e[e].pred; x->idx = x->s->e[e].idx;
        for (e = 0; e < 3; e++) smp_next(x);
    } else { x->clk = 1; x->op1 = .25f; }
    return x;
}
static volatile uint8_t phr_on; static void phr_stop(void);
static uint8_t live_n; static float live_t;       /* l'ultima nota que has tocat i fa quant */
static uint8_t heldn[16]; static int nheld;       /* tecles premudes, per al roll i el lligat */
static inline int trashy(int p) { return st.gest && p != P_BAT; }
/* quanta brutor porta cada instrument de serie (TRASH a 0), i el guany que iguala el volum amb el gest posat */
/* la banda: l'acord que sona ara (graus en semitons des del to) i el que ve */
static volatile uint8_t ch_on, ch_r, ch_m, ch_q, ch_nr, ch_nq;   /* q: 0 major, 1 menor, 2 menor 7, 3 amb segona */
static void ch_set(int v) { ch_r = v & 15; ch_q = (uint8_t)(v >> 4); ch_m = ch_q == 1 || ch_q == 2; }
static int deg(int m) { int g = (m - st.key) % 12; return g < 0 ? g + 12 : g; }
/* notes de l'acord: amb la banda, el que sona; sense, el que li toca a la nota dins del to */
static int inch(int m) { int z = deg(m - ch_r); return z == 0 || z == 7 || z == (ch_m ? 3 : 4) || (ch_q == 2 && z == 10) || (ch_q == 3 && z == 2); }
static int above(int m, int lo) { int i; for (i = lo; i < 12; i++) if (inch(m + i)) return i; return 12; }
static int below(int m, int lo) { int i; for (i = lo; i < 12; i++) if (inch(m - i)) return i; return 12; }
static int chroot(int m, int *th)                /* la fonamental de l'acord que ha de fer la tecla m */
{
    static const uint8_t MN[12] = {0,0,1,0,1,0,0,0,0,1,0,1}; int z = deg(m), r = m;
    if (ch_on) { while (deg(r) != ch_r) r--; *th = ch_m ? 3 : 4; return r; }
    if (z == 11) { *th = 4; return m - 4; }
    *th = MN[z] ? 3 : 4; return m;
}
static const float TRB[NPRE] = {.15f,.28f,.16f,.14f,.16f,.22f,.25f,.16f,.18f,.25f,.16f,.16f,.35f,.18f,.3f,.3f,.38f,.14f,.28f,0};
#include "gestg.h"
#define BGG .38f
#define BEG .10f
#define BSG 1.0f
#define BCG .155f
#define BJG .95f
#define BXG .30f

/* bateria amb els dits i caixa de ritmes */
typedef struct { const smp_t *s; int32_t i, pred, idx; float fr, a, b, g, r, inc; int8_t n; } dv_t;
static dv_t DV[12];
static float kt = 9, stt = 9, ht = 9, kv, sv, hv, nsl;
static bq_t shq;
static const float DG[14] = {.95f,.8f,.5f,.6f,.42f,.42f,.5f,.8f,.95f,.75f,.55f,.3f,.45f,.4f};
static void hit(int n, float v, float tune)
{
    int i, j = 0; dv_t *x;
    if (n == 14) { kt = 0; kv = v; return; }
    if (n == 15) { stt = 0; sv = v; return; }
    if (n == 16) { ht = 0; hv = v; return; }
    for (i = 0; i < 12; i++) { if (!DV[i].s) j = i; else if ((n == 4 || n == 5 || n == 12) && DV[i].n == 5) DV[i].r = .003f; }
    x = &DV[j]; memset(x, 0, sizeof *x); x->s = &B_drm[n]; x->n = (int8_t)n; x->g = v * DG[n]; x->inc = .5f * tune;
    x->pred = x->s->e[0].pred; x->idx = x->s->e[0].idx;
}
static const uint8_t PADS[NKEYS] = {0,7,1,7,2,3,16,4,16,5,16,6,7,8,15,9,14,10,11,16,12,16,13,14,16,15,0};

/* una tecla, un gest: el de cada instrument */
static void choke(int p, float rel) { int i; for (i = 0; i < NV; i++) if (VL(i) && V[i].p == p) { V[i].gt = 0; V[i].rel = rel; } }
static voice_t *gv(int p, int key, float m, float vel, int d, float w, float det, float noise) { voice_t *y = start1(p, key, m, vel, d, w); det *= rnd(); y->m += det; y->mt = m + det; y->bow = noise; y->amb = 1; return y; }
static void rasca(int p, int m, float vel, int root, int t3, int n, float gap, float det, float noise)   /* acord obert, amunt o avall */
{
    int i, up = rnd() > .4f, th = 12 + t3; const int of[5] = {0,7,12,th,19}; float w = 0;
    for (i = 0; i < n; i++) { int j = up ? n - 1 - i : i; float v = vel * (.72f + .2f * fm_fabsf(rnd()) + (j == 0 ? .12f : 0));
        gv(p, m, (float)(root + of[j]), v, 0, w, det, noise); if (p == P_DOTZE) gv(p, m, (float)(root + of[j]), v, 1, w + .009f, det, 0); w += gap * (.75f + .5f * fm_fabsf(rnd())); }
}
static float walk_t;                       /* temps des de l'ultima nota del baix */
static void baixn(int key, int m, float vel, int slide)
{
    voice_t *y; choke(P_BAIX, .0022f); y = gv(P_BAIX, key, (float)m, vel, 0, 0, .05f, slide ? .22f : .12f); if (slide) { y->m -= .7f + .5f * rnd(); y->gl = .0010f; } walk_t = 0;
}
static int gesture(int p, int m, float vel)
{
    int lt = !ch_on && deg(m) == 11, th, root = chroot(m, &th), i; voice_t *y; float s16 = 15.0f / (float)st.bpm;
    while (root > 52) root -= 12;
    switch (p) {
    case P_TRENC: if (m >= 65) { choke(p, .002f); y = gv(p, m, (float)m, vel, 0, 0, .05f, .12f); y->m -= .8f; y->gl = .0006f; y->wd = .07f; y->wr = .8f; return 1; }
        choke(p, .002f); rasca(p, m, vel, root, th, 4, .075f, .07f, .10f); return 1;                       /* acord trencat, nota a nota */
    case P_NETA: if (m >= 65) { choke(p, .0012f); gv(p, m, (float)m, vel, 0, 0, .03f, .05f); gv(p, m, (float)(m - (ch_on ? below(m, 3) : deg(m - 4) == 1 || deg(m - 4) == 3 || deg(m - 4) == 6 || deg(m - 4) == 8 || deg(m - 4) == 10 ? 3 : 4)), vel * .55f, 0, .018f, .05f, 0); return 1; }
        choke(p, .0012f); rasca(p, m, vel, root, th, 4, .034f, .04f, .06f); return 1;
    case P_ACO: if (m >= 65) return 0;
        choke(p, .003f); rasca(p, m, vel, root, th, 5, .019f, .05f, fm_fabsf(rnd()) > .7f ? .9f : .3f); return 1;   /* de tant en tant, trasteja */
    case P_DOTZE: if (m >= 65) return 0; choke(p, .003f); rasca(p, m, vel, root, th, 4, .045f, .06f, .2f); return 1;
    case P_STEEL: case P_STBRUT:                                         /* el pedal: la segona veu arriba tard a l'acord */
        for (i = 0; i < NSTR; i++) if (VL(i) && V[i].p == p && V[i].amb) V[i].gt = 0;
        y = start1(p, m, (float)m, vel, 0, 0); y->wd = .06f; y->wr = 4.4f;
        i = ch_on ? above(m, p == P_STEEL ? 3 : 5) : p == P_STEEL ? (lt ? 3 : th) : 7 + lt; y = gv(p, m, (float)(m + i - 2), vel * .7f, 0, .03f, .04f, .02f); y->pm = (float)(m + i); y->gl = .00022f; y->wd = .07f; y->wr = 4.9f; return 1;
    case P_DOBRO: choke(p, .002f); y = gv(p, m, (float)m, vel, 0, 0, .04f, .22f); y->m = (float)m - 2 - rnd() * .6f; y->gl = .0007f; y->wd = .11f; y->wr = 5.4f;
        gv(p, m, (float)(m - 12 < 43 ? m + 7 + lt : m - 5 + lt), vel * .35f, 0, .012f, .06f, 0); return 1;
    case P_PIZZ: gv(p, m, (float)m, vel, 0, 0, .06f, .4f); gv(p, m, (float)m, vel * .7f, 0, .018f + .035f * fm_fabsf(rnd()), .16f, .3f); return 1;   /* dos que no van a l'hora */
    case P_BANJO: { int g = 60 + st.key; while (g > m + 14) g -= 12; const int n[4] = {m, ch_on ? m + above(m, 3) : g, m - (ch_on ? below(m, 3) : lt ? 4 : 5), ch_on ? m + above(m, 3) : g};                /* rodet a semicorxeres: nota, bordo, sota, bordo */
        choke(p, .002f); for (i = 0; i < 4; i++) { y = gv(p, m, (float)n[i], vel * (i == 0 ? 1 : i == 2 ? .7f : .55f), 0, (float)i * s16, i & 1 ? .02f : .04f, .25f); if (i & 1) { y->m -= .16f; y->mt = y->m; } } return 1; }
    case P_EBOW: choke(p, .0002f); y = gv(p, m, (float)m, vel, 0, 0, .04f, 0); y->wd = .12f; y->wr = .35f; y = gv(p, m, (float)(m + lt) + 7.05f, vel * .7f, 0, .5f, .05f, 0); y->wd = .15f; y->wr = .27f; return 1;
    case P_RASG: { int k, key = m; float w = 0; choke(p, .004f); while (m > 60) { m -= 12; root -= 12; } while (root > 60) { root -= 12; } (void)k; for (i = 0; i < 5; i++) { const int of[5] = {0,7,12,12 + th,19}; int j = (births & 1u) ? 4 - i : i; if (fm_fabsf(rnd()) < .12f) continue; gv(p, key, (float)(root + of[j]), vel * (.7f + .3f * fm_fabsf(rnd())), 0, w, j == 4 ? .15f : .05f, .35f); w += .012f + .012f * fm_fabsf(rnd()); } return 1; }
    case P_PIANO: { int dead = fm_fabsf(rnd()) < .13f; for (i = 0; i < 2; i++) { y = gv(p, m, (float)m, vel * (dead ? .5f : 1), i, 0, .07f, .8f); if (dead) y->dec = .55f; }   /* tecles mortes i martells */
        if (m < 60) gv(p, m, (float)m - 12 + .08f, vel * .6f, 0, .012f, .1f, 0); return 1; }
    case P_BAIX: baixn(m, m, vel, 1); return 1;
    case P_ORGUE: choke(p, .003f); if (m < 65) { const int of[3] = {0, th, 7}; int m0 = m; m = root; while (m < m0 - 7) m += 12; for (i = 0; i < 3; i++) { y = gv(p, m0, (float)(m + of[i]), vel, 0, .004f * (float)i, .04f, 0); y->m -= .25f; y->mt = (float)(m + of[i]); y->gl = .0011f; y->wd = .05f; y->wr = .8f; } }
        else { y = gv(p, m, (float)m, vel, 0, 0, .03f, 0); y->m -= .35f; y->gl = .0009f; y->mt = (float)m; gv(p, m, (float)m + 12.06f, vel * .4f, 0, 0, .03f, 0); } return 1;
    default: return 0;
    }
}
static void note_on(int p, int m, float vel)
{
    int i; const pre_t *q = &PRE[p];
    if (q->eng == E_DRM) {
        int k = m - 53; k = ((k % NKEYS) + NKEYS) % NKEYS;
        hit(PADS[k], vel, k == 1 ? .8f : k == 3 ? 1.0f : k == 12 ? 1.25f : 1); return;
    }
    if (st.gest && !phr_on && !st.arp && p == P_BRUTA) {
        /* a sota del mi central-i-escaig, una tecla es un acord rascat; a dalt, un solo que s'acobla */
        if (m < 65 && nheld <= 1) {
            static uint8_t up; int t3, root = chroot(m, &t3); const int8_t of[4] = {0,7,12,(int8_t)(12 + t3)}; float w = 0;
            while (root > 52) root -= 12;
            for (i = 0; i < NSTR; i++) if (VL(i) && V[i].p == p) { V[i].gt = 0; V[i].rel = .003f; }
            up = (uint8_t)(rnd() > .35f);
            for (i = 0; i < 4; i++) {
                int j = up ? 3 - i : i; voice_t *y;
                if (j == 3 && rnd() > .55f) continue;                     /* de vegades la tercera no hi es */
                y = start1(p, m, (float)(root + of[j]), vel * (j == 3 ? .5f : .82f + .16f * rnd()), 0, w); y->amb = 1; w += .011f + .012f * fm_fabsf(rnd());
                y->m += .10f + .12f * fm_fabsf(rnd()); y->mt += .05f * rnd(); y->gl = .0009f; y->bow = .10f;   /* l'atac puja una mica i baixa */
            }
            return;
        }
        for (i = 0; i < NSTR; i++) if (VL(i) && V[i].p == p && !V[i].amb && V[i].gt > 0 && V[i].age > .12f && fm_fabsf(V[i].mt - (float)m) <= 2.1f) { V[i].mt = (float)m; V[i].key = (int8_t)m; V[i].gl = .0006f; return; }
        for (i = 0; i < NSTR; i++) if (VL(i) && V[i].p == p && !V[i].amb) { V[i].gt = 0; V[i].rel = .003f; }
        { voice_t *y = start1(p, m, (float)m, vel, 0, 0); if (rnd() > -.2f) { y->m -= .7f + .5f * rnd(); y->gl = .0007f; } y->bow = .14f; y->wd = .05f; y->wr = .7f; }
        return;
    }
    if (st.gest && !phr_on && !st.arp && p == P_ASPRE) {
        int o = ch_on ? m - below(m, 4) : m >= 78 ? 76 : m >= 71 ? 69 : m >= 64 ? 62 : 55, have = 0; voice_t *y;
        for (i = NSTR; i < NV; i++) if (VL(i) && V[i].p == p) { if (V[i].drone && V[i].gt > 0) { if (V[i].m == (float)o + V[i].fine && nheld <= 1 + 8) have = 1; else V[i].gt = 0; } else if (nheld <= 1 || V[i].gt == 0) { V[i].gt = 0; V[i].rel = .0016f; } }
        y = start1(p, m, (float)m, vel * (.9f + .1f * rnd()), 0, 0);
        y->m -= .55f + .45f * fm_fabsf(rnd()); y->gl = .0006f + .0005f * fm_fabsf(rnd()); y->mt += .06f * rnd(); y->bow = .9f; y->wd = .06f; y->wr = 4.6f + rnd() * .5f; y->wp = fm_fabsf(rnd());
        if (!have && m - o >= 2) { y = start1(p, -1, (float)o, .42f * vel, 0, .02f); y->drone = 1; y->fine = -.07f + .04f * rnd(); y->m = y->mt = (float)o + y->fine; y->bow = .5f; }
        return;
    }
    if (st.gest && !phr_on && !st.arp && nheld <= 1 && gesture(p, m, vel)) return;
    if (p == P_VIOLI) {               /* una sola melodia: lligada si encara hi ha una tecla */
        voice_t *o = 0;
        for (i = NSTR; i < NV; i++) if (VL(i) && V[i].p == p && V[i].gt > 0 && !V[i].drone) o = &V[i];
        if (o && fm_fabsf(o->mt - (float)m) <= 3.6f) { o->mt = (float)m; o->gl = .0022f; o->key = (int8_t)m; o->g *= .8f; return; }
        for (i = NSTR; i < NV; i++) if (VL(i) && V[i].p == p) V[i].gt = 0;
    }
    if (p == P_STEEL || p == P_STBRUT || p == P_BRUTA) {
        voice_t *o = 0; int held = 0;
        for (i = 0; i < NSTR; i++) if (VL(i) && V[i].p == p && V[i].gt > 0 && !V[i].amb) { held++; if (V[i].age > .14f && fm_fabsf(V[i].mt - (float)m) <= 2.1f && V[i].key != m && (!o || fm_fabsf(V[i].mt - (float)m) < fm_fabsf(o->mt - (float)m))) o = &V[i]; }
        if (o && (p != P_BRUTA || held == 1)) { o->mt = (float)m; o->key = (int8_t)m; o->gl = p == P_BRUTA ? .0005f : .00016f; return; }
    }
    if (p == P_OOH || p == P_AAH) {   /* una tecla, tot el cor: la melodia i tres veus de l'acord que li toca al to */
        static const uint8_t CHT[12][3] = {{0,4,7},{9,1,4},{7,11,2},{3,7,10},{0,4,7},{5,9,0},{2,6,9},{0,4,7},{8,0,3},{5,9,0},{10,2,5},{7,11,2}};
        const uint8_t bt[3] = {ch_r, (uint8_t)((ch_r + (ch_m ? 3 : 4)) % 12), (uint8_t)((ch_r + 7) % 12)}, *t = ch_on && !phr_on ? bt : CHT[deg(m)]; int n[4], x = m - 1, k, b; n[0] = m;
        for (i = 0; i < NV; i++) if (VL(i) && V[i].p == p) V[i].gt = 0;
        for (k = 1; k < 3; k++) { for (;; x--) { int z = deg(x); if (z == t[0] || z == t[1] || z == t[2]) break; } n[k] = x--; }
        b = 36 + (t[0] + st.key) % 12; while (b + 12 <= n[2] - 3 && b < 43) b += 12; while (b >= n[2]) b -= 12; n[3] = b;
        for (k = 0; k < 4; k++) {
            float dl = (float)k * .024f + fm_fabsf(rnd()) * .04f; voice_t *y = start1(p, m, (float)n[k], vel * (k == 0 ? 1 : k == 3 ? .95f : .72f), 0, dl);
            if (k < 3) y->m -= .5f + .4f * fm_fabsf(rnd());
            if (!st.gest || phr_on) start1(p, m, y->mt, vel * (k == 0 ? 1 : k == 3 ? .95f : .72f), 1, dl)->m = y->m;
            else {                    /* gent del poble: cadascu entra quan li sembla i afina com pot */
                voice_t *z = start1(p, m, y->mt, vel * (k == 0 ? .95f : .75f), 1, dl + .05f + .13f * fm_fabsf(rnd())); int bad = k == 1 + (int)(births % 3u);
                z->m -= .8f + .9f * fm_fabsf(rnd()); z->gl = .00035f + .0004f * fm_fabsf(rnd()); z->mt += bad ? -.32f : .13f * rnd(); y->mt += .11f * rnd();
                z->wd = .16f; z->wr = .5f + .4f * fm_fabsf(rnd()); z->wp = fm_fabsf(rnd()); y->wd = .07f; y->wr = 5.1f + .5f * rnd(); y->wp = fm_fabsf(rnd()); z->rel = .00007f + .0002f * fm_fabsf(rnd()); y->rel = .00012f + .0002f * fm_fabsf(rnd());
            }
        }
        return;
    }
    if (p == P_RASG) {                /* una tecla, un acord del to */
        static const uint8_t MN[12] = {0,0,1,0,1,0,0,0,0,1,0,1}; int mi = MN[deg(m)]; const int8_t of[5] = {0,7,12,(int8_t)(mi ? 15 : 16),19};
        while (m > 60) m -= 12;
        for (i = 0; i < NV; i++) if (VL(i) && V[i].p == p) { V[i].gt = 0; V[i].rel = .004f; }
        for (i = 0; i < 5; i++) start1(p, m, (float)(m + of[i]), vel * (.85f + .04f * (float)i), 0, (float)i * .017f);
        return;
    }
    for (i = 0; i < NV; i++) if (VL(i) && V[i].p == p && V[i].key == m && !V[i].drone) { V[i].gt = 0; V[i].rel = .004f; }
    { voice_t *y = start1(p, m, (float)m, vel, 0, 0); if (trashy(p) && !phr_on) {
        if (p == P_VIOLI) { y->m -= .35f + .3f * fm_fabsf(rnd()); y->gl = .0009f; y->bow = .45f; y->wd = .07f; y->wr = 5.0f; } else { y->m += .035f * rnd(); y->mt = y->m; y->bow = .15f; } } }
    if (p == P_DOTZE || p == P_PIANO) start1(p, m, (float)m, vel, 1, p == P_DOTZE ? .008f : 0);
    if (p == P_VIOLI) { int o = m >= 76 ? 69 : m >= 66 ? 62 : 55; if (m - o >= 3) start1(p, -1, (float)o, .3f * vel, 0, 0)->drone = 1; }
}
static int ped_back(int m)                        /* la tecla d'on venia el pedal: encara premuda i sense veu propia */
{
    int i, j; for (i = nheld - 1; i >= 0; i--) { int k = heldn[i], own = 0; if (k == m || k > m + 2 || k < m - 2) continue; for (j = 0; j < NSTR; j++) if (VL(j) && V[j].gt > 0 && V[j].key == k) own = 1; if (!own) return k; }
    return -1;
}
static void note_off(int m)
{
    int i, back = -1;
    for (i = 0; i < nheld; i++) if (heldn[i] == m) { for (; i + 1 < nheld; i++) heldn[i] = heldn[i + 1]; nheld--; break; }
    if (nheld) back = heldn[nheld - 1];
    for (i = 0; i < NV; i++) {
        if (!VL(i) || V[i].gt == 0) continue;
        if (V[i].p == P_VIOLI) {
            if (V[i].drone) { if (!nheld) V[i].gt = 0; continue; }
            if (V[i].key == m) { if (back >= 0 && fm_fabsf((float)(back - m)) <= 3.6f) { V[i].mt = (float)back; V[i].key = (int8_t)back; V[i].gl = .0022f; } else V[i].gt = 0; }
        } else if (V[i].p == P_ASPRE && V[i].drone) { if (!nheld) V[i].gt = 0;
        } else if (V[i].key == m && !V[i].amb && (V[i].p == P_STEEL || V[i].p == P_STBRUT || V[i].p == P_BRUTA) && ped_back(m) >= 0) {
            int b = ped_back(m); V[i].mt = (float)b; V[i].key = (int8_t)b;
        } else if ((V[i].p == P_RASG && V[i].key != -1) ? !nheld : V[i].key == m) V[i].gt = 0;
    }
}

/* ------------------------------------------------------ cua del panell --- */
static volatile uint32_t evq[64]; static volatile uint32_t evw, evr;
static void px_push(uint32_t on, uint32_t note, uint32_t vel) { uint32_t w = evw; if (w - evr < 64u) { evq[w & 63u] = on << 16 | note << 8 | vel; evw = w + 1u; } }
static int arp_note = -1; static uint32_t arp_i;
static void rec_note(int on, int note, int vel);
static void px_note(uint32_t on, uint32_t note, uint32_t vel)
{
    if (note > 126u) return;
    if (on) {
        phr_stop(); live_n = (uint8_t)note; live_t = 0;
        if (nheld < 16) heldn[nheld++] = (uint8_t)note;
        if (!st.arp || PRE[st.pre].eng == E_DRM) { note_on(st.pre, (int)note, (float)vel / 127.0f); rec_note(1, (int)note, (int)vel); }
        else if (nheld == 1) arp_i = 0;
    } else { note_off((int)note); if (!st.arp || PRE[st.pre].eng == E_DRM) rec_note(0, (int)note, 0); }
}

/* -------------------------------------------------------------- ritmes --- */
typedef struct { uint16_t t; uint8_t n, v; } bev_t;      /* t en 1/96 de negra */
static bev_t BE[128]; static int nbe, ibe; static uint32_t barn; static float pos; static uint32_t bar_len = 384;
#define NGR 12
static const uint8_t GBPM[NGR] = {84, 92, 72, 104, 96, 80, 108, 116, 100, 132, 96, 76};
/* les rodes: dos acords per compas (mig i mig), graus en semitons des del to. Estrofa i tornada.
 * sty, qui toca: 0 acustica i baix; 1 guitarra bruta i pedal steel; 2 banjo puntejat i un cor que respon */
#define NRO 12
#define mn(x) ((x) + 16)
#define m7(x) ((x) + 32)
#define a2(x) ((x) + 48)
#define C1(a) a, a
typedef struct { uint8_t sty, len[2]; uint8_t c[2][24]; } roda_t;
static const roda_t RODA[NRO] = {
 {1, {8,8}, {{C1(0),C1(m7(2)),C1(0),C1(m7(2)), C1(5),C1(m7(2)),C1(0),C1(m7(2))}, {C1(5),C1(5),C1(0),C1(m7(2)), C1(5),C1(5),C1(m7(2)),C1(7)}}},          /* Dos acords */
 {1, {4,4}, {{0,mn(4),mn(9),7, 0,mn(4),5,0}, {5,0,7,0, 5,0,mn(4),7}}},                                                                               /* Mig to avall */
 {1, {8,4}, {{C1(0),C1(0),C1(a2(5)),C1(0), C1(7),C1(7),C1(a2(5)),C1(0)}, {C1(0),C1(mn(7)),C1(a2(10)),C1(5)}}},                                       /* Festa acabada */
 {1, {4,8}, {{C1(mn(9)),C1(0),C1(a2(5)),C1(0)}, {C1(5),C1(0),C1(m7(2)),C1(7), C1(5),C1(mn(4)),C1(m7(2)),C1(5)}}},                                    /* Carretera baixa */
 {2, {8,8}, {{C1(0),5,0,C1(0),C1(7), C1(0),C1(5),0,7,C1(0)}, {5,0,m7(2),7,mn(9),mn(4),5,0, 5,0,mn(9),m7(2),0,7,C1(0)}}},                             /* Himne */
 {2, {8,8}, {{C1(0),C1(0),C1(5),C1(0), C1(0),C1(mn(9)),C1(a2(5)),C1(0)}, {C1(5),C1(0),C1(5),C1(mn(9)), C1(5),0,7,C1(5),C1(0)}}},                     /* Guia i resposta */
 {2, {8,8}, {{C1(a2(0)),C1(m7(4)),C1(a2(5)),C1(0), C1(m7(9)),C1(a2(5)),C1(m7(2)),C1(7)}, {C1(a2(5)),C1(0),C1(a2(5)),C1(m7(9)), C1(a2(5)),0,m7(4),C1(m7(2)),C1(a2(5))}}},   /* Riu enlla */
 {2, {4,4}, {{C1(a2(0)),C1(a2(0)),C1(a2(5)),C1(a2(0))}, {C1(mn(9)),C1(a2(5)),0,7,C1(0)}}},                                                          /* Quasi res */
 {0, {8,8}, {{C1(0),C1(5),C1(0),C1(7), C1(0),C1(5),C1(7),C1(0)}, {C1(5),C1(5),C1(0),C1(0), C1(5),C1(5),C1(7),C1(7)}}},                               /* Tres acords */
 {0, {8,8}, {{C1(0),C1(0),C1(7),C1(7), C1(7),C1(7),C1(0),C1(0)}, {C1(5),C1(5),C1(0),C1(0), C1(7),C1(7),C1(0),C1(0)}}},                               /* Vals de poble */
 {0, {12,12}, {{C1(0),C1(0),C1(0),C1(0),C1(5),C1(5),C1(0),C1(0),C1(7),C1(5),C1(0),C1(7)}, {C1(5),C1(5),C1(5),C1(5),C1(0),C1(0),C1(0),C1(0),C1(7),C1(5),C1(0),C1(7)}}},   /* Blues de bar */
 {0, {8,8}, {{C1(mn(9)),C1(7),C1(5),C1(mn(9)), C1(mn(9)),C1(5),C1(4),C1(mn(9))}, {C1(5),C1(0),C1(7),C1(mn(9)), C1(5),C1(0),C1(4),C1(4)}}}};          /* Mala sort */
#define rlen() (RODA[st.roda].len[part])
#define rch(h) (RODA[st.roda].c[part][(h) % (2u * rlen())])
#define rsty() (RODA[st.roda].sty)
static uint32_t ch_h; static uint8_t mid_ch;   /* mig compas on som; si canvia al mig */
static void ch_go(uint32_t h)
{
    uint32_t i, n = 2u * rlen(); ch_h = h % n; ch_set(rch(ch_h)); for (i = 1; i < n && rch(ch_h + i) == rch(ch_h); i++) {}
    ch_nr = rch(ch_h + i) & 15; ch_nq = rch(ch_h + i) >> 4;
}
static int gr3(int g) { return g == 4 || g == 10; }
static void D(float q, int n, float v)
{
    bev_t e; int i = nbe; if (nbe >= 128) return;
    e.t = (uint16_t)(q * 96 + .5f + (n >= 32 ? 1.5f * fm_fabsf(rnd()) : 0)); e.n = (uint8_t)n; e.v = (uint8_t)fm_clampf(v * 100 * (1 + .08f * rnd()), 1, 127);
    while (i > 0 && BE[i - 1].t > e.t) { BE[i] = BE[i - 1]; i--; }
    BE[i] = e; nbe++;
}
/* la banda dins del compas: 32/33 rascat avall/amunt, 34..37 nota de l'arpegi, 40 baix fonamental, 41 quinta, 42 pas cap a l'acord que ve */
static void band_bar(int g, uint32_t b)
{
    static const uint8_t AR[8] = {0,2,3,2,1,2,3,2}; int i;
    if (rsty() == 1) {                            /* bruta i mandrosa; el steel entra quan vol */
        if (gr3(g)) { D(0,50,.8f); D(g == 10 ? 1.5f : 2,51,.5f); } else { D(0,50,.85f); D(1.52f,51,.45f); D(mid_ch ? 2 : 2.02f,50,.65f); D(3.53f,51,.5f); if (part) { D(1.02f,50,.6f); D(3.02f,50,.7f); } }
        if (!(b & 1u) || part) D(.5f,52,.7f);
    } else if (rsty() == 2) {                     /* banjo a quatre dits i prou */
        static const uint8_t R4[8] = {0,2,1,3,2,1,3,2}, R3[6] = {0,2,3,1,3,2}; int n = gr3(g) ? 6 : 8;
        for (i = 0; i < n; i++) if (!(i == 5 && (b & 1u))) D((float)i * .5f, 54 + (n == 6 ? R3[i] : R4[(i + (b & 1u ? 3 : 0)) & 7]) , i % 4 == 0 ? .8f : .5f + .1f * rnd());
        if (part) { D(0,32,.55f); if (!gr3(g)) D(2,32,.4f); }
        D(0,40,.8f); if (mid_ch) D(gr3(g) ? 1.5f : 2,40,.7f); else if (part) D(gr3(g) ? 1.5f : 2,41,.6f); return;
    } else switch (g) {
    case 0: D(0,32,.75f); D(1.5f,33,.4f); D(2.5f,33,.5f); D(3,32,.6f); break;
    case 1: for (i = 0; i < 8; i++) D((float)i * .5f, 32, i % 4 == 0 ? .8f : i & 1 ? .4f : .58f); break;
    case 2: for (i = 0; i < 8; i++) D((float)i * .5f, 34 + AR[i], i % 4 == 0 ? .7f : .5f); break;
    case 3: case 7: for (i = 1; i < 4; i += 2) { D((float)i, 32, .7f); D((float)i + .5f, 33, .4f); } break;
    case 4: D(1,32,.6f); D(2,32,.5f); if (b & 1u) D(2.5f,33,.35f); break;
    case 5: D(0,32,.7f); D(2.5f,33,.45f); break;
    case 6: for (i = 0; i < 4; i++) { D((float)i + .5f, 32, i & 1 ? .65f : .5f); D((float)i + .75f, 33, .38f); } break;
    case 8: for (i = 0; i < 4; i++) { D((float)i, 32, i & 1 ? .7f : .5f); D((float)i + .667f, 33, .38f); } break;
    case 9: for (i = 0; i < 4; i++) D((float)i + .5f, 32, .66f); break;
    case 10: for (i = 0; i < 6; i++) D((float)i * .5f, 34 + AR[i + (i > 3)], i % 3 == 0 ? .72f : .5f); break;
    default: D(0,32,.8f); D(1.5f,33,.45f); D(2,32,.6f); D(3.5f,33,.5f); break;
    }
    if (g == 1) for (i = 0; i < 8; i++) D((float)i * .5f, i == 7 ? 42 : 40, i & 1 ? .66f : .9f);
    else if (g == 4) { D(0,40,.95f); if (b & 1u) D(2,42,.6f); }
    else if (g == 10) { D(0,40,.95f); D(1.5f,41,.75f); if (b & 1u) D(2.5f,42,.6f); }
    else if (g == 8) { D(0,40,.95f); D(1,43,.7f); D(2,41,.85f); D(3,42,.7f); }
    else if (g == 11) { D(0,40,.95f); D(1.75f,40,.6f); D(2,41,.8f); D(3.5f,42,.6f); }
    else { D(0,40,.98f); if (g == 0) D(1.5f,40,.5f); D(2,41,.85f); if (b & 1u) D(3.5f,42,.68f); }
}
static void make_bar(int g, uint32_t b)
{
    int i, len = rlen(), last = st.banda ? (int)(b % (uint32_t)len) == len - 1 : b % 8u == 7u, mid = !last && b % 4u == 3u; float f, end;
    nbe = ibe = 0; bar_len = gr3(g) ? 288u : 384u; end = (float)bar_len / 96;
    if (g == 0) { for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1, i & 1 ? .85f : .9f); D(f, 4, .8f); D(f + .5f, 4, .45f); } D(2.5f, 0, .6f); if (b % 2) D(1.75f, 2, .4f); }
    if (g == 1) { for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1, 1); D(f, 5, .8f); D(f + .5f, 5, .55f); } D(1.5f, 0, .75f); D(2.5f, 0, .85f); }
    if (g == 2) { for (i = 0; i < 4; i++) { f = (float)i; D(f, 11, .8f); if (i & 1) D(f, 9, .75f); D(f, 13, .45f); } D(3.67f, 13, .3f); D(0, 8, .8f); D(2, 8, .65f); if (b % 2) D(2.67f, 10, .5f); }
    if (g == 3) { for (i = 0; i < 16; i++) D((float)i * .25f, i % 8 == 4 ? 9 : 10, i % 8 == 4 ? .9f : i % 4 == 0 ? .5f : i % 2 ? .32f : .42f); D(0, 8, .8f); D(2, 8, .8f); D(1, 12, .5f); D(3, 12, .5f); }
    if (g == 4) { for (i = 0; i < 3; i++) { D((float)i, i ? 3 : 0, i ? .55f : .85f); D((float)i, 4, .5f); } if (b % 2) D(2.67f, 0, .45f); }
    if (g == 5) { for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1 ? 15 : 14, .75f); D(f, 16, .3f); D(f + .5f, 16, .4f); } D(2.5f, 14, .55f); if (b % 2) D(3.75f, 14, .4f); }
    if (g == 6) for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1 ? 2 : 0, i & 1 ? .8f : .9f); D(f + .5f, 10, .6f); D(f + .75f, 10, .42f); D(f, 12, .4f); }                 /* boom-chicka */
    if (g == 7) { for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1 ? 3 : 0, i & 1 ? .85f : .9f); D(f, 12, .55f); D(f + .5f, 12, .4f); } D(3.5f, 0, .5f); }                     /* two-step */
    if (g == 8) { for (i = 0; i < 4; i++) { f = (float)i; D(f, i & 1, i & 1 ? .85f : .9f); D(f, 13, .7f); D(f + .667f, 13, .42f); } D(1.667f, 0, .55f); if (b % 2) D(2.667f, 2, .35f); }   /* shuffle */
    if (g == 9) for (i = 0; i < 4; i++) { f = (float)i; D(f, 8, i & 1 ? .6f : .85f); D(f + .5f, 9, .75f); D(f + .25f, 10, .3f); D(f + .75f, 10, .34f); }                          /* bluegrass */
    if (g == 10) { for (i = 0; i < 6; i++) D((float)i * .5f, 4, i % 3 ? .4f : .7f); D(0, 0, .9f); D(1.5f, 1, .75f); if (b % 2) D(2.5f, 0, .55f); }                                 /* 6/8 */
    if (g == 11) { for (i = 0; i < 4; i++) { f = (float)i; D(i & 1 ? f + .035f : f, i & 1, .95f); D(f, 5, .7f); D(f + .53f, 5, .42f); } D(1.78f, 0, .6f); D(2.53f, 0, .75f); if (b % 2) D(3.78f, 2, .4f); }   /* arrossegat */
    /* redoblaments: un de curt cada quatre compassos i un de llarg quan la roda torna a comencar; i el plat que l'obre */
    if (last || mid) {
        int br = g == 2 || g == 3 || g == 6 || g == 9, mq = g == 5, n = last ? (gr3(g) ? 3 : 4) : 2; float st8 = g == 8 ? .333f : .25f, a = end - (float)n * st8 - (last && !gr3(g) ? st8 * 2 : 0);
        for (i = 0; i < n + (last && !gr3(g) ? 2 : 0); i++) D(a + (float)i * st8, br ? (i & 1 ? 10 : 9) : mq ? 15 : i * 2 < n ? (last ? 1 : 2) : 7, .5f + .45f * (float)(i + 1) / (float)(n + 1));
    }
    if (b && !(b % (uint32_t)(st.banda ? len : 8)) && g != 5) D(0, 6, g == 1 || g == 11 ? .9f : .5f);
    if (part) {                                   /* la tornada: mes gent i mes soroll */
        for (i = 0; i < (int)end * 2; i++) if (g != 5) D((float)i * .5f + .01f, i & 1 ? 12 : g == 1 || g == 11 || g == 0 ? 13 : 12, i & 1 ? .5f : .4f);
        if (!(b & 3u)) D(0, 6, .7f);
        for (i = 0; i < nbe; i++) if (BE[i].n < 32) BE[i].v = (uint8_t)clamp((int32_t)BE[i].v * 9 / 8, 1, 127);
    }
    ch_on = st.banda;
    if (st.banda) {
        float h = end * .5f; ch_go(2u * b); mid_ch = rch(2u * b) != rch(2u * b + 1u); if (mid_ch) D(h, 45, 1);
        band_bar(g, b);
        if (rsty() == 2) { if (part || (b & 1u)) { D(part ? 0 : g == 4 || g == 10 ? 1 : 1.5f, 44, part ? .8f : .72f); if (mid_ch && part) D(h, 44, .75f); }
            for (i = 0; i < nbe; i++) if (BE[i].n < 32) BE[i].v = (uint8_t)(BE[i].v * (part ? 5 : 3) / 7 + 1); }
        else if (part && rsty() == 0) D(0, 44, .7f);
        if (rsty() == 1) for (i = 0; i < nbe; i++) if (BE[i].n == 1 || BE[i].n == 2) BE[i].t = (uint16_t)(BE[i].t + (i + 1 < nbe && BE[i + 1].t < BE[i].t + 3 ? 0 : 3));   /* la caixa, un pel tard */
    }
}
static int chtone(int base, int j)               /* la corda j: notes de l'acord cap amunt a partir de base */
{
    int m = base, k = -1; while (k < j) { m++; if (inch(m)) k++; }
    return m;
}
static void bchoke(int p, float rel) { int i; for (i = 0; i < NV; i++) if (V[i].on && V[i].p == p) { V[i].gt = 0; V[i].rel = rel; } }
static void bnote(int p, int m, float v, float w, float noise) { voice_t *y = start1(p, -2, (float)m, v, 0, w); y->bow = noise; y->amb = 1; }
static void band_ev(int n, float v)
{
    int i, r; static int r_last;
    if (n < 34) { bchoke(P_BGT, .0025f); for (i = 0; i < 4; i++) bnote(P_BGT, chtone(51, n == 33 ? 3 - i : i), v * (.85f + .15f * rnd()), (float)i * (.011f + .004f * rnd()), .25f); return; }
    if (n == 45) { ch_go(ch_h + 1u); return; }
    if (n == 44) {                                /* el cor. Amb el banjo fa de resposta: agafa l'ultima nota que has tocat i l'harmonitza */
        voice_t *y; int nv = rsty() == 2 ? 6 : 3, m = 60; bchoke(P_BCO, .0002f); r_last = 0;
        if (nv == 6) { int top = live_n && live_t < 5 ? live_n : 67, j; while (top > 74) top -= 12; while (top < 62) top += 12; for (j = 0; j < 3 && !inch(top); j++) top--; m = top;
            for (i = 0; i < 4; i++) { y = start1(P_BCO, -2, (float)m, v * (i ? .75f : 1), i & 1, .05f + .09f * fm_fabsf(rnd()) + .03f * (float)i); y->amb = 1; y->mt += .12f * rnd(); y->m = y->mt - .5f - .5f * fm_fabsf(rnd()); y->gl = .0005f; y->wd = .10f; y->wr = .6f + .3f * rnd(); y->wp = fm_fabsf(rnd()); m -= below(m, 3); }
            m = 36 + (st.key + ch_r) % 12; if (m < 41) m += 12; for (i = 0; i < 2; i++) { y = start1(P_BCO, -2, (float)m, v * .8f, i, .06f + .1f * fm_fabsf(rnd())); y->amb = 1; y->mt += .1f * rnd(); y->wd = .08f; y->wr = .5f + .2f * rnd(); }
            return; }
        for (i = 0; i < nv; i++) { m = 60 + i * 3; while (!inch(m) || (i && m <= r_last)) m++; r_last = m; y = start1(P_BCO, -2, (float)m, v, 0, .02f + .06f * fm_fabsf(rnd())); y->amb = 1; y->mt += .1f * rnd(); y->m = y->mt - .4f; y->wd = .09f; y->wr = .6f + .3f * rnd(); y->wp = fm_fabsf(rnd()); }
        return;
    }
    if (n == 50 || n == 51) {                     /* la bruta: afinada un to avall, cordes greus */
        int k = n == 51 ? 3 : 4; bchoke(P_BEL, .0025f);
        for (i = 0; i < k; i++) { int j = n == 51 ? k - i : i, m = chtone(44, j); voice_t *y = start1(P_BEL, -2, (float)m, v * (.8f + .2f * rnd()), 0, (float)i * (.016f + .006f * rnd())); y->amb = 1; y->m += .16f; y->gl = .0008f; y->bow = .12f; }
        return;
    }
    if (n == 52) {                                /* steel: dues notes que hi pugen des de sota, amb el pedal de volum */
        voice_t *y; bchoke(P_BST, .0003f);
        for (i = 0; i < 2; i++) { int m = chtone(62, i + (int)(barn % 3u == 1)); y = start1(P_BST, -2, (float)m - (i ? 2 : 0), v * (i ? .8f : 1), 0, (float)i * .03f); y->amb = 1; if (i) y->pm = (float)m; y->wd = .05f; y->wr = 4.6f; }
        return;
    }
    if (n >= 54 && n < 58) { bnote(P_BBJ, chtone(52, n - 54), v, 0, .2f); return; }
    if (n < 38) { if (n == 34) bchoke(P_BGT, .0012f); bnote(P_BGT, chtone(51, n - 34), v, 0, .2f); return; }
    if (st.pre == P_BAIX && nheld) return;                          /* el baix el fas tu */
    r = 28 + (st.key + ch_r + 8) % 12;                              /* fonamental entre mi1 i mib2 */
    if (n == 41 && !mid_ch) r = r - 5 >= 28 ? r - 5 : r + 7;
    if (n == 43) r += ch_m ? 3 : 4;
    if (n == 42) { int t = 28 + (st.key + ch_nr + 8) % 12; r = t == r ? r - 5 >= 28 ? r - 5 : r + 7 : t > r ? t - 2 : t + 2; if (deg(r) == 1 || deg(r) == 6 || deg(r) == 8 || deg(r) == 3) r += r < t ? 1 : -1; if (r < 28) r += 12; }
    bchoke(P_BBX, .0025f); bnote(P_BBX, r, v, 0, .15f);
}
static void band_stop(void) { bchoke(P_BGT, .0006f); bchoke(P_BBX, .0006f); bchoke(P_BCO, .0002f); bchoke(P_BEL, .0006f); bchoke(P_BST, .0003f); bchoke(P_BBJ, .0008f); ch_on = 0; }
static float ftail;                               /* segons que es deixa sonar el final */
static void final_bar(int g)                      /* tots a l'hora, a casa, i es deixa sonar */
{
    int br = g == 2 || g == 3 || g == 6 || g == 9; hit(br ? 8 : g == 5 ? 14 : 0, .95f, 1); hit(g == 5 ? 15 : 6, br ? .5f : .8f, 1);
    bchoke(P_BCO, .0001f); ftail = 3.4f;
    if (st.banda) { ch_go(0); mid_ch = 0; if (rsty() == 1) { band_ev(50, .9f); band_ev(52, .8f); } else if (rsty() == 2) { for (int q = 0; q < 4; q++) bnote(P_BBJ, chtone(52, q), .8f, (float)q * .05f, .2f); band_ev(44, .8f); } else band_ev(32, .85f); band_ev(40, .95f); }
}
static uint8_t playing; static float apos; static volatile uint8_t band_reset;
static void arp_step(void)
{
    static const uint8_t R[16] = {0,1,2,1,0,2,1,2, 2,1,0,2,1,0,2,1}; int s[16], n = nheld, i, j;
    if (arp_note >= 0) { int k = arp_note; rec_note(0, k, 0); for (i = 0; i < NV; i++) if (VL(i) && V[i].key == k && PRE[V[i].p].eng != E_SMP) V[i].gt = 0; arp_note = -1; }
    if (!st.arp || !n || PRE[st.pre].eng == E_DRM) return;
    for (i = 0; i < n; i++) { for (j = i; j > 0 && s[j - 1] > heldn[i]; j--) s[j] = s[j - 1]; s[j] = heldn[i]; }
    i = R[arp_i & 15u]; if (n < 3) i = (int)(arp_i % (uint32_t)n); else if (n > 3 && (arp_i & 3u) == 3u) i = n - 1; else i = i * (n - 1) / 2;
    arp_note = s[i]; rec_note(1, arp_note, arp_i % 8u == 0 ? 120 : 92); note_on(st.pre, arp_note, (arp_i % 8u == 0 || arp_i % 8u == 3 || arp_i % 8u == 6) ? .95f : .7f); arp_i++;
}
/* amb un ritme en marxa, una tecla aguantada fa la linia de baix: fonamental, quinta i un pas cap a casa */
static void walk(uint32_t pos8)                   /* cada corxera del compas */
{
    int m, f, lt; if (st.pre != P_BAIX || !st.gest || st.arp || phr_on || ch_on || nheld != 1 || walk_t < .16f) return;
    m = heldn[0]; lt = deg(m) == 11; f = m - 5 + lt; if (f < 28) f += 12;
    if (gr3(st.groove)) { if (pos8 == 0) baixn(m, m, .95f, 0); else if (pos8 == (st.groove == 4 ? 4u : 3u)) baixn(m, f, .7f, 0); return; }
    if (st.groove == 1) { if (pos8 == 7) baixn(m, f, .7f, 0); else baixn(m, m, pos8 & 1u ? .68f : .92f, 0); return; }     /* rock: corxeres */
    if (pos8 == 0) baixn(m, m, .98f, 0); else if (pos8 == 4) baixn(m, f, .85f, 0);
    else if (pos8 == 3 && st.groove == 0) baixn(m, m, .5f, 0);
    else if (pos8 == 7 && (barn & 1u)) { int a = m - 1; while (deg(a) == 1 || deg(a) == 3 || deg(a) == 6 || deg(a) == 8 || deg(a) == 10) a--; if (a >= 28) baixn(m, a, .7f, 1); }
}
/* --------------------------------------------------------------- cinta --- */
/* quatre capes per part (estrofa i tornada). Es graven notes, no so: cada capa recorda l'instrument i les rodes */
#define NLAY 4
#define NTEV 230
typedef struct { uint8_t bar, tk, note, vel; } tev_t;      /* tk: 1/48 de negra; note +128 premuda */
typedef struct { uint8_t pre, k[4], gest, key, n; } lay_t;
typedef struct { uint32_t magic; uint8_t len, nl, rsv[2]; lay_t l[NLAY]; tev_t e[NLAY][NTEV]; } tape_t;
#define TAPE_MAGIC 0x50585431u
static tape_t TP[2] PLAT_POOL;
enum { R_NO, R_ARM, R_ON };
static volatile uint8_t rec, rec_req, tape_dirty; static volatile int8_t rec_msg;    /* rec_req: 1 toc de REC, 2 esborra l'ultima; rec_msg per a la pantalla */
static uint8_t rec_stop, count_in; static uint8_t rheld[16]; static int nrheld;
static struct { uint8_t pre, k[4], gest, arp, heldn[16]; int nheld; float wt; uint16_t ix; uint8_t held[16]; int nh; } CX[NLAY];
static void cx_swap(int l)                        /* canvia el directe per la capa l (i a l'inreves) */
{
    uint8_t t, i, h[16]; int n; float w;
#define SW(a, b) (t = (a), (a) = (b), (b) = t)
    SW(st.pre, CX[l].pre); for (i = 0; i < 4; i++) SW(st.k[i], CX[l].k[i]); SW(st.gest, CX[l].gest); SW(st.arp, CX[l].arp);
    memcpy(h, heldn, 16); memcpy(heldn, CX[l].heldn, 16); memcpy(CX[l].heldn, h, 16); n = nheld; nheld = CX[l].nheld; CX[l].nheld = n; w = walk_t; walk_t = CX[l].wt; CX[l].wt = w;
    cly = cly ? 0 : (uint8_t)(l + 1);
}
static void lay_quiet(int l) { int i; for (i = 0; i < NV; i++) if (V[i].on && V[i].ly == l + 1) V[i].gt = 0; CX[l].nheld = 0; }
static void tape_quiet(void) { int l; for (l = 0; l < NLAY; l++) lay_quiet(l); }
static void tape_put(int on, int note, int vel, int bar, int tk)
{
    tape_t *t = &TP[part]; lay_t *l = &t->l[t->nl]; tev_t *e; if (l->n >= NTEV) return;
    e = &t->e[t->nl][l->n++]; e->bar = (uint8_t)bar; e->tk = (uint8_t)clamp(tk, 0, 191); e->note = (uint8_t)(note | (on ? 128 : 0)); e->vel = (uint8_t)vel;
}
static void rec_note(int on, int note, int vel)  /* el que toques en directe, tambe el roll */
{
    int i, left = (int)((float)bar_len - pos);
    if (rec == R_ARM && playing && on && left < 60 && nrheld < 16) { rheld[nrheld++] = (uint8_t)note; CX[0].wt = (float)vel; return; }   /* un pel abans d'hora: compta com a l'1 */
    if (rec == R_ARM && !on) { for (i = 0; i < nrheld; i++) if (rheld[i] == note) { rheld[i] = rheld[--nrheld]; break; } return; }
    if (rec != R_ON) return;
    if (on) { if (nrheld < 16) rheld[nrheld++] = (uint8_t)note; else return; if (TP[part].len && left < 14 && (int)(barn % TP[part].len) == TP[part].len - 1) { nrheld--; return; } }
    else { for (i = 0; i < nrheld && rheld[i] != note; i++) {} if (i == nrheld) return; rheld[i] = rheld[--nrheld]; }
    tape_put(on, note, vel, TP[part].len ? (int)(barn % TP[part].len) : (int)barn, (int)(pos * .5f));
}
static void rec_begin(void)
{
    tape_t *t = &TP[part]; lay_t *l = &t->l[t->nl]; int i; if (t->nl >= NLAY) { rec = R_NO; return; }
    if (t->magic != TAPE_MAGIC) { memset(t, 0, sizeof *t); t->magic = TAPE_MAGIC; }
    l->pre = st.pre; for (i = 0; i < 4; i++) l->k[i] = st.k[i]; l->gest = st.gest && !st.arp; l->key = (uint8_t)st.key; l->n = 0; rec = R_ON; rec_stop = 0;
    if (!t->nl) t->len = st.banda ? rlen() : 0;
    for (i = 0; i < nrheld; i++) tape_put(1, rheld[i], 100, 0, 0);
}
static void rec_end(void)
{
    tape_t *t = &TP[part]; int i, l = t->nl; for (i = 0; i < nrheld; i++) tape_put(0, rheld[i], 0, t->len - 1, 191);
    nrheld = 0; rec = R_NO; if (!t->l[l].n) { rec_msg = 3; if (!l) t->len = 0; return; }
    CX[l].ix = 0; t->nl++; tape_dirty = 1; rec_msg = 1;
}
static void rec_cancel(void) { if (rec == R_ON && !TP[part].nl) TP[part].len = 0; rec = R_NO; nrheld = 0; }
static void tape_bar(void)                        /* al principi de cada compas */
{
    tape_t *t = &TP[part]; int l, i;
    if (rec == R_ON) {
        if (!t->len) { uint32_t n; for (n = 1; n < 16 && n < barn; n *= 2) {} if ((rec_stop && n == barn) || barn >= 16) { t->len = (uint8_t)barn; rec_end(); } }
        else if (!(barn % t->len) && t->l[t->nl].n + 1u > 0u && barn) rec_end();
    }
    if (rec == R_ARM && (t->nl ? !(barn % t->len) : st.banda ? !(barn % rlen()) : 1)) { if (!t->nl && !st.banda) barn = 0; rec_begin(); }
    if (t->len && !(barn % t->len)) for (l = 0; l < t->nl; l++) { CX[l].ix = 0; lay_quiet(l); }
    (void)i;
}
static void tape_run(uint32_t p8, int newp8)
{
    tape_t *t = &TP[part]; int l, bar;
    if (!t->len) return;
    bar = (int)(barn % t->len);
    for (l = 0; l < t->nl; l++) {
        const lay_t *y = &t->l[l]; int due, tr = st.key - y->key, i; if (tr > 6) tr -= 12; if (tr < -6) tr += 12; if (y->pre == P_BAT) tr = 0;
        CX[l].wt += (float)CH / PX_SR; CX[l].pre = y->pre; for (i = 0; i < 4; i++) CX[l].k[i] = y->k[i]; CX[l].gest = y->gest; CX[l].arp = 0;
        due = CX[l].ix < y->n && (t->e[l][CX[l].ix].bar < bar || (t->e[l][CX[l].ix].bar == bar && (float)t->e[l][CX[l].ix].tk * 2 <= pos));
        if (!due && !(newp8 && y->pre == P_BAIX)) continue;
        cx_swap(l);
        while (CX[l].ix < y->n) {
            const tev_t *e = &t->e[l][CX[l].ix]; int n = (e->note & 127) + tr; if (e->bar > bar || (e->bar == bar && (float)e->tk * 2 > pos)) break;
            if (e->note & 128u) { if (nheld < 16) heldn[nheld++] = (uint8_t)n; note_on(st.pre, n, (float)e->vel / 127.0f); } else note_off(n);
            CX[l].ix++;
        }
        if (newp8) walk(p8);
        cx_swap(l);
    }
}
static void tape_cmd(void)
{
    int q = rec_req; tape_t *t = &TP[part]; rec_req = 0; if (!q) return;
    if (q == 2) { if (rec) { rec_cancel(); rec_msg = 4; } else if (t->nl) { t->nl--; lay_quiet(t->nl); if (!t->nl) t->len = 0; tape_dirty = 1; rec_msg = 4; } return; }
    if (rec == R_ON) { if (!t->len) rec_stop = 1; else rec_cancel(); return; }
    if (rec == R_ARM) { rec_cancel(); return; }
    if (t->nl >= NLAY) { rec_msg = 2; return; }
    rec = R_ARM; nrheld = 0; if (!st.play) { st.play = 1; count_in = 1; }
}
static void count_bar(void) { int i; nbe = ibe = 0; bar_len = gr3(st.groove) ? 288u : 384u; for (i = 0; i < (st.groove == 10 ? 2 : (int)bar_len / 96); i++) D((float)i * (st.groove == 10 ? 1.5f : 1), 3, i ? .7f : .95f);
    if (st.banda) { ch_go(0); ch_on = 1; } }
static void clock_run(void)                       /* cada CH mostres */
{
    float d = (float)st.bpm * 96.0f / 60.0f * (float)CH / PX_SR; static uint32_t p8 = 99;
    walk_t += (float)CH / PX_SR; live_t += (float)CH / PX_SR; tape_cmd();
    if (ftail > 0) { ftail -= (float)CH / PX_SR; if (playing) ftail = 0; else if (ftail <= 0) band_stop(); }
    if (st.play && !playing) { playing = 1; pos = 0; barn = 0; part = part_want; apos = 24; p8 = 99; if (count_in) count_bar(); else { make_bar(st.groove, 0); tape_bar(); } }
    if (!st.play && playing) { playing = 0; beat_now = 0; count_in = 0; band_stop(); tape_quiet(); rec_cancel(); }
    if (!playing) part = part_want;
    if (playing && band_reset && !count_in) { uint32_t b = barn; if (!st.banda) band_stop(); else if (!TP[part].len) b = 0; barn = b; make_bar(st.groove, b); while (ibe < nbe && (float)BE[ibe].t < pos) ibe++; }
    band_reset = 0;
    if (playing) {
        uint32_t e8;
        while (ibe < nbe && (float)BE[ibe].t <= pos) { if (BE[ibe].n >= 32) band_ev(BE[ibe].n, (float)BE[ibe].v * .01f); else hit(BE[ibe].n, (float)BE[ibe].v * .01f, 1); ibe++; }
        e8 = (uint32_t)(pos / 48.0f); if (!count_in) { int nw = e8 != p8; if (nw) walk(e8); tape_run(e8, nw); p8 = e8; }
        beat_now = 1u + (uint32_t)(pos / (st.groove == 10 ? 144.0f : 96.0f));
        pos += d;
        if (pos >= (float)bar_len) {
            pos -= (float)bar_len; p8 = 99;
            if (count_in) { count_in = 0; barn = 0; make_bar(st.groove, 0); tape_bar(); }
            else if (st.play == 2) { barn++; if (rec == R_ON) tape_bar(); if (rec) rec_cancel(); final_bar(st.groove); st.play = 0; playing = 0; beat_now = 0; ch_on = 0; tape_quiet(); }
            else {
                barn++;
                if (part_want != part && !(barn & 3u) && rec != R_ON) { tape_quiet(); part = part_want; barn = 0; bchoke(P_BCO, .0002f); }
                make_bar(st.groove, barn); { uint32_t b0 = barn; tape_bar(); if (barn != b0) make_bar(st.groove, barn); }
            }
        }
    }
    apos += d; if (apos >= 24) { apos -= 24; arp_step(); }
}

/* --------------------------------------------------- la frase de mostra --- */
#include "phrases.h"
static volatile uint8_t phr_req; static uint32_t phr_i; static float phr_t;   /* phr_req: 1 toca, 2 atura */
static void phr_stop(void)
{ int i; if (!phr_on) return; phr_on = 0; nheld = 0; for (i = 0; i < NV; i++) if (V[i].p < NPRE && !V[i].ly) V[i].gt = 0; }
static void phr_run(void)
{
    if (phr_req) { int r = phr_req; phr_req = 0; phr_stop(); if (r == 1) { phr_on = 1; phr_i = PHR_AT[st.pre]; phr_t = 0; } }
    if (!phr_on) return;
    phr_t += (float)CH * 100 / PX_SR;
    while (phr_on) {
        const uint8_t *e = PHR[phr_i];
        if (!e[1]) { phr_on = 0; nheld = 0; return; }
        if (phr_t < (float)e[0]) return;
        phr_t -= (float)e[0]; phr_i++;
        if (e[1] & 128u) { if (nheld < 16) heldn[nheld++] = e[1] & 127u; note_on(st.pre, e[1] & 127, (float)e[2] / 127.0f); } else note_off(e[1]);
    }
}
/* -------------------------------------------------------------- render --- */
static bq_t gq[3], xq[2], hq[4], jq[2], sq[2], cq, eq[4], ahp, amid, ac1, ac2, ac3, ac4; static float apx, trph, ovph, eds, tlp, rl[4];
static int ew, r0, r1, r2, r3; static float dn[4] = {.1f, 1, 0, .16f}, dlp; static float kn[4] = {.9f, 1, .3f, .1f}, cgain = .3f, cdrive = 5, cwet = 1;
static int curp = -1;
static void set_pre(void)
{
    int i, p = st.pre;
    for (i = 0; i < NV; i++) if (V[i].on && V[i].p != p && V[i].p < NPRE && !V[i].ly) { V[i].gt = 0; V[i].rel = .002f; }
    for (i = 0; i < 4; i++) { bqset(&eq[i], EQ[p][i].t, EQ[p][i].f, EQ[p][i].q, EQ[p][i].db); eq[i].z1 = eq[i].z2 = 0; }
    if (EQ[p][0].t == 3) for (i = 0; i < 4; i++) bqset(&eq[i], 3, 0, 0, 0);
    curp = p; nheld = 0; arp_note = -1; phr_on = 0;
}
static void px_init(void)
{
    bqset(&ahp, 1, 130, .7f, 0); bqset(&amid, 2, 750, .8f, 6); bqset(&ac1, 1, 85, .9f, 0); bqset(&ac2, 2, 2300, 1.3f, 5); bqset(&ac3, 0, 4300, .8f, 0); bqset(&ac4, 0, 5200, .7f, 0);
    bqset(&shq, 2, 900, 1, 3);
    bqset(&gq[0], 1, 170, .7f, 0); bqset(&gq[1], 2, 330, 1, -3); bqset(&gq[2], 2, 4200, .8f, 4); bqset(&xq[0], 2, 110, .9f, 2.5f); bqset(&xq[1], 0, 2600, .7f, 0);
    bqset(&hq[0], 1, 110, .7f, 0); bqset(&hq[1], 2, 720, .8f, 6); bqset(&hq[2], 2, 2200, 1.2f, 4); bqset(&hq[3], 0, 3900, .7f, 0); bqset(&jq[0], 1, 180, .7f, 0); bqset(&jq[1], 2, 2800, .8f, 2); bqset(&sq[0], 1, 180, .7f, 0); bqset(&sq[1], 0, 3200, .7f, 0); bqset(&cq, 1, 120, .7f, 0); set_pre();
}
static inline float amp1(float x)
{
    float h, y, s;
    x = bq(&amid, bq(&ahp, x)); h = .5f * (x + apx); apx = x;
    y = sat(h * cdrive + .18f) - .178f; s = .5f * sat(y * 2.2f); y = sat(x * cdrive + .18f) - .178f; s += .5f * sat(y * 2.2f);
    return bq(&ac4, bq(&ac3, bq(&ac2, bq(&ac1, s))));
}
static inline float herm(const float *h, float f)
{
    float c1 = .5f * (h[2] - h[0]), c2 = h[0] - 2.5f * h[1] + 2 * h[2] - .5f * h[3], c3 = .5f * (h[3] - h[0]) + 1.5f * (h[1] - h[2]);
    return ((c3 * f + c2) * f + c1) * f + h[1];
}
static inline float rd(const float *d, int32_t w, float D)
{
    float p = (float)(w + 2 * DLEN) - D, f; int32_t i = (int32_t)p; float h[4]; f = p - (float)i;
    h[0] = d[(i - 1) & (DLEN - 1)]; h[1] = d[i & (DLEN - 1)]; h[2] = d[(i + 1) & (DLEN - 1)]; h[3] = d[(i + 2) & (DLEN - 1)];
    return herm(h, f);
}
static float blep(float p, float d) { if (p < d) { p /= d; return p + p - p * p - 1; } if (p > 1 - d) { p = (p - 1) / d; return p * p + p + p + 1; } return 0; }
static void run_voice(voice_t *x, float *out)
{
    const pre_t *q = &PRE[x->p]; int k; float vib = 0, e = 0;
    if (x->wait > 0) { if (x->gt == 0 && x->wait > 3000) x->on = 0; x->wait -= CH; return; }
    x->age += (float)CH / PX_SR; if (x->pm > 0 && x->age > .42f) { x->mt = x->pm; x->pm = 0; } x->ph += q->vr * (float)CH / PX_SR; if (x->ph >= 1) x->ph -= 1;
    { float a = 1 - fm_exp2f(-1.4427f * x->gl * (float)CH); x->m += (x->mt - x->m) * a; }
    if (st.vib && q->vib > 0) vib = q->vib * fm_sin_turns(x->ph) * (q->eng == E_STR ? fm_clampf(x->age * 2 - .5f, 0, 1) : 1);
    if (x->wd > 0) vib += x->wd * fm_sin_turns(x->age * x->wr + x->wp) * fm_minf(1, x->age * 2.5f);
    if (q->eng == E_SMP) {
        float inc = .5f * fm_exp2f((x->m + x->det - x->s->m + q->off + vib) * .083333333f), scr = (q->k2 == K2_ARC) ? x->k2 * .12f : 0, bw = x->bow;
        if (x->p == P_PIANO && x->age > 1) x->dec *= 1 - (float)CH / (PX_SR * 1.1f);
        if ((x->p == P_BAIX || x->p == P_BBX) && x->age > .95f) x->dec *= 1 - (float)CH / (PX_SR * .75f);
        if ((x->p == P_ACO || x->p == P_BGT || x->p == P_DOTZE) && x->age > 1.1f) x->dec *= 1 - (float)CH / (PX_SR * .8f);
        if (x->dec < .0015f) { x->on = 0; return; }
        for (k = 0; k < CH; k++) {
            float r = x->gt > x->g ? x->att : x->rel, y; x->g += (x->gt - x->g) * (r > 1 ? 1 : r);
            y = herm(x->h, x->fr) * 3.0517578e-5f; if (scr > 0) { x->scr += (rnd() - x->scr) * .35f; y += x->scr * scr * fm_fabsf(y); }
            if (bw > .002f) { x->scr += (rnd() - x->scr) * .3f; y = y * (1 + 2.6f * bw * x->scr) + x->scr * bw * .05f; bw *= .99975f; }
            y *= x->g * x->v * x->dec; out[k] += y; e += fm_fabsf(y);
            x->fr += inc; while (x->fr >= 1) { x->fr -= 1; if (!smp_next(x)) { x->on = 0; return; } }
        }
        x->bow = bw;
    } else if (q->eng == E_STR) {
        float *d = strbuf[x - V], f = hzs(x->m + vib), D1 = 1.0f / f - q->damp / (1 - q->damp), D = x->D > 0 ? x->D : D1, dD, g = fm_exp2f(-9.9657843f / (f * PX_SR * q->t60)), da = 1 - q->damp;
        if (D1 > DLEN - 8) D1 = DLEN - 8; if (D > DLEN - 8) D = DLEN - 8; dD = (D1 - D) / (float)CH;
        for (k = 0; k < CH; k++) {
            float r = x->gt > x->g ? x->att : x->rel, y = rd(d, x->w, D), v, o; x->g += (x->gt - x->g) * (r > 1 ? 1 : r);
            x->lp += (y - x->lp) * da; v = x->lp * g;
            if (x->bow > .001f) { x->scr += (rnd() - x->scr) * .5f; d[(x->w - 3) & (DLEN - 1)] += x->scr * x->bow * .05f; x->bow *= .9975f; }
            if (x->p == P_BRUTA && x->wd > 0 && x->age > .5f) { x->env += (fm_fabsf(v) - x->env) * .001f; v *= 1 + .035f * fm_minf(1, x->age - .5f) * (.075f - x->env); }   /* s'acobla amb l'ampli */
            if (x->p == P_EBOW) { x->env += (fm_fabsf(v) - x->env) * .001f; v *= 1 + .03f * (.16f - x->env); }
            d[x->w & (DLEN - 1)] = v; o = (y - .85f * rd(d, x->w, D * q->pk + 2)) * x->g; x->w = (x->w + 1) & (DLEN - 1); D += dD; out[k] += o; e += fm_fabsf(o);
        }
        x->D = D1;
    } else {
        static const float mu[4] = {.5f,1,2,4}, fl[5] = {.55f,1,.55f,.22f,.30f}, re[4] = {.10f,.42f,.24f,.10f}; int i;
        float f = hzs(x->m + (st.vib ? q->vib * fm_sin_turns(ovph) : 0)), kk = x->ly ? x->k2 * 100 : (float)st.k[1], n = .3f + kk * .0175f, nf = 1.25f - kk * .006f, a = (.8f + .2f * x->v) * .16f;
        for (k = 0; k < CH; k++) {
            float o = 0, r = x->gt > x->g ? x->att : x->rel; x->g += (x->gt - x->g) * r;
            x->op0 += f * .5f; if (x->op0 >= 1) x->op0 -= 1; x->op1 += f * 2.9966f; if (x->op1 >= 1) x->op1 -= 1;
            for (i = 0; i < 4; i++) { float dd = f * mu[i], p = x->op0 * (mu[i] * 2), p2; if (dd > .42f) continue; p -= (float)(int32_t)p; p2 = p + .5f; if (p2 >= 1) p2 -= 1;
                o += nf * fl[i] * fm_sin_turns(p) + n * re[i] * ((p < .5f ? 1 : -1) + blep(p, dd) - blep(p2, dd)); }
            o += nf * fl[4] * fm_sin_turns(x->op1); x->clk *= .9935f; o = (o * a + x->clk * rnd() * .10f) * x->g; out[k] += o; e += fm_fabsf(o);
        }
    }
    if (x->p < NPRE && !x->ly) vu[(uint32_t)(x->key < 0 ? 0 : x->key) & 3u] = fm_maxf(vu[(uint32_t)(x->key < 0 ? 0 : x->key) & 3u], e * (1.0f / CH));
    if (x->gt == 0 && x->g < .0006f) x->on = 0;
}
static void run_drums(float *o)
{
    int z, k;
    for (z = 0; z < 12; z++) { dv_t *x = &DV[z]; if (!x->s) continue;
        for (k = 0; k < CH; k++) {
            o[k] += (x->a + (x->b - x->a) * x->fr) * 3.0517578e-5f * x->g; x->g *= 1 - x->r; x->fr += x->inc;
            while (x->fr >= 1) { x->fr -= 1; if (x->i >= x->s->n) { x->s = 0; break; } x->a = x->b; x->b = adp(&x->pred, &x->idx, (uint32_t)(x->s->d[x->i >> 1] >> ((x->i & 1) * 4)) & 15u); x->i++; }
            if (!x->s) break;
        } if (x->s && x->g < .001f) x->s = 0; }
    if (kt < .5f || stt < .4f || ht < .1f) {
        float ke = kt < .5f ? kv * fm_expf(-kt * 11) : 0, kd = fm_expf(-11.0f * CH / PX_SR / CH), s1 = stt < .4f ? sv * (.75f * fm_expf(-stt * 17) + .25f * (1 - fm_expf(-stt * 60)) * fm_expf(-stt * 9)) : 0, s2 = stt < .4f ? sv * .25f * fm_expf(-stt * 32) : 0, h1 = ht < .1f ? hv * fm_expf(-ht * 70) : 0;
        float ph = 52 * kt + 2.84f * (1 - fm_expf(-kt * 38)), pe = 52 * (kt + (float)CH / PX_SR) + 2.84f * (1 - fm_expf(-(kt + (float)CH / PX_SR) * 38)), dp = (pe - ph) / CH, sp = stt * 179.8f;
        for (k = 0; k < CH; k++) { float w = rnd(); nsl += (w - nsl) * .42f; o[k] += .48f * sat(1.6f * fm_sin_turns(ph - (float)(int32_t)ph) * ke) * 1.0f + .48f * bq(&shq, nsl * s1 + fm_sin_turns(sp - (float)(int32_t)sp) * s2) + .15f * h1 * (w - nsl); ph += dp; sp += 179.8f / PX_SR; ke *= kd; }
        kt += (float)CH / PX_SR; stt += (float)CH / PX_SR; ht += (float)CH / PX_SR;
    }
}
static float calg(int p, float b) { int i = (int)(b * 4); float f; if (i > 3) i = 3; f = b * 4 - (float)i; return CAL[p][i] + (CAL[p][i + 1] - CAL[p][i]) * f; }
/* TRASH: ampli que s'ofega, cinta gastada, brunzit, altaveu estripat; i dues cordes al to que ressonen a sota */
static int16_t tape[1024] PLAT_POOL; static float sym[2][512] PLAT_POOL;
static int tw, sw; static float sag, w1, w2, hum, rat, dip = 1, dipt = 1, tenv, slp[2], amt; static int dipn;
static inline float trash(float x, float t, float dly)
{
    float a, y, e; int i; float f;
    a = fm_fabsf(x); tenv += (a - tenv) * (a > tenv ? .01f : .0002f);
    e = a - .16f; if (e > 0) { rat += (rnd() - rat) * .25f; x -= (x > 0 ? e : -e) * t * (.55f + 1.1f * rat); }                       /* el con estripat */
    hum += 50.0f / PX_SR; if (hum >= 1) hum -= 1;
    x += fm_minf(tenv * 5, 1) * t * (.0045f * rnd() + .010f * (hum < .12f ? 1 : hum > .5f && hum < .62f ? -1 : 0));                  /* brunzit i bufit, nomes mentre sona */
    tape[tw] = (int16_t)(fm_clampf(x, -.99f, .99f) * 32767); i = (int)dly; f = dly - (float)i;
    y = (float)tape[(tw - i) & 1023]; y += ((float)tape[(tw - i - 1) & 1023] - y) * f; tw = (tw + 1) & 1023;
    dip += (dipt - dip) * .0006f; return y * 3.0517578e-5f * dip;
}
/* si el xip no hi arriba (app_overload: mes del 90 % del temps), menys veus alhora: primer les que ja s'apaguen, despres les del fons */
static volatile uint8_t vcap = NV; static uint16_t vcalm;
static void px_overload(void) { int i, n = 0; for (i = 0; i < NV; i++) n += V[i].on; n -= 3; if (n < vcap) vcap = (uint8_t)(n < 8 ? 8 : n); vcalm = 0; }
static void shed(void)
{
    int i, n = 0; for (i = 0; i < NV; i++) n += V[i].on;
    if (vcap < NV && ++vcalm > 2000) { vcalm = 0; vcap++; }          /* torna a pujar a poc a poc */
    while (n > vcap) {
        int b = -1; float s = 1e9f;
        for (i = 0; i < NV; i++) if (V[i].on) { float q = V[i].g * V[i].v * V[i].dec + (V[i].gt > 0 ? 1 : 0) + (V[i].ly ? 2 : V[i].p >= NPRE ? (V[i].p == P_BCO ? 1 : 3) : 4) * (V[i].gt > 0 ? 1.0f : .1f); if (q < s) { s = q; b = i; } }
        if (b < 0) break; V[b].on = 0; n--;
    }
}
/* el canal de cada capa: el mateix so que en directe pero mes senzill; i despres totes per la mateixa cinta */
typedef struct { bq_t e[4], a[4]; float lp, g; int8_t p; uint8_t k0; } lch_t;
static lch_t LC[NLAY]; static float lbuf[NLAY][CH] PLAT_POOL, tamt; static int16_t ttape[1024] PLAT_POOL; static int ttw; static float tenv2, tlpf;
static void lay_mix(uint32_t act, float *o, float *sr, float *ec)
{
    int l, k; float n = 0; static float w3, w4, dp = 300; float d0, d1;
    for (k = 0; k < CH; k++) o[k] = sr[k] = ec[k] = 0;
    for (l = 0; l < NLAY; l++) {
        lch_t *c = &LC[l]; const lay_t *y = &TP[part].l[l]; int p = CX[l].pre; const pre_t *q = &PRE[p]; float k0, dr, wet, tc, g, es, rs2;
        if (!(act >> l & 1u)) continue;
        (void)y; k0 = (float)CX[l].k[0] * .01f; n += 1;
        if (c->p != p) { c->p = (int8_t)p; for (k = 0; k < 4; k++) { bqset(&c->e[k], q->amp == 1 ? 3 : EQ[p][k].t, EQ[p][k].f, EQ[p][k].q, EQ[p][k].db); c->e[k].z1 = c->e[k].z2 = 0; }
            memset(c->a, 0, sizeof c->a); bqset(&c->a[0], 1, 120, .7f, 0); bqset(&c->a[1], 2, 750, .8f, 6); bqset(&c->a[2], 2, 2300, 1.3f, 5); bqset(&c->a[3], 0, 4000, .7f, 0); }
        dr = .5f * fm_exp2f(k0 * 4.6f); wet = q->amp == 1 ? 1 : fm_minf(1, k0 * 6); tc = q->k2 == K2_TO ? .03f + .97f * (float)(CX[l].k[1] * CX[l].k[1]) * .0001f : 1;
        g = calg(p, k0) * (CX[l].gest ? GG[p] : 1) * .72f; es = (float)CX[l].k[2] * .006f; rs2 = (float)CX[l].k[3] * .01f;
        for (k = 0; k < CH; k++) {
            float x = lbuf[l][k], z; if (p == P_STEEL) x = sat(x * 1.5f) * .8f; if (p == P_BAIX) x = sat(x * 2.4f + .12f) * .55f - .066f;
            if (q->amp != 1) x = bq(&c->e[3], bq(&c->e[2], bq(&c->e[1], bq(&c->e[0], x))));
            if (wet > .001f) { z = bq(&c->a[1], bq(&c->a[0], q->amp == 1 ? x : x * 1.6f)); z = bq(&c->a[3], bq(&c->a[2], sat((sat(z * dr + .18f) - .178f) * 2.2f))); x = x * (1 - wet * (q->amp == 1 ? 1 : .6f)) + z * wet * (q->amp == 1 ? 1 : .5f); }
            c->lp += (x - c->lp) * tc; x = c->lp * g; o[k] += x; sr[k] += x * rs2; ec[k] += x * es;
        }
    }
    /* la cinta: com mes capes, mes gastada */
    tamt += ((n > 0 ? .10f + .17f * n : 0) - tamt) * .02f; if (tamt < .002f) return;
    w3 += .47f * CH / PX_SR; if (w3 >= 1) w3 -= 1; w4 += 5.4f * CH / PX_SR; if (w4 >= 1) w4 -= 1;
    d1 = 300 + tamt * (120 * fm_sin_turns(w3) + 10 * fm_sin_turns(w4)); d0 = dp; dp = d1;
    for (k = 0; k < CH; k++) {
        float dl = d0 + (d1 - d0) * (float)k * (1.0f / CH), f, z, x = o[k], a = fm_fabsf(x); int i = (int)dl; f = dl - (float)i;
        tenv2 += (a - tenv2) * (a > tenv2 ? .01f : .0002f); x = sat(x * (1 + 1.6f * tamt)) / (1 + 1.1f * tamt) + rnd() * .010f * tamt * fm_minf(1, .15f + tenv2 * 5);
        ttape[ttw] = (int16_t)(fm_clampf(x, -.99f, .99f) * 32767); z = (float)ttape[(ttw - i) & 1023]; z += ((float)ttape[(ttw - i - 1) & 1023] - z) * f; ttw = (ttw + 1) & 1023;
        tlpf += (z * 3.0517578e-5f - tlpf) * (1 - .62f * tamt); o[k] = tlpf;
    }
}
static void px_block(float *L, float *R)            /* CH mostres estereo, pic nominal prop d'1 */
{
    static float b[CH] PLAT_POOL, d[CH] PLAT_POOL, bg[CH] PLAT_POOL, bb[CH] PLAT_POOL, be[CH] PLAT_POOL, bs[CH] PLAT_POOL, bc[CH] PLAT_POOL, bj[CH] PLAT_POOL, lo[CH] PLAT_POOL, ls[CH] PLAT_POOL, le[CH] PLAT_POOL; float pk = 0, tg, tc; int i, k, p; uint32_t act = 0; int bact = 0; const pre_t *q;
    if (st_newpre || curp != st.pre) { st_newpre = 0; set_pre(); }
    while (evr != evw) { uint32_t e = evq[evr & 63u]; evr++; px_note(e >> 16, (e >> 8) & 255u, e & 255u); }
    p = curp; q = &PRE[p]; clock_run(); phr_run(); shed();
    for (k = 0; k < CH; k++) b[k] = d[k] = bg[k] = bb[k] = be[k] = bs[k] = bc[k] = bj[k] = 0;
    for (i = 0; i < 4; i++) vu[i] *= .985f;
    ovph += 6.6f * CH / PX_SR; if (ovph >= 1) ovph -= 1;
    for (i = 0; i < NV; i++) if (V[i].on && V[i].ly && !(act >> (V[i].ly - 1) & 1u)) { act |= 1u << (V[i].ly - 1); memset(lbuf[V[i].ly - 1], 0, sizeof lbuf[0]); }
    for (i = 0; i < NV; i++) if (V[i].on) run_voice(&V[i], V[i].ly ? lbuf[V[i].ly - 1] : V[i].p == P_BGT ? bg : V[i].p == P_BBX ? bb : V[i].p == P_BCO ? bc : V[i].p == P_BEL ? be : V[i].p == P_BST ? bs : V[i].p == P_BBJ ? bj : b);
    for (i = 0; i < NV; i++) if (V[i].on && V[i].p >= P_BCO) bact = 1;
    lay_mix(act, lo, ls, le);
    run_drums(d);
    for (i = 0; i < 4; i++) { kn[i] += ((float)st.k[i] * .01f - kn[i]) * .08f; dn[i] += ((float)st.dk[i] * .01f - dn[i]) * .08f; }
    tg = calg(p, kn[0]); cgain += (tg - cgain) * .2f; cdrive = .5f * fm_exp2f(kn[0] * 4.6f);
    cwet = q->amp == 1 ? 1 : fm_minf(1, kn[0] * 6); tc = q->k2 == K2_TO ? .03f + .97f * kn[1] * kn[1] : 1;
    trph += 5.1f * CH / PX_SR; if (trph >= 1) trph -= 1;
    { int tz = trashy(p); float t = tz ? TRB[p] + (p == P_BRUTA ? .55f : 1 - TRB[p]) * kn[0] : 0, dly0, dly1, sD[2] = {0, 0}; static float dlyp = 300;
      amt += (t - amt) * .1f; w1 += .63f * CH / PX_SR; if (w1 >= 1) w1 -= 1; w2 += 6.3f * CH / PX_SR; if (w2 >= 1) w2 -= 1;
      dly1 = 300 + amt * (95 * fm_sin_turns(w1) + 9 * fm_sin_turns(w2)); dly0 = dlyp; dlyp = dly1;
      if (--dipn <= 0) { dipn = 150 + (int)(700 * fm_fabsf(rnd())); dipt = rnd() > .3f ? 1 - .5f * amt * fm_fabsf(rnd()) : 1; }
      if (tz) for (i = 0; i < 2; i++) { int n = 43 + (st.key + 5) % 12 + i * 7; sD[i] = 1.0f / hzs((float)n) - .43f; }
      for (k = 0; tz && p != P_OOH && p != P_AAH && p != P_ORGUE && p != P_PIZZ && k < CH; k++) for (i = 0; i < 2; i++) {       /* cordes que ressonen */
        float dd = sD[i], v; int n = (int)dd; float f = dd - (float)n; v = sym[i][(sw + k - n) & 511]; v += (sym[i][(sw + k - n - 1) & 511] - v) * f;
        slp[i] += (v - slp[i]) * .7f; sym[i][(sw + k) & 511] = fm_clampf(slp[i] * .987f + b[k] * .03f, -1, 1); if (i) b[k] += (v + sym[0][(sw + k) & 511]) * .55f; }
      sw = (sw + CH) & 511;
      float ddr = 1.2f * fm_exp2f(dn[0] * 4.2f), dgn = (ch_on ? .75f : 1.0f) / fm_sqrtf(ddr * .8f + .2f), dtc = .04f + .96f * dn[1] * dn[1], tr = p == P_NETA ? 1 - .55f * (.5f + .5f * fm_sin_turns(trph)) : 1, dl = kn[2] * .6f, sr = kn[3], dm = 0;
      for (k = 0; k < CH; k++) {
        float x = b[k], y, s, dd, o0, o1, o2, o3, sum;
        if (p == P_STEEL) x = sat(x * 1.5f) * .8f;
        if (p == P_BAIX) x = sat(x * 2.4f + .12f) * .55f - .066f;   /* harmonics: que el greu es noti tambe en un altaveu petit */
        if (q->amp != 1) x = bq(&eq[3], bq(&eq[2], bq(&eq[1], bq(&eq[0], x))));
        if (tz && p == P_BRUTA) { float a = fm_fabsf(x); sag += (a - sag) * (a > sag ? .02f : .00009f); x *= 1 + amt * .8f * fm_maxf(0, .12f - sag) * 8; }
        if (cwet > .001f) { y = amp1(q->amp == 1 ? x : x * 1.6f); x = x * (1 - cwet * (q->amp == 1 ? 1 : .6f)) + y * cwet * (q->amp == 1 ? 1 : .5f); }
        tlp += (x - tlp) * tc; x = tlp * tr * cgain; if (tz && p == P_BRUTA) x *= 1 - .55f * amt * fm_minf(1, sag * 4); if (amt > .001f) x = trash(x, amt, dly0 + (dly1 - dly0) * (float)k * (1.0f / CH)) * GG[p]; y = sat(d[k] * ddr) * dgn; dlp += (y - dlp) * dtc; y = dlp; dm = fm_maxf(dm, fm_fabsf(y));
        dd = (float)echo[(ew - 15700) & 16383] * 3.0517578e-5f; eds += (dd - eds) * .4f; echo[ew] = (int16_t)(fm_clampf(x * dl + le[k] + y * dn[2] * .5f + eds * .3f, -.99f, .99f) * 32767); ew = (ew + 1) & 16383; x += dd;
        s = x * sr + y * dn[3];
        { float gt = bq(&gq[2], bq(&gq[1], bq(&gq[0], bg[k]))) * BGG, bx = bq(&xq[1], bq(&xq[0], sat(bb[k] * 2.4f + .12f) * .55f - .066f)) * BXG; s += gt * .16f + bx * .04f + ls[k]; x += gt + bx + lo[k];
          if (ch_on || bact) { float el = bq(&hq[1], bq(&hq[0], be[k])), stl = bq(&sq[1], bq(&sq[0], sat(bs[k] * 1.5f))) * BSG, co = bq(&cq, bc[k]) * BCG, bn = bq(&jq[1], bq(&jq[0], bj[k])) * BJG;
            el = bq(&hq[3], bq(&hq[2], sat((sat(el * 4.2f + .18f) - .178f) * 2.0f))) * BEG; x += el + stl + co + bn; s += el * .10f + stl * .45f + co * .7f + bn * .2f; } }
        o0 = rl[0] += (rv0[r0] - rl[0]) * .38f; o1 = rl[1] += (rv1[r1] - rl[1]) * .38f; o2 = rl[2] += (rv2[r2] - rl[2]) * .38f; o3 = rl[3] += (rv3[r3] - rl[3]) * .38f;
        sum = .5f * (o0 + o1 + o2 + o3); rv0[r0] = s + .8f * (o0 - sum); rv1[r1] = s + .8f * (o1 - sum); rv2[r2] = s + .8f * (o2 - sum); rv3[r3] = s + .8f * (o3 - sum);
        if (++r0 >= 1423) r0 = 0; if (++r1 >= 1811) r1 = 0; if (++r2 >= 2333) r2 = 0; if (++r3 >= 3163) r3 = 0;
        x += y; L[k] = lim(x + .6f * (o0 + o2)); R[k] = lim(x + .6f * (o1 + o3)); pk = fm_maxf(pk, fm_fabsf(L[k]));
      } dr_level = fm_maxf(dr_level * .95f, dm); }
    px_level = fm_maxf(px_level * .97f, pk);
    for (i = 0; i < 4; i++) if (!(fm_fabsf(rl[i]) < 100)) { memset(rv0, 0, sizeof rv0); memset(rv1, 0, sizeof rv1); memset(rv2, 0, sizeof rv2); memset(rv3, 0, sizeof rv3); rl[0] = rl[1] = rl[2] = rl[3] = 0; }
}
