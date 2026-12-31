#include "openadsb/aircraft_tracker.hpp"
#include "openadsb/iq_demodulator.hpp"
#include "openadsb/modes.hpp"
#include "openadsb/receiver_pipeline.hpp"
#include "openadsb/station_location.hpp"
#include "openadsb/sdr/ISdrDevice.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <vector>

static_assert(std::is_abstract_v<openadsb::sdr::ISdrDevice>, "SDR devices must implement the platform-neutral contract");
static_assert(std::is_abstract_v<openadsb::sdr::ISdrBackend>, "SDR backends must implement device discovery");

namespace {

int failures = 0;

void expect(bool condition, const std::string& description) {
    if (!condition) {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

class ContractTestDevice final : public openadsb::sdr::ISdrDevice {
public:
    openadsb::sdr::DeviceInfo getDeviceInfo() const override {
        return {"contract-test-0", "SDR contract test double", "OpenADSB test", std::nullopt};
    }

    openadsb::sdr::Result open() override {
        if (status_ != openadsb::sdr::DeviceStatus::Closed) return invalidState();
        status_ = openadsb::sdr::DeviceStatus::Open;
        return {};
    }

    void close() noexcept override {
        status_ = openadsb::sdr::DeviceStatus::Closed;
        configured_ = false;
        sample_cursor_ = 0;
    }

    openadsb::sdr::Result configure(const openadsb::sdr::DeviceConfig& config) override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        const auto validation = openadsb::sdr::validateDeviceConfig(config);
        if (!validation.ok()) return validation;
        config_ = config;
        configured_ = true;
        return {};
    }

    openadsb::sdr::Result setFrequency(std::uint64_t frequency_hz) override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        auto candidate = config_;
        candidate.center_frequency_hz = frequency_hz;
        const auto validation = openadsb::sdr::validateDeviceConfig(candidate);
        if (!validation.ok()) return validation;
        config_ = candidate;
        return {};
    }

    openadsb::sdr::Result setSampleRate(std::uint32_t sample_rate_hz) override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        auto candidate = config_;
        candidate.sample_rate_hz = sample_rate_hz;
        const auto validation = openadsb::sdr::validateDeviceConfig(candidate);
        if (!validation.ok()) return validation;
        config_ = candidate;
        return {};
    }

    openadsb::sdr::Result setGain(std::optional<double> gain_db) override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        auto candidate = config_;
        candidate.gain_db = gain_db;
        const auto validation = openadsb::sdr::validateDeviceConfig(candidate);
        if (!validation.ok()) return validation;
        config_ = candidate;
        return {};
    }

    openadsb::sdr::Result setAgc(bool enabled) override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        auto candidate = config_;
        candidate.agc_enabled = enabled;
        const auto validation = openadsb::sdr::validateDeviceConfig(candidate);
        if (!validation.ok()) return validation;
        config_ = candidate;
        return {};
    }

    openadsb::sdr::Result start() override {
        if (status_ != openadsb::sdr::DeviceStatus::Open) return invalidState();
        if (!configured_) {
            return {openadsb::sdr::ErrorCode::UnsupportedConfiguration, "Configure before start"};
        }
        sample_cursor_ = 0;
        status_ = openadsb::sdr::DeviceStatus::Streaming;
        return {};
    }

    openadsb::sdr::Result stop() override {
        if (status_ != openadsb::sdr::DeviceStatus::Streaming) return invalidState();
        status_ = openadsb::sdr::DeviceStatus::Open;
        return {};
    }

    openadsb::sdr::Result readSamples(openadsb::sdr::SampleBlock& output,
                                      std::size_t max_samples) override {
        if (status_ != openadsb::sdr::DeviceStatus::Streaming) return invalidState();
        if (max_samples == 0) {
            return {openadsb::sdr::ErrorCode::UnsupportedConfiguration, "Sample limit must be positive"};
        }
        if (sample_cursor_ >= samples_.size()) {
            return {openadsb::sdr::ErrorCode::IoError, "Test sample block exhausted"};
        }
        const auto count = std::min(max_samples, samples_.size() - sample_cursor_);
        output.samples.assign(samples_.begin() + static_cast<std::ptrdiff_t>(sample_cursor_),
                              samples_.begin() + static_cast<std::ptrdiff_t>(sample_cursor_ + count));
        output.monotonic_timestamp_ns = 123456789U + sample_cursor_;
        output.overrun_status = sample_cursor_ == 0 ? openadsb::sdr::OverrunStatus::Overrun : openadsb::sdr::OverrunStatus::NoOverrun;
        sample_cursor_ += count;
        return {};
    }

    openadsb::sdr::DeviceStatus getStatus() const noexcept override { return status_; }

private:
    static openadsb::sdr::Result invalidState() {
        return {openadsb::sdr::ErrorCode::InvalidState, "Fake device is in the wrong state"};
    }

    openadsb::sdr::DeviceStatus status_{openadsb::sdr::DeviceStatus::Closed};
    openadsb::sdr::DeviceConfig config_{};
    bool configured_{false};
    std::vector<std::complex<float>> samples_{{0.25F, -0.5F}, {-0.25F, 0.5F}, {0.0F, 1.0F}};
    std::size_t sample_cursor_{0};
};

class ContractTestBackend final : public openadsb::sdr::ISdrBackend {
public:
    std::vector<openadsb::sdr::DeviceInfo> enumerateDevices() override {
        return {{"contract-test-0", "SDR contract test double", "OpenADSB test", std::nullopt}};
    }

    std::unique_ptr<openadsb::sdr::ISdrDevice> createDevice(const std::string& device_id) override {
        if (device_id != "contract-test-0") return nullptr;
        return std::make_unique<ContractTestDevice>();
    }
};

std::vector<openadsb::IqSample> modulateDf17(const std::array<std::uint8_t, 14>& frame) {
    std::vector<openadsb::IqSample> samples(240);
    constexpr float pulse_amplitude = 0.7F;
    for (const auto slot : std::array<std::size_t, 4>{0, 2, 7, 9}) {
        samples[slot].i = pulse_amplitude;
    }
    for (std::size_t bit = 0; bit < 112; ++bit) {
        const auto value = (frame[bit / 8] >> (7 - (bit % 8))) & 1U;
        const auto sample_index = 16 + bit * 2 + (value == 0 ? 1 : 0);
        samples[sample_index].i = pulse_amplitude;
    }
    return samples;
}

std::vector<std::uint8_t> interleaveUnsignedIq(const std::vector<openadsb::IqSample>& samples) {
    std::vector<std::uint8_t> interleaved;
    interleaved.reserve(samples.size() * 2U);
    for (const auto& sample : samples) {
        interleaved.push_back(static_cast<std::uint8_t>(std::lround(sample.i * 128.0F + 128.0F)));
        interleaved.push_back(static_cast<std::uint8_t>(std::lround(sample.q * 128.0F + 128.0F)));
    }
    return interleaved;
}

} // namespace

