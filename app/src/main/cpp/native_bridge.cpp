#include "native_receiver_session.hpp"

#include <jni.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "openadsb/station_location.hpp"

namespace {

class ScopedUtfChars final {
public:
    ScopedUtfChars(JNIEnv* env, jstring value) : env_(env), value_(value) {
        if (value_ != nullptr) chars_ = env_->GetStringUTFChars(value_, nullptr);
    }
    ~ScopedUtfChars() {
        if (chars_ != nullptr) env_->ReleaseStringUTFChars(value_, chars_);
    }
    ScopedUtfChars(const ScopedUtfChars&) = delete;
    ScopedUtfChars& operator=(const ScopedUtfChars&) = delete;
    const char* get() const noexcept { return chars_; }
private:
    JNIEnv* env_{};
    jstring value_{};
    const char* chars_{};
};

jboolean toJBoolean(bool value) noexcept {
    return value ? JNI_TRUE : JNI_FALSE;
}

std::string optionalDouble(const std::optional<double>& value) {
    return value ? std::to_string(*value) : std::string{};
}

std::string optionalInteger(const std::optional<std::int32_t>& value) {
    return value ? std::to_string(*value) : std::string{};
}

std::string icaoHex(std::uint32_t address) {
    std::array<char, 7> text{};
    std::snprintf(text.data(), text.size(), "%06X", address);
    return text.data();
}

std::string velocitySpeedType(const std::optional<openadsb::AirborneVelocity>& velocity) {
    if (!velocity || !velocity->speed_type) return {};
    switch (*velocity->speed_type) {
        case openadsb::VelocitySpeedType::GroundSpeed: return "ground";
        case openadsb::VelocitySpeedType::IndicatedAirspeed: return "ias";
        case openadsb::VelocitySpeedType::TrueAirspeed: return "tas";
    }
    return {};
}

std::string verticalRateSource(const std::optional<openadsb::AirborneVelocity>& velocity) {
    if (!velocity || !velocity->vertical_rate_source) return {};
    return *velocity->vertical_rate_source == openadsb::VerticalRateSource::Gnss
        ? "gnss"
        : "barometric";
}

std::vector<std::string> aircraftFields(const openadsb::AircraftSummary& aircraft) {
    constexpr std::size_t kFieldsPerAircraft = 16U;
    std::vector<std::string> fields;
    fields.reserve(kFieldsPerAircraft);
    fields.push_back(icaoHex(aircraft.icao_address));
    fields.push_back(aircraft.callsign.value_or(std::string{}));
    fields.push_back(aircraft.position ? std::to_string(aircraft.position->latitude_degrees) : std::string{});
    fields.push_back(aircraft.position ? std::to_string(aircraft.position->longitude_degrees) : std::string{});
    fields.push_back(aircraft.barometric_altitude_feet
                         ? std::to_string(*aircraft.barometric_altitude_feet)
                         : std::string{});
    fields.push_back(aircraft.airborne_velocity
                         ? optionalDouble(aircraft.airborne_velocity->speed_knots)
                         : std::string{});
    fields.push_back(velocitySpeedType(aircraft.airborne_velocity));
    fields.push_back(aircraft.airborne_velocity
                         ? optionalDouble(aircraft.airborne_velocity->direction_degrees)
                         : std::string{});
    fields.push_back(optionalDouble(aircraft.surface_ground_speed_knots));
    fields.push_back(optionalDouble(aircraft.surface_ground_track_degrees));
    fields.push_back(aircraft.airborne_velocity
                         ? optionalInteger(aircraft.airborne_velocity->vertical_rate_feet_per_minute)
                         : std::string{});
    fields.push_back(verticalRateSource(aircraft.airborne_velocity));
    if (!aircraft.position_source) fields.emplace_back();
    else fields.push_back(*aircraft.position_source == openadsb::TrackedPositionSource::Airborne
                              ? "airborne"
                              : "surface");
    fields.push_back(std::to_string(aircraft.last_seen_ms));
    fields.push_back(std::to_string(aircraft.valid_message_count));
    fields.push_back(aircraft.surface_ground_speed_is_lower_bound ? "1" : "0");
    return fields;
}

} // namespace

