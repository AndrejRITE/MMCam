#pragma once
#ifndef CAMERA_DISCOVERY_H
#define CAMERA_DISCOVERY_H

/*
	Lists the cameras that are connected right now, for all supported vendors, so a
	camera can be picked in Settings without it being written into a work station file
	(e.g. a camera test bench where a different camera is plugged in every day).
*/

#include <memory>
#include <string>
#include <vector>

#include "CameraControl.h"

namespace CameraDiscovery
{
	// Same order and values as SettingsVariables::CameraManufacturers.
	enum class Vendor : int
	{
		Advacam = 0,
		MoravianInstruments = 1,
		Tucsen = 2,
		Ximea = 3,
	};

	struct Camera
	{
		Vendor vendor{ Vendor::MoravianInstruments };
		std::string id{};             // what the driver is opened with (serial number / ID)
		std::string model{};          // human-readable, may be empty
		double pixel_size_um{};       // 0 = unknown
	};

	// "MORAVIAN_INSTRUMENTS", as used in the work station files and MMCam.ini
	auto VendorKey(Vendor vendor) -> std::string;
	// "Moravian Instruments"
	auto VendorDisplayName(Vendor vendor) -> std::string;
	auto VendorFromKey(const std::string& key, Vendor& vendor) -> bool;

	// "MORAVIAN_INSTRUMENTS:21140" - stable key for remembering per-camera values
	auto CameraKey(Vendor vendor, const std::string& id) -> std::string;

	// Enumerates all vendors. `active` is the camera MMCam has open at the moment (may be
	// null): it is reported from its own handle instead of being opened a second time.
	// Never throws; a vendor whose SDK fails is skipped.
	auto Detect(const std::shared_ptr<CameraControl>& active, Vendor activeVendor) -> std::vector<Camera>;
}

#endif // !CAMERA_DISCOVERY_H
