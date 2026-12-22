/* save.c: the player's saves and the dialogs around them.
 *
 * A slot is a folder <game><slot> in the save folder, as on the memory stick:
 *   DATA.BIN    what the game wrote, whole; a slot without it is empty
 *   SAVE.TXT    the titles the game gave and when it was saved, for the lists
 *   ICON0.PNG   the game's picture for it
 * Each file is replaced in one step (host_write_file), DATA.BIN first. */
#include <limits.h>
#include <stdlib.h>

#include "host/host.h"
#include "os/os_int.h"
#include "rr/rr_view.h"

/* ---- the files ---- */
static void slot_path(char out[1200], const char *game, const char *slot, const char *file)
{
    snprintf(out, 1200, "%s/%.15s%.19s%s%s", host_save_dir(), game, slot, file ? "/" : "", file ? file : "");
}

static int64_t file_size(const char *path)
{
    FILE *f = host_fopen(path, "rb");
    long n;
    if (!f)
        return -1;
    n = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    fclose(f);
    return n;
}

static int slot_exists(const char *game, const char *slot)
{
    char p[1200];
    slot_path(p, game, slot, "DATA.BIN");
    return file_size(p) >= 0;
}

/* "key = value" at o + at; a line break and a backslash in the value are written \n and \\ */
static size_t put_value(char *o, size_t at, size_t cap, const char *key, const char *v)
{
    if (at + strlen(key) + 8 >= cap)
        return at;
    at += (size_t)snprintf(o + at, cap - at, "%s = ", key);
    for (; v && *v && at + 4 < cap; v++) {
        if (*v == '\r')
            continue;
        if (*v == '\n' || *v == '\\')
            o[at++] = '\\';
        o[at++] = *v == '\n' ? 'n' : *v;
    }
    o[at++] = '\n';
    o[at] = 0;
    return at;
}

/* key's value in a SAVE.TXT */
static void get_value(const char *txt, const char *key, char *out, size_t cap)
{
    size_t k = strlen(key), o = 0;
    out[0] = 0;
    while (*txt) {
        if (strncmp(txt, key, k) == 0 && strncmp(txt + k, " = ", 3) == 0) {
            for (txt += k + 3; *txt && *txt != '\n' && *txt != '\r' && o + 1 < cap; txt++) {
                if (*txt == '\\' && (txt[1] == 'n' || txt[1] == '\\'))
                    out[o++] = *++txt == 'n' ? '\n' : '\\';
                else
                    out[o++] = *txt;
            }
            out[o] = 0;
            return;
        }
        txt += strcspn(txt, "\n");
        txt += *txt == '\n';
    }
}

static int write_slot(const OsSaveRequest *r)
{
    enum { CAP = 6000 };
    char p[1200], *t;
    int k;
    slot_path(p, r->game, r->slot, NULL);
    if (!host_mkdir(p))
        return OS_SAVE_SAVE_NO_STICK;
    slot_path(p, r->game, r->slot, "DATA.BIN");
    k = host_write_file(p, r->data, r->data_size > 0 ? (size_t)r->data_size : 0);
    if (k != 1)
        return k < 0 ? OS_SAVE_SAVE_FULL : OS_SAVE_SAVE_ACCESS;
    /* the save itself is safe now: the rest only dresses it */
    if ((t = malloc(CAP)) != NULL) {
        char when[80];
        size_t n = 0;
        OsDate d;
        os_date(&d);
        snprintf(when, sizeof when, "%04d-%02d-%02d %02d:%02d:%02d", d.year, d.month, d.day, d.hour, d.minute, d.second);
        n = put_value(t, n, CAP, "saved", when);
        n = put_value(t, n, CAP, "title", r->title);
        n = put_value(t, n, CAP, "save_title", r->save_title);
        n = put_value(t, n, CAP, "detail", r->detail);
        slot_path(p, r->game, r->slot, "SAVE.TXT");
        host_write_file(p, t, n);
        free(t);
    }
    if (r->icon && r->icon_size > 0) {
        slot_path(p, r->game, r->slot, "ICON0.PNG");
        host_write_file(p, r->icon, (size_t)r->icon_size);
    }
    return OS_SAVE_OK;
}

