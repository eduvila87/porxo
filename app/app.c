/* SPDX-License-Identifier: MPL-2.0 */
/* PORXO: country i americana trash per a l'M-VAVE FM-1.
 * PRESETS instrument · SELECT ritme · ALGORITHM to del cor · K1 BRUT · K2 segons l'instrument · K3 ECO · K4 SALA
 * PLAY ritme · ARP roll · LFO vibrato · GLO tempo (tocs, o mantingut + SELECT) · OCT · SAVE desa · HOME silenci */
#include "fastmath.h"
#include "dsp.h"
#include "art.h"

#define SET_MAGIC 0x50585236u
typedef struct { uint32_t magic; uint8_t pre, groove, key, bpm, vib, arp; int8_t oct[NPRE]; uint8_t k[NPRE][4]; uint8_t gest_off, banda, roda, facil, punt, en; } settings_t;
static settings_t set;
static uint8_t set_dirty, first_run;
static const char *const PNAME[NPRE] = {"Guitarra bruta","Guitarra trencada","Guitarra neta","Acústica","Dotze cordes","Pedal steel","Steel bruta","Dobro",
    "Violí","Violí aspre","Pizzicato","Banjo","Banjo EBow","Banjo rasguejat","Cor suau","Cor obert","Piano vell","Contrabaix","Orgue de combo","Bateria"};
/* catala de serie; EDIT aguantat passa a l'angles */
#define T(ca, eng) (set.en ? (eng) : (ca))
static const char *const PNAME_E[NPRE] = {"Busted guitar","Broken guitar","Clean guitar","Acoustic","Twelve string","Pedal steel","Dirty steel","Dobro",
    "Fiddle","Rough fiddle","Pizzicato","Banjo","EBow banjo","Strummed banjo","Soft choir","Open choir","Old piano","Upright bass","Combo organ","Drums"};
/* els que es poden triar, en ordre (els altres del motor son retirats) */
#define NVIS 15
static const uint8_t VIS[NVIS] = {P_BRUTA, P_TRENC, P_NETA, P_ACO, P_STEEL, P_STBRUT, P_ASPRE, P_BANJO, P_RASG, P_OOH, P_AAH, P_PIANO, P_BAIX, P_ORGUE, P_BAT};
static int vis_of(int p) { int i; for (i = 0; i < NVIS; i++) if (VIS[i] == p) return i; return -1; }
static const char *const K2NAME[] = {"TO","BEND","ARC","ATAC","NAS"};
static const char *const K2NAME_E[] = {"TONE","BEND","BOW","ATTACK","NOSE"};
static const char *const GNAME_E[NGR] = {"Lo-fi","Fat rock","Brushes, ballad","Brushes, train","Waltz","Drum machine","Boom-chicka","Two-step","Barroom shuffle","Bluegrass","Ballad 6/8","Dragging rock"};
static const char *const GNAME[NGR] = {"Lo-fi","Rock gros","Escombretes, balada","Escombretes, tren","Vals","Caixa de ritmes","Boom-chicka","Two-step","Shuffle de bar","Bluegrass","Balada 6/8","Rock arrossegat"};
static const char *const RNAME[NRO] = {"Dos acords","Mig to avall","Festa acabada","Carretera","Himne","Guia i resposta","Riu avall","Quasi res","Tres acords","Vals de poble","Blues de bar","Mala sort"};
static const char *const RNAME_E[NRO] = {"Two chords","Half step down","Party's over","Highway","Hymn","Call and answer","Downriver","Hardly a thing","Three chords","Village waltz","Barroom blues","Bad luck"};
static const char *const CHQ[4] = {"", "m", "m7", "2"};
/* punts de partida: ritme, tempo, roda, to, instrument */
#define NPU 10
typedef struct { const char *n, *e; uint8_t g, bpm, ro, key, pre; } punt_t;
static const punt_t PUNT[NPU] = {
    {"Rellotge parat", "Stopped clock", 11, 80, 1, 10, P_BRUTA}, {"Fer broma", "Only kidding", 0, 92, 0, 2, P_STEEL}, {"Lloga un Ferrari", "Rental car", 1, 105, 2, 0, P_BRUTA}, {"Diumenge a la nit", "Sunday night", 2, 70, 3, 5, P_ASPRE},
    {"Arbre familiar", "Family tree", 2, 74, 5, 9, P_RASG}, {"Himne de porxo", "Porch hymn", 10, 88, 4, 7, P_OOH}, {"Riu avall", "Downriver", 0, 72, 6, 2, P_PIANO}, {"Quasi res", "Hardly a thing", 4, 84, 7, 7, P_BANJO},
    {"Tren de nit", "Night train", 6, 110, 8, 7, P_ASPRE}, {"Final de festa", "Last dance", 4, 98, 9, 0, P_ORGUE}};
