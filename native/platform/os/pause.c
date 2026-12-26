/* pause.c: the pause menu. It opens over anything the game shows, which stands still behind it (os.c), with Escape, F1,
 * both sticks pressed in or three fingers. On one side is what can be chosen, on the other what the player does and
 * the key or button for it; choosing one of those waits for another. START in a race still opens the game's own.
 *
 * Behind it is the game's last picture, out of focus and pale, so that nothing of it gets between the letters. The rest
 * keeps to the look of the game's menus: crosses, a red road, the grey panel, the red band on what is chosen, the line of
 * help at the foot. All of it is drawn here, since the game's own pictures may not be loaded.
 *
 * In a window that lies the panel is on the left and the controls are beside it; in one that stands the controls are
 * above and the panel is below them, where a thumb reaches. A phone has controls to assign only while a controller is
 * connected: fingers have theirs drawn on the screen. The menu's own keys are fixed (menu_buttons in input.c). */
#include <math.h>

#include "host/host.h"
#include "os/os_int.h"
#include "rr/rr_view.h"

/* ---- texts: English, French, Spanish, German, Italian ---- */
enum {
    T_PAUSE, T_CONTROLS, T_DRIVING, T_MENUS, T_PRESS, T_RESUME, T_RESTART, T_LEAVE, T_DEFAULTS, T_FULL, T_WINDOW, T_FPS,
    T_SHAKES, T_TITLE, T_QUIT, T_ON, T_OFF, T_YES, T_NO, T_FOV, H_RESUME, H_RESTART, H_LEAVE, H_DEFAULTS, H_FULL, H_WINDOW, H_FPS,
    H_SHAKES, H_TITLE, H_QUIT, H_CONTROL, H_WAIT, H_WAIT_PAD, Q_RESTART, Q_LEAVE, Q_TITLE, Q_QUIT, Q_RACE_LOST, Q_LOST, N_CONNECT, N_CONNECT2, T_CHOOSE, T_BACK, TEXTS
};
static const char *const k_text[TEXTS][5] = {
    [T_PAUSE]    = { "PAUSE", "PAUSE", "PAUSA", "PAUSE", "PAUSA" },
    [T_CONTROLS] = { "CONTROLS", "COMMANDES", "CONTROLES", "STEUERUNG", "COMANDI" },
    [T_DRIVING]  = { "DRIVING", "CONDUITE", "CONDUCCIÓN", "FAHREN", "GUIDA" },
    [T_MENUS]    = { "MENUS", "MENUS", "MENÚS", "MENÜS", "MENU" },
    [T_PRESS]    = { "PRESS...", "APPUYEZ...", "PULSA...", "DRÜCKEN...", "PREMI..." },
    [T_RESUME]   = { "RESUME", "REPRENDRE", "REANUDAR", "FORTSETZEN", "RIPRENDI" },
    [T_RESTART]  = { "RESTART RACE", "RECOMMENCER", "REINICIAR CARRERA", "RENNEN NEU STARTEN", "RICOMINCIA GARA" },
    [T_LEAVE]    = { "QUIT RACE", "QUITTER LA COURSE", "SALIR DE LA CARRERA", "RENNEN VERLASSEN", "ESCI DALLA GARA" },
    [T_DEFAULTS] = { "DEFAULT CONTROLS", "COMMANDES PAR DÉFAUT", "CONTROLES INICIALES", "STANDARDSTEUERUNG",
                     "COMANDI PREDEFINITI" },
    [T_FULL]     = { "FULL SCREEN", "PLEIN ÉCRAN", "PANTALLA COMPLETA", "VOLLBILD", "SCHERMO INTERO" },
    [T_WINDOW]   = { "WINDOWED", "FENÊTRE", "VENTANA", "FENSTER", "FINESTRA" },
    [T_FPS]      = { "FPS COUNTER", "COMPTEUR FPS", "CONTADOR FPS", "FPS-ANZEIGE", "CONTATORE FPS" },
    [T_SHAKES]   = { "VIBRATION", "VIBRATIONS", "VIBRACIÓN", "VIBRATION", "VIBRAZIONE" },
    [T_TITLE]    = { "QUIT TO TITLE", "ÉCRAN TITRE", "IR AL TÍTULO", "ZUM TITELBILD", "TORNA AL TITOLO" },
    [T_QUIT]     = { "QUIT GAME", "QUITTER LE JEU", "SALIR DEL JUEGO", "SPIEL BEENDEN", "ESCI DAL GIOCO" },
    [T_ON]       = { "ON", "OUI", "SÍ", "EIN", "SÌ" },
    [T_OFF]      = { "OFF", "NON", "NO", "AUS", "NO" },
    [T_YES]      = { "YES", "OUI", "SÍ", "JA", "SÌ" },
    [T_NO]       = { "NO", "NON", "NO", "NEIN", "NO" },
    [T_FOV]      = { "FIELD OF VIEW", "CHAMP DE VISION", "CAMPO DE VISIÓN", "SICHTFELD", "CAMPO VISIVO" },
    [H_RESUME]   = { "Go back to the game.", "Revenir au jeu.", "Volver al juego.", "Zurück zum Spiel.", "Torna al gioco." },
    [H_RESTART]  = { "Begin this race again from the start.", "Reprendre cette course depuis le départ.",
                     "Empezar esta carrera desde el principio.", "Dieses Rennen von vorn beginnen.",
                     "Ricomincia questa gara dall'inizio." },
    [H_LEAVE]    = { "End this race and go to the main menu.", "Arrêter cette course et aller au menu principal.",
                     "Terminar esta carrera e ir al menú principal.", "Dieses Rennen beenden und zum Hauptmenü gehen.",
                     "Termina questa gara e vai al menu principale." },
    [H_DEFAULTS] = { "Give every control its usual key and button again.", "Rendre à chaque commande sa touche habituelle.",
                     "Devolver a cada control su tecla y botón iniciales.", "Alle Tasten und Knöpfe wieder wie am Anfang belegen.",
                     "Ridai a ogni comando il tasto iniziale." },
    [H_FULL]     = { "Fill the whole display.", "Occuper tout l'écran.", "Ocupar toda la pantalla.", "Den ganzen Bildschirm füllen.",
                     "Riempi tutto lo schermo." },
    [H_WINDOW]   = { "Play in a window.", "Jouer dans une fenêtre.", "Jugar en una ventana.", "In einem Fenster spielen.",
                     "Gioca in una finestra." },
    [H_FPS]      = { "Show how many pictures are drawn each second.", "Afficher le nombre d'images par seconde.",
                     "Mostrar cuántas imágenes se dibujan por segundo.", "Zeigen, wie viele Bilder pro Sekunde entstehen.",
                     "Mostra quante immagini al secondo vengono disegnate." },
    [H_SHAKES]   = { "Feel crashes, drifts and nitrous.", "Ressentir les chocs, les dérapages et la nitro.",
                     "Sentir los choques, los derrapes y el nitro.", "Stöße, Drifts und Nitro spüren.",
                     "Senti gli urti, le derapate e il nitro." },
    [H_TITLE]    = { "Leave this and go to the title screen.", "Quitter et revenir à l'écran titre.",
                     "Dejar esto e ir a la pantalla de título.", "Hier aufhören und zum Titelbild gehen.",
                     "Lascia tutto e vai alla schermata del titolo." },
    [H_QUIT]     = { "Close the game.", "Fermer le jeu.", "Cerrar el juego.", "Das Spiel schließen.", "Chiudi il gioco." },
    [H_CONTROL]  = { "Choose it, then press its new key or button.", "Choisissez, puis appuyez sur la nouvelle touche.",
                     "Elígelo y pulsa la tecla o el botón nuevo.", "Auswählen, dann die neue Taste drücken.",
                     "Sceglilo, poi premi il nuovo tasto." },
    [H_WAIT]     = { "Press a key or button. Escape leaves it as it was.", "Appuyez sur une touche. Échap ne change rien.",
                     "Pulsa una tecla o un botón. Escape lo deja como estaba.", "Taste drücken. Escape lässt alles, wie es war.",
                     "Premi un tasto. Esc lascia tutto com'era." },
    [H_WAIT_PAD] = { "Press a button. A tap leaves it as it was.", "Appuyez sur un bouton. Touchez l'écran pour annuler.",
                     "Pulsa un botón. Toca la pantalla para cancelar.", "Knopf drücken. Antippen lässt alles, wie es war.",
                     "Premi un pulsante. Tocca lo schermo per annullare." },
    [Q_RESTART]  = { "Restart the race?", "Recommencer la course ?", "¿Reiniciar la carrera?", "Rennen neu starten?",
                     "Ricominciare la gara?" },
    [Q_LEAVE]    = { "Quit the race?", "Quitter la course ?", "¿Salir de la carrera?", "Rennen verlassen?",
                     "Uscire dalla gara?" },
    [Q_TITLE]    = { "Quit to the title screen?", "Revenir à l'écran titre ?", "¿Ir a la pantalla de título?", "Zum Titelbild gehen?",
                     "Tornare alla schermata del titolo?" },
    [Q_QUIT]     = { "Quit the game?", "Quitter le jeu ?", "¿Salir del juego?", "Spiel beenden?", "Uscire dal gioco?" },
    [Q_RACE_LOST] = { "What you have driven so far will be lost.", "Ce que vous avez parcouru sera perdu.",
                     "Se perderá lo que llevas recorrido.", "Das bisher Gefahrene geht verloren.",
                     "Quanto percorso finora andrà perso." },
    [Q_LOST]     = { "Anything not saved will be lost.", "Ce qui n'est pas sauvegardé sera perdu.", "Se perderá lo que no se haya guardado.",
                     "Nicht Gespeichertes geht verloren.", "Ciò che non è stato salvato andrà perso." },
    [N_CONNECT]  = { "Connect a controller", "Connectez une manette", "Conecta un mando",
                     "Verbinde einen Controller,", "Collega un controller" },
    [N_CONNECT2] = { "to change its buttons here.", "pour changer ses touches ici.", "para cambiar aquí sus botones.",
                     "um die Tasten hier zu ändern.", "per cambiarne qui i tasti." },
    [T_CHOOSE]   = { "Choose", "Choisir", "Elegir", "Wählen", "Scegli" },
    [T_BACK]     = { "Back", "Retour", "Atrás", "Zurück", "Indietro" },
};