static int read_slot(OsSaveRequest *r)
{
    char p[1200];
    int64_t n;
    size_t got;
    FILE *f;
    slot_path(p, r->game, r->slot, "DATA.BIN");
    n = file_size(p);
    if (n < 0)
        return OS_SAVE_LOAD_NO_DATA;
    if (n == 0 || n > r->data_cap)
        return OS_SAVE_LOAD_BROKEN;
    if (!(f = host_fopen(p, "rb")))
        return OS_SAVE_LOAD_ACCESS;
    got = fread(r->data, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n)
        return OS_SAVE_LOAD_BROKEN;
    r->data_size = (int32_t)n;
    return OS_SAVE_OK;
}

static int delete_slot(const OsSaveRequest *r)
{
    static const char *const files[] = { "DATA.BIN", "SAVE.TXT", "ICON0.PNG" };
    char p[1200];
    int i;
    if (!slot_exists(r->game, r->slot))
        return OS_SAVE_DELETE_NO_DATA;
    for (i = 0; i < 3; i++) {
        slot_path(p, r->game, r->slot, files[i]);
        host_remove(p);
    }
    slot_path(p, r->game, r->slot, NULL);
    host_remove(p);
    return slot_exists(r->game, r->slot) ? OS_SAVE_DELETE_ACCESS : OS_SAVE_OK;
}

int os_save_free_kb(void)
{
    int64_t n;
    if (!host_mkdir(host_save_dir()))
        return -1;
    n = host_free_bytes(host_save_dir());
    if (n < 0)
        return -1;
    n /= 1024;
    return n > INT_MAX ? INT_MAX : (int)n;
}

/* ---- the dialog ---- */
typedef struct Slot {
    char name[20];
    int  used;
    char title[128], detail[256], when[40];
} Slot;

enum { ST_LIST, ST_ASK, ST_WORK, ST_TELL };
enum { ACT_LOAD, ACT_SAVE, ACT_DELETE };
static OsSaveRequest *s_req;
static Slot *s_slots;
static int s_nslots, s_cur, s_top;      /* the list */
static int s_state, s_yes, s_text_id, s_wait;
static int s_result;                    /* what the dialog ends with */

static int action(void)
{
    switch (s_req->mode) {
    case OS_SAVE_AUTOSAVE: case OS_SAVE_SAVE: case OS_SAVE_LIST_SAVE: return ACT_SAVE;
    case OS_SAVE_LIST_DELETE: return ACT_DELETE;
    default: return ACT_LOAD;
    }
}

static int is_list(void) { return s_req->mode >= OS_SAVE_LIST_LOAD && s_req->mode <= OS_SAVE_LIST_DELETE; }
static int is_silent(const OsSaveRequest *r) { return r->mode < OS_SAVE_LOAD || r->mode > OS_SAVE_LIST_DELETE; }

