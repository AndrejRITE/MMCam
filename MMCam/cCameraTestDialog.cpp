#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "cCameraTestDialog.h"
#include "HelpLauncher.h"
#include "CameraTestAnalysis.h"

#include <wx/dirdlg.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/statline.h>
#include <wx/textfile.h>
#include <wx/utils.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>

namespace
{
	enum
	{
		ID_TIMER = wxID_HIGHEST + 4100,
	};

	enum LoopColumn { COL_PARAM = 0, COL_VALUES, COL_EXPANDS, COL_COUNT };

	auto ParamLabels() -> wxArrayString
	{
		wxArrayString labels;
		for (const auto& p : CameraTest::AllParams())
			labels.Add(wxString::FromUTF8(p.label));
		return labels;
	}

	auto U(const std::string& s) -> wxString { return wxString::FromUTF8(s); }
	auto S(const wxString& s) -> std::string { return s.ToStdString(wxConvUTF8); }
}

cCameraTestDialog::cCameraTestDialog(wxWindow* parent, CameraTestHooks hooks)
	: wxDialog(parent, wxID_ANY, "Camera test", wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	m_Hooks(std::move(hooks)),
	m_Timer(this, ID_TIMER)
{
	CreateControls();
	LoadLastPlan();
	RefreshCamera();
	SetRunningState(false);

	Bind(wxEVT_CLOSE_WINDOW, &cCameraTestDialog::OnClose, this);
	Bind(wxEVT_TIMER, &cCameraTestDialog::OnTimer, this, ID_TIMER);
	Bind(CameraTest::EVT_CAMERA_TEST_PROGRESS, &cCameraTestDialog::OnProgress, this);
	Bind(CameraTest::EVT_CAMERA_TEST_LOG, &cCameraTestDialog::OnLog, this);
	Bind(CameraTest::EVT_CAMERA_TEST_FINISHED, &cCameraTestDialog::OnFinished, this);

	m_Timer.Start(500);
}

cCameraTestDialog::~cCameraTestDialog()
{
	m_Timer.Stop();
	StopAndWait();
	m_AnalysisCancel = true;
	if (m_AnalysisThread.joinable()) m_AnalysisThread.join();
}

auto cCameraTestDialog::StopAndWait() -> void
{
	if (!m_Runner) return;

	m_Runner->RequestStop();
	m_Runner->Wait();
	delete m_Runner;
	m_Runner = nullptr;

	// Drop the queued progress/finished events; they refer to a run that is gone.
	DeletePendingEvents();

	if (m_Hooks.endRun) m_Hooks.endRun(m_RunChangesTemperature);
}

auto cCameraTestDialog::CreateControls() -> void
{
	auto* root = new wxBoxSizer(wxVERTICAL);
	auto* columns = new wxBoxSizer(wxHORIZONTAL);

	/* ------------------------------ Plan ------------------------------ */
	m_PlanPanel = new wxPanel(this);
	auto* plan = new wxBoxSizer(wxVERTICAL);

	// Run
	{
		auto* box = new wxStaticBoxSizer(wxVERTICAL, m_PlanPanel, "Run");
		auto* grid = new wxFlexGridSizer(2, FromDIP(6), FromDIP(8));
		grid->AddGrowableCol(1);

		grid->Add(new wxStaticText(box->GetStaticBox(), wxID_ANY, "Label"), 0, wxALIGN_CENTER_VERTICAL);
		m_Label = new wxTextCtrl(box->GetStaticBox(), wxID_ANY, "camera_test");
		m_Label->SetToolTip("Used as the start of the run folder name, e.g. the camera model and serial number.");
		grid->Add(m_Label, 1, wxEXPAND);

		grid->Add(new wxStaticText(box->GetStaticBox(), wxID_ANY, "Output folder"), 0, wxALIGN_CENTER_VERTICAL);
		m_OutputDir = new wxDirPickerCtrl(box->GetStaticBox(), wxID_ANY, wxEmptyString, "Choose the folder for camera test runs",
			wxDefaultPosition, wxDefaultSize, wxDIRP_USE_TEXTCTRL | wxDIRP_DIR_MUST_EXIST);
		m_OutputDir->SetToolTip("Each run creates its own sub-folder here.");
		grid->Add(m_OutputDir, 1, wxEXPAND);

		grid->Add(new wxStaticText(box->GetStaticBox(), wxID_ANY, "Notes"), 0, wxALIGN_TOP | wxTOP, FromDIP(3));
		m_Notes = new wxTextCtrl(box->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(-1, 44)), wxTE_MULTILINE);
		m_Notes->SetToolTip("Free text saved in plan.json (setup, cooling, light conditions, ...).");
		grid->Add(m_Notes, 1, wxEXPAND);

		box->Add(grid, 0, wxEXPAND | wxALL, FromDIP(6));
		plan->Add(box, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
	}

	// Loops
	{
		auto* box = new wxStaticBoxSizer(wxVERTICAL, m_PlanPanel, "Loops (outermost first)");

		m_Loops = new wxGrid(box->GetStaticBox(), wxID_ANY, wxDefaultPosition, FromDIP(wxSize(560, 150)));
		m_Loops->CreateGrid(0, COL_COUNT);
		m_Loops->SetColLabelValue(COL_PARAM, "Parameter");
		m_Loops->SetColLabelValue(COL_VALUES, "Values");
		m_Loops->SetColLabelValue(COL_EXPANDS, "Expands to");
		m_Loops->SetColSize(COL_PARAM, FromDIP(150));
		m_Loops->SetColSize(COL_VALUES, FromDIP(190));
		m_Loops->SetColSize(COL_EXPANDS, FromDIP(200));
		m_Loops->SetRowLabelSize(FromDIP(30));
		m_Loops->SetSelectionMode(wxGrid::wxGridSelectRows);
		m_Loops->Bind(wxEVT_GRID_CELL_CHANGED, &cCameraTestDialog::OnGridChanged, this);
		box->Add(m_Loops, 1, wxEXPAND | wxALL, FromDIP(4));

		auto* buttons = new wxBoxSizer(wxHORIZONTAL);
		m_AddLoopBtn = new wxButton(box->GetStaticBox(), wxID_ANY, "Add loop");
		m_RemoveLoopBtn = new wxButton(box->GetStaticBox(), wxID_ANY, "Remove");
		m_UpBtn = new wxButton(box->GetStaticBox(), wxID_ANY, "Move up");
		m_DownBtn = new wxButton(box->GetStaticBox(), wxID_ANY, "Move down");
		for (auto* b : { m_AddLoopBtn, m_RemoveLoopBtn, m_UpBtn, m_DownBtn })
			buttons->Add(b, 0, wxRIGHT, FromDIP(4));
		box->Add(buttons, 0, wxLEFT | wxRIGHT, FromDIP(4));

		m_AddLoopBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnAddLoop, this);
		m_RemoveLoopBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnRemoveLoop, this);
		m_UpBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OnMoveLoop(-1); });
		m_DownBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OnMoveLoop(+1); });

		auto* hint = new wxStaticText(box->GetStaticBox(), wxID_ANY,
			"Values: numbers separated by commas, or  lin <start> <stop> <count>,  log <start> <stop> <count>,\n"
			"step <start> <stop> <step>. Items can be mixed with ';'  (e.g.  0.1; log 1 300000 12).\n"
			"Repeat: a single number N repeats everything inside it N times.");
		hint->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
		box->Add(hint, 0, wxALL, FromDIP(6));

		plan->Add(box, 1, wxEXPAND | wxBOTTOM, FromDIP(8));
	}

	// Frames + temperature
	{
		auto* row = new wxBoxSizer(wxHORIZONTAL);

		auto* frames = new wxStaticBoxSizer(wxVERTICAL, m_PlanPanel, "Frames at every point");
		{
			auto* g = new wxFlexGridSizer(2, FromDIP(4), FromDIP(8));
			auto* sb = frames->GetStaticBox();

			g->Add(new wxStaticText(sb, wxID_ANY, "Frames"), 0, wxALIGN_CENTER_VERTICAL);
			m_Frames = new wxSpinCtrl(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 1, 100000, 10);
			g->Add(m_Frames);

			g->Add(new wxStaticText(sb, wxID_ANY, "Discard after change"), 0, wxALIGN_CENTER_VERTICAL);
			m_Discard = new wxSpinCtrl(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 0, 100, 0);
			m_Discard->SetToolTip("Frames captured and thrown away after any parameter changes (lets the sensor settle).");
			g->Add(m_Discard);

			g->Add(new wxStaticText(sb, wxID_ANY, "Delay between frames [s]"), 0, wxALIGN_CENTER_VERTICAL);
			m_Delay = new wxSpinCtrlDouble(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 0.0, 86400.0, 0.0, 0.5);
			g->Add(m_Delay);

			g->Add(new wxStaticText(sb, wxID_ANY, "Exposure if not looped [ms]"), 0, wxALIGN_CENTER_VERTICAL);
			m_FixedExposure = new wxTextCtrl(sb, wxID_ANY, "1000", wxDefaultPosition, FromDIP(wxSize(90, -1)));
			g->Add(m_FixedExposure);

			frames->Add(g, 0, wxALL, FromDIP(6));
		}
		row->Add(frames, 1, wxEXPAND | wxRIGHT, FromDIP(8));

		auto* temp = new wxStaticBoxSizer(wxVERTICAL, m_PlanPanel, "Temperature loop");
		{
			auto* g = new wxFlexGridSizer(2, FromDIP(4), FromDIP(8));
			auto* sb = temp->GetStaticBox();

			g->Add(new wxStaticText(sb, wxID_ANY, "Tolerance [degC]"), 0, wxALIGN_CENTER_VERTICAL);
			m_TempTolerance = new wxSpinCtrlDouble(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 0.05, 10.0, 0.3, 0.05);
			g->Add(m_TempTolerance);

			g->Add(new wxStaticText(sb, wxID_ANY, "Stable for [min]"), 0, wxALIGN_CENTER_VERTICAL);
			m_TempStable = new wxSpinCtrlDouble(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 0.0, 600.0, 2.0, 0.5);
			g->Add(m_TempStable);

			g->Add(new wxStaticText(sb, wxID_ANY, "Give up after [min]"), 0, wxALIGN_CENTER_VERTICAL);
			m_TempTimeout = new wxSpinCtrlDouble(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxSP_ARROW_KEYS, 1.0, 1440.0, 60.0, 5.0);
			m_TempTimeout->SetToolTip("If the temperature does not settle in this time, the run logs a warning and continues.");
			g->Add(m_TempTimeout);

			temp->Add(g, 0, wxALL, FromDIP(6));
		}
		row->Add(temp, 1, wxEXPAND);

		plan->Add(row, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
	}

	// Summary
	{
		auto* box = new wxStaticBoxSizer(wxVERTICAL, m_PlanPanel, "Summary");
		m_Camera = new wxStaticText(box->GetStaticBox(), wxID_ANY, "Camera: -");
		m_Summary = new wxStaticText(box->GetStaticBox(), wxID_ANY, "-");
		box->Add(m_Camera, 0, wxEXPAND | wxALL, FromDIP(4));
		box->Add(m_Summary, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(4));
		plan->Add(box, 0, wxEXPAND);
	}

	m_PlanPanel->SetSizer(plan);
	columns->Add(m_PlanPanel, 3, wxEXPAND | wxALL, FromDIP(8));

	/* ------------------------------ Progress ------------------------------ */
	{
		auto* box = new wxStaticBoxSizer(wxVERTICAL, this, "Progress");
		auto* sb = box->GetStaticBox();

		m_Gauge = new wxGauge(sb, wxID_ANY, 1000, wxDefaultPosition, FromDIP(wxSize(320, 18)));
		box->Add(m_Gauge, 0, wxEXPAND | wxALL, FromDIP(6));

		m_Status = new wxStaticText(sb, wxID_ANY, "Idle");
		m_Status->SetFont(m_Status->GetFont().Bold());
		m_PointText = new wxStaticText(sb, wxID_ANY, wxEmptyString);
		m_Countdown = new wxStaticText(sb, wxID_ANY, wxEmptyString);
		m_Eta = new wxStaticText(sb, wxID_ANY, wxEmptyString);
		m_FrameStats = new wxStaticText(sb, wxID_ANY, wxEmptyString);
		for (auto* t : { m_Status, m_PointText, m_Countdown, m_Eta, m_FrameStats })
			box->Add(t, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(6));

		box->Add(new wxStaticText(sb, wxID_ANY, "Log"), 0, wxLEFT | wxTOP, FromDIP(6));
		m_LogCtrl = new wxTextCtrl(sb, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(380, 200)),
			wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP | wxTE_RICH2);
		m_LogCtrl->SetFont(wxFont(wxFontInfo(8).Family(wxFONTFAMILY_TELETYPE)));
		// Explicit, so AppendLog() can choose text colours that contrast with it
		m_LogCtrl->SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
		box->Add(m_LogCtrl, 1, wxEXPAND | wxALL, FromDIP(6));

		// Analysis
		{
			m_AutoAnalyse = new wxCheckBox(sb, wxID_ANY, "Analyse and write a report when the run ends");
			m_AutoAnalyse->SetValue(true);
			m_AutoAnalyse->SetToolTip("Read noise, dark current, offset, DSNU, row/column noise and hot pixels, "
				"with pass/fail against the limits file. Writes report.html and analysis/*.csv into the run folder.");
			box->Add(m_AutoAnalyse, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(6));

			auto* row = new wxBoxSizer(wxHORIZONTAL);
			m_AnalyseBtn = new wxButton(sb, wxID_ANY, "Analyse run...");
			m_AnalyseBtn->SetToolTip("Analyse any run folder (finished, stopped or old) and write its report.");
			m_OpenReportBtn = new wxButton(sb, wxID_ANY, "Open report");
			m_OpenReportBtn->SetToolTip("Open report.html of the last analysed run in your web browser.");
			m_LimitsBtn = new wxButton(sb, wxID_ANY, "Limits...");
			m_LimitsBtn->SetToolTip("Edit the pass/fail limits per camera model (src\\camera_test_limits.json). "
				"An example file is created the first time.");
			for (auto* b : { m_AnalyseBtn, m_OpenReportBtn, m_LimitsBtn })
				row->Add(b, 0, wxRIGHT, FromDIP(4));
			box->Add(row, 0, wxEXPAND | wxALL, FromDIP(6));

			m_AnalyseBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnAnalyseRun, this);
			m_OpenReportBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnOpenReport, this);
			m_LimitsBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnEditLimits, this);
			m_AutoAnalyse->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { SaveLastPlan(); });
		}

		columns->Add(box, 2, wxEXPAND | wxTOP | wxRIGHT | wxBOTTOM, FromDIP(8));
	}

	root->Add(columns, 1, wxEXPAND);
	root->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(8));

	/* ------------------------------ Buttons ------------------------------ */
	{
		auto* buttons = new wxBoxSizer(wxHORIZONTAL);
		m_LoadBtn = new wxButton(this, wxID_ANY, "Load plan...");
		m_SaveBtn = new wxButton(this, wxID_ANY, "Save plan...");
		m_ResumeBtn = new wxButton(this, wxID_ANY, "Resume run...");
		m_ResumeBtn->SetToolTip("Continue an interrupted run in its existing folder; frames already saved are skipped.");
		m_OpenFolderBtn = new wxButton(this, wxID_ANY, "Open run folder");
		m_StartBtn = new wxButton(this, wxID_ANY, "Start");
		m_StopBtn = new wxButton(this, wxID_ANY, "Stop");
		m_CloseBtn = new wxButton(this, wxID_ANY, "Close");
		m_CloseBtn->SetToolTip("Hides this window. A running test continues; reopen it from Tools > Camera Test.");

		for (auto* b : { m_LoadBtn, m_SaveBtn, m_ResumeBtn, m_OpenFolderBtn })
			buttons->Add(b, 0, wxRIGHT, FromDIP(4));
		buttons->AddStretchSpacer();
		auto* helpBtn = new wxButton(this, wxID_HELP, "Help");
		helpBtn->SetToolTip("Open the Camera test chapter of the user guide in your web browser.");
		helpBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { HelpLauncher::Open("camera-test", this); });
		buttons->Add(helpBtn, 0, wxRIGHT, FromDIP(12));
		for (auto* b : { m_StartBtn, m_StopBtn, m_CloseBtn })
			buttons->Add(b, 0, wxLEFT, FromDIP(4));

		root->Add(buttons, 0, wxEXPAND | wxALL, FromDIP(8));

		m_LoadBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnLoadPlan, this);
		m_SaveBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnSavePlan, this);
		m_ResumeBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnResume, this);
		m_OpenFolderBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnOpenRunFolder, this);
		m_StartBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnStart, this);
		m_StopBtn->Bind(wxEVT_BUTTON, &cCameraTestDialog::OnStop, this);
		m_CloseBtn->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Close(); });
	}

	// Any edit refreshes the summary
	auto refresh = [this](wxEvent& e) { e.Skip(); if (!m_Updating) CallAfter([this] { UpdateSummary(); }); };
	m_Label->Bind(wxEVT_TEXT, refresh);
	m_FixedExposure->Bind(wxEVT_TEXT, refresh);
	m_OutputDir->Bind(wxEVT_DIRPICKER_CHANGED, refresh);
	m_Frames->Bind(wxEVT_SPINCTRL, refresh);
	m_Frames->Bind(wxEVT_TEXT, refresh);
	m_Discard->Bind(wxEVT_SPINCTRL, refresh);
	m_Delay->Bind(wxEVT_SPINCTRLDOUBLE, refresh);
	m_TempTolerance->Bind(wxEVT_SPINCTRLDOUBLE, refresh);
	m_TempStable->Bind(wxEVT_SPINCTRLDOUBLE, refresh);
	m_TempTimeout->Bind(wxEVT_SPINCTRLDOUBLE, refresh);

	SetSizerAndFit(root);
	SetMinSize(GetSize());
	CentreOnParent();
}

