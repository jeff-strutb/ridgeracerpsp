/* near_android.c: what lies between near.c and Near.java, which has the radio, and between net.c and Direct.java, which
 * has Wi-Fi Direct. */
#include <jni.h>

#include "host/near/near.h"
#include "near_android.h"

static jclass s_java;                   /* Near, and its static methods */
static struct { jmethodID set, drop; } s_call;
static jclass s_direct;                 /* Direct */
static struct { jmethodID possible, invite, invited; } s_wifi;

void near_android_init(JNIEnv *env)
{
    jclass c = (*env)->FindClass(env, "com/strutb/ridgeracer/Near");
    if (!c) {
        (*env)->ExceptionClear(env);
        return;
    }
    s_java = (*env)->NewGlobalRef(env, c);
    s_call.set = (*env)->GetStaticMethodID(env, c, "set", "(IZ)V");
    s_call.drop = (*env)->GetStaticMethodID(env, c, "drop", "(I)V");
    (*env)->DeleteLocalRef(env, c);
    if ((c = (*env)->FindClass(env, "com/strutb/ridgeracer/Direct")) == NULL) {
        (*env)->ExceptionClear(env);
        return;
    }
    s_direct = (*env)->NewGlobalRef(env, c);
    s_wifi.possible = (*env)->GetStaticMethodID(env, c, "possible", "()Z");
    s_wifi.invite = (*env)->GetStaticMethodID(env, c, "invite", "()[B");
    s_wifi.invited = (*env)->GetStaticMethodID(env, c, "invited", "([B)V");
    (*env)->DeleteLocalRef(env, c);
}

void near_sys_set(int mode, int alone)
{
    JNIEnv *env = host_android_env();
    if (env && s_java)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.set, (jint)mode, (jboolean)(alone != 0));
}

void near_sys_wake(int link) { (void)link; }    /* the link's thread waits in near_link_out */

void near_sys_drop(int link)
{
    JNIEnv *env = host_android_env();
    if (env && s_java)
        (*env)->CallStaticVoidMethod(env, s_java, s_call.drop, (jint)link);
}

/* ---- Wi-Fi Direct ---- */
int host_direct_wanted(void)
{
    JNIEnv *env = host_android_env();
    return env && s_direct && (*env)->CallStaticBooleanMethod(env, s_direct, s_wifi.possible);
}

int host_direct_invite(void *p, int cap)
{
    JNIEnv *env = host_android_env();
    jbyteArray b;
    int n = 0;
    if (!env || !s_direct || !(b = (jbyteArray)(*env)->CallStaticObjectMethod(env, s_direct, s_wifi.invite)))
        return 0;
    if ((*env)->GetArrayLength(env, b) <= cap) {
        n = (*env)->GetArrayLength(env, b);
        (*env)->GetByteArrayRegion(env, b, 0, n, p);
    }
    (*env)->DeleteLocalRef(env, b);
    return n;
}

void host_direct_join(const void *p, int n)
{
    JNIEnv *env = host_android_env();
    jbyteArray b;
    if (!env || !s_direct || !(b = (*env)->NewByteArray(env, n)))
        return;
    (*env)->SetByteArrayRegion(env, b, 0, n, p);
    (*env)->CallStaticVoidMethod(env, s_direct, s_wifi.invited, b);
    (*env)->DeleteLocalRef(env, b);
}

/* ---- called by Near.java ---- */
#define JAVA(type, name) JNIEXPORT type JNICALL Java_com_strutb_ridgeracer_Near_##name

JAVA(jint, nativeUp)(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
    return near_link_up(NEAR_BLUETOOTH);
}

JAVA(void, nativeDown)(JNIEnv *env, jclass cls, jint link)
{
    (void)env;
    (void)cls;
    near_link_down(link);
}

JAVA(jboolean, nativeIn)(JNIEnv *env, jclass cls, jint link, jbyteArray b, jint n)
{
    uint8_t part[1024];
    (void)cls;
    for (jint at = 0, k; at < n; at += k) {
        k = n - at < (jint)sizeof part ? n - at : (jint)sizeof part;
        (*env)->GetByteArrayRegion(env, b, at, k, (jbyte *)part);
        if (!near_link_in(link, part, k))
            return JNI_FALSE;
    }
    return JNI_TRUE;
}

JAVA(jint, nativeOut)(JNIEnv *env, jclass cls, jint link, jbyteArray b, jint wait_ms)
{
    uint8_t frame[NEAR_FRAME];
    int n = near_link_out(link, frame, (uint32_t)wait_ms);
    (void)cls;
    if (n > 0)
        (*env)->SetByteArrayRegion(env, b, 0, n, (const jbyte *)frame);
    return n;
}