enum {
    T_SAVE_HEAD, T_LOAD_HEAD, T_DELETE_HEAD, T_ASK_SAVE, T_ASK_OVER, T_ASK_LOAD, T_ASK_DELETE, T_SAVING, T_LOADING,
    T_DELETING, T_SAVED, T_LOADED, T_DELETED, T_NONE, T_BROKEN, T_FULL, T_FOLDER, T_FAILED, T_YES, T_NO, T_NEW,
    T_HINT_LIST, T_HINT_ASK, T_COUNT
};
static const char *const k_txt[T_COUNT][5] = {
    [T_SAVE_HEAD] = { "Save", "Sauvegarder", "Guardar", "Speichern", "Salva" },
    [T_LOAD_HEAD] = { "Load", "Charger", "Cargar", "Laden", "Carica" },
    [T_DELETE_HEAD] = { "Delete", "Supprimer", "Eliminar", "Löschen", "Elimina" },
    [T_ASK_SAVE] = { "Do you want to save this data?", "Voulez-vous sauvegarder ces données ?",
                     "¿Quieres guardar estos datos?", "Möchtest du diese Daten speichern?",
                     "Vuoi salvare questi dati?" },
    [T_ASK_OVER] = { "Do you want to overwrite the data?", "Voulez-vous remplacer les données ?",
                     "¿Quieres sobrescribir los datos?", "Möchtest du die Daten überschreiben?",
                     "Vuoi sovrascrivere i dati?" },
    [T_ASK_LOAD] = { "Do you want to load this data?", "Voulez-vous charger ces données ?",
                     "¿Quieres cargar estos datos?", "Möchtest du diese Daten laden?",
                     "Vuoi caricare questi dati?" },
    [T_ASK_DELETE] = { "Do you want to delete this data?", "Voulez-vous supprimer ces données ?",
                       "¿Quieres eliminar estos datos?", "Möchtest du diese Daten löschen?",
                       "Vuoi eliminare questi dati?" },
    [T_SAVING] = { "Saving...", "Sauvegarde en cours...", "Guardando...", "Daten werden gespeichert...",
                   "Salvataggio in corso..." },
    [T_LOADING] = { "Loading...", "Chargement en cours...", "Cargando...", "Daten werden geladen...",
                    "Caricamento in corso..." },
    [T_DELETING] = { "Deleting...", "Suppression en cours...", "Eliminando...", "Daten werden gelöscht...",
                     "Eliminazione in corso..." },
    [T_SAVED] = { "Save completed.", "Sauvegarde terminée.", "Los datos se han guardado.",
                  "Speichern abgeschlossen.", "Salvataggio completato." },
    [T_LOADED] = { "Load completed.", "Chargement terminé.", "Los datos se han cargado.",
                   "Laden abgeschlossen.", "Caricamento completato." },
    [T_DELETED] = { "Deletion completed.", "Suppression terminée.", "Los datos se han eliminado.",
                    "Löschen abgeschlossen.", "Eliminazione completata." },
    [T_NONE] = { "There is no data.", "Il n'y a pas de données.", "No hay datos.",
                 "Es sind keine Daten vorhanden.", "Non ci sono dati." },
    [T_BROKEN] = { "The data is corrupted.", "Les données sont corrompues.", "Los datos están dañados.",
                   "Die Daten sind beschädigt.", "I dati sono danneggiati." },
    [T_FULL] = { "There is not enough free space.", "L'espace libre est insuffisant.",
                 "No hay suficiente espacio libre.", "Es ist nicht genügend freier Speicherplatz vorhanden.",
                 "Lo spazio libero non è sufficiente." },
    [T_FOLDER] = { "The save folder cannot be used.", "Le dossier de sauvegarde est inutilisable.",
                   "No se puede usar la carpeta de guardado.", "Der Speicherordner kann nicht verwendet werden.",
                   "La cartella dei salvataggi non è utilizzabile." },
    [T_FAILED] = { "The operation failed.", "L'opération a échoué.", "La operación ha fallado.",
                   "Der Vorgang ist fehlgeschlagen.", "L'operazione non è riuscita." },
    [T_YES] = { "Yes", "Oui", "Sí", "Ja", "Sì" },
    [T_NO] = { "No", "Non", "No", "Nein", "No" },
    [T_NEW] = { "New Data", "Nouvelles données", "Datos nuevos", "Neue Daten", "Nuovi dati" },
    [T_HINT_LIST] = { OS_CH_CROSS " Select   " OS_CH_CIRCLE " Back", OS_CH_CROSS " Choisir   " OS_CH_CIRCLE " Retour",
                      OS_CH_CROSS " Seleccionar   " OS_CH_CIRCLE " Atrás",
                      OS_CH_CROSS " Auswählen   " OS_CH_CIRCLE " Zurück",
                      OS_CH_CROSS " Seleziona   " OS_CH_CIRCLE " Indietro" },
    [T_HINT_ASK] = { OS_CH_CROSS " Enter   " OS_CH_CIRCLE " Back", OS_CH_CROSS " Valider   " OS_CH_CIRCLE " Retour",
                     OS_CH_CROSS " Aceptar   " OS_CH_CIRCLE " Atrás", OS_CH_CROSS " Eingabe   " OS_CH_CIRCLE " Zurück",
                     OS_CH_CROSS " Invio   " OS_CH_CIRCLE " Indietro" },
};
static const char *txt(int id) { return k_txt[id][os_dialog_lang(s_req->language)]; }