auto cCameraTestDialog::AddLoopRow(CameraTest::Param param, const wxString& spec) -> void
{
	const int row = m_Loops->GetNumberRows();
	m_Loops->AppendRows(1);
	m_Loops->SetCellEditor(row, COL_PARAM, new wxGridCellChoiceEditor(ParamLabels()));
	m_Loops->SetCellValue(row, COL_PARAM, U(CameraTest::InfoFor(param).label));
	m_Loops->SetCellValue(row, COL_VALUES, spec);
	m_Loops->SetReadOnly(row, COL_EXPANDS);
	m_Loops->SetCellTextColour(row, COL_EXPANDS, wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
}

auto cCameraTestDialog::PlanFromControls() const -> CameraTest::Plan
{
	CameraTest::Plan plan{};
	plan.label = S(m_Label->GetValue().Strip(wxString::both));
	plan.output_root = S(m_OutputDir->GetPath());
	plan.notes = S(m_Notes->GetValue());
	plan.frames_per_point = m_Frames->GetValue();
	plan.discard_frames = m_Discard->GetValue();
	plan.delay_between_frames_s = m_Delay->GetValue();
	plan.temperature_tolerance_c = m_TempTolerance->GetValue();
	plan.temperature_stable_min = m_TempStable->GetValue();
	plan.temperature_timeout_min = m_TempTimeout->GetValue();
	plan.analyse_after_run = m_AutoAnalyse->GetValue();

	double fixed{};
	wxString fixedText = m_FixedExposure->GetValue();
	fixedText.Replace(",", ".");
	plan.exposure_ms = fixedText.ToCDouble(&fixed) ? fixed : -1.0;

	for (int r = 0; r < m_Loops->GetNumberRows(); ++r)
	{
		const auto param = CameraTest::ParamFromLabel(S(m_Loops->GetCellValue(r, COL_PARAM)));
		if (!param) continue;
		plan.loops.push_back({ *param, S(m_Loops->GetCellValue(r, COL_VALUES)) });
	}
	return plan;
}

auto cCameraTestDialog::PlanToControls(const CameraTest::Plan& plan) -> void
{
	m_Updating = true;
	m_Label->ChangeValue(U(plan.label));
	if (!plan.output_root.empty())
		m_OutputDir->SetPath(U(plan.output_root));
	m_Notes->ChangeValue(U(plan.notes));
	m_Frames->SetValue(plan.frames_per_point);
	m_Discard->SetValue(plan.discard_frames);
	m_Delay->SetValue(plan.delay_between_frames_s);
	m_TempTolerance->SetValue(plan.temperature_tolerance_c);
	m_TempStable->SetValue(plan.temperature_stable_min);
	m_TempTimeout->SetValue(plan.temperature_timeout_min);
	m_AutoAnalyse->SetValue(plan.analyse_after_run);
	m_FixedExposure->ChangeValue(wxString::FromCDouble(plan.exposure_ms));

	if (m_Loops->GetNumberRows() > 0)
		m_Loops->DeleteRows(0, m_Loops->GetNumberRows());
	for (const auto& l : plan.loops)
		AddLoopRow(l.param, U(l.spec));
	m_Updating = false;

	UpdateSummary();
}

auto cCameraTestDialog::RefreshCamera() -> void
{
	auto camera = m_Hooks.getCamera ? m_Hooks.getCamera() : nullptr;
	m_Caps = CameraTest::QueryCaps(camera.get());

	if (!m_Caps.connected)
	{
		m_Camera->SetLabel("Camera: not connected");
	}
	else
	{
		wxString text = wxString::Format("Camera: %s  S/N %s  -  frame %lu x %lu",
			m_Caps.description.empty() ? wxString("?") : U(m_Caps.description), U(m_Caps.serial), m_Caps.width, m_Caps.height);
		if (m_Caps.max_gain >= 0) text += wxString::Format(",  gain 0..%d", m_Caps.max_gain);
		if (!m_Caps.read_modes.empty())
		{
			text += ",  read modes:";
			for (size_t i = 0; i < m_Caps.read_modes.size(); ++i)
				text += wxString::Format(" %zu=%s", i, U(m_Caps.read_modes[i]));
		}
		m_Camera->SetLabel(text);
		m_Camera->Wrap(FromDIP(560));
	}

	if (m_OutputDir->GetPath().IsEmpty() && m_Hooks.defaultOutputDir)
		m_OutputDir->SetPath(m_Hooks.defaultOutputDir());

	UpdateSummary();
}

auto cCameraTestDialog::UpdateSummary() -> void
{
	const auto plan = PlanFromControls();

	// Per-loop "expands to" column
	bool hasExposureLoop = false;
	for (int r = 0; r < m_Loops->GetNumberRows(); ++r)
	{
		const auto param = CameraTest::ParamFromLabel(S(m_Loops->GetCellValue(r, COL_PARAM)));
		if (!param) { m_Loops->SetCellValue(r, COL_EXPANDS, "choose a parameter"); continue; }
		if (*param == CameraTest::Param::ExposureMS) hasExposureLoop = true;

		std::vector<double> values;
		std::string error;
		wxString text;
		if (!CameraTest::ParseValues(*param, S(m_Loops->GetCellValue(r, COL_VALUES)), values, error))
			text = "? " + U(CameraTest::InfoFor(*param).hint);
		else
		{
			text = wxString::Format("%zu: ", values.size());
			const size_t show = values.size() <= 6 ? values.size() : 3;
			for (size_t i = 0; i < show; ++i)
				text += (i ? ", " : "") + wxString::FromCDouble(values[i], -1);
			if (show < values.size())
				text += wxString(" ... ") + wxString::FromCDouble(values.back(), -1);
		}
		m_Loops->SetCellValue(r, COL_EXPANDS, text);
	}
	m_FixedExposure->Enable(!hasExposureLoop && !IsRunning());

	CameraTest::Expanded expanded{};
	std::string error;

	// Without a camera, validate against "anything goes" limits so the plan can still be prepared.
	auto caps = m_Caps;
	if (!caps.connected)
	{
		caps.max_gain = 1 << 30;
		caps.read_modes.assign(64, std::string());
	}

	if (!CameraTest::Expand(plan, caps, expanded, error))
	{
		m_Summary->SetForegroundColour(*wxRED);
		m_Summary->SetLabel(U(error));
		m_Summary->Wrap(FromDIP(560));
		if (!IsRunning()) m_StartBtn->Disable();
		Layout();
		return;
	}

	m_Summary->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));

	// ~1 s readout+save per frame is a rough guess; the run measures the real value for its ETA.
	const double frameCount = static_cast<double>(expanded.points.size()) * (plan.frames_per_point + plan.discard_frames);
	const double estimate = expanded.total_exposure_s + frameCount * 1.0 + frameCount * plan.delay_between_frames_s;

	wxString text = wxString::Format("%zu points x %d frames = %zu frames.   Exposure time %s, estimated total about %s",
		expanded.points.size(), plan.frames_per_point, expanded.total_frames,
		U(CameraTest::FormatDuration(expanded.total_exposure_s)), U(CameraTest::FormatDuration(estimate)));
	if (expanded.temperature_changes > 0)
		text += wxString::Format(" + %d temperature change(s) (at least %s each)", expanded.temperature_changes,
			U(CameraTest::FormatDuration(plan.temperature_stable_min * 60.0)));
	text += ".";

	if (caps.width && caps.height)
	{
		const double bytes = static_cast<double>(expanded.total_frames) * caps.width * caps.height * 2.0;
		text += wxString::Format("\nDisk space needed about %s", U(CameraTest::FormatBytes(bytes)));

		wxLongLong total, free;
		if (!plan.output_root.empty() && wxGetDiskSpace(U(plan.output_root), &total, &free))
		{
			text += wxString::Format(" (%s free)", U(CameraTest::FormatBytes(free.ToDouble())));
			if (free.ToDouble() < bytes)
				text += "  - NOT ENOUGH SPACE";
		}
		text += ".";
	}
	if (!m_Caps.connected)
		text += "\nConnect the camera to start.";

	m_Summary->SetLabel(text);
	m_Summary->Wrap(FromDIP(560));
	if (!IsRunning()) m_StartBtn->Enable(m_Caps.connected);
	Layout();
}

