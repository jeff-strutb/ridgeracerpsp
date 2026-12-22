/* dialog.c: the course every system dialog takes, the message with an OK button, and typing a
 * text. Saves have theirs in save.c; overlay.c draws them. */
#include <math.h>

#include "os/os_int.h"
#include "rr/rr_view.h"

/* ---- the common course ---- */
static int s_kind, s_status, s_visible;

int os_dialog_begin(int kind, int visible)
{
    if (s_kind != OS_DLG_FREE)
        return -1;
    s_kind = kind;
    s_status = OS_DIALOG_INIT;
    s_visible = visible;
    if (visible)
        os_ui_flush();
    return 0;
}

int os_dialog_status(int kind)
{
    int r = s_status;
    if (s_kind != kind)
        return OS_DIALOG_NONE;
    if (r == OS_DIALOG_INIT) {
        s_status = OS_DIALOG_VISIBLE;
    } else if (r == OS_DIALOG_SHUTDOWN) {
        s_kind = OS_DLG_FREE;
        s_status = OS_DIALOG_NONE;
    }
    return r;
}

void os_dialog_finish(int kind)
{
    if (s_kind == kind)
        s_status = OS_DIALOG_FINISHED;
}

int os_dialog_shutdown(int kind)
{
    if (s_kind != kind || s_status != OS_DIALOG_FINISHED)
        return -1;
    s_status = OS_DIALOG_SHUTDOWN;
    return 0;
}

int os_dialog_running(int kind) { return s_kind == kind && s_status == OS_DIALOG_VISIBLE; }
int os_dialog_open(void) { return s_kind != OS_DLG_FREE && s_visible && s_status < OS_DIALOG_SHUTDOWN; }
int os_dialog_busy(void) { return s_kind != OS_DLG_FREE; }
int os_dialog_shown(int kind) { return s_visible && os_dialog_running(kind); }

int os_dialog_lang(int language)
{
    switch (language) {
    case OS_LANG_FRENCH:  return 1;
    case OS_LANG_SPANISH: return 2;
    case OS_LANG_GERMAN:  return 3;
    case OS_LANG_ITALIAN: return 4;
    default:              return 0;
    }
}

/* ---- the message ---- */
static OsMsgRequest *s_msg;

int os_msg_begin(OsMsgRequest *r)
{
    if (os_dialog_begin(OS_DLG_MSG, 1) < 0)
        return -1;
    s_msg = r;
    r->result = 0;
    return 0;
}

int os_msg_status(void) { return os_dialog_status(OS_DLG_MSG); }
int os_msg_shutdown(void) { return os_dialog_shutdown(OS_DLG_MSG); }

int os_msg_update(void)
{
    if (!os_dialog_running(OS_DLG_MSG))
        return -1;
    if (os_quit_requested() || (os_ui_pressed() & (OS_PAD_CROSS | OS_PAD_CIRCLE | OS_UI_CONFIRM | OS_UI_CANCEL)))
        os_dialog_finish(OS_DLG_MSG);
    return 0;
}

void os_msg_draw(GfxList *l)
{
    static const char *const err[5] = {
        "An error has occurred.", "Une erreur s'est produite.", "Se ha producido un error.",
        "Es ist ein Fehler aufgetreten.", "Si è verificato un errore."
    };
    char text[640], raw[600];
    /* in an upright window a narrower page, larger, and no higher than it has to be */
    float k = os_ui_page_scale(), w = 420, y = 48, h = 176;
    int n;
    if (rr_view()->tall) {
        w = 480 / k - 12;
        y = 58;
        h = 156;
        os_ui_page(l, k, 136);
    }
    if (s_msg->mode == 0)
        snprintf(raw, sizeof raw, "%s\n(%08X)", err[os_dialog_lang(s_msg->language)], (unsigned)s_msg->error);
    else
        snprintf(raw, sizeof raw, "%.511s", s_msg->text);
    n = os_ui_wrap(raw, w - 40, 17, text, sizeof text);
    os_ui_panel(l, 240 - w / 2, y, w, h);
    os_ui_center(l, 240, 136 - (float)n * 17 / 2, 17, GFX_RGBA(255, 255, 255, 255), text);
    os_ui_hints_below(l, OS_CH_CROSS " OK", rr_view()->tall ? y + h : 244);
}

