/* build.c: checking the player's disc image and making the build.
 *
 * Mac: "Ridge Racer.app", the game with rrdata.bin in Contents/Resources, sealed with a signature of its own
 * iPhone and iPad: "Ridge Racer.ipa", the app with rrdata.bin in it, signed with the player's Xcode signing when
 *   this Mac has it (rb_ios_signing), else unsigned for the player to sign
 * Android: "Ridge Racer.apk", the package with assets/rrdata.bin, signed with a key of the player's own (apk.c)
 * Windows, Linux: the folder "Ridge Racer" with the program and rrdata.bin; on Linux also a launcher for the
 *   folder where it is, "Ridge Racer.desktop", unless the game is for another processor than this computer's
 *
 * rrdata.bin is the disc's data as the game reads it, made here by native/convert.
 *
 * The build is made in a hidden folder at its destination and moved into place when it is whole; an earlier build
 * is replaced only when it carries this builder's marker. The game's saves are in the player's own folders, never
 * in what is replaced. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"
#include "rr/rr_pack.h"

#ifdef __APPLE__
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

#ifndef RB_VERSION
#define RB_VERSION "0.0"
#endif

#define MARKER ".ridgeracer-builder"
#define APK_MARKER "assets/ridgeracer-builder"      /* (Android's tools leave names with a dot out) */
#define IOS_APP "Payload/" RB_PRODUCT ".app"
#define DATA "rrdata.bin"
#define DATA_SIZE 1950000000ull                     /* about what rrdata.bin takes */
#define SOUND_SIZE 1150000000ull                    /* music and movies, which are there twice for a moment */

const char *rb_target_name(int t)
{
    return t == RB_MACOS ? "Mac" : t == RB_IOS ? "iPhone and iPad" : t == RB_ANDROID ? "Android"
         : t == RB_LINUX ? "Linux" : t == RB_LINUX_ARM ? "Linux (ARM)" : "Windows";
}

const char *rb_output_name(int t)
{
    return t == RB_MACOS ? RB_PRODUCT ".app" : t == RB_IOS ? RB_PRODUCT ".ipa" : t == RB_ANDROID ? RB_PRODUCT ".apk"
         : t == RB_WINDOWS || t == RB_LINUX_HERE ? RB_PRODUCT
         : t == RB_LINUX_ARM ? RB_PRODUCT " (ARM)" : RB_PRODUCT " (x86-64)";
}

void rb_output_path(const rb_job *job, char *out, size_t n)
{
    rb_join(out, n, job->dest_dir, rb_output_name(job->target));
}

/* ---- the disc image ---- */

static int hash_file(const char *path, char hex[33], rb_progress cb, void *ctx, volatile int *cancel)
{
    enum { PART = 4 << 20 };
    uint64_t size = rb_file_size(path), at = 0;
    FILE *f = rb_fopen(path, "rb");
    uint8_t *buf = malloc(PART), d[16];
    size_t n;
    rb_md5 m;
    int ok = f && buf && size;

    rb_md5_init(&m);
    while (ok && (n = fread(buf, 1, PART, f)) > 0) {
        rb_md5_update(&m, buf, n);
        at += n;
        if (cb)
            cb(ctx, (double)at / (double)size, NULL);
        ok = !cancel || !*cancel;
    }
    ok = ok && at == size;
    if (f)
        fclose(f);
    free(buf);
    rb_md5_final(&m, d);
    rb_md5_hex(d, hex);
    return ok;
}

/* why a file that is no plain image of a disc is none, when that can be told */
static const char *other_kind(const char *path)
{
    char head[8] = "";
    FILE *f = rb_fopen(path, "rb");
    if (f) {
        if (fread(head, 1, sizeof head, f) != sizeof head)
            head[0] = 0;
        fclose(f);
    }
    if (!memcmp(head, "CISO", 4) || !memcmp(head, "ZISO", 4) || !memcmp(head, "JISO", 4) || !memcmp(head, "MComprHD", 8)
        || !memcmp(head, "DAX", 4))
        return "This is a compressed disc image. Expand it to a plain .iso first (the tool that made it can), then "
               "choose that.";
    if (!memcmp(head, "PK\3\4", 4) || !memcmp(head, "7z\xbc\xaf", 4) || !memcmp(head, "Rar!", 4))
        return "This is an archive. Unpack it first and choose the .iso in it.";
    return NULL;
}

