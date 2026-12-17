#pragma once
#ifndef CAMERA_TEST_ANALYSIS_H
#define CAMERA_TEST_ANALYSIS_H

/*
	Analysis of a camera test run folder (see CameraTest.h) and an HTML report.

	Works from the files alone (plan.json, run_info.json, manifest.csv, frames/*.tif),
	so it can be run on any finished, stopped or old run. All values are in ADU unless
	a conversion gain (e-/ADU) is given in the limits file.

	Per point (one combination of loop values, N frames):
		offset            5-sigma clipped mean of the mean frame
		temporal noise    from differences of frame pairs: std(A - B) / sqrt(2), 5-sigma clipped
		row / column noise (temporal)  correlated part of the row / column means of those differences
		DSNU              spatial std of the mean frame, temporal part removed
		row / column FPN  spatial std of the row / column means of the mean frame
		hot / cold pixels pixels of the mean frame above / below median +- k * spatial sigma

	Per condition (temperature, gain, read mode; exposure varies):
		read noise        temporal noise at the shortest exposure
		dark current      slope of the offset vs exposure time (ADU/s/pixel)
		conversion gain   estimate from dark shot noise (variance vs signal), only when
		                  the dark signal range is large enough

	Across temperatures: dark current doubling temperature.

	Output (in the run folder):
		report.html                    self-contained report (charts are inline SVG)
		analysis/analysis.json         everything below, machine readable
		analysis/points.csv            one row per point
		analysis/conditions.csv        one row per condition
		analysis/hot_pixels.csv        x, y, value of hot pixels at the longest exposure
*/

#include <atomic>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace CameraTestAnalysis
{
	constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

	struct PointResult
	{
		int point{};
		double exposure_ms{};
		std::optional<double> temperature_set_c{};
		std::optional<int> gain{};
		std::optional<int> read_mode{};
		std::optional<int> repeat{};

		int frames{};
		int width{}, height{};
		double sensor_temp_c{ NaN };     // mean of the readings during the point

		double mean_adu{ NaN };
		double offset_adu{ NaN };        // clipped mean of the mean frame
		double temporal_noise_adu{ NaN };
		double temporal_row_noise_adu{ NaN };
		double temporal_col_noise_adu{ NaN };
		double dsnu_adu{ NaN };
		double row_fpn_adu{ NaN };
		double col_fpn_adu{ NaN };
		double spatial_sigma_adu{ NaN }; // robust spread of the mean frame (for the pixel thresholds)
		double frame_mean_drift_adu{ NaN }; // max - min of the frame means within the point
		long long hot_pixels{ -1 };
		long long cold_pixels{ -1 };
		double hot_threshold_adu{ NaN };
		double cold_threshold_adu{ NaN };
	};

	struct ConditionResult
	{
		std::string name{};              // "T -10 C, gain 0, read mode 16 bit" (with a degree sign: shown only in the HTML report)
		std::optional<double> temperature_set_c{};
		std::optional<int> gain{};
		std::optional<int> read_mode{};
		std::vector<size_t> points{};    // indices into Report::points, sorted by exposure

		double shortest_exposure_ms{ NaN }, longest_exposure_ms{ NaN };
		double read_noise_adu{ NaN };
		double offset_adu{ NaN };        // at the shortest exposure
		double dsnu_adu{ NaN };          // at the shortest exposure
		double row_fpn_adu{ NaN }, col_fpn_adu{ NaN };                 // at the shortest exposure
		double temporal_row_noise_adu{ NaN }, temporal_col_noise_adu{ NaN };
		long long hot_pixels{ -1 }, cold_pixels{ -1 };                 // at the longest exposure

		bool has_dark_fit{};
		double dark_current_adu_s{ NaN };
		double dark_fit_intercept_adu{ NaN };
		double dark_fit_r2{ NaN };

		double conversion_gain_estimate{ NaN }; // e-/ADU from dark shot noise
		double e_per_adu{ NaN };                // from the limits file (used for e- values)
	};

	struct DoublingResult
	{
		std::string name{};              // "gain 0, read mode 16 bit"
		double doubling_c{ NaN };
		std::vector<std::pair<double, double>> points{}; // (temperature, dark current ADU/s)
	};

	struct Check
	{
		std::string what{};              // "Read noise"
		std::string condition{};
		std::string unit{};
		double value{ NaN };
		double limit{ NaN };
		bool is_max{ true };
		bool pass{};
	};

	enum class Verdict { NotEvaluated, Pass, Fail };

	struct Report
	{
		std::string run_dir{};
		nlohmann::json run_info{};
		nlohmann::json plan{};
		std::string camera_model{}, camera_serial{};
		std::string limits_source{};     // "C1x26000T in src\camera_test_limits.json" or why there are none
		std::vector<PointResult> points{};
		std::vector<ConditionResult> conditions{};
		std::vector<DoublingResult> doubling{};
		std::vector<Check> checks{};
		Verdict verdict{ Verdict::NotEvaluated };
		std::vector<std::string> warnings{};
		size_t frames_in_manifest{}, frames_used{};
		std::string first_frame_time{}, last_frame_time{};
		std::string report_path{};
	};

	struct Options
	{
		std::string limits_path{};       // camera_test_limits.json (may not exist)
		double hot_pixel_sigma{ 6.0 };   // default; the limits file can override it per model
	};

	using LogFn = std::function<void(const std::string&)>;

	// Analyses the run folder and writes the report files. Returns false (with `error`)
	// when nothing could be analysed. `cancel` may be null.
	auto Analyze(const std::string& runDir, const Options& options, const LogFn& log,
		const std::atomic<bool>* cancel, Report& report, std::string& error) -> bool;

	// Writes an example limits file (documented format) if it does not exist yet.
	auto WriteLimitsTemplate(const std::string& path, std::string& error) -> bool;
}

#endif // !CAMERA_TEST_ANALYSIS_H