/* ---- typing ---- */
enum { COLS = 13, TEXT_MAX = 128 };
static OsTextRequest *s_text;
static uint16_t s_buf[TEXT_MAX + 1];
static int s_len;
static char s_rows[8][COLS + 1];
static int s_nrows, s_row, s_col;       /* s_row == s_nrows: the two wide keys, delete and done */
static int s_by_arrows;                 /* the cursor was moved last: Enter means the key under it */
static int s_blink;
static int s_keyboard;                  /* the phone's own is up */
static int s_touch;                     /* fingers were it a tick ago */

static void keyboard(int on)
{
    if (on != s_keyboard)
        os_touch_keyboard(on);
    s_keyboard = on;
}

static int allowed(int c)
{
    int a = s_text->allowed;
    if (c >= '0' && c <= '9')
        return a & OS_TEXT_DIGITS;
    if (c >= 'a' && c <= 'z')
        return a & OS_TEXT_LOWER;
    if (c >= 'A' && c <= 'Z')
        return a & OS_TEXT_UPPER;
    return c >= ' ' && c < 127 && (a & OS_TEXT_SYMBOLS);
}

static void add_rows(const char *keys)
{
    while (*keys && s_nrows < RR_COUNT(s_rows)) {
        size_t n = strlen(keys);
        n = n > COLS ? COLS : n;
        memcpy(s_rows[s_nrows], keys, n);
        s_rows[s_nrows++][n] = 0;
        keys += n;
    }
}

