#pragma once
#ifndef CCAMERATESTDIALOG_H
#define CCAMERATESTDIALOG_H

#include <wx/wx.h>
#include <wx/grid.h>
#include <wx/filepicker.h>
#include <wx/spinctrl.h>

#include <chrono>
#include <functional>
#include <atomic>
#include <memory>
#include <thread>

#include "CameraTest.h"

// What the dialog needs from the main window.
struct CameraTestHooks
{
	std::function<std::shared_ptr<CameraControl>()> getCamera;
	// Put the main window into "busy" state (stop live view, disable controls).
	// Return false with a reason when a test cannot start now.
	std::function<bool(wxString& reason)> beginRun;
	// Restore the main window after the run. `temperatureWasChanged` = the plan stepped
	// the sensor temperature, so the main window should re-apply its own setpoint.
	std::function<void(bool temperatureWasChanged)> endRun;
	// Show a frame in the main preview (raw 16-bit, w x h).
	std::function<void(const unsigned short* data, int w, int h)> showFrame;
	// One-line status for the main window's status bar (the dialog may be hidden).
	std::function<void(const wxString&)> setStatus;
	// Default output folder (the main window's save directory), may be empty.
	std::function<wxString()> defaultOutputDir;
};

class cCameraTestDialog final : public wxDialog
{
public:
	cCameraTestDialog(wxWindow* parent, CameraTestHooks hooks);
	~cCameraTestDialog() override;

	auto IsRunning() const -> bool { return m_Runner != nullptr; }

	// Stops a running test and waits for it (used when the application closes).
	auto StopAndWait() -> void;

	// Refreshes the camera capabilities (call when the dialog is shown).
	auto RefreshCamera() -> void;

private:
	auto CreateControls() -> void;
	auto AddLoopRow(CameraTest::Param param, const wxString& spec) -> void;

	auto PlanFromControls() const -> CameraTest::Plan;
	auto PlanToControls(const CameraTest::Plan& plan) -> void;

	auto UpdateSummary() -> void;
	auto SetRunningState(bool running) -> void;

	auto StartRun(const std::string& resumeDir) -> void;

	auto LastPlanPath() const -> wxString;
	auto SaveLastPlan() -> void;
	auto LoadLastPlan() -> void;

	// events
	auto OnAddLoop(wxCommandEvent&) -> void;
	auto OnRemoveLoop(wxCommandEvent&) -> void;
	auto OnMoveLoop(int direction) -> void;
	auto OnGridChanged(wxGridEvent&) -> void;
	auto OnLoadPlan(wxCommandEvent&) -> void;
	auto OnSavePlan(wxCommandEvent&) -> void;
	auto OnResume(wxCommandEvent&) -> void;
	auto OnOpenRunFolder(wxCommandEvent&) -> void;
	auto OnStart(wxCommandEvent&) -> void;
	auto OnStop(wxCommandEvent&) -> void;
	auto OnClose(wxCloseEvent&) -> void;
	auto OnTimer(wxTimerEvent&) -> void;
	auto OnProgress(wxThreadEvent&) -> void;
	auto OnLog(wxThreadEvent&) -> void;
	auto AppendLog(const wxString& line) -> void; // colours readable on light and dark backgrounds
	auto OnFinished(wxThreadEvent&) -> void;

	// analysis (runs in a background thread, writes report.html into the run folder)
	auto StartAnalysis(const std::string& runDir, bool openWhenDone) -> bool;
	auto UpdateAnalysisButtons() -> void;
	auto LimitsPath() const -> wxString;
	auto OnAnalyseRun(wxCommandEvent&) -> void;
	auto OnOpenReport(wxCommandEvent&) -> void;
	auto OnEditLimits(wxCommandEvent&) -> void;

private:
	CameraTestHooks m_Hooks{};
	CameraTest::CameraCaps m_Caps{};

	CameraTest::Runner* m_Runner{};      // joinable thread, owned while running
	std::string m_RunDir{};
	std::string m_LastRunDir{};
	bool m_RunChangesTemperature{};
	bool m_Updating{};

	CameraTest::Progress m_LastProgress{};
	std::chrono::steady_clock::time_point m_ExposureStarted{};
	std::chrono::steady_clock::time_point m_RunStarted{};

	wxTimer m_Timer{};

	// plan controls
	wxTextCtrl* m_Label{};
	wxDirPickerCtrl* m_OutputDir{};
	wxTextCtrl* m_Notes{};
	wxGrid* m_Loops{};
	wxButton* m_AddLoopBtn{}, * m_RemoveLoopBtn{}, * m_UpBtn{}, * m_DownBtn{};
	wxSpinCtrl* m_Frames{};
	wxSpinCtrl* m_Discard{};
	wxSpinCtrlDouble* m_Delay{};
	wxTextCtrl* m_FixedExposure{};
	wxSpinCtrlDouble* m_TempTolerance{};
	wxSpinCtrlDouble* m_TempStable{};
	wxSpinCtrlDouble* m_TempTimeout{};
	wxStaticText* m_Camera{};
	wxStaticText* m_Summary{};
	wxPanel* m_PlanPanel{};

	// run controls
	wxGauge* m_Gauge{};
	wxStaticText* m_Status{};
	wxStaticText* m_PointText{};
	wxStaticText* m_Countdown{};
	wxStaticText* m_Eta{};
	wxStaticText* m_FrameStats{};
	wxTextCtrl* m_LogCtrl{};

	wxButton* m_LoadBtn{}, * m_SaveBtn{}, * m_ResumeBtn{}, * m_OpenFolderBtn{};
	wxButton* m_StartBtn{}, * m_StopBtn{}, * m_CloseBtn{};

	wxCheckBox* m_AutoAnalyse{};
	wxButton* m_AnalyseBtn{}, * m_OpenReportBtn{}, * m_LimitsBtn{};
	std::thread m_AnalysisThread{};
	std::atomic<bool> m_AnalysisCancel{ false };
	bool m_Analysing{};
	std::string m_LastReportPath{};
};

#endif // !CCAMERATESTDIALOG_H