/* what the player does, in the order of OS_ACT_* */
static const char *const k_act[OS_ACTS][5] = {
    [OS_ACT_ACCELERATE]  = { "ACCELERATE", "ACCÉLÉRER", "ACELERAR", "GAS GEBEN", "ACCELERA" },
    [OS_ACT_BRAKE]       = { "BRAKE", "FREINER", "FRENAR", "BREMSEN", "FRENA" },
    [OS_ACT_STEER_LEFT]  = { "STEER LEFT", "TOURNER À GAUCHE", "GIRAR A LA IZQ.", "NACH LINKS", "STERZA A SINISTRA" },
    [OS_ACT_STEER_RIGHT] = { "STEER RIGHT", "TOURNER À DROITE", "GIRAR A LA DCHA.", "NACH RECHTS", "STERZA A DESTRA" },
    [OS_ACT_NITROUS]     = { "NITROUS", "NITRO", "NITRO", "NITRO", "NITRO" },
    [OS_ACT_SHIFT_UP]    = { "SHIFT UP", "RAPPORT SUPÉRIEUR", "SUBIR MARCHA", "HOCHSCHALTEN", "MARCIA SUPERIORE" },
    [OS_ACT_SHIFT_DOWN]  = { "SHIFT DOWN", "RAPPORT INFÉRIEUR", "BAJAR MARCHA", "RUNTERSCHALTEN", "MARCIA INFERIORE" },
    [OS_ACT_VIEW]        = { "CHANGE VIEW", "CHANGER DE VUE", "CAMBIAR VISTA", "ANSICHT WECHSELN", "CAMBIA VISUALE" },
    [OS_ACT_DISPLAY]     = { "RACE DISPLAY", "AFFICHAGE", "MOSTRAR DATOS", "ANZEIGE EIN/AUS", "MOSTRA DATI" },
    [OS_ACT_PAUSE]       = { "PAUSE THE RACE", "PAUSE", "PAUSA", "RENNPAUSE", "PAUSA" },
    [OS_ACT_FOV_NARROW]  = { "NARROWER VIEW", "VUE PLUS ÉTROITE", "VISTA MÁS ESTRECHA", "ENGERE SICHT", "VISTA PIÙ STRETTA" },
    [OS_ACT_FOV_WIDE]    = { "WIDER VIEW", "VUE PLUS LARGE", "VISTA MÁS AMPLIA", "WEITERE SICHT", "VISTA PIÙ AMPIA" },
    [OS_ACT_FOV_RESET]   = { "ORIGINAL VIEW", "VUE D'ORIGINE", "VISTA ORIGINAL", "ORIGINALSICHT", "VISTA ORIGINALE" },
    [OS_ACT_UP]          = { "UP", "HAUT", "ARRIBA", "NACH OBEN", "SU" },
    [OS_ACT_DOWN]        = { "DOWN", "BAS", "ABAJO", "NACH UNTEN", "GIÙ" },
    [OS_ACT_LEFT]        = { "LEFT", "GAUCHE", "IZQUIERDA", "NACH LINKS", "SINISTRA" },
    [OS_ACT_RIGHT]       = { "RIGHT", "DROITE", "DERECHA", "NACH RECHTS", "DESTRA" },
    [OS_ACT_CONFIRM]     = { "CONFIRM", "CONFIRMER", "CONFIRMAR", "BESTÄTIGEN", "CONFERMA" },
    [OS_ACT_BACK]        = { "BACK", "RETOUR", "ATRÁS", "ZURÜCK", "INDIETRO" },
    [OS_ACT_START]       = { "START / SKIP", "COMMENCER / PASSER", "EMPEZAR / SALTAR", "START / WEITER", "INIZIA / SALTA" },
    [OS_ACT_COLOUR]      = { "CHANGE COLOR", "CHANGER COULEUR", "CAMBIAR COLOR", "FARBE WECHSELN", "CAMBIA COLORE" },
    [OS_ACT_TEXT_BACK]   = { "SCROLL TEXT BACK", "TEXTE PRÉCÉDENT", "TEXTO ANTERIOR", "TEXT ZURÜCK", "TESTO INDIETRO" },
    [OS_ACT_TEXT_ON]     = { "SCROLL TEXT ON", "TEXTE SUIVANT", "TEXTO SIGUIENTE", "TEXT WEITER", "TESTO AVANTI" },
    [OS_ACT_SHUFFLE]     = { "SHUFFLE MUSIC", "LECTURE ALÉATOIRE", "MÚSICA ALEATORIA", "ZUFALLSMUSIK", "MUSICA CASUALE" },
    [OS_ACT_REPEAT]      = { "REPEAT MUSIC", "RÉPÉTER MUSIQUE", "REPETIR MÚSICA", "MUSIK WIEDERHOLEN", "RIPETI MUSICA" },
};

