/* PromptText.c: the pad's buttons in the game's texts, as what the player really presses. The texts name them by
 * the PSP's names, in every language: "PRESS START BUTTON", "Touche SELECT", "R-Taste", or a sign. */
#include "system/PromptText.h"

#include "rr/rr_os.h"

enum { FONTS = 2 };

/* The words, and whether one needs a word for "button" beside it to mean the button. */
static const struct { const char *name; uint32_t button; int beside; } kWord[] = {
    { "START", OS_PAD_START, 0 }, { "SELECT", OS_PAD_SELECT, 1 }, { "L", OS_PAD_L, 1 }, { "R", OS_PAD_R, 1 },
};
static const struct { uint16_t code; uint32_t button; } kSign[] = {
    { 0x25cb, OS_PAD_CIRCLE }, { 0x2573, OS_PAD_CROSS }, { 0x25b3, OS_PAD_TRIANGLE }, { 0x25a1, OS_PAD_SQUARE },
};
/* What stands behind the name, and before it. */
static const char *const kAfter[] = { " button", " BUTTON", "-Taste", "-TASTE" };
static const char *const kBefore[] = { "ouche ", "OUCHE ", "ot\xF3n ", "OT\xD3N ", "asto ", "ASTO " };      /* Latin-1 */

/* The glyph numbers of the characters 32 to 255 in the fonts of the file in use, 0: none. */
static struct {
    const DiscMessageFile *file;
    int16_t glyph[FONTS][256];
    int16_t sign[FONTS][RR_COUNT(kSign)];
} s_code;

static void read_fonts(const CMessageText *m)
{
    memset(&s_code, 0, sizeof s_code);
    s_code.file = m->hdr;
    for (int f = 0; f < m->nfont && f < FONTS; f++)
        for (int i = m->fontEnt[f].map16Num - 1; i >= 0; i--) {
            const DiscMsgMap *e = &m->font[f].map16[i];

            if (e->glyph < 1 || m->font[f].glyphs[e->glyph - 1].y0 >= 1000)
                continue;
            if (e->code < 256)
                s_code.glyph[f][e->code] = (int16_t)e->glyph;
            for (int k = 0; k < RR_COUNT(kSign); k++)
                if (e->code == kSign[k].code)
                    s_code.sign[f][k] = (int16_t)e->glyph;
        }
}

/* 1: the codes at s spell the text */
static int spells(const int16_t *s, const char *text, const int16_t *glyph)
{
    for (; *text; text++, s++)
        if (*s <= 0 || *s != glyph[(uint8_t)*text])
            return 0;
    return 1;
}

static int is_letter(int code, const int16_t *glyph)
{
    for (int c = 'A'; code > 0 && c < 256; c++)
        if (((c | 32) >= 'a' && (c | 32) <= 'z') || c >= 0xc0)
            if (glyph[c] == code)
                return 1;
    return 0;
}

/* The length of the word for "button" behind the name that ends at s; -1: one stands before it; 0: none does. */
static int button_word(const int16_t *text, const int16_t *name, const int16_t *s, const int16_t *glyph)
{
    for (int i = 0; i < RR_COUNT(kAfter); i++)
        if (spells(s, kAfter[i], glyph))
            return (int)strlen(kAfter[i]);
    for (int i = 0; i < RR_COUNT(kBefore); i++) {
        int n = (int)strlen(kBefore[i]);

        if (name - text >= n && spells(name - n, kBefore[i], glyph))
            return -1;
    }
    return 0;
}

/* The button named at s, and how many codes its name has. */
static uint32_t button_at(const int16_t *text, const int16_t *s, int font, int *len)
{
    const int16_t *glyph = s_code.glyph[font];

    *len = 1;
    for (int i = 0; i < RR_COUNT(kSign); i++)
        if (*s == s_code.sign[font][i])
            return kSign[i].button;
    if (s > text && is_letter(s[-1], glyph))
        return 0;
    for (int i = 0; i < RR_COUNT(kWord); i++) {
        int n = (int)strlen(kWord[i].name);

        if (spells(s, kWord[i].name, glyph) && !is_letter(s[n], glyph)
            && (!kWord[i].beside || button_word(text, s, s + n, glyph))) {
            *len = n;
            return kWord[i].button;
        }
    }
    return 0;
}

