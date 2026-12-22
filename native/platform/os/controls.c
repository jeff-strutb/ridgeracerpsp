/* controls.c: the page on which the player assigns keys and controller buttons. It opens over anything the
 * game shows, which stands still behind it (os.c), and has keys of its own: the arrows, Enter, Escape and
 * Delete, or a controller's cross and lower, right and left button. */
#include <math.h>

#include "host/host.h"
#include "os/os_int.h"
#include "rr/rr_view.h"

static int s_open, s_row, s_col, s_wait;        /* s_wait: the next key or button goes to the place chosen */
static int s_acts[32], s_nacts;                 /* the actions listed; after them the defaults */
static int s_top;                               /* the first row that fingers see */
/* For fingers the rows are as high as one, and as many as fit; the field of view, which has no key here, stands
   above them. An upright window has a narrower page, larger, with more of them or all. */
enum { FOV_WIDE = 48 };                         /* the two buttons of the field of view */
typedef struct Page {
    float k, mid;                               /* os_ui_page */
    float top;                                  /* the title's */
    float name, col, wide, end;                 /* the names, the two columns and their width, the lines' end */
    float less, more, fov, rows, step;
    int seen;
} Page;

static Page page(void)
{
    const RrView *v = rr_view();
    Page p = { 1, 136, 10, 70, 200, 110, 436, 262, 382, 34, 64, 23, 7 };

    if (v->tall) {
        float w, room;
        p.k = os_ui_page_scale();
        w = 480 / p.k - 28;
        p.top = 136 + (v->safe_y0 - 136) / p.k + 10;
        p.name = 240 - w / 2 + 6;
        p.end = 240 + w / 2 - 4;
        p.wide = (w - 10 - 10) * 0.32f;
        p.col = p.end - 6 - 10 - p.wide * 2;
        p.more = p.end - 6 - FOV_WIDE;
        p.less = p.more - 120;
        p.fov = p.top + 24;
        p.rows = p.top + 54;
        /* the way back and the other button are below (touch.c) */
        room = 136 + (v->safe_y1 - 47 - os_touch_points(48 + 6) - 136) / p.k - p.rows;
        p.step = fminf(fmaxf(room / (float)(s_nacts + 1), 23), 32);
        p.seen = (int)(room / p.step + 0.01f);
        p.seen = p.seen > s_nacts + 1 ? s_nacts + 1 : p.seen;
    }
    return p;
}

int os_controls_open(void) { return s_open; }

void os_controls_begin(void)
{
    int i;
    s_nacts = 0;
    for (i = 0; i < os_bind_count() && s_nacts < RR_COUNT(s_acts); i++)
        if (strncmp(os_bind_name(i), "stick_", 6) != 0)         /* (the stick itself, unless keys.cfg says else) */
            s_acts[s_nacts++] = i;
    s_row = s_col = s_wait = s_top = 0;
    s_open = 1;
    os_ui_flush();
}

static void take_next(void)
{
    int vk = os_ui_raw_key();
    unsigned pad = os_ui_raw_pad();

    if (vk == 0x1B || (s_col == 0 && pad)) {    /* Escape, or the other device: as it was */
        s_wait = 0;
    } else if (s_col == 0 && vk && vk != 0x70 && vk != 0x7A) {   /* F1 is this page's, F11 the window's */
        char label[64];
        os_bind_set(s_acts[s_row], 0, vk);
        os_bind_label(s_acts[s_row], 0, label, sizeof label);
        if (label[0] == '-')                    /* a key without a name cannot be kept */
            os_bind_set(s_acts[s_row], 0, 0);
        s_wait = 0;
    } else if (s_col == 1 && pad) {
        os_bind_set(s_acts[s_row], 1, (int)(pad & (~pad + 1)));
        s_wait = 0;
    }
}