int os_text_begin(OsTextRequest *r)
{
    if (os_dialog_begin(OS_DLG_TEXT, 1) < 0)
        return -1;
    s_text = r;
    r->result = OS_TEXT_CANCELLED;
    if (r->limit > TEXT_MAX)
        r->limit = TEXT_MAX;
    memset(s_buf, 0, sizeof s_buf);
    for (s_len = 0; r->initial && s_len < r->limit && r->initial[s_len]; s_len++)
        s_buf[s_len] = r->initial[s_len];
    memset(s_rows, 0, sizeof s_rows);
    s_nrows = s_row = s_col = s_by_arrows = s_blink = 0;
    keyboard(s_touch = os_touch_active());
    if (r->allowed & OS_TEXT_UPPER)
        add_rows("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    if (r->allowed & OS_TEXT_LOWER)
        add_rows("abcdefghijklmnopqrstuvwxyz");
    if (r->allowed & OS_TEXT_DIGITS)
        add_rows("0123456789");
    if (r->allowed & OS_TEXT_SYMBOLS)
        add_rows(" .,-_!?'&+*/@#:;()=%$\"<>^~");
    return 0;
}

int os_text_status(void) { return os_dialog_status(OS_DLG_TEXT); }
int os_text_shutdown(void) { return os_dialog_shutdown(OS_DLG_TEXT); }

static void type_char(int c)
{
    if (c && allowed(c) && s_len < s_text->limit)
        s_buf[s_len++] = (uint16_t)c;
}

static void erase_char(void)
{
    if (s_len)
        s_buf[--s_len] = 0;
}

static void text_done(void)
{
    if (!s_len)
        return;                         /* a name has at least one character */
    memcpy(s_text->out, s_buf, sizeof s_buf[0] * (size_t)s_len);
    s_text->out[s_len] = 0;
    s_text->result = OS_TEXT_CHANGED;   /* a suggested name taken as it is counts too: the game goes back on anything else */
    keyboard(0);
    os_dialog_finish(OS_DLG_TEXT);
}

static void text_cancel(void)
{
    s_text->result = OS_TEXT_CANCELLED;
    keyboard(0);
    os_dialog_finish(OS_DLG_TEXT);
}

static void press_key(void)
{
    if (s_row < s_nrows)
        type_char(s_rows[s_row][s_col]);
    else if (s_col == 0)
        erase_char();
    else
        text_done();
}

static void move_cursor(uint32_t b)
{
    int rows = s_nrows + 1, n;
    if (b & (OS_PAD_UP | OS_PAD_DOWN)) {
        int was = s_row;
        s_row = (s_row + (b & OS_PAD_DOWN ? 1 : rows - 1)) % rows;
        if (s_row == s_nrows)
            s_col = s_col * 2 / COLS;
        else if (was == s_nrows)
            s_col = s_col ? COLS - 1 : 0;
    }
    n = s_row == s_nrows ? 2 : (int)strlen(s_rows[s_row]);
    if (s_col >= n)
        s_col = n - 1;
    if (b & OS_PAD_LEFT)
        s_col = (s_col + n - 1) % n;
    if (b & OS_PAD_RIGHT)
        s_col = (s_col + 1) % n;
}

/* With fingers the phone's keyboard types: there are no keys here to choose from. */
static void touch_update(void)
{
    uint32_t b = os_ui_pressed_typing();
    float x, y;
    int c;

    if (!s_touch)
        keyboard(1);
    s_touch = 1;
    while (os_dialog_running(OS_DLG_TEXT) && (c = os_ui_char()) != 0) {
        if (c == 8)
            erase_char();
        else if (c == 13)
            text_done();
        else if (c == 27)
            keyboard(0);                /* the player has put it away */
        else
            type_char(c);
    }
    if (!os_dialog_running(OS_DLG_TEXT))
        return;
    if (os_ui_tap(&x, &y))              /* anywhere but on a button: it is wanted again */
        keyboard(1);
    if (b & (OS_PAD_CIRCLE | OS_UI_CANCEL))
        text_cancel();
    else if (b & (OS_PAD_START | OS_UI_CONFIRM))
        text_done();
}

int os_text_update(void)
{
    uint32_t b;
    int c;
    if (!os_dialog_running(OS_DLG_TEXT))
        return -1;
    s_blink++;
    if (os_quit_requested()) {
        text_cancel();
        return 0;
    }
    if (os_touch_active()) {
        touch_update();
        return 0;
    }
    if (s_touch)
        keyboard(0);
    s_touch = 0;
    /* The keyboard types; its keys that stand for the pad's buttons are letters here. */
    while ((c = os_ui_char()) != 0) {
        if (c == 8)
            erase_char();
        else if (c >= ' ')
            type_char(c);
        else
            continue;
        s_by_arrows = 0;
    }
    b = os_ui_pressed_typing();
    if (b & (OS_PAD_UP | OS_PAD_DOWN | OS_PAD_LEFT | OS_PAD_RIGHT)) {
        move_cursor(b);
        s_by_arrows = 1;
    }
    if (b & (OS_PAD_CIRCLE | OS_UI_CANCEL))
        text_cancel();
    else if ((b & OS_PAD_START) || ((b & OS_UI_CONFIRM) && !s_by_arrows))
        text_done();
    else if (b & (OS_PAD_CROSS | OS_UI_CONFIRM))
        press_key();
    else if (b & OS_PAD_SQUARE)
        erase_char();
    return 0;
}

static void utf8_of(const uint16_t *s, char *out, size_t cap)
{
    size_t o = 0;
    while (s && *s && o + 5 < cap)
        o += (size_t)os_utf8_put(out + o, *s++);
    out[o] = 0;
}

/* The title and the text in what the phone's keyboard leaves of the screen, and below them what ends it. */
static void touch_draw(GfxList *l)
{
    static const char *const hint[5] = {
        OS_CH_CIRCLE " Cancel   " OS_CH_START " Done", OS_CH_CIRCLE " Annuler   " OS_CH_START " Terminer",
        OS_CH_CIRCLE " Cancelar   " OS_CH_START " Aceptar", OS_CH_CIRCLE " Abbrechen   " OS_CH_START " Fertig",
        OS_CH_CIRCLE " Annulla   " OS_CH_START " Fine"
    };
    const GfxColor white = GFX_RGBA(255, 255, 255, 255);
    const RrView *v = rr_view();
    float mid = (v->safe_y0 + v->safe_y1) / 2, k = os_ui_page_scale(), w;
    char b[TEXT_MAX * 4 + 8];

    os_ui_page(l, k, mid);
    os_ui_panel(l, 90, mid - 50, 300, 100);
    utf8_of(s_text->title, b, sizeof b);
    os_ui_center(l, 240, mid - 44, 15, white, b);
    utf8_of(s_buf, b, sizeof b);
    w = os_ui_width(b, 22);
    os_ui_rect(l, 110, mid - 22, 260, 28, GFX_RGBA(255, 255, 255, 40));
    os_ui_text(l, 240 - w / 2, mid - 18, 22, white, b);
    if (s_len < s_text->limit && (s_blink / 30 & 1) == 0)
        os_ui_rect(l, 240 + w / 2 + 3, mid - 17, 1.5f, 18, white);
    gfx_place(l, 1, 0, 1, 0);
    os_touch_hints(l, hint[os_dialog_lang(s_text->language)], mid + 29 * k);
}

void os_text_draw(GfxList *l)
{
    static const char *const del[5] = { "Delete", "Effacer", "Borrar", "Löschen", "Cancella" };
    static const char *const ok[5] = { "Done", "Terminer", "Aceptar", "Fertig", "Fine" };
    static const char *const hint[5] = {
        OS_CH_CROSS " Enter   " OS_CH_SQUARE " Delete   " OS_CH_CIRCLE " Cancel   " OS_CH_START " Done",
        OS_CH_CROSS " Entrer   " OS_CH_SQUARE " Effacer   " OS_CH_CIRCLE " Annuler   " OS_CH_START " Terminer",
        OS_CH_CROSS " Introducir   " OS_CH_SQUARE " Borrar   " OS_CH_CIRCLE " Cancelar   " OS_CH_START " Aceptar",
        OS_CH_CROSS " Eingeben   " OS_CH_SQUARE " Löschen   " OS_CH_CIRCLE " Abbrechen   " OS_CH_START " Fertig",
        OS_CH_CROSS " Inserisci   " OS_CH_SQUARE " Cancella   " OS_CH_CIRCLE " Annulla   " OS_CH_START " Fine"
    };
    const GfxColor white = GFX_RGBA(255, 255, 255, 255), dark = GFX_RGBA(16, 20, 36, 255);
    const GfxColor pale = GFX_RGBA(255, 255, 255, 40);
    int lang = os_dialog_lang(s_text->language), r, c;
    char b[TEXT_MAX * 4 + 8];
    float x, y, w;

    if (os_touch_active()) {
        touch_draw(l);
        return;
    }
    os_ui_page(l, fminf(os_ui_page_scale(), 1.2f), 136);
    os_ui_panel(l, 50, 22, 380, 222);
    utf8_of(s_text->title, b, sizeof b);
    os_ui_center(l, 240, 30, 15, white, b);

    utf8_of(s_buf, b, sizeof b);
    w = os_ui_width(b, 20);
    os_ui_rect(l, 130, 52, 220, 24, pale);
    os_ui_text(l, 240 - w / 2, 54, 20, white, b);
    if (s_len < s_text->limit && (s_blink / 30 & 1) == 0)
        os_ui_rect(l, 240 + w / 2 + 3, 56, 1.5f, 16, white);

    y = 82;
    for (r = 0; r < s_nrows; r++, y += s_nrows > 5 ? 17 : 24)
        for (c = 0; s_rows[r][c]; c++) {
            int here = r == s_row && c == s_col;
            x = 240 + ((float)c - (COLS - 1) / 2.0f) * 26;
            if (here)
                os_ui_rect(l, x - 11, y - 1, 22, 17, white);
            b[0] = s_rows[r][c];
            b[1] = 0;
            os_ui_center(l, x, y, 16, here ? dark : white, b[0] == ' ' ? "_" : b);
        }
    y = 220;
    for (c = 0; c < 2; c++) {
        int here = s_row == s_nrows && s_col == c;
        x = c ? 320 : 160;
        os_ui_rect(l, x - 60, y, 120, 18, here ? white : pale);
        os_ui_center(l, x, y + 1, 16, here ? dark : white, c ? ok[lang] : del[lang]);
    }
    os_ui_hints(l, hint[lang]);
}