auto cCameraTestDialog::SetRunningState(bool running) -> void
{
	m_PlanPanel->Enable(!running);
	m_LoadBtn->Enable(!running);
	m_ResumeBtn->Enable(!running);
	m_StartBtn->Enable(!running && m_Caps.connected);
	m_StopBtn->Enable(running);
	m_OpenFolderBtn->Enable(!m_RunDir.empty() || !m_LastRunDir.empty());
	UpdateAnalysisButtons();
	if (!running) UpdateSummary();
}

auto cCameraTestDialog::OnAddLoop(wxCommandEvent&) -> void
{
	// Suggest the first parameter that is not used yet
	std::set<CameraTest::Param> used;
	for (const auto& l : PlanFromControls().loops) used.insert(l.param);
	auto param = CameraTest::Param::ExposureMS;
	for (const auto& p : CameraTest::AllParams())
		if (!used.count(p.param)) { param = p.param; break; }

	wxString spec;
	switch (param)
	{
	case CameraTest::Param::ExposureMS: spec = "log 1 300000 12"; break;
	case CameraTest::Param::TemperatureC: spec = "0"; break;
	case CameraTest::Param::Gain: spec = "0"; break;
	case CameraTest::Param::ReadMode: spec = "0"; break;
	case CameraTest::Param::Repeat: spec = "2"; break;
	}
	AddLoopRow(param, spec);
	UpdateSummary();
}