/* The name the player knows the button by, in the font's glyphs and in capitals; 0: the font cannot write it. */
static int write_name(int16_t *out, int cap, uint32_t button, int font)
{
    const uint8_t *p = (const uint8_t *)os_pad_prompt(button);
    int n = 0;

    if (p[0] == 0xee && p[1] == 0x80 && p[2] < 0x84) {                /* one of the signs */
        static const uint8_t place[4] = { 1, 0, 3, 2 };                /* cross, circle, square, triangle */
        int16_t g = s_code.sign[font][place[p[2] & 3]];

        out[0] = g;
        return g != 0;
    }
    if (!strcmp((const char *)p, "+"))
        p = (const uint8_t *)"PLUS";
    else if (!strcmp((const char *)p, "-"))
        p = (const uint8_t *)"MINUS";
    for (; *p && n < cap; p++) {
        int c = *p >= 'a' && *p <= 'z' ? *p - 32 : *p;

        if (!s_code.glyph[font][c])
            return 0;
        out[n++] = s_code.glyph[font][c];
    }
    return n;
}

/* ---- the words for fingers ---- */
/* What the disc's texts say, and what they say on a touch screen; the longer of two that begin alike comes first.
   (o) and (x) stand for the signs. The wheel, which holds the gas, and the brake are those of
   platform/os/touch.c. */