int main() {
    using namespace openadsb;

    ContractTestBackend contract_backend;
    const auto contract_devices = contract_backend.enumerateDevices();
    expect(contract_devices.size() == 1 && contract_devices.front().id == "contract-test-0" &&
               !contract_backend.createDevice("not-present"),
           "SDR test double exposes explicit device enumeration and rejects unknown IDs");
    auto contract_device = contract_backend.createDevice("contract-test-0");
    expect(contract_device && contract_device->getStatus() == sdr::DeviceStatus::Closed &&
               !contract_device->start().ok(),
           "SDR test double requires a valid device lifecycle before streaming");
    expect(contract_device && contract_device->open().ok() &&
               contract_device->configure(sdr::DeviceConfig{0U, 0U, std::nullopt, false}).error ==
                   sdr::ErrorCode::UnsupportedConfiguration &&
               contract_device->configure(sdr::DeviceConfig{1090000000U, 2000000U, std::nullopt, false}).error ==
                   sdr::ErrorCode::UnsupportedConfiguration &&
               contract_device->configure(sdr::DeviceConfig{1090000000U, 2000000U, 0.0, true}).error ==
                   sdr::ErrorCode::UnsupportedConfiguration &&
               contract_device->configure(sdr::DeviceConfig{1090000000U, 2000000U, std::nullopt, true}).ok() &&
               contract_device->configure(sdr::DeviceConfig{1090000000U, 2000000U, 0.0, false}).ok() &&
               contract_device->start().ok() &&
               contract_device->getStatus() == sdr::DeviceStatus::Streaming,
           "SDR test double rejects invalid settings, then opens, configures and starts");
    sdr::SampleBlock contract_samples;
    const auto first_contract_read = contract_device->readSamples(contract_samples, 2);
    expect(first_contract_read.ok() && contract_samples.samples.size() == 2 &&
               contract_samples.monotonic_timestamp_ns == 123456789U && contract_samples.overrun_status == sdr::OverrunStatus::Overrun,
           "SDR test double returns bounded samples with timestamp and overrun metadata");
    const auto second_contract_read = contract_device->readSamples(contract_samples, 2);
    expect(second_contract_read.ok() && contract_samples.samples.size() == 1 && contract_samples.overrun_status == sdr::OverrunStatus::NoOverrun,
           "SDR test double returns the final partial sample block without a false overrun");
    const auto exhausted_contract_read = contract_device->readSamples(contract_samples, 2);
    expect(exhausted_contract_read.error == sdr::ErrorCode::IoError &&
               contract_device->getStatus() == sdr::DeviceStatus::Streaming,
           "SDR test double reports an exhausted sample source as an I/O error");
    expect(!contract_device->start().ok(),
           "SDR test double rejects repeated start while already streaming");
    expect(contract_device->stop().ok() &&
               contract_device->getStatus() == sdr::DeviceStatus::Open,
           "SDR test double stops streaming before close");
    expect(!contract_device->stop().ok() && contract_device->start().ok(),
           "SDR test double rejects repeated stop and supports a second start");
    const auto restarted_contract_read = contract_device->readSamples(contract_samples, 1);
    expect(restarted_contract_read.ok() && contract_samples.samples.size() == 1 &&
               contract_samples.overrun_status == sdr::OverrunStatus::Overrun,
           "SDR test double starts a fresh sample sequence after restart");
    expect(contract_device->stop().ok(), "SDR test double stops the restarted stream");
    contract_device->close();
    expect(contract_device->getStatus() == sdr::DeviceStatus::Closed &&
               contract_device->open().ok() && !contract_device->start().ok(),
           "SDR test double close releases the session and reopen requires fresh configuration");
    contract_device->close();

    StationLocation station;
    station.name = "Test station";
    station.coordinates = {50.0, 14.0, 250.0};
    station.source = LocationSource::Manual;
    station.user_verified = true;
    expect(!validate(station), "valid station coordinates are accepted");

    station.coordinates.latitude_degrees = 90.01;
    expect(validate(station) == LocationValidationError::LatitudeOutOfRange,
           "latitude outside [-90, 90] is rejected");
    station.coordinates.latitude_degrees = std::numeric_limits<double>::quiet_NaN();
    expect(validate(station) == LocationValidationError::LatitudeNotFinite,
           "non-finite latitude is rejected");

    station.coordinates = {0.0, 0.0, std::numeric_limits<double>::infinity()};
    expect(validate(station) == LocationValidationError::AltitudeNotFinite,
           "non-finite altitude is rejected");
    station.coordinates.altitude_meters.reset();
    station.horizontal_accuracy_meters = -0.1;
    expect(validate(station) == LocationValidationError::AccuracyNegative,
           "negative location accuracy is rejected");

    const Coordinates origin{0.0, 0.0, std::nullopt};
    const Coordinates one_degree_east{0.0, 1.0, std::nullopt};
    const auto east_distance = distanceMeters(origin, one_degree_east);
    expect(east_distance && near(*east_distance, 111195.08, 1.0),
           "equatorial one-degree distance uses the expected Earth radius");
    const auto east_bearing = initialBearingDegrees(origin, one_degree_east);
    expect(east_bearing && near(*east_bearing, 90.0, 1e-9),
           "eastward initial bearing is 90 degrees");

    const Coordinates one_degree_north{1.0, 0.0, std::nullopt};
    const auto north_bearing = initialBearingDegrees(origin, one_degree_north);
    expect(north_bearing && near(*north_bearing, 0.0, 1e-9),
           "northward initial bearing is zero degrees");
    expect(!initialBearingDegrees(origin, origin), "coincident-point bearing is undefined");

    const Coordinates invalid{91.0, 0.0, std::nullopt};
    expect(!distanceMeters(origin, invalid), "distance rejects invalid coordinates");

    // Independent published DF17 example: 1090 MHz Riddle, identification chapter.
    // The full parity bytes in this vector are 0x576098.
    const std::array<std::uint8_t, 14> identification_frame{
        0x8D, 0x48, 0x40, 0xD6, 0x20, 0x2C, 0xC3,
        0x71, 0xC3, 0x2C, 0xE0, 0x57, 0x60, 0x98,
    };
    expect(modeSCrcSyndrome(identification_frame) == 0, "known DF17 identification frame has a zero CRC syndrome");
    expect(identification_frame[11] == 0x57 && identification_frame[12] == 0x60 &&
               identification_frame[13] == 0x98,
           "known identification vector carries its independently published 0x576098 parity");
    const auto decoded_identification = decodeDf17(identification_frame, 1000);
    expect(decoded_identification.has_value(), "valid DF17 identification frame is accepted");
    if (decoded_identification) {
        expect(decoded_identification->icao_address == 0x4840D6, "DF17 ICAO address is extracted");
        expect(decoded_identification->type_code == 4, "DF17 identification type code is extracted");
        expect(decoded_identification->callsign == std::optional<std::string>{"KLM1023"},
               "DF17 identification callsign is decoded");
    }

    auto corrupted_frame = identification_frame;
    corrupted_frame[6] ^= 0x01;
    expect(modeSCrcSyndrome(corrupted_frame) != 0, "modified DF17 frame fails CRC validation");
    expect(!decodeDf17(corrupted_frame, 1000), "DF17 with invalid CRC is rejected");

    // Independent example and CPR expectations: "ADS-B Decoding Guide" and
    // "The 1090 MHz Riddle", airborne position chapter.
    const std::array<std::uint8_t, 14> airborne_position_frame{
        0x8D, 0x40, 0x62, 0x1D, 0x58, 0xC3, 0x82,
        0xD6, 0x90, 0xC8, 0xAC, 0x28, 0x63, 0xA7,
    };
    const auto decoded_position = decodeDf17(airborne_position_frame, 1000);
    expect(airborne_position_frame[11] == 0x28 && airborne_position_frame[12] == 0x63 &&
               airborne_position_frame[13] == 0xA7,
           "known even CPR vector carries its independently published 0x2863A7 parity");
    expect(decoded_position.has_value(), "known DF17 airborne-position frame is accepted");
    if (decoded_position) {
        expect(decoded_position->type_code == 11, "airborne-position type code is extracted");
        expect(decoded_position->barometric_altitude_feet == 38000, "Q-bit altitude decodes to 38000 feet");
        expect(decoded_position->airborne_cpr.has_value(), "raw airborne CPR fields are extracted");
        if (decoded_position->airborne_cpr) {
            expect(!decoded_position->airborne_cpr->odd_frame, "even CPR format flag is extracted");
            expect(decoded_position->airborne_cpr->latitude_cpr == 93000, "even CPR latitude field is extracted");
            expect(decoded_position->airborne_cpr->longitude_cpr == 51372, "even CPR longitude field is extracted");
        }
    }

    auto addValidDf17Parity = [](std::array<std::uint8_t, 14> frame) {
        frame[11] = 0;
        frame[12] = 0;
        frame[13] = 0;
        // DF17 parity is the CRC remainder of the 88-bit data field. Do not
        // process the zeroed parity bytes here: that would append another 24
        // zero bits and produce an invalid frame parity.
        std::uint32_t parity = 0;
        for (std::size_t byte_index = 0; byte_index < 11; ++byte_index) {
            for (int bit = 7; bit >= 0; --bit) {
                const auto input_bit = static_cast<std::uint32_t>(
                    (frame[byte_index] >> bit) & 1U);
                const auto feedback = ((parity >> 23U) & 1U) ^ input_bit;
                parity = (parity << 1U) & 0xFFFFFFU;
                if (feedback != 0) {
                    parity ^= 0xFFF409U;
                }
            }
        }
        frame[11] = static_cast<std::uint8_t>(parity >> 16);
        frame[12] = static_cast<std::uint8_t>(parity >> 8);
        frame[13] = static_cast<std::uint8_t>(parity);
        return frame;
    };
    auto metric_altitude_frame = airborne_position_frame;
    metric_altitude_frame[5] |= 0x04U; // M bit in the 12-bit AC field.
    metric_altitude_frame = addValidDf17Parity(metric_altitude_frame);
    const auto decoded_metric_altitude = decodeDf17(metric_altitude_frame, 1000);
    expect(decoded_metric_altitude.has_value(), "valid DF17 frame with metric altitude is accepted");
    expect(decoded_metric_altitude && !decoded_metric_altitude->barometric_altitude_feet,
           "metric M-bit altitude is not reported as a Q-bit feet altitude");

    // Independent published TC19 examples from The 1090 MHz Riddle velocity chapter.
    const std::array<std::uint8_t, 14> ground_velocity_frame{
        0x8D, 0x48, 0x50, 0x20, 0x99, 0x44, 0x09,
        0x94, 0x08, 0x38, 0x17, 0x5B, 0x28, 0x4F,
    };
    const auto decoded_ground_velocity = decodeDf17(ground_velocity_frame, 2000);
    expect(decoded_ground_velocity && decoded_ground_velocity->airborne_velocity.has_value(),
           "published TC19 subtype 1 ground-velocity vector is accepted");
    if (decoded_ground_velocity && decoded_ground_velocity->airborne_velocity) {
        const auto& velocity = *decoded_ground_velocity->airborne_velocity;
        expect(velocity.speed_type == VelocitySpeedType::GroundSpeed && velocity.speed_knots &&
                   near(*velocity.speed_knots, 159.20, 0.02),
               "TC19 subtype 1 ground speed matches the published 159.20 kt reference");
        expect(velocity.direction_degrees && near(*velocity.direction_degrees, 182.88, 0.02) &&
                   velocity.direction_reference == VelocityDirectionReference::TrueNorth,
               "TC19 subtype 1 true ground track matches the published 182.88 degree reference");
        expect(velocity.vertical_rate_feet_per_minute == std::optional<std::int32_t>{-832} &&
                   velocity.vertical_rate_source == VerticalRateSource::Gnss,
               "TC19 subtype 1 vertical rate matches the published -832 ft/min GNSS reference");
        expect(velocity.gnss_minus_baro_altitude_feet == std::optional<double>{550.0},
               "TC19 altitude difference matches the published +550 ft reference");
        expect(velocity.navigation_uncertainty_category == 0,
               "TC19 navigation uncertainty category matches the published NUCv field");
    }
    auto no_altitude_difference_frame = ground_velocity_frame;
    no_altitude_difference_frame[10] = 0x00U;
    no_altitude_difference_frame = addValidDf17Parity(no_altitude_difference_frame);
    const auto decoded_no_altitude_difference = decodeDf17(no_altitude_difference_frame, 2025);
    expect(decoded_no_altitude_difference && decoded_no_altitude_difference->airborne_velocity &&
               !decoded_no_altitude_difference->airborne_velocity->gnss_minus_baro_altitude_feet,
           "TC19 all-zero GNSS/barometric difference is represented as unavailable");
    auto reserved_altitude_difference_frame = ground_velocity_frame;
    reserved_altitude_difference_frame[10] = 0xFFU;
    reserved_altitude_difference_frame = addValidDf17Parity(reserved_altitude_difference_frame);
    const auto decoded_reserved_altitude_difference = decodeDf17(reserved_altitude_difference_frame, 2030);
    expect(decoded_reserved_altitude_difference && decoded_reserved_altitude_difference->airborne_velocity &&
               !decoded_reserved_altitude_difference->airborne_velocity->gnss_minus_baro_altitude_feet,
           "TC19 all-one GNSS/barometric difference is represented as unavailable");
    auto supersonic_ground_velocity_frame = ground_velocity_frame;
    supersonic_ground_velocity_frame[4] = static_cast<std::uint8_t>(
        (supersonic_ground_velocity_frame[4] & 0xF8U) | 2U);
    supersonic_ground_velocity_frame = addValidDf17Parity(supersonic_ground_velocity_frame);
    const auto decoded_supersonic_ground_velocity = decodeDf17(supersonic_ground_velocity_frame, 2050);
    expect(decoded_supersonic_ground_velocity && decoded_supersonic_ground_velocity->airborne_velocity &&
               decoded_supersonic_ground_velocity->airborne_velocity->speed_knots &&
               near(*decoded_supersonic_ground_velocity->airborne_velocity->speed_knots, 636.80, 0.02),
           "TC19 subtype 2 applies the published four-knot component scale");

    const std::array<std::uint8_t, 14> true_airspeed_frame{
        0x8D, 0xA0, 0x5F, 0x21, 0x9B, 0x06, 0xB6,
        0xAF, 0x18, 0x94, 0x00, 0xCB, 0xC3, 0x3F,
    };
    const auto decoded_true_airspeed = decodeDf17(true_airspeed_frame, 2100);
    expect(decoded_true_airspeed && decoded_true_airspeed->airborne_velocity.has_value(),
           "published TC19 subtype 3 true-airspeed vector is accepted");
    if (decoded_true_airspeed && decoded_true_airspeed->airborne_velocity) {
        const auto& velocity = *decoded_true_airspeed->airborne_velocity;
        expect(velocity.speed_type == VelocitySpeedType::TrueAirspeed && velocity.speed_knots ==
                   std::optional<double>{375.0},
               "TC19 subtype 3 airspeed type and 375 kt value match the published reference");
        expect(velocity.direction_degrees && near(*velocity.direction_degrees, 243.98, 0.02) &&
                   velocity.direction_reference == VelocityDirectionReference::MagneticNorth,
               "TC19 subtype 3 magnetic heading matches the published 243.98 degree reference");
        expect(velocity.vertical_rate_feet_per_minute == std::optional<std::int32_t>{-2304} &&
                   velocity.vertical_rate_source == VerticalRateSource::Barometric,
               "TC19 subtype 3 vertical rate matches the published -2304 ft/min barometric reference");
    }
    auto supersonic_airspeed_frame = true_airspeed_frame;
    supersonic_airspeed_frame[4] = static_cast<std::uint8_t>(
        (supersonic_airspeed_frame[4] & 0xF8U) | 4U);
    supersonic_airspeed_frame = addValidDf17Parity(supersonic_airspeed_frame);
    const auto decoded_supersonic_airspeed = decodeDf17(supersonic_airspeed_frame, 2150);
    expect(decoded_supersonic_airspeed && decoded_supersonic_airspeed->airborne_velocity &&
               decoded_supersonic_airspeed->airborne_velocity->speed_knots == std::optional<double>{1500.0},
           "TC19 subtype 4 applies the published four-knot airspeed scale");

    auto unsupported_velocity_subtype_frame = ground_velocity_frame;
    unsupported_velocity_subtype_frame[4] &= 0xF8U;
    unsupported_velocity_subtype_frame = addValidDf17Parity(unsupported_velocity_subtype_frame);
    const auto decoded_unsupported_velocity = decodeDf17(unsupported_velocity_subtype_frame, 2200);
    expect(decoded_unsupported_velocity && !decoded_unsupported_velocity->airborne_velocity,
           "unsupported TC19 subtype is not presented as decoded velocity");

    // Independent surface position example from The 1090 MHz Riddle.
    const std::array<std::uint8_t, 14> surface_even_frame{
        0x8C, 0x48, 0x41, 0x75, 0x3A, 0xAB, 0x23,
        0x87, 0x33, 0xC8, 0xCD, 0x40, 0x20, 0xB1,
    };
    const std::array<std::uint8_t, 14> surface_odd_frame{
        0x8C, 0x48, 0x41, 0x75, 0x3A, 0x8A, 0x35,
        0x32, 0x3F, 0xAE, 0xBD, 0xAC, 0x70, 0x2D,
    };
    const auto decoded_surface_even = decodeDf17(surface_even_frame, 1457996410000ULL);
    const auto decoded_surface_odd = decodeDf17(surface_odd_frame, 1457996412000ULL);
    expect(decoded_surface_even && decoded_surface_odd &&
               decoded_surface_even->surface_cpr && decoded_surface_odd->surface_cpr,
           "published DF17 surface even/odd messages decode with explicit CRC");
    if (decoded_surface_even && decoded_surface_odd &&
        decoded_surface_even->surface_cpr && decoded_surface_odd->surface_cpr) {
        expect(decoded_surface_even->surface_cpr->latitude_cpr == 115609U &&
                   decoded_surface_even->surface_cpr->longitude_cpr == 116941U &&
                   decoded_surface_odd->surface_cpr->latitude_cpr == 39199U &&
                   decoded_surface_odd->surface_cpr->longitude_cpr == 110269U,
               "surface CPR fields match the published independent message breakdown");
        expect(decoded_surface_even->surface_ground_speed_knots == std::optional<double>{18.0} &&
                   decoded_surface_odd->surface_ground_speed_knots == std::optional<double>{16.0},
               "surface movement codes decode to the published 18 kt and 16 kt values");
        expect(decoded_surface_even->surface_ground_track_degrees == std::optional<double>{140.625} &&
                   decoded_surface_odd->surface_ground_track_degrees == std::optional<double>{98.4375},
               "surface ground track fields decode at 360/128 degree resolution");
        const Coordinates surface_reference{51.990, 4.375, std::nullopt};
        const auto surface_position = decodeGlobalSurfaceCpr(
            *decoded_surface_even->surface_cpr, *decoded_surface_odd->surface_cpr, surface_reference);
        expect(surface_position.has_value(), "valid surface CPR pair resolves against a nearby reference");
        if (surface_position) {
            expect(near(surface_position->latitude_degrees, 52.320607072215964, 1e-9) &&
                       near(surface_position->longitude_degrees, 4.734734671456474, 1e-9),
                   "global surface CPR matches the published independent coordinates");
        }
        auto boundary_age_surface_odd = *decoded_surface_odd->surface_cpr;
        boundary_age_surface_odd.received_at_ms = decoded_surface_even->surface_cpr->received_at_ms + 10000U;
        expect(decodeGlobalSurfaceCpr(*decoded_surface_even->surface_cpr,
                                      boundary_age_surface_odd,
                                      surface_reference).has_value(),
               "surface CPR pairs exactly at the configured maximum age remain valid");
        auto stale_surface_odd = *decoded_surface_odd->surface_cpr;
        stale_surface_odd.received_at_ms += 10001U;
        expect(!decodeGlobalSurfaceCpr(*decoded_surface_even->surface_cpr,
                                       stale_surface_odd,
                                       surface_reference),
               "surface CPR rejects pairs older than its configured conservative age limit");
        expect(!decodeGlobalSurfaceCpr(*decoded_surface_even->surface_cpr,
                                       *decoded_surface_odd->surface_cpr,
                                       Coordinates{91.0, 4.375, std::nullopt}),
               "surface CPR rejects an invalid reference coordinate");
        AircraftTracker surface_tracker(1, 2);
        expect(surface_tracker.setSurfaceReferenceCoordinates(surface_reference),
               "surface tracker accepts a valid nearby reference coordinate");
        expect(surface_tracker.ingest(*decoded_surface_even) == TrackerUpdateStatus::Accepted &&
                   surface_tracker.ingest(*decoded_surface_odd) == TrackerUpdateStatus::Accepted,
               "surface tracker accepts the known DF17 even/odd pair");
        const auto tracked_surface = surface_tracker.find(0x484175);
        expect(tracked_surface && tracked_surface->position &&
                   tracked_surface->position_source == TrackedPositionSource::Surface &&
                   near(tracked_surface->position->latitude_degrees, 52.320607072215964, 1e-9) &&
                   near(tracked_surface->position->longitude_degrees, 4.734734671456474, 1e-9),
               "tracker exposes the reference surface CPR position and its source");
        expect(tracked_surface && tracked_surface->surface_ground_speed_knots == std::optional<double>{16.0} &&
                   tracked_surface->surface_ground_track_degrees == std::optional<double>{98.4375},
               "tracker retains surface movement and ground track fields");

        AircraftTracker late_reference_tracker(1, 2);
        const auto late_even_status = late_reference_tracker.ingest(*decoded_surface_even);
        const auto late_odd_status = late_reference_tracker.ingest(*decoded_surface_odd);
        const auto unresolved_surface = late_reference_tracker.find(0x484175);
        expect(late_even_status == TrackerUpdateStatus::Accepted &&
                   late_odd_status == TrackerUpdateStatus::Accepted && unresolved_surface &&
                   !unresolved_surface->position,
               "surface CPR remains unresolved until a nearby reference is configured");
        expect(late_reference_tracker.setSurfaceReferenceCoordinates(surface_reference),
               "surface tracker accepts a reference after both CPR messages arrive");
        const auto late_reference_state = late_reference_tracker.find(0x484175);
        expect(late_reference_state && late_reference_state->position &&
                   late_reference_state->position_source == TrackedPositionSource::Surface &&
                   near(late_reference_state->position->latitude_degrees, 52.320607072215964, 1e-9) &&
                   near(late_reference_state->position->longitude_degrees, 4.734734671456474, 1e-9),
               "setting the reference recomputes and stores an already buffered surface CPR pair");

        AircraftTracker changed_reference_tracker(1, 2);
        expect(changed_reference_tracker.setSurfaceReferenceCoordinates(
                   Coordinates{52.320607, 94.734735, std::nullopt}) &&
                   changed_reference_tracker.ingest(*decoded_surface_even) == TrackerUpdateStatus::Accepted &&
                   changed_reference_tracker.ingest(*decoded_surface_odd) == TrackerUpdateStatus::Accepted,
               "surface tracker resolves the quadrant nearest its configured reference");
        const auto initial_quadrant = changed_reference_tracker.find(0x484175);
        expect(initial_quadrant && initial_quadrant->position &&
                   near(initial_quadrant->position->longitude_degrees, 94.734734671456474, 1e-9),
               "surface reference selects the matching 90-degree longitude quadrant");
        expect(changed_reference_tracker.setSurfaceReferenceCoordinates(surface_reference),
               "surface reference can be corrected after a quadrant has been resolved");
        const auto corrected_quadrant = changed_reference_tracker.find(0x484175);
        expect(corrected_quadrant && corrected_quadrant->position &&
                   near(corrected_quadrant->position->longitude_degrees, 4.734734671456474, 1e-9) &&
                   corrected_quadrant->position_history.size() == 1,
               "correcting the reference re-resolves an equal-time surface fix without duplicate history");
    }

    // Surface CPR coordinates for a synthetic -37.5°, 20° position independently
    // encoded with NL=47. The north alias has NL=36, so the two hemispheres must
    // each use their own latitude-zone count when resolving longitude.
    const EncodedSurfaceCpr southern_surface_even{false, 0U, 58254U, 1000U};
    const EncodedSurfaceCpr southern_surface_odd{true, 54613U, 29127U, 2000U};
    const auto southern_surface_position = decodeGlobalSurfaceCpr(
        southern_surface_even,
        southern_surface_odd,
        Coordinates{-37.5, 20.0, std::nullopt});
    expect(southern_surface_position &&
               near(southern_surface_position->latitude_degrees, -37.50000387935315, 1e-6) &&
               near(southern_surface_position->longitude_degrees, 19.999998341435973, 1e-6),
           "southern surface CPR uses hemisphere-specific NL for the longitude calculation");

    const std::array<std::uint8_t, 14> airborne_position_odd_frame{
        0x8D, 0x40, 0x62, 0x1D, 0x58, 0xC3, 0x86,
        0x43, 0x5C, 0xC4, 0x12, 0x69, 0x2A, 0xD6,
    };
    const auto decoded_odd_position = decodeDf17(airborne_position_odd_frame, 1500);
    expect(airborne_position_odd_frame[11] == 0x69 && airborne_position_odd_frame[12] == 0x2A &&
               airborne_position_odd_frame[13] == 0xD6,
           "known odd CPR vector carries its independently published 0x692AD6 parity");
    expect(decoded_odd_position && decoded_odd_position->airborne_cpr.has_value(),
           "known odd DF17 airborne-position frame is accepted");
    if (decoded_position && decoded_position->airborne_cpr &&
        decoded_odd_position && decoded_odd_position->airborne_cpr) {
        expect(decoded_odd_position->airborne_cpr->odd_frame, "odd CPR format flag is extracted");
        expect(decoded_odd_position->airborne_cpr->latitude_cpr == 74158, "odd CPR latitude field is extracted");
        expect(decoded_odd_position->airborne_cpr->longitude_cpr == 50194, "odd CPR longitude field is extracted");
        const auto global_position = decodeGlobalAirborneCpr(
            *decoded_position->airborne_cpr,
            *decoded_odd_position->airborne_cpr);
        expect(global_position.has_value(), "valid even/odd airborne CPR pair resolves globally");
        if (global_position) {
            expect(near(global_position->latitude_degrees, 52.26578017412606, 1e-9),
                   "global CPR latitude uses the newer odd frame");
            expect(near(global_position->longitude_degrees, 3.93891252790179, 1e-9),
                   "global CPR longitude uses the newer odd frame");
        }
        auto even_latest = *decoded_position->airborne_cpr;
        auto odd_older = *decoded_odd_position->airborne_cpr;
        even_latest.received_at_ms = 1500;
        odd_older.received_at_ms = 1000;
        const auto published_reference_position = decodeGlobalAirborneCpr(even_latest, odd_older);
        expect(published_reference_position &&
                   near(published_reference_position->latitude_degrees, 52.2572021484375, 1e-9) &&
                   near(published_reference_position->longitude_degrees, 3.91937255859375, 1e-9),
               "global CPR matches the published even-newer reference coordinates");
        auto boundary_age_odd = *decoded_odd_position->airborne_cpr;
        boundary_age_odd.received_at_ms = 11000;
        expect(decodeGlobalAirborneCpr(*decoded_position->airborne_cpr, boundary_age_odd).has_value(),
               "airborne CPR pairs exactly ten seconds apart are accepted");
        expect(!decodeGlobalAirborneCpr(*decoded_odd_position->airborne_cpr,
                                        *decoded_position->airborne_cpr),
               "global airborne CPR rejects reversed even/odd parity arguments");

        auto stale_odd = *decoded_odd_position->airborne_cpr;
        stale_odd.received_at_ms = 11001;
        expect(!decodeGlobalAirborneCpr(*decoded_position->airborne_cpr, stale_odd),
               "airborne CPR pairs more than ten seconds apart are rejected");
        auto out_of_range_cpr = *decoded_odd_position->airborne_cpr;
        out_of_range_cpr.latitude_cpr = 1U << 17;
        expect(!decodeGlobalAirborneCpr(*decoded_position->airborne_cpr, out_of_range_cpr),
               "out-of-range CPR values are rejected");
    }

    AircraftTracker tracker(2, 1);
    expect(decoded_position && decoded_odd_position &&
               tracker.ingest(*decoded_position) == TrackerUpdateStatus::Accepted &&
               tracker.ingest(*decoded_odd_position) == TrackerUpdateStatus::Accepted,
           "tracker accepts validated airborne position messages");
    const auto tracked_aircraft = tracker.find(0x40621D);
    expect(tracked_aircraft && tracked_aircraft->position.has_value(),
           "tracker resolves a position from an even/odd CPR pair");
    if (tracked_aircraft && tracked_aircraft->position) {
        expect(near(tracked_aircraft->position->latitude_degrees, 52.26578017412606, 1e-9) &&
                   near(tracked_aircraft->position->longitude_degrees, 3.93891252790179, 1e-9),
               "tracker exposes coordinates from the newer odd CPR frame");
        expect(tracked_aircraft->position_history.size() == 1,
               "tracker records the first resolved position");
    }
    auto later_even = decodeDf17(airborne_position_frame, 2000);
    auto later_odd = decodeDf17(airborne_position_odd_frame, 2500);
    expect(later_even && later_odd &&
               tracker.ingest(*later_even) == TrackerUpdateStatus::Accepted &&
               tracker.ingest(*later_odd) == TrackerUpdateStatus::Accepted,
           "tracker accepts newer CPR messages");
    const auto bounded_history = tracker.find(0x40621D);
    expect(bounded_history && bounded_history->position_history.size() == 1,
           "tracker bounds position history to its configured capacity");
    const auto position_summary = tracker.summarySnapshot(1U);
    expect(position_summary.size() == 1U && position_summary.front().icao_address == 0x40621DU &&
               position_summary.front().position.has_value() &&
               position_summary.front().valid_message_count == 4U,
           "bounded display summary retains CPR position and message count without history copies");
    auto out_of_order = decodeDf17(airborne_position_frame, 2400);
    expect(out_of_order && tracker.ingest(*out_of_order) == TrackerUpdateStatus::RejectedOutOfOrder,
           "tracker rejects out-of-order messages for an existing aircraft");
    Df17Message invalid_message;
    invalid_message.icao_address = 0;
    expect(tracker.ingest(invalid_message) == TrackerUpdateStatus::RejectedInvalid,
           "tracker rejects an invalid ICAO address");
    Df17Message invalid_altitude_message;
    invalid_altitude_message.icao_address = 0x123457;
    invalid_altitude_message.received_at_ms = 2500;
    invalid_altitude_message.type_code = 9;
    invalid_altitude_message.barometric_altitude_feet = 50176;
    expect(tracker.ingest(invalid_altitude_message) == TrackerUpdateStatus::RejectedInvalid,
           "tracker rejects Q-bit altitude above the independently documented 50,175 ft ceiling");
    invalid_altitude_message.icao_address = 0x123458;
    invalid_altitude_message.barometric_altitude_feet = -1001;
    expect(tracker.ingest(invalid_altitude_message) == TrackerUpdateStatus::RejectedInvalid,
           "tracker rejects Q-bit altitude below the independently documented -1,000 ft floor");
    Df17Message second_aircraft;
    second_aircraft.icao_address = 0x123456;
    second_aircraft.received_at_ms = 2600;
    second_aircraft.type_code = 4;
    expect(tracker.ingest(second_aircraft) == TrackerUpdateStatus::Accepted,
           "tracker accepts a valid non-position message");
    const auto sorted_snapshot = tracker.snapshot();
    expect(sorted_snapshot.size() == 2 && sorted_snapshot[0].icao_address == 0x123456 &&
               sorted_snapshot[1].icao_address == 0x40621D,
           "tracker snapshots are sorted by ICAO address");
    const auto newest_summary = tracker.summarySnapshot(1U);
    expect(newest_summary.size() == 1U && newest_summary.front().icao_address == 0x123456U &&
               newest_summary.front().last_seen_ms == 2600U,
           "bounded aircraft summary selects the most recently observed aircraft");
    Df17Message capacity_message;
    capacity_message.icao_address = 0x654321;
    capacity_message.received_at_ms = 2700;
    capacity_message.type_code = 4;
    expect(tracker.ingest(capacity_message) == TrackerUpdateStatus::CapacityReached,
           "tracker refuses aircraft beyond its configured capacity");
    expect(tracker.expireStale(3500, 1000) == 1 && tracker.size() == 1,
           "tracker expires only aircraft beyond the configured age");
    expect(tracker.summarySnapshot(10U).size() == 1U,
           "display summaries reflect tracker stale-aircraft expiration");

    AircraftTracker velocity_tracker(1, 1);
    expect(decoded_ground_velocity &&
               velocity_tracker.ingest(*decoded_ground_velocity) == TrackerUpdateStatus::Accepted,
           "tracker accepts a CRC-valid decoded TC19 velocity message");
    const auto tracked_velocity = velocity_tracker.find(0x485020);
    expect(tracked_velocity && tracked_velocity->airborne_velocity &&
               tracked_velocity->airborne_velocity->speed_knots &&
               near(*tracked_velocity->airborne_velocity->speed_knots, 159.20, 0.02),
           "tracker stores the independently referenced ground speed");
    Df17Message invalid_velocity_message;
    invalid_velocity_message.icao_address = 0x485020;
    invalid_velocity_message.received_at_ms = 2100;
    invalid_velocity_message.type_code = 4;
    invalid_velocity_message.airborne_velocity = AirborneVelocity{};
    expect(velocity_tracker.ingest(invalid_velocity_message) == TrackerUpdateStatus::RejectedInvalid,
           "tracker rejects velocity fields attached to a non-velocity type code");
    if (decoded_ground_velocity && decoded_ground_velocity->airborne_velocity) {
        auto overrange_velocity_message = *decoded_ground_velocity;
        overrange_velocity_message.received_at_ms = 2101;
        overrange_velocity_message.airborne_velocity->speed_knots = 6000.0;
        expect(velocity_tracker.ingest(overrange_velocity_message) == TrackerUpdateStatus::RejectedInvalid,
               "tracker rejects TC19 speed values beyond the encoded subtype range");
        auto overrange_altitude_difference_message = *decoded_ground_velocity;
        overrange_altitude_difference_message.received_at_ms = 2102;
        overrange_altitude_difference_message.airborne_velocity->gnss_minus_baro_altitude_feet = 3150.0;
        expect(velocity_tracker.ingest(overrange_altitude_difference_message) == TrackerUpdateStatus::RejectedInvalid,
               "tracker rejects TC19 altitude differences beyond the 3,125 ft encoded maximum");
    }

    std::vector<IqSample> converted_samples;
    expect(convertUnsigned8BitIq({128, 128, 255, 0, 0, 255}, converted_samples),
           "interleaved unsigned IQ samples convert successfully");
    expect(converted_samples.size() == 3 && near(converted_samples[0].i, 0.0, 1e-6) &&
               near(converted_samples[1].i, 127.0 / 128.0, 1e-6) &&
               near(converted_samples[1].q, -1.0, 1e-6),
           "unsigned IQ conversion centers samples and preserves I/Q order");
    expect(!convertUnsigned8BitIq({128}, converted_samples) && converted_samples.empty(),
           "incomplete interleaved IQ sample is rejected");

    const auto identification_iq = modulateDf17(identification_frame);
    IqDemodulator demodulator(1000);
    const std::vector<IqSample> first_iq_block(identification_iq.begin(), identification_iq.begin() + 100);
    const std::vector<IqSample> second_iq_block(identification_iq.begin() + 100, identification_iq.end());
    expect(demodulator.processBlock(first_iq_block, 4000).empty(),
           "demodulator waits when a frame is incomplete across IQ blocks");
    const auto demodulated = demodulator.processBlock(second_iq_block, 4100);
    expect(demodulated.size() == 1, "demodulator extracts one CRC-valid DF17 frame across blocks");
    expect(demodulator.statistics().preamble_candidates == 1 &&
               demodulator.statistics().frame_candidates == 1 &&
               demodulator.statistics().crc_valid_df17_frames == 1,
           "demodulator statistics distinguish preamble, sliced frame and CRC-valid DF17 counts");
    if (!demodulated.empty()) {
        expect(demodulated[0].first_sample_index == 4000 &&
                   demodulated[0].message.icao_address == 0x4840D6 &&
                   demodulated[0].message.callsign == std::optional<std::string>{"KLM1023"},
               "IQ pipeline preserves frame offset and decoded callsign");
        expect(demodulated[0].message.received_at_ms == 1002,
               "IQ pipeline derives message time from the 2 MS/s capture sample index");
    }

    std::size_t split_boundary_failures = 0;
    for (std::size_t split = 1; split < identification_iq.size(); ++split) {
        IqDemodulator split_demodulator(1000);
        const auto split_index = static_cast<std::ptrdiff_t>(split);
        const std::vector<IqSample> prefix(identification_iq.begin(), identification_iq.begin() + split_index);
        const std::vector<IqSample> suffix(identification_iq.begin() + split_index, identification_iq.end());
        const auto prefix_result = split_demodulator.processBlock(prefix, 7000);
        const auto suffix_result = split_demodulator.processBlock(suffix, 7000 + split);
        if (!prefix_result.empty() || suffix_result.size() != 1 ||
            suffix_result.front().first_sample_index != 7000 ||
            suffix_result.front().message.icao_address != 0x4840D6) {
            ++split_boundary_failures;
        }
    }
    expect(split_boundary_failures == 0,
           "streaming IQ frame survives every possible two-block split boundary");

    auto two_iq_frames = identification_iq;
    two_iq_frames.insert(two_iq_frames.end(), identification_iq.begin(), identification_iq.end());
    IqDemodulator multiple_frame_demodulator(1000);
    const auto multiple_frame_result = multiple_frame_demodulator.processBlock(two_iq_frames, 9000);
    expect(multiple_frame_result.size() == 2 &&
               multiple_frame_result[0].first_sample_index == 9000 &&
               multiple_frame_result[1].first_sample_index == 9000 + identification_iq.size(),
           "one IQ block can contain consecutive independently decoded DF17 frames");
    const auto third_frame_result = multiple_frame_demodulator.processBlock(
        identification_iq, 9000 + two_iq_frames.size());
    expect(third_frame_result.size() == 1 &&
               third_frame_result.front().first_sample_index == 9000 + two_iq_frames.size() &&
               multiple_frame_demodulator.statistics().crc_valid_df17_frames == 3,
           "consumed frames are not replayed or counted again when the next contiguous block arrives");

    const std::vector<IqSample> uniform_background(240, IqSample{0.1F, -0.1F});
    IqDemodulator background_demodulator;
    expect(background_demodulator.processBlock(uniform_background, 0).empty() &&
               background_demodulator.statistics().preamble_candidates == 0,
           "uniform low-level IQ background does not create a preamble candidate");

    ReceiverPipeline pipeline(1000);
    expect(pipeline.processIqBlock(first_iq_block, 4000).frames.empty(),
           "receiver pipeline waits while the incoming frame is incomplete");
    const auto pipeline_result = pipeline.processIqBlock(second_iq_block, 4100);
    expect(pipeline_result.input_status == IqInputStatus::Accepted &&
               pipeline_result.frames.size() == 1 &&
               pipeline_result.frames[0].tracker_status == TrackerUpdateStatus::Accepted,
           "receiver pipeline validates and forwards a decoded frame to the tracker");
    const auto pipeline_snapshot = pipeline.aircraftSnapshot();
    expect(pipeline_snapshot.size() == 1 && pipeline_snapshot[0].icao_address == 0x4840D6 &&
               pipeline_snapshot[0].callsign == std::optional<std::string>{"KLM1023"},
           "receiver pipeline exposes the decoded aircraft through the common snapshot model");
    const auto invalid_iq_input = pipeline.processUnsigned8BitIqBlock({128}, 4240);
    expect(invalid_iq_input.input_status == IqInputStatus::InvalidInterleavedSamples &&
               invalid_iq_input.frames.empty(),
           "receiver pipeline rejects incomplete I/Q byte pairs");
    const auto invalid_complex_input = pipeline.processIqBlock(
        {IqSample{std::numeric_limits<float>::quiet_NaN(), 0.0F}}, 4240);
    expect(invalid_complex_input.input_status == IqInputStatus::InvalidComplexSamples &&
               invalid_complex_input.frames.empty(),
           "receiver pipeline rejects non-finite complex samples");
    const auto overflowing_sample_range = pipeline.processIqBlock(
        identification_iq, std::numeric_limits<std::uint64_t>::max() - 100U);
    expect(overflowing_sample_range.input_status == IqInputStatus::InvalidSampleIndexRange &&
               overflowing_sample_range.frames.empty(),
           "receiver pipeline rejects a sample block whose index range would overflow");
    const auto unsigned_iq = interleaveUnsignedIq(identification_iq);
    const std::vector<std::uint8_t> first_unsigned_block(unsigned_iq.begin(), unsigned_iq.begin() + 200);
    const std::vector<std::uint8_t> second_unsigned_block(unsigned_iq.begin() + 200, unsigned_iq.end());
    ReceiverPipeline byte_pipeline(500);
    expect(byte_pipeline.processUnsigned8BitIqBlock(first_unsigned_block, 8000).frames.empty(),
           "byte-input pipeline buffers a partial DF17 frame");
    const auto byte_pipeline_result = byte_pipeline.processUnsigned8BitIqBlock(second_unsigned_block, 8100);
    expect(byte_pipeline_result.input_status == IqInputStatus::Accepted &&
               byte_pipeline_result.frames.size() == 1 &&
               byte_pipeline_result.frames[0].tracker_status == TrackerUpdateStatus::Accepted,
           "unsigned byte IQ conversion feeds the demodulator and tracker");
    const auto overflowing_byte_range = byte_pipeline.processUnsigned8BitIqBlock(
        unsigned_iq, std::numeric_limits<std::uint64_t>::max() - 100U);
    expect(overflowing_byte_range.input_status == IqInputStatus::InvalidSampleIndexRange &&
               overflowing_byte_range.frames.empty(),
           "byte-input pipeline rejects a sample-index overflow before conversion");
    pipeline.clear();
    expect(pipeline.aircraftSnapshot().empty(),
           "receiver pipeline clears buffered stream and aircraft state for the next capture");

    auto invalid_iq_frame = identification_frame;
    invalid_iq_frame[13] ^= 0x01;
    IqDemodulator crc_demodulator;
    expect(crc_demodulator.processBlock(modulateDf17(invalid_iq_frame), 0).empty(),
           "IQ pipeline drops a sliced frame with an invalid CRC");
    expect(crc_demodulator.statistics().preamble_candidates == 1 &&
               crc_demodulator.statistics().frame_candidates == 1 &&
               crc_demodulator.statistics().crc_valid_df17_frames == 0,
           "invalid-CRC IQ candidate is counted without being reported as a valid DF17 frame");

    IqDemodulator discontinuity_demodulator;
    expect(discontinuity_demodulator.processBlock(first_iq_block, 0).empty(),
           "demodulator buffers a partial pre-discontinuity frame");
    const auto after_discontinuity = discontinuity_demodulator.processBlock(identification_iq, 5000);
    expect(after_discontinuity.size() == 1 && after_discontinuity[0].first_sample_index == 5000,
           "demodulator discards partial data when the sample index has a gap");

    std::uint64_t capture_accepted_blocks = 0;
    std::uint64_t capture_processed_samples = 0;
    std::uint64_t capture_decoded_messages = 0;
    std::uint64_t capture_unique_icao = 0;
    std::uint64_t capture_tracked_aircraft = 0;
    std::unordered_set<std::uint32_t> capture_icao_addresses;
    IqDemodulatorStatistics capture_statistics;
    // Real unsigned interleaved I/Q capture distributed in antirez/dump1090.
    // See tests/core/fixtures/NOTICE.md for format, source, hash and license.
    const std::string capture_path =
        std::string(OPENADSB_TEST_DATA_DIR) + "/dump1090-modes1.bin";
    std::ifstream capture_file(capture_path, std::ios::binary);
    expect(capture_file.good(), "public real-IQ fixture can be opened");
    if (capture_file.good()) {
        const std::vector<char> capture_bytes{
            std::istreambuf_iterator<char>(capture_file), std::istreambuf_iterator<char>()};
        expect(capture_bytes.size() == 713736U && capture_bytes.size() % 2U == 0U,
               "public real-IQ fixture has its documented size and complete interleaved I/Q samples");
        if (capture_bytes.size() == 713736U && capture_bytes.size() % 2U == 0U) {
            ReceiverPipeline capture_pipeline;
            constexpr std::size_t block_bytes = 64U * 1024U;
            std::size_t decoded_capture_frames = 0;
            for (std::size_t offset = 0; offset < capture_bytes.size(); offset += block_bytes) {
                const auto count = std::min(block_bytes, capture_bytes.size() - offset);
                std::vector<std::uint8_t> block;
                block.reserve(count);
                for (std::size_t index = 0; index < count; ++index) {
                    block.push_back(static_cast<std::uint8_t>(
                        static_cast<unsigned char>(capture_bytes[offset + index])));
                }
                const auto result = capture_pipeline.processUnsigned8BitIqBlock(
                    block, static_cast<std::uint64_t>(offset / 2U));
                expect(result.input_status == IqInputStatus::Accepted,
                       "public real-IQ fixture blocks are accepted by the receiver pipeline");
                if (result.input_status == IqInputStatus::Accepted) {
                    ++capture_accepted_blocks;
                    capture_processed_samples += static_cast<std::uint64_t>(count / 2U);
                }
                decoded_capture_frames += result.frames.size();
                for (const auto& frame : result.frames) {
                    capture_icao_addresses.insert(frame.decoded_frame.message.icao_address);
                }
            }
            capture_decoded_messages = static_cast<std::uint64_t>(decoded_capture_frames);
            capture_unique_icao = static_cast<std::uint64_t>(capture_icao_addresses.size());
            capture_statistics = capture_pipeline.demodulatorStatistics();
            const auto capture_snapshot = capture_pipeline.aircraftSnapshot();
            capture_tracked_aircraft = static_cast<std::uint64_t>(capture_snapshot.size());
            expect(capture_statistics.crc_valid_df17_frames == capture_decoded_messages,
                   "every CRC-valid DF17 frame is emitted as one decoded message");
            expect(decoded_capture_frames > 0,
                   "public real-IQ fixture produces at least one CRC-valid DF17 frame");
            expect(!capture_pipeline.aircraftSnapshot().empty(),
                   "public real-IQ fixture produces a tracked aircraft");
        }
    }

    if (failures != 0) {
        std::cout << "modes1.bin: accepted_iq_blocks=" << capture_accepted_blocks
                  << " processed_iq_samples=" << capture_processed_samples
                  << " preamble_candidates=" << capture_statistics.preamble_candidates
                  << " candidate_frames=" << capture_statistics.frame_candidates
                  << " crc_valid_df17_frames=" << capture_statistics.crc_valid_df17_frames
                  << " decoded_messages=" << capture_decoded_messages
                  << " unique_icao=" << capture_unique_icao
                  << " tracked_aircraft=" << capture_tracked_aircraft << '\n';
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }
    std::cout << "modes1.bin: accepted_iq_blocks=" << capture_accepted_blocks
              << " processed_iq_samples=" << capture_processed_samples
              << " preamble_candidates=" << capture_statistics.preamble_candidates
              << " candidate_frames=" << capture_statistics.frame_candidates
              << " crc_valid_df17_frames=" << capture_statistics.crc_valid_df17_frames
              << " decoded_messages=" << capture_decoded_messages
              << " unique_icao=" << capture_unique_icao
              << " tracked_aircraft=" << capture_tracked_aircraft << '\n';
    std::cout << "All core tests passed\n";
    return 0;
}