/* ---- the state ---- */
enum { ROW_RESUME, ROW_RESTART, ROW_LEAVE, ROW_DEFAULTS, ROW_FULL, ROW_FPS, ROW_SHAKES, ROW_TITLE, ROW_QUIT, ROWS };
enum { IN_PANEL, IN_FIRST, IN_SECOND };         /* where the cursor is: the panel, or a column of the controls */
enum { SECOND = OS_ACT_UP, DRIVE_ROWS = SECOND, MENU_ROWS = OS_ACTS - SECOND };

static int   s_open, s_lang;
static int   s_row[ROWS], s_rows;       /* the panel's */
static int   s_in, s_at;                /* the cursor: where, and the row there */
static int   s_wait;                    /* the next key or button is for the control chosen */
static int   s_age;                     /* ticks since it opened */
static int   s_ask, s_answer;           /* the question over it: the row that asks, 0 none; 0 yes, 1 no */
static float s_x, s_y;                  /* the pointer, in game pixels */
static int   s_moved, s_clicked;

typedef struct Box { float x0, y0, x1, y1; } Box;
static struct {
    int tall, controls;                 /* controls: there is a device whose buttons they are */
    Box window, safe, panel, content;
    float row, text;                    /* the panel's */
    float title, head;
    float line, small, first, wide, gap;        /* the controls': a row, its text, the first one, a column, between them */
    float foot, foot_text;
} s_l;
static Box s_band;                      /* the cursor on its way */
static int s_soft_made;                 /* what is behind it, below */
static void soft_free(void);

static const char *say(int t) { return k_text[t][s_lang]; }
static float width(Box b) { return b.x1 - b.x0; }
static int   column_rows(int in) { return in == IN_FIRST ? DRIVE_ROWS : MENU_ROWS; }

static void rows_now(void)
{
    s_rows = 0;
    s_row[s_rows++] = ROW_RESUME;
    if (os_race_shown()) {
        s_row[s_rows++] = ROW_RESTART;
        s_row[s_rows++] = ROW_LEAVE;
    }
    if (s_l.controls)
        s_row[s_rows++] = ROW_DEFAULTS;
    if (!HOST_MOBILE)
        s_row[s_rows++] = ROW_FULL;
    s_row[s_rows++] = ROW_FPS;
    if (os_rumble_can())
        s_row[s_rows++] = ROW_SHAKES;
    if (!os_title_shown())
        s_row[s_rows++] = ROW_TITLE;
    if (!HOST_MOBILE)
        s_row[s_rows++] = ROW_QUIT;
}

