/* controls.c: the page on which the player assigns keys and controller buttons. It opens over anything the
 * game shows, which stands still behind it (os.c), and has keys of its own: the arrows, Enter, Escape and
 * Delete, or a controller's cross and lower, right and left button. */
#include "host/host.h"
#include "os/os_int.h"

static int s_open, s_row, s_col, s_wait;        /* s_wait: the next key or button goes to the place chosen */
static int s_acts[32], s_nacts;                 /* the actions listed; after them the defaults */

int os_controls_open(void) { return s_open; }

void os_controls_begin(void)
{
    int i;
    s_nacts = 0;
    for (i = 0; i < os_bind_count() && s_nacts < RR_COUNT(s_acts); i++)
        if (strncmp(os_bind_name(i), "stick_", 6) != 0)         /* (the stick itself, unless keys.cfg says else) */
            s_acts[s_nacts++] = i;
    s_row = s_col = s_wait = 0;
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

void os_controls_step(void)
{
    uint32_t b = os_ui_pressed();
    int rows = s_nacts + 1;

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
enum { T_TITLE, T_KEY, T_PAD, T_PRESS, T_DEFAULTS, T_CHOOSE, T_CLEAR, T_BACK, T_COUNT };
static const char *const k_text[T_COUNT][5] = {
    [T_TITLE] = { "Controls", "Commandes", "Controles", "Steuerung", "Comandi" },
    [T_KEY] = { "Keyboard", "Clavier", "Teclado", "Tastatur", "Tastiera" },
    [T_PAD] = { "Controller", "Manette", "Mando", "Controller", "Controller" },
    [T_PRESS] = { "Press...", "Appuyez...", "Pulsa...", "Drücken...", "Premi..." },
    [T_DEFAULTS] = { "Defaults", "Par défaut", "Predeterminados", "Standard", "Predefiniti" },
    [T_CHOOSE] = { "Change", "Changer", "Cambiar", "Ändern", "Cambia" },
    [T_CLEAR] = { "Clear", "Effacer", "Borrar", "Löschen", "Cancella" },
    [T_BACK] = { "Back", "Retour", "Atrás", "Zurück", "Indietro" },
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
