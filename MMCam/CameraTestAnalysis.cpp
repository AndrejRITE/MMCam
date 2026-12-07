#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "CameraTestAnalysis.h"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using nlohmann::json;

namespace CameraTestAnalysis
{
	namespace
	{
		/* ------------------------------------------------------------------ */
		/* Small helpers                                                       */
		/* ------------------------------------------------------------------ */

		auto Finite(double v) -> bool { return std::isfinite(v); }

		auto U8Path(const std::string& s) -> fs::path { return fs::path(std::u8string(s.begin(), s.end())); }

		auto PathU8(const fs::path& p) -> std::string
		{
			const auto u = p.u8string();
			return std::string(u.begin(), u.end());
		}

		// Number with `digits` decimals, trailing zeros removed ("12.5", "3", "-0.04")
		auto Num(double v, int digits = 2) -> std::string
		{
			if (!Finite(v)) return "";
			std::ostringstream os;
			os.imbue(std::locale::classic());
			os << std::fixed << std::setprecision(digits) << v;
			auto s = os.str();
			if (s.find('.') != std::string::npos)
			{
				while (!s.empty() && s.back() == '0') s.pop_back();
				if (!s.empty() && s.back() == '.') s.pop_back();
			}
			if (s == "-0") s = "0";
			return s;
		}

		// Significant digits, for values spanning decades (dark current 0.0012 ADU/s)
		auto Sig(double v, int sig = 3) -> std::string
		{
			if (!Finite(v)) return "";
			if (v == 0.0) return "0";
			const int mag = static_cast<int>(std::floor(std::log10(std::abs(v))));
			const int digits = std::clamp(sig - 1 - mag, 0, 9);
			return Num(v, digits);
		}

		auto Html(const std::string& s) -> std::string
		{
			std::string out;
			out.reserve(s.size());
			for (const char c : s)
			{
				switch (c)
				{
				case '&': out += "&amp;"; break;
				case '<': out += "&lt;"; break;
				case '>': out += "&gt;"; break;
				case '"': out += "&quot;"; break;
				default: out += c;
				}
			}
			return out;
		}

		auto Csv(const std::string& s) -> std::string
		{
			if (s.find_first_of(",\"\n") == std::string::npos) return s;
			std::string out = "\"";
			for (const char c : s) { if (c == '"') out += '"'; out += c; }
			return out + "\"";
		}

		auto SplitCsv(const std::string& line) -> std::vector<std::string>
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

		auto ParseD(const std::string& s) -> std::optional<double>
		{
			if (s.empty()) return std::nullopt;
			double v{};
			const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
			if (r.ec != std::errc()) return std::nullopt;
			return v;
		}

		auto ParseI(const std::string& s) -> std::optional<int>
		{
			const auto d = ParseD(s);
			if (!d) return std::nullopt;
			return static_cast<int>(std::lround(*d));
		}

		// "2026-12-03T14:04:12.977" -> seconds since epoch (no time zone; only differences are used)
		auto IsoSeconds(const std::string& s) -> double
		{
			int Y{}, M{}, D{}, h{}, m{};
			double sec{};
			if (std::sscanf(s.c_str(), "%d-%d-%dT%d:%d:%lf", &Y, &M, &D, &h, &m, &sec) != 6)
				return NaN;
			using namespace std::chrono;
			const auto days = sys_days(year_month_day(year(Y), month(static_cast<unsigned>(M)), day(static_cast<unsigned>(D))));
			return static_cast<double>(days.time_since_epoch().count()) * 86400.0 + h * 3600.0 + m * 60.0 + sec;
		}

		auto JNum(double v) -> json { return Finite(v) ? json(v) : json(nullptr); }

		template <class T>
		auto JOpt(const std::optional<T>& v) -> json { return v ? json(*v) : json(nullptr); }

		auto LoadTiff16(const fs::path& path) -> cv::Mat
		{
			// imread cannot open non-ASCII paths on Windows: read the bytes ourselves
			std::ifstream in(path, std::ios::binary);
			if (!in) return {};
			std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			if (bytes.empty()) return {};
			cv::Mat img = cv::imdecode(bytes, cv::IMREAD_UNCHANGED);
			if (img.empty() || img.channels() != 1) return {};
			if (img.depth() != CV_16U)
				img.convertTo(img, CV_16U);
			return img;
		}

		/* ------------------------------------------------------------------ */
		/* Robust statistics                                                   */
		/* ------------------------------------------------------------------ */

		struct Stats { double mean{ NaN }, std{ NaN }; };

		// Every k-th pixel so that about `maxSamples` values remain
		auto Sample(const cv::Mat& m32f, size_t maxSamples = 2'000'000) -> std::vector<float>
		{
			const size_t total = m32f.total();
			const size_t stride = std::max<size_t>(1, total / maxSamples);
			std::vector<float> out;
			out.reserve(total / stride + 1);
			for (int r = 0; r < m32f.rows; ++r)
			{
				const float* p = m32f.ptr<float>(r);
				const size_t base = static_cast<size_t>(r) * m32f.cols;
				size_t first = (stride - base % stride) % stride;
				for (size_t c = first; c < static_cast<size_t>(m32f.cols); c += stride)
					out.push_back(p[c]);
			}
			return out;
		}

		// Mean and std with iterative 5-sigma clipping (hot pixels, cosmic rays)
		auto Clipped(const std::vector<float>& v, double k = 5.0) -> Stats
		{
			if (v.size() < 2) return {};
			double lo = -std::numeric_limits<double>::infinity(), hi = std::numeric_limits<double>::infinity();
			Stats s{};
			for (int iter = 0; iter < 5; ++iter)
			{
				double sum = 0, sum2 = 0;
				size_t n = 0;
				for (const float x : v)
				{
					if (x < lo || x > hi) continue;
					sum += x; sum2 += static_cast<double>(x) * x; ++n;
				}
				if (n < 2) break;
				const double mean = sum / n;
				const double var = std::max(0.0, (sum2 - n * mean * mean) / (n - 1));
				const double sd = std::sqrt(var);
				const bool converged = Finite(s.std) && std::abs(sd - s.std) <= 1e-4 * std::max(1e-9, sd);
				s = { mean, sd };
				if (converged || sd == 0.0) break;
				lo = mean - k * sd; hi = mean + k * sd;
			}
			return s;
		}

		auto Median(std::vector<float> v) -> double
		{
			if (v.empty()) return NaN;
			const auto mid = v.begin() + v.size() / 2;
			std::nth_element(v.begin(), mid, v.end());
			return *mid;
		}

		auto Median(std::vector<double> v) -> double
		{
			v.erase(std::remove_if(v.begin(), v.end(), [](double x) { return !Finite(x); }), v.end());
			if (v.empty()) return NaN;
			const auto mid = v.begin() + v.size() / 2;
			std::nth_element(v.begin(), mid, v.end());
			return *mid;
		}

		auto MatToVector(const cv::Mat& m) -> std::vector<float>
		{
			cv::Mat c = m.isContinuous() ? m : m.clone();
			return std::vector<float>(c.ptr<float>(), c.ptr<float>() + c.total());
		}

		struct Fit { double slope{ NaN }, intercept{ NaN }, r2{ NaN }; };

		auto LinearFit(const std::vector<std::pair<double, double>>& pts) -> Fit
		{
			if (pts.size() < 2) return {};
			double sx = 0, sy = 0, sxx = 0, sxy = 0;
			for (const auto& [x, y] : pts) { sx += x; sy += y; sxx += x * x; sxy += x * y; }
			const double n = static_cast<double>(pts.size());
			const double den = n * sxx - sx * sx;
			if (std::abs(den) < 1e-300) return {};
			Fit f{};
			f.slope = (n * sxy - sx * sy) / den;
			f.intercept = (sy - f.slope * sx) / n;
			const double my = sy / n;
			double ssTot = 0, ssRes = 0;
			for (const auto& [x, y] : pts)
			{
				ssTot += (y - my) * (y - my);
				const double e = y - (f.intercept + f.slope * x);
				ssRes += e * e;
			}
			f.r2 = ssTot > 0 ? 1.0 - ssRes / ssTot : NaN;
			return f;
		}

		auto Base64(const std::vector<unsigned char>& data) -> std::string
		{
			static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
			std::string out;
			out.reserve((data.size() + 2) / 3 * 4);
			size_t i = 0;
			for (; i + 2 < data.size(); i += 3)
			{
				const unsigned v = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];
				out += t[(v >> 18) & 63]; out += t[(v >> 12) & 63]; out += t[(v >> 6) & 63]; out += t[v & 63];
			}
			if (i < data.size())
			{
				unsigned v = data[i] << 16;
				if (i + 1 < data.size()) v |= data[i + 1] << 8;
				out += t[(v >> 18) & 63]; out += t[(v >> 12) & 63];
				out += i + 1 < data.size() ? t[(v >> 6) & 63] : '=';
				out += '=';
			}
			return out;
		}

		/* ------------------------------------------------------------------ */
		/* Manifest                                                            */
		/* ------------------------------------------------------------------ */

		struct FrameRow
		{
			int seq{}, point{}, frame{};
			std::string file{};
			double exposure_ms{};
			std::optional<double> temperature_set_c{};
			std::optional<int> gain{}, read_mode{}, repeat{};
			std::string start_time{};
			double t{ NaN };             // seconds, from start_time
			double temp_start{ NaN }, temp_end{ NaN };
			double mean{ NaN };
		};