static void lay_out(void)
{
    const RrView *v = rr_view();
    float room;

    s_l.controls = !os_touch_screen() || os_input_has_pad();
    rows_now();
    s_l.tall = v->tall;
    s_l.window = (Box){ v->x0, v->y0, v->x1, v->y1 };
    s_l.safe = (Box){ v->safe_x0, v->safe_y0, v->safe_x1, v->safe_y1 };
    if (v->tall) {
        s_l.title = fminf(fmaxf(v->h * 0.04f, 28), 40);
        s_l.foot_text = fminf(fmaxf(v->h * 0.02f, 13), 17);
        s_l.head = s_l.foot_text + 1;
        s_l.row = fminf(fmaxf(v->h * 0.044f, 26), 46);
        s_l.text = s_l.row * 0.46f;
        s_l.foot = s_l.safe.y1 - s_l.foot_text * 1.9f;
        s_l.panel = (Box){ v->x0, s_l.foot - (float)s_rows * s_l.row - 18, v->x1, s_l.foot };
        s_l.content = (Box){ s_l.safe.x0 + 14, s_l.safe.y0 + fminf(fmaxf(v->h * 0.075f, 48), 78), s_l.safe.x1 - 14, s_l.panel.y0 - 8 };
        s_l.gap = 20;
        room = s_l.content.y1 - s_l.content.y0;
        s_l.line = fminf(fmaxf(room / (DRIVE_ROWS + 1.3f), 14), 44);
        s_l.small = fminf(s_l.line * 0.6f, 14);
    } else {
        s_l.title = 29;
        s_l.head = 14;
        s_l.foot_text = 13;
        s_l.foot = s_l.safe.y1 - 24;
        s_l.row = fminf(26, (s_l.foot - s_l.safe.y0 - 34) / (float)s_rows);
        s_l.text = 14;
        s_l.panel = (Box){ v->x0, v->y0, s_l.safe.x0 + 140, s_l.foot };
        s_l.content = (Box){ s_l.panel.x1 + 10, s_l.safe.y0 + 31, s_l.safe.x1 - 8, s_l.foot - 4 };
        if (width(s_l.content) > 470) {         /* a very wide window keeps them together */
            float over = (width(s_l.content) - 470) / 2;
            s_l.content.x0 += over;
            s_l.content.x1 -= over;
        }
        s_l.gap = 22;
        room = s_l.content.y1 - s_l.content.y0;
        s_l.line = fminf(room / (DRIVE_ROWS + 1.3f), 22);
        s_l.small = s_l.line * 0.72f;
    }
    /* in the middle of what room is left */
    s_l.first = s_l.content.y0 + (room - s_l.line * (DRIVE_ROWS + 1.3f)) / 2 + s_l.line * 1.3f;
    s_l.wide = (width(s_l.content) - s_l.gap) / 2;
}

static Box panel_box(int i)
{
    float top = s_l.tall ? s_l.panel.y0 + 9 : (s_l.safe.y0 + 34 + s_l.foot - (float)s_rows * s_l.row) / 2;
    return (Box){ s_l.panel.x0, top + (float)i * s_l.row, s_l.panel.x1, top + (float)(i + 1) * s_l.row };
}

static Box control_box(int in, int i)
{
    float x = s_l.content.x0 + (in == IN_SECOND ? s_l.wide + s_l.gap : 0), y = s_l.first + (float)i * s_l.line;
    return (Box){ x, y, x + s_l.wide, y + s_l.line };
}

/* Fingers have no key for the field of view: without other controls to show, it stands there. */
static Box fov_box(void)
{
    float y = s_l.content.y0 + (s_l.content.y1 - s_l.content.y0) * 0.42f, h = s_l.tall ? 44 : 30;
    return (Box){ s_l.content.x0, y - h, s_l.content.x1, y };
}

static float fov_arrow(int way)         /* the middle of the left (-1) or right one */
{
    Box b = fov_box();
    return way > 0 ? b.x1 - 24 : b.x1 - 24 - (s_l.tall ? 130 : 110);
}

static Box answer_box(int i)
{
    float x = (s_l.safe.x0 + s_l.safe.x1) / 2, w = fminf(width(s_l.safe) / 2, 210);
    float y = (s_l.window.y0 + s_l.window.y1) / 2 + s_l.row * (0.6f + (float)i * 1.15f);
    return (Box){ x - w, y, x + w, y + s_l.row };
}

static int inside(Box b) { return s_x >= b.x0 && s_x < b.x1 && s_y >= b.y0 && s_y < b.y1; }

/* ---- a tick ---- */
int os_menu_open(void) { return s_open; }

void os_menu_begin(void)
{
    s_lang = os_dialog_lang(os_language());
    s_in = IN_PANEL;
    s_at = s_wait = s_ask = s_moved = s_clicked = s_age = 0;
    s_open = 1;
    s_soft_made = 0;
    lay_out();
    s_band = panel_box(0);
    host_window_pointer(1);
    os_ui_flush();
}

static void leave(void)
{
    os_view_save();
    host_window_pointer(0);
    soft_free();
    s_open = 0;
}

void os_menu_mouse(float x, float y, int click)
{
    const RrView *v = rr_view();
    if (!s_open)
        return;
    s_x = v->x0 + x * v->w;
    s_y = v->y0 + y * v->h;
    s_moved = 1;
    s_clicked |= click;
}

static void choose(void)
{
    if (s_in != IN_PANEL) {
        s_wait = 1;
        return;
    }
    switch (s_row[s_at]) {
    case ROW_RESUME:
        leave();
        break;
    case ROW_DEFAULTS:
        os_bind_defaults();
        os_bind_save();
        break;
    case ROW_FULL:
        host_window_fullscreen(!host_window_is_fullscreen());
        break;
    case ROW_FPS:
        os_view_set_fps(!os_view_fps());
        break;
    case ROW_SHAKES:
        os_view_set_vibration(!os_view_vibration());
        if (os_view_vibration())
            os_rumble_sample();
        break;
    case ROW_RESTART:
    case ROW_LEAVE:
    case ROW_TITLE:
    case ROW_QUIT:
        s_ask = s_row[s_at];
        s_answer = 1;
        break;
    }
}

