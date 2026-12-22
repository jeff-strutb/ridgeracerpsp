/* controls.c: the page on which the player assigns keys and controller buttons. It opens over anything the
 * game shows, which stands still behind it (os.c), and has keys of its own: the arrows, Enter, Escape and
 * Delete, or a controller's cross and lower, right and left button. */
#include "host/host.h"
#include "os/os_int.h"

static int s_open, s_row, s_col, s_wait;        /* s_wait: the next key or button goes to the place chosen */
static int s_acts[32], s_nacts;                 /* the actions listed; after them the defaults */
static int s_top;                               /* the first row that fingers see */
/* For fingers the rows are as high as one, and as many as fit; the field of view, which has no key here, stands
   above them. */
enum { T_FOV_Y = 34, T_ROWS_Y = 64, T_STEP = 23, T_SEEN = 7 };
enum { FOV_LESS = 262, FOV_MORE = 382, FOV_WIDE = 48 };      /* its two buttons, x and width */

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
    float x, y;
    int row;

    if (!os_ui_tap(&x, &y))
        return 0;
    if (s_wait) {                       /* no button came: as it was */
        s_wait = 0;
        return 0;
    }
    if (y >= T_FOV_Y - 4 && y < T_ROWS_Y - 2) {
        if (x >= FOV_LESS - 6 && x < FOV_LESS + FOV_WIDE + 6)
            os_view_fov_step(-1);
        else if (x >= FOV_MORE - 6 && x < FOV_MORE + FOV_WIDE + 6)
            os_view_fov_step(1);
        else if (x > FOV_LESS && x < FOV_MORE)
            os_view_fov_step(0);
        return 0;
    }
    row = s_top + (int)((y - T_ROWS_Y) / T_STEP);
    if (y < T_ROWS_Y || row >= s_top + T_SEEN || row > s_nacts || x < 60 || x > 450)
        return 0;
    s_row = row;
    if (x >= 200)
        s_col = x >= 315;
    return x >= 200 || row == s_nacts;  /* on an action's name: only chosen */
}

/* A finger's step: a swipe up or down turns most of a page, and the list ends at its ends. */
static uint32_t touch_step(uint32_t b)
{
    int turn = b & OS_PAD_DOWN ? T_SEEN - 1 : b & OS_PAD_UP ? 1 - T_SEEN : 0, last = s_nacts + 1 - T_SEEN;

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
        s_row = s_row < s_top ? s_top : s_row >= s_top + T_SEEN ? s_top + T_SEEN - 1 : s_row;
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
    enum { NAME = 70, COL = 200, WIDE = 110 };
    const GfxColor white = GFX_RGBA(255, 255, 255, 255), dark = GFX_RGBA(16, 20, 36, 255);
    const GfxColor soft = GFX_RGBA(170, 180, 200, 255), pale = GFX_RGBA(255, 255, 255, 30);
    char text[160];
    int r, c;

    os_ui_text(l, NAME, 10, 17, white, k_text[T_TITLE][lang]);
    os_ui_text(l, COL + 6, 14, 12, soft, k_text[T_KEY][lang]);
    os_ui_text(l, COL + WIDE + 16, 14, 12, soft, k_text[T_PAD][lang]);
    os_ui_rect(l, NAME - 6, 30, 372, 0.75f, soft);
    os_ui_text(l, NAME, T_FOV_Y + 5, 14, white, k_text[T_FOV][lang]);
    for (c = 0; c < 2; c++) {
        float x = c ? FOV_MORE : FOV_LESS, y = T_FOV_Y + 11.5f;
        os_ui_rect(l, x, T_FOV_Y, FOV_WIDE, 23, GFX_RGBA(255, 255, 255, 60));
        os_ui_rect(l, x + FOV_WIDE / 2 - 6, y - 1, 12, 2, white);
        if (c)
            os_ui_rect(l, x + FOV_WIDE / 2 - 1, y - 6, 2, 12, white);
    }
    snprintf(text, sizeof text, "%d%%", (int)(os_view_fov() * 100 + 0.5f));
    os_ui_center(l, (FOV_LESS + FOV_MORE + FOV_WIDE) / 2.0f, T_FOV_Y + 5, 14, white, text);
    os_ui_rect(l, NAME - 6, 60, 372, 0.75f, soft);
    for (r = s_top; r <= s_nacts && r < s_top + T_SEEN; r++) {
        float y = (float)(T_ROWS_Y + (r - s_top) * T_STEP);
        int on = s_row == r;
        if (r == s_nacts) {
            os_ui_rect(l, NAME - 6, y, 366, T_STEP - 2, on ? white : pale);
            os_ui_text(l, NAME, y + 4, 13, on ? dark : white, k_text[T_DEFAULTS][lang]);
            continue;
        }
        os_ui_text(l, NAME, y + 4, 13, on ? white : soft, label_of(s_acts[r], lang));
        for (c = 0; c < 2; c++) {
            int here = on && s_col == c;
            float x = (float)(COL + c * (WIDE + 10));
            os_bind_label(s_acts[r], c, text, 64);
            os_ui_rect(l, x, y, WIDE, T_STEP - 2, here ? white : pale);
            os_ui_text(l, x + 6, y + 4, 13, here ? dark : white, here && s_wait ? k_text[T_PRESS][lang] : text);
        }
    }
    /* where in the list this is */
    os_ui_rect(l, NAME + 370, T_ROWS_Y, 2, T_SEEN * T_STEP - 2, pale);
    os_ui_rect(l, NAME + 370, T_ROWS_Y + (float)(s_top * T_SEEN * T_STEP) / (float)(s_nacts + 1), 2,
               (float)(T_SEEN * T_SEEN * T_STEP) / (float)(s_nacts + 1) - 2, soft);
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
        os_ui_hints(l, hint);
        gfx_reset_state(l);
        return;
    }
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
    gfx_reset_state(l);
}