		auto LoadManifest(const fs::path& path, std::vector<FrameRow>& rows, std::string& error) -> bool
		{
			std::ifstream in(path);
			if (!in) { error = "manifest.csv not found."; return false; }

			std::string line;
			if (!std::getline(in, line)) { error = "manifest.csv is empty."; return false; }
			const auto header = SplitCsv(line);
			std::map<std::string, size_t> col;
			for (size_t i = 0; i < header.size(); ++i) col[header[i]] = i;

			for (const char* required : { "point", "frame", "file", "exposure_ms" })
				if (!col.count(required)) { error = std::string("manifest.csv has no \"") + required + "\" column."; return false; }

			auto cell = [&](const std::vector<std::string>& c, const char* name) -> std::string
				{
					const auto it = col.find(name);
					return it != col.end() && it->second < c.size() ? c[it->second] : std::string();
				};

			while (std::getline(in, line))
			{
				if (line.empty() || line == "\r") continue;
				const auto c = SplitCsv(line);
				FrameRow r{};
				r.seq = ParseI(cell(c, "seq")).value_or(0);
				r.point = ParseI(cell(c, "point")).value_or(0);
				r.frame = ParseI(cell(c, "frame")).value_or(0);
				r.file = cell(c, "file");
				r.exposure_ms = ParseD(cell(c, "exposure_ms")).value_or(NaN);
				r.temperature_set_c = ParseD(cell(c, "temperature_set_c"));
				r.gain = ParseI(cell(c, "gain"));
				r.read_mode = ParseI(cell(c, "read_mode"));
				r.repeat = ParseI(cell(c, "repeat"));
				r.start_time = cell(c, "start_time");
				r.t = IsoSeconds(r.start_time);
				r.temp_start = ParseD(cell(c, "sensor_temp_start_c")).value_or(NaN);
				r.temp_end = ParseD(cell(c, "sensor_temp_end_c")).value_or(NaN);
				r.mean = ParseD(cell(c, "mean")).value_or(NaN);
				if (r.point > 0 && !r.file.empty() && Finite(r.exposure_ms))
					rows.push_back(std::move(r));
			}
			if (rows.empty()) { error = "manifest.csv lists no frames."; return false; }
			return true;
		}

		/* ------------------------------------------------------------------ */
		/* Limits                                                              */
		/* ------------------------------------------------------------------ */