static void answer(void)
{
    int what = s_ask;
    s_ask = 0;
    if (s_answer)
        return;
    leave();
    if (what == ROW_QUIT)
        os_request_quit();
    else if (what == ROW_TITLE)
        os_title_request();
    else
        os_race_request(what == ROW_RESTART ? OS_RACE_RESTART : OS_RACE_QUIT);
}

static void take_next(void)
{
    int vk = os_ui_raw_key(), keys = !os_touch_screen(), act = s_in == IN_FIRST ? s_at : SECOND + s_at;
    unsigned pad = os_ui_raw_pad();

    if (vk == 0x1B || s_clicked)                /* as it was */
        s_wait = 0;
    else if (pad ? os_bind_set(act, 1, (int)(pad & (~pad + 1))) : keys && vk && os_bind_set(act, 0, vk)) {
        os_bind_save();
        s_wait = 0;
    }
}

/* What the pointer or a finger is on becomes the chosen one; 1 when there is something. */
static int point(void)
{
    int in, i;

    if (s_ask) {
        for (i = 0; i < 2; i++)
            if (inside(answer_box(i))) {
                s_answer = i;
                return 1;
            }
        return 0;
    }
    for (i = 0; i < s_rows; i++)
        if (inside(panel_box(i))) {
            s_in = IN_PANEL;
            s_at = i;
            return 1;
        }
    for (in = IN_FIRST; in <= IN_SECOND && s_l.controls; in++)
        for (i = 0; i < column_rows(in); i++)
            if (inside(control_box(in, i))) {
                s_in = in;
                s_at = i;
                return 1;
            }
    return 0;
}

static void tap_fov(void)
{
    float less = fov_arrow(-1), more = fov_arrow(1);
    if (!s_l.controls && inside(fov_box()) && s_x > less - 30)
        os_view_fov_step(s_x < less + 26 ? -1 : s_x > more - 26 ? 1 : 0);
}

/* to a column from the row at height y */
static void enter(int in, float y)
{
    int rows = in == IN_PANEL ? s_rows : column_rows(in), i;
    Box b = in == IN_PANEL ? panel_box(0) : control_box(in, 0);
    i = (int)floorf((y - b.y0) / (b.y1 - b.y0));
    s_in = in;
    s_at = i < 0 ? 0 : i >= rows ? rows - 1 : i;
}

static void walk(uint32_t b)
{
    Box here = s_in == IN_PANEL ? panel_box(s_at) : control_box(s_in, s_at);
    float y = (here.y0 + here.y1) / 2;
    int rows = s_in == IN_PANEL ? s_rows : column_rows(s_in);

    if (b & (OS_PAD_UP | OS_PAD_DOWN)) {
        int to = s_at + (b & OS_PAD_DOWN ? 1 : -1);
        if (to >= 0 && to < rows) {
            s_at = to;
        } else if (s_l.tall && s_l.controls && s_in == IN_PANEL) {     /* the panel is below the columns */
            s_in = IN_FIRST;
            s_at = to < 0 ? DRIVE_ROWS - 1 : 0;
        } else if (s_l.tall && s_in != IN_PANEL) {
            s_in = IN_PANEL;
            s_at = to < 0 ? s_rows - 1 : 0;
        } else {
            s_at = to < 0 ? rows - 1 : 0;
        }
    }
    if (!(b & (OS_PAD_LEFT | OS_PAD_RIGHT)) || !s_l.controls)
        return;
    if (s_l.tall) {
        if (s_in != IN_PANEL)
            enter(s_in == IN_FIRST ? IN_SECOND : IN_FIRST, y);
    } else {
        enter((s_in + (b & OS_PAD_RIGHT ? 1 : 2)) % 3, y);
    }
}

void os_menu_step(void)
{
    uint32_t b = os_ui_pressed();
    int over;

    s_age++;
    lay_out();
    if (!s_l.controls && s_in != IN_PANEL) {            /* the controller went */
        s_in = IN_PANEL;
        s_wait = 0;
    }
    if (s_in == IN_PANEL && s_at >= s_rows)
        s_at = s_rows - 1;
    {
        float x, y;
        if (os_ui_tap(&x, &y)) {
            s_x = x;
            s_y = y;
            s_moved = s_clicked = 1;
        }
    }
    if (s_wait) {
        take_next();
    } else {
        over = s_moved && point();
        if (s_clicked && !over && !s_ask)
            tap_fov();
        if (s_ask) {
            if (b & (OS_PAD_UP | OS_PAD_DOWN))
                s_answer ^= 1;
            if (b & OS_PAD_CIRCLE)
                s_ask = 0;
            else if ((b & OS_PAD_CROSS) || (s_clicked && over))
                answer();
        } else if (os_ui_raw_key() == 0x70 || (b & OS_PAD_CIRCLE)) {
            leave();
        } else if ((b & OS_PAD_CROSS) || (s_clicked && over)) {
            choose();
        } else {
            walk(b);
        }
    }
    s_moved = s_clicked = 0;
}

/* ---- its looks ---- */
/* alpha, blue, green, red */
#define WHITE   0xffffffffu
#define BLACK   0xff000000u
#define RED     0xff2c2cf0u
#define RED2    0xff3838f4u             /* the band's lower edge */
#define ROAD    0x602828d8u
#define CLEAR(c) ((c) & 0x00ffffffu)

static void corners(GfxList *l, Box b, GfxColor a, GfxColor c, GfxColor d, GfxColor e)     /* above, below */
{
    GfxVtx *v = gfx_vtx(4);
    v[0] = (GfxVtx){ .x = b.x0, .y = b.y0, .color = a };
    v[1] = (GfxVtx){ .x = b.x1, .y = b.y0, .color = c };
    v[2] = (GfxVtx){ .x = b.x0, .y = b.y1, .color = d };
    v[3] = (GfxVtx){ .x = b.x1, .y = b.y1, .color = e };
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR, v, 4);
}

static void fill(GfxList *l, Box b, GfxColor c) { corners(l, b, c, c, c, c); }

