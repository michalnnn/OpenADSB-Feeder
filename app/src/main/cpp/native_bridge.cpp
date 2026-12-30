#include <jni.h>
#include <optional>
#include "openadsb/station_location.hpp"

extern "C" JNIEXPORT jint JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeSelfTest(JNIEnv*, jobject) {
    const openadsb::StationLocation station{
        "JNI smoke test",
        "",
        {0.0, 0.0, std::nullopt},
        openadsb::LocationSource::Manual,
        std::nullopt,
        false,
    };
    if (openadsb::validate(station)) {
        return 0;
    }
    return 0xAD5B;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeValidateStation(
    JNIEnv*,
    jobject,
    jdouble latitude_degrees,
    jdouble longitude_degrees,
    jboolean has_altitude,
    jdouble altitude_meters,
    jboolean has_accuracy,
    jdouble accuracy_meters) {
    openadsb::StationLocation station;
    station.coordinates.latitude_degrees = latitude_degrees;
    station.coordinates.longitude_degrees = longitude_degrees;
    if (has_altitude == JNI_TRUE) {
        station.coordinates.altitude_meters = altitude_meters;
    }
    if (has_accuracy == JNI_TRUE) {
        station.horizontal_accuracy_meters = accuracy_meters;
    }
    return openadsb::validate(station) ? JNI_FALSE : JNI_TRUE;
}