		auto Lower(std::string s) -> std::string
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return s;
		}

		// A limit is a number, or an object keyed by gain / temperature (+ "default")
		auto Lookup(const json& model, const char* key, std::optional<double> selector) -> std::optional<double>
		{
			if (model.is_null() || !model.contains(key)) return std::nullopt;
			const auto& v = model.at(key);
			if (v.is_number()) return v.get<double>();
			if (!v.is_object()) return std::nullopt;
			if (selector)
			{
				for (auto it = v.begin(); it != v.end(); ++it)
				{
					const auto k = ParseD(it.key());
					if (k && std::abs(*k - *selector) < 0.51 && it.value().is_number())
						return it.value().get<double>();
				}
			}
			if (v.contains("default") && v.at("default").is_number())
				return v.at("default").get<double>();
			return std::nullopt;
		}

		auto FindModel(const std::string& limitsPath, const std::string& model, const std::string& serial,
			json& found, std::string& source, std::vector<std::string>& warnings) -> void
		{
			found = nullptr;
			std::error_code ec;
			if (limitsPath.empty() || !fs::exists(U8Path(limitsPath), ec))
			{
				source = "No limits file (" + limitsPath + "), so there is no pass/fail.";
				return;
			}

			json j;
			try
			{
				std::ifstream in(U8Path(limitsPath));
				in >> j;
			}
			catch (const std::exception& e)
			{
				warnings.push_back("The limits file could not be read: " + std::string(e.what()));
				source = "The limits file could not be read, so there is no pass/fail.";
				return;
			}

			const auto lowerModel = Lower(model);
			if (j.contains("models") && j.at("models").is_array())
			{
				for (const auto& m : j.at("models"))
				{
					std::vector<std::string> matches;
					if (m.contains("match"))
					{
						if (m.at("match").is_string()) matches.push_back(m.at("match").get<std::string>());
						else if (m.at("match").is_array())
							for (const auto& s : m.at("match")) if (s.is_string()) matches.push_back(s.get<std::string>());
					}
					for (const auto& s : matches)
					{
						if (s.empty()) continue;
						if ((!lowerModel.empty() && lowerModel.find(Lower(s)) != std::string::npos) || s == serial)
						{
							found = m;
							source = "\"" + m.value("name", s) + "\" in " + limitsPath;
							return;
						}
					}
				}
			}
			source = "No entry for this camera in " + limitsPath + ", so there is no pass/fail.";
		}

		/* ------------------------------------------------------------------ */
		/* Charts (inline SVG)                                                 */
		/* ------------------------------------------------------------------ */

		const char* kSeriesVar[] = { "--s1", "--s2", "--s3", "--s4", "--s5", "--s6", "--s7", "--s8" };
		constexpr int kMaxSeries = 8;

		struct Series
		{
			std::string name{};
			std::vector<std::pair<double, double>> pts{};
			bool markers{ true };
			bool line{ true };
			bool dashed{ false };
			int slot{ 0 };               // categorical slot, follows the entity
			std::string unitX{}, unitY{};
		};

		struct Axis
		{
			double lo{}, hi{};
			bool log{};
			std::vector<double> ticks{};
		};

		auto NiceStep(double range, int target) -> double
		{
			const double raw = range / std::max(1, target);
			const double mag = std::pow(10.0, std::floor(std::log10(raw)));
			const double f = raw / mag;
			const double nice = f < 1.5 ? 1 : f < 3 ? 2 : f < 7 ? 5 : 10;
			return nice * mag;
		}

		auto MakeAxis(double lo, double hi, bool log, bool includeZero) -> Axis
		{
			Axis a{};
			a.log = log;
			if (log)
			{
				lo = std::max(lo, 1e-12);
				hi = std::max(hi, lo * 1.0001);
				double dLo = std::floor(std::log10(lo)), dHi = std::ceil(std::log10(hi));
				if (dHi - dLo < 1) dHi = dLo + 1;
				a.lo = std::pow(10.0, dLo); a.hi = std::pow(10.0, dHi);
				const bool fine = dHi - dLo <= 2;
				for (double d = dLo; d <= dHi + 1e-9; ++d)
				{
					const double base = std::pow(10.0, d);
					a.ticks.push_back(base);
					if (fine && d < dHi) { a.ticks.push_back(2 * base); a.ticks.push_back(5 * base); }
				}
				std::sort(a.ticks.begin(), a.ticks.end());
				return a;
			}
			if (includeZero) { lo = std::min(lo, 0.0); hi = std::max(hi, 0.0); }
			if (hi - lo < 1e-12) { lo -= 1; hi += 1; }
			const double step = NiceStep(hi - lo, 5);
			a.lo = std::floor(lo / step) * step;
			a.hi = std::ceil(hi / step) * step;
			for (double v = a.lo; v <= a.hi + step * 1e-6; v += step)
				a.ticks.push_back(std::abs(v) < step * 1e-9 ? 0.0 : v);
			return a;
		}

		auto TickLabel(double v, const Axis& a) -> std::string
		{
			if (a.log)
			{
				if (v >= 1e5 || v < 1e-3)
				{
					std::ostringstream os;
					os.imbue(std::locale::classic());
					os << std::setprecision(0) << std::scientific << v;
					return os.str();
				}
				return Sig(v, 2);
			}
			const double step = a.ticks.size() > 1 ? a.ticks[1] - a.ticks[0] : 1.0;
			const int digits = std::clamp(static_cast<int>(-std::floor(std::log10(step))), 0, 6);
			return Num(v, digits);
		}

		auto Chart(const std::string& title, const std::string& xLabel, const std::string& yLabel,
			std::vector<Series> series, bool logX, bool logY, bool yFromZero = false) -> std::string
		{
			// Drop empty series and points a log axis cannot show
			for (auto& s : series)
				s.pts.erase(std::remove_if(s.pts.begin(), s.pts.end(), [&](const auto& p)
					{
						return !Finite(p.first) || !Finite(p.second) || (logX && p.first <= 0) || (logY && p.second <= 0);
					}), s.pts.end());
			series.erase(std::remove_if(series.begin(), series.end(), [](const Series& s) { return s.pts.empty(); }), series.end());
			if (series.empty()) return {};

			double xLo = std::numeric_limits<double>::infinity(), xHi = -xLo, yLo = xLo, yHi = -xLo;
			for (const auto& s : series)
				for (const auto& [x, y] : s.pts)
				{
					xLo = std::min(xLo, x); xHi = std::max(xHi, x);
					yLo = std::min(yLo, y); yHi = std::max(yHi, y);
				}
			const auto ax = MakeAxis(xLo, xHi, logX, false);
			const auto ay = MakeAxis(yLo, yHi, logY, yFromZero);

			// Legend only for two or more series (a single series is named by the title)
			const int legendSeries = static_cast<int>(std::count_if(series.begin(), series.end(), [](const Series& s) { return !s.name.empty() && s.markers; }));
			const bool legend = legendSeries >= 2;

			const double W = 680, H = 330, L = 64, R = 16, T = 12, B = 46;
			const double pw = W - L - R, ph = H - T - B;
			auto mx = [&](double x)
				{
					const double f = ax.log ? (std::log10(x) - std::log10(ax.lo)) / (std::log10(ax.hi) - std::log10(ax.lo)) : (x - ax.lo) / (ax.hi - ax.lo);
					return L + f * pw;
				};
			auto my = [&](double y)
				{
					const double f = ay.log ? (std::log10(y) - std::log10(ay.lo)) / (std::log10(ay.hi) - std::log10(ay.lo)) : (y - ay.lo) / (ay.hi - ay.lo);
					return T + ph - f * ph;
				};

			std::ostringstream o;
			o.imbue(std::locale::classic());
			o << std::fixed << std::setprecision(1);
			o << "<figure class=\"chart\"><figcaption>" << Html(title) << "</figcaption>";
			if (legend)
			{
				o << "<div class=\"legend\">";
				for (const auto& s : series)
				{
					if (s.name.empty() || !s.markers) continue;
					o << "<span><i style=\"background:var(" << kSeriesVar[s.slot % kMaxSeries] << ")\"></i>" << Html(s.name) << "</span>";
				}
				o << "</div>";
			}
			o << "<svg viewBox=\"0 0 " << W << ' ' << H << "\" role=\"img\" aria-label=\"" << Html(title) << "\">";

			// grid + ticks
			for (const double t : ax.ticks)
			{
				const double x = mx(t);
				o << "<line class=\"grid\" x1=\"" << x << "\" y1=\"" << T << "\" x2=\"" << x << "\" y2=\"" << T + ph << "\"/>";
				o << "<text class=\"tick\" x=\"" << x << "\" y=\"" << T + ph + 16 << "\" text-anchor=\"middle\">" << Html(TickLabel(t, ax)) << "</text>";
			}
			for (const double t : ay.ticks)
			{
				const double y = my(t);
				o << "<line class=\"grid\" x1=\"" << L << "\" y1=\"" << y << "\" x2=\"" << L + pw << "\" y2=\"" << y << "\"/>";
				o << "<text class=\"tick\" x=\"" << L - 6 << "\" y=\"" << y + 4 << "\" text-anchor=\"end\">" << Html(TickLabel(t, ay)) << "</text>";
			}
			o << "<line class=\"axis\" x1=\"" << L << "\" y1=\"" << T + ph << "\" x2=\"" << L + pw << "\" y2=\"" << T + ph << "\"/>";
			o << "<text class=\"label\" x=\"" << L + pw / 2 << "\" y=\"" << H - 8 << "\" text-anchor=\"middle\">" << Html(xLabel) << "</text>";
			o << "<text class=\"label\" transform=\"translate(14 " << T + ph / 2 << ") rotate(-90)\" text-anchor=\"middle\">" << Html(yLabel) << "</text>";

			// lines first, then markers on top
			for (const auto& s : series)
			{
				if (!s.line || s.pts.size() < 2) continue;
				auto pts = s.pts;
				std::sort(pts.begin(), pts.end());
				o << "<polyline class=\"series" << (s.dashed ? " dashed" : "") << "\" style=\"stroke:var(" << kSeriesVar[s.slot % kMaxSeries] << ")\" points=\"";
				for (const auto& [x, y] : pts) o << mx(x) << ',' << my(y) << ' ';
				o << "\"/>";
			}
			for (const auto& s : series)
			{
				if (!s.markers) continue;
				for (const auto& [x, y] : s.pts)
				{
					o << "<g class=\"pt\"><circle class=\"hit\" cx=\"" << mx(x) << "\" cy=\"" << my(y) << "\" r=\"9\"/>"
						<< "<circle class=\"mark\" style=\"fill:var(" << kSeriesVar[s.slot % kMaxSeries] << ")\" cx=\"" << mx(x) << "\" cy=\"" << my(y) << "\" r=\"4\"/>"
						<< "<title>" << Html((s.name.empty() ? std::string() : s.name + "\n") + xLabel + ": " + Sig(x, 4) + "\n" + yLabel + ": " + Sig(y, 4)) << "</title></g>";
				}
			}
			o << "</svg></figure>";
			return o.str();
		}

		/* ------------------------------------------------------------------ */
		/* Per-point work                                                      */
		/* ------------------------------------------------------------------ */

		struct PointExtras
		{
			std::vector<cv::Point> hot{};
			std::vector<float> hotValues{};
		};

		struct Preview
		{
			size_t point{ SIZE_MAX };
			double exposure_ms{ -1 };
			std::string png_base64{};
			std::vector<std::pair<double, double>> histogram{}; // (ADU, count)
			long long below{}, above{};
			double lo{}, hi{};
		};

		auto ReadModeName(const json& runInfo, int index) -> std::string
		{
			if (runInfo.contains("read_modes") && runInfo.at("read_modes").is_array())
			{
				const auto& rm = runInfo.at("read_modes");
				if (index >= 0 && index < static_cast<int>(rm.size()) && rm.at(index).is_string())
					return rm.at(index).get<std::string>();
			}
			return std::to_string(index);
		}

		auto VerdictText(Verdict v) -> std::string
		{
			switch (v)
			{
			case Verdict::Pass: return "PASS";
			case Verdict::Fail: return "FAIL";
			default: return "NOT EVALUATED";
			}
		}
	}

	/* ====================================================================== */

	auto Analyze(const std::string& runDir, const Options& options, const LogFn& logFn,
		const std::atomic<bool>* cancel, Report& report, std::string& error) -> bool
	{
		auto log = [&](const std::string& s) { if (logFn) logFn(s); };
		auto cancelled = [&]() { return cancel && cancel->load(); };

		report = Report{};
		report.run_dir = runDir;
		const fs::path dir = U8Path(runDir);

		// Run information
		auto readJson = [&](const char* name) -> json
			{
				try
				{
					std::ifstream in(dir / name);
					if (!in) return json::object();
					json j; in >> j; return j;
				}
				catch (...) { report.warnings.push_back(std::string(name) + " could not be read."); return json::object(); }
			};
		report.run_info = readJson("run_info.json");
		report.plan = readJson("plan.json");
		report.camera_model = report.run_info.value("camera_description", std::string());
		report.camera_serial = report.run_info.value("camera_serial", std::string());

		std::vector<FrameRow> rows;
		if (!LoadManifest(dir / "manifest.csv", rows, error))
			return false;
		report.frames_in_manifest = rows.size();

		// Limits for this camera model (also decide the hot pixel threshold)
		json model;
		FindModel(options.limits_path, report.camera_model, report.camera_serial, model, report.limits_source, report.warnings);
		const double hotSigma = Lookup(model, "hot_pixel_sigma", std::nullopt).value_or(options.hot_pixel_sigma);

		// Group frames by point
		std::map<int, std::vector<FrameRow>> byPoint;
		for (auto& r : rows) byPoint[r.point].push_back(r);
		for (auto& [p, frames] : byPoint)
			std::sort(frames.begin(), frames.end(), [](const FrameRow& a, const FrameRow& b) { return a.frame < b.frame; });

		{
			std::vector<double> times;
			for (const auto& r : rows) if (!r.start_time.empty()) times.push_back(r.t);
			auto first = std::min_element(rows.begin(), rows.end(), [](const FrameRow& a, const FrameRow& b) { return a.seq < b.seq; });
			auto last = std::max_element(rows.begin(), rows.end(), [](const FrameRow& a, const FrameRow& b) { return a.seq < b.seq; });
			report.first_frame_time = first->start_time;
			report.last_frame_time = last->start_time;
		}

		std::vector<PointExtras> extras;
		Preview preview{};
		size_t pointNo = 0;

		for (const auto& [pointId, frames] : byPoint)
		{
			if (cancelled()) { error = "Analysis cancelled."; return false; }
			++pointNo;

			const auto& f0 = frames.front();
			PointResult pr{};
			pr.point = pointId;
			pr.exposure_ms = f0.exposure_ms;
			pr.temperature_set_c = f0.temperature_set_c;
			pr.gain = f0.gain;
			pr.read_mode = f0.read_mode;
			pr.repeat = f0.repeat;

			log("Point " + std::to_string(pointNo) + "/" + std::to_string(byPoint.size()) + ": exposure " + Num(pr.exposure_ms, 3) +
				" ms, " + std::to_string(frames.size()) + " frame(s)");

			cv::Mat sum, prev, minF, maxF;
			bool havePrev = false;
			std::vector<double> pairNoise, pairRow, pairCol, frameMeans, temps;

			for (const auto& fr : frames)
			{
				if (cancelled()) { error = "Analysis cancelled."; return false; }

				cv::Mat img = LoadTiff16(dir / U8Path(fr.file));
				if (img.empty())
				{
					report.warnings.push_back("Missing or unreadable frame: " + fr.file);
					continue;
				}
				if (!sum.empty() && (img.cols != sum.cols || img.rows != sum.rows))
				{
					report.warnings.push_back("Frame size differs within point " + std::to_string(pointId) + ": " + fr.file);
					continue;
				}

				cv::Mat f;
				img.convertTo(f, CV_32F);
				if (sum.empty()) { sum = f.clone(); minF = f.clone(); maxF = f.clone(); }
				else { sum += f; cv::min(minF, f, minF); cv::max(maxF, f, maxF); }
				frameMeans.push_back(cv::mean(img)[0]);
				if (Finite(fr.temp_start)) temps.push_back(fr.temp_start);
				if (Finite(fr.temp_end)) temps.push_back(fr.temp_end);
				++pr.frames;
				++report.frames_used;

				// Temporal noise from non-overlapping pairs (fixed pattern cancels out)
				if (!havePrev) { prev = f; havePrev = true; continue; }
				havePrev = false;

				cv::Mat d = f - prev;
				const auto s = Clipped(Sample(d));
				if (!Finite(s.std)) continue;
				pairNoise.push_back(s.std / std::sqrt(2.0));

				cv::Mat rowMeans, colMeans;
				cv::reduce(d, rowMeans, 1, cv::REDUCE_AVG, CV_32F);
				cv::reduce(d, colMeans, 0, cv::REDUCE_AVG, CV_32F);
				const auto sr = Clipped(MatToVector(rowMeans));
				const auto sc = Clipped(MatToVector(colMeans));
				const double white = s.std * s.std;
				if (Finite(sr.std)) pairRow.push_back(std::sqrt(std::max(0.0, sr.std * sr.std - white / d.cols) / 2.0));
				if (Finite(sc.std)) pairCol.push_back(std::sqrt(std::max(0.0, sc.std * sc.std - white / d.rows) / 2.0));
			}

			extras.emplace_back();
			if (pr.frames == 0)
			{
				report.points.push_back(pr);
				continue;
			}

			pr.width = sum.cols;
			pr.height = sum.rows;
			pr.temporal_noise_adu = Median(pairNoise);
			pr.temporal_row_noise_adu = Median(pairRow);
			pr.temporal_col_noise_adu = Median(pairCol);
			if (!temps.empty())
			{
				double t = 0; for (const double v : temps) t += v;
				pr.sensor_temp_c = t / temps.size();
			}
			if (frameMeans.size() > 1)
			{
				const auto [mn, mx] = std::minmax_element(frameMeans.begin(), frameMeans.end());
				pr.frame_mean_drift_adu = *mx - *mn;
			}

			// Mean frame
			cv::Mat mean = sum / static_cast<double>(pr.frames);
			pr.mean_adu = cv::mean(mean)[0];
			// Clipped mean rather than median: the median of integer data is quantised,
			// which hides small dark signals at short exposures.
			const auto spatial = Clipped(Sample(mean));
			pr.offset_adu = spatial.mean;
			pr.spatial_sigma_adu = spatial.std;

			const double temporalOfMean = Finite(pr.temporal_noise_adu) ? pr.temporal_noise_adu * pr.temporal_noise_adu / pr.frames : 0.0;
			if (Finite(spatial.std))
				pr.dsnu_adu = std::sqrt(std::max(0.0, spatial.std * spatial.std - temporalOfMean));

			{
				cv::Mat rowMeans, colMeans;
				cv::reduce(mean, rowMeans, 1, cv::REDUCE_AVG, CV_32F);
				cv::reduce(mean, colMeans, 0, cv::REDUCE_AVG, CV_32F);
				const auto sr = Clipped(MatToVector(rowMeans));
				const auto sc = Clipped(MatToVector(colMeans));
				const double pix = Finite(spatial.std) ? spatial.std * spatial.std : 0.0;
				if (Finite(sr.std)) pr.row_fpn_adu = std::sqrt(std::max(0.0, sr.std * sr.std - pix / mean.cols));
				if (Finite(sc.std)) pr.col_fpn_adu = std::sqrt(std::max(0.0, sc.std * sc.std - pix / mean.rows));
			}

			// Hot / cold pixels: high (low) in EVERY frame of the point, i.e. the per-pixel
			// minimum (maximum) over the frames is above (below) its own distribution by
			// k sigma. A noisy pixel (random telegraph noise, cosmic ray) that is high in
			// only some frames is not counted. With one frame this is the frame itself.
			const auto minStats = Clipped(Sample(minF));
			const auto maxStats = Clipped(Sample(maxF));
			if (Finite(minStats.std) && Finite(maxStats.std))
			{
				pr.hot_threshold_adu = minStats.mean + hotSigma * std::max(minStats.std, 0.5);
				pr.cold_threshold_adu = maxStats.mean - hotSigma * std::max(maxStats.std, 0.5);
				cv::Mat hotMask = minF > pr.hot_threshold_adu;
				cv::Mat coldMask = maxF < pr.cold_threshold_adu;
				pr.hot_pixels = cv::countNonZero(hotMask);
				pr.cold_pixels = cv::countNonZero(coldMask);

				if (pr.hot_pixels > 0)
				{
					auto& ex = extras.back();
					cv::findNonZero(hotMask, ex.hot);
					// keep the hottest ones if there are very many
					constexpr size_t kMaxHot = 50'000;
					for (const auto& p : ex.hot) ex.hotValues.push_back(mean.at<float>(p));
					if (ex.hot.size() > kMaxHot)
					{
						std::vector<size_t> idx(ex.hot.size());
						for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
						std::partial_sort(idx.begin(), idx.begin() + kMaxHot, idx.end(), [&](size_t a, size_t b) { return ex.hotValues[a] > ex.hotValues[b]; });
						std::vector<cv::Point> h; std::vector<float> v;
						for (size_t i = 0; i < kMaxHot; ++i) { h.push_back(ex.hot[idx[i]]); v.push_back(ex.hotValues[idx[i]]); }
						ex.hot.swap(h); ex.hotValues.swap(v);
					}
				}
			}

			// Picture and histogram of the longest exposure (first one if several)
			if (pr.exposure_ms > preview.exposure_ms && Finite(spatial.std))
			{
				preview = Preview{};
				preview.point = report.points.size();
				preview.exposure_ms = pr.exposure_ms;

				const double sigma = std::max(spatial.std, 0.5);
				const double lo = pr.offset_adu - 4 * sigma, hi = pr.offset_adu + 10 * sigma;
				cv::Mat small;
				const double scale = std::min(1.0, 900.0 / mean.cols);
				cv::resize(mean, small, cv::Size(), scale, scale, cv::INTER_AREA);
				cv::Mat img8;
				small.convertTo(img8, CV_8U, 255.0 / (hi - lo), -lo * 255.0 / (hi - lo));
				std::vector<unsigned char> png;
				if (cv::imencode(".png", img8, png)) preview.png_base64 = Base64(png);

				preview.lo = pr.offset_adu - 8 * sigma;
				preview.hi = pr.offset_adu + 40 * sigma;
				constexpr int bins = 160;
				std::vector<long long> counts(bins, 0);
				const double bw = (preview.hi - preview.lo) / bins;
				for (int r = 0; r < mean.rows; ++r)
				{
					const float* p = mean.ptr<float>(r);
					for (int c = 0; c < mean.cols; ++c)
					{
						const double v = p[c];
						if (v < preview.lo) ++preview.below;
						else if (v >= preview.hi) ++preview.above;
						else ++counts[std::min(bins - 1, static_cast<int>((v - preview.lo) / bw))];
					}
				}
				for (int i = 0; i < bins; ++i)
					if (counts[i] > 0) preview.histogram.push_back({ preview.lo + (i + 0.5) * bw, static_cast<double>(counts[i]) });
			}

			report.points.push_back(pr);
		}

		if (report.frames_used == 0)
		{
			error = "None of the frames listed in manifest.csv could be read.";
			return false;
		}

		/* ---------------- Conditions ---------------- */
		{
			std::map<std::string, size_t> index;
			for (size_t i = 0; i < report.points.size(); ++i)
			{
				const auto& p = report.points[i];
				if (p.frames == 0) continue;
				std::ostringstream key;
				key << (p.temperature_set_c ? Num(*p.temperature_set_c, 2) : "-") << '|'
					<< (p.gain ? std::to_string(*p.gain) : "-") << '|' << (p.read_mode ? std::to_string(*p.read_mode) : "-");
				auto it = index.find(key.str());
				if (it == index.end())
				{
					ConditionResult c{};
					c.temperature_set_c = p.temperature_set_c;
					c.gain = p.gain;
					c.read_mode = p.read_mode;
					std::vector<std::string> parts;
					if (c.temperature_set_c) parts.push_back("T " + Num(*c.temperature_set_c, 1) + " \xC2\xB0" "C");
					if (c.gain) parts.push_back("gain " + std::to_string(*c.gain));
					if (c.read_mode) parts.push_back("read mode " + ReadModeName(report.run_info, *c.read_mode));
					for (size_t k = 0; k < parts.size(); ++k) c.name += (k ? ", " : "") + parts[k];
					if (c.name.empty()) c.name = "All frames";
					it = index.emplace(key.str(), report.conditions.size()).first;
					report.conditions.push_back(c);
				}
				report.conditions[it->second].points.push_back(i);
			}
		}

		for (auto& c : report.conditions)
		{
			std::sort(c.points.begin(), c.points.end(), [&](size_t a, size_t b) { return report.points[a].exposure_ms < report.points[b].exposure_ms; });
			const auto& pts = report.points;
			c.shortest_exposure_ms = pts[c.points.front()].exposure_ms;
			c.longest_exposure_ms = pts[c.points.back()].exposure_ms;

			std::vector<double> rn, off, dsnu, rowF, colF, rowT, colT;
			long long hot = -1, cold = -1;
			for (const auto i : c.points)
			{
				const auto& p = pts[i];
				if (p.exposure_ms == c.shortest_exposure_ms)
				{
					rn.push_back(p.temporal_noise_adu); off.push_back(p.offset_adu); dsnu.push_back(p.dsnu_adu);
					rowF.push_back(p.row_fpn_adu); colF.push_back(p.col_fpn_adu);
					rowT.push_back(p.temporal_row_noise_adu); colT.push_back(p.temporal_col_noise_adu);
				}
				if (p.exposure_ms == c.longest_exposure_ms && p.hot_pixels >= 0)
				{
					hot = std::max(hot, p.hot_pixels);
					cold = std::max(cold, p.cold_pixels);
				}
			}
			c.read_noise_adu = Median(rn);
			c.offset_adu = Median(off);
			c.dsnu_adu = Median(dsnu);
			c.row_fpn_adu = Median(rowF);
			c.col_fpn_adu = Median(colF);
			c.temporal_row_noise_adu = Median(rowT);
			c.temporal_col_noise_adu = Median(colT);
			c.hot_pixels = hot;
			c.cold_pixels = cold;

			// Dark current: offset vs exposure time
			std::vector<std::pair<double, double>> dark, ptc;
			std::set<double> exposures;
			for (const auto i : c.points)
			{
				const auto& p = pts[i];
				if (!Finite(p.offset_adu)) continue;
				dark.push_back({ p.exposure_ms / 1000.0, p.offset_adu });
				exposures.insert(p.exposure_ms);
				if (Finite(p.temporal_noise_adu)) ptc.push_back({ p.offset_adu, p.temporal_noise_adu * p.temporal_noise_adu });
			}
			if (exposures.size() >= 2)
			{
				const auto fit = LinearFit(dark);
				if (Finite(fit.slope))
				{
					c.has_dark_fit = true;
					c.dark_current_adu_s = fit.slope;
					c.dark_fit_intercept_adu = fit.intercept;
					c.dark_fit_r2 = fit.r2;
				}

				// Conversion gain from dark shot noise: var = var_read + signal / K
				if (ptc.size() >= 3)
				{
					double sLo = std::numeric_limits<double>::infinity(), sHi = -sLo;
					for (const auto& [s, v] : ptc) { sLo = std::min(sLo, s); sHi = std::max(sHi, s); }
					const auto f = LinearFit(ptc);
					if (sHi - sLo >= 50.0 && f.slope > 0 && f.r2 >= 0.9)
						c.conversion_gain_estimate = 1.0 / f.slope;
				}
			}

			c.e_per_adu = Lookup(model, "e_per_adu", c.gain ? std::optional<double>(*c.gain) : std::nullopt).value_or(NaN);
		}

		// Doubling temperature per (gain, read mode)
		{
			std::map<std::string, DoublingResult> groups;
			for (const auto& c : report.conditions)
			{
				if (!c.temperature_set_c || !c.has_dark_fit || !(c.dark_current_adu_s > 0)) continue;
				std::string name;
				if (c.gain) name += "gain " + std::to_string(*c.gain);
				if (c.read_mode) name += std::string(name.empty() ? "" : ", ") + "read mode " + ReadModeName(report.run_info, *c.read_mode);
				if (name.empty()) name = "All";
				auto& g = groups[name];
				g.name = name;
				g.points.push_back({ *c.temperature_set_c, c.dark_current_adu_s });
			}
			for (auto& [name, g] : groups)
			{
				std::set<double> temps;
				for (const auto& [t, dc] : g.points) temps.insert(t);
				if (temps.size() < 2) continue;
				std::vector<std::pair<double, double>> lp;
				for (const auto& [t, dc] : g.points) lp.push_back({ t, std::log(dc) });
				const auto fit = LinearFit(lp);
				if (fit.slope > 0) g.doubling_c = std::log(2.0) / fit.slope;
				std::sort(g.points.begin(), g.points.end());
				report.doubling.push_back(g);
			}
		}

		/* ---------------- Checks ---------------- */
		if (!model.is_null())
		{
			for (const auto& c : report.conditions)
			{
				const auto gainSel = c.gain ? std::optional<double>(*c.gain) : std::nullopt;
				const auto tempSel = c.temperature_set_c;
				auto add = [&](const char* key, std::optional<double> sel, const std::string& what, double value, const std::string& unit, bool isMax)
					{
						const auto lim = Lookup(model, key, sel);
						if (!lim || !Finite(value)) return;
						Check k{ what, c.name, unit, value, *lim, isMax, isMax ? value <= *lim : value >= *lim };
						report.checks.push_back(k);
					};
				const double K = c.e_per_adu;
				add("max_read_noise_adu", gainSel, "Read noise", c.read_noise_adu, "ADU", true);
				add("max_read_noise_e", gainSel, "Read noise", Finite(K) ? c.read_noise_adu * K : NaN, "e\xE2\x81\xBB", true);
				add("min_offset_adu", gainSel, "Offset", c.offset_adu, "ADU", false);
				add("max_offset_adu", gainSel, "Offset", c.offset_adu, "ADU", true);
				add("max_dsnu_adu", gainSel, "DSNU", c.dsnu_adu, "ADU", true);
				add("max_row_noise_adu", gainSel, "Row noise (temporal)", c.temporal_row_noise_adu, "ADU", true);
				add("max_column_noise_adu", gainSel, "Column noise (temporal)", c.temporal_col_noise_adu, "ADU", true);
				add("max_row_fpn_adu", gainSel, "Row pattern (FPN)", c.row_fpn_adu, "ADU", true);
				add("max_column_fpn_adu", gainSel, "Column pattern (FPN)", c.col_fpn_adu, "ADU", true);
				if (c.has_dark_fit)
				{
					add("max_dark_current_adu_s", tempSel, "Dark current", c.dark_current_adu_s, "ADU/s/px", true);
					add("max_dark_current_e_s", tempSel, "Dark current", Finite(K) ? c.dark_current_adu_s * K : NaN, "e\xE2\x81\xBB/s/px", true);
				}
				add("max_hot_pixels", tempSel, "Hot pixels", c.hot_pixels >= 0 ? static_cast<double>(c.hot_pixels) : NaN, "px", true);
				add("max_cold_pixels", tempSel, "Cold pixels", c.cold_pixels >= 0 ? static_cast<double>(c.cold_pixels) : NaN, "px", true);
			}
			if (report.checks.empty())
				report.verdict = Verdict::NotEvaluated;
			else
				report.verdict = std::all_of(report.checks.begin(), report.checks.end(), [](const Check& k) { return k.pass; }) ? Verdict::Pass : Verdict::Fail;
		}

		if (cancelled()) { error = "Analysis cancelled."; return false; }

		/* ---------------- Files ---------------- */
		std::error_code ec;
		const fs::path outDir = dir / "analysis";
		fs::create_directories(outDir, ec);

		auto opt = [](const auto& o) -> std::string { return o ? Num(static_cast<double>(*o), 3) : std::string(); };

		{
			std::ofstream os(outDir / "points.csv");
			os << "point,exposure_ms,temperature_set_c,gain,read_mode,repeat,frames,width,height,sensor_temp_c,mean_adu,offset_adu,"
				"temporal_noise_adu,temporal_row_noise_adu,temporal_col_noise_adu,dsnu_adu,row_fpn_adu,col_fpn_adu,"
				"frame_mean_drift_adu,hot_pixels,cold_pixels,hot_threshold_adu,cold_threshold_adu\n";
			for (const auto& p : report.points)
			{
				os << p.point << ',' << Num(p.exposure_ms, 3) << ',' << opt(p.temperature_set_c) << ',' << opt(p.gain) << ','
					<< opt(p.read_mode) << ',' << opt(p.repeat) << ',' << p.frames << ',' << p.width << ',' << p.height << ','
					<< Num(p.sensor_temp_c, 2) << ',' << Num(p.mean_adu, 3) << ',' << Num(p.offset_adu, 3) << ','
					<< Num(p.temporal_noise_adu, 4) << ',' << Num(p.temporal_row_noise_adu, 4) << ',' << Num(p.temporal_col_noise_adu, 4) << ','
					<< Num(p.dsnu_adu, 4) << ',' << Num(p.row_fpn_adu, 4) << ',' << Num(p.col_fpn_adu, 4) << ','
					<< Num(p.frame_mean_drift_adu, 3) << ',' << (p.hot_pixels >= 0 ? std::to_string(p.hot_pixels) : "") << ','
					<< (p.cold_pixels >= 0 ? std::to_string(p.cold_pixels) : "") << ',' << Num(p.hot_threshold_adu, 2) << ','
					<< Num(p.cold_threshold_adu, 2) << '\n';
			}
		}
		{
			std::ofstream os(outDir / "conditions.csv");
			os << "condition,temperature_set_c,gain,read_mode,shortest_exposure_ms,longest_exposure_ms,read_noise_adu,offset_adu,dsnu_adu,"
				"temporal_row_noise_adu,temporal_col_noise_adu,row_fpn_adu,col_fpn_adu,dark_current_adu_s,dark_fit_intercept_adu,dark_fit_r2,"
				"hot_pixels,cold_pixels,conversion_gain_estimate_e_per_adu,e_per_adu\n";
			for (const auto& c : report.conditions)
			{
				os << Csv(c.name) << ',' << opt(c.temperature_set_c) << ',' << opt(c.gain) << ',' << opt(c.read_mode) << ','
					<< Num(c.shortest_exposure_ms, 3) << ',' << Num(c.longest_exposure_ms, 3) << ',' << Num(c.read_noise_adu, 4) << ','
					<< Num(c.offset_adu, 3) << ',' << Num(c.dsnu_adu, 4) << ',' << Num(c.temporal_row_noise_adu, 4) << ','
					<< Num(c.temporal_col_noise_adu, 4) << ',' << Num(c.row_fpn_adu, 4) << ',' << Num(c.col_fpn_adu, 4) << ','
					<< Sig(c.dark_current_adu_s, 5) << ',' << Num(c.dark_fit_intercept_adu, 3) << ',' << Num(c.dark_fit_r2, 5) << ','
					<< (c.hot_pixels >= 0 ? std::to_string(c.hot_pixels) : "") << ',' << (c.cold_pixels >= 0 ? std::to_string(c.cold_pixels) : "") << ','
					<< Sig(c.conversion_gain_estimate, 4) << ',' << Sig(c.e_per_adu, 4) << '\n';
			}
		}
		{
			std::ofstream os(outDir / "hot_pixels.csv");
			os << "condition,exposure_ms,x,y,value_adu\n";
			for (const auto& c : report.conditions)
			{
				const size_t i = c.points.back();
				const auto& ex = extras[i];
				for (size_t k = 0; k < ex.hot.size(); ++k)
					os << Csv(c.name) << ',' << Num(report.points[i].exposure_ms, 3) << ',' << ex.hot[k].x << ',' << ex.hot[k].y << ',' << Num(ex.hotValues[k], 1) << '\n';
			}
		}

		// analysis.json (for camera history / other tools)
		{
			json j;
			j["format"] = "MMCam camera test analysis";
			j["version"] = 1;
			j["camera_description"] = report.camera_model;
			j["camera_serial"] = report.camera_serial;
			j["run_started"] = report.run_info.value("started", std::string());
			j["first_frame"] = report.first_frame_time;
			j["last_frame"] = report.last_frame_time;
			j["frames_in_manifest"] = report.frames_in_manifest;
			j["frames_used"] = report.frames_used;
			j["hot_pixel_sigma"] = hotSigma;
			j["limits"] = report.limits_source;
			j["verdict"] = VerdictText(report.verdict);
			j["conditions"] = json::array();
			for (const auto& c : report.conditions)
			{
				j["conditions"].push_back({
					{ "name", c.name }, { "temperature_set_c", JOpt(c.temperature_set_c) }, { "gain", JOpt(c.gain) }, { "read_mode", JOpt(c.read_mode) },
					{ "shortest_exposure_ms", JNum(c.shortest_exposure_ms) }, { "longest_exposure_ms", JNum(c.longest_exposure_ms) },
					{ "read_noise_adu", JNum(c.read_noise_adu) }, { "offset_adu", JNum(c.offset_adu) }, { "dsnu_adu", JNum(c.dsnu_adu) },
					{ "temporal_row_noise_adu", JNum(c.temporal_row_noise_adu) }, { "temporal_col_noise_adu", JNum(c.temporal_col_noise_adu) },
					{ "row_fpn_adu", JNum(c.row_fpn_adu) }, { "col_fpn_adu", JNum(c.col_fpn_adu) },
					{ "dark_current_adu_s", JNum(c.dark_current_adu_s) }, { "dark_fit_r2", JNum(c.dark_fit_r2) },
					{ "hot_pixels", c.hot_pixels }, { "cold_pixels", c.cold_pixels },
					{ "conversion_gain_estimate_e_per_adu", JNum(c.conversion_gain_estimate) }, { "e_per_adu", JNum(c.e_per_adu) } });
			}
			j["doubling_temperature"] = json::array();
			for (const auto& d : report.doubling)
				j["doubling_temperature"].push_back({ { "name", d.name }, { "doubling_c", JNum(d.doubling_c) } });
			j["checks"] = json::array();
			for (const auto& k : report.checks)
				j["checks"].push_back({ { "what", k.what }, { "condition", k.condition }, { "unit", k.unit }, { "value", JNum(k.value) },
					{ "limit", JNum(k.limit) }, { "type", k.is_max ? "max" : "min" }, { "pass", k.pass } });
			j["points"] = json::array();
			for (const auto& p : report.points)
				j["points"].push_back({
					{ "point", p.point }, { "exposure_ms", p.exposure_ms }, { "temperature_set_c", JOpt(p.temperature_set_c) }, { "gain", JOpt(p.gain) },
					{ "read_mode", JOpt(p.read_mode) }, { "repeat", JOpt(p.repeat) }, { "frames", p.frames }, { "sensor_temp_c", JNum(p.sensor_temp_c) },
					{ "mean_adu", JNum(p.mean_adu) }, { "offset_adu", JNum(p.offset_adu) }, { "temporal_noise_adu", JNum(p.temporal_noise_adu) },
					{ "dsnu_adu", JNum(p.dsnu_adu) }, { "hot_pixels", p.hot_pixels }, { "cold_pixels", p.cold_pixels } });
			j["warnings"] = report.warnings;
			std::ofstream(outDir / "analysis.json") << j.dump(2) << '\n';
		}

		/* ---------------- HTML report ---------------- */
		std::ostringstream h;
		h.imbue(std::locale::classic());

		const std::string title = "Camera test report" + (report.camera_model.empty() ? std::string() : " \xE2\x80\x93 " + report.camera_model) +
			(report.camera_serial.empty() ? std::string() : " (" + report.camera_serial + ")");

		h << R"~~(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>)~~" << Html(title) << R"~~(</title>
<style>
.viz-root{color-scheme:light;--surface-1:#ffffff;--surface-2:#f6f6f6;--border:#e2e2e2;--text-primary:#191919;--text-secondary:#666666;
--grid:#ececec;--axis:#9c9c9c;--good:#0aac23;--good-text:#006c10;--critical:#dc3c3d;--neutral:#666666;
--s1:#257de0;--s2:#f47230;--s3:#00b894;--s4:#f2a600;--s5:#ee7fac;--s6:#008a17;--s7:#6a4ce2;--s8:#ec4647}
@media (prefers-color-scheme: dark){:root:where(:not([data-theme="light"])) .viz-root{color-scheme:dark;--surface-1:#191919;--surface-2:#222222;
--border:#383838;--text-primary:#efefef;--text-secondary:#9c9c9c;--grid:#2c2c2c;--axis:#666666;--good-text:#0aac23;--neutral:#9c9c9c;
--s1:#338ced;--s2:#e76624;--s3:#00a888;--s4:#d28e05;--s5:#e24d8b;--s6:#0aac23;--s7:#9887ef;--s8:#eb6263}}
body{margin:0;background:var(--surface-1);color:var(--text-primary);font:14px/1.45 "Segoe UI",system-ui,sans-serif}
.viz-root{background:var(--surface-1);color:var(--text-primary);max-width:1100px;margin:0 auto;padding:24px 28px 48px}
h1{font-size:22px;margin:0 0 4px}h2{font-size:17px;margin:32px 0 10px;padding-bottom:4px;border-bottom:1px solid var(--border)}
h3{font-size:14px;margin:18px 0 6px}
.muted{color:var(--text-secondary)}
.verdict{display:inline-flex;align-items:center;gap:8px;font-weight:600;padding:6px 12px;border-radius:6px;border:1px solid var(--border);margin:12px 0}
.verdict .dot{width:10px;height:10px;border-radius:50%}
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(190px,1fr));gap:10px;margin:12px 0}
.tile{border:1px solid var(--border);border-radius:8px;padding:10px 12px;background:var(--surface-2)}
.tile .v{font-size:22px;font-weight:600}.tile .k{color:var(--text-secondary);font-size:12px}
table{border-collapse:collapse;width:100%;font-size:12.5px;margin:6px 0 12px}
th,td{padding:4px 8px;border-bottom:1px solid var(--border);text-align:right;white-space:nowrap}
th{color:var(--text-secondary);font-weight:600;background:var(--surface-2)}
th:first-child,td:first-child{text-align:left}
td.l,th.l{text-align:left;white-space:normal}
.pass{color:var(--good-text);font-weight:600}.fail{color:var(--critical);font-weight:600}
.scroll{overflow-x:auto}
dl.info{display:grid;grid-template-columns:max-content 1fr;gap:2px 16px;margin:8px 0}dl.info dt{color:var(--text-secondary)}dl.info dd{margin:0}
.charts{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(480px,100%),1fr));gap:18px}
figure.chart{margin:0}figure.chart figcaption{font-weight:600;margin-bottom:4px}
.legend{display:flex;flex-wrap:wrap;gap:4px 14px;font-size:12px;color:var(--text-primary);margin-bottom:2px}
.legend i{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:5px;vertical-align:-1px}
svg{width:100%;height:auto;display:block}
svg .grid{stroke:var(--grid);stroke-width:1}svg .axis{stroke:var(--axis);stroke-width:1}
svg .tick{fill:var(--text-secondary);font-size:11px}svg .label{fill:var(--text-secondary);font-size:12px}
svg .series{fill:none;stroke-width:2;stroke-linejoin:round;stroke-linecap:round}svg .series.dashed{stroke-dasharray:5 4;stroke-width:1.5}
svg .mark{stroke:var(--surface-1);stroke-width:2}svg .hit{fill:transparent}svg .pt:hover .mark{stroke:var(--text-primary)}
.note{font-size:12.5px;color:var(--text-secondary)}
img.frame{max-width:100%;border:1px solid var(--border);border-radius:4px;image-rendering:pixelated}
ul.warn{font-size:12.5px}
@media print{.viz-root{max-width:none;padding:0}.charts{grid-template-columns:1fr 1fr}h2{break-after:avoid}figure,table{break-inside:avoid}}
</style></head><body><div class="viz-root">
)~~";

		h << "<h1>" << Html(title) << "</h1>";
		h << "<div class=\"muted\">Run folder: " << Html(runDir) << "</div>";

		// Verdict (icon + label, never color alone)
		{
			const char* color = report.verdict == Verdict::Pass ? "var(--good)" : report.verdict == Verdict::Fail ? "var(--critical)" : "var(--neutral)";
			const char* icon = report.verdict == Verdict::Pass ? "\xE2\x9C\x93" : report.verdict == Verdict::Fail ? "\xE2\x9C\x97" : "\xE2\x80\x93";
			size_t failed = std::count_if(report.checks.begin(), report.checks.end(), [](const Check& k) { return !k.pass; });
			h << "<div class=\"verdict\"><span class=\"dot\" style=\"background:" << color << "\"></span>" << icon << ' ' << VerdictText(report.verdict);
			if (!report.checks.empty())
				h << " <span class=\"muted\" style=\"font-weight:400\">(" << report.checks.size() - failed << " of " << report.checks.size() << " checks passed)</span>";
			h << "</div><div class=\"note\">Limits: " << Html(report.limits_source) << "</div>";
		}

		// Headline figures (from the first condition, or the best available)
		{
			auto firstFinite = [&](auto getter) -> std::pair<double, std::string>
				{
					for (const auto& c : report.conditions) { const double v = getter(c); if (Finite(v)) return { v, c.name }; }
					return { NaN, "" };
				};
			const auto rn = firstFinite([](const ConditionResult& c) { return c.read_noise_adu; });
			const auto dc = firstFinite([](const ConditionResult& c) { return c.has_dark_fit ? c.dark_current_adu_s : NaN; });
			const auto off = firstFinite([](const ConditionResult& c) { return c.offset_adu; });
			const auto hot = firstFinite([](const ConditionResult& c) { return c.hot_pixels >= 0 ? static_cast<double>(c.hot_pixels) : NaN; });

			h << "<div class=\"tiles\">";
			auto tile = [&](const std::string& k, const std::string& v, const std::string& sub)
				{
					h << "<div class=\"tile\"><div class=\"k\">" << Html(k) << "</div><div class=\"v\">" << Html(v.empty() ? "\xE2\x80\x93" : v) << "</div><div class=\"k\">" << Html(sub) << "</div></div>";
				};
			tile("Read noise", Finite(rn.first) ? Num(rn.first, 2) + " ADU" : "", rn.second);
			tile("Dark current", Finite(dc.first) ? Sig(dc.first, 3) + " ADU/s/px" : "", Finite(dc.first) ? dc.second : "needs two or more exposure times");
			tile("Offset", Finite(off.first) ? Num(off.first, 1) + " ADU" : "", off.second);
			tile("Hot pixels", Finite(hot.first) ? Num(hot.first, 0) : "", Finite(hot.first) ? "longest exposure, " + Num(hotSigma, 1) + " \xCF\x83 threshold" : "");
			if (!report.doubling.empty() && Finite(report.doubling.front().doubling_c))
				tile("Dark current doubles every", Num(report.doubling.front().doubling_c, 1) + " \xC2\xB0" "C", report.doubling.front().name);
			h << "</div>";
		}

		// Run information
		h << "<h2>Run</h2><dl class=\"info\">";
		auto info = [&](const std::string& k, const std::string& v) { if (!v.empty()) h << "<dt>" << Html(k) << "</dt><dd>" << Html(v) << "</dd>"; };
		info("Camera", report.camera_model);
		info("Serial number", report.camera_serial);
		info("Firmware", report.run_info.value("camera_firmware", std::string()));
		if (report.run_info.contains("sensor_width"))
			info("Sensor", std::to_string(report.run_info.value("sensor_width", 0)) + " \xC3\x97 " + std::to_string(report.run_info.value("sensor_height", 0)) + " px, " + report.run_info.value("data_type", std::string()));
		if (!report.points.empty() && report.points.front().width > 0)
			info("Frames analysed", std::to_string(report.points.front().width) + " \xC3\x97 " + std::to_string(report.points.front().height) + " px");
		info("Computer", report.run_info.value("computer", std::string()));
		info("Started", report.run_info.value("started", std::string()));
		info("First / last frame", report.first_frame_time + "  /  " + report.last_frame_time);
		info("Frames", std::to_string(report.frames_used) + " analysed of " + std::to_string(report.frames_in_manifest) + " in the manifest" +
			(report.run_info.contains("frames") ? " (" + std::to_string(report.run_info.value("frames", 0)) + " planned)" : ""));
		if (report.plan.contains("loops") && report.plan.at("loops").is_array())
		{
			std::string loops;
			for (const auto& l : report.plan.at("loops"))
				loops += (loops.empty() ? "" : "; ") + l.value("parameter", std::string()) + " = " + l.value("values", std::string());
			info("Loops (outermost first)", loops);
		}
		info("Frames per point", report.plan.contains("frames_per_point") ? std::to_string(report.plan.value("frames_per_point", 0)) : "");
		info("Notes", report.plan.value("notes", std::string()));
		info("Report written", [] {
			const auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
			std::tm tm{}; localtime_s(&tm, &t);
			std::ostringstream os; os << std::put_time(&tm, "%Y-%m-%d %H:%M"); return os.str(); }());
		h << "</dl>";

		// Checks
		if (!report.checks.empty())
		{
			h << "<h2>Checks</h2><div class=\"scroll\"><table><tr><th class=\"l\">Result</th><th class=\"l\">Measurement</th><th class=\"l\">Condition</th><th>Value</th><th>Limit</th></tr>";
			for (const auto& k : report.checks)
			{
				h << "<tr><td class=\"l " << (k.pass ? "pass" : "fail") << "\">" << (k.pass ? "\xE2\x9C\x93 Pass" : "\xE2\x9C\x97 Fail") << "</td><td class=\"l\">"
					<< Html(k.what) << "</td><td class=\"l\">" << Html(k.condition) << "</td><td>" << Html(Sig(k.value, 4) + " " + k.unit)
					<< "</td><td>" << (k.is_max ? "\xE2\x89\xA4 " : "\xE2\x89\xA5 ") << Html(Sig(k.limit, 4) + " " + k.unit) << "</td></tr>";
			}
			h << "</table></div>";
		}

		// Conditions summary
		h << "<h2>Results per condition</h2><div class=\"scroll\"><table><tr><th class=\"l\">Condition</th><th>Read noise<br>ADU</th>";
		const bool anyK = std::any_of(report.conditions.begin(), report.conditions.end(), [](const ConditionResult& c) { return Finite(c.e_per_adu); });
		if (anyK) h << "<th>Read noise<br>e\xE2\x81\xBB</th>";
		h << "<th>Offset<br>ADU</th><th>DSNU<br>ADU</th><th>Row / col noise<br>ADU</th><th>Row / col FPN<br>ADU</th><th>Dark current<br>ADU/s/px</th>";
		if (anyK) h << "<th>Dark current<br>e\xE2\x81\xBB/s/px</th>";
		h << "<th>Fit R\xC2\xB2</th><th>Hot / cold px</th><th>Gain estimate<br>e\xE2\x81\xBB/ADU</th></tr>";
		for (const auto& c : report.conditions)
		{
			h << "<tr><td class=\"l\">" << Html(c.name) << "</td><td>" << Num(c.read_noise_adu, 3) << "</td>";
			if (anyK) h << "<td>" << Num(c.read_noise_adu * c.e_per_adu, 2) << "</td>";
			h << "<td>" << Num(c.offset_adu, 1) << "</td><td>" << Num(c.dsnu_adu, 3) << "</td><td>" << Num(c.temporal_row_noise_adu, 3) << " / " << Num(c.temporal_col_noise_adu, 3)
				<< "</td><td>" << Num(c.row_fpn_adu, 3) << " / " << Num(c.col_fpn_adu, 3) << "</td><td>" << (c.has_dark_fit ? Sig(c.dark_current_adu_s, 3) : "\xE2\x80\x93") << "</td>";
			if (anyK) h << "<td>" << (c.has_dark_fit ? Sig(c.dark_current_adu_s * c.e_per_adu, 3) : "\xE2\x80\x93") << "</td>";
			h << "<td>" << Num(c.dark_fit_r2, 4) << "</td><td>" << (c.hot_pixels >= 0 ? std::to_string(c.hot_pixels) : "") << " / "
				<< (c.cold_pixels >= 0 ? std::to_string(c.cold_pixels) : "") << "</td><td>" << Sig(c.conversion_gain_estimate, 3) << "</td></tr>";
		}
		h << "</table></div><p class=\"note\">Read noise, offset, DSNU, row/column values: at the shortest exposure. Hot/cold pixels: at the longest exposure, "
			<< Num(hotSigma, 1) << " \xCF\x83 above (below) the rest in every frame. Dark current: slope of the offset vs exposure time. "
			"The gain estimate uses the dark shot noise and is shown only when the dark signal spans at least 50 ADU; treat it as indicative.</p>";

		if (!report.doubling.empty())
		{
			h << "<h3>Dark current vs temperature</h3><table><tr><th class=\"l\">Setting</th><th>Doubling temperature</th><th class=\"l\">Points (\xC2\xB0" "C: ADU/s/px)</th></tr>";
			for (const auto& d : report.doubling)
			{
				std::string pts;
				for (const auto& [t, dc] : d.points) pts += (pts.empty() ? "" : ",  ") + Num(t, 1) + ": " + Sig(dc, 3);
				h << "<tr><td class=\"l\">" << Html(d.name) << "</td><td>" << (Finite(d.doubling_c) ? Num(d.doubling_c, 2) + " \xC2\xB0" "C" : "\xE2\x80\x93") << "</td><td class=\"l\">" << Html(pts) << "</td></tr>";
			}
			h << "</table>";
		}

		// Charts
		{
			h << "<h2>Charts</h2>";
			const size_t shown = std::min<size_t>(report.conditions.size(), kMaxSeries);
			if (report.conditions.size() > kMaxSeries)
				h << "<p class=\"note\">The charts show the first " << kMaxSeries << " of " << report.conditions.size() << " conditions; all of them are in the tables.</p>";

			double eLo = std::numeric_limits<double>::infinity(), eHi = 0;
			for (const auto& p : report.points) if (p.frames > 0) { eLo = std::min(eLo, p.exposure_ms); eHi = std::max(eHi, p.exposure_ms); }
			const bool logExp = eLo > 0 && eHi / eLo >= 50;
			const std::string expLabel = "Exposure time [s]";

			std::vector<Series> dark, noise;
			for (size_t ci = 0; ci < shown; ++ci)
			{
				const auto& c = report.conditions[ci];
				Series s{ c.name };
				s.slot = static_cast<int>(ci);
				s.line = false;
				Series n = s;
				n.line = true;
				for (const auto i : c.points)
				{
					const auto& p = report.points[i];
					s.pts.push_back({ p.exposure_ms / 1000.0, p.offset_adu });
					n.pts.push_back({ p.exposure_ms / 1000.0, p.temporal_noise_adu });
				}
				dark.push_back(s);
				noise.push_back(n);
				if (c.has_dark_fit)
				{
					Series f{ c.name + " fit" };
					f.slot = s.slot; f.markers = false; f.dashed = true;
					const int steps = 40;
					for (int k = 0; k <= steps; ++k)
					{
						const double t = logExp
							? std::pow(10.0, std::log10(c.shortest_exposure_ms / 1000.0) + k * (std::log10(c.longest_exposure_ms / c.shortest_exposure_ms)) / steps)
							: c.shortest_exposure_ms / 1000.0 + k * (c.longest_exposure_ms - c.shortest_exposure_ms) / 1000.0 / steps;
						f.pts.push_back({ t, c.dark_fit_intercept_adu + c.dark_current_adu_s * t });
					}
					dark.push_back(f);
				}
			}

			h << "<div class=\"charts\">";
			h << Chart("Dark signal (offset) vs exposure time", expLabel, "Offset [ADU]", dark, logExp, false);
			h << Chart("Temporal noise vs exposure time", expLabel, "Noise [ADU rms]", noise, logExp, false, true);

			if (!report.doubling.empty())
			{
				std::vector<Series> dt;
				int slot = 0;
				for (const auto& d : report.doubling)
				{
					Series s{ d.name };
					s.slot = slot++;
					s.pts = d.points;
					dt.push_back(s);
				}
				h << Chart("Dark current vs temperature", "Set temperature [\xC2\xB0" "C]", "Dark current [ADU/s/px]", dt, false, true);
			}

			// Stability over the run
			{
				double t0 = std::numeric_limits<double>::infinity();
				for (const auto& r : rows) if (Finite(r.t)) t0 = std::min(t0, r.t);
				Series temp{ "" }, means{ "" };
				temp.line = true; means.line = false;
				for (const auto& r : rows)
				{
					if (!Finite(r.t)) continue;
					const double m = (r.t - t0) / 60.0;
					const double tt = Finite(r.temp_end) ? r.temp_end : r.temp_start;
					if (Finite(tt)) temp.pts.push_back({ m, tt });
					if (Finite(r.mean)) means.pts.push_back({ m, r.mean });
				}
				h << Chart("Sensor temperature during the run", "Time since the first frame [min]", "Sensor temperature [\xC2\xB0" "C]", { temp }, false, false);
				h << Chart("Frame mean during the run", "Time since the first frame [min]", "Frame mean [ADU]", { means }, false, false);
			}

			if (!preview.histogram.empty())
			{
				Series hs{ "" };
				hs.pts = preview.histogram;
				hs.markers = false;
				const auto& p = report.points[preview.point];
				h << Chart("Pixel histogram of the mean frame, exposure " + Sig(p.exposure_ms / 1000.0, 4) + " s", "Pixel value [ADU]", "Pixels", { hs }, false, true);
			}
			h << "</div>";

			if (!preview.histogram.empty())
			{
				const auto& p = report.points[preview.point];
				h << "<p class=\"note\">Histogram range: offset \xE2\x88\x92 8 \xCF\x83 to offset + 40 \xCF\x83 (" << Num(preview.lo, 1) << " to " << Num(preview.hi, 1)
					<< " ADU); " << preview.below << " pixels below and " << preview.above << " above the range.</p>";
				if (!preview.png_base64.empty())
				{
					h << "<h3>Mean frame, longest exposure (" << Html(Sig(p.exposure_ms / 1000.0, 4)) << " s"
						<< (report.conditions.empty() ? "" : "") << ")</h3>"
						<< "<img class=\"frame\" alt=\"Mean frame\" src=\"data:image/png;base64," << preview.png_base64 << "\">"
						<< "<p class=\"note\">Downscaled; display range offset \xE2\x88\x92 4 \xCF\x83 (black) to offset + 10 \xCF\x83 (white). Shows gradients, amplifier glow and patterns.</p>";
				}
			}
		}

		// Points table
		h << "<h2>All points</h2><div class=\"scroll\"><table><tr><th>Point</th><th>Exposure<br>s</th><th>T set<br>\xC2\xB0" "C</th><th>T sensor<br>\xC2\xB0" "C</th>"
			"<th>Gain</th><th class=\"l\">Read mode</th><th>Rep.</th><th>Frames</th><th>Offset<br>ADU</th><th>Temporal noise<br>ADU</th><th>DSNU<br>ADU</th>"
			"<th>Row / col noise<br>ADU</th><th>Drift<br>ADU</th><th>Hot / cold px</th></tr>";
		for (const auto& p : report.points)
		{
			h << "<tr><td>" << p.point << "</td><td>" << Sig(p.exposure_ms / 1000.0, 4) << "</td><td>" << (p.temperature_set_c ? Num(*p.temperature_set_c, 1) : "")
				<< "</td><td>" << Num(p.sensor_temp_c, 2) << "</td><td>" << (p.gain ? std::to_string(*p.gain) : "") << "</td><td class=\"l\">"
				<< Html(p.read_mode ? ReadModeName(report.run_info, *p.read_mode) : "") << "</td><td>" << (p.repeat ? std::to_string(*p.repeat) : "")
				<< "</td><td>" << p.frames << "</td><td>" << Num(p.offset_adu, 2) << "</td><td>" << Num(p.temporal_noise_adu, 3) << "</td><td>"
				<< Num(p.dsnu_adu, 3) << "</td><td>" << Num(p.temporal_row_noise_adu, 3) << " / " << Num(p.temporal_col_noise_adu, 3) << "</td><td>"
				<< Num(p.frame_mean_drift_adu, 2) << "</td><td>" << (p.hot_pixels >= 0 ? std::to_string(p.hot_pixels) : "") << " / "
				<< (p.cold_pixels >= 0 ? std::to_string(p.cold_pixels) : "") << "</td></tr>";
		}
		h << "</table></div>";

		// Method
		h << R"~~(<h2>Method</h2><ul class="note">
