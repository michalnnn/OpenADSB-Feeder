#include <jni.h>

extern "C" JNIEXPORT jint JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeSelfTest(JNIEnv*, jclass) {
    return 0xAD5B;
}