/* A tap on the page: 1 when it chose what cross would act on. */
static int tapped(void)
{
    const Page p = page();
    float x, y;
    int row;

    if (!os_ui_tap(&x, &y))
        return 0;
    os_ui_on_page(p.k, p.mid, &x, &y);
    if (s_wait) {                       /* no button came: as it was */
        s_wait = 0;
        return 0;
    }
    if (y >= p.fov - 4 && y < p.rows - 2) {
        if (x >= p.less - 6 && x < p.less + FOV_WIDE + 6)
            os_view_fov_step(-1);
        else if (x >= p.more - 6 && x < p.more + FOV_WIDE + 6)
            os_view_fov_step(1);
        else if (x > p.less && x < p.more)
            os_view_fov_step(0);
        return 0;
    }
    row = s_top + (int)((y - p.rows) / p.step);
    if (y < p.rows || row >= s_top + p.seen || row > s_nacts || x < p.name - 10 || x > p.end + 14)
        return 0;
    s_row = row;
    if (x >= p.col)
        s_col = x >= p.col + p.wide + 5;
    return x >= p.col || row == s_nacts;  /* on an action's name: only chosen */
}

/* A finger's step: a swipe up or down turns most of a page, and the list ends at its ends. */
static uint32_t touch_step(uint32_t b)
{
    int seen = page().seen, turn = b & OS_PAD_DOWN ? seen - 1 : b & OS_PAD_UP ? 1 - seen : 0, last = s_nacts + 1 - seen;

    if (tapped())
        return b | OS_PAD_CROSS;
    if (s_wait) {
        if (b & OS_PAD_CIRCLE)
            s_wait = 0;
        return 0;
    }
    if (turn) {
        s_top += turn;
        s_top = s_top < 0 ? 0 : s_top > last ? last : s_top;
        s_row = s_row < s_top ? s_top : s_row >= s_top + seen ? s_top + seen - 1 : s_row;
    }
    return b & ~(uint32_t)(OS_PAD_UP | OS_PAD_DOWN);
}

void os_controls_step(void)
{
    uint32_t b = os_ui_pressed();
    int rows = s_nacts + 1;

    if (os_touch_active())
        b = touch_step(b);
    if (s_wait) {
        take_next();
        return;
    }
    if (os_ui_raw_key() == 0x70 || (b & OS_PAD_CIRCLE)) {
        os_bind_save();
        s_open = 0;
        return;
    }
    if (b & OS_PAD_UP)
        s_row = (s_row + rows - 1) % rows;
    if (b & OS_PAD_DOWN)
        s_row = (s_row + 1) % rows;
    if (b & (OS_PAD_LEFT | OS_PAD_RIGHT))
        s_col ^= 1;
    if (b & OS_PAD_CROSS) {
        if (s_row == s_nacts)
            os_bind_defaults();
        else
            s_wait = 1;
    } else if ((b & OS_PAD_SQUARE) && s_row < s_nacts) {
        os_bind_set(s_acts[s_row], s_col, 0);
    }
}