auto cCameraTestDialog::OnRemoveLoop(wxCommandEvent&) -> void
{
	auto rows = m_Loops->GetSelectedRows();
	int row = rows.IsEmpty() ? m_Loops->GetGridCursorRow() : rows[0];
	if (row < 0 || row >= m_Loops->GetNumberRows()) return;
	m_Loops->DeleteRows(row, 1);
	UpdateSummary();
}

auto cCameraTestDialog::OnMoveLoop(int direction) -> void
{
	auto rows = m_Loops->GetSelectedRows();
	const int row = rows.IsEmpty() ? m_Loops->GetGridCursorRow() : rows[0];
	const int other = row + direction;
	if (row < 0 || other < 0 || other >= m_Loops->GetNumberRows()) return;

	for (int c = COL_PARAM; c <= COL_VALUES; ++c)
	{
		const auto a = m_Loops->GetCellValue(row, c);
		m_Loops->SetCellValue(row, c, m_Loops->GetCellValue(other, c));
		m_Loops->SetCellValue(other, c, a);
	}
	m_Loops->SelectRow(other);
	m_Loops->SetGridCursor(other, COL_VALUES);
	UpdateSummary();
}

auto cCameraTestDialog::OnGridChanged(wxGridEvent& evt) -> void
{
	evt.Skip();
	CallAfter([this] { UpdateSummary(); });
}

