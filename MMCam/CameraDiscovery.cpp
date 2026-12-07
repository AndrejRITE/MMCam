#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "CameraDiscovery.h"

#include "AdvacamControl.h"
#include "MoravianInstrumentsControl.h"
#include "TucsenControl.h"
#include "XimeaControl.h"

#include <algorithm>
#include <cctype>
#include <future>

namespace CameraDiscovery
{
	namespace
	{
		auto TrimRight(std::string s) -> std::string
		{
			while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))
				s.pop_back();
			return s;
		}

		auto IsActive(const std::shared_ptr<CameraControl>& active, Vendor activeVendor, Vendor vendor, const std::string& id) -> bool
		{
			return active && activeVendor == vendor && active->IsConnected() && active->GetSerialNumber() == id;
		}

		auto DetectMoravian(const std::shared_ptr<CameraControl>& active, Vendor activeVendor, std::vector<Camera>& out) -> void
		{
			// Note: the gxetha:: calls resolve to cXusb.dll (USB) through the link order of the project.
			static std::vector<gxetha::CARDINAL> ids;
			ids.clear();
			gxetha::Enumerate([](gxetha::CARDINAL id) { ids.push_back(id); });

			for (const auto id : ids)
			{
				Camera cam{};
				cam.vendor = Vendor::MoravianInstruments;
				cam.id = std::to_string(id);

				if (IsActive(active, activeVendor, cam.vendor, cam.id))
				{
					// Already open in MMCam: don't open a second handle
					cam.model = active->GetCameraDescription();
					out.push_back(cam);
					continue;
				}

				if (auto* handle = gxetha::Initialize(id))
				{
					gxetha::CHAR description[128]{};
					if (gxetha::GetStringParameter(handle, gspCameraDescription, sizeof(description) - 1, description))
						cam.model = TrimRight(description);

					gxetha::CARDINAL pixelNm{};
					if (gxetha::GetIntegerParameter(handle, gipPixelW, &pixelNm) && pixelNm > 0)
						cam.pixel_size_um = pixelNm / 1000.0;

					gxetha::Release(handle);
				}
				out.push_back(cam);
			}
		}

		auto DetectXimea(std::vector<Camera>& out) -> void
		{
			DWORD count{};
			if (xiGetNumberDevices(&count) != XI_OK)
				return;

			for (DWORD i = 0; i < count; ++i)
			{
				char serial[256]{}, name[256]{};
				if (xiGetDeviceInfoString(i, XI_PRM_DEVICE_SN, serial, sizeof(serial)) != XI_OK || serial[0] == '\0')
					continue;
				xiGetDeviceInfoString(i, XI_PRM_DEVICE_NAME, name, sizeof(name));

				Camera cam{};
				cam.vendor = Vendor::Ximea;
				cam.id = serial;
				cam.model = TrimRight(name);
				out.push_back(cam);
			}
		}

		auto DetectAdvacam(std::vector<Camera>& out) -> void
		{
			for (const auto& [serial, name] : AdvacamControl::EnumerateDevices())
			{
				// pxcore always lists a virtual replay device ("FileDevice 0"): not a camera
				std::string lower = name;
				std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				if (lower.rfind("filedevice", 0) == 0)
					continue;

				Camera cam{};
				cam.vendor = Vendor::Advacam;
				cam.id = serial;
				cam.model = name;
				cam.pixel_size_um = 55.0; // Timepix
				out.push_back(cam);
			}
		}

		auto DetectTucsen(const std::shared_ptr<CameraControl>& active, Vendor activeVendor, std::vector<Camera>& out) -> void
		{
			// TucsenControl always opens the first Tucsen camera, so at most one is listed.
			if (active && activeVendor == Vendor::Tucsen && active->IsConnected())
			{
				out.push_back({ Vendor::Tucsen, active->GetSerialNumber(), active->GetSerialNumber(), 0.0 });
				return;
			}

			TucsenControl probe("0");
			if (!probe.Initialize())
				return;
			const auto model = probe.GetSerialNumber(); // TucsenControl reports the model name as its ID
			probe.Close();
			out.push_back({ Vendor::Tucsen, model, model, 0.0 });
		}
	}

	auto VendorKey(Vendor vendor) -> std::string
	{
		switch (vendor)
		{
		case Vendor::Advacam: return "ADVACAM";
		case Vendor::MoravianInstruments: return "MORAVIAN_INSTRUMENTS";
		case Vendor::Tucsen: return "TUCSEN";
		case Vendor::Ximea: return "XIMEA";
		}
		return "";
	}

	auto VendorDisplayName(Vendor vendor) -> std::string
	{
		switch (vendor)
		{
		case Vendor::Advacam: return "Advacam";
		case Vendor::MoravianInstruments: return "Moravian Instruments";
		case Vendor::Tucsen: return "Tucsen";
		case Vendor::Ximea: return "XIMEA";
		}
		return "";
	}

	auto VendorFromKey(const std::string& key, Vendor& vendor) -> bool
	{
		std::string k = key;
		std::transform(k.begin(), k.end(), k.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
		for (auto v : { Vendor::Advacam, Vendor::MoravianInstruments, Vendor::Tucsen, Vendor::Ximea })
		{
			if (VendorKey(v) == k)
			{
				vendor = v;
				return true;
			}
		}
		return false;
	}

	auto CameraKey(Vendor vendor, const std::string& id) -> std::string
	{
		return VendorKey(vendor) + ":" + id;
	}

	auto Detect(const std::shared_ptr<CameraControl>& active, Vendor activeVendor) -> std::vector<Camera>
	{
		// Each SDK is isolated: one failing (or missing hardware) must not hide the others.
		// They run in parallel because some are slow to start (Advacam ~4 s, Tucsen ~3 s).
		auto run = [](auto&& detect)
			{
				return std::async(std::launch::async, [detect]()
					{
						std::vector<Camera> found;
						try { detect(found); } catch (...) {}
						return found;
					});
			};

		auto moravian = run([&](std::vector<Camera>& out) { DetectMoravian(active, activeVendor, out); });
		auto ximea = run([](std::vector<Camera>& out) { DetectXimea(out); });
		auto advacam = run([](std::vector<Camera>& out) { DetectAdvacam(out); });
		auto tucsen = run([&](std::vector<Camera>& out) { DetectTucsen(active, activeVendor, out); });

		std::vector<Camera> cameras;
		for (auto* f : { &moravian, &ximea, &advacam, &tucsen })
		{
			auto found = f->get();
			cameras.insert(cameras.end(), found.begin(), found.end());
		}

		// The camera MMCam has open is not always enumerated by its driver (the Moravian
		// USB driver skips open cameras), so add it from its own handle. It goes first, so
		// "Automatic" keeps using the camera that is already open.
		try
		{
			if (active && active->IsConnected())
			{
				const auto id = active->GetSerialNumber();
				auto it = std::find_if(cameras.begin(), cameras.end(), [&](const Camera& c) { return c.vendor == activeVendor && c.id == id; });
				Camera cam = it != cameras.end() ? *it : Camera{ activeVendor, id, active->GetCameraDescription(), 0.0 };
				if (it != cameras.end()) cameras.erase(it);
				if (!id.empty())
					cameras.insert(cameras.begin(), cam);
			}
		}
		catch (...) {}

		return cameras;
	}
}