/* ---- its looks ---- */
enum { T_TITLE, T_KEY, T_PAD, T_PRESS, T_DEFAULTS, T_CHOOSE, T_CLEAR, T_BACK, T_FOV, T_COUNT };
static const char *const k_text[T_COUNT][5] = {
    [T_TITLE] = { "Controls", "Commandes", "Controles", "Steuerung", "Comandi" },
    [T_KEY] = { "Keyboard", "Clavier", "Teclado", "Tastatur", "Tastiera" },
    [T_PAD] = { "Controller", "Manette", "Mando", "Controller", "Controller" },
    [T_PRESS] = { "Press...", "Appuyez...", "Pulsa...", "Drücken...", "Premi..." },
    [T_DEFAULTS] = { "Defaults", "Par défaut", "Predeterminados", "Standard", "Predefiniti" },
    [T_CHOOSE] = { "Change", "Changer", "Cambiar", "Ändern", "Cambia" },
    [T_CLEAR] = { "Clear", "Effacer", "Borrar", "Löschen", "Cancella" },
    [T_BACK] = { "Back", "Retour", "Atrás", "Zurück", "Indietro" },
    [T_FOV] = { "Field of view", "Champ de vision", "Campo de visión", "Sichtfeld", "Campo visivo" },
};
static const struct { const char *name, *text[5]; } k_label[] = {
    { "up", { "Up", "Haut", "Arriba", "Hoch", "Su" } },
    { "down", { "Down", "Bas", "Abajo", "Runter", "Giù" } },
    { "left", { "Left", "Gauche", "Izquierda", "Links", "Sinistra" } },
    { "right", { "Right", "Droite", "Derecha", "Rechts", "Destra" } },
    { "cross", { OS_CH_CROSS } }, { "circle", { OS_CH_CIRCLE } }, { "square", { OS_CH_SQUARE } },
    { "triangle", { OS_CH_TRIANGLE } }, { "l", { "L" } }, { "r", { "R" } }, { "start", { "START" } },
    { "select", { "SELECT" } },
    { "gas", { "Accelerate", "Accélérer", "Acelerar", "Gas", "Accelera" } },
    { "brake", { "Brake", "Freiner", "Frenar", "Bremse", "Frena" } },
    { "fov_narrow", { "Narrower view", "Vue plus étroite", "Vista más estrecha", "Engere Sicht", "Vista più stretta" } },
    { "fov_wide", { "Wider view", "Vue plus large", "Vista más amplia", "Weitere Sicht", "Vista più ampia" } },
    { "fov_reset", { "Original view", "Vue d'origine", "Vista original", "Originalsicht", "Vista originale" } },
};

static const char *label_of(int act, int lang)
{
    const char *name = os_bind_name(act);
    int i;
    for (i = 0; i < RR_COUNT(k_label); i++)
        if (!strcmp(k_label[i].name, name))
            return k_label[i].text[lang] ? k_label[i].text[lang] : k_label[i].text[0];
    return name;
}

static void touch_draw(GfxList *l, int lang)
{
    const Page p = page();
    const GfxColor white = GFX_RGBA(255, 255, 255, 255), dark = GFX_RGBA(16, 20, 36, 255);
    const GfxColor soft = GFX_RGBA(170, 180, 200, 255), pale = GFX_RGBA(255, 255, 255, 30);
    const float right = p.col + p.wide + 10, line = p.end - p.name + 6, down = (p.step - 15) / 2, seen = (float)p.seen;
    char text[160];
    int r, c;

    os_ui_page(l, p.k, p.mid);
    os_ui_text(l, p.name, p.top, 17, white, k_text[T_TITLE][lang]);
    os_ui_text(l, p.col + 6, p.top + 4, 12, soft, k_text[T_KEY][lang]);
    os_ui_text(l, right + 6, p.top + 4, 12, soft, k_text[T_PAD][lang]);
    os_ui_rect(l, p.name - 6, p.top + 20, line, 0.75f, soft);
    os_ui_text(l, p.name, p.fov + 5, 14, white, k_text[T_FOV][lang]);
    for (c = 0; c < 2; c++) {
        float x = c ? p.more : p.less, y = p.fov + 11.5f;
        os_ui_rect(l, x, p.fov, FOV_WIDE, 23, GFX_RGBA(255, 255, 255, 60));
        os_ui_rect(l, x + FOV_WIDE / 2 - 6, y - 1, 12, 2, white);
        if (c)
            os_ui_rect(l, x + FOV_WIDE / 2 - 1, y - 6, 2, 12, white);
    }
    snprintf(text, sizeof text, "%d%%", (int)(os_view_fov() * 100 + 0.5f));
    os_ui_center(l, (p.less + p.more + FOV_WIDE) / 2.0f, p.fov + 5, 14, white, text);
    os_ui_rect(l, p.name - 6, p.rows - 4, line, 0.75f, soft);
    for (r = s_top; r <= s_nacts && r < s_top + p.seen; r++) {
        float y = p.rows + (float)(r - s_top) * p.step;
        int on = s_row == r;
        if (r == s_nacts) {
            os_ui_rect(l, p.name - 6, y, line - 6, p.step - 2, on ? white : pale);
            os_ui_text(l, p.name, y + down, 13, on ? dark : white, k_text[T_DEFAULTS][lang]);
            continue;
        }
        os_ui_text(l, p.name, y + down, 13, on ? white : soft, label_of(s_acts[r], lang));
        for (c = 0; c < 2; c++) {
            int here = on && s_col == c;
            float x = c ? right : p.col;
            os_bind_label(s_acts[r], c, text, 64);
            os_ui_rect(l, x, y, p.wide, p.step - 2, here ? white : pale);
            os_ui_text(l, x + 6, y + down, 13, here ? dark : white, here && s_wait ? k_text[T_PRESS][lang] : text);
        }
    }
    if (p.seen > s_nacts)
        return;
    /* where in the list this is */
    os_ui_rect(l, p.end + 4, p.rows, 2, seen * p.step - 2, pale);
    os_ui_rect(l, p.end + 4, p.rows + (float)s_top * seen * p.step / (float)(s_nacts + 1), 2,
               seen * seen * p.step / (float)(s_nacts + 1) - 2, soft);
}