auto cCameraTestDialog::OnLoadPlan(wxCommandEvent&) -> void
{
	wxFileDialog dlg(this, "Load camera test plan", m_OutputDir->GetPath(), wxEmptyString,
		"Camera test plan (*.json)|*.json|All files (*.*)|*.*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK) return;

	std::ifstream in(dlg.GetPath().ToStdWstring());
	CameraTest::Plan plan{};
	std::string error;
	try
	{
		const auto j = nlohmann::json::parse(in);
		if (!CameraTest::FromJson(j, plan, error))
		{
			wxMessageBox(U(error), "Load plan", wxICON_ERROR | wxOK, this);
			return;
		}
	}
	catch (const std::exception& e)
	{
		wxMessageBox(wxString("Cannot read the plan: ") + e.what(), "Load plan", wxICON_ERROR | wxOK, this);
		return;
	}

	// Keep the current output folder if the plan's one does not exist on this computer
	if (plan.output_root.empty() || !wxDirExists(U(plan.output_root)))
		plan.output_root = S(m_OutputDir->GetPath());
	PlanToControls(plan);
}

auto cCameraTestDialog::OnSavePlan(wxCommandEvent&) -> void
{
	wxFileDialog dlg(this, "Save camera test plan", m_OutputDir->GetPath(), m_Label->GetValue() + "_plan.json",
		"Camera test plan (*.json)|*.json", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
	if (dlg.ShowModal() != wxID_OK) return;

	std::ofstream out(dlg.GetPath().ToStdWstring());
	out << CameraTest::ToJson(PlanFromControls()).dump(2) << '\n';
	if (!out)
		wxMessageBox("Cannot write " + dlg.GetPath(), "Save plan", wxICON_ERROR | wxOK, this);
}

auto cCameraTestDialog::OnResume(wxCommandEvent&) -> void
{
	wxDirDialog dlg(this, "Choose the run folder to resume", m_OutputDir->GetPath(), wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK) return;

	const auto runDir = S(dlg.GetPath());
	CameraTest::Plan plan{};
	std::string error;
	if (!CameraTest::LoadPlanFromRunDirectory(runDir, plan, error))
	{
		wxMessageBox(U(error), "Resume run", wxICON_ERROR | wxOK, this);
		return;
	}

	// Count the frames already in the manifest (header excluded)
	size_t savedRows = 0;
	{
		wxTextFile manifest;
		if (manifest.Open(wxFileName(dlg.GetPath(), "manifest.csv").GetFullPath()))
			savedRows = manifest.GetLineCount() > 0 ? manifest.GetLineCount() - 1 : 0;
	}

	PlanToControls(plan);

	CameraTest::Expanded expanded{};
	if (!CameraTest::Expand(plan, m_Caps, expanded, error))
	{
		wxMessageBox("This run cannot be resumed with the connected camera:\n" + U(error), "Resume run", wxICON_ERROR | wxOK, this);
		return;
	}

	if (wxMessageBox(wxString::Format("Resume the run in\n%s\n\n%zu of %zu frames are already saved. Continue with the rest?",
		dlg.GetPath(), savedRows, expanded.total_frames), "Resume run", wxICON_QUESTION | wxYES_NO, this) != wxYES)
		return;

	StartRun(runDir);
}

auto cCameraTestDialog::OnOpenRunFolder(wxCommandEvent&) -> void
{
	const auto dir = !m_RunDir.empty() ? m_RunDir : m_LastRunDir;
	if (!dir.empty())
		wxLaunchDefaultApplication(U(dir));
}

auto cCameraTestDialog::OnStart(wxCommandEvent&) -> void
{
	StartRun({});
}

auto cCameraTestDialog::StartRun(const std::string& resumeDir) -> void
{
	if (IsRunning()) return;

	RefreshCamera();
	auto camera = m_Hooks.getCamera ? m_Hooks.getCamera() : nullptr;
	if (!camera || !m_Caps.connected)
	{
		wxMessageBox("The camera is not connected.", "Camera test", wxICON_ERROR | wxOK, this);
		return;
	}

	const auto plan = PlanFromControls();
	CameraTest::Expanded expanded{};
	std::string error;
	if (!CameraTest::Expand(plan, m_Caps, expanded, error))
	{
		wxMessageBox(U(error), "Camera test", wxICON_ERROR | wxOK, this);
		return;
	}

	if (resumeDir.empty())
	{
		const double bytes = static_cast<double>(expanded.total_frames) * m_Caps.width * m_Caps.height * 2.0;
		wxLongLong total, free;
		if (wxGetDiskSpace(U(plan.output_root), &total, &free) && free.ToDouble() < bytes)
		{
			if (wxMessageBox(wxString::Format("The run needs about %s but only %s is free.\nThe run will stop when the disk is full. Start anyway?",
				U(CameraTest::FormatBytes(bytes)), U(CameraTest::FormatBytes(free.ToDouble()))),
				"Camera test", wxICON_WARNING | wxYES_NO, this) != wxYES)
				return;
		}
	}

	wxString reason;
	if (m_Hooks.beginRun && !m_Hooks.beginRun(reason))
	{
		wxMessageBox(reason.IsEmpty() ? wxString("The camera is busy.") : reason, "Camera test", wxICON_WARNING | wxOK, this);
		return;
	}

	std::string runDir = resumeDir;
	if (runDir.empty())
	{
		runDir = CameraTest::CreateRunDirectory(plan, error);
		if (runDir.empty())
		{
			if (m_Hooks.endRun) m_Hooks.endRun(false);
			wxMessageBox(U(error), "Camera test", wxICON_ERROR | wxOK, this);
			return;
		}
	}

	SaveLastPlan();

	m_RunChangesTemperature = std::any_of(plan.loops.begin(), plan.loops.end(),
		[](const CameraTest::Loop& l) { return l.param == CameraTest::Param::TemperatureC; });

	m_Runner = new CameraTest::Runner(this, camera, plan, runDir, !resumeDir.empty());
	if (m_Runner->Create() != wxTHREAD_NO_ERROR || m_Runner->Run() != wxTHREAD_NO_ERROR)
	{
		delete m_Runner;
		m_Runner = nullptr;
		if (m_Hooks.endRun) m_Hooks.endRun(false);
		wxMessageBox("Cannot start the acquisition thread.", "Camera test", wxICON_ERROR | wxOK, this);
		return;
	}

	m_RunDir = runDir;
	m_LastProgress = {};
	m_LastProgress.frames_total = expanded.total_frames;
	m_RunStarted = std::chrono::steady_clock::now();
	m_LogCtrl->Clear();
	m_Gauge->SetValue(0);
	m_Status->SetLabel("Starting...");
	m_PointText->SetLabel(wxEmptyString);
	m_Countdown->SetLabel(wxEmptyString);
	m_Eta->SetLabel(wxEmptyString);
	m_FrameStats->SetLabel(wxEmptyString);
	SetRunningState(true);
}

auto cCameraTestDialog::OnStop(wxCommandEvent&) -> void
{
	if (!m_Runner) return;

	if (wxMessageBox("Stop the camera test?\n\nFrames saved so far are kept, and the run can be continued later with \"Resume run...\".",
		"Camera test", wxICON_QUESTION | wxYES_NO, this) != wxYES)
		return;

	m_Runner->RequestStop();
	m_StopBtn->Disable();
	m_Status->SetLabel("Stopping...");
}

auto cCameraTestDialog::OnClose(wxCloseEvent& evt)
-> void
{
	// The dialog is owned by the main window; closing only hides it so a running test
	// keeps going (and its progress is still shown in the status bar).
	if (!IsRunning())
		SaveLastPlan();

	if (evt.CanVeto())
	{
		Hide();
		evt.Veto();
		return;
	}
	evt.Skip();
}

auto cCameraTestDialog::OnTimer(wxTimerEvent&) -> void
{
	if (!IsRunning()) return;

	const auto& p = m_LastProgress;
	if (p.exposing && p.exposure_s >= 2.0)
	{
		const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_ExposureStarted).count();
		const double left = std::max(0.0, p.exposure_s - elapsed);
		m_Countdown->SetLabel(wxString::Format("Exposure %s left of %s",
			U(CameraTest::FormatDuration(left)), U(CameraTest::FormatDuration(p.exposure_s))));
	}
	else if (!p.exposing)
	{
		m_Countdown->SetLabel(wxEmptyString);
	}

	const double runFor = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_RunStarted).count();
	wxString eta = "Running for " + U(CameraTest::FormatDuration(runFor));
	if (p.eta_s >= 0.0)
		eta += "   -   about " + U(CameraTest::FormatDuration(p.eta_s)) + " left (excluding temperature waits)";
	m_Eta->SetLabel(eta);
}