<li><b>Temporal noise</b>: standard deviation of the difference of two consecutive frames divided by &radic;2 (5&sigma; clipped), median over the pairs of a point. Fixed patterns cancel in the difference. Needs at least 2 frames per point.</li>
<li><b>Read noise</b>: temporal noise at the shortest exposure of a condition.</li>
<li><b>Offset</b>: 5&sigma;-clipped mean of the mean frame. <b>DSNU</b>: spatial standard deviation of the mean frame (5&sigma; clipped) with the remaining temporal noise removed.</li>
<li><b>Row / column noise</b>: correlated part of the row / column means of the frame differences (banding that changes from frame to frame). <b>Row / column FPN</b>: the same for the mean frame (a fixed pattern).</li>
<li><b>Dark current</b>: least-squares slope of the offset against exposure time, per condition. <b>Doubling temperature</b>: from an exponential fit of the dark current against the set temperature.</li>
<li><b>Hot / cold pixels</b>: pixels that are more than k&sigma; above (below) the rest in <i>every</i> frame of a point: the per-pixel minimum (maximum) over the frames is compared with its clipped mean and spatial standard deviation. Pixels that are only sometimes high (random telegraph noise, cosmic rays) are not counted.</li>
<li>Values are in ADU. Electron values need the conversion gain (e<sup>&minus;</sup>/ADU), which can be given per camera model and gain in the limits file.</li>
</ul>
<p class="note">Files: analysis/points.csv, analysis/conditions.csv, analysis/hot_pixels.csv, analysis/analysis.json.</p>)~~";

		if (!report.warnings.empty())
		{
			h << "<h2>Warnings</h2><ul class=\"warn\">";
			for (size_t i = 0; i < report.warnings.size() && i < 100; ++i) h << "<li>" << Html(report.warnings[i]) << "</li>";
			if (report.warnings.size() > 100) h << "<li>\xE2\x80\xA6 and " << report.warnings.size() - 100 << " more</li>";
			h << "</ul>";
		}

		h << "<p class=\"note\">Generated by MMCam.</p></div></body></html>\n";

		const fs::path reportPath = dir / "report.html";
		{
			std::ofstream os(reportPath, std::ios::binary);
			os << h.str();
			if (!os) { error = "Cannot write report.html."; return false; }
		}
		report.report_path = PathU8(reportPath);
		log("Report written: " + report.report_path);
		return true;
	}

	auto WriteLimitsTemplate(const std::string& path, std::string& error) -> bool
	{
		std::error_code ec;
		const auto p = U8Path(path);
		if (fs::exists(p, ec)) return true;
		fs::create_directories(p.parent_path(), ec);

		const char* text = R"~~({
  "format": "MMCam camera test limits",
  "version": 1,
  "help": [
    "Pass/fail limits for the camera test report, one entry per camera model.",
    "'match' is compared (case-insensitive substring) with the camera description, e.g. 'C1x26000T PRO', or equal to a serial number.",
    "Every limit is optional. A limit is a number, or an object keyed by gain (read noise, offset, DSNU, row/column, e_per_adu)",
    "or by set temperature in degC (dark current, hot/cold pixels), with an optional 'default' entry.",
    "e_per_adu (conversion gain) enables the electron values. hot_pixel_sigma changes the hot/cold pixel threshold (default 6).",
    "Keys: e_per_adu, hot_pixel_sigma, max_read_noise_adu, max_read_noise_e, min_offset_adu, max_offset_adu, max_dsnu_adu,",
    "max_row_noise_adu, max_column_noise_adu, max_row_fpn_adu, max_column_fpn_adu, max_dark_current_adu_s, max_dark_current_e_s,",
    "max_hot_pixels, max_cold_pixels.",
    "The entry below is an EXAMPLE with made-up values: replace them with the specification of your camera."
  ],
  "models": [
    {
      "name": "Example - replace with real values",
      "match": "EXAMPLE CAMERA MODEL",
      "hot_pixel_sigma": 6,
      "e_per_adu": { "0": 0.8, "default": 0.25 },
      "max_read_noise_adu": { "0": 6.0, "default": 10.0 },
      "min_offset_adu": 100,
      "max_offset_adu": 2000,
      "max_dark_current_adu_s": { "-10": 0.01, "0": 0.03, "default": 0.5 },
      "max_hot_pixels": 5000
    }
  ]
}
)~~";
		std::ofstream os(p, std::ios::binary);
		os << text;
		if (!os) { error = "Cannot write " + path; return false; }
		return true;
	}
}
