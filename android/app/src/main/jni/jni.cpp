#include <jni.h>

#include "c_api.h"

// Native method for com.chembalancer.Balancer.nativeBalance(String): String
// (declared @JvmStatic, so it resolves to the static method on class Balancer).
extern "C" JNIEXPORT jstring JNICALL
Java_com_chembalancer_Balancer_nativeBalance(JNIEnv* env, jclass, jstring equation) {
    const char* input = env->GetStringUTFChars(equation, nullptr);
    if (input == nullptr) return nullptr;  // OutOfMemoryError already pending.

    char out[8192];
    char err[1024];
    int rc = che_balance(input, out, sizeof(out), err, sizeof(err));
    env->ReleaseStringUTFChars(equation, input);

    if (rc != CHE_OK) {
        jclass ex = env->FindClass("java/lang/RuntimeException");
        if (ex != nullptr) env->ThrowNew(ex, err);
        return nullptr;
    }
    return env->NewStringUTF(out);
}