extern "C" JNIEXPORT jint JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeSelfTest(JNIEnv*, jobject) noexcept {
    try {
        const openadsb::StationLocation station{
            "JNI smoke test",
            "",
            {0.0, 0.0, std::nullopt},
            openadsb::LocationSource::Manual,
            std::nullopt,
            false,
        };
        return openadsb::validate(station) ? 0 : 0xAD5B;
    } catch (...) {
        return 0;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeValidateStation(
    JNIEnv*, jobject, jdouble latitude_degrees, jdouble longitude_degrees,
    jboolean has_altitude, jdouble altitude_meters,
    jboolean has_accuracy, jdouble accuracy_meters) noexcept {
    try {
        openadsb::StationLocation station;
        station.coordinates.latitude_degrees = latitude_degrees;
        station.coordinates.longitude_degrees = longitude_degrees;
        if (has_altitude == JNI_TRUE) station.coordinates.altitude_meters = altitude_meters;
        if (has_accuracy == JNI_TRUE) station.horizontal_accuracy_meters = accuracy_meters;
        return openadsb::validate(station) ? JNI_FALSE : JNI_TRUE;
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jlong JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeCreateSession(
    JNIEnv* env, jobject, jstring host, jint port) noexcept {
    try {
        if (env == nullptr || host == nullptr || port <= 0 || port > 65535) return 0;
        const ScopedUtfChars host_chars(env, host);
        if (host_chars.get() == nullptr) return 0;
        const auto handle = openadsb::android_runtime::receiverSessionRegistry().create(
            std::string(host_chars.get()), static_cast<std::uint16_t>(port));
        return static_cast<jlong>(handle);
    } catch (...) {
        return 0;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeConfigureSession(
    JNIEnv*, jobject, jlong handle, jlong center_frequency_hz, jint sample_rate_hz,
    jboolean agc_enabled, jboolean has_gain, jdouble gain_db) noexcept {
    try {
        if (handle <= 0 || center_frequency_hz <= 0 || sample_rate_hz <= 0) return JNI_FALSE;
        openadsb::sdr::DeviceConfig config;
        config.center_frequency_hz = static_cast<std::uint64_t>(center_frequency_hz);
        config.sample_rate_hz = static_cast<std::uint32_t>(sample_rate_hz);
        config.agc_enabled = agc_enabled == JNI_TRUE;
        if (has_gain == JNI_TRUE) config.gain_db = gain_db;
        std::string error;
        return toJBoolean(openadsb::android_runtime::receiverSessionRegistry().configure(
            static_cast<std::uint64_t>(handle), config, error));
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeStartSession(JNIEnv*, jobject, jlong handle) noexcept {
    try {
        if (handle <= 0) return JNI_FALSE;
        std::string error;
        return toJBoolean(openadsb::android_runtime::receiverSessionRegistry().start(
            static_cast<std::uint64_t>(handle), error));
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeStopSession(JNIEnv*, jobject, jlong handle) noexcept {
    try {
        if (handle <= 0) return JNI_FALSE;
        std::string error;
        return toJBoolean(openadsb::android_runtime::receiverSessionRegistry().stop(
            static_cast<std::uint64_t>(handle), error));
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeDestroySession(JNIEnv*, jobject, jlong handle) noexcept {
    try {
        return handle > 0 && toJBoolean(
            openadsb::android_runtime::receiverSessionRegistry().destroy(
                static_cast<std::uint64_t>(handle)));
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jlongArray JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeGetSnapshot(JNIEnv* env, jobject, jlong handle) noexcept {
    try {
        if (env == nullptr || handle <= 0) return nullptr;
        const auto value = openadsb::android_runtime::receiverSessionRegistry().snapshot(
            static_cast<std::uint64_t>(handle));
        if (!value) return nullptr;
        const std::array<jlong, 10> fields{
            static_cast<jlong>(value->phase),
            value->connected ? 1 : 0,
            static_cast<jlong>(value->accepted_iq_blocks),
            static_cast<jlong>(value->processed_iq_samples),
            static_cast<jlong>(value->preamble_candidates),
            static_cast<jlong>(value->candidate_frames),
            static_cast<jlong>(value->crc_valid_df17_frames),
            static_cast<jlong>(value->decoded_messages),
            static_cast<jlong>(value->tracked_aircraft),
            static_cast<jlong>(value->last_iq_age_ms),
        };
        jlongArray result = env->NewLongArray(static_cast<jsize>(fields.size()));
        if (result == nullptr) return nullptr;
        env->SetLongArrayRegion(result, 0, static_cast<jsize>(fields.size()), fields.data());
        return result;
    } catch (...) {
        return nullptr;
    }
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeGetAircraftRows(
    JNIEnv* env, jobject, jlong handle) noexcept {
    try {
        if (env == nullptr || handle <= 0) return nullptr;
        constexpr std::size_t kMaxUiAircraft = 100U;
        constexpr std::size_t kFieldsPerAircraft = 16U;
        auto& registry = openadsb::android_runtime::receiverSessionRegistry();
        const auto token = static_cast<std::uint64_t>(handle);
        if (!registry.snapshot(token)) return nullptr;
        const auto aircraft = registry.aircraftSnapshot(token, kMaxUiAircraft);
        if (aircraft.size() > static_cast<std::size_t>(std::numeric_limits<jsize>::max()) /
                                  kFieldsPerAircraft) {
            return nullptr;
        }
        const auto length = static_cast<jsize>(aircraft.size() * kFieldsPerAircraft);
        jclass string_class = env->FindClass("java/lang/String");
        if (string_class == nullptr) return nullptr;
        jstring empty = env->NewStringUTF("");
        if (empty == nullptr) {
            env->DeleteLocalRef(string_class);
            return nullptr;
        }
        jobjectArray result = env->NewObjectArray(length, string_class, empty);
        env->DeleteLocalRef(empty);
        env->DeleteLocalRef(string_class);
        if (result == nullptr) return nullptr;

        jsize offset = 0;
        for (const auto& summary : aircraft) {
            const auto fields = aircraftFields(summary);
            for (const auto& field : fields) {
                jstring value = env->NewStringUTF(field.c_str());
                if (value == nullptr) return nullptr;
                env->SetObjectArrayElement(result, offset++, value);
                env->DeleteLocalRef(value);
                if (env->ExceptionCheck()) return nullptr;
            }
        }
        return result;
    } catch (...) {
        return nullptr;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_openadsb_feeder_NativeBridge_nativeGetLastError(JNIEnv* env, jobject, jlong handle) noexcept {
    try {
        if (env == nullptr) return nullptr;
        const std::string error = handle > 0
            ? openadsb::android_runtime::receiverSessionRegistry().lastError(
                  static_cast<std::uint64_t>(handle))
            : "Invalid native receiver handle";
        return env->NewStringUTF(error.c_str());
    } catch (...) {
        return env == nullptr ? nullptr : env->NewStringUTF("Could not read receiver error");
    }
}