typedef struct Rewording { const char *from, *to; int named; } Rewording;
static const Rewording kTouch[] = {
    /* English */
    { "PRESS START BUTTON", "TAP TO START", OS_PAD_START | PROMPT_TAP },
    { "SELECT BUTTON : CHANGE COLOR", "TAP TO CHANGE COLOR", OS_PAD_SELECT | PROMPT_TAP },
    { "(o) (x) EXIT", "TAP TO EXIT", OS_PAD_CROSS | PROMPT_TAP },
    { "Press the START button to start race.", "Tap to start race.", OS_PAD_START | PROMPT_TAP },
    { "START button: Game Start", "Tap to start the game", OS_PAD_START | PROMPT_TAP },
    { "Press the SELECT button to continue", "Tap to continue", OS_PAD_SELECT | PROMPT_TAP },
    { "Up/down/left/right button: car movement / (o) button: smoke screen / SELECT button: quit game",
      "Swipe to steer the car / Tap for a smoke screen / Tap here to quit the game", OS_PAD_SELECT | PROMPT_TAP },
    { "Press left/right buttons", "Swipe left or right", 0 },
    { "by pressing the left/right buttons", "by swiping left or right", 0 },
    { "Use the directional buttons to pick", "Swipe to pick", 0 },
    { "Choose course while pressing the SELECT button.",
      "Choose course while holding another finger on the screen.", 0 },
    { "Press OK while pressing the SELECT button on the request",
      "Tap OK while holding another finger on the request", 0 },
    { "Press OK", "Tap OK", 0 },
    { "Press CANCEL", "Tap CANCEL", 0 },
    { "Up/Down directional buttons", "Swipe up or down", 0 },
    { "Left/Right directional buttons", "Swipe left or right", 0 },
    { "R button - Accelerate", "WHEEL - Accelerate", 0 },
    { "L button - Brake", "BRAKE - Brake", 0 },
    { "Analog Key -", "Drag -", 0 },

    /* French */
    { "Appuyez sur START", "Touchez pour jouer", OS_PAD_START | PROMPT_TAP },
    { "TOUCHE SELECT : CHANGER COULEUR", "TOUCHEZ POUR CHANGER DE COULEUR", OS_PAD_SELECT | PROMPT_TAP },
    { "(o) (x) QUITTER", "TOUCHEZ POUR QUITTER", OS_PAD_CROSS | PROMPT_TAP },
    { "Appuyez sur la touche START pour", "Touchez pour", OS_PAD_START | PROMPT_TAP },
    { "Touche START : commencer partie", "Touchez pour commencer la partie", OS_PAD_START | PROMPT_TAP },
    { "Appuyez sur la touche SELECT pour", "Touchez pour", OS_PAD_SELECT | PROMPT_TAP },
    { "Touches haut, bas, droite et gauche : déplacement voiture / Touche (o) : écran de fumée / Touche "
      "SELECT : quitter le jeu",
      "Balayez pour diriger la voiture / Touchez pour lâcher un écran de fumée / Touchez ici pour quitter le jeu",
      OS_PAD_SELECT | PROMPT_TAP },
    { "Utilisez les touches gauche ou droite", "Balayez vers la gauche ou la droite", 0 },
    { "à l'aide des touches gauche ou droite", "en balayant vers la gauche ou la droite", 0 },
    { "Utilisez les touches directionnelles", "Balayez l'écran", 0 },
    { "Choisissez le circuit en appuyant sur la touche SELECT.",
      "Choisissez le circuit en gardant un autre doigt sur l'écran.", 0 },
    { "Sélectionnez OK tout en maintenant la touche SELECT", "Sélectionnez OK en gardant un autre doigt", 0 },
    { "enfoncée sur l'écran de confirmation.", "posé sur l'écran de confirmation.", 0 },
    { "Touches directionnelles haut/bas", "Balayer vers le haut ou le bas", 0 },
    { "Touches directionnelles droite/gauche", "Balayer vers la gauche ou la droite", 0 },
    { "Touche R - Accélérer", "VOLANT - Accélérer", 0 },
    { "Touche L - Freiner", "BRAKE - Freiner", 0 },
    { "Touche analogique -", "Glisser le doigt -", 0 },

    /* Spanish */
    { "PULSA EL BOTÓN START", "TOCA PARA EMPEZAR", OS_PAD_START | PROMPT_TAP },
    { "BOTÓN SELECT: CAMBIAR COLOR", "TOCA PARA CAMBIAR EL COLOR", OS_PAD_SELECT | PROMPT_TAP },
    { "(o) (x) SALIR", "TOCA PARA SALIR", OS_PAD_CROSS | PROMPT_TAP },
    { "Pulsa el botón START para", "Toca para", OS_PAD_START | PROMPT_TAP },
    { "Botón START: inicio del juego", "Toca para empezar el juego", OS_PAD_START | PROMPT_TAP },
    { "Pulsa el botón SELECT para", "Toca para", OS_PAD_SELECT | PROMPT_TAP },
    { "Botones hacia abajo, hacia arriba, hacia la derecha, hacia la izquierda: mover el coche/ Botón (o): "
      "pantalla de humo/ Botón SELECT: salir del juego",
      "Desliza el dedo para mover el coche / Toca para lanzar una pantalla de humo / Toca aquí para salir del juego",
      OS_PAD_SELECT | PROMPT_TAP },
    { "Pulsa el botón hacia la izquierda o el botón hacia la derecha",
      "Desliza el dedo a la izquierda o a la derecha", 0 },
    { "pulsando el botón hacia la izquierda o el botón hacia la derecha",
      "deslizando el dedo a la izquierda o a la derecha", 0 },
    { "Pulsa los botones hacia la izquierda o hacia la derecha", "Desliza el dedo a la izquierda o a la derecha", 0 },
    { "Usa los botones de dirección", "Desliza el dedo", 0 },
    { "Elige el circuito mientras pulsas el botón SELECT.",
      "Elige el circuito mientras mantienes otro dedo en la pantalla.", 0 },
    { "Pulsa Aceptar mientras pulsas el botón SELECT en", "Toca Aceptar mientras mantienes otro dedo en", 0 },
    { "Pulsa Aceptar", "Toca Aceptar", 0 },
    { "Pulsa ACEPTAR", "Toca ACEPTAR", 0 },
    { "Pulsa CANCELAR", "Toca CANCELAR", 0 },
    { "Pulsa VER PREMIOS", "Toca VER PREMIOS", 0 },
    { "Botones de dirección hacia arriba o hacia abajo:", "Deslizar arriba o abajo:", 0 },
    { "Botones de dirección hacia la izquierda o hacia la derecha:", "Deslizar a la izquierda o a la derecha:", 0 },
    { "Botón R: acelerador", "VOLANTE: acelerador", 0 },
    { "Botón L: freno", "BRAKE: freno", 0 },
    { "Pad analógico:", "Arrastrar el dedo:", 0 },

    /* German */
    { "DRÜCKE DIE START-TASTE", "TIPPE ZUM STARTEN", OS_PAD_START | PROMPT_TAP },
    { "SELECT-TASTE: FARBE ÄNDERN", "TIPPEN, UM FARBE ZU ÄNDERN", OS_PAD_SELECT | PROMPT_TAP },
    { "(o) (x) BEENDEN", "TIPPEN ZUM BEENDEN", OS_PAD_CROSS | PROMPT_TAP },
    { "Mit der START-Taste startest du das Rennen.", "Tippe, um das Rennen zu starten.", OS_PAD_START | PROMPT_TAP },
    { "START-Taste: Spielstart", "Tippe, um das Spiel zu starten", OS_PAD_START | PROMPT_TAP },
    { "Mit der SELECT-Taste gelangst du zu \"Ridge Racer\".",
      "Tippe, um zu \"Ridge Racer\" zu gelangen.", OS_PAD_SELECT | PROMPT_TAP },
    { "Oben-, Unten-, Links-, Rechts-Taste: Fahrzeugbewegung / (o)-Taste: Rauchspur legen / SELECT-Taste: "
      "Spiel beenden",
      "Wische, um das Fahrzeug zu lenken / Tippe, um eine Rauchspur zu legen / Tippe hier, um das Spiel zu beenden",
      OS_PAD_SELECT | PROMPT_TAP },
    { "Mit der Links- und Rechts-Taste", "Durch Wischen nach links oder rechts", 0 },
    { "Wähle mit den Richtungstasten", "Wähle durch Wischen", 0 },
    { "Wähle bei gedrückter SELECT-Taste eine Strecke.",
      "Halte einen Finger auf das Display und wähle eine Strecke.", 0 },
    { "Betätige bei gedrückter SELECT-Taste mit O.K.", "Halte einen Finger auf das Display und tippe auf O.K.", 0 },
    { "Drücke O.K. um", "Tippe auf O.K., um", 0 },
    { "Richtungstasten hoch/runter", "Nach oben oder unten wischen", 0 },
    { "Richtungstasten links/rechts", "Nach links oder rechts wischen", 0 },
    { "R-Taste - Beschleunigen", "LENKRAD - Beschleunigen", 0 },
    { "L-Taste - Bremsen", "BRAKE - Bremsen", 0 },
    { "Analog-Taste -", "Finger ziehen -", 0 },

    /* Italian */
    { "PREMI IL TASTO START", "TOCCA PER INIZIARE", OS_PAD_START | PROMPT_TAP },
    { "TASTO SELECT: CAMBIA COLORE", "TOCCA PER CAMBIARE COLORE", OS_PAD_SELECT | PROMPT_TAP },
    { "(o) (x) ESCI", "TOCCA PER USCIRE", OS_PAD_CROSS | PROMPT_TAP },
    { "Premi il tasto START per", "Tocca per", OS_PAD_START | PROMPT_TAP },
    { "Tasto START: avvia il gioco", "Tocca per avviare il gioco", OS_PAD_START | PROMPT_TAP },
    { "Premi il tasto SELECT per", "Tocca per", OS_PAD_SELECT | PROMPT_TAP },
    { "Tasti su, giù, sinistra, destra: controlla l'auto / Tasto (o): cortina fumogena / Tasto SELECT: esci dal gioco",
      "Scorri per controllare l'auto / Tocca per lanciare una cortina fumogena / Tocca qui per uscire dal gioco",
      OS_PAD_SELECT | PROMPT_TAP },
    { "Premi il tasto sinistra o il tasto destra", "Scorri a sinistra o a destra", 0 },
    { "con il tasto sinistra o il tasto destra", "scorrendo a sinistra o a destra", 0 },
    { "Usa i tasti direzionali", "Scorri", 0 },
    { "Scegli il circuito con il tasto SELECT.", "Scegli il circuito tenendo un altro dito sullo schermo.", 0 },
    { "Premi OK mentre premi il tasto SELECT", "Tocca OK tenendo un altro dito sullo schermo", 0 },
    { "Premi OK", "Tocca OK", 0 },
    { "Premi ANNULLA", "Tocca ANNULLA", 0 },
    { "Premi DATI FANTASMA", "Tocca DATI FANTASMA", 0 },
    { "Tasti direzionali su/giù", "Scorri in su o in giù", 0 },
    { "Tasti direzionali sinistra/destra", "Scorri a sinistra o a destra", 0 },
    { "Tasto R - Acceleratore", "VOLANTE - Acceleratore", 0 },
    { "Tasto L - Freno", "BRAKE - Freno", 0 },
    { "Tasto analogico -", "Trascina -", 0 },
};
/* What the disc's texts say of the wireless battle, and what they say of the network battle that has its place. */
static const Rewording kNetwork[] = {
    { "A wireless multiplayer mode. Compete with other drivers on the wireless network.",
      "A network multiplayer mode. Compete with other drivers on the local network.", 0 },
    { "in wireless battles", "in network battles", 0 },
    { "Un mode multijoueur sans fil qui vous permet d'affronter d'autres pilotes sur le réseau sans fil.",
      "Un mode multijoueur en réseau qui vous permet d'affronter d'autres pilotes sur le réseau local.", 0 },
    { "dans les batailles sans fil", "dans les batailles en réseau", 0 },
    { "Ein Wireless-Mehrspieler-Modus. Tritt über das Wireless-Netzwerk gegen andere Fahrer an.",
      "Ein Netzwerk-Mehrspieler-Modus. Tritt über das lokale Netzwerk gegen andere Fahrer an.", 0 },
    { "in Wireless-Kämpfen", "in Netzwerk-Kämpfen", 0 },
    { "Una modalità multigiocatore wireless per gareggiare in rete con altri piloti.",
      "Una modalità multigiocatore per gareggiare in rete locale con altri piloti.", 0 },
    { "nelle battaglie wireless", "nelle battaglie in rete", 0 },
    { "Un modo inalámbrico multijugador. Compite con otros pilotos en red.",
      "Un modo multijugador en red. Compite con otros pilotos en la red local.", 0 },
    { "en batallas inalámbricas", "en batallas en red", 0 },
};
/* Texts that are a sign by itself, beside the word for what it does; with fingers the word is all there is. */
static const int32_t kSignTexts[] = { 4012010, 4012011, 4012012, 4012013, 5008004, 5008005, 10001008, 10001009 };