int rb_check_disc(const char *path, rb_check *out, rb_progress cb, void *ctx, volatile int *cancel)
{
    char why[512] = "";
    const char *kind;

    memset(out, 0, sizeof *out);
    if (!hash_file(path, out->md5, cb, ctx, cancel)) {
        out->md5[0] = 0;
        snprintf(out->note, sizeof out->note, "%s", cancel && *cancel ? "Not checked." : "The file could not be read.");
        return 0;
    }
    out->match = !strcmp(out->md5, RB_DISC_MD5);
    out->ok = rrc_check_disc(path, why, sizeof why);
    if (out->match && out->ok)
        snprintf(out->note, sizeof out->note, RB_DISC_NAME ".");
    else if (out->ok)
        snprintf(out->note, sizeof out->note, "It is an image of the right disc (" RB_DISC_ID ") with its original "
                 "program, though not the same file as Redump's: a different dump. It can be built from; if a part of it "
                 "is damaged, the build says so.");
    else if ((kind = other_kind(path)) != NULL)
        snprintf(out->note, sizeof out->note, "%s", kind);
    else
        snprintf(out->note, sizeof out->note, "It cannot be built from: %s.", why);
    return out->ok;
}

/* ---- the system's programs (a Mac's codesign, the signing script) ---- */
#ifdef __APPLE__
/* a program, waited for: its exit status (-1 when it could not start); its output to out (n bytes) when given */
static int run(char *const argv[], char *out, size_t n)
{
    pid_t pid;
    int st = 0, fd[2] = { -1, -1 };
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    if (out) {
        if (pipe(fd) != 0)
            return -1;
        posix_spawn_file_actions_adddup2(&fa, fd[1], 1);
        posix_spawn_file_actions_addclose(&fa, fd[0]);
    }
    int started = posix_spawn(&pid, argv[0], &fa, NULL, argv, environ) == 0;
    posix_spawn_file_actions_destroy(&fa);
    if (out)
        close(fd[1]);
    if (out) {
        size_t got = 0;
        ssize_t r;
        while (started && got + 1 < n && (r = read(fd[0], out + got, n - 1 - got)) > 0)
            got += (size_t)r;
        out[got] = 0;
        close(fd[0]);
    }
    if (!started)
        return -1;
    waitpid(pid, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

int rb_ios_signing(char *desc, size_t n)
{
    char sh[2048], err[256], line[2048] = "";
    char *argv[] = { "/bin/sh", sh, "check", NULL };
    if (!rb_host_payload("ios-sign", sh, sizeof sh, err, sizeof err) || run(argv, line, sizeof line) != 0 || !line[0])
        return 0;
    if (strchr(line, '\t'))
        *strchr(line, '\t') = 0;                        /* the certificate's name */
    snprintf(desc, n, "%s", line);
    return 1;
}
#else
int rb_ios_signing(char *desc, size_t n)
{
    (void)desc, (void)n;
    return 0;
}
#endif

/* ---- the output ---- */

int rb_output_exists(const rb_job *job, int *ours)
{
    char out[2048], dir[2048], mark[2048];
    rb_output_path(job, out, sizeof out);
    if (ours) {
        if (job->target == RB_IOS) {
            *ours = rb_zip_has(out, IOS_APP "/" MARKER);
        } else if (job->target == RB_ANDROID) {
            *ours = rb_zip_has(out, APK_MARKER);
        } else {
            rb_join(dir, sizeof dir, out, "Contents/Resources");
            rb_join(mark, sizeof mark, job->target == RB_MACOS ? dir : out, MARKER);
            *ours = rb_exists(mark);
        }
    }
    return rb_exists(out);
}

typedef struct Build {
    const rb_job *job;
    rb_run run;
    char root[2048];            /* the hidden folder; everything half made is in it */
    char made[2048];            /* the build in it */
    char data[2048];            /* rrdata.bin in it */
} Build;

static void step(Build *b, double from, double to, const char *status)
{
    b->run.from = from;
    b->run.to = to;
    rb_say(&b->run, 0, status);
}

#define FAIL(b, ...) (rb_err((b)->run.err, (b)->run.errlen, __VA_ARGS__), 0)

/* the hidden folder, and the game without its data in it */
static int stage(Build *b)
{
    char name[256], from[2048], dir[2048];
    int t = b->job->target, package = t == RB_IOS || t == RB_ANDROID;
    uint64_t have, need = DATA_SIZE + (package ? DATA_SIZE : SOUND_SIZE) + (100u << 20);

    snprintf(name, sizeof name, ".%s.building", rb_output_name(t));
    rb_join(b->root, sizeof b->root, b->job->dest_dir, name);
    if (rb_exists(b->root) && !rb_rmtree(b->root))      /* a build that was stopped partway */
        return FAIL(b, "cannot clear %s", b->root);
    have = rb_free_space(b->job->dest_dir);
    if (have && have < need)
        return FAIL(b, "there is not enough room in %s: the build needs %.1f GB while it is made (%.1f GB when done), and "
                    "%.1f GB are free", b->job->dest_dir, (double)need / 1e9, (double)DATA_SIZE / 1e9, (double)have / 1e9);
    if (!rb_mkdirs(b->root))
        return FAIL(b, "cannot make a folder in %s: may you write there?", b->job->dest_dir);
    rb_join(b->made, sizeof b->made, b->root, rb_output_name(t));
    if (t == RB_ANDROID) {
        rb_join(b->data, sizeof b->data, b->root, DATA);
        return 1;
    }
    if (t == RB_IOS) {
        rb_join(dir, sizeof dir, b->root, "Payload");
        rb_mkdirs(dir);
        rb_join(dir, sizeof dir, b->root, IOS_APP);
        rb_join(b->data, sizeof b->data, dir, DATA);
    } else {
        snprintf(dir, sizeof dir, "%s", b->made);
        rb_join(b->data, sizeof b->data, dir, t == RB_MACOS ? "Contents/Resources/" DATA : DATA);
    }
    if (!rb_host_payload(t == RB_IOS ? "ios-app" : t == RB_LINUX ? "game-x86_64" : t == RB_LINUX_ARM ? "game-arm64" : "game",
                         from, sizeof from, b->run.err, b->run.errlen))
        return 0;
    return rb_copy_tree(from, dir) ? 1 : FAIL(b, "cannot copy the game to %s", dir);
}

/* ---- the data ---- */

typedef struct Told { Build *b; } Told;

static void told(void *ctx, int stage, int i, int n, const char *name)
{
    /* where each stage begins, in what it takes of the time */
    static const double at[] = { 0, 0.62, 0.80, 0.96, 1 };
    static const char *const what[] = { "Converting cars, courses, menus and sounds", "Converting the music",
                                        "Converting the movies", "Writing the game's data" };
    Build *b = ((Told *)ctx)->b;
    char s[160];

    (void)name;
    if (stage == RRC_WRITING)
        snprintf(s, sizeof s, "%s", what[stage]);
    else
        snprintf(s, sizeof s, "%s (%d of %d)", what[stage], i + 1, n);
    rb_say(&b->run, at[stage] + (at[stage + 1] - at[stage]) * i / (n ? n : 1), s);
}

static int convert(Build *b)
{
    Told ctx = { b };
    RrcJob job = { .disc = b->job->disc, .out = b->data, .progress = told, .ctx = &ctx, .cancel = b->run.cancel };
    const char *kind;

    if (rrc_convert(&job))
        return 1;
    if (rb_cancelled(&b->run))
        return 0;
    kind = other_kind(b->job->disc);
    return kind ? FAIL(b, "%s", kind) : FAIL(b, "%s", job.error);
}

/* ---- each system's own ---- */

static int write_marker(Build *b, const char *dir)
{
    char path[2048];
    rb_join(path, sizeof path, dir, MARKER);
    return rb_write_file(path, RB_VERSION "\n", sizeof RB_VERSION) ? 1 : FAIL(b, "cannot write in %s", dir);
}

static int finish_mac(Build *b)
{
    char dir[2048];
    rb_join(dir, sizeof dir, b->made, "Contents/Resources");
    if (!write_marker(b, dir))
        return 0;
#ifdef __APPLE__
    char *argv[] = { "/usr/bin/codesign", "--force", "--sign", "-", b->made, NULL };
    step(b, 0.95, 0.99, "Sealing the app");             /* (a signature without a name, so its parts hold together) */
    if (run(argv, NULL, 0) != 0)
        return FAIL(b, "sealing the app failed (codesign)");
#endif
    return 1;
}

typedef struct Pack { rb_zip *z; } Pack;

static int pack_file(void *ctx, const char *path, const char *name)
{
    return rb_zip_add(((Pack *)ctx)->z, name, path, rb_is_exec(path), 0);
}

static int finish_ios(Build *b)
{
    char app[2048], payload[2048];
    Pack p;

    rb_join(app, sizeof app, b->root, IOS_APP);
    if (!write_marker(b, app))
        return 0;
#ifdef __APPLE__
    char sh[2048], who[256];
    if (rb_ios_signing(who, sizeof who)) {
        char *sign[] = { "/bin/sh", sh, "sign", app, NULL };
        step(b, 0.82, 0.86, "Signing the app with your Xcode signing");
        if (!rb_host_payload("ios-sign", sh, sizeof sh, b->run.err, b->run.errlen))
            return 0;
        if (run(sign, NULL, 0) != 0)
            return FAIL(b, "signing the iPhone app failed (codesign); check your certificate in Xcode");
    }
#endif
    step(b, 0.86, 0.99, "Packing the .ipa");
    rb_join(payload, sizeof payload, b->root, "Payload");
    if (!(p.z = rb_zip_new(b->made, &b->run)))
        return 0;
    if (!rb_each_file(payload, "Payload/", pack_file, &p)) {
        rb_zip_drop(p.z);
        return 0;
    }
    return rb_zip_finish(p.z, NULL);
}

static int finish_android(Build *b)
{
    char base[2048];
    rb_key key;
    rb_zip *z;

    if (!rb_host_payload("apk", base, sizeof base, b->run.err, b->run.errlen)
        || !rb_android_key(&key, b->run.err, b->run.errlen))
        return 0;
    step(b, 0.82, 0.93, "Packing the .apk");
    if (!(z = rb_zip_new(b->made, &b->run)))
        return 0;
    if (!rb_zip_add_zip(z, base) || !rb_zip_add_mem(z, APK_MARKER, RB_VERSION "\n", sizeof RB_VERSION, 4)
        || !rb_zip_add(z, "assets/" DATA, b->data, 0, 16384)) {
        rb_zip_drop(z);
        return 0;
    }
    step(b, 0.93, 0.99, "Signing the .apk");
    return rb_zip_finish(z, &key);
}

static int finish_folder(Build *b)
{
    char out[2048], path[2048], buf[8192];

    if (!write_marker(b, b->made))
        return 0;
    if (b->job->target == RB_WINDOWS)
        return 1;
    rb_output_path(b->job, out, sizeof out);
    rb_join(path, sizeof path, b->made, RB_PRODUCT);
    rb_set_exec(path);
    if (b->job->target != RB_LINUX_HERE)                /* (a launcher names the folder on the computer it is for) */
        return 1;
    snprintf(buf, sizeof buf,
             "[Desktop Entry]\n"
             "Type=Application\n"
             "Name=%s\n"
             "Comment=Ridge Racer, built from your own disc\n"
             "Exec=\"%s/%s\"\n"
             "Path=%s\n"
             "Icon=%s/icon.png\n"
             "Categories=Game;\n"
             "Terminal=false\n",
             RB_PRODUCT, out, RB_PRODUCT, out, out);
    rb_join(path, sizeof path, b->made, RB_PRODUCT ".desktop");
    if (!rb_write_file(path, buf, strlen(buf)))
        return FAIL(b, "cannot write the game's launcher");
    rb_set_exec(path);
    return 1;
}

/* into place; an earlier build steps aside until the new one is there */
static int put_in_place(Build *b)
{
    char out[2048], old[2048];
    int ours = 0, had;

    rb_output_path(b->job, out, sizeof out);
    rb_join(old, sizeof old, b->root, "earlier");
    had = rb_output_exists(b->job, &ours);
    if (had && !ours)
        return FAIL(b, "%s is already there and was not made by this builder; move it away or choose another folder", out);
    if (had && !rb_rename(out, old))
        return FAIL(b, "cannot replace the earlier build at %s: is the game running?", out);
    if (!rb_rename(b->made, out)) {
        if (had)
            rb_rename(old, out);
        return FAIL(b, "cannot move the build into place at %s", out);
    }
    return 1;
}

int rb_build(const rb_job *job, rb_progress cb, void *ctx, volatile int *cancel, char *err, size_t errlen)
{
    Build b = { .job = job, .run = { cb, ctx, cancel, err, errlen, 0, 1 } };
    int t = job->target, ok, ours = 0;

    if (err && errlen)
        err[0] = 0;
    if (!rb_is_dir(job->dest_dir) && !rb_mkdirs(job->dest_dir)) {
        rb_err(err, errlen, "cannot make the folder %s", job->dest_dir);
        return 0;
    }
    if (rb_output_exists(job, &ours) && !ours) {        /* (said now, not after minutes of work) */
        char out[2048];
        rb_output_path(job, out, sizeof out);
        rb_err(err, errlen, "%s is already there and was not made by this builder; move it away or choose another folder", out);
        return 0;
    }
    step(&b, 0, 0.01, "Preparing");
    ok = stage(&b);
    if (ok) {
        step(&b, 0.01, t == RB_IOS || t == RB_ANDROID ? 0.82 : 0.95, NULL);
        ok = convert(&b);
    }
    ok = ok && !rb_cancelled(&b.run)
      && (t == RB_MACOS ? finish_mac(&b) : t == RB_IOS ? finish_ios(&b) : t == RB_ANDROID ? finish_android(&b)
          : finish_folder(&b))
      && !rb_cancelled(&b.run) && put_in_place(&b);
    if (b.root[0])
        rb_rmtree(b.root);
    if (ok) {
        step(&b, 0, 1, NULL);
        rb_say(&b.run, 1, "Done");
    } else if (err && errlen && !err[0]) {
        rb_err(err, errlen, "the build failed");
    }
    return ok;
}