auto cCameraTestDialog::OnProgress(wxThreadEvent& evt) -> void
{
	if (!IsRunning()) return;

	auto p = evt.GetPayload<CameraTest::Progress>();

	if (p.exposing && (!m_LastProgress.exposing || p.frame_in_point != m_LastProgress.frame_in_point || p.phase != m_LastProgress.phase))
		m_ExposureStarted = std::chrono::steady_clock::now();

	if (p.frame && m_Hooks.showFrame)
		m_Hooks.showFrame(p.frame->data(), p.frame_w, p.frame_h);
	p.frame.reset();

	const int permille = p.frames_total ? static_cast<int>(1000.0 * p.frames_done / p.frames_total) : 0;
	m_Gauge->SetValue(std::clamp(permille, 0, 1000));

	m_Status->SetLabel(U(p.phase));
	m_PointText->SetLabel(wxString::Format("Point %zu of %zu: %s\nFrames saved %zu of %zu%s",
		p.point_index + 1, p.point_count, U(p.point_text), p.frames_done, p.frames_total,
		std::isfinite(p.sensor_temperature_c) ? wxString::Format("   -   sensor %.2f degC", p.sensor_temperature_c) : wxString()));

	if (p.has_frame_stats)
		m_FrameStats->SetLabel(wxString::Format("Last frame: mean %.1f   std %.2f   min %u   max %u\n%s",
			p.last_mean, p.last_std, p.last_min, p.last_max, U(p.last_file)));

	if (m_Hooks.setStatus)
		m_Hooks.setStatus(wxString::Format("Camera test: %zu / %zu frames  -  %s", p.frames_done, p.frames_total, U(p.phase)));

	m_LastProgress = std::move(p);
	Layout();
}