static void triangle(GfxList *l, float x, float y, float size, int way, GfxColor c)
{
    GfxVtx *v = gfx_vtx(3);
    float tip = size / 2 * (float)way;
    v[0] = (GfxVtx){ .x = x + tip, .y = y, .color = c };
    v[1] = (GfxVtx){ .x = x - tip, .y = y - size * 0.6f, .color = c };
    v[2] = (GfxVtx){ .x = x - tip, .y = y + size * 0.6f, .color = c };
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR, v, 3);
}

/* Across a box's middle, no wider than it; align -1, 0, 1. The letters' own middle is a little above that of their
   line. */
static void text_in(GfxList *l, Box b, float size, int align, GfxColor c, const char *s)
{
    float w = os_ui_width(s, size), room = width(b);
    if (w > room && w > 0) {
        float k = fmaxf(room / w, 0.45f);
        size *= k;
        w *= k;
    }
    os_ui_text(l, align < 0 ? b.x0 : align > 0 ? b.x1 - w : (b.x0 + b.x1 - w) / 2, (b.y0 + b.y1) / 2 - size * 0.46f, size, c, s);
}

/* ---- behind it: the game's picture, out of focus ---- */
/* It is made once, when the menu opens, out of the picture shown last: made small, and there each pixel becomes the
   mean of those around it, sideways and then up and down. */
enum { SMALL = 4, SPREAD = 6 };         /* game pixels in one of the small picture's; how far it looks */
static GfxTarget *s_soft[3];            /* twice the small size, the small one, and one to go through */
static uint32_t   s_soft_losses;

static void soft_free(void)
{
    int i;
    for (i = 0; i < 3; i++) {
        gfx_target_free(s_soft[i]);
        s_soft[i] = NULL;
    }
}

/* All of the picture of, w x h, over all of to, moved by dx, dy of its pixels: share of it, the rest what is there. */
static void lay_over(GfxList *l, const GfxTarget *to, float w, float h, float dx, float dy, float share)
{
    GfxColor c = GFX_RGBA(255, 255, 255, (uint32_t)(share * 255 + 0.5f));
    GfxVtx *v = gfx_vtx(2);
    v[0] = (GfxVtx){ .x = 0, .y = 0, .u = dx, .v = dy, .color = c };
    v[1] = (GfxVtx){ .x = to->w, .y = to->h, .u = w + dx, .v = h + dy, .color = c };
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR | GFX_V_UV, v, 2);
}

static void soft_into(GfxList *l, const GfxTarget *to, const GfxTarget *of)
{
    gfx_target(l, to);
    gfx_scissor(l, 0, 0, to->w - 1, to->h - 1);
    gfx_clear(l, GFX_CLEAR_COLOR, 0xff000000u, 0, 0);
    gfx_texture_target(l, of);
}

static void soft_make(GfxList *l)
{
    const RrView *v = rr_view();
    int w = (int)(v->w / SMALL + 0.5f), h = (int)(v->h / SMALL + 0.5f), i, turn;

    s_soft[0] = gfx_target_new(w * 2, h * 2, 1, 0);
    s_soft[1] = gfx_target_new(w, h, 1, 0);
    s_soft[2] = gfx_target_new(w, h, 1, 0);
    s_soft_losses = gfx_target_losses();
    s_soft_made = 1;
    gfx_enable(l, GFX_TEXTURE);
    gfx_tex_func(l, GFX_TF_MODULATE, 0);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);

    soft_into(l, s_soft[0], gfx_last_frame());          /* that one counts as 480 x 272 */
    for (i = 0; i < 16; i++)
        lay_over(l, s_soft[0], 480, 272, ((float)(i % 4) - 1.5f) * 120.0f / (float)s_soft[0]->w,
                 ((float)(i / 4) - 1.5f) * 68.0f / (float)s_soft[0]->h, 1.0f / (float)(i + 1));
    soft_into(l, s_soft[1], s_soft[0]);
    lay_over(l, s_soft[1], (float)w * 2, (float)h * 2, 0, 0, 1);
    for (turn = 0; turn < 4; turn++) {
        int from = 1 + turn % 2;
        float sum = 0;
        soft_into(l, s_soft[3 - from], s_soft[from]);
        for (i = -SPREAD; i <= SPREAD; i++) {
            float part = expf(-(float)(i * i) / (SPREAD * SPREAD * 0.4f));
            sum += part;
            lay_over(l, s_soft[1], (float)w, (float)h, turn % 2 ? 0 : (float)i, turn % 2 ? (float)i : 0, part / sum);
        }
    }
    gfx_target(l, NULL);
    gfx_scissor(l, 0, 0, 479, 271);
    gfx_disable(l, GFX_SCISSOR);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
}

static void draw_behind(GfxList *l)
{
    enum { STEP = 47 };
    const GfxColor cross = 0x70707070u;
    Box w = s_l.window, c = s_l.content;
    float high = w.y1 - w.y0, x, y;
    int across = (int)(width(w) / STEP) + 1, down = (int)(high / STEP) + 1, i, n = 0;
    GfxVtx *v;

    if (!s_soft_made)
        soft_make(l);
    if (s_soft[1] && s_soft_losses == gfx_target_losses()) {
        gfx_anchor(l, GFX_ANCHOR_FILL);
        gfx_enable(l, GFX_TEXTURE);
        gfx_texture_target(l, s_soft[1]);
        gfx_tex_func(l, GFX_TF_MODULATE, 0);
        gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
        v = gfx_vtx(2);
        v[0] = (GfxVtx){ .x = 0, .y = 0, .u = 0, .v = 0, .color = WHITE };
        v[1] = (GfxVtx){ .x = 480, .y = 272, .u = s_soft[1]->w, .v = s_soft[1]->h, .color = WHITE };
        gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR | GFX_V_UV, v, 2);
        gfx_tex_func(l, GFX_TF_MODULATE, 1);
        gfx_anchor(l, GFX_ANCHOR_CENTRE);
    } else {                            /* lost with the graphics device */
        fill(l, w, 0xff909090u);
    }
    fill(l, w, 0xa8ffffffu);            /* pale, as the menus' paper is, for black letters */

    v = gfx_vtx(across * down * 4);
    for (i = 0; i < across * down; i++) {               /* none behind the letters */
        x = w.x0 + 30 + (float)(i % across) * STEP;
        y = w.y0 + 18 + (float)(i / across) * STEP;
        if (x > c.x0 - 6 && x < c.x1 + 6 && y > c.y0 - 6 && y < c.y1 + 6)
            continue;
        v[n++] = (GfxVtx){ .x = x - 3, .y = y - 0.3f, .color = cross };
        v[n++] = (GfxVtx){ .x = x + 3, .y = y + 0.3f, .color = cross };
        v[n++] = (GfxVtx){ .x = x - 0.3f, .y = y - 3, .color = cross };
        v[n++] = (GfxVtx){ .x = x + 0.3f, .y = y + 3, .color = cross };
    }
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR, v, n);

    if (!s_l.controls)
        return;
    /* the road, coming down out of the title between the columns */
    x = c.x0 + s_l.wide + s_l.gap / 2;
    corners(l, (Box){ x - 7, w.y0, x + 7, w.y0 + high * 0.5f }, CLEAR(ROAD), CLEAR(ROAD), ROAD, ROAD);
    fill(l, (Box){ x - 7, w.y0 + high * 0.5f, x + 7, s_l.tall ? s_l.panel.y0 : s_l.foot }, ROAD);
}

