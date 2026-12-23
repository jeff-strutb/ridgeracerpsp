/* near_android.h: between the two C files of the Android host. */
#ifndef RR_NEAR_ANDROID_H
#define RR_NEAR_ANDROID_H

#include <jni.h>

JNIEnv *host_android_env(void);         /* host_android.c: Java, for the thread that asks */
void    near_android_init(JNIEnv *env); /* near_android.c; from JNI_OnLoad, where the app's classes can be found */

#endif
