#pragma once
#ifndef CAMERA_CONTROL_H
#define CAMERA_CONTROL_H

#include <string>
#include <memory>
#include <vector>

namespace CameraControlVariables
{
    enum ImageDataTypes
    {
        RAW_12BIT,
        RAW_16BIT,
    };

    struct HardwareROI
    {
        size_t startX{};
        size_t startY{};
        size_t width{}; // 0 means "unknown"; callers typically treat it as full frame.
        size_t height{};
	};
}

class CameraControl
{
public:
    virtual ~CameraControl() = default;

    virtual auto Initialize() -> bool = 0;
    virtual auto Close() -> bool = 0;
    virtual auto StartAcquisition() -> bool = 0;
    virtual auto StopAcquisition() -> bool = 0;
    virtual auto GetImage() -> unsigned short* = 0;
    virtual auto SetExposureTime(int exposure_us) -> void = 0;

    virtual auto GetWidth() const -> unsigned long = 0;
    virtual auto GetHeight() const -> unsigned long = 0;

    virtual auto IsConnected() const -> bool = 0;

    virtual auto SetSensorTemperature(const double requiredTemperature) -> void = 0;
    virtual auto GetSensorTemperature() -> double = 0;

    virtual auto GetSupplyVoltage() -> double { return 0.0; }

    // -1 = "not supported"; the telemetry panel treats values outside 0..100 as missing
    // (returning 0 plotted a misleading constant 0 % for cameras without this metric).
    virtual auto GetPowerUtilization() -> int { return -1; }

    virtual auto GetShortestExposureMS() -> double { return 0.0; }
    virtual auto GetLongestExposureMS() -> double { return 0.0; }

    virtual auto GetFirmwareVersion() -> std::string { return std::string(); }

    auto GetCameraDataType() const -> CameraControlVariables::ImageDataTypes { return m_ImageDataType; };
    auto GetSerialNumber() const -> std::string { return m_CameraSerialNumber; };

    // Optional: start/stop continuous acquisition around a capture loop.
    // Defaults are safe no-ops so other cameras don’t break.
    virtual auto BeginContinuousAcquisition() -> bool { return true; }
    virtual auto EndContinuousAcquisition() -> void {}

    virtual auto SetHardwareROI(const int startX, const int startY, const int width, const int height) -> void { return; };
    virtual auto ResetHardwareROIToFullFrame() -> void { return; }

    virtual auto GetHardwareROI() -> CameraControlVariables::HardwareROI = 0;

    virtual bool HasTelemetry() const { return true; }

    // --- Camera test support ---------------------------------------------------------
    // Defaults describe a camera without the feature, so other drivers keep working.

    // Human-readable model name (e.g. "C3-61000 Pro"); empty when unknown.
    virtual auto GetCameraDescription() -> std::string { return std::string(); }

    // -1 = gain is not adjustable. Otherwise valid gains are 0..GetMaxGain().
    virtual auto GetMaxGain() -> int { return -1; }
    virtual auto SetGain(const int /*gain*/) -> bool { return false; }

    // Empty = read modes are not supported. Index into the list is the mode number.
    virtual auto GetReadModes() -> std::vector<std::string> { return {}; }
    virtual auto SetReadMode(const int /*mode*/) -> bool { return false; }

    // Abort the exposure GetImage() is waiting for, from another thread. GetImage() then
    // returns nullptr. Drivers that cannot abort keep the default (the frame completes).
    virtual auto AbortExposure() -> void {}

protected:
    std::string m_CameraSerialNumber{};
    CameraControlVariables::ImageDataTypes m_ImageDataType{ CameraControlVariables::ImageDataTypes::RAW_12BIT };
    double m_SensorTemperature{};
    double m_SupplyVoltage{};
};

#endif // CAMERA_CONTROL_H