static void draw_title(GfxList *l)
{
    Box w = s_l.window, s = s_l.safe;
    float h = s_l.title;
    corners(l, (Box){ w.x0, w.y0, w.x1, s.y0 + h * 1.35f }, 0xe0000000u, 0xe0000000u, 0, 0);
    text_in(l, (Box){ s.x0 + 150, s.y0 + 1, s.x1 - 6, s.y0 + 1 + h * 0.92f }, h, 1, 0x60ffffffu, say(T_CONTROLS));
    text_in(l, (Box){ s.x0 + (s_l.tall ? 14 : 7), s.y0 + 5, s.x0 + 140, s.y0 + 5 + s_l.head * 0.92f }, s_l.head, -1, WHITE, say(T_PAUSE));
}

/* The red band goes to what is chosen, solid at its left and gone at its right. */
static void draw_band(GfxList *l)
{
    Box to = s_in == IN_PANEL ? panel_box(s_at) : control_box(s_in, s_at), b;
    float k = 0.45f, mid;
    if (s_in != IN_PANEL)
        to.x0 -= 4;
    s_band.x0 += (to.x0 - s_band.x0) * k;
    s_band.x1 += (to.x1 - s_band.x1) * k;
    s_band.y0 += (to.y0 - s_band.y0) * k;
    s_band.y1 += (to.y1 - s_band.y1) * k;
    b = s_band;
    mid = b.x0 + width(b) * 0.66f;
    corners(l, (Box){ b.x0, b.y0, mid, b.y1 }, RED, RED, RED2, RED2);
    corners(l, (Box){ mid, b.y0, b.x1, b.y1 }, RED, CLEAR(RED) | 0x30000000u, RED2, CLEAR(RED2) | 0x30000000u);
}

static void draw_panel(GfxList *l)
{
    int i;
    for (i = 0; i < s_rows; i++) {
        static const int name[ROWS] = { T_RESUME, T_RESTART, T_LEAVE, T_DEFAULTS, T_FULL, T_FPS, T_SHAKES, T_TITLE, T_QUIT };
        int row = s_row[i], here = s_in == IN_PANEL && s_at == i;
        GfxColor c = here ? WHITE : BLACK;
        Box b = panel_box(i);
        b.x0 = s_l.safe.x0 + (s_l.tall ? 16 : 7);
        b.x1 = s_l.tall ? s_l.safe.x1 - 16 : b.x1 - 7;
        if (row == ROW_FPS || row == ROW_SHAKES) {
            int on = row == ROW_FPS ? os_view_fps() : os_view_vibration();
            text_in(l, b, s_l.text, 1, here ? WHITE : on ? RED : 0xff686868u, say(on ? T_ON : T_OFF));
            b.x1 -= s_l.text * 2.6f;
        }
        text_in(l, b, s_l.text, -1, c, say(row == ROW_FULL && host_window_is_fullscreen() ? T_WINDOW : name[row]));
    }
}

static void draw_controls(GfxList *l)
{
    int in, i, is_pad = os_input_has_pad() && (os_touch_screen() || os_input_device() != 0);
    for (in = IN_FIRST; in <= IN_SECOND; in++) {
        Box h = control_box(in, 0);
        float y = h.y0 - 3, mark = s_l.small * 0.85f, mid = y - s_l.line / 2;
        fill(l, (Box){ h.x0, mid - mark / 2, h.x0 + mark, mid + mark / 2 }, in == IN_FIRST ? RED : 0xff383838u);
        text_in(l, (Box){ h.x0 + mark + 5, y - s_l.line, h.x1, y }, s_l.small * 1.12f, -1, BLACK,
                say(in == IN_FIRST ? T_DRIVING : T_MENUS));
        fill(l, (Box){ h.x0, y, h.x1, y + 0.8f }, BLACK);
        for (i = 0; i < column_rows(in); i++) {
            Box b = control_box(in, i), k = b;
            int here = s_in == in && s_at == i, wait = here && s_wait;
            char label[64];
            float w, high;
            os_bind_label(in == IN_FIRST ? i : SECOND + i, is_pad, label, sizeof label);
            if (!label[0])
                snprintf(label, sizeof label, "-");
            if (wait)
                snprintf(label, sizeof label, "%s", say(T_PRESS));
            w = fminf(fmaxf(os_ui_width(label, s_l.small) + s_l.small * 0.9f, s_l.small * 2.2f), width(b) * 0.46f);
            k.x1 -= 2;
            k.x0 = k.x1 - w;
            high = fminf(s_l.line * 0.86f, s_l.small * 2);
            k.y0 = (b.y0 + b.y1 - high) / 2;
            k.y1 = k.y0 + high;
            if (i && !here && !(s_in == in && s_at == i - 1))
                fill(l, (Box){ b.x0, b.y0 - 0.2f, b.x1, b.y0 + 0.2f }, 0x30000000u);
            fill(l, k, wait ? s_age / 20 % 2 ? 0xff1c1cb0u : RED : here ? WHITE : 0xff505050u);
            text_in(l, (Box){ k.x0 + 2, k.y0, k.x1 - 2, k.y1 }, s_l.small, 0, here && !wait ? RED : WHITE, label);
            text_in(l, (Box){ b.x0 + 3, b.y0, k.x0 - 5, b.y1 }, s_l.small, -1, here ? WHITE : BLACK, k_act[in == IN_FIRST ? i : SECOND + i][s_lang]);
        }
    }
}

