/* cli.c: the builder without its window, for a script or a computer without a desktop. */
#include <stdio.h>
#include <string.h>
#include "rb.h"

static const char *const kName[] = { "mac", "ios", "windows", "linux-x86_64", "linux-arm64", "android" };  /* by target */

static int usage(const int *targets, int n)
{
    fprintf(stderr, "usage: [--target ");
    for (int i = 0; i < n; i++)
        fprintf(stderr, "%s%s", i ? "|" : "", kName[targets[i]]);
    fprintf(stderr, "] [--disc DISC.iso] [--dest FOLDER] [--build]\n"
                    "--build builds at once, in the terminal; without it the window opens with these choices made.\n"
                    "DISC.iso: an image of your own disc of Ridge Racer for the USA (" RB_DISC_ID ").\n");
    return 0;
}

int rb_read_args(int argc, char **argv, const int *targets, int ntargets, rb_args *out)
{
    int dest = 0;

    memset(out, 0, sizeof *out);
    out->target = targets[0];
    for (int i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(k, "--build")) {
            out->build = 1;
            continue;
        }
        if (!strncmp(k, "-psn", 4) || !strncmp(k, "-NS", 3) || !strncmp(k, "-Apple", 6)) {
            i += k[1] != 'p';                           /* (what a Mac adds by itself) */
            continue;
        }
        if (!v || strncmp(k, "--", 2))
            return usage(targets, ntargets);
        i++;
        if (!strcmp(k, "--disc")) {
            snprintf(out->disc, sizeof out->disc, "%s", v);
        } else if (!strcmp(k, "--dest")) {
            snprintf(out->dest, sizeof out->dest, "%s", v);
            dest = 1;
        } else if (!strcmp(k, "--target")) {
            int found = 0;
            for (int t = 0; t < ntargets; t++)
                if (!strcmp(v, kName[targets[t]]) || (targets[t] == RB_LINUX_HERE && !strcmp(v, "linux"))) {
                    out->target = targets[t];
                    found = 1;
                }
            if (!found)
                return usage(targets, ntargets);
        } else {
            return usage(targets, ntargets);
        }
    }
    if (!dest)
        rb_default_dest(out->target, out->dest, sizeof out->dest);
    return 1;
}

static void say(void *ctx, double f, const char *s)
{
    char *last = ctx;
    if (!s || !strcmp(s, last))
        return;
    /* (one line a stage, not one a step: "Converting the music (3 of 30)" says nothing new) */
    size_t n = strcspn(s, "(");
    int same = !strncmp(s, last, n) && n < strlen(s) && last[n] == '(';
    snprintf(last, 256, "%s", s);
    if (!same) {
        printf("%3d%%  %.*s\n", (int)(f * 100 + 0.5), (int)n, s);
        fflush(stdout);
    }
}

int rb_run_args(const rb_args *a)
{
    rb_job job = { a->target, a->disc, a->dest };
    rb_check c;
    char err[1024] = "", out[2048], last[256] = "";
    int ok;

    if (!a->disc[0]) {
        printf("failed: no --disc given\n");
        return 2;
    }
    rb_check_disc(a->disc, &c, NULL, NULL, NULL);
    printf("%s\nMD5 %s: %s\n", a->disc, c.md5[0] ? c.md5 : "unknown", c.note);
    fflush(stdout);
    if (!c.ok) {
        printf("failed: %s\n", c.note);
        return 1;
    }
    ok = rb_build(&job, say, last, NULL, err, sizeof err);
    rb_output_path(&job, out, sizeof out);
    printf("%s: %s\n", ok ? "built" : "failed", ok ? out : err);
    return ok ? 0 : 1;
}