static const char *const KEYN[12] = {"DO","DO#","RE","MIb","MI","FA","FA#","SOL","LAb","LA","SIb","SI"};
static const char *const KEYN_E[12] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static const uint8_t NCORD[NPRE] = {6,6,6,6,12,10,10,6,4,4,4,5,5,5,0,0,0,4,0,0};
#define K_BG RGB(20,14,20)
#define K_WOOD RGB(74,38,30)
#define K_DK RGB(30,17,22)
#define K_OR RGB(238,92,40)
#define K_CR RGB(255,222,160)
#define K_LB RGB(206,170,136)
#define K_OFF RGB(82,54,50)
#define K_STR RGB(120,84,66)

/* -------------------------------------------------------------- audio --- */
static float gnow;
static void midi_in(void)
{
    uint32_t pkt; int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t s = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (s == 0x90u && d2) px_push(1, d1, d2); else if (s == 0x80u || s == 0x90u) px_push(0, d1, 0);
    }
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float L[CH] PLAT_POOL, R[CH] PLAT_POOL; float g = (float)master_q12 / 4096.0f * 8300000.0f; uint32_t i, k;
    midi_in();
    for (i = 0; i + CH <= n; i += CH) {
        px_block(L, R);
        for (k = 0; k < CH; k++) { gnow += (g - gnow) * .004f; lr[2 * (i + k)] = (int32_t)(L[k] * gnow); lr[2 * (i + k) + 1] = (int32_t)(R[k] * gnow); }
    }
}
void app_panic(void)
{
    int i; for (i = 0; i < NV; i++) V[i].on = 0; for (i = 0; i < 12; i++) DV[i].s = 0;
    st.play = 0; nheld = 0; phr_on = 0; rec = R_NO; memset(echo, 0, sizeof echo); memset(rv0, 0, sizeof rv0); memset(rv1, 0, sizeof rv1); memset(rv2, 0, sizeof rv2); memset(rv3, 0, sizeof rv3);
}
void app_overload(void) { px_overload(); }
static void push_state(void)
{
    int i; for (i = 0; i < 4; i++) { st.k[i] = set.k[set.pre][i]; st.dk[i] = set.k[P_BAT][i]; }
    st.pre = set.pre; st.groove = set.groove; st.key = (int8_t)set.key; st.bpm = set.bpm; st.vib = set.vib; st.arp = set.arp; st.gest = !set.gest_off; if (st.banda != set.banda || st.roda != set.roda) { st.roda = set.roda; st.banda = set.banda; band_reset = 1; }
}
static void settings_load(void)
{
    int i, j, ok = plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set && set.magic == SET_MAGIC && set.punt < NPU && set.en < 2 && set.pre < NPRE && vis_of(set.pre) >= 0 && set.groove < NGR && set.roda < NRO && set.key < 12 && set.bpm >= 40 && set.bpm <= 220;
    for (i = 0; ok && i < NPRE; i++) { if (set.oct[i] < -2 || set.oct[i] > 2) ok = 0; for (j = 0; j < 4; j++) if (set.k[i][j] > 100) ok = 0; }
    first_run = (uint8_t)!ok; if (!ok) { memset(&set, 0, sizeof set); set.magic = SET_MAGIC; set.key = 7; set.bpm = GBPM[0]; set.vib = 1;
        for (i = 0; i < NPRE; i++) for (j = 0; j < 4; j++) set.k[i][j] = PRE[i].def[j]; set.oct[P_BAIX] = -2; set.oct[P_RASG] = 0; }
}
static void tape_load(void)
{
    int p, l; for (p = 0; p < 2; p++) {
        tape_t *t = &TP[p]; int ok = plat_store_load(OBJ_TAPE_A + (uint32_t)p, t, sizeof *t) == (int)sizeof *t && t->magic == TAPE_MAGIC && t->nl <= NLAY && t->len <= 16 && (!t->nl || t->len);
        for (l = 0; ok && l < t->nl; l++) if (t->l[l].pre >= NPRE || t->l[l].n > NTEV || t->l[l].key > 11 || t->l[l].k[0] > 100 || t->l[l].k[1] > 100 || t->l[l].k[2] > 100 || t->l[l].k[3] > 100) ok = 0;
        if (!ok) { memset(t, 0, sizeof *t); t->magic = TAPE_MAGIC; }
    }
}
void app_init(void) { settings_load(); tape_load(); push_state(); px_init(); }

