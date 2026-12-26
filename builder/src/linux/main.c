/* main.c: the release builder's Linux front end (GTK 3, loaded while it runs).
 *
 *   1 what to build for: this computer, Linux on the other processor (x86-64 or ARM), or Android (an .apk)
 *   2 the player's own disc image, checked by MD5, and the folder to build into
 *   3 the build (core/build.c), with progress
 *   4 the result: the game's folder (which the player can add to the desktop's applications, where Steam's Add a
 *     Non-Steam Game finds it) or the .apk, or what went wrong
 *
 * GTK is opened with dlopen rather than linked: the builder needs only the C library to start, so one build runs
 * on any desktop Linux that has GTK 3, and says so plainly on one that has not. The game is plain files: in the
 * AppImage in usr/share/ridge-racer-builder/game beside usr/bin, else in game/ beside the builder.
 *
 * Arguments fill in the choices, and --build builds in the terminal, with no window (core/cli.c):
 *   --target linux|linux-x86_64|linux-arm64|android  --dest DIR  --disc FILE  --build */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <limits.h>
#include <pthread.h>
#include <spawn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "rb.h"

extern char **environ;

/* ---- GTK 3, GLib and GObject, the calls this uses ------------------------------------- */
typedef void W;                          /* any GtkWidget, GtkWindow, GtkBox ... */
typedef int gboolean;
typedef int (*GSourceFunc)(void *);
typedef void (*GCallback)(void);

#define GTK_WINDOW_TOPLEVEL 0
#define GTK_ORIENTATION_HORIZONTAL 0
#define GTK_ORIENTATION_VERTICAL 1
#define GTK_FILE_CHOOSER_ACTION_OPEN 0
#define GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER 2
#define GTK_RESPONSE_ACCEPT (-3)
#define GTK_RESPONSE_CANCEL (-6)
#define GTK_RESPONSE_YES (-8)
#define GTK_DIALOG_MODAL 1
#define GTK_MESSAGE_INFO 0
#define GTK_MESSAGE_WARNING 1
#define GTK_MESSAGE_QUESTION 2
#define GTK_BUTTONS_OK 1
#define GTK_BUTTONS_YES_NO 4
#define GTK_ALIGN_END 2

static struct {
    gboolean (*init_check)(int *, char ***);
    W *(*window_new)(int);
    void (*window_set_title)(W *, const char *);
    void (*window_set_default_size)(W *, int, int);
    void (*window_set_resizable)(W *, gboolean);
    gboolean (*window_set_icon_from_file)(W *, const char *, void **);
    void (*container_add)(W *, W *);
    void (*container_set_border_width)(W *, unsigned);
    W *(*box_new)(int, int);
    void (*box_pack_start)(W *, W *, gboolean, gboolean, unsigned);
    void (*box_pack_end)(W *, W *, gboolean, gboolean, unsigned);
    W *(*label_new)(const char *);
    void (*label_set_markup)(W *, const char *);
    void (*label_set_text)(W *, const char *);
    void (*label_set_line_wrap)(W *, gboolean);
    void (*label_set_xalign)(W *, float);
    void (*label_set_max_width_chars)(W *, int);
    void (*label_set_selectable)(W *, gboolean);
    W *(*button_new_with_label)(const char *);
    void (*widget_set_sensitive)(W *, gboolean);
    void (*widget_set_halign)(W *, int);
    void (*widget_show_all)(W *);
    void (*widget_destroy)(W *);
    void (*widget_grab_default)(W *);
    void (*widget_set_can_default)(W *, gboolean);
    void (*widget_set_margin_start)(W *, int);
    W *(*radio_button_new_with_label_from_widget)(W *, const char *);
    void (*toggle_button_set_active)(W *, gboolean);
    gboolean (*toggle_button_get_active)(W *);
    void (*label_set_ellipsize)(W *, int);
    W *(*progress_bar_new)(void);
    void (*progress_bar_set_fraction)(W *, double);
    void (*main)(void);
    void (*main_quit)(void);
    W *(*file_chooser_dialog_new)(const char *, W *, int, const char *, ...);
    char *(*file_chooser_get_filename)(W *);
    gboolean (*file_chooser_set_current_folder)(W *, const char *);
    void (*file_chooser_add_filter)(W *, void *);
    void *(*file_filter_new)(void);
    void (*file_filter_set_name)(void *, const char *);
    void (*file_filter_add_pattern)(void *, const char *);
    int (*dialog_run)(W *);
    W *(*message_dialog_new)(W *, int, int, int, const char *, ...);
    unsigned long (*signal_connect_data)(void *, const char *, GCallback, void *, void *, int);
    unsigned (*idle_add)(GSourceFunc, void *);
    void (*g_free)(void *);
    char *(*markup_escape_text)(const char *, long);
} gtk;

