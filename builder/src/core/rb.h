/* rb.h: the release builder's core, shared by the macOS, Windows and Linux front ends.
 *
 * The builder turns the player's own disc image of Ridge Racer (USA) into the native game (native/). The
 * program ships inside the builder, compiled with none of the disc's data in it; the data is converted from the
 * image as the builder builds (native/convert, linked in), into the one file the game reads. The result needs no
 * disc image once built. It is for the system the builder runs on, or for Android; on a Mac also for the iPhone
 * and iPad, on Linux for either processor, x86-64 or 64-bit ARM.
 *
 * Paths are UTF-8 everywhere. Every long call reports progress through an rb_progress and stops early (with an
 * error) when *cancel becomes nonzero.
 */
#ifndef RB_H
#define RB_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* what the build is for */
enum { RB_MACOS, RB_IOS, RB_WINDOWS, RB_LINUX, RB_LINUX_ARM, RB_ANDROID };      /* RB_LINUX: on x86-64 */

/* Linux on the processor that this builder is compiled for */
#ifdef __aarch64__
#define RB_LINUX_HERE RB_LINUX_ARM
#else
#define RB_LINUX_HERE RB_LINUX
#endif

/* status may be NULL: as before */
typedef void (*rb_progress)(void *ctx, double fraction, const char *status);

/* the disc image the builder is made for: Redump's */
#define RB_DISC_MD5  "ef89c58442f1c17ca3d060f0077d67b0"
#define RB_DISC_NAME "Ridge Racer (USA) (En,Fr,De,Es,It)"
#define RB_DISC_ID   "ULUS-10001"

#define RB_PRODUCT "Ridge Racer"
#define RB_BUILDER "Ridge Racer Builder"
const char *rb_target_name(int target);       /* "Mac", "iPhone and iPad", "Windows", "Linux", "Linux (ARM)", "Android" */
/* what the build is called in the destination folder: "Ridge Racer.app" (Mac), "Ridge Racer.ipa" (iPhone),
 * "Ridge Racer.apk" (Android), the folder "Ridge Racer" (Windows, Linux), with the processor in its name when that
 * is not this computer's: "Ridge Racer (ARM)", "Ridge Racer (x86-64)" */
const char *rb_output_name(int target);

/* ---- checking what the player provides ---- */
typedef struct rb_check {
    int  match;               /* its MD5 is the one above */
    int  ok;                  /* it can be built from: it matches, or it is another image of the same disc */
    char md5[33];
    char note[512];           /* what it is, or why it cannot be built from */
} rb_check;
int rb_check_disc(const char *path, rb_check *out, rb_progress cb, void *ctx, volatile int *cancel);

/* ---- building ---- */
typedef struct rb_job {
    int         target;
    const char *disc;         /* the disc image */
    const char *dest_dir;     /* the folder the build goes into */
} rb_job;

/* 1 when dest_dir already holds this target's output; *ours is 1 when this builder made it (it then may be
 * replaced) */
int rb_output_exists(const rb_job *job, int *ours);
/* the whole build; 1 on success, else 0 with the reason in err and nothing left in dest_dir */
int rb_build(const rb_job *job, rb_progress cb, void *ctx, volatile int *cancel, char *err, size_t errlen);
/* where the build went (dest_dir/rb_output_name) */
void rb_output_path(const rb_job *job, char *out, size_t n);

/* the iPhone build's signing: the player's own Xcode signing when this Mac has it (a certificate with a
 * provisioning profile for it): 1 and its description ("Apple Development: Name (ID)") in desc; 0 when the build
 * will be an unsigned .ipa. macOS only. */
int rb_ios_signing(char *desc, size_t n);

/* a folder to build into when the player has named none: programs go to the system's place for them, packages for
 * a phone (.ipa, .apk) to Downloads */
void rb_default_dest(int target, char *out, size_t n);

/* ---- a run without a window (cli.c) ---- */
/* The arguments, for a window too: what they leave out stays as it is. 0: one is wrong, which has been said. */
typedef struct rb_args {
    int target;
    int build;                /* --build: do it now, in the terminal, with no window */
    char disc[2048], dest[2048];
} rb_args;
int rb_read_args(int argc, char **argv, const int *targets, int ntargets, rb_args *out);
/* checks and builds, telling the terminal; the program's exit status */
int rb_run_args(const rb_args *a);

/* ---- supplied by each front end ---- */
/* where a piece shipped inside the builder is; 1 on success:
 *   "game"      the game for this system without its data: an app (macOS) or a folder (Windows)
 *   "game-x86_64", "game-arm64"   the same on Linux, for each processor
 *   "ios-app"   the iPhone app's folder, "ios-sign" the script that signs it (macOS)
 *   "apk"       the Android package without its data and signature */
int rb_host_payload(const char *name, char *path, size_t n, char *err, size_t errlen);

/* ---- MD5 (md5.c) ---- */
typedef struct rb_md5 { uint32_t a, b, c, d; uint64_t len; uint8_t buf[64]; } rb_md5;
void rb_md5_init(rb_md5 *m);
void rb_md5_update(rb_md5 *m, const void *p, size_t n);
void rb_md5_final(rb_md5 *m, uint8_t out[16]);
void rb_md5_hex(const uint8_t d[16], char out[33]);

#ifdef __cplusplus
}
#endif
#endif
