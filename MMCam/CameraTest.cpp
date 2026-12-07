#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "CameraTest.h"

#include <wx/utils.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <thread>
#include <type_traits>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace CameraTest
{
	wxDEFINE_EVENT(EVT_CAMERA_TEST_PROGRESS, wxThreadEvent);
	wxDEFINE_EVENT(EVT_CAMERA_TEST_FINISHED, wxThreadEvent);
	wxDEFINE_EVENT(EVT_CAMERA_TEST_LOG, wxThreadEvent);

	namespace
	{
		constexpr double kMaxExposureMsForIntUs = 2'147'483.0; // SetExposureTime takes int microseconds
		constexpr size_t kMaxFrames = 1'000'000;

		auto ToPath(const std::string& utf8) -> fs::path
		{
			return fs::path(wxString::FromUTF8(utf8).ToStdWstring());
		}

		auto ToUtf8(const fs::path& p) -> std::string
		{
			return wxString(p.wstring()).ToStdString(wxConvUTF8);
		}

		auto Trim(std::string s) -> std::string
		{
			const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
			s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
			s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
			return s;
		}

		auto Lower(std::string s) -> std::string
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}

		auto ParseNumber(const std::string& token, double& value) -> bool
		{
			// Accept a decimal comma too ("0,5") - common on European keyboards.
			std::string t = token;
			std::replace(t.begin(), t.end(), ',', '.');
			try
			{
				size_t used{};
				value = std::stod(t, &used);
				return used == t.size() && std::isfinite(value);
			}
			catch (...)
			{
				return false;
			}
		}

		auto RoundSignificant(double v, int digits) -> double
		{
			if (v == 0.0 || !std::isfinite(v)) return v;
			const double d = std::ceil(std::log10(std::fabs(v)));
			const double m = std::pow(10.0, digits - d);
			return std::round(v * m) / m;
		}

		auto IsIntegerParam(Param p) -> bool
		{
			return p == Param::Gain || p == Param::ReadMode || p == Param::Repeat;
		}

		// Shortest representation with up to `decimals` decimals ("0.1", "300000").
		auto FormatNumber(double v, int decimals = 3) -> std::string
		{
			std::ostringstream os;
			os << std::fixed << std::setprecision(decimals) << v;
			auto s = os.str();
			if (s.find('.') != std::string::npos)
			{
				while (!s.empty() && s.back() == '0') s.pop_back();
				if (!s.empty() && s.back() == '.') s.pop_back();
			}
			if (s == "-0") s = "0";
			return s;
		}

		auto NowIso() -> std::string
		{
			const auto now = std::chrono::system_clock::now();
			const auto t = std::chrono::system_clock::to_time_t(now);
			const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
			std::tm tm{};
			localtime_s(&tm, &t);
			std::ostringstream os;
			os << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << ms;
			return os.str();
		}

		auto NowStamp() -> std::string
		{
			const auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
			std::tm tm{};
			localtime_s(&tm, &t);
			std::ostringstream os;
			os << std::put_time(&tm, "%Y%m%d_%H%M%S");
			return os.str();
		}

		auto SanitizeForFileName(const std::string& s) -> std::string
		{
			std::string out;
			for (unsigned char c : s)
			{
				if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c >= 0x80) out.push_back(static_cast<char>(c));
				else if (c == ' ') out.push_back('_');
			}
			if (out.empty()) out = "camera_test";
			return out;
		}

		auto PointText(const Point& p) -> std::string
		{
			std::ostringstream os;
			os << "exposure " << FormatNumber(p.exposure_ms) << " ms";
			if (p.temperature_c) os << ", T " << FormatNumber(*p.temperature_c, 1) << " \xC2\xB0" "C";
			if (p.gain) os << ", gain " << *p.gain;
			if (p.read_mode) os << ", read mode " << *p.read_mode;
			if (p.repeat) os << ", repeat " << *p.repeat;
			return os.str();
		}

		auto FrameFileName(size_t pointIdx, int frame, const Point& p) -> std::string
		{
			std::ostringstream os;
			os << 'p' << std::setw(4) << std::setfill('0') << (pointIdx + 1)
				<< "_f" << std::setw(3) << std::setfill('0') << frame
				<< "_exp" << FormatNumber(p.exposure_ms) << "ms";
			if (p.temperature_c) os << "_T" << FormatNumber(*p.temperature_c, 1) << 'C';
			if (p.gain) os << "_g" << *p.gain;
			if (p.read_mode) os << "_rm" << *p.read_mode;
			if (p.repeat) os << "_r" << std::setw(2) << std::setfill('0') << *p.repeat;
			os << ".tif";
			return os.str();
		}

		auto CsvEscape(const std::string& s) -> std::string
		{
			if (s.find_first_of(",\"\n") == std::string::npos) return s;
			std::string out = "\"";
			for (char c : s) { if (c == '"') out += "\"\""; else out += c; }
			return out + "\"";
		}

		auto SplitCsvLine(const std::string& line) -> std::vector<std::string>
		{
			std::vector<std::string> cells;
			std::string cur;
			bool quoted = false;
			for (size_t i = 0; i < line.size(); ++i)
			{
				const char c = line[i];
				if (quoted)
				{
					if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
					else if (c == '"') quoted = false;
					else cur += c;
				}
				else if (c == '"') quoted = true;
				else if (c == ',') { cells.push_back(cur); cur.clear(); }
				else if (c != '\r') cur += c;
			}
			cells.push_back(cur);
			return cells;
		}

		const char* kManifestHeader =
			"seq,point,frame,file,exposure_ms,temperature_set_c,gain,read_mode,repeat,"
			"start_time,end_time,sensor_temp_start_c,sensor_temp_end_c,width,height,mean,std,min,max";

		auto WriteTiff16(const fs::path& path, const unsigned short* data, int w, int h, std::string& error) -> bool
		{
			// Encode in memory and write through a wide path: cv::imwrite() takes a narrow
			// path and fails on folders with non-ASCII characters.
			std::vector<uchar> buffer;
			try
			{
				const cv::Mat img(h, w, CV_16UC1, const_cast<unsigned short*>(data));
				if (!cv::imencode(".tif", img, buffer))
				{
					error = "TIFF encoding failed";
					return false;
				}
			}
			catch (const cv::Exception& e)
			{
				error = e.what();
				return false;
			}

			const auto partial = fs::path(path).concat(L".partial");
			{
				std::ofstream out(partial, std::ios::binary | std::ios::trunc);
				if (!out)
				{
					error = "cannot create " + ToUtf8(partial);
					return false;
				}
				out.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
				if (!out)
				{
					error = "write failed (disk full?) for " + ToUtf8(partial);
					return false;
				}
			}

			std::error_code ec;
			fs::rename(partial, path, ec);
			if (ec)
			{
				error = "rename failed: " + ec.message();
				return false;
			}
			return true;
		}
	}

	/* ---------------------------------------------------------------------------------- */

	auto AllParams() -> const std::vector<ParamInfo>&
	{
		static const std::vector<ParamInfo> params
		{
			{ Param::ExposureMS,   "exposure_ms",   "Exposure [ms]",          "log 1 300000 12   |   0.1, 1, 10, 100" },
			{ Param::TemperatureC, "temperature_c", "Sensor temperature [\xC2\xB0" "C]", "-10, 0, 10   |   step -10 10 5" },
			{ Param::Gain,         "gain",          "Gain",                   "0, 10, 20" },
			{ Param::ReadMode,     "read_mode",     "Read mode",              "0, 1" },
			{ Param::Repeat,       "repeat",        "Repeat",                 "3   (= repeat 3 times)" },
		};
		return params;
	}

	auto InfoFor(Param p) -> const ParamInfo&
	{
		for (const auto& i : AllParams()) if (i.param == p) return i;
		return AllParams().front();
	}

	auto ParamFromKey(const std::string& key) -> std::optional<Param>
	{
		for (const auto& i : AllParams()) if (key == i.key) return i.param;
		return std::nullopt;
	}

	auto ParamFromLabel(const std::string& label) -> std::optional<Param>
	{
		for (const auto& i : AllParams()) if (label == i.label) return i.param;
		return std::nullopt;
	}

	auto ToJson(const Plan& plan) -> nlohmann::json
	{
		nlohmann::json loops = nlohmann::json::array();
		for (const auto& l : plan.loops)
			loops.push_back({ { "parameter", InfoFor(l.param).key }, { "values", l.spec } });

		return
		{
			{ "format", "MMCam camera test plan" },
			{ "version", 1 },
			{ "label", plan.label },
			{ "output_root", plan.output_root },
			{ "notes", plan.notes },
			{ "frames_per_point", plan.frames_per_point },
			{ "discard_frames", plan.discard_frames },
			{ "delay_between_frames_s", plan.delay_between_frames_s },
			{ "exposure_ms", plan.exposure_ms },
			{ "temperature_tolerance_c", plan.temperature_tolerance_c },
			{ "temperature_stable_min", plan.temperature_stable_min },
			{ "temperature_timeout_min", plan.temperature_timeout_min },
			{ "analyse_after_run", plan.analyse_after_run },
			{ "loops", loops },
		};
	}

	auto FromJson(const nlohmann::json& j, Plan& plan, std::string& error) -> bool
	{
		try
		{
			Plan p{};
			p.label = j.value("label", p.label);
			p.output_root = j.value("output_root", p.output_root);
			p.notes = j.value("notes", p.notes);
			p.frames_per_point = j.value("frames_per_point", p.frames_per_point);
			p.discard_frames = j.value("discard_frames", p.discard_frames);
			p.delay_between_frames_s = j.value("delay_between_frames_s", p.delay_between_frames_s);
			p.exposure_ms = j.value("exposure_ms", p.exposure_ms);
			p.temperature_tolerance_c = j.value("temperature_tolerance_c", p.temperature_tolerance_c);
			p.temperature_stable_min = j.value("temperature_stable_min", p.temperature_stable_min);
			p.temperature_timeout_min = j.value("temperature_timeout_min", p.temperature_timeout_min);
			p.analyse_after_run = j.value("analyse_after_run", p.analyse_after_run);

			if (j.contains("loops"))
			{
				for (const auto& l : j.at("loops"))
				{
					const auto key = l.at("parameter").get<std::string>();
					const auto param = ParamFromKey(key);
					if (!param)
					{
						error = "Unknown loop parameter \"" + key + "\".";
						return false;
					}
					p.loops.push_back({ *param, l.at("values").get<std::string>() });
				}
			}

			plan = std::move(p);
			return true;
		}
		catch (const std::exception& e)
		{
			error = std::string("Invalid plan file: ") + e.what();
			return false;
		}
	}

	auto ParseValues(Param param, const std::string& spec, std::vector<double>& out, std::string& error) -> bool
	{
		out.clear();

		// Items are separated by ',' or ';'. If the spec contains a ';', only ';' separates
		// items, so a decimal comma ("0,5; 1,5") can be used.
		const bool semicolonMode = spec.find(';') != std::string::npos;
		std::vector<std::string> items;
		{
			std::string cur;
			for (char c : spec)
			{
				if (c == ';' || (!semicolonMode && c == ',')) { items.push_back(cur); cur.clear(); }
				else cur += c;
			}
			items.push_back(cur);
		}

		const auto& info = InfoFor(param);

		for (auto& rawItem : items)
		{
			const auto item = Trim(rawItem);
			if (item.empty()) continue;

			std::istringstream is(item);
			std::vector<std::string> tokens;
			for (std::string t; is >> t;) tokens.push_back(t);

			const auto kind = Lower(tokens[0]);
			if (kind == "lin" || kind == "log" || kind == "step")
			{
				double a{}, b{}, c{};
				if (tokens.size() != 4 || !ParseNumber(tokens[1], a) || !ParseNumber(tokens[2], b) || !ParseNumber(tokens[3], c))
				{
					error = std::string(info.label) + ": \"" + item + "\" should be \"" + kind + " <start> <stop> <" + (kind == "step" ? "step" : "count") + ">\".";
					return false;
				}

				if (kind == "step")
				{
					if (c == 0.0 || (b - a) * c < 0.0)
					{
						error = std::string(info.label) + ": the step in \"" + item + "\" must be non-zero and point from start to stop.";
						return false;
					}
					const auto n = static_cast<size_t>(std::floor((b - a) / c + 1e-9)) + 1;
					if (n > 10000) { error = std::string(info.label) + ": too many values in \"" + item + "\"."; return false; }
					for (size_t i = 0; i < n; ++i) out.push_back(RoundSignificant(a + c * static_cast<double>(i), 12));
				}
				else
				{
					const auto n = static_cast<long long>(std::llround(c));
					if (n < 1 || n > 10000 || std::fabs(c - static_cast<double>(n)) > 1e-9)
					{
						error = std::string(info.label) + ": the count in \"" + item + "\" must be a whole number between 1 and 10000.";
						return false;
					}
					if (kind == "log" && (a <= 0.0 || b <= 0.0))
					{
						error = std::string(info.label) + ": log spacing needs positive start and stop (\"" + item + "\").";
						return false;
					}
					for (long long i = 0; i < n; ++i)
					{
						const double f = n == 1 ? 0.0 : static_cast<double>(i) / static_cast<double>(n - 1);
						double v = kind == "lin" ? a + (b - a) * f : a * std::pow(b / a, f);
						if (kind == "log" && i != 0 && i != n - 1) v = RoundSignificant(v, 3);
						if (kind == "log" && i == n - 1) v = b;
						out.push_back(kind == "lin" ? RoundSignificant(v, 12) : v);
					}
				}
			}
			else
			{
				double v{};
				if (tokens.size() != 1 || !ParseNumber(tokens[0], v))
				{
					error = std::string(info.label) + ": \"" + item + "\" is not a number (or lin/log/step).";
					return false;
				}
				out.push_back(v);
			}
		}

		if (out.empty())
		{
			error = std::string(info.label) + ": no values given.";
			return false;
		}

		if (param == Param::Repeat && out.size() == 1)
		{
			const auto n = static_cast<long long>(std::llround(out[0]));
			if (n < 1 || n > 10000 || std::fabs(out[0] - static_cast<double>(n)) > 1e-9)
			{
				error = "Repeat: give the number of repetitions (a whole number >= 1).";
				return false;
			}
			out.clear();
			for (long long i = 1; i <= n; ++i) out.push_back(static_cast<double>(i));
		}

		if (IsIntegerParam(param))
		{
			for (auto& v : out)
			{
				if (std::fabs(v - std::round(v)) > 1e-9)
				{
					error = std::string(info.label) + ": values must be whole numbers (" + FormatNumber(v, 6) + ").";
					return false;
				}
				v = std::round(v);
			}
		}

		if (param == Param::ExposureMS)
			for (auto& v : out) v = std::round(v * 1000.0) / 1000.0; // whole microseconds

		return true;
	}

	auto QueryCaps(CameraControl* camera) -> CameraCaps
	{
		CameraCaps caps{};
		if (!camera || !camera->IsConnected()) return caps;

		caps.connected = true;
		caps.description = camera->GetCameraDescription();
		caps.serial = camera->GetSerialNumber();

		const auto roi = camera->GetHardwareROI();
		caps.width = roi.width ? static_cast<unsigned long>(roi.width) : camera->GetWidth();
		caps.height = roi.height ? static_cast<unsigned long>(roi.height) : camera->GetHeight();

		caps.min_exposure_ms = camera->GetShortestExposureMS();
		caps.max_exposure_ms = camera->GetLongestExposureMS();
		caps.max_gain = camera->GetMaxGain();
		caps.read_modes = camera->GetReadModes();
		return caps;
	}

	auto Expand(const Plan& plan, const CameraCaps& caps, Expanded& out, std::string& error) -> bool
	{
		out = {};

		if (plan.frames_per_point < 1) { error = "Frames per point must be at least 1."; return false; }
		if (plan.discard_frames < 0) { error = "Discarded frames cannot be negative."; return false; }
		if (plan.delay_between_frames_s < 0.0) { error = "Delay between frames cannot be negative."; return false; }
		if (plan.temperature_tolerance_c <= 0.0) { error = "Temperature tolerance must be positive."; return false; }
		if (plan.temperature_stable_min < 0.0 || plan.temperature_timeout_min <= 0.0)
		{
			error = "Temperature stable/timeout times must be positive.";
			return false;
		}

		std::vector<std::pair<Param, std::vector<double>>> axes;
		std::set<Param> seen;
		bool hasExposureLoop = false;

		for (const auto& loop : plan.loops)
		{
			const auto& info = InfoFor(loop.param);
			if (!seen.insert(loop.param).second)
			{
				error = std::string(info.label) + " appears in more than one loop.";
				return false;
			}

			std::vector<double> values;
			if (!ParseValues(loop.param, loop.spec, values, error)) return false;

			for (double v : values)
			{
				switch (loop.param)
				{
				case Param::ExposureMS:
					if (v <= 0.0) { error = "Exposure values must be positive."; return false; }
					if (v > kMaxExposureMsForIntUs) { error = "Exposure " + FormatNumber(v) + " ms is longer than the supported 2147 s."; return false; }
					if (caps.max_exposure_ms > 0.0 && v > caps.max_exposure_ms)
					{
						error = "Exposure " + FormatNumber(v) + " ms is longer than the camera maximum (" + FormatNumber(caps.max_exposure_ms) + " ms).";
						return false;
					}
					if (caps.min_exposure_ms > 0.0 && v < caps.min_exposure_ms - 1e-9)
					{
						error = "Exposure " + FormatNumber(v) + " ms is shorter than the camera minimum (" + FormatNumber(caps.min_exposure_ms) + " ms).";
						return false;
					}
					hasExposureLoop = true;
					break;
				case Param::TemperatureC:
					if (v < -60.0 || v > 60.0) { error = "Temperature " + FormatNumber(v) + " \xC2\xB0" "C is out of range (-60..60)."; return false; }
					break;
				case Param::Gain:
					if (caps.max_gain < 0) { error = "This camera has no adjustable gain - remove the Gain loop."; return false; }
					if (v < 0 || v > caps.max_gain) { error = "Gain " + FormatNumber(v) + " is outside 0.." + std::to_string(caps.max_gain) + "."; return false; }
					break;
				case Param::ReadMode:
					if (caps.read_modes.empty()) { error = "This camera has no selectable read modes - remove the Read mode loop."; return false; }
					if (v < 0 || v >= static_cast<double>(caps.read_modes.size()))
					{
						error = "Read mode " + FormatNumber(v) + " does not exist (0.." + std::to_string(caps.read_modes.size() - 1) + ").";
						return false;
					}
					break;
				case Param::Repeat:
					break;
				}
			}
			axes.emplace_back(loop.param, std::move(values));
		}

		if (!hasExposureLoop)
		{
			if (plan.exposure_ms <= 0.0 || plan.exposure_ms > kMaxExposureMsForIntUs)
			{
				error = "The fixed exposure must be between 0 and 2147483 ms.";
				return false;
			}
		}

		// Cartesian product, outermost loop first.
		size_t pointCount = 1;
		for (const auto& a : axes)
		{
			pointCount *= a.second.size();
			if (pointCount * static_cast<size_t>(plan.frames_per_point) > kMaxFrames)
			{
				error = "The plan has more than 1,000,000 frames.";
				return false;
			}
		}

		out.points.reserve(pointCount);
		std::vector<size_t> idx(axes.size(), 0);
		for (size_t n = 0; n < pointCount; ++n)
		{
			Point p{};
			p.exposure_ms = std::round(plan.exposure_ms * 1000.0) / 1000.0;
			for (size_t a = 0; a < axes.size(); ++a)
			{
				const double v = axes[a].second[idx[a]];
				switch (axes[a].first)
				{
				case Param::ExposureMS: p.exposure_ms = v; break;
				case Param::TemperatureC: p.temperature_c = v; break;
				case Param::Gain: p.gain = static_cast<int>(v); break;
				case Param::ReadMode: p.read_mode = static_cast<int>(v); break;
				case Param::Repeat: p.repeat = static_cast<int>(v); break;
				}
			}
			out.points.push_back(p);

			// Increment the odometer from the innermost loop.
			for (size_t a = axes.size(); a-- > 0;)
			{
				if (++idx[a] < axes[a].second.size()) break;
				idx[a] = 0;
			}
		}

		std::optional<double> lastT;
		for (const auto& p : out.points)
		{
			out.total_exposure_s += (plan.frames_per_point + plan.discard_frames) * p.exposure_ms / 1000.0;
			if (p.temperature_c && (!lastT || *lastT != *p.temperature_c)) ++out.temperature_changes;
			lastT = p.temperature_c;
		}
		out.total_frames = out.points.size() * static_cast<size_t>(plan.frames_per_point);
		return true;
	}

	auto FormatDuration(double seconds) -> std::string
	{
		if (seconds < 0.0 || !std::isfinite(seconds)) return "?";
		auto s = static_cast<long long>(std::llround(seconds));
		const auto d = s / 86400; s %= 86400;
		const auto h = s / 3600; s %= 3600;
		const auto m = s / 60; s %= 60;
		std::ostringstream os;
		if (d) os << d << " d ";
		if (d || h) os << h << " h ";
		if (d || h || m) os << m << " min";
		else os << s << " s";
		return Trim(os.str());
	}

	auto FormatBytes(double bytes) -> std::string
	{
		const char* units[] = { "B", "KB", "MB", "GB", "TB" };
		int u = 0;
		while (bytes >= 1024.0 && u < 4) { bytes /= 1024.0; ++u; }
		std::ostringstream os;
		os << std::fixed << std::setprecision(u == 0 ? 0 : 1) << bytes << ' ' << units[u];
		return os.str();
	}

	auto CreateRunDirectory(const Plan& plan, std::string& error) -> std::string
	{
		if (plan.output_root.empty())
		{
			error = "Please choose an output folder.";
			return {};
		}

		const auto root = ToPath(plan.output_root);
		std::error_code ec;
		if (!fs::is_directory(root, ec))
		{
			error = "The output folder does not exist: " + plan.output_root;
			return {};
		}

		auto base = SanitizeForFileName(plan.label) + "_" + NowStamp();
		auto dir = root / wxString::FromUTF8(base).ToStdWstring();
		for (int i = 2; fs::exists(dir, ec) && i < 100; ++i)
			dir = root / wxString::FromUTF8(base + "_" + std::to_string(i)).ToStdWstring();

		if (!fs::create_directories(dir / L"frames", ec))
		{
			error = "Cannot create the run folder: " + ec.message();
			return {};
		}
		return ToUtf8(dir);
	}

	auto LoadPlanFromRunDirectory(const std::string& runDir, Plan& plan, std::string& error) -> bool
	{
		const auto file = ToPath(runDir) / L"plan.json";
		std::ifstream in(file);
		if (!in)
		{
			error = "No plan.json in " + runDir + " - is this a camera test run folder?";
			return false;
		}
		try
		{
			const auto j = nlohmann::json::parse(in);
			return FromJson(j.contains("plan") ? j.at("plan") : j, plan, error);
		}
		catch (const std::exception& e)
		{
			error = std::string("Cannot read plan.json: ") + e.what();
			return false;
		}
	}

	/* ---------------------------------------------------------------------------------- */

	Runner::Runner(wxEvtHandler* sink, std::shared_ptr<CameraControl> camera, Plan plan, std::string runDir, bool resume)
		: wxThread(wxTHREAD_JOINABLE),
		m_Sink(sink),
		m_Camera(std::move(camera)),
		m_Plan(std::move(plan)),
		m_RunDir(std::move(runDir)),
		m_Resume(resume)
	{
	}

	auto Runner::RequestStop() -> void
	{
		m_Stop.store(true, std::memory_order_release);
		if (m_Camera) m_Camera->AbortExposure();
	}

	wxThread::ExitCode Runner::Entry()
	{
#ifdef _WIN32
		// Keep the PC from sleeping while the run is active (per-thread; cleared below).
		SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
#endif
		Result result{};
		result.run_dir = m_RunDir;

		try
		{
			Execute(result);
		}
		catch (const std::exception& e)
		{
			result.outcome = Outcome::Failed;
			result.message = std::string("Unexpected error: ") + e.what();
			Log("ERROR " + result.message);
		}

#ifdef _WIN32
		SetThreadExecutionState(ES_CONTINUOUS);
#endif
		auto* evt = new wxThreadEvent(EVT_CAMERA_TEST_FINISHED);
		evt->SetPayload(result);
		wxQueueEvent(m_Sink, evt);
		return static_cast<ExitCode>(0);
	}

	auto Runner::Log(const std::string& line) -> void
	{
		const auto full = NowIso() + "  " + line;
		if (m_LogFile && *m_LogFile)
		{
			*m_LogFile << full << '\n';
			m_LogFile->flush();
		}
		auto* evt = new wxThreadEvent(EVT_CAMERA_TEST_LOG);
		evt->SetString(wxString::FromUTF8(full));
		wxQueueEvent(m_Sink, evt);
	}

	auto Runner::PostProgress(Progress p) -> void
	{
		auto* evt = new wxThreadEvent(EVT_CAMERA_TEST_PROGRESS);
		evt->SetPayload(std::move(p));
		wxQueueEvent(m_Sink, evt);
	}

	auto Runner::SleepInterruptible(double seconds) -> bool
	{
		const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0));
		while (std::chrono::steady_clock::now() < until)
		{
			if (StopRequested()) return false;
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
		}
		return !StopRequested();
	}

	auto Runner::ReadTemperature() -> double
	{
		if (!m_Camera) return std::numeric_limits<double>::quiet_NaN();
		return m_Camera->GetSensorTemperature();
	}

	auto Runner::WaitForTemperature(double target, Progress progress) -> bool
	{
		m_Camera->SetSensorTemperature(target);
		Log("Set sensor temperature to " + FormatNumber(target, 1) + " C; waiting until it is within +/-" +
			FormatNumber(m_Plan.temperature_tolerance_c, 2) + " C for " + FormatNumber(m_Plan.temperature_stable_min, 1) + " min");

		const auto start = std::chrono::steady_clock::now();
		std::optional<std::chrono::steady_clock::time_point> stableSince;
		const auto stableNeeded = std::chrono::duration<double>(m_Plan.temperature_stable_min * 60.0);
		const auto timeout = std::chrono::duration<double>(m_Plan.temperature_timeout_min * 60.0);

		while (!StopRequested())
		{
			const auto now = std::chrono::steady_clock::now();
			const double t = ReadTemperature();
			const bool inBand = std::isfinite(t) && std::fabs(t - target) <= m_Plan.temperature_tolerance_c;

			if (inBand) { if (!stableSince) stableSince = now; }
			else stableSince.reset();

			if (stableSince && now - *stableSince >= stableNeeded)
			{
				Log("Sensor temperature stable at " + FormatNumber(t, 2) + " C");
				return true;
			}

			if (now - start >= timeout)
			{
				Log("WARNING sensor temperature did not settle at " + FormatNumber(target, 1) + " C within " +
					FormatNumber(m_Plan.temperature_timeout_min, 1) + " min (now " + FormatNumber(t, 2) + " C); continuing anyway");
				return true;
			}

			std::ostringstream phase;
			phase << "Waiting for sensor temperature " << FormatNumber(target, 1) << " \xC2\xB0" "C (now "
				<< (std::isfinite(t) ? FormatNumber(t, 2) : std::string("?")) << " \xC2\xB0" "C";
			if (stableSince)
				phase << ", stable for " << FormatDuration(std::chrono::duration<double>(now - *stableSince).count())
				<< " of " << FormatDuration(stableNeeded.count());
			phase << ")";

			progress.phase = phase.str();
			progress.exposing = false;
			progress.sensor_temperature_c = t;
			progress.frame.reset();
			PostProgress(progress);

			if (!SleepInterruptible(2.0)) break;
		}
		return false;
	}

	auto Runner::Execute(Result& result) -> void
	{
		const auto dir = ToPath(m_RunDir);
		const auto framesDir = dir / L"frames";
		std::error_code ec;
		fs::create_directories(framesDir, ec);

		m_LogFile = std::make_unique<std::ofstream>(dir / L"log.txt", std::ios::app);

		Log(m_Resume ? "=== Resuming camera test in " + m_RunDir : "=== Camera test started in " + m_RunDir);

		if (!m_Camera || !m_Camera->IsConnected())
		{
			result.outcome = Outcome::Failed;
			result.message = "The camera is not connected.";
			Log("ERROR " + result.message);
			return;
		}

		const auto caps = QueryCaps(m_Camera.get());
		Expanded plan{};
		std::string error;
		if (!Expand(m_Plan, caps, plan, error))
		{
			result.outcome = Outcome::Failed;
			result.message = error;
			Log("ERROR " + error);
			return;
		}

		const auto roi = m_Camera->GetHardwareROI();

		if (!m_Resume)
		{
			std::ofstream(dir / L"plan.json") << ToJson(m_Plan).dump(2) << '\n';

			nlohmann::json info =
			{
				{ "application", "MMCam" },
				{ "started", NowIso() },
				{ "computer", wxGetHostName().ToStdString(wxConvUTF8) },
				{ "camera_description", caps.description },
				{ "camera_serial", caps.serial },
				{ "camera_firmware", m_Camera->GetFirmwareVersion() },
				{ "sensor_width", m_Camera->GetWidth() },
				{ "sensor_height", m_Camera->GetHeight() },
				{ "roi", { { "x", roi.startX }, { "y", roi.startY }, { "width", caps.width }, { "height", caps.height } } },
				{ "data_type", m_Camera->GetCameraDataType() == CameraControlVariables::RAW_12BIT ? "12-bit in 16-bit" : "16-bit" },
				{ "min_exposure_ms", caps.min_exposure_ms },
				{ "max_exposure_ms", caps.max_exposure_ms },
				{ "max_gain", caps.max_gain },
				{ "read_modes", caps.read_modes },
				{ "points", plan.points.size() },
				{ "frames", plan.total_frames },
			};
			std::ofstream(dir / L"run_info.json") << info.dump(2) << '\n';
		}

		Log("Camera: " + (caps.description.empty() ? std::string("?") : caps.description) + ", S/N " + caps.serial +
			", frame " + std::to_string(caps.width) + " x " + std::to_string(caps.height) +
			" at (" + std::to_string(roi.startX) + ", " + std::to_string(roi.startY) + ")");
		Log("Plan: " + std::to_string(plan.points.size()) + " points x " + std::to_string(m_Plan.frames_per_point) +
			" frames = " + std::to_string(plan.total_frames) + " frames, total exposure " + FormatDuration(plan.total_exposure_s));

		// Which frames are already on disk (resume)
		const auto manifestPath = dir / L"manifest.csv";
		std::set<size_t> done;
		if (m_Resume)
		{
			std::ifstream in(manifestPath);
			std::string line;
			int seqCol = -1, fileCol = -1;
			if (std::getline(in, line))
			{
				const auto header = SplitCsvLine(line);
				for (int i = 0; i < static_cast<int>(header.size()); ++i)
				{
					if (header[i] == "seq") seqCol = i;
					if (header[i] == "file") fileCol = i;
				}
			}
			while (seqCol >= 0 && fileCol >= 0 && std::getline(in, line))
			{
				const auto cells = SplitCsvLine(line);
				if (static_cast<int>(cells.size()) <= std::max(seqCol, fileCol)) continue;
				try
				{
					const auto seq = static_cast<size_t>(std::stoull(cells[seqCol]));
					if (fs::exists(dir / ToPath(cells[fileCol]), ec)) done.insert(seq);
				}
				catch (...) {}
			}
			Log("Found " + std::to_string(done.size()) + " frames already saved; continuing with the rest");
		}

		const bool writeHeader = !fs::exists(manifestPath, ec) || fs::file_size(manifestPath, ec) == 0;
		std::ofstream manifest(manifestPath, std::ios::app);
		if (!manifest)
		{
			result.outcome = Outcome::Failed;
			result.message = "Cannot open manifest.csv for writing.";
			Log("ERROR " + result.message);
			return;
		}
		if (writeHeader) manifest << kManifestHeader << '\n' << std::flush;

		// Remaining exposure per point (for the ETA)
		const int N = m_Plan.frames_per_point;
		std::vector<double> suffixExposure(plan.points.size() + 1, 0.0);
		for (size_t i = plan.points.size(); i-- > 0;)
			suffixExposure[i] = suffixExposure[i + 1] + (N + m_Plan.discard_frames) * plan.points[i].exposure_ms / 1000.0;

		const auto frameBytes = static_cast<double>(caps.width) * caps.height * 2.0;

		double overheadS = 1.0;       // readout + saving, learned from the actual frames
		bool overheadMeasured = false;

		std::optional<double> curT;
		std::optional<int> curGain, curReadMode;
		double curExposure = -1.0;

		Progress progress{};
		progress.frames_total = plan.total_frames;
		progress.point_count = plan.points.size();
		progress.frames_done = done.size();

		auto lastPreview = std::chrono::steady_clock::now() - std::chrono::hours(1);
		size_t savedThisRun = 0;

		auto computeEta = [&](size_t pointIdx, int framesLeftInPoint) -> double
			{
				const double exp = framesLeftInPoint * plan.points[pointIdx].exposure_ms / 1000.0 + suffixExposure[pointIdx + 1];
				const double framesLeft = static_cast<double>(plan.total_frames - progress.frames_done);
				return exp + framesLeft * overheadS;
			};

		auto stopped = [&]()
			{
				result.outcome = Outcome::Stopped;
				result.message = "Stopped by the user after " + std::to_string(progress.frames_done) + " of " +
					std::to_string(plan.total_frames) + " frames.";
				result.frames_saved = savedThisRun;
				Log(result.message);
			};

		auto failed = [&](const std::string& msg)
			{
				result.outcome = Outcome::Failed;
				result.message = msg;
				result.frames_saved = savedThisRun;
				Log("ERROR " + msg);
			};

		// Capture one frame into `out`; retries a couple of times on transient failures.
		auto capture = [&](std::vector<unsigned short>& out, int& w, int& h) -> bool
			{
				for (int attempt = 1; attempt <= 3; ++attempt)
				{
					if (StopRequested()) return false;

					const auto r = m_Camera->GetHardwareROI();
					w = static_cast<int>(r.width ? r.width : m_Camera->GetWidth());
					h = static_cast<int>(r.height ? r.height : m_Camera->GetHeight());

					auto* img = m_Camera->GetImage();
					if (img && w > 0 && h > 0)
					{
						out.assign(img, img + static_cast<size_t>(w) * h);
						return true;
					}
					if (StopRequested()) return false;

					Log("WARNING frame capture failed (attempt " + std::to_string(attempt) + " of 3)" +
						(m_Camera->IsConnected() ? "" : " - camera reports it is disconnected"));
					if (!SleepInterruptible(5.0)) return false;
				}
				return false;
			};

		for (size_t pi = 0; pi < plan.points.size(); ++pi)
		{
			if (StopRequested()) { stopped(); return; }

			const auto& point = plan.points[pi];
			const size_t firstSeq = pi * static_cast<size_t>(N) + 1;

			int missing = 0;
			for (int f = 1; f <= N; ++f) if (!done.count(firstSeq + f - 1)) ++missing;
			if (missing == 0) continue;

			progress.point_index = pi;
			progress.point_text = PointText(point);

			bool changed = false;

			if (point.temperature_c && (!curT || *curT != *point.temperature_c))
			{
				progress.frame_in_point = 0;
				progress.eta_s = computeEta(pi, N);
				if (!WaitForTemperature(*point.temperature_c, progress)) { stopped(); return; }
				curT = point.temperature_c;
				changed = true;
			}

			if (point.read_mode && (!curReadMode || *curReadMode != *point.read_mode))
			{
				if (!m_Camera->SetReadMode(*point.read_mode)) { failed("Cannot set read mode " + std::to_string(*point.read_mode) + "."); return; }
				const auto modeName = *point.read_mode < static_cast<int>(caps.read_modes.size()) ? caps.read_modes[*point.read_mode] : std::string();
				Log("Read mode " + std::to_string(*point.read_mode) + (modeName.empty() ? "" : " (" + modeName + ")"));
				curReadMode = point.read_mode;
				changed = true;
			}

			if (point.gain && (!curGain || *curGain != *point.gain))
			{
				if (!m_Camera->SetGain(*point.gain)) { failed("Cannot set gain " + std::to_string(*point.gain) + "."); return; }
				Log("Gain " + std::to_string(*point.gain));
				curGain = point.gain;
				changed = true;
			}

			if (point.exposure_ms != curExposure)
			{
				m_Camera->SetExposureTime(static_cast<int>(std::llround(point.exposure_ms * 1000.0)));
				curExposure = point.exposure_ms;
				changed = true;
			}

			Log("Point " + std::to_string(pi + 1) + "/" + std::to_string(plan.points.size()) + ": " + progress.point_text);

			std::vector<unsigned short> buffer;
			int w{}, h{};

			if (changed)
			{
				for (int d = 1; d <= m_Plan.discard_frames; ++d)
				{
					progress.phase = "Discarding frame " + std::to_string(d) + " of " + std::to_string(m_Plan.discard_frames);
					progress.exposing = true;
					progress.exposure_s = point.exposure_ms / 1000.0;
					progress.frame_in_point = 0;
					progress.frame.reset();
					PostProgress(progress);
					if (!capture(buffer, w, h))
					{
						if (StopRequested()) { stopped(); return; }
						failed("The camera stopped delivering frames (while discarding).");
						return;
					}
				}
			}

			bool firstInPoint = true;
			for (int f = 1; f <= N; ++f)
			{
				const size_t seq = firstSeq + f - 1;
				if (done.count(seq)) continue;
				if (StopRequested()) { stopped(); return; }

				if (!firstInPoint && m_Plan.delay_between_frames_s > 0.0)
				{
					progress.phase = "Waiting " + FormatNumber(m_Plan.delay_between_frames_s, 1) + " s between frames";
					progress.exposing = false;
					progress.frame.reset();
					PostProgress(progress);
					if (!SleepInterruptible(m_Plan.delay_between_frames_s)) { stopped(); return; }
				}
				firstInPoint = false;

				// Disk space: keep room for a few frames
				{
					const auto space = fs::space(dir, ec);
					if (!ec && static_cast<double>(space.available) < frameBytes * 3.0 + 50.0 * 1024 * 1024)
					{
						failed("The disk is almost full (" + FormatBytes(static_cast<double>(space.available)) + " free).");
						return;
					}
				}

				const auto t0 = std::chrono::steady_clock::now();
				const double tempStart = ReadTemperature();
				const auto startIso = NowIso();

				progress.frame_in_point = f;
				progress.phase = "Exposing frame " + std::to_string(f) + " of " + std::to_string(N);
				progress.exposing = true;
				progress.exposure_s = point.exposure_ms / 1000.0;
				progress.sensor_temperature_c = tempStart;
				progress.eta_s = computeEta(pi, N - f + 1);
				progress.frame.reset();
				PostProgress(progress);

				if (!capture(buffer, w, h))
				{
					if (StopRequested()) { stopped(); return; }
					failed("The camera stopped delivering frames (3 attempts failed). Check the camera and resume the run.");
					return;
				}

				const auto endIso = NowIso();
				const double tempEnd = ReadTemperature();

				// Quick statistics for a sanity check during the run and in the manifest
				double sum = 0.0, sum2 = 0.0;
				unsigned mn = 65535, mx = 0;
				for (const auto v : buffer)
				{
					sum += v; sum2 += static_cast<double>(v) * v;
					mn = std::min<unsigned>(mn, v); mx = std::max<unsigned>(mx, v);
				}
				const double n = static_cast<double>(buffer.size());
				const double mean = sum / n;
				const double stdev = std::sqrt(std::max(0.0, sum2 / n - mean * mean));

				const auto fileName = FrameFileName(pi, f, point);
				const auto relFile = "frames/" + fileName;
				std::string saveError;
				if (!WriteTiff16(framesDir / wxString::FromUTF8(fileName).ToStdWstring(), buffer.data(), w, h, saveError))
				{
					failed("Cannot save " + relFile + ": " + saveError);
					return;
				}

				auto opt = [](const auto& o) -> std::string
					{
						if (!o) return std::string();
						if constexpr (std::is_same_v<std::decay_t<decltype(*o)>, double>) return FormatNumber(*o, 2);
						else return std::to_string(*o);
					};
				auto temp = [](double t) { return std::isfinite(t) ? FormatNumber(t, 2) : std::string(); };

				manifest << seq << ',' << (pi + 1) << ',' << f << ',' << CsvEscape(relFile) << ','
					<< FormatNumber(point.exposure_ms) << ',' << opt(point.temperature_c) << ','
					<< opt(point.gain) << ',' << opt(point.read_mode) << ',' << opt(point.repeat) << ','
					<< startIso << ',' << endIso << ',' << temp(tempStart) << ',' << temp(tempEnd) << ','
					<< w << ',' << h << ',' << FormatNumber(mean, 3) << ',' << FormatNumber(stdev, 3) << ','
					<< mn << ',' << mx << '\n' << std::flush;

				if (!manifest)
				{
					failed("Cannot write to manifest.csv (disk full?).");
					return;
				}

				++savedThisRun;
				++progress.frames_done;

				// Learn the per-frame overhead (readout + saving) for the ETA
				{
					const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
					const double ov = std::max(0.0, wall - point.exposure_ms / 1000.0);
					overheadS = overheadMeasured ? 0.8 * overheadS + 0.2 * ov : ov;
					overheadMeasured = true;
				}

				progress.phase = "Saved " + fileName;
				progress.exposing = false;
				progress.sensor_temperature_c = tempEnd;
				progress.eta_s = computeEta(pi, N - f);
				progress.has_frame_stats = true;
				progress.last_mean = mean;
				progress.last_std = stdev;
				progress.last_min = mn;
				progress.last_max = mx;
				progress.last_file = relFile;

				// Send the frame for the preview at most every 2 s (frames can be > 100 MB)
				progress.frame.reset();
				if (std::chrono::steady_clock::now() - lastPreview > std::chrono::seconds(2))
				{
					progress.frame = std::make_shared<std::vector<unsigned short>>(std::move(buffer));
					progress.frame_w = w;
					progress.frame_h = h;
					lastPreview = std::chrono::steady_clock::now();
					buffer = {};
				}
				PostProgress(progress);
				progress.frame.reset();
			}
		}

		result.outcome = Outcome::Finished;
		result.frames_saved = savedThisRun;
		result.message = "Finished: " + std::to_string(progress.frames_done) + " frames in " + m_RunDir;
		Log(result.message);
	}
}