static void read_info(Slot *s)
{
    char p[1200], *b;
    FILE *f;
    size_t n;
    slot_path(p, s_req->game, s->name, "SAVE.TXT");
    if (!(f = host_fopen(p, "rb")))
        return;
    if ((b = malloc(8192)) != NULL) {
        n = fread(b, 1, 8191, f);
        b[n] = 0;
        get_value(b, "save_title", s->title, sizeof s->title);
        get_value(b, "detail", s->detail, sizeof s->detail);
        get_value(b, "saved", s->when, sizeof s->when);
        free(b);
    }
    fclose(f);
}

/* the slots in use; when saving, the first empty one before them, as new data */
static void make_list(void)
{
    int n = 0, i, fresh = -1, saving = action() == ACT_SAVE;
    free(s_slots);
    s_slots = NULL;
    s_nslots = s_cur = s_top = 0;
    while (s_req->slots && s_req->slots[n][0])
        n++;
    if (!n || !(s_slots = calloc((size_t)n + 1, sizeof *s_slots)))
        return;
    s_nslots = saving;
    for (i = 0; i < n; i++) {
        const char *name = s_req->slots[i];
        if (slot_exists(s_req->game, name)) {
            Slot *s = &s_slots[s_nslots++];
            snprintf(s->name, sizeof s->name, "%.19s", name);
            s->used = 1;
            read_info(s);
        } else if (fresh < 0) {
            fresh = i;
        }
    }
    if (saving && fresh >= 0)
        snprintf(s_slots[0].name, sizeof s_slots[0].name, "%.19s", s_req->slots[fresh]);
    else if (saving)
        memmove(s_slots, s_slots + 1, sizeof *s_slots * (size_t)--s_nslots);
}

static void finish(int result)
{
    s_req->result = result;
    free(s_slots);
    s_slots = NULL;
    s_nslots = 0;
    os_dialog_finish(OS_DLG_SAVE);
}

static void tell(int text, int result)
{
    s_state = ST_TELL;
    s_text_id = text;
    s_result = result;
}

static void ask(void)
{
    s_state = ST_ASK;
    s_yes = 1;
    switch (action()) {
    case ACT_SAVE:
        s_text_id = slot_exists(s_req->game, s_req->slot) ? T_ASK_OVER : T_ASK_SAVE;
        break;
    case ACT_DELETE:
        s_text_id = T_ASK_DELETE;
        s_yes = 0;
        break;
    default:
        s_text_id = T_ASK_LOAD;
        break;
    }
}

static int act(void)
{
    int folder = host_mkdir(host_save_dir());
    if (s_req->mode == OS_SAVE_SIZES)
        return folder ? OS_SAVE_OK : OS_SAVE_SIZES_NO_STICK;
    switch (action()) {
    case ACT_SAVE:   return write_slot(s_req);
    case ACT_DELETE: return folder ? delete_slot(s_req) : OS_SAVE_DELETE_NO_STICK;
    default:         return folder ? read_slot(s_req) : OS_SAVE_LOAD_NO_STICK;
    }
}

static int text_of(int result)
{
    switch (result) {
    case OS_SAVE_OK:
        return action() == ACT_SAVE ? T_SAVED : action() == ACT_DELETE ? T_DELETED : T_LOADED;
    case OS_SAVE_LOAD_NO_DATA: case OS_SAVE_DELETE_NO_DATA:
        return T_NONE;
    case OS_SAVE_LOAD_BROKEN:
        return T_BROKEN;
    case OS_SAVE_SAVE_FULL:
        return T_FULL;
    case OS_SAVE_LOAD_NO_STICK: case OS_SAVE_SAVE_NO_STICK: case OS_SAVE_DELETE_NO_STICK:
        return T_FOLDER;
    default:
        return T_FAILED;
    }
}

