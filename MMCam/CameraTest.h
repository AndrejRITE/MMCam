#pragma once
#ifndef CAMERA_TEST_H
#define CAMERA_TEST_H

/*
	Camera test: an unattended, nested-loop acquisition for characterising a camera
	(read noise, dark current, linearity, ...).

	A Plan is a list of loops (outermost first). Each loop steps one camera parameter
	through a list of values; at every combination ("point") the runner captures
	`frames_per_point` raw frames and saves them as 16-bit TIFFs, together with a
	manifest.csv row per frame. The run folder holds everything needed to post-process
	or resume it:

		<output_root>/<label>_<yyyyMMdd_HHmmss>/
			plan.json       the plan as run (load it to repeat the test on another camera)
			run_info.json   camera model / serial / sensor / ROI / start time
			manifest.csv    one row per saved frame, appended and flushed as it goes
			log.txt         human-readable log, including warnings and errors
			frames/*.tif    raw frames (no ROI crop, binning, background or filtering)
*/

#include <wx/wx.h>
#include <wx/thread.h>

#include <atomic>
#include <fstream>
#include <limits>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "CameraControl.h"

namespace CameraTest
{
	enum class Param
	{
		ExposureMS,
		TemperatureC,
		Gain,
		ReadMode,
		Repeat,
	};

	struct ParamInfo
	{
		Param param;
		const char* key;      // used in plan.json and manifest.csv
		const char* label;    // shown in the dialog
		const char* hint;     // example values
	};

	auto AllParams() -> const std::vector<ParamInfo>&;
	auto InfoFor(Param p) -> const ParamInfo&;
	auto ParamFromKey(const std::string& key) -> std::optional<Param>;
	auto ParamFromLabel(const std::string& label) -> std::optional<Param>;

	struct Loop
	{
		Param param{ Param::ExposureMS };
		std::string spec{};   // as typed, e.g. "0.1; log 1 300000 12"
	};

	struct Plan
	{
		std::string label{ "camera_test" };
		std::string output_root{};

		int frames_per_point{ 10 };
		int discard_frames{ 0 };            // thrown away after any parameter change
		double delay_between_frames_s{ 0.0 };

		double exposure_ms{ 1000.0 };       // used when there is no exposure loop

		double temperature_tolerance_c{ 0.3 };
		double temperature_stable_min{ 2.0 };
		double temperature_timeout_min{ 60.0 };

		std::string notes{};

		bool analyse_after_run{ true };     // write report.html when the run ends

		std::vector<Loop> loops{};          // outermost first
	};

	auto ToJson(const Plan& plan) -> nlohmann::json;
	auto FromJson(const nlohmann::json& j, Plan& plan, std::string& error) -> bool;

	/*
		Value spec: items separated by ',' or ';'. Each item is
			<number>                 a single value
			lin <start> <stop> <n>   n evenly spaced values
			log <start> <stop> <n>   n log-spaced values (rounded to 3 significant digits)
			step <start> <stop> <s>  start, start+s, ... up to stop
		For Repeat a single integer N means 1..N.
	*/
	auto ParseValues(Param param, const std::string& spec, std::vector<double>& out, std::string& error) -> bool;

	// What the connected camera can do; used to validate a plan.
	struct CameraCaps
	{
		bool connected{};
		std::string description{};
		std::string serial{};
		unsigned long width{}, height{};
		double min_exposure_ms{}, max_exposure_ms{};
		int max_gain{ -1 };
		std::vector<std::string> read_modes{};
	};

	auto QueryCaps(CameraControl* camera) -> CameraCaps;

	// One fully expanded combination of loop values.
	struct Point
	{
		double exposure_ms{};
		std::optional<double> temperature_c{};
		std::optional<int> gain{};
		std::optional<int> read_mode{};
		std::optional<int> repeat{};
	};

	struct Expanded
	{
		std::vector<Point> points{};
		size_t total_frames{};          // saved frames (excludes discarded ones)
		double total_exposure_s{};      // includes discarded frames
		int temperature_changes{};
	};

	// Validates the plan against the camera and expands it. Returns false with a
	// human-readable message when the plan cannot be run.
	auto Expand(const Plan& plan, const CameraCaps& caps, Expanded& out, std::string& error) -> bool;

	auto FormatDuration(double seconds) -> std::string;
	auto FormatBytes(double bytes) -> std::string;

	/* ---------------------------------------------------------------------------------- */

	struct Progress
	{
		size_t frames_done{};       // saved frames, including ones done in a resumed run
		size_t frames_total{};
		size_t point_index{};       // 0-based
		size_t point_count{};
		int frame_in_point{};       // 1-based
		std::string point_text{};   // "exposure 300000 ms, T -10.0 degC"
		std::string phase{};        // "Exposing", "Waiting for temperature", ...
		double exposure_s{};        // of the frame being exposed (for a countdown)
		bool exposing{};
		double sensor_temperature_c{ std::numeric_limits<double>::quiet_NaN() };
		double eta_s{ -1.0 };
		// statistics of the last saved frame
		bool has_frame_stats{};
		double last_mean{}, last_std{};
		unsigned last_min{}, last_max{};
		std::string last_file{};
		// the last saved frame itself (for the preview), may be empty
		std::shared_ptr<std::vector<unsigned short>> frame{};
		int frame_w{}, frame_h{};
	};

	enum class Outcome { Finished, Stopped, Failed };

	struct Result
	{
		Outcome outcome{ Outcome::Failed };
		std::string message{};
		std::string run_dir{};
		size_t frames_saved{};
	};

	wxDECLARE_EVENT(EVT_CAMERA_TEST_PROGRESS, wxThreadEvent);   // payload: Progress
	wxDECLARE_EVENT(EVT_CAMERA_TEST_FINISHED, wxThreadEvent);   // payload: Result
	wxDECLARE_EVENT(EVT_CAMERA_TEST_LOG, wxThreadEvent);        // GetString(): one log line

	// Creates a fresh run folder under plan.output_root. Returns empty on failure.
	auto CreateRunDirectory(const Plan& plan, std::string& error) -> std::string;

	// Loads plan.json from an existing run folder (for resuming).
	auto LoadPlanFromRunDirectory(const std::string& runDir, Plan& plan, std::string& error) -> bool;

	class Runner final : public wxThread
	{
	public:
		Runner(wxEvtHandler* sink, std::shared_ptr<CameraControl> camera, Plan plan, std::string runDir, bool resume);
		~Runner() override = default;

		// Safe to call from the UI thread at any time; aborts a running exposure.
		auto RequestStop() -> void;
		auto StopRequested() const -> bool { return m_Stop.load(std::memory_order_acquire); }

	protected:
		ExitCode Entry() override;

	private:
		auto Execute(Result& result) -> void;
		auto Log(const std::string& line) -> void;
		auto PostProgress(Progress p) -> void;
		auto SleepInterruptible(double seconds) -> bool; // false when stopped
		auto WaitForTemperature(double target, Progress progress) -> bool; // false when stopped
		auto ReadTemperature() -> double;

	private:
		wxEvtHandler* m_Sink{};
		std::shared_ptr<CameraControl> m_Camera{};
		Plan m_Plan{};
		std::string m_RunDir{};
		bool m_Resume{};
		std::atomic<bool> m_Stop{ false };
		std::unique_ptr<std::ofstream> m_LogFile{};
	};
}

#endif // !CAMERA_TEST_H