/* The glyph of the text's next character; 0: at its end, or the font has none. */
static int16_t next_glyph(const char **text, int font)
{
    const char *p = *text;
    uint32_t c;

    if (p[0] == '(' && (p[1] == 'o' || p[1] == 'x') && p[2] == ')') {
        *text += 3;
        return s_code.sign[font][p[1] == 'x'];
    }
    c = (uint8_t)*(*text)++;
    if (c >= 0xC0)                      /* UTF-8, and none of it is beyond Latin-1's two bytes */
        c = (c & 3) << 6 | ((uint8_t)*(*text)++ & 0x3F);
    return s_code.glyph[font][c];
}

/* What stands at s in the new words, if it is one of the n; returns how many codes it takes the place of, 0 for none. */
static int write_new(const Rewording *word, int count, int16_t *out, int cap, const int16_t *s, int font, int *wrote,
                     int *named)
{
    const int16_t *glyph = s_code.glyph[font];

    for (int i = 0; i < count; i++) {
        const char *p = word[i].from;
        int len = 0, n = 0;

        while (*p && s[len] > 0) {
            const char *q = p;

            if (s[len] != next_glyph(&q, font))
                break;
            p = q;
            len++;
        }
        if (*p || !len || (s[len] > 0 && is_letter(s[len - 1], glyph) && is_letter(s[len], glyph)))
            continue;
        for (p = word[i].to; *p && n < cap; n++)
            if (!(out[n] = next_glyph(&p, font)))
                break;
        if (*p)
            return 0;                   /* the font cannot write it */
        *wrote = n;
        *named = word[i].named;
        return len;
    }
    return 0;
}