int os_save_begin(OsSaveRequest *r)
{
    if (os_dialog_begin(OS_DLG_SAVE, !is_silent(r)) < 0)
        return -1;
    s_req = r;
    r->result = OS_SAVE_CANCELLED;
    s_wait = 0;
    if (is_silent(r)) {
        s_state = ST_WORK;
    } else if (is_list()) {
        make_list();
        s_state = ST_LIST;
        if (!s_nslots)
            tell(action() == ACT_SAVE ? T_FAILED : T_NONE,
                 action() == ACT_SAVE ? OS_SAVE_SAVE_ACCESS :
                 action() == ACT_DELETE ? OS_SAVE_DELETE_NO_DATA : OS_SAVE_LOAD_NO_DATA);
    } else if (action() == ACT_LOAD && !slot_exists(r->game, r->slot)) {
        tell(T_NONE, OS_SAVE_LOAD_NO_DATA);
    } else {
        ask();
    }
    return 0;
}

int os_save_status(void) { return os_dialog_status(OS_DLG_SAVE); }
int os_save_shutdown(void) { return os_dialog_shutdown(OS_DLG_SAVE); }

/* The list: in an upright window the page is narrower and larger, and a slot's date has a line of its own. */
typedef struct Page {
    float k;                            /* os_ui_page_scale */
    float x, y, w, h;                   /* the panel */
    float first, step;                  /* the slots, as wide as it but for a margin of 16 */
} Page;

static Page page(void)
{
    Page p = { 1, 24, 20, 432, 224, 52, 47 };
    if (rr_view()->tall) {
        p.k = os_ui_page_scale();
        p.w = 480 / p.k - 12;
        p.x = 240 - p.w / 2;
        p.h = s_state == ST_LIST ? 288 : 176;
        p.y = 136 - p.h / 2;
        p.first = p.y + 32;
        p.step = 62;
    }
    return p;
}

int os_save_update(void)
{
    uint32_t b;
    int yes, no, i;
    float x, y;
    if (!os_dialog_running(OS_DLG_SAVE))
        return -1;
    if (is_silent(s_req)) {
        finish(act());
        return 0;
    }
    if (s_state != ST_WORK && os_quit_requested()) {
        finish(s_state == ST_TELL ? s_result : OS_SAVE_CANCELLED);
        return 0;
    }
    b = os_ui_pressed();
    yes = (b & (OS_PAD_CROSS | OS_UI_CONFIRM)) != 0;
    no = (b & (OS_PAD_CIRCLE | OS_UI_CANCEL)) != 0;
    if (os_ui_tap(&x, &y)) {            /* on the thing itself; beside them all it does nothing */
        const Page p = page();
        os_ui_on_page(p.k, 136, &x, &y);
        for (i = s_top; s_state == ST_LIST && i < s_nslots && i < s_top + 4; i++)
            if (x >= p.x + 16 && x < p.x + p.w - 16 && y >= p.first - 1 + (float)(i - s_top) * p.step
                && y < p.first - 1 + (float)(i - s_top + 1) * p.step) {
                s_cur = i;
                yes = 1;
            }
        if (s_state == ST_ASK && y > 150 && y < 204 && x > 140 && x < 340) {
            s_yes = x < 240;
            yes = 1;
        }
        if (s_state == ST_TELL)
            yes = 1;
    }
    switch (s_state) {
    case ST_LIST:
        if (b & OS_PAD_UP)
            s_cur = (s_cur + s_nslots - 1) % s_nslots;
        if (b & OS_PAD_DOWN)
            s_cur = (s_cur + 1) % s_nslots;
        if (s_cur < s_top)
            s_top = s_cur;
        if (s_cur > s_top + 3)
            s_top = s_cur - 3;
        if (no) {
            finish(OS_SAVE_CANCELLED);
        } else if (yes) {
            memcpy(s_req->slot, s_slots[s_cur].name, sizeof s_req->slot);
            ask();
        }
        break;
    case ST_ASK:
        if (b & (OS_PAD_LEFT | OS_PAD_RIGHT | OS_PAD_UP | OS_PAD_DOWN))
            s_yes = !s_yes;
        if (no || (yes && !s_yes)) {
            if (is_list())
                s_state = ST_LIST;
            else
                finish(OS_SAVE_CANCELLED);
        } else if (yes) {
            s_state = ST_WORK;
            s_wait = 2;                 /* its text is on the screen before the work begins */
        }
        break;
    case ST_WORK:
        if (--s_wait <= 0) {
            int r = act();
            tell(text_of(r), r);
        }
        break;
    case ST_TELL:
        if (yes || no)
            finish(s_result);
        break;
    }
    return 0;
}