/* a phone without a controller: the field of view, and how the rest would come */
static void draw_touch(GfxList *l)
{
    Box b = fov_box();
    float size = s_l.tall ? 18 : 15, less = fov_arrow(-1), more = fov_arrow(1), y = (b.y0 + b.y1) / 2;
    char text[32];
    fill(l, (Box){ b.x0, b.y1, b.x1, b.y1 + 0.8f }, BLACK);
    text_in(l, (Box){ b.x0 + 3, b.y0, less - 20, b.y1 }, size, -1, BLACK, say(T_FOV));
    triangle(l, less, y, size, -1, 0xff585858u);
    triangle(l, more, y, size, 1, 0xff585858u);
    snprintf(text, sizeof text, "%d%%", (int)(os_view_fov() * 100 + 0.5f));
    text_in(l, (Box){ less + 14, b.y0, more - 14, b.y1 }, size, 0, RED, text);
    text_in(l, (Box){ b.x0, b.y1 + 16, b.x1, b.y1 + 16 + size * 1.3f }, size * 0.85f, 0, 0xff404040u, say(N_CONNECT));
    text_in(l, (Box){ b.x0, b.y1 + 16 + size * 1.3f, b.x1, b.y1 + 16 + size * 2.6f }, size * 0.85f, 0, 0xff404040u, say(N_CONNECT2));
}

static void draw_foot(GfxList *l)
{
    static const int help[ROWS] = { H_RESUME, H_RESTART, H_LEAVE, H_DEFAULTS, H_FULL, H_FPS, H_SHAKES, H_TITLE, H_QUIT };
    Box b = { s_l.window.x0, s_l.foot, s_l.window.x1, s_l.window.y1 };
    int t = s_wait ? os_touch_screen() ? H_WAIT_PAD : H_WAIT : s_in != IN_PANEL ? H_CONTROL : help[s_row[s_at]];
    float right = s_l.safe.x1 - 7, keys = 0;
    char hint[96];

    if (t == H_FULL && host_window_is_fullscreen())
        t = H_WINDOW;
    fill(l, b, 0xff7c7c7cu);
    if (os_input_device() != 2 && !s_wait) {
        snprintf(hint, sizeof hint, OS_CH_CROSS " %s   " OS_CH_CIRCLE " %s", say(T_CHOOSE), say(T_BACK));
        keys = os_ui_hint_line(l, 0, 0, s_l.foot_text * 0.85f, hint, 0);
        os_ui_hint_line(l, right - keys, (b.y0 + s_l.safe.y1) / 2 - s_l.foot_text * 0.85f * 0.46f, s_l.foot_text * 0.85f, hint, 1);
        keys += 12;
    }
    text_in(l, (Box){ s_l.safe.x0 + (s_l.tall ? 14 : 7), b.y0, right - keys, s_l.safe.y1 }, s_l.foot_text, -1, WHITE, say(t));
}

static void draw_question(GfxList *l)
{
    static const int question[ROWS] = {
        [ROW_RESTART] = Q_RESTART, [ROW_LEAVE] = Q_LEAVE, [ROW_TITLE] = Q_TITLE, [ROW_QUIT] = Q_QUIT
    };
    const GfxColor red = 0xd02828d8u;
    float mid = (s_l.window.y0 + s_l.window.y1) / 2, size = s_l.tall ? 18 : 15;
    Box s = s_l.safe;
    int i;
    fill(l, s_l.window, 0xd8000000u);
    text_in(l, (Box){ s.x0 + 12, mid - size * 3.4f, s.x1 - 12, mid - size * 2.2f }, size, 0, WHITE, say(question[s_ask]));
    text_in(l, (Box){ s.x0 + 12, mid - size * 2, s.x1 - 12, mid - size * 0.8f }, size, 0, WHITE,
            say(s_ask == ROW_RESTART || s_ask == ROW_LEAVE ? Q_RACE_LOST : Q_LOST));
    for (i = 0; i < 2; i++) {
        Box b = answer_box(i);
        float side = width(b) * 0.28f;
        if (i == s_answer) {
            corners(l, (Box){ b.x0, b.y0, b.x0 + side, b.y1 }, CLEAR(red), red, CLEAR(red), red);
            fill(l, (Box){ b.x0 + side, b.y0, b.x1 - side, b.y1 }, red);
            corners(l, (Box){ b.x1 - side, b.y0, b.x1, b.y1 }, red, CLEAR(red), red, CLEAR(red));
        }
        text_in(l, b, s_l.text, 0, i == s_answer ? WHITE : 0xffb0b0b0u, say(i ? T_NO : T_YES));
    }
}

void os_menu_draw(GfxList *l)
{
    lay_out();                          /* the window may have been resized */
    os_ui_begin(l);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_shade_smooth(l, 1);
    draw_behind(l);
    fill(l, s_l.panel, 0xd0ffffffu);
    if (s_l.tall)
        corners(l, s_l.panel, 0x90000000u, 0x30000000u, 0x18000000u, 0);
    else
        corners(l, s_l.panel, 0xc0000000u, 0x20000000u, 0x30000000u, 0);
    draw_title(l);
    draw_band(l);
    draw_panel(l);
    if (s_l.controls)
        draw_controls(l);
    else
        draw_touch(l);
    draw_foot(l);
    if (s_ask)
        draw_question(l);
    gfx_reset_state(l);
}