/* --------------------------------------------------------------- pantalla --- */
static struct { char msg[2][24]; uint32_t msg_until, keys, btn, boot0, tap[4], glo_used, fx_used, seq_t, rec_t, cas_until, home_t, cpu_pk, edit_t; uint8_t ntap, note[NKEYS], redraw, booting, enc_hot[4]; uint32_t hot_t[4]; float phase, amp; } ui;
/* text amb accents: la lletra de sota i l'accent dibuixat a sobre. L'accent s'aguanta damunt de l'alcada de x */
typedef struct { const felucca_font_t *f; int8_t xh, cap, s; } fnt_t;
static const fnt_t F_L = {&FONT_L, 0, 0, 2}, F_M = {&FONT_M, 0, 0, 2}, F_S = {&FONT_S, 0, 0, 1}, F_B = {&FONT_B, 0, 0, 1};
static uint32_t uch(const char **p, int *acc)      /* un caracter: la lletra i 0 res, 1 obert, 2 tancat */
{
    uint32_t c = (uint8_t)*(*p)++, d; *acc = 0; if (c < 0x80u) return c;
    d = (uint8_t)*(*p)++;
    switch (d) { case 0xA0: *acc = 1; return 'a'; case 0xA8: *acc = 1; return 'e'; case 0xA9: *acc = 2; return 'e'; case 0xAD: *acc = 2; return 'i'; case 0xB2: *acc = 1; return 'o'; case 0xB3: *acc = 2; return 'o'; case 0xBA: *acc = 2; return 'u'; }
    return '?';
}
static int32_t ct_w(const fnt_t *F, const char *s) { int a; char t[2] = {0, 0}; int32_t w = 0; while (*s) { t[0] = (char)uch(&s, &a); w += text_w(F->f, t); } return w; }
static int32_t ct(int32_t x, int32_t y, const fnt_t *F, const char *s, uint16_t c, uint16_t bg)
{
    int a; char t[2] = {0, 0};
    while (*s) {
        int32_t w, i, j; t[0] = (char)uch(&s, &a); w = text_w(F->f, t); cv_text(x, y, F->f, t, c);
        if (a) {
            int32_t top = -1, cx = x + w / 2 - (F->s > 1), z = F->s;
            if (t[0] == 'i') {               /* el punt fora: les files plenes de dalt fins al primer buit */
                int32_t r = 0, seen = 0; for (j = 0; j < 40; j++) { int on = 0; for (i = x; i < x + w; i++) if (i >= 0 && i < (int32_t)cv_w && y + j < (int32_t)cv_h && cv_px[(uint32_t)(y + j) * cv_w + (uint32_t)i] != swap16(bg)) on = 1; if (on) seen = 1; else if (seen) { r = j; break; } }
                cv_rect(x, y, w, r, bg);
            }
            for (j = 0; j < 40 && top < 0; j++) for (i = x; i < x + w; i++) if (y + j < (int32_t)cv_h && cv_px[(uint32_t)(y + j) * cv_w + (uint32_t)i] != swap16(bg)) { top = y + j; break; }
            for (i = 0; i < 3 * z; i++) cv_rect(cx + (a == 2 ? i - z : z - i), top - 2 - z - i, z + 1, z, c);
        }
        x += w;
    }
    return x;
}
static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void num(char *d, int v) { char t[8]; int n = 0; while (*d) d++; do t[n++] = (char)('0' + v % 10); while ((v /= 10) && n < 7); while (n) *d++ = t[--n]; *d = 0; }
void app_say(const char *a, const char *b)
{
    int i; for (i = 0; i < 23 && a && a[i]; i++) ui.msg[0][i] = a[i]; ui.msg[0][i] = 0; for (i = 0; i < 23 && b && b[i]; i++) ui.msg[1][i] = b[i]; ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1200u; ui.redraw = 1;
}
static void unrle(const uint8_t *d, uint32_t n, int32_t y0, int32_t h)   /* el porxo, 120 x 120 doblat, files y0.. */
{
    uint32_t i, p = 0; int32_t r;
    for (i = 0; i < n; i++) {
        uint32_t c = d[i] & 31u, m = d[i] >> 5; if (!m) m = d[++i];
        while (m--) { int32_t x = (int32_t)(p % 120u) * 2, y = (int32_t)(p / 120u) * 2 - y0; if (y >= 0 && y < h) for (r = 0; r < 2; r++) { cv_pset(x, y + r, ART_PAL[c]); cv_pset(x + 1, y + r, ART_PAL[c]); } p++; }
    }
}
static const uint8_t LET[5][7] = {{30,17,17,30,16,16,16},{14,17,17,17,17,17,14},{30,17,17,30,20,18,17},{17,10,4,4,4,10,17},{14,17,17,17,17,17,14}};
static void boot_draw(uint32_t t)
{
    static uint32_t last = 99; uint32_t f = t / 70u, i, r, q, b, nl; int on; static const uint32_t OFF = 0x4D37u;   /* parpelleig */
    on = f >= 18u || (f < 16u && !(OFF >> f & 1u)); if (f == last) return; last = f;
    nl = f < 14u ? 0u : f - 13u; if (nl > 5u) nl = 5u;
    for (b = 0; b < 2u; b++) {
        int32_t y0 = (int32_t)b * 120, mx, my;
        cv_begin(240, 120, C_BLACK); unrle(on ? ART_ON : ART_OFF, on ? sizeof ART_ON : sizeof ART_OFF, y0, 120);
        if (on) { mx = 120 + (int32_t)(18 * fm_cosf((float)f * .7f)); my = 70 + (int32_t)(10 * fm_sinf((float)f * 1.19f)) - y0; cv_rect(mx, my, 2, 2, K_CR); cv_rect(mx - 2, my - 2, 2, 2, K_CR); cv_rect(mx + 2, my - 2, 2, 2, K_CR); }
        for (i = 0; i < nl; i++) for (r = 0; r < 7u; r++) for (q = 0; q < 5u; q++) if (LET[i][r] >> (4u - q) & 1u) {
            int32_t x = 30 + (int32_t)(i * 6u + q) * 6, y = 190 + (int32_t)r * 6 - y0; cv_rect(x + 2, y + 2, 6, 6, RGB(12,8,14)); }
        for (i = 0; i < nl; i++) for (r = 0; r < 7u; r++) for (q = 0; q < 5u; q++) if (LET[i][r] >> (4u - q) & 1u) {
            int32_t x = 30 + (int32_t)(i * 6u + q) * 6, y = 190 + (int32_t)r * 6 - y0; cv_rect(x, y, 6, 6, on ? K_CR : RGB(150,110,86)); }
        cv_blit(0, (uint32_t)y0);
    }
}
static float at2(float y, float x)       /* graus, prou fi per dibuixar */
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), m = fm_maxf(ax, ay), r = m > 0 ? fm_minf(ax, ay) / m : 0, a = r * (57.3f - 15.6f * fm_fabsf(r) + 3.3f * r);
    if (ay > ax) a = 90 - a; if (x < 0) a = 180 - a; return y < 0 ? -a : a;
}
static void arc(int32_t cx, int32_t cy, float v, uint16_t c)
{
    int32_t x, y;                                     /* de 135 a 405 graus */
    for (y = -16; y <= 16; y++) for (x = -16; x <= 16; x++) {
        int32_t r = x * x + y * y; float a; if (r > 250 || r < 118) continue;
        a = at2((float)y, (float)x); if (a < 90) a += 360; a -= 135; if (a < 0 || a > 270) continue;
        cv_pset(cx + x, cy + y, a <= v * 270 ? c : K_OFF);
    }
}
static void cassette(uint32_t now)                 /* un casset vell: la bobina s'omple amb la volta i una ratlla per capa */
{
    const char *const RT[3] = {"", T("ESPERA'T", "WAIT"), T("GRAVANT", "RECORDING")}; const tape_t *t = &TP[part]; int32_t i, j, x, y; float q = t->len ? ((float)(barn % t->len) + pos / (float)bar_len) / (float)t->len : 0, ph = st.play ? (float)now * -.0006f : 0;
    char s[16]; uint32_t k;
    cv_rect(12, 1, 104, 50, K_OFF); cv_rect(14, 3, 100, 46, K_CR); cv_rect(18, 6, 92, 14, K_OR); cv_rect(18, 17, 92, 2, K_WOOD); cv_rect(26, 23, 76, 20, K_DK); cv_rect(38, 45, 52, 4, K_OFF);
    for (i = 0; i < 2; i++) { int32_t cx = i ? 86 : 42, rr = 5 + (int32_t)(5 * (i ? q : 1 - q));
        for (y = -10; y <= 10; y++) for (x = -10; x <= 10; x++) { int32_t d = x * x + y * y; if (d <= rr * rr) cv_pset(cx + x, 33 + y, K_WOOD); if (d <= 16) cv_pset(cx + x, 33 + y, K_CR); }
        for (j = 0; j < 3; j++) { float a = ph + (float)j * .3333f; cv_rect(cx + (int32_t)(3.4f * fm_sin_turns(a) + 8.5f) - 8, 33 + (int32_t)(3.4f * fm_sin_turns(a + .25f) + 8.5f) - 8, 2, 2, K_DK); } }
    if (rec) { if (rec == R_ON || (now >> 8 & 1u)) cv_rect(128, 5, 9, 9, RGB(255,50,40)); ct(142, 1, &F_S, RT[rec], K_CR, K_BG); } else ct(128, 1, &F_S, T("CINTA", "TAPE"), K_LB, K_BG);
    s[0] = 0; if (count_in) cat(s, "1, 2, 3..."); else if (t->len) { num(s, (int)(barn % t->len) + 1); cat(s, " / "); num(s, t->len); } else if (rec == R_ON) { num(s, (int)barn + 1); cat(s, T("  REC: PROU", "  REC: STOP")); } ct(128, 17, &F_S, s, K_LB, K_BG);
    for (k = 0; k < NLAY; k++) { int32_t w = k < t->nl ? 96 : rec == R_ON && k == t->nl ? (int32_t)(96 * q) : 0; cv_rect(128, 36 + (int32_t)k * 4, 96, 2, K_OFF); cv_rect(128, 36 + (int32_t)k * 4, w, 2, k < t->nl ? K_OR : RGB(255,50,40)); }
}
static void draw(int full)
{
    char t[40]; uint32_t now = plat_ms(), i; int32_t x, y, nc; const pre_t *q = &PRE[set.pre]; static int lastn = -1;
    if (full) {
        cv_begin(240, 100, K_BG); cv_rect(0, 0, 240, 28, K_WOOD);
        if (now < ui.msg_until) { x = ct(10, 6, &F_B, ui.msg[0], K_CR, K_WOOD); ct(x + 8, 6, &F_B, ui.msg[1], K_OR, K_WOOD); }
        else {
            ct(10, 6, &F_B, "PORXO", K_CR, K_WOOD); t[0] = 0; cat(t, (set.en ? KEYN_E : KEYN)[set.key]); cat(t, "  "); num(t, set.bpm); ct(230 - ct_w(&F_B, t), 6, &F_B, t, K_CR, K_WOOD);
            for (i = 0; i < NLAY; i++) cv_rect(62 + (int32_t)i * 7, 9, 5, 10, rec == R_ON && i == TP[part].nl ? RGB(255,50,40) : i < TP[part].nl ? K_OR : K_DK);
            ct(98, 6, &F_S, part ? T("TORNADA", "CHORUS") : T("ESTROFA", "VERSE"), part ? K_OR : K_LB, K_WOOD); (void)x;
        }
        t[0] = 0; if (vis_of(set.pre) < 9) cat(t, "0"); num(t, vis_of(set.pre) + 1); ct(12, 36, &F_B, t, K_OR, K_BG);
        if (set.banda) {
            t[0] = 0;
            if (ch_on) { int o = 230; cat(t, (set.en ? KEYN_E : KEYN)[(set.key + ch_nr) % 12]); cat(t, CHQ[ch_nq & 3]); o -= ct_w(&F_B, t); ct(o, 36, &F_B, t, K_LB, K_BG); o -= 13; for (i = 0; i < 4u; i++) cv_rect(o + (int32_t)i, 41 + (int32_t)i, 1, 8 - 2 * (int32_t)i, K_STR);
                t[0] = 0; cat(t, (set.en ? KEYN_E : KEYN)[(set.key + ch_r) % 12]); cat(t, CHQ[ch_q & 3]); ct(o - 8 - ct_w(&F_B, t), 36, &F_B, t, K_OR, K_BG); }
            ct(42, 36, &F_S, (set.en ? RNAME_E : RNAME)[set.roda], K_LB, K_BG);
        } else if (set.oct[set.pre]) { t[0] = 0; cat(t, set.oct[set.pre] < 0 ? "OCT -" : "OCT +"); num(t, set.oct[set.pre] < 0 ? -set.oct[set.pre] : set.oct[set.pre]); ct(230 - ct_w(&F_B, t), 36, &F_B, t, K_LB, K_BG); }
        { const fnt_t *F = ct_w(&F_L, (set.en ? PNAME_E : PNAME)[set.pre]) <= 220 ? &F_L : &F_M; ct(11, 60, F, (set.en ? PNAME_E : PNAME)[set.pre], K_CR, K_BG); }
        cv_blit(0, 0);
        cv_begin(240, 64, K_BG);
        for (i = 0; i < 4u; i++) { const char *nm = i == 0 ? (trashy(set.pre) ? "TRASH" : T("BRUT", "DIRT")) : i == 1 ? (set.en ? K2NAME_E : K2NAME)[q->k2] : i == 2 ? T("ECO", "ECHO") : T("SALA", "ROOM"); int32_t cx = 34 + (int32_t)i * 57; int hot = now - ui.hot_t[i] < 900u && ui.hot_t[i];
            arc(cx, 18, (float)set.k[set.pre][i] * .01f, hot ? K_CR : K_OR); if (hot) { t[0] = 0; num(t, set.k[set.pre][i]); nm = t; }
            cv_text(cx - text_w(&FONT_S, nm) / 2, 40, &FONT_S, nm, hot ? K_CR : K_LB); }
        cv_blit(0, 152);
        lastn = -1;
    }
    /* les cordes: vibren amb el so (les veus del cor i les tecles, com a ones) */
    ui.amp += (fm_minf(px_level * 1.4f, 1) - ui.amp) * .4f; ui.phase += .9f; if (ui.phase > 600) ui.phase -= 600;
    cv_begin(240, 52, K_BG); nc = NCORD[set.pre];
    if (rec || now < ui.cas_until) cassette(now); else if (nc) { int32_t h = nc > 6 ? 4 : 8, y0 = 26 - (nc - 1) * h / 2; for (i = 0; i < (uint32_t)nc; i++) { float a = fm_minf(1, vu[(i * 4u / (uint32_t)nc) & 3u] * 9) * (h > 4 ? 4.0f : 2.0f); int32_t py = 0; y = y0 + (int32_t)i * h;
        for (x = 12; x <= 228; x += 4) { float u = (float)(x - 12) / 216; int32_t yy = y + (int32_t)(a * fm_sin_turns(u * .5f) * fm_sin_turns(u * (float)(3 + i % 3u) + ui.phase * (.31f + .07f * (float)i)) + 64.5f) - 64; if (x > 12) cv_line(x - 4, py, x, yy, a > .4f ? K_OR : K_STR); py = yy; } } }
    else if (set.pre == P_BAT) { for (i = 0; i < 16u; i++) { int32_t z = 2 + (int32_t)(fm_fabsf(fm_sin_turns((float)i * .37f + ui.phase * .11f)) * 44 * fm_minf(1, dr_level * 3.4f)); cv_rect(13 + (int32_t)i * 13 + (int32_t)i / 2, 50 - z, 10, z, z > 6 ? K_OR : K_STR); } }
    else for (i = 0; i < 4u; i++) { float a = 2 + 13 * fm_minf(1, vu[i] * 7); int32_t py = 0; for (x = 12; x <= 228; x += 4) { float u = (float)(x - 12) / 216; int32_t yy = 26 + (int32_t)(a * fm_sin_turns(u * .5f) * fm_sin_turns(u * (1 + .5f * (float)i) - ui.phase * (.012f + .006f * (float)i)) + 64.5f) - 64; if (x > 12) cv_line(x - 4, py, x, yy, i == 0 ? K_OR : i == 1 ? K_CR : K_STR); py = yy; } }
    cv_blit(0, 100);
    { int nb = set.groove == 4 ? 3 : set.groove == 10 ? 2 : 4, b = (int)beat_now; if (full || b != lastn) { lastn = b; cv_begin(240, 24, K_DK);
        if (st.play) for (i = 0; i < 9u; i++) cv_rect(12 + (int32_t)i, 7 + (int32_t)i / 2, 1, 10 - (int32_t)i, RGB(120,200,120)); else cv_rect(12, 8, 8, 8, K_OFF);
        ct(28, 3, &F_S, (set.en ? GNAME_E : GNAME)[set.groove], st.play ? K_CR : K_LB, K_DK);
        for (i = 0; i < (uint32_t)nb; i++) cv_rect(232 - (int32_t)(nb - (int)i) * 12, 8, 8, 8, (int)i + 1 == b ? K_OR : K_OFF); cv_blit(0, 216); } }
}