static void draw_list(GfxList *l, const Page *p)
{
    const GfxColor white = GFX_RGBA(255, 255, 255, 255), grey = GFX_RGBA(190, 200, 215, 255);
    char line[300];
    int i;
    for (i = s_top; i < s_nslots && i < s_top + 4; i++) {
        const Slot *s = &s_slots[i];
        float y = p->first + (float)(i - s_top) * p->step, x = p->x + 28;
        int tall = p->step > 47;
        os_ui_rect(l, p->x + 16, y, p->w - 32, p->step - 3, i == s_cur ? GFX_RGBA(70, 120, 220, 170) : GFX_RGBA(255, 255, 255, 25));
        if (!s->used) {
            os_ui_text(l, x, y + (p->step - 19) / 2, 16, white, txt(T_NEW));
            continue;
        }
        os_ui_text(l, x, y + 4, 15, white, s->title[0] ? s->title : s->name);
        os_ui_text(l, tall ? x : p->x + p->w - 28 - os_ui_width(s->when, 12), y + (tall ? 41 : 5), 12, grey, s->when);
        snprintf(line, sizeof line, "%.*s", (int)strcspn(s->detail, "\n"), s->detail);
        os_ui_text(l, x, y + 23, 13, grey, line);
    }
    snprintf(line, sizeof line, "%d / %d", s_cur + 1, s_nslots);
    os_ui_text(l, p->x + p->w - 16 - os_ui_width(line, 13), p->y + 8, 13, grey, line);
}

void os_save_draw(GfxList *l)
{
    static const int busy[] = { T_LOADING, T_SAVING, T_DELETING };
    static const int head[] = { T_LOAD_HEAD, T_SAVE_HEAD, T_DELETE_HEAD };
    const GfxColor white = GFX_RGBA(255, 255, 255, 255);
    char text[600];
    const Page p = page();
    int n, i;
    os_ui_page(l, p.k, 136);
    os_ui_panel(l, p.x, p.y, p.w, p.h);
    os_ui_text(l, p.x + 16, p.y + 7, 16, white, txt(head[action()]));
    if (s_state == ST_LIST) {
        draw_list(l, &p);
        os_ui_hints_below(l, txt(T_HINT_LIST), p.y + p.h);
        return;
    }
    n = os_ui_wrap(txt(s_state == ST_WORK ? busy[action()] : s_text_id), p.w - 52, 17, text, sizeof text);
    os_ui_center(l, 240, 128 - (float)n * 17 / 2, 17, white, text);
    if (s_state == ST_ASK) {
        for (i = 0; i < 2; i++) {
            float x = i ? 290 : 190;
            int here = i ? !s_yes : s_yes;
            os_ui_rect(l, x - 40, 166, 80, 22, here ? white : GFX_RGBA(255, 255, 255, 35));
            os_ui_center(l, x, 169, 17, here ? GFX_RGBA(16, 20, 36, 255) : white, txt(i ? T_NO : T_YES));
        }
        os_ui_hints_below(l, txt(T_HINT_ASK), p.y + p.h);
    } else if (s_state == ST_TELL) {
        os_ui_hints_below(l, OS_CH_CROSS " OK", p.y + p.h);
    }
}