static int gtk_load(void)
{
    void *g = dlopen("libgtk-3.so.0", RTLD_NOW | RTLD_GLOBAL);
    void *glib = dlopen("libglib-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
    void *gobj = dlopen("libgobject-2.0.so.0", RTLD_NOW | RTLD_GLOBAL);
    int ok = 1;
    if (!g || !glib || !gobj)
        return 0;
#define F(field, lib, name) ok &= (*(void **)&gtk.field = dlsym(lib, name)) != NULL
    F(init_check, g, "gtk_init_check");
    F(window_new, g, "gtk_window_new");
    F(window_set_title, g, "gtk_window_set_title");
    F(window_set_default_size, g, "gtk_window_set_default_size");
    F(window_set_resizable, g, "gtk_window_set_resizable");
    F(window_set_icon_from_file, g, "gtk_window_set_icon_from_file");
    F(container_add, g, "gtk_container_add");
    F(container_set_border_width, g, "gtk_container_set_border_width");
    F(box_new, g, "gtk_box_new");
    F(box_pack_start, g, "gtk_box_pack_start");
    F(box_pack_end, g, "gtk_box_pack_end");
    F(label_new, g, "gtk_label_new");
    F(label_set_markup, g, "gtk_label_set_markup");
    F(label_set_text, g, "gtk_label_set_text");
    F(label_set_line_wrap, g, "gtk_label_set_line_wrap");
    F(label_set_xalign, g, "gtk_label_set_xalign");
    F(label_set_max_width_chars, g, "gtk_label_set_max_width_chars");
    F(label_set_selectable, g, "gtk_label_set_selectable");
    F(button_new_with_label, g, "gtk_button_new_with_label");
    F(widget_set_sensitive, g, "gtk_widget_set_sensitive");
    F(widget_set_halign, g, "gtk_widget_set_halign");
    F(widget_show_all, g, "gtk_widget_show_all");
    F(widget_destroy, g, "gtk_widget_destroy");
    F(widget_grab_default, g, "gtk_widget_grab_default");
    F(widget_set_can_default, g, "gtk_widget_set_can_default");
    F(widget_set_margin_start, g, "gtk_widget_set_margin_start");
    F(radio_button_new_with_label_from_widget, g, "gtk_radio_button_new_with_label_from_widget");
    F(toggle_button_set_active, g, "gtk_toggle_button_set_active");
    F(toggle_button_get_active, g, "gtk_toggle_button_get_active");
    F(label_set_ellipsize, g, "gtk_label_set_ellipsize");
    F(progress_bar_new, g, "gtk_progress_bar_new");
    F(progress_bar_set_fraction, g, "gtk_progress_bar_set_fraction");
    F(main, g, "gtk_main");
    F(main_quit, g, "gtk_main_quit");
    F(file_chooser_dialog_new, g, "gtk_file_chooser_dialog_new");
    F(file_chooser_get_filename, g, "gtk_file_chooser_get_filename");
    F(file_chooser_set_current_folder, g, "gtk_file_chooser_set_current_folder");
    F(file_chooser_add_filter, g, "gtk_file_chooser_add_filter");
    F(file_filter_new, g, "gtk_file_filter_new");
    F(file_filter_set_name, g, "gtk_file_filter_set_name");
    F(file_filter_add_pattern, g, "gtk_file_filter_add_pattern");
    F(dialog_run, g, "gtk_dialog_run");
    F(message_dialog_new, g, "gtk_message_dialog_new");
    F(signal_connect_data, gobj, "g_signal_connect_data");
    F(idle_add, glib, "g_idle_add");
    F(g_free, glib, "g_free");
    F(markup_escape_text, glib, "g_markup_escape_text");
#undef F
    return ok;
}

#define on(w, sig, fn, data) gtk.signal_connect_data((w), (sig), (GCallback)(void (*)(void))(fn), (data), NULL, 0)

/* ---- where the builder and its game are ---- */
static char s_here[PATH_MAX];            /* the folder of the game's files */

static void find_here(void)
{
    char exe[PATH_MAX - 64], *s;
    struct stat st;
    ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
    exe[n > 0 ? n : 0] = 0;
    if ((s = strrchr(exe, '/')) != NULL)
        *s = 0;
    else
        strcpy(exe, ".");
    snprintf(s_here, sizeof s_here, "%s/../share/ridge-racer-builder/game", exe);
    if (stat(s_here, &st) != 0)
        snprintf(s_here, sizeof s_here, "%s/game", exe);
}

int rb_host_payload(const char *name, char *path, size_t n, char *err, size_t errlen)
{
    const char *rel = !strcmp(name, "game-x86_64") ? "linux-x86_64" : !strcmp(name, "game-arm64") ? "linux-arm64"
                    : !strcmp(name, "apk") ? "android/game.apk" : NULL;
    struct stat st;
    if (rel)
        snprintf(path, n, "%s/%s", s_here, rel);
    if (!rel || stat(path, &st) != 0) {
        snprintf(err, errlen, "the builder is missing its copy of the game (%s); download it again", name);
        return 0;
    }
    return 1;
}

/* ---- state ---- */
enum { OTHER = RB_LINUX_HERE == RB_LINUX ? RB_LINUX_ARM : RB_LINUX, TARGETS = 3 };     /* Linux, not for this computer */
static const int kTargets[TARGETS] = { RB_LINUX_HERE, OTHER, RB_ANDROID };
static W *s_wnd, *s_page_box, *s_bar, *s_status, *s_build, *s_disctext, *s_destlabel, *s_buttons, *s_choice[TARGETS];
static int s_page, s_checking, s_percent, s_result, s_dest_chosen, s_quit;
static volatile int s_cancel;
static rb_args s_a;                      /* the choices */
static rb_check s_check;                 /* of the chosen image */
static char s_err[1024], s_out[2048];
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;      /* over the next three */
static char s_status_text[256];
static double s_fraction;
static int s_told;                       /* the window has yet to look at them */

/* ---- layout ---- */
static void clear_page(int page)
{
    if (s_page_box)
        gtk.widget_destroy(s_page_box);
    s_page = page;
    s_page_box = gtk.box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk.container_add(s_wnd, s_page_box);
    s_buttons = gtk.box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk.widget_set_halign(s_buttons, GTK_ALIGN_END);
    gtk.box_pack_end(s_page_box, s_buttons, 0, 0, 0);
    s_bar = s_status = s_build = s_disctext = s_destlabel = NULL;
    memset(s_choice, 0, sizeof s_choice);
}

/* fmt is markup; the strings that go into it are escaped */
static void markup(W *label, const char *fmt, const char *a, const char *b)
{
    char *x = gtk.markup_escape_text(a, -1), *y = gtk.markup_escape_text(b, -1), all[4096];
    snprintf(all, sizeof all, fmt, x, y);
    gtk.label_set_markup(label, all);
    gtk.g_free(x);
    gtk.g_free(y);
}

static W *text(const char *markup_text)
{
    W *l = gtk.label_new(NULL);
    gtk.label_set_markup(l, markup_text);
    gtk.label_set_line_wrap(l, 1);
    gtk.label_set_max_width_chars(l, 70);
    gtk.label_set_xalign(l, 0);
    gtk.box_pack_start(s_page_box, l, 0, 0, 0);
    return l;
}

static W *button(const char *label, void (*fn)(void), int def)
{
    W *b = gtk.button_new_with_label(label);
    on(b, "clicked", fn, NULL);
    gtk.box_pack_start(s_buttons, b, 0, 0, 0);
    if (def) {
        gtk.widget_set_can_default(b, 1);
        gtk.widget_grab_default(b);
    }
    return b;
}

/* a row: a heading, a path (or NULL), and Choose... at its end */
static W *choose_row(const char *heading, void (*fn)(void), int with_path)
{
    W *row = gtk.box_new(GTK_ORIENTATION_HORIZONTAL, 8), *l = gtk.label_new(NULL), *p = NULL;
    W *b = gtk.button_new_with_label("Choose...");
    gtk.label_set_markup(l, heading);
    gtk.box_pack_start(s_page_box, row, 0, 0, 0);
    gtk.box_pack_start(row, l, 0, 0, 0);
    if (with_path) {
        p = gtk.label_new(NULL);
        gtk.label_set_ellipsize(p, 2);                  /* (in the middle) */
        gtk.label_set_xalign(p, 0);
        gtk.box_pack_start(row, p, 1, 1, 0);
    }
    gtk.box_pack_end(row, b, 0, 0, 0);
    on(b, "clicked", fn, NULL);
    return p;
}

static void show(void) { gtk.widget_show_all(s_wnd); }

/* ---- pages ---- */
static void page_disc(void);
static void pick_disc(void);
static void pick_dest(void);
static void build(void);
static void cancel(void);
static void open_folder(void);
static void play(void);
static void add_to_applications(void);
static void start_check(void);
static void quit(void) { gtk.main_quit(); }

static void on_target(void)
{
    for (int i = 0; i < TARGETS; i++)
        if (s_choice[i] && gtk.toggle_button_get_active(s_choice[i]))
            s_a.target = kTargets[i];
    if (!s_dest_chosen)
        rb_default_dest(s_a.target, s_a.dest, sizeof s_a.dest);
}

static void page_target(void)
{
    static const char *const kArm = "Linux on ARM", *const kPc = "Linux on x86-64";
    static const char *const kArmWhat = "a computer or handheld with a 64-bit ARM processor and glibc 2.35 or later (any distribution "
                                        "from 2022 on)";
    static const char *const kPcWhat = "a PC or a Steam Deck, x86-64 with glibc 2.31 or later (any distribution from 2020 on)";
    char what[512];
    W *w[TARGETS], *l;
    int arm = RB_LINUX_HERE == RB_LINUX_ARM;
    clear_page(1);
    text("<span size='x-large' weight='bold'>Ridge Racer Builder</span>");
    text("Ridge Racer Builder makes the native game of Ridge Racer (PSP, 2005) from your own copy of the disc: the "
         "decompilation's C, compiled for your device, with no emulator. Choose what to build it for.");
    for (int i = 0; i < TARGETS; i++) {
        int is_arm = i ? !arm : arm;                    /* (of the first two) */
        w[i] = gtk.radio_button_new_with_label_from_widget(i ? w[0] : NULL, i == 2 ? "Android (an .apk)" : is_arm ? kArm : kPc);
        gtk.box_pack_start(s_page_box, w[i], 0, 0, 0);
        if (i == 2)
            snprintf(what, sizeof what, "An app for phones, tablets and handhelds with Android 10 or later and Vulkan 1.1, ARM "
                     "(64-bit) or x86-64: the one .apk is for both. Played by touch or with a game controller.");
        else
            snprintf(what, sizeof what, "%s %s, drawn with Vulkan; played with the keyboard or a game controller.",
                     i ? "Not for this computer: a program for" : "For this computer: a program for", is_arm ? kArmWhat : kPcWhat);
        l = text(what);
        gtk.widget_set_margin_start(l, 26);
    }
    for (int i = 0; i < TARGETS; i++)
        if (s_a.target == kTargets[i])
            gtk.toggle_button_set_active(w[i], 1);
    for (int i = 0; i < TARGETS; i++) {
        s_choice[i] = w[i];
        on(w[i], "toggled", on_target, NULL);
    }
    button("Continue", page_disc, 1);
    show();
}

static void show_check(void)
{
    const char *name = strrchr(s_a.disc, '/') ? strrchr(s_a.disc, '/') + 1 : s_a.disc;
    char t[1024];
    if (s_build)
        gtk.widget_set_sensitive(s_build, s_a.disc[0] && !s_checking && s_check.ok);
    if (!s_disctext)
        return;
    if (!s_a.disc[0]) {
        gtk.label_set_markup(s_disctext, "<tt>No file chosen</tt>");
    } else if (s_checking) {
        snprintf(t, sizeof t, "checking, %d%%", s_percent);
        markup(s_disctext, "<tt>%s: %s</tt>", name, t);
    } else {
        snprintf(t, sizeof t, "Your file's MD5  %s  %s\n%s", s_check.md5[0] ? s_check.md5 : "unknown",
                 s_check.match ? "✓ matches" : "✗ does not match", s_check.note);
        markup(s_disctext, !s_check.ok ? "<span foreground='#c00000'><tt>%s\n%s</tt></span>"
                           : s_check.match ? "<span foreground='#008000'><tt>%s\n%s</tt></span>"
                                           : "<span foreground='#b06000'><tt>%s\n%s</tt></span>", name, t);
    }
}

static void page_disc(void)
{
    clear_page(2);
    text("<span size='x-large' weight='bold'>Your copy of the game</span>");
    text("The game's data is copyrighted, so the builder cannot include it. Provide an image (.iso) of your own disc of "
         "Ridge Racer for the USA (" RB_DISC_ID "). The build takes its cars, courses, music and movies from it; none of "
         "its program code is used.");
    choose_row("<b>Ridge Racer: disc image</b>", pick_disc, 0);
    text("<tt>Expected MD5  " RB_DISC_MD5 "</tt>");
    s_disctext = text("");
    gtk.label_set_selectable(s_disctext, 1);
    s_destlabel = choose_row("<b>Build into:</b>", pick_dest, 1);
    markup(s_destlabel, "<tt>%s</tt>%s", s_a.dest, "");
    text(s_a.target == RB_ANDROID ? "The build takes about 2 GB, and 4 GB while it is made."
                                  : "The build takes about 2 GB, and 3.2 GB while it is made.");
    button("Back", page_target, 0);
    s_build = button("Build", build, 1);
    if (s_a.disc[0] && !s_checking && !s_check.note[0])
        start_check();
    show_check();
    show();
}

static void page_build(void)
{
    clear_page(3);
    markup(text(""), "<span size='x-large' weight='bold'>Building Ridge Racer for %s</span>%s", rb_target_name(s_a.target), "");
    s_bar = gtk.progress_bar_new();
    gtk.box_pack_start(s_page_box, s_bar, 0, 0, 8);
    s_status = text("Starting");
    button("Cancel", cancel, 0);
    show();
}

static void page_result(void)
{
    clear_page(4);
    if (s_result) {
        text("<span size='x-large' weight='bold'>Ridge Racer is ready</span>");
        text("The build is complete. It carries everything it needs: the disc image is no longer required to play.");
        markup(text(""), "<tt>%s</tt>%s", s_out, "");
        if (s_a.target == RB_ANDROID) {
            text("Copy it to your phone or tablet and open it there; Android asks once whether to allow apps from where you "
                 "opened it. From a computer: <tt>adb install -r \"Ridge Racer.apk\"</tt>");
            text("It is signed with a key made for you, kept in <tt>~/.local/share/Ridge Racer Builder</tt>. Builds from this "
                 "computer go over an installed one and keep its saves.");
            button("Done", quit, 0);
            button("Open Folder", open_folder, 1);
        } else if (s_a.target == OTHER) {
            text("It is for another processor than this computer's. Copy the whole folder to the computer it is for and start "
                 "<tt>Ridge Racer</tt> in it.");
            text("It is played with the keyboard or a game controller; Escape, or both sticks pressed in, opens the pause menu. "
                 "Saves are in <tt>~/.local/share/Ridge Racer</tt> there, not with the game.");
            button("Done", quit, 0);
            button("Open Folder", open_folder, 1);
        } else {
            text("It is played with the keyboard or a game controller; Escape, or both sticks pressed in, opens the pause "
                 "menu, where the controls can be changed. Alt+Enter switches to full screen and back.");
            text("Add to Applications puts it in your desktop's menu, where Steam's Add a Non-Steam Game finds it (on a Steam "
                 "Deck, it then plays in Gaming Mode).");
            text("Saves are in <tt>~/.local/share/Ridge Racer</tt>, not with the game, so a new build keeps them.");
            button("Done", quit, 0);
            button("Open Folder", open_folder, 0);
            button("Add to Applications", add_to_applications, 0);
            button("Play", play, 1);
        }
    } else {
        text(s_cancel ? "<span size='x-large' weight='bold'>Cancelled</span>"
                      : "<span size='x-large' weight='bold'>Ridge Racer could not be built</span>");
        if (s_cancel)
            text("The build was cancelled.");
        else
            markup(text(""), "<span foreground='#c00000'>Error: %s.</span>%s", s_err, "");
        text("Nothing was left behind in the folder.");
        button("Quit", quit, 0);
        button("Back", page_disc, 1);
    }
    show();
}

/* ---- checks ---- */
typedef struct Check { char path[2048]; rb_check c; } Check;

static int checked(void *p)
{
    Check *j = p;
    if (!strcmp(j->path, s_a.disc)) {                   /* (else another was chosen since) */
        s_checking = 0;
        s_check = j->c;
        show_check();
    }
    free(j);
    return 0;
}

static int still_checking(void *percent)
{
    if (s_checking) {
        s_percent = (int)(intptr_t)percent;
        show_check();
    }
    return 0;
}

static void check_progress(void *ctx, double f, const char *s)
{
    int *last = ctx, percent = (int)(f * 100);
    (void)s;
    if (percent != *last)
        gtk.idle_add(still_checking, (void *)(intptr_t)(*last = percent));
}

static void *check_thread(void *p)
{
    Check *j = p;
    int last = -1;
    rb_check_disc(j->path, &j->c, check_progress, &last, NULL);
    gtk.idle_add(checked, j);
    return NULL;
}

static void start_check(void)
{
    Check *j = calloc(1, sizeof *j);
    pthread_t t;
    snprintf(j->path, sizeof j->path, "%s", s_a.disc);
    memset(&s_check, 0, sizeof s_check);
    s_checking = 1;
    s_percent = 0;
    show_check();
    if (pthread_create(&t, NULL, check_thread, j) == 0)
        pthread_detach(t);
}

/* ---- pickers ---- */
static int pick(int folder, char *out, size_t n)
{
    W *d = gtk.file_chooser_dialog_new(folder ? "Build into" : "Your Ridge Racer disc image", s_wnd,
                                       folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER : GTK_FILE_CHOOSER_ACTION_OPEN,
                                       "_Cancel", GTK_RESPONSE_CANCEL, folder ? "_Select" : "_Open", GTK_RESPONSE_ACCEPT,
                                       NULL);
    int ok = 0;
    if (folder) {
        gtk.file_chooser_set_current_folder(d, s_a.dest);
    } else {
        void *f = gtk.file_filter_new(), *all = gtk.file_filter_new();
        gtk.file_filter_set_name(f, "Disc image (*.iso)");
        gtk.file_filter_add_pattern(f, "*.iso");
        gtk.file_filter_add_pattern(f, "*.ISO");
        gtk.file_chooser_add_filter(d, f);
        gtk.file_filter_set_name(all, "All files");
        gtk.file_filter_add_pattern(all, "*");
        gtk.file_chooser_add_filter(d, all);
    }
    if (gtk.dialog_run(d) == GTK_RESPONSE_ACCEPT) {
        char *p = gtk.file_chooser_get_filename(d);
        if (p) {
            snprintf(out, n, "%s", p);
            gtk.g_free(p);
            ok = 1;
        }
    }
    gtk.widget_destroy(d);
    return ok;
}

static void pick_disc(void)
{
    if (pick(0, s_a.disc, sizeof s_a.disc))
        start_check();
}

static void pick_dest(void)
{
    if (pick(1, s_a.dest, sizeof s_a.dest)) {
        s_dest_chosen = 1;
        markup(s_destlabel, "<tt>%s</tt>%s", s_a.dest, "");
    }
}

/* ---- the build ---- */
static int progressed(void *p)
{
    (void)p;
    pthread_mutex_lock(&s_lock);
    s_told = 0;
    if (s_bar) {
        gtk.progress_bar_set_fraction(s_bar, s_fraction);
        if (!s_cancel)
            gtk.label_set_text(s_status, s_status_text);
    }
    pthread_mutex_unlock(&s_lock);
    return 0;
}

static void progress(void *ctx, double f, const char *s)
{
    int tell;
    (void)ctx;
    pthread_mutex_lock(&s_lock);
    s_fraction = f;
    if (s)
        snprintf(s_status_text, sizeof s_status_text, "%s", s);
    tell = !s_told;
    s_told = 1;
    pthread_mutex_unlock(&s_lock);
    if (tell)
        gtk.idle_add(progressed, NULL);
}

static int built(void *p)
{
    (void)p;
    if (s_quit)
        gtk.main_quit();
    else
        page_result();
    return 0;
}

static void *build_thread(void *p)
{
    rb_job job = { s_a.target, s_a.disc, s_a.dest };
    (void)p;
    s_result = rb_build(&job, progress, NULL, &s_cancel, s_err, sizeof s_err);
    rb_output_path(&job, s_out, sizeof s_out);
    gtk.idle_add(built, NULL);
    return NULL;
}

static int ask(int kind, const char *msg)
{
    W *d = gtk.message_dialog_new(s_wnd, GTK_DIALOG_MODAL, kind, kind == GTK_MESSAGE_QUESTION ? GTK_BUTTONS_YES_NO : GTK_BUTTONS_OK,
                                  "%s", msg);
    int r = gtk.dialog_run(d);
    gtk.widget_destroy(d);
    return r == GTK_RESPONSE_YES;
}

static void build(void)
{
    rb_job job = { s_a.target, s_a.disc, s_a.dest };
    char out[2048], msg[4096];
    int ours = 0;
    pthread_t t;
    if (rb_output_exists(&job, &ours)) {
        rb_output_path(&job, out, sizeof out);
        snprintf(msg, sizeof msg, ours ? "An earlier build is at %s.\n\nReplace it? Your saves are kept: they are not in what is "
                                         "replaced."
                                       : "%s already exists and was not made by " RB_BUILDER ", so it will not be replaced. Move "
                                         "it away or choose another folder.", out);
        if (!ask(ours ? GTK_MESSAGE_QUESTION : GTK_MESSAGE_WARNING, msg))
            return;
    }
    s_cancel = 0;
    page_build();
    if (pthread_create(&t, NULL, build_thread, NULL) == 0)
        pthread_detach(t);
}

static void cancel(void)
{
    s_cancel = 1;
    if (s_status)
        gtk.label_set_text(s_status, "Stopping...");
}

/* ---- the result's buttons ---- */

/* a program started and left to run */
static void launch(char *const argv[], const char *dir)
{
    pid_t pid;
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    if (dir)
        posix_spawn_file_actions_addchdir_np(&fa, dir);
    posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
}

static void open_folder(void)
{
    char *argv[] = { "xdg-open", s_a.target == RB_ANDROID ? s_a.dest : s_out, NULL };
    launch(argv, NULL);
}

static void play(void)
{
    char exe[PATH_MAX];
    char *argv[] = { exe, NULL };
    snprintf(exe, sizeof exe, "%s/" RB_PRODUCT, s_out);
    launch(argv, s_out);
}

/* the game's launcher copied among the player's applications: one file, which a rebuild replaces */
static void add_to_applications(void)
{
    const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
    char dir[2048], from[2200], to[2200], buf[8192];
    size_t n = 0;
    FILE *f;
    int ok = 0;
    if (data && data[0] == '/')
        snprintf(dir, sizeof dir, "%s/applications", data);
    else
        snprintf(dir, sizeof dir, "%s/.local/share/applications", home ? home : ".");
    for (char *s = dir + 1; *s; s++)
        if (*s == '/') {
            *s = 0;
            mkdir(dir, 0755);
            *s = '/';
        }
    mkdir(dir, 0755);
    snprintf(from, sizeof from, "%s/" RB_PRODUCT ".desktop", s_out);
    snprintf(to, sizeof to, "%s/com.strutb.ridgeracer.desktop", dir);
    if ((f = fopen(from, "rb")) != NULL) {
        n = fread(buf, 1, sizeof buf, f);
        fclose(f);
    }
    if (n && (f = fopen(to, "wb")) != NULL) {
        ok = fwrite(buf, 1, n, f) == n;
        ok &= fclose(f) == 0;
        chmod(to, 0755);
    }
    ask(ok ? GTK_MESSAGE_INFO : GTK_MESSAGE_WARNING,
        ok ? "Ridge Racer is in your applications. In Steam: Games, Add a Non-Steam Game to My Library, then tick it."
           : "Ridge Racer could not be added to your applications.");
}

/* ---- the window ---- */

/* closing it while it builds stops the build first; that cleans up after itself */
static gboolean on_delete(void)
{
    if (s_page != 3)
        return 0;
    s_quit = 1;
    cancel();
    return 1;
}

int main(int argc, char **argv)
{
    char icon[PATH_MAX + 32];
    find_here();
    if (!rb_read_args(argc, argv, kTargets, TARGETS, &s_a))
        return 2;
    if (s_a.build)
        return rb_run_args(&s_a);
    for (int i = 1; i < argc; i++)
        s_dest_chosen |= !strcmp(argv[i], "--dest");
    if (!gtk_load() || !gtk.init_check(&argc, &argv)) {
        fprintf(stderr, RB_BUILDER " needs GTK 3 and a desktop to show its window. Without them, build from the terminal:\n"
                        "  %s --disc YOUR_DISC.iso --dest FOLDER --build\n", argv[0]);
        return 1;
    }
    s_wnd = gtk.window_new(GTK_WINDOW_TOPLEVEL);
    gtk.window_set_title(s_wnd, RB_BUILDER);
    gtk.window_set_default_size(s_wnd, 620, 460);
    gtk.window_set_resizable(s_wnd, 0);
    gtk.container_set_border_width(s_wnd, 20);
    snprintf(icon, sizeof icon, "%s/linux-x86_64/icon.png", s_here);      /* (the same for both) */
    gtk.window_set_icon_from_file(s_wnd, icon, NULL);
    on(s_wnd, "delete-event", on_delete, NULL);
    on(s_wnd, "destroy", quit, NULL);
    page_target();
    gtk.main();
    return 0;
}
