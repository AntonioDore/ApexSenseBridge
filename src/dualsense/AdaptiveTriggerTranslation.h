#pragma once

#include "core/TriggerEffect.h"

#include <array>
#include <cstdint>
#include <optional>

namespace asb::dualsense {

struct BowEmulation {
    ForceTriggerCommand draw;
    ForceTriggerCommand rupture;
    std::uint8_t ruptureAxis = 0;
    std::uint8_t rearmAxis = 0;
};

std::optional<BowEmulation> describeBowEmulation(
    TriggerSide side, const std::array<std::uint8_t, 11>& effect);

struct ZoneEmulation {
    std::array<std::uint8_t, 10> strength{};
    std::uint8_t frequency = 0;
};

// Fork (apex5-realism): tables calibrated by feel on a real APEX 5 with the native
// FORCEADAPT rattle mode. DualSense strength 8 (the maximum a game can ask for) now
// reaches the motor's full range instead of about a third of it.
inline constexpr std::array<std::uint8_t, 8> kPerceptualForceTable{60, 90, 120, 150, 180, 205, 230, 250};
inline constexpr std::array<std::uint8_t, 8> kPerceptualVibrationTable{120, 140, 160, 180, 200, 220, 240, 255};

// Fork (apex5-realism): games place most effects in the last zones of the DualSense
// travel, but fire much earlier. Zones are compressed toward the start of the travel by
// this percentage (100 keeps the game's own positions).
inline constexpr unsigned kDefaultTriggerStartScalePercent = 35;
// Weapon (0x25) and bow (0x22) effects place a break point; compressing them as much as
// vibrations puts the resistance before the trigger is even pressed.
inline constexpr unsigned kDefaultWeaponStartScalePercent = 55;
inline constexpr unsigned kMinimumTriggerStartScalePercent = 10;

// Compresses the zone positions of a native DualSense effect (types 0x21-0x27) toward the
// start of the travel. Other effect types are returned unchanged.
// scalePercent applies to vibration, feedback, galloping and machine effects;
// weaponScalePercent to weapon and bow effects.
std::array<std::uint8_t, 11> remapEffectZones(const std::array<std::uint8_t, 11>& effect,
                                              unsigned scalePercent,
                                              unsigned weaponScalePercent) noexcept;
inline constexpr std::uint8_t kMinimumEmulatedVibrationFrequency = 25;

struct ZoneUnits {
    std::uint8_t force = 8;
    std::uint8_t vibration = 10;
    std::array<std::uint8_t, 8> forceTable{};
    std::array<std::uint8_t, 8> vibrationTable{};
    double gallopingBeatSlots = 0.6;
    double gallopingMinimumBeatSeconds = 0.15;
    double gallopingBottomMinimumBeatSeconds = 0.04;
    std::uint8_t machineAmplitudeFloor = 40;
    std::uint8_t machineBottomAmplitudeFloor = 0;
    std::uint8_t gallopingAmplitude = 60;
    std::uint8_t gallopingCarrier = 30;
};

inline constexpr unsigned kZoneHysteresis = 6;
inline constexpr unsigned kVibrationZoneHysteresis = 30;

class ZoneTracker {
public:
    explicit ZoneTracker(std::uint8_t axis = 0) noexcept;
    unsigned update(std::uint8_t axis, unsigned hysteresis = kZoneHysteresis) noexcept;
    [[nodiscard]] unsigned zone() const noexcept { return zone_; }

private:
    unsigned zone_ = 0;
};

struct PeriodicEmulation {
    enum class Kind : std::uint8_t { Galloping, Machine };
    Kind kind = Kind::Galloping;
    unsigned firstZone = 0;
    unsigned lastZone = 0;
    unsigned firstFoot = 0;
    unsigned secondFoot = 0;
    unsigned amplitudeA = 0;
    unsigned amplitudeB = 0;
    unsigned periodTenths = 0;
    std::uint8_t frequency = 0;
};

inline constexpr unsigned kMaximumGallopingFrequency = 8;
inline constexpr unsigned kBottomTriggerPosition = 235;
inline constexpr unsigned kMinimumMachinePeriodTenths = 4;

std::optional<PeriodicEmulation> describePeriodicEmulation(
    const std::array<std::uint8_t, 11>& effect);

ZoneUnits productionZoneUnits() noexcept;

ZoneUnits periodicUnitsForPosition(ZoneUnits units, unsigned position) noexcept;

ForceTriggerCommand renderPeriodicCommand(
    TriggerSide side, const PeriodicEmulation& emulation, double seconds, bool inRange,
    ZoneUnits units = {});

std::optional<ZoneEmulation> describeZoneEmulation(
    const std::array<std::uint8_t, 11>& effect);

ForceTriggerCommand renderZoneCommand(
    TriggerSide side, const ZoneEmulation& emulation, unsigned zone, ZoneUnits units = {});

std::optional<ForceTriggerCommand> translateAdaptiveTrigger(
    TriggerSide side,
    const std::array<std::uint8_t, 11>& effect,
    std::uint8_t);

} // namespace asb::dualsense