int PromptTextIsSign(int id)
{
    for (int i = 0; i < RR_COUNT(kSignTexts); i++)
        if (kSignTexts[i] == id)
            return os_touch_active();
    return 0;
}

static int s_named;

int PromptTextNamed(void)
{
    int r = s_named;

    s_named = 0;
    return r;
}

void PromptTextDrawn(int named, float x0, float y0, float x1, float y1)
{
    const uint32_t buttons = (uint32_t)named & (OS_PAD_START | OS_PAD_SELECT | OS_PAD_L | OS_PAD_R | OS_PAD_CROSS
                                                | OS_PAD_CIRCLE | OS_PAD_SQUARE | OS_PAD_TRIANGLE);

    if (named & PROMPT_TAP)
        os_touch_box(buttons, x0, y0, x1, y1);
    else
        os_touch_named(buttons);
}

const int16_t *PromptText(const CMessageText *m, const int16_t *s, PromptRoom *room)
{
    const int cap = RR_COUNT(room->code);
    const int16_t *text, *p;
    int16_t *out = &room->code[room->used];
    int font = s ? s[0] : -1, n = 0, found = 0, touch = os_touch_active(), alone;

    if (!s || !m->hdr || font < 0 || font >= FONTS || font >= m->nfont)
        return s;
    if (s_code.file != m->hdr)
        read_fonts(m);
    if (room->used + 1 >= cap)
        return s;
    out[n++] = (int16_t)font;
    text = s + 1;
    alone = text[0] && !text[1];        /* a sign by itself: no sentence to tap */
    for (p = text; *p;) {
        uint32_t button;
        int len, got, named;

        if (room->used + n + 170 >= cap)
            return s;                   /* no room: as it is on the disc */
        if (*p < -199) {                /* another message: its number is no text */
            memcpy(&out[n], p, 3 * sizeof *p);
            n += 3;
            p += 3;
            continue;
        }
        if (*p > 0 && ((len = write_new(kNetwork, RR_COUNT(kNetwork), &out[n], 160, p, font, &got, &named)) != 0
                       || (touch && (len = write_new(kTouch, RR_COUNT(kTouch), &out[n], 160, p, font, &got, &named)) != 0))) {
            s_named |= named;
            found = 1;
            n += got;
            p += len;
            continue;
        }
        button = *p > 0 ? button_at(text, p, font, &len) : 0;
        if (!alone)
            s_named |= (int)button;
        got = button ? write_name(&out[n], 16, button, font) : 0;
        if (!got) {
            out[n++] = *p++;
            continue;
        }
        found = 1;
        n += got;
        p += len;
        if (os_pad_prompt_is_key(button))       /* a keyboard has keys; the other languages have one word for both */
            for (int i = 0; i < 2; i++)
                if (spells(p, kAfter[i], s_code.glyph[font])) {
                    const char *key = i ? " KEY" : " key";

                    for (; *key; key++)
                        out[n++] = s_code.glyph[font][(uint8_t)*key];
                    p += strlen(kAfter[i]);
                    break;
                }
    }
    if (!found)
        return s;
    out[n++] = 0;
    room->used += n;
    return out;
}