auto cCameraTestDialog::OnLog(wxThreadEvent& evt) -> void
{
	AppendLog(evt.GetString());
}

auto cCameraTestDialog::AppendLog(const wxString& line) -> void
{
	// The rich edit control gets a dark background in dark mode but keeps black as its
	// default text colour, so pick every colour from the actual background.
	const wxColour bg = m_LogCtrl->GetBackgroundColour();
	const bool dark = (0.299 * bg.Red() + 0.587 * bg.Green() + 0.114 * bg.Blue()) < 128.0;

	wxColour fg = dark ? wxColour(230, 230, 230) : wxColour(25, 25, 25);
	if (line.Contains("ERROR") || line.Contains("failed"))
		fg = dark ? wxColour(255, 120, 120) : wxColour(200, 30, 30);
	else if (line.Contains("WARNING"))
		fg = dark ? wxColour(240, 170, 60) : wxColour(170, 95, 0);

	m_LogCtrl->SetDefaultStyle(wxTextAttr(fg, bg));
	m_LogCtrl->AppendText(line + "\n");
}

auto cCameraTestDialog::OnFinished(wxThreadEvent& evt) -> void
{
	if (!m_Runner) return;

	const auto result = evt.GetPayload<CameraTest::Result>();

	m_Runner->Wait();
	delete m_Runner;
	m_Runner = nullptr;

	if (m_Hooks.endRun) m_Hooks.endRun(m_RunChangesTemperature);

	m_LastRunDir = m_RunDir;
	m_RunDir.clear();
	m_LastProgress.exposing = false;
	m_Countdown->SetLabel(wxEmptyString);

	wxString title;
	long icon = wxICON_INFORMATION;
	switch (result.outcome)
	{
	case CameraTest::Outcome::Finished: title = "Camera test finished"; m_Gauge->SetValue(1000); break;
	case CameraTest::Outcome::Stopped:  title = "Camera test stopped"; break;
	case CameraTest::Outcome::Failed:   title = "Camera test failed"; icon = wxICON_ERROR; break;
	}
	m_Status->SetLabel(title);
	if (m_Hooks.setStatus) m_Hooks.setStatus(title + ": " + U(result.message));

	SetRunningState(false);
	RefreshCamera();

	wxString message = U(result.message);
	if (result.outcome == CameraTest::Outcome::Failed)
		message += "\n\nThe frames saved so far are kept. Fix the problem and use \"Resume run...\" to continue.";
	message += "\n\nRun folder:\n" + U(result.run_dir);

	// Analyse what was saved (also for a stopped or failed run: the frames are still useful)
	if (m_AutoAnalyse->GetValue() && result.frames_saved > 0 && !result.run_dir.empty())
	{
		if (StartAnalysis(result.run_dir, false))
			message += "\n\nThe report is being written in the background (report.html in the run folder).";
	}
	wxMessageBox(message, title, icon | wxOK, IsShown() ? static_cast<wxWindow*>(this) : GetParent());
}