/* ----------------------------------------------------------------- panell --- */
static void changed(void) { set_dirty = 1; push_state(); ui.redraw = 1; }
static void say_num(const char *a, int v) { char t[8] = ""; num(t, v); app_say(a, t); }
static void tap_tempo(uint32_t now)
{
    if (ui.ntap && now - ui.tap[(ui.ntap - 1) & 3] > 1600u) ui.ntap = 0;
    if (ui.ntap == 4) { ui.tap[0] = ui.tap[1]; ui.tap[1] = ui.tap[2]; ui.tap[2] = ui.tap[3]; ui.ntap = 3; }
    ui.tap[ui.ntap++] = now;
    if (ui.ntap >= 2) { uint32_t d = (now - ui.tap[0]) / (uint32_t)(ui.ntap - 1); if (d) { set.bpm = (uint8_t)clamp((int32_t)((60000u + d / 2u) / d), 40, 220); changed(); } }
    say_num("TEMPO", set.bpm);
}
/* notes facils: les blanques fan la pentatonica major del to, les negres la mateixa nota una octava amunt */
static int32_t easy(uint32_t k)
{
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, P5[5] = {0, 2, 4, 7, 9}; int32_t i, w = 0, up = 1, n = 41 + (set.key + 7) % 12;     /* tonica entre fa2 i mi3 */
    for (i = 0; i < 16; i++) if (WK[i] <= k) { w = i; up = WK[i] != k; }
    return n + 12 * (w / 5 + up) + P5[w % 5];
}
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, now = plat_ms(), lit; int32_t e;
    touch_poll(); keys = touch_keys();
    if (ui.booting && ((keys & ~ui.keys) || (btn & ~ui.btn))) ui.boot0 = now - 5000u;   /* qualsevol tecla salta l'entrada */
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) { int32_t n = (set.facil && set.pre != P_BAT ? easy(k) : 53 + (int32_t)k) + 12 * set.oct[set.pre]; while (set.pre == P_BAIX && n < 28) n += 12; uint32_t v = touch_vel(k); ui.note[k] = (uint8_t)n; px_push(1, (uint32_t)n, v); plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)n << 16 | v << 24, TO_USB); }
        else if (!(keys & bit) && (ui.keys & bit)) { px_push(0, ui.note[k], 0); plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)ui.note[k] << 16, TO_USB); }
    }
    if (ui.seq_t) {                                   /* SEQ: estrofa o tornada; aguantat, la frase de mostra */
        if (!(btn >> B_SEQ & 1u)) { ui.seq_t = 0; if (phr_on) phr_req = 2; else { part_want ^= 1u; app_say(part_want ? T("TORNADA", "CHORUS") : T("ESTROFA", "VERSE"), st.play ? T("ARA VE", "COMING UP") : ""); } }
        else if (now - ui.seq_t >= 700u) { ui.seq_t = 0; phr_req = 1; }
    }
    if (ui.rec_t) {                                   /* REC: grava una capa; aguantat, esborra l'ultima */
        if (!(btn >> B_REC & 1u)) { ui.rec_t = 0; rec_req = 1; ui.cas_until = now + 2500u; }
        else if (now - ui.rec_t >= 900u) { ui.rec_t = 0; rec_req = 2; ui.cas_until = now + 2500u; }
    }
    if (plat_cpu_pct() > ui.cpu_pk) ui.cpu_pk = plat_cpu_pct();
    if (ui.edit_t) {                                  /* EDIT: el so original; aguantat, l'idioma */
        if (!(btn >> B_EDIT & 1u)) { ui.edit_t = 0; for (e = 0; e < 4; e++) set.k[set.pre][e] = PRE[set.pre].def[e]; changed(); app_say(T("SO", "SOUND"), "ORIGINAL"); }
        else if (now - ui.edit_t >= 1200u) { ui.edit_t = 0; set.en ^= 1u; changed(); app_say(T("CATALA", "ENGLISH"), T("DESA-HO", "SAVE KEEPS IT")); }
    }
    if (ui.home_t) {                                  /* HOME aguantat: la feina del xip, ara i el maxim, i les veus que li deixem */
        if (!(btn >> B_HOME & 1u)) ui.home_t = 0;
        else if (now - ui.home_t >= 1200u) { char t[24] = ""; ui.home_t = 0; num(t, (int)plat_cpu_pct()); cat(t, "%  MAX "); num(t, (int)ui.cpu_pk); cat(t, "%  V"); num(t, vcap); app_say(T("XIP", "CHIP"), t); ui.cpu_pk = 0; }
    }
    if (rec_msg) { const char *const M[5] = {"", T("CAPA FETA", "LAYER DONE"), T("CINTA PLENA", "TAPE FULL"), T("NO HAS TOCAT RES", "NOTHING PLAYED"), T("CAPA ESBORRADA", "LAYER ERASED")}; app_say(M[rec_msg], ""); rec_msg = 0; ui.cas_until = now + 2500u; }
    if (tape_dirty) { tape_dirty = 0; set_dirty = 1; ui.redraw = 1; }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (k == B_GLO && !(btn & bit) && (ui.btn & bit) && !ui.glo_used) tap_tempo(now);
        if (k == B_FX && !(btn & bit) && (ui.btn & bit) && !ui.fx_used) { set.banda = (uint8_t)!set.banda; changed(); app_say(set.banda ? (set.en ? RNAME_E : RNAME)[set.roda] : T("BANDA", "BAND"), set.banda ? "" : T("NO", "OFF")); }
        if (!(btn & bit) || (ui.btn & bit)) continue;
        switch (k) {
        case B_GLO: ui.glo_used = 0; break;
        case B_FX: ui.fx_used = 0; break;
        case B_ENV: set.facil = (uint8_t)!set.facil; changed(); app_say(T("TECLES", "KEYS"), set.facil ? T("FACILS", "EASY") : T("NORMALS", "NORMAL")); break;
        case B_PLAY: st.play = st.play == 0 ? 1 : st.play == 1 ? 2 : 0; if (st.play == 2) app_say(T("FINAL", "ENDING"), ""); ui.redraw = 1; break;      /* un toc, el final; un altre, prou */
        case B_OCTDN: case B_OCTUP: e = clamp(set.oct[set.pre] + (k == B_OCTUP ? 1 : -1), -2, 2); if (e != set.oct[set.pre]) { set.oct[set.pre] = (int8_t)e; changed(); } break;
        case B_ARP: set.arp = (uint8_t)!set.arp; changed(); app_say("ROLL", set.arp ? T("SI", "ON") : T("NO", "OFF")); break;
        case B_LFO: set.vib = (uint8_t)!set.vib; changed(); app_say("VIBRATO", set.vib ? T("SI", "ON") : T("NO", "OFF")); break;
        case B_HOME: { uint32_t i; for (i = 0; i < 127u; i++) if (i < NKEYS && (keys >> i & 1u)) px_push(0, ui.note[i], 0); st.play = 0; phr_req = 2; st_newpre = 1; ui.home_t = now | 1u; app_say(T("SILENCI", "SILENCE"), ""); } break;
        case B_SAVE: if (rec == R_NO && plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 && plat_store_save(OBJ_TAPE_A, &TP[0], sizeof TP[0]) == 0 && plat_store_save(OBJ_TAPE_B, &TP[1], sizeof TP[1]) == 0) { set_dirty = 0; app_say(T("DESAT", "SAVED"), ""); } else app_say(T("NO S'HA DESAT", "SAVE FAILED"), ""); break;
        case B_SEL: set.gest_off = (uint8_t)!set.gest_off; changed(); app_say(T("GEST", "GESTURE"), set.gest_off ? T("NO", "OFF") : T("SI", "ON")); break;
        case B_SEQ: ui.seq_t = now | 1u; break;
        case B_REC: ui.rec_t = now | 1u; break;
        case B_EDIT: ui.edit_t = now | 1u; break;
        default: break;
        }
    }
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0) continue;
        if (k == EN_PRESET && (btn >> B_FX & 1u)) {       /* FX aguantat i PRESETS: un punt de partida */
            const punt_t *q; ui.fx_used = 1; set.punt = (uint8_t)(((int32_t)set.punt + e % NPU + NPU) % NPU); q = &PUNT[set.punt];
            set.groove = q->g; set.bpm = q->bpm; set.roda = q->ro; set.key = q->key; set.pre = q->pre; set.banda = set.facil = 1; changed(); app_say(T(q->n, q->e), "");
        } else if (k == EN_PRESET) { set.pre = VIS[(vis_of(set.pre) + e % NVIS + NVIS) % NVIS]; changed(); ui.msg_until = 0; }
        else if (k == EN_SELECT && (btn >> B_GLO & 1u)) { ui.glo_used = 1; set.bpm = (uint8_t)clamp(set.bpm + e, 40, 220); changed(); say_num("TEMPO", set.bpm); }
        else if (k == EN_SELECT && (btn >> B_FX & 1u)) { ui.fx_used = 1; set.roda = (uint8_t)(((int32_t)set.roda + e % NRO + NRO) % NRO); set.banda = 1; changed(); app_say((set.en ? RNAME_E : RNAME)[set.roda], ""); }
        else if (k == EN_SELECT) { set.groove = (uint8_t)(((int32_t)set.groove + e % NGR + NGR) % NGR); set.bpm = GBPM[set.groove]; changed(); }
        else if (k == EN_ALGO) { set.key = (uint8_t)(((int32_t)set.key + e % 12 + 12) % 12); changed(); app_say(T("TO", "KEY"), (set.en ? KEYN_E : KEYN)[set.key]); }
        else { uint32_t i = k - EN_K1; set.k[set.pre][i] = (uint8_t)clamp(set.k[set.pre][i] + e * 3, 0, 100); ui.hot_t[i] = now; changed(); }
    }
    ui.keys = keys; ui.btn = btn; plat_glow(1);
    lit = btn | (set_dirty ? 1u << B_SAVE : 0u) | (st.play ? 1u << B_PLAY : 0u) | (set.arp ? 1u << B_ARP : 0u) | (set.vib ? 1u << B_LFO : 0u) | (phr_on || part ? 1u << B_SEQ : 0u) | (rec == R_ON || (rec == R_ARM && (now >> 7 & 1u)) ? 1u << B_REC : 0u) | (set.gest_off ? 0u : 1u << B_SEL) | (set.banda ? 1u << B_FX : 0u) | (set.facil ? 1u << B_ENV : 0u); plat_leds(lit, keys);
}
void app_input_only(void) { input(); }
void app_ui_init(void) { touch_on(1); lcd_fill(0, 0, 240, 240, C_BLACK); ui.booting = 1; ui.boot0 = plat_ms(); }
void app_frame(void)
{
    static uint32_t last, lc, lp; uint32_t now = plat_ms(), i, c = ch_on ? 1u | (uint32_t)ch_r << 1 | (uint32_t)ch_m << 5 | (uint32_t)ch_nr << 8  : 0; int full;
    input();
    if (ui.booting) { if (now - ui.boot0 < 2300u) { boot_draw(now - ui.boot0); return; } ui.booting = 0; ui.redraw = 1; if (first_run) { app_say("ENGLISH?", "HOLD EDIT"); ui.msg_until = now + 6000u; first_run = 0; } }
    if (ui.msg_until && now >= ui.msg_until) { ui.msg_until = 0; ui.redraw = 1; }
    for (i = 0; i < 4u; i++) if (ui.hot_t[i] && now - ui.hot_t[i] >= 900u) { ui.hot_t[i] = 0; ui.redraw = 1; }
    c |= (uint32_t)part << 16 | (uint32_t)TP[part].nl << 17 | (uint32_t)rec << 20 | (uint32_t)ch_q << 22 | (uint32_t)ch_nq << 24; if (c != lc || st.play != lp) { lc = c; lp = st.play; ui.redraw = 1; }
    full = ui.redraw; ui.redraw = 0; if (!full && now - last < 40u) return; last = now; draw(full);
}
#ifdef PLAT_HOST
int app_expect(const char *w, int *g)
{
    int i, n = 0; for (i = 0; i < NV; i++) n += V[i].on;
    if (!strcmp(w, "pre")) *g = set.pre; else if (!strcmp(w, "groove")) *g = set.groove; else if (!strcmp(w, "bpm")) *g = set.bpm; else if (!strcmp(w, "voices")) *g = n; else if (!strcmp(w, "play")) *g = st.play;
    else if (!strcmp(w, "en")) *g = set.en; else if (!strcmp(w, "rec")) *g = rec; else if (!strcmp(w, "nl")) *g = TP[part].nl; else if (!strcmp(w, "part")) *g = part; else if (!strcmp(w, "len")) *g = TP[part].len; else if (!strcmp(w, "banda")) *g = set.banda; else if (!strcmp(w, "roda")) *g = set.roda; else if (!strcmp(w, "key")) *g = set.key; else if (!strcmp(w, "k1")) *g = set.k[set.pre][0]; else if (!strcmp(w, "dirty")) *g = set_dirty; else return 0; return 1;
}
#endif
#ifdef PLAT_WEB                      /* per a la pagina: plat_host.c buida __attribute__ mentre inclou l'app */
#pragma push_macro("__attribute__")
#undef __attribute__
__attribute__((used, visibility("default"))) int porxo_state(void) { return vis_of(set.pre) | set.groove << 8 | (st.play != 0) << 16 | (set.banda ? set.roda + 1 : 0) << 18 | set.facil << 22 | part_want << 23 | rec << 24 | TP[part].nl << 26 | set.gest_off << 17; }
__attribute__((used, visibility("default"))) int porxo_punt(void) { return set.punt; }
#pragma pop_macro("__attribute__")
#endif