void os_controls_draw(GfxList *l)
{
    enum { TOP = 34, STEP = 11, NAME = 70, COL = 200, WIDE = 110 };
    const GfxColor white = GFX_RGBA(255, 255, 255, 255), dark = GFX_RGBA(16, 20, 36, 255);
    const GfxColor soft = GFX_RGBA(170, 180, 200, 255);
    int lang = os_dialog_lang(os_language()), r, c;
    char hint[160];

    os_ui_begin(l);
    gfx_anchor(l, GFX_ANCHOR_FILL);
    os_ui_rect(l, 0, 0, 480, 272, GFX_RGBA(10, 14, 28, 255));
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    if (os_touch_active()) {
        touch_draw(l, lang);
        snprintf(hint, sizeof hint, OS_CH_SQUARE " %s   " OS_CH_CIRCLE " %s", k_text[T_CLEAR][lang], k_text[T_BACK][lang]);
        if (rr_view()->tall) {
            gfx_place(l, 1, 0, 1, 0);
            os_touch_hints(l, hint, rr_view()->y1);         /* as low as they may be */
        } else {
            os_ui_hints(l, hint);
        }
        gfx_reset_state(l);
        return;
    }
    os_ui_page(l, fminf(os_ui_page_scale(), 1.3f), 136);
    os_ui_text(l, NAME, 10, 17, white, k_text[T_TITLE][lang]);
    os_ui_text(l, COL + 6, 14, 12, soft, k_text[T_KEY][lang]);
    os_ui_text(l, COL + WIDE + 16, 14, 12, soft, k_text[T_PAD][lang]);
    os_ui_rect(l, NAME - 6, 30, 352, 0.75f, soft);
    for (r = 0; r <= s_nacts; r++) {
        float y = (float)(TOP + r * STEP);
        if (r == s_nacts) {
            int here = s_row == r;
            y += 3;
            if (here)
                os_ui_rect(l, NAME - 6, y, 352, STEP, white);
            os_ui_text(l, NAME, y, 11, here ? dark : white, k_text[T_DEFAULTS][lang]);
            continue;
        }
        os_ui_text(l, NAME, y, 11, s_row == r ? white : soft, label_of(s_acts[r], lang));
        for (c = 0; c < 2; c++) {
            int here = s_row == r && s_col == c;
            float x = (float)(COL + c * (WIDE + 10));
            char label[64];
            os_bind_label(s_acts[r], c, label, sizeof label);
            if (here)
                os_ui_rect(l, x, y, WIDE, STEP, white);
            os_ui_text(l, x + 6, y, 11, here ? dark : white, here && s_wait ? k_text[T_PRESS][lang] : label);
        }
    }
    snprintf(hint, sizeof hint, OS_CH_CROSS " %s   " OS_CH_SQUARE " %s   " OS_CH_CIRCLE " %s", k_text[T_CHOOSE][lang],
             k_text[T_CLEAR][lang], k_text[T_BACK][lang]);
    os_ui_hints(l, hint);
    gfx_place(l, 1, 0, 1, 0);
    gfx_reset_state(l);
}