auto cCameraTestDialog::LastPlanPath() const -> wxString
{
	const auto dir = wxStandardPaths::Get().GetUserDataDir();
	if (!wxDirExists(dir))
		wxFileName::Mkdir(dir, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
	return wxFileName(dir, "camera_test_last_plan.json").GetFullPath();
}

auto cCameraTestDialog::SaveLastPlan() -> void
{
	std::ofstream out(LastPlanPath().ToStdWstring());
	out << CameraTest::ToJson(PlanFromControls()).dump(2) << '\n';
}

auto cCameraTestDialog::LoadLastPlan() -> void
{
	CameraTest::Plan plan{};
	std::ifstream in(LastPlanPath().ToStdWstring());
	bool loaded = false;
	if (in)
	{
		try
		{
			std::string error;
			loaded = CameraTest::FromJson(nlohmann::json::parse(in), plan, error);
		}
		catch (...) {}
	}

	if (!loaded)
	{
		plan = {};
		plan.loops.push_back({ CameraTest::Param::ExposureMS, "log 1 300000 12" });
	}

	PlanToControls(plan);
}

/* ------------------------------------------------------------------------------------- */
/* Analysis                                                                              */
/* ------------------------------------------------------------------------------------- */

auto cCameraTestDialog::LimitsPath() const -> wxString
{
	const wxFileName exe(wxStandardPaths::Get().GetExecutablePath());
	return wxFileName(exe.GetPath() + wxFILE_SEP_PATH + "src", "camera_test_limits.json").GetFullPath();
}

auto cCameraTestDialog::UpdateAnalysisButtons() -> void
{
	m_AnalyseBtn->Enable(!m_Analysing);
	m_AnalyseBtn->SetLabel(m_Analysing ? "Analysing..." : "Analyse run...");
	m_OpenReportBtn->Enable(!m_Analysing && !m_LastReportPath.empty() && wxFileExists(U(m_LastReportPath)));
}

auto cCameraTestDialog::StartAnalysis(const std::string& runDir, bool openWhenDone) -> bool
{
	if (m_Analysing) return false;
	if (m_AnalysisThread.joinable()) m_AnalysisThread.join();

	m_Analysing = true;
	m_AnalysisCancel = false;
	UpdateAnalysisButtons();

	AppendLog("Analysing " + U(runDir));
	if (m_Hooks.setStatus) m_Hooks.setStatus("Camera test: analysing the run...");

	CameraTestAnalysis::Options options{};
	options.limits_path = S(LimitsPath());

	m_AnalysisThread = std::thread([this, runDir, options, openWhenDone]()
		{
			auto report = std::make_shared<CameraTestAnalysis::Report>();
			std::string error;
			const bool ok = CameraTestAnalysis::Analyze(runDir, options,
				[this](const std::string& s) { CallAfter([this, s] { AppendLog("  " + U(s)); }); },
				&m_AnalysisCancel, *report, error);

			CallAfter([this, ok, error, report, openWhenDone]()
				{
					m_Analysing = false;
					wxString status;
					if (ok)
					{
						m_LastReportPath = report->report_path;
						const char* verdict = report->verdict == CameraTestAnalysis::Verdict::Pass ? "PASS"
							: report->verdict == CameraTestAnalysis::Verdict::Fail ? "FAIL" : "not evaluated (no limits)";
						status = wxString::Format("Camera test report written, result: %s", verdict);
						for (const auto& w : report->warnings)
							AppendLog("  WARNING: " + U(w));
						if (openWhenDone)
							wxLaunchDefaultBrowser(wxFileName::FileNameToURL(wxFileName(U(report->report_path))));
					}
					else
						status = "Camera test analysis failed: " + U(error);

					AppendLog(status);
					if (m_Hooks.setStatus) m_Hooks.setStatus(status);
					UpdateAnalysisButtons();
				});
		});
	return true;
}

auto cCameraTestDialog::OnAnalyseRun(wxCommandEvent&) -> void
{
	const wxString start = !m_LastRunDir.empty() ? U(m_LastRunDir) : m_OutputDir->GetPath();
	wxDirDialog dlg(this, "Choose a camera test run folder (it contains manifest.csv)", start, wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK) return;

	const auto dir = dlg.GetPath();
	if (!wxFileExists(wxFileName(dir, "manifest.csv").GetFullPath()))
	{
		wxMessageBox("This folder has no manifest.csv, so it is not a camera test run folder:\n" + dir,
			"Analyse run", wxOK | wxICON_WARNING, this);
		return;
	}
	if (!m_RunDir.empty() && wxFileName(dir).SameAs(wxFileName(U(m_RunDir))))
	{
		wxMessageBox("This run is still in progress. It is analysed automatically when it ends.",
			"Analyse run", wxOK | wxICON_INFORMATION, this);
		return;
	}
	StartAnalysis(S(dir), true);
}

auto cCameraTestDialog::OnOpenReport(wxCommandEvent&) -> void
{
	if (!m_LastReportPath.empty())
		wxLaunchDefaultBrowser(wxFileName::FileNameToURL(wxFileName(U(m_LastReportPath))));
}

auto cCameraTestDialog::OnEditLimits(wxCommandEvent&) -> void
{
	const auto path = LimitsPath();
	if (!wxFileExists(path))
	{
		std::string error;
		if (!CameraTestAnalysis::WriteLimitsTemplate(S(path), error))
		{
			wxMessageBox("Cannot create the limits file:\n" + U(error), "Limits", wxOK | wxICON_ERROR, this);
			return;
		}
		wxMessageBox("An example limits file was created:\n" + path +
			"\n\nAdd an entry per camera model with its specification. The example entry has made-up values "
			"and does not match any camera.", "Limits", wxOK | wxICON_INFORMATION, this);
	}
	if (!wxLaunchDefaultApplication(path))
		wxLaunchDefaultApplication(wxFileName(path).GetPath());
}
