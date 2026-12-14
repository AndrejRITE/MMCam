#include "cMain.h"

#include "Logging.h"
#include "Profiler.h"

namespace
{
	auto FormatCompactEventCount(unsigned long long value) -> wxString
	{
		struct Unit
		{
			unsigned long long factor;
			const wxChar* suffix;
		};

		static constexpr Unit units[]
		{
			{ 1'000'000'000'000'000'000ull, wxT("Qi") }, // quintillion
			{ 1'000'000'000'000'000ull,     wxT("Qa") }, // quadrillion
			{ 1'000'000'000'000ull,         wxT("T")  }, // trillion
			{ 1'000'000'000ull,             wxT("B")  }, // billion
			{ 1'000'000ull,                 wxT("M")  }, // million
			{ 1'000ull,                     wxT("K")  }  // thousand
		};

		for (std::size_t i = 0; i < sizeof(units) / sizeof(units[0]); ++i)
		{
			if (value < units[i].factor)
				continue;

			double scaled =
				static_cast<double>(value) /
				static_cast<double>(units[i].factor);

			if (scaled >= 999.5 && i > 0)
			{
				scaled =
					static_cast<double>(value) /
					static_cast<double>(units[i - 1].factor);

				if (scaled >= 100.0)
					return wxString::Format(wxT("%.0f%s"), scaled, units[i - 1].suffix);

				if (scaled >= 10.0)
					return wxString::Format(wxT("%.1f%s"), scaled, units[i - 1].suffix);

				return wxString::Format(wxT("%.2f%s"), scaled, units[i - 1].suffix);
			}

			if (scaled >= 100.0)
				return wxString::Format(wxT("%.0f%s"), scaled, units[i].suffix);

			if (scaled >= 10.0)
				return wxString::Format(wxT("%.1f%s"), scaled, units[i].suffix);

			return wxString::Format(wxT("%.2f%s"), scaled, units[i].suffix);
		}

		return wxString::Format(wxT("%llu"), value);
	}
}

wxBEGIN_EVENT_TABLE(cMain, wxFrame)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_FILE_OPEN, cMain::OnOpen)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_FILE_SAVE, cMain::OnSave)
	EVT_CLOSE(cMain::OnExit)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_FILE_QUIT, cMain::OnExit)
	EVT_MENU(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, cMain::OnSingleShotCameraImage)
	EVT_THREAD(MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE, cMain::OnSingleShotCaptureFinished)

	EVT_TIMER(MainFrameVariables::ID::SINGLE_SHOT_EXPOSURE_TIMER, cMain::OnSingleShotExposureTimer)
	EVT_TIMER(MainFrameVariables::ID::CONTINUOUS_EXPOSURE_TIMER, cMain::OnContinuousExposureTimer)

	EVT_MENU(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, cMain::OnStartStopLiveCapturingMenu)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_WINDOW_ENABLE_DARK_MODE, cMain::OnEnableDarkMode)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS, cMain::OnOpenSettings)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, cMain::OnAnnulusButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, cMain::OnCrossHairButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING, cMain::OnValueDisplayingCheck)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS, cMain::OnImageStatisticsDisplayingCheck)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_FPS, cMain::OnLiveViewFPSCheck)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, cMain::OnFWHMButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, cMain::OnFocusCenterButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, cMain::OnGridMeshButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, cMain::OnCircleMeshButton)

	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90, cMain::OnRotateCW90)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90, cMain::OnRotateCCW90)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H, cMain::OnMirrorH)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V, cMain::OnMirrorV)

	EVT_MENU(MainFrameVariables::ID::MENUBAR_WINDOW_FULLSCREEN, cMain::OnFullScreen)
	EVT_MENU(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, cMain::OnStartStopCapturingMenuButton)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_HELP_ABOUT, cMain::OnAbout)
	EVT_MENU(MainFrameVariables::ID::MENUBAR_HELP_APPS_VERSION, cMain::OnApplicationVersion)
	EVT_MAXIMIZE(cMain::OnMaximizeButton)

	/* Detector X */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_DET_X_ABS_TE_CTL, cMain::OnEnterTextCtrlDetectorXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_X_SET_BTN, cMain::OnSetDetectorXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_X_DEC_BTN, cMain::OnDecrementDetectorXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_X_INC_BTN, cMain::OnIncrementDetectorXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_X_CENTER_BTN, cMain::OnCenterDetectorX)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_X_HOME_BTN, cMain::OnHomeDetectorX)
	/* Detector Y */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_DET_Y_ABS_TE_CTL, cMain::OnEnterTextCtrlDetectorYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Y_SET_BTN, cMain::OnSetDetectorYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Y_DEC_BTN, cMain::OnDecrementDetectorYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Y_INC_BTN, cMain::OnIncrementDetectorYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Y_CENTER_BTN, cMain::OnCenterDetectorY)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Y_HOME_BTN, cMain::OnHomeDetectorY)
	/* Detector Z */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_DET_Z_ABS_TE_CTL, cMain::OnEnterTextCtrlDetectorZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Z_SET_BTN, cMain::OnSetDetectorZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Z_DEC_BTN, cMain::OnDecrementDetectorZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Z_INC_BTN, cMain::OnIncrementDetectorZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Z_CENTER_BTN, cMain::OnCenterDetectorZ)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_DET_Z_HOME_BTN, cMain::OnHomeDetectorZ)

	/* Optics X */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_OPT_X_ABS_TE_CTL, cMain::OnEnterTextCtrlOpticsXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_X_SET_BTN, cMain::OnSetOpticsXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_X_DEC_BTN, cMain::OnDecrementOpticsXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_X_INC_BTN, cMain::OnIncrementOpticsXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_X_CENTER_BTN, cMain::OnCenterOpticsX)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_X_HOME_BTN, cMain::OnHomeOpticsX)
	/* Optics Y */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_OPT_Y_ABS_TE_CTL, cMain::OnEnterTextCtrlOpticsYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Y_SET_BTN, cMain::OnSetOpticsYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Y_DEC_BTN, cMain::OnDecrementOpticsYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Y_INC_BTN, cMain::OnIncrementOpticsYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Y_CENTER_BTN, cMain::OnCenterOpticsY)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Y_HOME_BTN, cMain::OnHomeOpticsY)
	/* Optics Z */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_OPT_Z_ABS_TE_CTL, cMain::OnEnterTextCtrlOpticsZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Z_SET_BTN, cMain::OnSetOpticsZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Z_DEC_BTN, cMain::OnDecrementOpticsZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Z_INC_BTN, cMain::OnIncrementOpticsZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Z_CENTER_BTN, cMain::OnCenterOpticsZ)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_OPT_Z_HOME_BTN, cMain::OnHomeOpticsZ)

	/* Aux X */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_AUX_X_ABS_TE_CTL, cMain::OnEnterTextCtrlAuxXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_X_SET_BTN, cMain::OnSetAuxXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_X_DEC_BTN, cMain::OnAuxXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_X_INC_BTN, cMain::OnIncrementAuxXAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_X_CENTER_BTN, cMain::OnCenterAuxX)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_X_HOME_BTN, cMain::OnHomeAuxX)
	/* Aux Y */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_AUX_Y_ABS_TE_CTL, cMain::OnEnterTextCtrlAuxYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Y_SET_BTN, cMain::OnSetAuxYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Y_DEC_BTN, cMain::OnAuxYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Y_INC_BTN, cMain::OnIncrementAuxYAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Y_CENTER_BTN, cMain::OnCenterAuxY)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Y_HOME_BTN, cMain::OnHomeAuxY)
	/* Aux Z */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_SC_AUX_Z_ABS_TE_CTL, cMain::OnEnterTextCtrlAuxZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Z_SET_BTN, cMain::OnSetAuxZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Z_DEC_BTN, cMain::OnAuxZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Z_INC_BTN, cMain::OnIncrementAuxZAbsPos)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Z_CENTER_BTN, cMain::OnCenterAuxZ)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_AUX_Z_HOME_BTN, cMain::OnHomeAuxZ)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_SC_STOP_ALL_BTN, cMain::OnStopAllMotors)

	/* Camera */
	EVT_CHOICE(MainFrameVariables::ID::RIGHT_CAM_MANUFACTURER_CHOICE, cMain::ChangeCameraManufacturerChoice)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_CAM_TEMPERATURE_TXT_CTL, cMain::OnSensorTemperatureChanged)
	EVT_NOTEBOOK_PAGE_CHANGED(MainFrameVariables::ID::RIGHT_CAM_NOTEBOOK, cMain::OnCameraNotebookPageChanged)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_EXPOSURE_TXT_CTL, cMain::ExposureValueChanged)
	EVT_CHOICE(MainFrameVariables::ID::RIGHT_CAM_BINNING_CHOICE, cMain::OnBinningChoice)
	EVT_COMBOBOX(MainFrameVariables::ID::RIGHT_CAM_COLORMAP_COMBOBOX, cMain::OnColormapComboBox)

	EVT_BUTTON(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, cMain::OnSingleShotCameraImage)

	/* ROI */
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_CAM_ROI_CENTRICAL_MODE_CHECK_BOX, cMain::OnCentricalModeROICheckBox)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_ROI_START_X_TXT_CTRL, cMain::OnROITxtCtrls)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_ROI_START_Y_TXT_CTRL, cMain::OnROITxtCtrls)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_ROI_WIDTH_TXT_CTRL, cMain::OnROITxtCtrls)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_ROI_HEIGHT_TXT_CTRL, cMain::OnROITxtCtrls)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_CAM_ROI_REFRESH_BTN, cMain::OnRefreshROISettingsBtn)

	/* Spectroscopy */
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_ENABLE_CHECKBOX, cMain::OnSpectroscopyEnableCheckBox)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL, cMain::OnSpectroscopyTextCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL, cMain::OnSpectroscopyTextCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_CYCLE_COUNT_TXT_CTRL, cMain::OnSpectroscopyTextCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_THRESHOLD_TXT_CTRL, cMain::OnSpectroscopyTextCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_NEIGHBOR_RADIUS_TXT_CTRL, cMain::OnSpectroscopyTextCtrl)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_RESET_BTN, cMain::OnSpectroscopyResetButton)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_EXPORT_BTN, cMain::OnSpectroscopyExportButton)

	/* Postprocessing */
	// Background Subtraction
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_CHECKBOX, cMain::OnBackgroundSubtractionCheckBox)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_LOAD_FILE_BTN, cMain::OnBackgroundSubtractionLoadFileBtn)

	// Flat Field Correction
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_TOOLS_FLAT_FIELD_CORRECTION_CHECKBOX, cMain::OnFlatFieldCorrectionCheckBox)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_TOOLS_HI_GAIN_FLAT_FIELD_LOAD_FILE_BTN, cMain::OnHiGainFlatFieldLoadFileBtn)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_TOOLS_LO_GAIN_FLAT_FIELD_LOAD_FILE_BTN, cMain::OnLoGainFlatFieldLoadFileBtn)

	// Median Filtering
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_TOOLS_MEDIAN_BLUR_CHECKBOX, cMain::OnMedianBlueCheckBox)

	/* Histogram */
	EVT_TEXT(MainFrameVariables::ID::HISTOGRAM_LEFT_BORDER_TXT_CTRL, cMain::OnHistogramLeftBorderPosChanged)
	EVT_TEXT(MainFrameVariables::ID::HISTOGRAM_RIGHT_BORDER_TXT_CTRL, cMain::OnHistogramRightBorderPosChanged)

	/* Tools */
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_TOOLS_CROSSHAIR_AVERAGING_WIDTH_TXT_CTRL, cMain::OnCrossHairAveragingWidthTxtCtrl)
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_TOOLS_CROSSHAIR_ADAPTIVE_SCALING_CHECKBOX, cMain::OnCrossHairAdaptiveScalingCheckBox)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_TOOLS_GRID_MESH_STEP_TXT_CTRL, cMain::OnGridMeshTxtCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_TOOLS_CIRCLE_MESH_STEP_TXT_CTRL, cMain::OnCircleMeshTxtCtrl)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_CROSS_HAIR_POS_X_TXT_CTRL, cMain::OnXPosCrossHairTextCtrl)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_CAM_CROSS_HAIR_POS_Y_TXT_CTRL, cMain::OnYPosCrossHairTextCtrl)

	/* Annulus */
	EVT_TEXT(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_CENTER_X_TXT_CTRL, cMain::OnAnnulusTxtCtrl)
	EVT_TEXT(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_CENTER_Y_TXT_CTRL, cMain::OnAnnulusTxtCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_R1_TXT_CTRL, cMain::OnAnnulusTxtCtrl)
	EVT_TEXT_ENTER(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_R2_TXT_CTRL, cMain::OnAnnulusTxtCtrl)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_ADD_TO_LIST_BTN, cMain::OnAddAnnulusButton)
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_REMOVE_FROM_LIST_BTN, cMain::OnRemoveAnnulusButton)
	EVT_LIST_COL_BEGIN_DRAG(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_LIST_CTRL, cMain::OnColBeginDrag)
	EVT_LIST_ITEM_SELECTED(MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_LIST_CTRL, cMain::OnAnnulusItemSelected)

	/* Set Out Folder */
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_MT_OUT_FLD_BTN, cMain::OnSetOutDirectoryBtn)
	/* First Stage */
	EVT_CHOICE(MainFrameVariables::ID::RIGHT_MT_FIRST_STAGE_CHOICE, cMain::OnFirstStageChoice)
	/* Second Stage */
	EVT_CHOICE(MainFrameVariables::ID::RIGHT_MT_SECOND_STAGE_CHOICE, cMain::OnSecondStageChoice)
	/* Generate Report */
	EVT_BUTTON(MainFrameVariables::ID::RIGHT_MY_GENERATE_REPORT_BTN, cMain::OnGenerateReportBtn)
	/* Start Capturing */
	EVT_TOGGLEBUTTON(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, cMain::OnStartStopCapturingTglButton)
	/* Start\Stop Live Capturing */
	EVT_TOGGLEBUTTON(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, cMain::OnStartStopLiveCapturingTglBtn)
	EVT_CHECKBOX(MainFrameVariables::ID::RIGHT_CAM_SAVE_LIVE_IMAGES_CHECKBOX, cMain::OnSaveCapturedImagesCheckBox)

	/* Live Capturing */
	EVT_THREAD(MainFrameVariables::ID::THREAD_LIVE_CAPTURING, cMain::LiveCapturingThread)
	/* Progress */
	EVT_THREAD(MainFrameVariables::ID::THREAD_PROGRESS_CAPTURING, cMain::UpdateProgress)
	/* Temperature checking */
	EVT_THREAD(MainFrameVariables::ID::THREAD_TEMPERATURE, cMain::OnTemperatureUpdate)
	/* Stage moves */
	EVT_THREAD(MainFrameVariables::ID::THREAD_MOTOR_MOVE_FINISHED, cMain::OnMotorMoveFinished)
	EVT_THREAD(MainFrameVariables::ID::THREAD_STOP_ALL_FINISHED, cMain::OnStopAllMotorsFinished)

wxEND_EVENT_TABLE()

cMain::cMain(const wxString& title_) 
	: wxFrame(NULL, wxID_ANY, title_), m_AppName(title_)
{
#ifndef _DEBUG
	wxBusyCursor busy;
#endif // !_DEBUG

	m_InitializationFilePath = m_AppName + ".ini";

	wxArtProvider::Push(new wxMaterialDesignArtProvider);

	CreateMainFrame();

	InitDefaultStateWidgets();

	SetIcon(logo_xpm);

	/* Creating, but not showing ProgressBar */
	CreateProgressBar();
	//m_ProgressBar->SetIcon(logo_xpm);

	CenterOnScreen();

	// Maximize application's window
	Maximize();
#ifndef _DEBUG
#endif // !_DEBUG

	Show();

	// Open Settings Menu
	{
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS);
		ProcessEvent(artEvt);
	}

#ifdef _DEBUG

#ifdef OPEN
	// Press Open Button
	{
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_FILE_OPEN);
		ProcessEvent(artEvt);
	}
#endif // DEBUG_OPEN

	// Press Set Out Dir Button
	{
		wxCommandEvent artEvt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_MT_OUT_FLD_BTN);
		ProcessEvent(artEvt);
	}

#ifdef ANNULUS
	// Press Enable Annulus Button
	{
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING);
		ProcessEvent(artEvt);
	}

	// Press Add Annulus Button
	{
		wxCommandEvent artEvt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_ADD_TO_LIST_BTN);
		ProcessEvent(artEvt);
	}
#endif // DEBUG_ANNULUS

#ifdef ROI_CHECK
	// Set desired ROI
	{
		{
			m_CameraROIToolsControls->centricalMode->SetValue(false);

			wxCommandEvent artEvt(wxEVT_CHECKBOX, MainFrameVariables::ID::RIGHT_CAM_ROI_CENTRICAL_MODE_CHECK_BOX);
			ProcessEvent(artEvt);
		}

		m_CameraROIToolsControls->startX_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_OutputImageSize.GetWidth() / 5, 0));
		m_CameraROIToolsControls->startY_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_OutputImageSize.GetHeight() / 5, 0));

		m_CameraROIToolsControls->width_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_OutputImageSize.GetWidth() / 2, 0));
		m_CameraROIToolsControls->height_px->SetValue(CameraPreviewVariables::CreateStringWithPrecision(m_OutputImageSize.GetHeight() / 2, 0));
	}

#endif // ROI_CHECK

#ifdef BACKGROUND_SUBTRACTION
	{
		m_CameraControlNotebook->SetSelection(MainFrameVariables::CameraControlNotebookPage::POSTPROCESSING);
		m_BackgroundSubtractionCheckBox->SetValue(true);

		wxCommandEvent artEvt(wxEVT_CHECKBOX, MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_CHECKBOX);
		ProcessEvent(artEvt);
	}

	// Capture Single Shot Image
	{
		wxCommandEvent artEvt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN);
		ProcessEvent(artEvt);
	}

#endif // BACKGROUND_SUBTRACTION


	// Press Generate Button
	{
		//wxCommandEvent artEvt(wxEVT_BUTTON, MainFrameVariables::ID_RIGHT_MY_GENERATE_REPORT_BTN);
		//ProcessEvent(artEvt);
	}
#endif // _DEBUG
	{
		//m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
		//wxCommandEvent art_start_live_capturing(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID_RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
		//ProcessEvent(art_start_live_capturing);
	}

	// Open Help Window
#ifdef _DEBUG
	{
		//wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_HELP_ABOUT);
		//ProcessEvent(artEvt);
	}
#endif // _DEBUG

	ReLayoutRightPanel();

	SetMinClientSize(wxSize(800, 600));
}

void cMain::CreateMainFrame()
{
	InitComponents();
	ReadInitializationFile();

	CreateMenuBarOnFrame();
	CreateVerticalToolBar();
	CreateHorizontalToolBar();
	CreateStatusBarOnFrame();
	CreateLeftAndRightSide();

	InitializeAboutHTML();
	UpdateDefaultWidgetParameters();
}

void cMain::InitComponents()
{
	auto hProcess = GetCurrentProcess();
	auto oldContext = GetDpiAwarenessContextForProcess(hProcess);

	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
	{
		/* Settings Frame */
		m_Settings = std::make_unique<cSettings>(this);
		m_Settings->SetIcon(logo_xpm);
		/* Measurement */
		m_FirstStage = std::make_unique<MainFrameVariables::MeasurementStage>();
		//m_SecondStage = std::make_unique<MainFrameVariables::MeasurementStage>();
	}

	// Restore the previous DPI awareness
	SetProcessDpiAwarenessContext(oldContext);

	InitLogging();
}

auto cMain::InitializeAboutHTML() -> void
{
	// The user guide is a static web site in the "Help" folder next to the executable and
	// opens in the default browser (see HelpLauncher.h); the menu item is enabled when present.
	m_MenuBar->menu_help->Enable(MainFrameVariables::ID::MENUBAR_HELP_ABOUT, HelpLauncher::IsAvailable());
}

void cMain::CreateMenuBarOnFrame()
{
	m_MenuBar = std::make_unique<MainFrameVariables::MenuBar>();
	this->SetMenuBar(m_MenuBar->menu_bar);

	auto initBitmapSize = wxSize(16, 16);

	m_IsDark = wxSystemSettings::GetAppearance().IsDark();
	m_DefaultCellColor = m_DefaultAppearanceColor;
	m_DefaultCellColor = m_IsDark ? 
		wxColour(255 - m_DefaultCellColor.GetRed(), 255 - m_DefaultCellColor.GetGreen(), 255 - m_DefaultCellColor.GetBlue()) :
		m_DefaultCellColor;

	auto color = m_IsDark ? wxColour(200, 200, 200) : wxColour(0, 0, 0);

	// File Menu
	{
		// Open
		{
			auto itemID = MainFrameVariables::ID::MENUBAR_FILE_OPEN;
			auto item = new wxMenuItem(m_MenuBar->menu_file, itemID, "Open\tCtrl+O");

			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_FILE_OPEN;
				auto client = wxART_CLIENT_MATERIAL_ROUND;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_file->Append(item);
		}

		// Save
		{
			auto itemID = MainFrameVariables::ID::MENUBAR_FILE_SAVE;
			auto item = new wxMenuItem(m_MenuBar->menu_file, itemID, "Save\tCtrl+S");

			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_SAVE;
				auto client = wxART_CLIENT_MATERIAL_ROUND;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_file->Append(item);
		}

		m_MenuBar->menu_file->AppendSeparator();

		// Quit
		{
			auto itemID = MainFrameVariables::ID::MENUBAR_FILE_QUIT;
			auto item = new wxMenuItem(m_MenuBar->menu_file, itemID, "Quit\tCtrl+Q");

			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_CLOSE;
				auto client = wxART_CLIENT_MATERIAL_ROUND;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_file->Append(item);
		}
		//m_MenuBar->menu_file->Append(MainFrameVariables::ID::MENUBAR_FILE_QUIT, wxT("Quit\tCtrl+Q"));
	}
	// Append File Menu to the Menu Bar
	m_MenuBar->menu_bar->Append(m_MenuBar->menu_file, wxT("&File"));

	// Edit Menu
	{
		// Single Shot
		{
			auto itemID = MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN;
			auto item = new wxMenuItem(m_MenuBar->menu_edit, itemID, "Single Shot\tS");

			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_CAMERA_SPARKLES;
				auto client = wxART_CLIENT_FLUENTUI_FILLED;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_edit->Append(item);
			m_MenuBar->menu_edit->Enable(itemID, false);
		}

		m_MenuBar->menu_edit->AppendCheckItem(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, wxT("Start Live\tL"));
		m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, false);


		m_MenuBar->menu_edit->AppendCheckItem(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, wxT("Start Measurement\tM"));
		m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);

		m_MenuBar->menu_edit->AppendSeparator();

		// Settings
		{
			auto item = new wxMenuItem(m_MenuBar->menu_edit, MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS, "Settings\tF2");

			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_SETTINGS;
				auto client = wxART_CLIENT_FLUENTUI_FILLED;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_edit->Append(item);
		}
	}
	// Append Edit Menu to the Menu Bar
	m_MenuBar->menu_bar->Append(m_MenuBar->menu_edit, wxT("&Edit"));

	// Tools
	{
		CreateTransformationMenu(initBitmapSize, color);

		// Intensity Profile SubMenu
		{
			m_MenuBar->submenu_intensity_profile->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, wxT("Crosshair\tC"));
			m_MenuBar->submenu_intensity_profile->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, false);

			wxMenuItem* item = new wxMenuItem
			(
				m_MenuBar->menu_tools,
				wxID_ANY,
				"Intensity Profile",
				wxEmptyString,
				wxITEM_NORMAL,
				m_MenuBar->submenu_intensity_profile
			);

			// Setting a bitmap to the Flip menu item
			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_TOOLBOX;
				auto client = wxART_CLIENT_FLUENTUI_FILLED;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			m_MenuBar->menu_tools->Append(item);
		}


		// Annulus
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, wxT("Annulus Displaying\tA"));
		m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, false);

		// Circle Mesh
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, wxT("Circle Mesh Displaying\tCtrl+C"));
		m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, false);

		// Focus Center
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, wxT("Focus Center Displaying\tCtrl+F"));
		m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, false);

		// FWHM
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, wxT("FWHM Displaying\tF"));
		m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, false);

		// Copy the spot analysis (FWHM, HEW, D4sigma, ...) as tab-separated text
		m_MenuBar->menu_tools->Append(MainFrameVariables::ID::MENUBAR_TOOLS_COPY_SPOT_ANALYSIS, wxT("Copy Spot Analysis\tCtrl+Shift+C"));
		Bind(wxEVT_MENU, [this](wxCommandEvent&)
			{
				if (!m_CamPreview || !m_CamPreview->CopySpotAnalysis())
					SetStatusText("No spot analysis to copy: open or capture an image with a visible spot first.");
				else
					SetStatusText("Spot analysis copied to the clipboard (tab-separated).");
			}, MainFrameVariables::ID::MENUBAR_TOOLS_COPY_SPOT_ANALYSIS);

		// Grid Mesh
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, wxT("Grid Mesh Displaying\tCtrl+G"));
		m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, false);

		m_MenuBar->menu_tools->AppendSeparator();

		// Unattended camera characterisation (exposure / temperature / gain loops)
		m_MenuBar->menu_tools->Append(MainFrameVariables::ID::MENUBAR_TOOLS_CAMERA_TEST, wxT("Camera Test...\tCtrl+T"),
			wxT("Run an unattended series of exposures (exposure, temperature, gain loops) and save the raw frames."));
		Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenCameraTestDialog(); }, MainFrameVariables::ID::MENUBAR_TOOLS_CAMERA_TEST);

		m_MenuBar->menu_tools->AppendSeparator();

		// Append Value Displaying Check
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING, wxT("Value Displaying\tV"));

		// Image Statistics Check
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS, wxT("Image Statistics"));

		// Live View FPS
		m_MenuBar->menu_tools->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_FPS, wxT("FPS"));
	}

	// Append Tools Menu to the Menu Bar
	m_MenuBar->menu_bar->Append(m_MenuBar->menu_tools, wxT("&Tools"));

	// Window Menu
	{
		m_MenuBar->menu_window->AppendCheckItem(MainFrameVariables::ID::MENUBAR_WINDOW_ENABLE_DARK_MODE, wxT("Dark Mode"));
		
		auto item = new wxMenuItem
		(
			m_MenuBar->menu_window,
			MainFrameVariables::ID::MENUBAR_WINDOW_FULLSCREEN,
			"Full screen mode\tF11",
			"Minimize/Maximize the main window."
		);

		// Setting a bitmap to the Binning menu item
		{
			wxVector<wxBitmap> bitmaps;
			auto bitmap = wxART_MAXIMIZE;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;

			for (auto i{ 0 }; i < 3; ++i)
				bitmaps.push_back
				(
					wxMaterialDesignArtProvider::GetBitmap
					(
						bitmap,
						client,
						wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
						color
					)
				);

			item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
		}

		m_MenuBar->menu_window->Append(item);
	}
	//m_MenuBar->menu_window->Append(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN, wxT("Full screen mode\tF11"), wxEmptyString, wxITEM_CHECK);
	// Append Window Menu to the Menu Bar
	m_MenuBar->menu_bar->Append(m_MenuBar->menu_window, wxT("&Window"));

	// Help Menu
	{
		{
			auto item = new wxMenuItem
			(
				m_MenuBar->menu_help,
				MainFrameVariables::ID::MENUBAR_HELP_ABOUT,
				"MMCam Help\tF1",
				"Open the user guide in your web browser"
			);

			// Setting a bitmap to the Binning menu item
			{
				wxVector<wxBitmap> bitmaps;
				auto bitmap = wxART_BOOK_QUESTION_MARK;
				auto client = wxART_CLIENT_FLUENTUI_FILLED;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(initBitmapSize.GetWidth() + i * initBitmapSize.GetWidth(), initBitmapSize.GetHeight() + i * initBitmapSize.GetHeight()),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}

			item->Enable(false);

			m_MenuBar->menu_help->Append(item);
		}

		// Application Version
		{
			auto id = MainFrameVariables::ID::MENUBAR_HELP_APPS_VERSION;
			wxMenuItem* item = new wxMenuItem
			(
				m_MenuBar->menu_help,
				id,
				"Application Version"
			);

			// Setting a bitmap to the Close menu item
			{
				wxVector<wxBitmap> bitmaps;
				auto startSize = 16;
				auto bitmap = wxART_INFO;
				auto client = wxART_CLIENT_MATERIAL_ROUND;

				for (auto i{ 0 }; i < 3; ++i)
					bitmaps.push_back
					(
						wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							wxSize(startSize + i * startSize, startSize + i * startSize),
							color
						)
					);

				item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
			}
			m_MenuBar->menu_help->Append(item);
		}

	}
	//m_MenuBar->menu_help->Append(MainFrameVariables::ID_MENUBAR_HELP_ABOUT, wxT("About MMCam\tF1"));
	m_MenuBar->menu_bar->Append(m_MenuBar->menu_help, wxT("&Help"));
}

void cMain::InitDefaultStateWidgets()
{
	wxString 
		defaultAbsoluteValueStr{ CameraPreviewVariables::CreateStringWithPrecision(0.0, m_DecimalDigits) }, 
		defaultRelativeValueStr{ CameraPreviewVariables::CreateStringWithPrecision(m_Config->default_motors_step_first_tab, m_DecimalDigits) };

	/* Detector Widgets */
	{
		/* X */
		{
			m_Detector[0].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Detector[0].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_X_Detector->DisableAllControls();
		}
		/* Y */
		{
			m_Detector[1].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Detector[1].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Y_Detector->DisableAllControls();
		}
		/* Z */
		{
			m_Detector[2].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Detector[2].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Z_Detector->DisableAllControls();
		}
	}
	
	defaultRelativeValueStr = CameraPreviewVariables::CreateStringWithPrecision(m_Config->default_motors_step_second_tab, m_DecimalDigits);
	
	/* Optics Widgets */
	{
		/* X */
		{
			m_Optics[0].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Optics[0].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_X_Optics->DisableAllControls();
		}
		/* Y */
		{
			m_Optics[1].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Optics[1].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Y_Optics->DisableAllControls();
		}
		/* Z */
		{
			m_Optics[2].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Optics[2].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Z_Optics->DisableAllControls();
		}
	}

	defaultRelativeValueStr = CameraPreviewVariables::CreateStringWithPrecision(m_Config->default_motors_step_third_tab, m_DecimalDigits);

	/* Aux Widgets */
	{
		/* X */
		{
			m_Aux[0].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Aux[0].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_X_Optics->DisableAllControls();
		}
		/* Y */
		{
			m_Aux[1].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Aux[1].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Y_Optics->DisableAllControls();
		}
		/* Z */
		{
			m_Aux[2].absolute_text_ctrl->ChangeValue(defaultAbsoluteValueStr);
			m_Aux[2].relative_text_ctrl->ChangeValue(defaultRelativeValueStr);
			//m_Z_Optics->DisableAllControls();
		}
	}

	/* Disabling Measurement Controls */
	{
		//m_OutDirTextCtrl->Disable();
		//m_OutDirBtn->Disable();

		wxString defaultStartStr{ CameraPreviewVariables::CreateStringWithPrecision(0.0, m_DecimalDigits) }, defaultStepStr{ CameraPreviewVariables::CreateStringWithPrecision(0.1, m_DecimalDigits) }, defaultFinishStr{ CameraPreviewVariables::CreateStringWithPrecision(24.0, m_DecimalDigits) };
		//float default_start{ 0.0f }, default_step{ 0.1f }, default_finish{ 24.0f };

		/* First Stage */
		{
			m_FirstStage->start->ChangeValue(defaultStartStr);
			m_FirstStage->step->ChangeValue(defaultStepStr);
			m_FirstStage->finish->ChangeValue(defaultFinishStr);
			m_FirstStage->EnableAllControls(false);
		}
		/* Second Stage */
		{
			//m_SecondStage->start->ChangeValue(wxString::Format(wxT("%.3f"), default_start));
			//m_SecondStage->step->ChangeValue(wxString::Format(wxT("%.3f"), default_step));
			//m_SecondStage->finish->ChangeValue(wxString::Format(wxT("%.3f"), default_finish));
			//m_SecondStage->DisableAllControls();
		}
		/* Start Capturing */
		m_StartStopMeasurementTglBtn->Disable();
		m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);
	}

	UpdateMotorTabNamesAndStageChoices();
}

void cMain::CreateLeftAndRightSide()
{
	// Frame-level sizer holds the OUTER splitter:
	auto* frameSizer = new wxBoxSizer(wxVERTICAL);
	auto* leftSizer = new wxBoxSizer(wxHORIZONTAL);
	auto* rightSizer = new wxBoxSizer(wxVERTICAL);
	auto* bottomSizer = new wxBoxSizer(wxVERTICAL);

	SetSizer(frameSizer);

	if (m_HorizontalToolBar && m_HorizontalToolBar->tool_bar)
	{
		if (m_HorizontalToolBar->tool_bar->GetParent() != this)
			m_HorizontalToolBar->tool_bar->Reparent(this);

		frameSizer->Add(m_HorizontalToolBar->tool_bar, 0, wxEXPAND);
	}

	// OUTER splitter: splits Top(Left+Right) vs Bottom
	m_MainSplitter = new wxSplitterWindow
	(
		this, 
		wxID_ANY, 
		wxDefaultPosition, 
		wxDefaultSize,
		wxSP_LIVE_UPDATE | wxSP_3D | wxSP_BORDER
	);

	m_MainSplitter->SetMinimumPaneSize(100);   // avoid collapsing panes
	m_MainSplitter->SetSashGravity(1.0);      // keep ~80% for the top on resize

	// ----- TOP part: an INNER splitter that splits Left vs Right -----
	m_TopSplitter = new wxSplitterWindow
	(
		m_MainSplitter, 
		wxID_ANY, 
		wxDefaultPosition, 
		wxDefaultSize,
		wxSP_LIVE_UPDATE | wxSP_3D | wxSP_BORDER
	);

	m_TopSplitter->SetMinimumPaneSize(350);
	m_TopSplitter->SetSashGravity(1.0);       // keep both sides balanced

	m_LeftPanel = new wxPanel(m_TopSplitter);

	// Vertical Toolbar
	if (m_VerticalToolBar && m_VerticalToolBar->tool_bar->GetParent() != m_LeftPanel)
		m_VerticalToolBar->tool_bar->Reparent(m_LeftPanel);
	leftSizer->Add(m_VerticalToolBar->tool_bar, 0, wxEXPAND);

	// Left container panel
	m_LeftPanel->SetSizer(leftSizer);

	// Right container (scrolled) — reuse your member so existing code still works
	m_RightSidePanel = new wxScrolledWindow
	(
		m_TopSplitter, 
		wxID_ANY, 
		wxDefaultPosition, 
		wxDefaultSize,
		wxVSCROLL | wxHSCROLL | wxBORDER_NONE
	);

	m_RightSidePanel->SetScrollRate(8, 8);
	m_RightSidePanel->SetSizer(rightSizer);
	CreateRightSide(m_RightSidePanel, rightSizer);               // your existing builder

	CreateLeftSide(m_LeftPanel, leftSizer);                 // your existing builder

	// Split Left vs Right (vertical sash)
	// Choose an initial sash position that fits your UI
	// A negative sash position is measured from the right edge, i.e. it fixes the width of the
	// right (controls) pane. Previously the pane got whatever was left of the frame's default size
	// after 600 px, which was too narrow and clipped the controls.
	{
		const int scrollBarW = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, m_RightSidePanel);
		const int rightPaneW = std::max(FromDIP(380), rightSizer->GetMinSize().GetWidth() + scrollBarW + FromDIP(4));
		m_TopSplitter->SplitVertically(m_LeftPanel, m_RightSidePanel, -rightPaneW);
	}

	// ----- BOTTOM part: a simple panel built by your existing function -----
	m_BottomPanel = new wxPanel(m_MainSplitter);
	m_BottomPanel->SetSizer(bottomSizer);
	const int border = FromDIP(5);
	CreateBottomPanel(bottomSizer, border);    // you already have this

	// OUTER split: Top(=inner splitter) vs Bottom
	// Negative position = height of the bottom (histogram) pane
	m_MainSplitter->SplitHorizontally(m_TopSplitter, m_BottomPanel, -FromDIP(150));

	// Put the OUTER splitter into the frame sizer and lay out
	frameSizer->Add(m_MainSplitter, 1, wxEXPAND);
	Layout();
	// The split above happened before the frame had its size; set the histogram pane height now
	m_MainSplitter->SetSashPosition(-FromDIP(150));
}

void cMain::CreateLeftSide(wxWindow* parent, wxSizer* left_side_sizer)
{
	auto* vertSizer = new wxBoxSizer(wxVERTICAL);
	left_side_sizer->Add(vertSizer, 1, wxEXPAND);

	m_LeftPreviewSplitter = new wxSplitterWindow
	(
		parent,
		wxID_ANY,
		wxDefaultPosition,
		wxDefaultSize,
		wxSP_LIVE_UPDATE | wxSP_3D | wxSP_BORDER
	);

	m_LeftPreviewSplitter->SetMinimumPaneSize(FromDIP(120));
	m_LeftPreviewSplitter->SetSashGravity(1.0);

	vertSizer->Add(m_LeftPreviewSplitter, 1, wxEXPAND);

	m_CamPreviewPane = new wxPanel(m_LeftPreviewSplitter);
	auto* camPreviewSizer = new wxBoxSizer(wxVERTICAL);
	m_CamPreviewPane->SetSizer(camPreviewSizer);

	auto input_args = std::make_unique<CameraPreviewVariables::InputPreviewPanelArgs>
		(
			m_CamPreviewPane,
			camPreviewSizer,
			m_CameraTabControls->crossHairPosXTxtCtrl.get(),
			m_CameraTabControls->crossHairPosYTxtCtrl.get(),
			m_ToolsControls->annulusCenterXTxtCtrl.get(),
			m_ToolsControls->annulusCenterYTxtCtrl.get(),
			m_ToolsControls->annulusR1TxtCtrl.get(),
			m_ToolsControls->annulusR2TxtCtrl.get(),
			m_StatusBar.get()
		);

	m_CamPreview = std::make_unique<cCamPreview>(std::move(input_args));
	// Dragging a mesh centre on the preview updates the X / Y boxes of that mesh
	m_CamPreview->SetMeshCentreChangedHandler([this](cCamPreview::MeshKind kind, wxPoint)
		{
			ShowMeshCentreInControls(kind);
		});

	m_SpectroscopyHistogramPanel = std::make_unique<cSpectroscopyHistogramPanel>
		(
			m_LeftPreviewSplitter,
			nullptr,
			m_DefaultWidgetsColor,
			m_StatusBar.get(),
			1
		);

	m_SpectroscopyHistogramPanel->Hide();

	if (m_SpectroscopyEnabled)
	{
		UpdateSpectroscopyPreviewLayout();
	}
	else
	{
		m_LeftPreviewSplitter->Initialize(m_CamPreviewPane);
	}
}

void cMain::CreateRightSide(wxWindow* parent, wxSizer* right_side_sizer)
{
	CreateSteppersControl(parent, right_side_sizer);
	
	CreateCameraControls(parent, right_side_sizer);
	
	CreateTools(parent, right_side_sizer);

	CreateMeasurement(parent, right_side_sizer);
}

auto cMain::CreateBottomPanel(wxSizer* sizer, const int borderSize) -> void
{
	auto parent = sizer->GetContainingWindow();

	m_LeftHistogramRange = std::make_unique<wxTextCtrl>(parent, MainFrameVariables::ID::HISTOGRAM_LEFT_BORDER_TXT_CTRL);
	m_LeftHistogramRange->Hide();
	m_RightHistogramRange = std::make_unique<wxTextCtrl>(parent, MainFrameVariables::ID::HISTOGRAM_RIGHT_BORDER_TXT_CTRL);
	m_RightHistogramRange->Hide();

	// Histogram Panel
	m_HistogramPanel = std::make_unique<cHistogramPanel>
		(
			parent,
			sizer,
			m_LeftHistogramRange.get(),
			m_RightHistogramRange.get(),
			borderSize
		);

	m_HistogramPanel->Hide();
}

auto cMain::CreateStatusBarOnFrame() -> void
{
	m_StatusBar = std::make_unique<wxStatusBar>(this, wxID_ANY);
	SetStatusBar(m_StatusBar.get());
}

auto cMain::CreateDetectorPage
(
	wxWindow* parent,
	const wxSize& absoluteTxtCtrlSize, 
	const wxSize& relativeTxtCtrlSize,
	const wxSize& setBtnSize,
	const wxSize& incrementDecrementBtnSize,
	const wxBitmap& centerBitmap,
	const wxBitmap& homeBitmap
) -> wxWindow*
{

	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);
	auto defaultText = CameraPreviewVariables::CreateStringWithPrecision(123.456789, m_DecimalDigits);
	{
		/* Detector X */
		wxSizer* const x_detector = new wxStaticBoxSizer(wxHORIZONTAL, page, "&X");
		x_detector->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Detector[0].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Detector[0].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Detector[0].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Detector[0].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Detector[0].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_detector->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Detector[0].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[0].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Detector[0].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_DET_X_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Detector[0].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[0].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Detector[0].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Detector[0].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Detector[0].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_detector->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}


			/* Global positioning controls */
			{
				m_Detector[0].center_btn = new wxBitmapButton
				(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize
				);

				m_Detector[0].center_btn->SetToolTip(wxT("Go to the center position of motor"));

				m_Detector[0].home_btn = new wxBitmapButton
				(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_X_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize
				);
				m_Detector[0].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Detector[0].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Detector[0].home_btn, 0, wxALIGN_CENTER);

				x_detector->Add(jump_sizer, 0, wxALIGN_CENTER);

			}
		}
		x_detector->AddStretchSpacer();
		sizerPage->Add(x_detector, 0, wxEXPAND);

		/* Detector Y */
		wxSizer* const y_detector = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Y");
		y_detector->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Detector[1].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Detector[1].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Detector[1].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Detector[1].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Detector[1].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_detector->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Detector[1].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[1].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Detector[1].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_DET_Y_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Detector[1].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[1].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Detector[1].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Detector[1].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Detector[1].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_detector->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}


			/* Global positioning controls */
			{
				m_Detector[1].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[1].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Detector[1].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Y_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[1].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Detector[1].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Detector[1].home_btn, 0, wxALIGN_CENTER);

				y_detector->Add(jump_sizer, 0, wxALIGN_CENTER);

			}
		}
		y_detector->AddStretchSpacer();
		sizerPage->Add(y_detector, 0, wxEXPAND);

		/* Detector Z */
		wxSizer* const z_detector = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Z");
		z_detector->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Detector[2].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Detector[2].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Detector[2].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Detector[2].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Detector[2].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_detector->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Detector[2].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[2].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Detector[2].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_DET_Z_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Detector[2].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[2].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Detector[2].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Detector[2].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Detector[2].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_detector->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}


			/* Global positioning controls */
			{
				m_Detector[2].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[2].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Detector[2].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_DET_Z_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Detector[2].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Detector[2].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Detector[2].home_btn, 0, wxALIGN_CENTER);

				z_detector->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		z_detector->AddStretchSpacer();
		sizerPage->Add(z_detector, 0, wxEXPAND);
	}
	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateOpticsPage
(
	wxWindow* parent, 
	const wxSize& absoluteTxtCtrlSize, 
	const wxSize& relativeTxtCtrlSize, 
	const wxSize& setBtnSize, 
	const wxSize& incrementDecrementBtnSize, 
	const wxBitmap& centerBitmap, 
	const wxBitmap& homeBitmap
) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	auto defaultText = CameraPreviewVariables::CreateStringWithPrecision(123.456789, m_DecimalDigits);
	{
		/* Optics X */
		wxSizer* const x_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&X");
		x_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Optics[0].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Optics[0].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Optics[0].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Optics[0].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Optics[0].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Optics[0].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);

				m_Optics[0].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);

				m_Optics[0].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_OPT_X_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Optics[0].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[0].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Optics[0].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Optics[0].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Optics[0].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Optics[0].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[0].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Optics[0].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_X_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[0].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Optics[0].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Optics[0].home_btn, 0, wxALIGN_CENTER);

				x_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		x_optics->AddStretchSpacer();
		sizerPage->Add(x_optics, 0, wxEXPAND);

		/* Optics Y */
		wxSizer* const y_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Y");
		y_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);

				m_Optics[1].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Optics[1].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Optics[1].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Optics[1].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Optics[1].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Optics[1].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[1].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Optics[1].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Optics[1].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[1].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Optics[1].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Optics[1].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Optics[1].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Optics[1].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[1].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Optics[1].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Y_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[1].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Optics[1].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Optics[1].home_btn, 0, wxALIGN_CENTER);

				y_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		y_optics->AddStretchSpacer();
		sizerPage->Add(y_optics, 0, wxEXPAND);

		/* Optics Z */
		wxSizer* const z_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Z");
		z_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Optics[2].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Optics[2].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Optics[2].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Optics[2].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Optics[2].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Optics[2].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[2].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Optics[2].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Optics[2].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[2].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Optics[2].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Optics[2].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Optics[2].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Optics[2].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[2].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Optics[2].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_OPT_Z_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Optics[2].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Optics[2].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Optics[2].home_btn, 0, wxALIGN_CENTER);

				z_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		z_optics->AddStretchSpacer();
		sizerPage->Add(z_optics, 0, wxEXPAND);
	}

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateAuxPage
(
	wxWindow* parent, 
	const wxSize& absoluteTxtCtrlSize, 
	const wxSize& relativeTxtCtrlSize, 
	const wxSize& setBtnSize, 
	const wxSize& incrementDecrementBtnSize, 
	const wxBitmap& centerBitmap, 
	const wxBitmap& homeBitmap
) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	auto defaultText = CameraPreviewVariables::CreateStringWithPrecision(123.456789, m_DecimalDigits);
	{
		/* Aux X */
		wxSizer* const x_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&X");
		x_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Aux[0].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Aux[0].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Aux[0].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Aux[0].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Aux[0].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Aux[0].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);

				m_Aux[0].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);

				m_Aux[0].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_AUX_X_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Aux[0].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[0].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Aux[0].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Aux[0].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Aux[0].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				x_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Aux[0].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[0].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Aux[0].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_X_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[0].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Aux[0].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Aux[0].home_btn, 0, wxALIGN_CENTER);

				x_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		x_optics->AddStretchSpacer();
		sizerPage->Add(x_optics, 0, wxEXPAND);

		/* Optics Y */
		wxSizer* const y_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Y");
		y_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);

				m_Aux[1].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Aux[1].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Aux[1].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Aux[1].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Aux[1].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Aux[1].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[1].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Aux[1].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Aux[1].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[1].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Aux[1].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Aux[1].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Aux[1].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				y_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Aux[1].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[1].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Aux[1].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Y_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[1].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Aux[1].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Aux[1].home_btn, 0, wxALIGN_CENTER);

				y_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		y_optics->AddStretchSpacer();
		sizerPage->Add(y_optics, 0, wxEXPAND);

		/* Optics Z */
		wxSizer* const z_optics = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Z");
		z_optics->AddStretchSpacer();
		{
			/* Absolute */
			{
				wxSizer* const abs_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Absolute [mm]");
				wxFloatingPointValidator<float>	abs_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				abs_val.SetMin(-1000.f);
				abs_val.SetMax(1000.f);
				m_Aux[2].absolute_text_ctrl = new wxTextCtrl(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_ABS_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					absoluteTxtCtrlSize, 
					wxTE_CENTRE | wxTE_PROCESS_ENTER, 
					abs_val
				);

				m_Aux[2].set_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_SET_BTN, 
					wxT("Set"), 
					wxDefaultPosition, 
					setBtnSize);
				m_Aux[2].set_btn->SetToolTip(wxT("Set the absolute motor position"));

				abs_sizer->Add(m_Aux[2].absolute_text_ctrl, 0, wxALIGN_CENTER);
				abs_sizer->Add(m_Aux[2].set_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_optics->Add(abs_sizer, 0, wxALIGN_CENTER);
			}

			/* Relative */
			{
				m_Aux[2].decrement_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_DEC_BTN, 
					wxT("-"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[2].decrement_btn->SetToolTip(wxT("Decrement distance"));
				wxFloatingPointValidator<float>	rel_val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				rel_val.SetMin(-1000.f);
				rel_val.SetMax(1000.f);
				m_Aux[2].relative_text_ctrl = new wxTextCtrl(
					page,
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_REL_TE_CTL, 
					defaultText, 
					wxDefaultPosition, 
					relativeTxtCtrlSize, 
					wxTE_CENTRE, 
					rel_val
				);
				m_Aux[2].increment_btn = new wxButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_INC_BTN, 
					wxT("+"), 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[2].increment_btn->SetToolTip(wxT("Increment distance"));

				wxSizer* const rel_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Relative [mm]");
				rel_sizer->Add(m_Aux[2].decrement_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				rel_sizer->Add(m_Aux[2].relative_text_ctrl, 0, wxALIGN_CENTER);
				rel_sizer->Add(m_Aux[2].increment_btn, 0, wxALIGN_CENTER | wxLEFT, 2);
				z_optics->Add(rel_sizer, 0, wxALIGN_CENTER | wxLEFT | wxRIGHT, 2);
			}

			/* Global positioning controls */
			{
				m_Aux[2].center_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_CENTER_BTN, 
					centerBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[2].center_btn->SetToolTip(wxT("Go to the center position of motor"));
				m_Aux[2].home_btn = new wxBitmapButton(
					page, 
					MainFrameVariables::ID::RIGHT_SC_AUX_Z_HOME_BTN, 
					homeBitmap, 
					wxDefaultPosition, 
					incrementDecrementBtnSize);
				m_Aux[2].home_btn->SetToolTip(wxT("Go to the home position of motor"));

				wxSizer* const jump_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Jump");
				jump_sizer->Add(m_Aux[2].center_btn, 0, wxALIGN_CENTER | wxRIGHT, 2);
				jump_sizer->Add(m_Aux[2].home_btn, 0, wxALIGN_CENTER);

				z_optics->Add(jump_sizer, 0, wxALIGN_CENTER);
			}
		}
		z_optics->AddStretchSpacer();
		sizerPage->Add(z_optics, 0, wxEXPAND);
	}

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateCameraPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	//wxSizer* const cam_static_box_sizer = new wxStaticBoxSizer(wxVERTICAL, right_side_panel, "&Camera");
	m_CameraTabControls = std::make_unique<MainFrameVariables::CameraTabControls>();
	m_SpectroscopyTabControls = std::make_unique<MainFrameVariables::SpectroscopyTabControls>();

	//wxSizer* const first_row_sizer = new wxBoxSizer(wxHORIZONTAL);
	// Two-column form: label on the left, control stretching on the right
	auto gridSizer = new wxFlexGridSizer(2, FromDIP(wxSize(12, 8)));
	gridSizer->AddGrowableCol(1, 1);

	auto addFormLabel = [page, gridSizer](const wxString& text, const wxString& tooltip)
		{
			auto label = new wxStaticText(page, wxID_ANY, text);
			label->SetToolTip(tooltip);
			gridSizer->Add(label, 0, wxALIGN_CENTER_VERTICAL);
		};

	const wxSize txtCtrlSize = FromDIP(wxSize(110, -1));
	{
		// Temperature
		{
			addFormLabel(wxString::FromUTF8("Sensor temperature [\xC2\xB0" "C]"), "Target temperature of the cooled sensor");

			wxFloatingPointValidator<float>	temp_val(1, NULL);
			temp_val.SetMin(-50.f);
			temp_val.SetMax(50.f);

			m_CameraTabControls->camSensorTemperature = std::make_unique<wxTextCtrl>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_TEMPERATURE_TXT_CTL,
					wxT("15.0"),
					wxDefaultPosition,
					txtCtrlSize,
					wxTE_CENTRE | wxTE_PROCESS_ENTER,
					temp_val
				);
			m_CameraTabControls->camSensorTemperature->Disable();
			m_CameraTabControls->camSensorTemperature->SetToolTip("Set desired temperature in [degC] and press Enter");

			gridSizer->Add(m_CameraTabControls->camSensorTemperature.get(), 0, wxEXPAND | wxALIGN_CENTER_VERTICAL);
		}

		// Exposure
		{
			addFormLabel(wxT("Exposure [ms]"), "Exposure time of a single frame");

			wxIntegerValidator<int>	exposure_val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
			exposure_val.SetMin(1);
			exposure_val.SetMax(1'000'000);

			m_CameraTabControls->camExposure = std::make_unique<wxTextCtrl>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_EXPOSURE_TXT_CTL,
					wxT("100"),
					wxDefaultPosition,
					txtCtrlSize,
					wxTE_CENTRE | wxTE_PROCESS_ENTER,
					exposure_val
				);
			m_CameraTabControls->camExposure->Disable();
			m_CameraTabControls->camExposure->SetToolTip("Set desired exposure in [ms] and press Enter");

			gridSizer->Add(m_CameraTabControls->camExposure.get(), 0, wxEXPAND | wxALIGN_CENTER_VERTICAL);
		}

		// Binning
		{
			addFormLabel(wxT("Binning"), "Combine N x N pixels into one");

			wxArrayString choices;
			choices.Add("1");
			choices.Add("2");
			choices.Add("4");
			choices.Add("8");

			m_CameraTabControls->camBinning = std::make_unique<wxChoice>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_BINNING_CHOICE
				);
			m_CameraTabControls->camBinning->SetExtraStyle(wxCB_READONLY);
			m_CameraTabControls->camBinning->Set(choices);
			m_CameraTabControls->camBinning->SetSelection(0);
			m_CameraTabControls->camBinning->Disable();

			gridSizer->Add(m_CameraTabControls->camBinning.get(), 0, wxEXPAND | wxALIGN_CENTER_VERTICAL);
		}

		// Colormap
		{
			addFormLabel(wxT("Colormap"), "Colour palette used to display the image");

			m_ImageColormapComboBox = std::make_unique<MainFrameVariables::ImageColormapComboBox>();
			m_ImageColormapComboBox->stylish_combo_box = std::make_unique<cStylishComboBox>();
			m_ImageColormapComboBox->stylish_combo_box->Create
			(
				page,
				MainFrameVariables::ID::RIGHT_CAM_COLORMAP_COMBOBOX,
				wxEmptyString,
				wxDefaultPosition,
				FromDIP(wxSize(110, 28)),
				m_ImageColormapComboBox->colormap_names,
				wxCB_READONLY
			);

			m_ImageColormapComboBox->stylish_combo_box->SetSelection(0);
			m_ImageColormapComboBox->stylish_combo_box->Disable();

			gridSizer->Add(m_ImageColormapComboBox->stylish_combo_box.get(), 0, wxEXPAND | wxALIGN_CENTER_VERTICAL);
		}
	}
	sizerPage->Add(gridSizer, 0, wxEXPAND | wxALL, FromDIP(10));

	// Exposure Gauge
	{
		m_ExposureGauge = std::make_unique<wxGauge>
			(
				page,
				wxID_ANY,
				100,
				wxDefaultPosition,
				FromDIP(wxSize(-1, 8))
			);

		sizerPage->Add(m_ExposureGauge.get(), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));

#ifndef _DEBUG
		m_ExposureGauge->Hide();
#endif
	}

	// Exposure progress static text
	{
		m_ExposureProgressStaticText = std::make_unique<wxStaticText>
			(
				page,
				wxID_ANY,
				wxT("Exposure Progress: 0%")
			);

		sizerPage->Add(m_ExposureProgressStaticText.get(), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));

#ifndef _DEBUG
		m_ExposureProgressStaticText->Hide();
#endif
	}

	// Buttons sit directly under the form (no stretch spacer) so they are easy to reach

	/* Acquisition: Single shot / Live view buttons with text labels */
	{
		auto separator = new wxStaticLine(page);
		sizerPage->Add(separator, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(10));

		auto buttonsSizer = new wxBoxSizer(wxHORIZONTAL);
		const wxSize btnMinSize = FromDIP(wxSize(-1, 36));

		{
			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_PLUS_ONE,
				wxART_CLIENT_MATERIAL_ROUND,
				wxSize(20, 20),
				m_DefaultWidgetsColor
			);

			m_CameraTabControls->singleShotBtn = std::make_unique<wxButton>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN,
					wxT("Single shot")
				);
			m_CameraTabControls->singleShotBtn->SetBitmap(bmp);
			m_CameraTabControls->singleShotBtn->SetBitmapMargins(FromDIP(6), 0);
			m_CameraTabControls->singleShotBtn->SetMinSize(btnMinSize);
			m_CameraTabControls->singleShotBtn->Disable();
			m_CameraTabControls->singleShotBtn->SetToolTip("Single Shot (S)\nCapture single image and save it on disk");

			buttonsSizer->Add(m_CameraTabControls->singleShotBtn.get(), 1, wxEXPAND | wxRIGHT, FromDIP(8));
		}

		{
			m_CameraTabControls->startStopLiveCapturingTglBtn = std::make_unique<wxToggleButton>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN,
					wxT("Live view")
				);
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetBitmap(m_CameraTabControls->GetLiveCapturingBitmap(false));
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetBitmapMargins(FromDIP(6), 0);
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetMinSize(btnMinSize);
			m_CameraTabControls->startStopLiveCapturingTglBtn->Disable();
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetToolTip("Start/Stop live sequence of capturing images (L)");

			buttonsSizer->Add(m_CameraTabControls->startStopLiveCapturingTglBtn.get(), 1, wxEXPAND);
		}

		sizerPage->Add(buttonsSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(10));

		m_CameraTabControls->saveCapturedImagesCheckBox = std::make_unique<wxCheckBox>
			(
				page,
				MainFrameVariables::ID::RIGHT_CAM_SAVE_LIVE_IMAGES_CHECKBOX,
				wxT("Save images captured during live view")
			);
		m_CameraTabControls->saveCapturedImagesCheckBox->Disable();
		m_CameraTabControls->saveCapturedImagesCheckBox->SetToolTip("When checked, the captured images during live capturing are saved on disk");

		sizerPage->Add(m_CameraTabControls->saveCapturedImagesCheckBox.get(), 0, wxALL, FromDIP(10));
	}

	{
		wxSize txt_ctrl_size = { 64, 20 };
		//wxSize btn_size = { 36, 20 };
		//wxSizer* const cross_hair_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&CrossHair");
		/* X Position */
		{
			//wxSizer* const x_pos_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&X");
			//wxIntegerValidator<int>	x_pos_validator(NULL, wxNUM_VAL_ZERO_AS_BLANK);
			//x_pos_validator.SetMin(1);
			//x_pos_validator.SetMax(10000);

			m_CameraTabControls->crossHairPosXTxtCtrl = std::make_unique<wxTextCtrl>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_CROSS_HAIR_POS_X_TXT_CTRL,
					wxT("1"), 
					wxDefaultPosition, 
					txt_ctrl_size, 
					wxTE_CENTRE
					);

			m_CameraTabControls->crossHairPosXTxtCtrl->Disable();
			m_CameraTabControls->crossHairPosXTxtCtrl->Hide();
			//x_pos_sizer->Add(m_CameraTabControls->crossHairPosXTxtCtrl.get(), 0, wxEXPAND);
			//cross_hair_sizer->Add(x_pos_sizer, 0, wxEXPAND | wxRIGHT, 2);
		}

		/* Y Position */
		{
			//wxSizer* const y_pos_sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Y");
			//wxIntegerValidator<int>	y_pos_validator(NULL, wxNUM_VAL_ZERO_AS_BLANK);
			//y_pos_validator.SetMin(1);
			//y_pos_validator.SetMax(10000);

			m_CameraTabControls->crossHairPosYTxtCtrl = std::make_unique<wxTextCtrl>
				(
					page,
					MainFrameVariables::ID::RIGHT_CAM_CROSS_HAIR_POS_Y_TXT_CTRL,
					wxT("1"), 
					wxDefaultPosition, 
					txt_ctrl_size, 
					wxTE_CENTRE
					);

			m_CameraTabControls->crossHairPosYTxtCtrl->Disable();
			m_CameraTabControls->crossHairPosYTxtCtrl->Hide();
			//y_pos_sizer->Add(m_CameraTabControls->crossHairPosYTxtCtrl.get(), 0, wxEXPAND);
			//cross_hair_sizer->Add(y_pos_sizer, 0, wxEXPAND);
		}
	}

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateCameraROIPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	wxSize txtCtrlSize = { 64, 20 };

	m_CameraROIToolsControls = std::make_unique<MainFrameVariables::CameraROITabControls>();

	{
		sizerPage->AddStretchSpacer();

		/* Centrical Mode */
		{
			m_CameraROIToolsControls->centricalMode = std::make_unique<wxCheckBox>
				(
					page, 
					MainFrameVariables::ID::RIGHT_CAM_ROI_CENTRICAL_MODE_CHECK_BOX, 
					wxT("Centrical")
				);

			m_CameraROIToolsControls->centricalMode->SetValue(true);
			m_CameraROIToolsControls->centricalMode->SetHelpText("When checked, the ROI start position is adjusted so the ROI is centered on the sensor (symmetrically on both axes)");

			sizerPage->Add(m_CameraROIToolsControls->centricalMode.get(), 0, wxCENTER);
		}

		sizerPage->AddSpacer(5);

		/* Start Position */
		{
			auto horSizer = new wxBoxSizer(wxHORIZONTAL);
			sizerPage->Add(horSizer, 0, wxCENTER);

			/* X Start Position */
			{
				auto sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&X");
				horSizer->Add(sizer, 0, wxEXPAND);

				wxIntegerValidator<int>	val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
				val.SetMin(1);
				val.SetMax(100'000);

				m_CameraROIToolsControls->startX_px = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_CAM_ROI_START_X_TXT_CTRL,
						wxT("1"),
						wxDefaultPosition,
						txtCtrlSize,
						wxTE_CENTRE
					);

				m_CameraROIToolsControls->startX_px->SetHelpText("Horizontal ROI start position relative to the sensor origin");
				m_CameraROIToolsControls->startX_px->Disable();

				sizer->Add(m_CameraROIToolsControls->startX_px.get(), 0, wxEXPAND);
			}

			horSizer->AddSpacer(5);

			/* Y Start Position */
			{
				auto sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Y");
				horSizer->Add(sizer, 0, wxEXPAND);

				wxIntegerValidator<int>	val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
				val.SetMin(1);
				val.SetMax(100'000);

				m_CameraROIToolsControls->startY_px = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_CAM_ROI_START_Y_TXT_CTRL,
						wxT("1"),
						wxDefaultPosition,
						txtCtrlSize,
						wxTE_CENTRE
					);

				m_CameraROIToolsControls->startY_px->SetHelpText("Vertical ROI start position relative to the sensor origin");
				m_CameraROIToolsControls->startY_px->Disable();

				sizer->Add(m_CameraROIToolsControls->startY_px.get(), 0, wxEXPAND);
			}
		}

		sizerPage->AddSpacer(5);

		/* Dimensions */
		{
			auto horSizer = new wxBoxSizer(wxHORIZONTAL);
			sizerPage->Add(horSizer, 0, wxCENTER);

			/* Width */
			{
				auto sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Width");
				horSizer->Add(sizer, 0, wxEXPAND);

				wxIntegerValidator<int>	val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
				val.SetMin(1);
				val.SetMax(100'000);

				m_CameraROIToolsControls->width_px = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_CAM_ROI_WIDTH_TXT_CTRL,
						wxT("1"),
						wxDefaultPosition,
						txtCtrlSize,
						wxTE_CENTRE
					);

				m_CameraROIToolsControls->width_px->SetHelpText("ROI width in pixels");
				m_CameraROIToolsControls->width_px->Disable();

				sizer->Add(m_CameraROIToolsControls->width_px.get(), 0, wxEXPAND);
			}

			horSizer->AddSpacer(5);

			/* Height */
			{
				auto sizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Height");
				horSizer->Add(sizer, 0, wxEXPAND);

				wxIntegerValidator<int>	val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
				val.SetMin(1);
				val.SetMax(100'000);

				m_CameraROIToolsControls->height_px = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_CAM_ROI_HEIGHT_TXT_CTRL,
						wxT("1"),
						wxDefaultPosition,
						txtCtrlSize,
						wxTE_CENTRE
					);

				m_CameraROIToolsControls->height_px->SetHelpText("ROI height in pixels");
				m_CameraROIToolsControls->height_px->Disable();

				sizer->Add(m_CameraROIToolsControls->height_px.get(), 0, wxEXPAND);
			}
		}

		sizerPage->AddSpacer(5);

		/* Refresh */
		{
			auto horSizer = new wxBoxSizer(wxHORIZONTAL);
			sizerPage->Add(horSizer, 0, wxCENTER);

			auto size = wxSize(32, 32);

			wxBitmap bmp{};
			{
				auto bitmap = wxART_REFRESH;
				auto client = wxART_CLIENT_MATERIAL_ROUND;
				auto color = wxColour(0, 128, 255);

				bmp = wxMaterialDesignArtProvider::GetBitmap
				(
					bitmap,
					client,
					size,
					color
				);
			}

			m_CameraROIToolsControls->refresh = std::make_unique<wxBitmapButton>
				(
					page, 
					MainFrameVariables::ID::RIGHT_CAM_ROI_REFRESH_BTN, 
					bmp
				);

			m_CameraROIToolsControls->refresh->Disable();
			m_CameraROIToolsControls->refresh->SetHelpText("Reset the Region of Interest to the full camera sensor size");

			horSizer->Add(m_CameraROIToolsControls->refresh.get(), 0, wxEXPAND);
		}

		sizerPage->AddStretchSpacer();
	}

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateCameraParametersPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	m_PropertiesNames = std::make_unique<MainFrameVariables::PropertiesNames>();

	m_CurrentCameraSettingsPropertyGrid = new wxPropertyGrid
	(
		page, 
		MainFrameVariables::ID::RIGHT_CAM_ACTUAL_PARAMETERS_PROPERTY_GRID, 
		wxDefaultPosition, 
		wxDefaultSize, 
		wxPG_SPLITTER_AUTO_CENTER
	);

	auto property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxStringProperty
		(
			m_PropertiesNames->id, 
			m_PropertiesNames->id, 
			"None"
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxStringProperty
		(
			m_PropertiesNames->firmware_version, 
			m_PropertiesNames->firmware_version, 
			"None"
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxStringProperty
		(
			m_PropertiesNames->depth, 
			m_PropertiesNames->depth, 
			"None"
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxFloatProperty
		(
			m_PropertiesNames->temperature, 
			m_PropertiesNames->temperature, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxFloatProperty
		(
			m_PropertiesNames->voltage, 
			m_PropertiesNames->voltage, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->Append
	(
		new wxIntProperty
		(
			m_PropertiesNames->power_utilization, 
			m_PropertiesNames->power_utilization, 
			0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	auto pixelGroup = m_CurrentCameraSettingsPropertyGrid->Append(new wxPropertyCategory("Sensor Size [px]", "SensorSizePixels"));

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		pixelGroup,
		new wxIntProperty
		(
			m_PropertiesNames->sensor_width_px, 
			m_PropertiesNames->sensor_width_px, 
			0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		pixelGroup,
		new wxIntProperty
		(
			m_PropertiesNames->sensor_height_px, 
			m_PropertiesNames->sensor_height_px, 
			0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	auto micronsGroup = m_CurrentCameraSettingsPropertyGrid->Append(new wxPropertyCategory("Sensor Size [um]", "SensorSizeMicrons"));

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		micronsGroup,
		new wxFloatProperty
		(
			m_PropertiesNames->sensor_width_um, 
			m_PropertiesNames->sensor_width_um, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		micronsGroup,
		new wxFloatProperty
		(
			m_PropertiesNames->sensor_height_um, 
			m_PropertiesNames->sensor_height_um, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	auto exposureGroup = m_CurrentCameraSettingsPropertyGrid->Append(new wxPropertyCategory("Exposure", "Exposure"));

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		exposureGroup,
		new wxFloatProperty
		(
			m_PropertiesNames->shortest_exposure_ms, 
			m_PropertiesNames->shortest_exposure_ms, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	property = m_CurrentCameraSettingsPropertyGrid->AppendIn
	(
		exposureGroup,
		new wxFloatProperty
		(
			m_PropertiesNames->longest_exposure_ms, 
			m_PropertiesNames->longest_exposure_ms, 
			0.0
		)
	);

	property->ChangeFlag(wxPGFlags::ReadOnly, true);

	auto it = m_CurrentCameraSettingsPropertyGrid->GetIterator();
	int i = 0;

	for (; !it.AtEnd(); it++)
	{
		auto prop = *it;
		if (prop)
		{
			if (!i)
				m_CurrentCameraSettingsPropertyGrid->SetPropertyBackgroundColour(prop, wxColour(m_DefaultCellColor.GetRed() - 20, m_DefaultCellColor.GetGreen() - 20, m_DefaultCellColor.GetBlue() - 20));
			else
				m_CurrentCameraSettingsPropertyGrid->SetPropertyBackgroundColour(prop, m_DefaultCellColor);

			++i;
		}
	}

	m_CurrentCameraSettingsPropertyGrid->Refresh();

	m_CameraTelemetryPanel = new cCameraTelemetryPanel(page);

	/*
		The graph has a compact fixed vertical footprint. The property grid still
		receives all remaining space.
	*/
	sizerPage->Add
	(
		m_CameraTelemetryPanel,
		0,
		wxEXPAND | wxLEFT | wxRIGHT | wxTOP,
		FromDIP(5)
	);

	sizerPage->Add
	(
		m_CurrentCameraSettingsPropertyGrid,
		1,
		wxEXPAND | wxALL,
		FromDIP(5)
	);

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreatePostprocessingPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	auto bmpSize = wxSize(20, 20);

	// Background Subtraction
	{
		auto horSizer = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Background Subtraction");
		{
			m_BackgroundSubtractionCheckBox = std::make_unique<wxCheckBox>
				(
					page,
					MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_CHECKBOX,
					wxT("Enable")
				);

			m_BackgroundSubtractionCheckBox->Disable();

			horSizer->Add(m_BackgroundSubtractionCheckBox.get(), 0, wxALIGN_CENTER | wxALL, 5);

			m_BackgroundSubtractionFileNameTxtCtrl = std::make_unique<wxTextCtrl>
				(
					page,
					MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_FILENAME_TXT_CTRL,
					wxT("No file selected"),
					wxDefaultPosition,
					wxDefaultSize,
					wxTE_READONLY
				);

			m_BackgroundSubtractionFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

			horSizer->Add(m_BackgroundSubtractionFileNameTxtCtrl.get(), 1, wxALIGN_CENTER);

			{
				wxBitmap bmp{};
				{
					auto bitmap = wxART_FILE_OPEN;
					auto client = wxART_CLIENT_MATERIAL_ROUND;
					auto color = m_DefaultWidgetsColor;

					bmp = wxMaterialDesignArtProvider::GetBitmap
					(
						bitmap,
						client,
						bmpSize,
						color
					);
				}

				m_BackgroundSubtractionLoadFileBtn = std::make_unique<wxBitmapButton>
					(
						page,
						MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_LOAD_FILE_BTN,
						bmp
					);

				m_BackgroundSubtractionLoadFileBtn->Disable();
			}

			horSizer->Add(m_BackgroundSubtractionLoadFileBtn.get(), 0, wxALIGN_CENTER | wxALL, 5);
		}

		sizerPage->Add(horSizer, 0, wxEXPAND);
	}

	// Flat Field Correction
	{
		auto verSizer = new wxStaticBoxSizer(wxVERTICAL, page, "&Flat Field Correction");
		{
			m_FlatFieldCorrectionCheckBox = std::make_unique<wxCheckBox>
				(
					page,
					MainFrameVariables::ID::RIGHT_TOOLS_FLAT_FIELD_CORRECTION_CHECKBOX,
					wxT("Enable")
				);

			m_FlatFieldCorrectionCheckBox->Disable();

			verSizer->Add(m_FlatFieldCorrectionCheckBox.get(), 0, wxALIGN_CENTER | wxALL, 5);

			auto gridSizer = new wxFlexGridSizer(0, 3, FromDIP(5), FromDIP(5));
			gridSizer->SetFlexibleDirection(wxHORIZONTAL);
			gridSizer->AddGrowableCol(1);

			// Hi-Gain Flat Field
			{
				gridSizer->Add
				(
					new wxStaticText
					(
						page,
						wxID_ANY,
						wxT("Hi-Gain Flat Field:")
					),
					0,
					wxALIGN_CENTER_VERTICAL | wxRIGHT,
					FromDIP(5)
				);

				m_HiGainFlatFieldFileNameTxtCtrl = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_TOOLS_HI_GAIN_FLAT_FIELD_FILENAME_TXT_CTRL,
						wxT("No file selected"),
						wxDefaultPosition,
						wxDefaultSize,
						wxTE_READONLY
					);

				m_HiGainFlatFieldFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

				gridSizer->Add(m_HiGainFlatFieldFileNameTxtCtrl.get(), 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);

				{

					wxBitmap bmp{};
					{
						auto bitmap = wxART_FILE_OPEN;
						auto client = wxART_CLIENT_MATERIAL_ROUND;
						auto color = m_DefaultWidgetsColor;

						bmp = wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							bmpSize,
							color
						);
					}

					m_HiGainFlatFieldLoadFileBtn = std::make_unique<wxBitmapButton>
						(
							page,
							MainFrameVariables::ID::RIGHT_TOOLS_HI_GAIN_FLAT_FIELD_LOAD_FILE_BTN,
							bmp
						);

					m_HiGainFlatFieldLoadFileBtn->Disable();
				}

				gridSizer->Add(m_HiGainFlatFieldLoadFileBtn.get(), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
			}

			// Lo-Gain Flat Field
			{
				gridSizer->Add
				(
					new wxStaticText
					(
						page,
						wxID_ANY,
						wxT("Lo-Gain Flat Field:")
					),
					0,
					wxALIGN_CENTER_VERTICAL | wxRIGHT,
					FromDIP(5)
				);

				m_LoGainFlatFieldFileNameTxtCtrl = std::make_unique<wxTextCtrl>
					(
						page,
						MainFrameVariables::ID::RIGHT_TOOLS_LO_GAIN_FLAT_FIELD_FILENAME_TXT_CTRL,
						wxT("No file selected"),
						wxDefaultPosition,
						wxDefaultSize,
						wxTE_READONLY
					);

				m_LoGainFlatFieldFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

				gridSizer->Add(m_LoGainFlatFieldFileNameTxtCtrl.get(), 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);

				{
					wxBitmap bmp{};
					{
						auto bitmap = wxART_FILE_OPEN;
						auto client = wxART_CLIENT_MATERIAL_ROUND;
						auto color = m_DefaultWidgetsColor;

						bmp = wxMaterialDesignArtProvider::GetBitmap
						(
							bitmap,
							client,
							bmpSize,
							color
						);
					}

					m_LoGainFlatFieldLoadFileBtn = std::make_unique<wxBitmapButton>
						(
							page,
							MainFrameVariables::ID::RIGHT_TOOLS_LO_GAIN_FLAT_FIELD_LOAD_FILE_BTN,
							bmp
						);

					m_LoGainFlatFieldLoadFileBtn->Disable();
				}

				gridSizer->Add(m_LoGainFlatFieldLoadFileBtn.get(), 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
			}
			verSizer->Add(gridSizer, 0, wxEXPAND);
		}

		sizerPage->Add(verSizer, 0, wxEXPAND);
	}

	sizerPage->AddStretchSpacer();

	{
		auto horSizer = new wxStaticBoxSizer(wxVERTICAL, page, "&Smooth");

		m_MedianBlurCheckBox = std::make_unique<wxCheckBox>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_MEDIAN_BLUR_CHECKBOX,
				wxT("Enable Median Blur")
			);

		m_MedianBlurCheckBox->Disable();

		horSizer->Add(m_MedianBlurCheckBox.get(), 0, wxALIGN_CENTER | wxALL, 5);

		sizerPage->Add(horSizer, 0, wxEXPAND);
	}

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateSpectroscopyPage(wxWindow* parent) -> wxWindow*
{
	if (!m_SpectroscopyTabControls)
		m_SpectroscopyTabControls = std::make_unique<MainFrameVariables::SpectroscopyTabControls>();

	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	wxSize txtCtrlSize = { 90, 22 };

	m_SpectroscopyTabControls->enableCheckBox = std::make_unique<wxCheckBox>
		(
			page,
			MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_ENABLE_CHECKBOX,
			wxT("Enable spectroscopy mode")
		);

	m_SpectroscopyTabControls->enableCheckBox->SetValue(m_Config ? m_Config->spectroscopy_enabled : false);
	sizerPage->Add(m_SpectroscopyTabControls->enableCheckBox.get(), 0, wxCENTER | wxALL, 5);

	auto gridSizer = new wxFlexGridSizer(2, 5, 5);
	gridSizer->AddGrowableCol(1, 1);

	auto addDoubleText = [&](const wxString& label, std::unique_ptr<wxTextCtrl>& ctrl, int id, double value, const wxString& tooltip, const int precision)
		{
			wxFloatingPointValidator<double> val(precision, nullptr, wxNUM_VAL_ZERO_AS_BLANK);
			val.SetMin(1.0 / std::pow(10, precision));
			val.SetMax(1'000'000.0);

			gridSizer->Add(new wxStaticText(page, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);

			auto strFormat = wxString::Format(wxT("%.*f"), precision, value);
			ctrl = std::make_unique<wxTextCtrl>
				(
					page,
					id,
					strFormat,
					wxDefaultPosition,
					txtCtrlSize,
					wxTE_CENTRE | wxTE_PROCESS_ENTER,
					val
				);

			ctrl->SetToolTip(tooltip);
			gridSizer->Add(ctrl.get(), 0, wxALIGN_CENTER_VERTICAL);
		};

	auto addIntText = [&](const wxString& label, std::unique_ptr<wxTextCtrl>& ctrl, int id, int value, int minValue, int maxValue, const wxString& tooltip)
		{
			wxIntegerValidator<int> val(nullptr, wxNUM_VAL_ZERO_AS_BLANK);
			val.SetMin(minValue);
			val.SetMax(maxValue);

			gridSizer->Add(new wxStaticText(page, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);

			ctrl = std::make_unique<wxTextCtrl>
				(
					page,
					id,
					wxString::Format(wxT("%i"), value),
					wxDefaultPosition,
					txtCtrlSize,
					wxTE_CENTRE | wxTE_PROCESS_ENTER,
					val
				);

			ctrl->SetToolTip(tooltip);
			gridSizer->Add(ctrl.get(), 0, wxALIGN_CENTER_VERTICAL);
		};

	addDoubleText
	(
		wxT("Small exposure [ms]:"),
		m_SpectroscopyTabControls->smallExposureMsTxtCtrl,
		MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL,
		m_Config ? static_cast<double>(m_Config->default_exposure_ms) : 100.0,
		wxT("Camera exposure for one short frame. Press Enter to apply."),
		1
	);

	addIntText
	(
		wxT("Cycle count:"),
		m_SpectroscopyTabControls->cycleCountTxtCtrl,
		MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_CYCLE_COUNT_TXT_CTRL,
		m_Config ? m_Config->spectroscopy_cycle_count : 200,
		1,
		1'000'000,
		wxT("Number of short exposures to capture and accumulate. Press Enter to apply.")
	);

	addIntText
	(
		wxT("Event threshold [ADU]:"),
		m_SpectroscopyTabControls->thresholdTxtCtrl,
		MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_THRESHOLD_TXT_CTRL,
		m_Config ? m_Config->spectroscopy_threshold : 500,
		0,
		65535,
		wxT("Pixels at or below this value are rejected. Press Enter to apply.")
	);

	addIntText
	(
		wxT("Charge-summarizing radius [px]:"),
		m_SpectroscopyTabControls->neighborRadiusTxtCtrl,
		MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_NEIGHBOR_RADIUS_TXT_CTRL,
		m_Config ? m_Config->spectroscopy_neighbor_radius_px : 1,
		0,
		8,
		wxT("Neighbourhood radius used to combine pixels belonging to one split photon event. Press Enter to apply.")
	);

	gridSizer->Add(new wxStaticText(page, wxID_ANY, wxT("Output format:")), 0, wxALIGN_CENTER_VERTICAL);

	m_SpectroscopyTabControls->outputFormatChoice = std::make_unique<wxChoice>
		(
			page,
			MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_OUTPUT_FORMAT_CHOICE,
			wxDefaultPosition,
			txtCtrlSize
		);

	m_SpectroscopyTabControls->outputFormatChoice->Append(wxT("csv"));
	m_SpectroscopyTabControls->outputFormatChoice->Append(wxT("txt"));
	m_SpectroscopyTabControls->outputFormatChoice->SetSelection(0);
	m_SpectroscopyTabControls->outputFormatChoice->SetToolTip(wxT("Accumulated spectroscopy histogram output format."));

	gridSizer->Add(m_SpectroscopyTabControls->outputFormatChoice.get(), 0, wxALIGN_CENTER_VERTICAL);

	sizerPage->Add(gridSizer, 0, wxCENTER | wxALL, 5);

	wxBitmap bmp{};
	{
		const wxSize iconSize{ 20, 20 };
		const int gapPx = 4;

		const auto client = wxART_CLIENT_MATERIAL_ROUND;
		const auto refreshColor = m_DefaultWidgetsColor;
		const auto histogramColor = wxColour(60, 220, 110);

		const wxBitmap refreshBmp = wxMaterialDesignArtProvider::GetBitmap
		(
			wxART_REFRESH,
			client,
			iconSize,
			refreshColor
		);

		const wxBitmap histogramBmp = wxMaterialDesignArtProvider::GetBitmap
		(
			wxART_BAR_CHART,
			client,
			iconSize,
			histogramColor
		);

		if (refreshBmp.IsOk() && histogramBmp.IsOk())
		{
			const int bmpWidth = refreshBmp.GetWidth() + gapPx + histogramBmp.GetWidth();
			const int bmpHeight = std::max(refreshBmp.GetHeight(), histogramBmp.GetHeight());

			wxImage image(bmpWidth, bmpHeight, true);
			image.InitAlpha();

			unsigned char* alpha = image.GetAlpha();

			if (alpha)
				std::fill(alpha, alpha + static_cast<size_t>(bmpWidth * bmpHeight), 0);

			bmp = wxBitmap(image);

			wxMemoryDC dc;
			dc.SelectObject(bmp);

			const int refreshX = 0;
			const int refreshY = (bmpHeight - refreshBmp.GetHeight()) / 2;

			const int histogramX = refreshBmp.GetWidth() + gapPx;
			const int histogramY = (bmpHeight - histogramBmp.GetHeight()) / 2;

			dc.DrawBitmap(refreshBmp, refreshX, refreshY, true);
			dc.DrawBitmap(histogramBmp, histogramX, histogramY, true);

			dc.SelectObject(wxNullBitmap);
		}
	}

	auto buttonSizer = new wxBoxSizer(wxHORIZONTAL);

	m_SpectroscopyTabControls->resetBtn = std::make_unique<wxBitmapButton>
		(
			page,
			MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_RESET_BTN,
			bmp
		);

	m_SpectroscopyTabControls->resetBtn->SetToolTip("Reset accumulated histogram and event count to zero");

	buttonSizer->Add(m_SpectroscopyTabControls->resetBtn.get(), 0, wxRIGHT, 5);

	buttonSizer->AddStretchSpacer();

	{
		const wxSize iconSize{ 20, 20 };

		const auto bitmap = wxART_DOWNLOAD_FOR_OFFLINE;
		const auto client = wxART_CLIENT_MATERIAL_ROUND;
		const auto color = m_DefaultWidgetsColor;

		bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			iconSize,
			color
		);
	}

	m_SpectroscopyTabControls->exportBtn = std::make_unique<wxBitmapButton>
		(
			page,
			MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_EXPORT_BTN,
			bmp
		);

	m_SpectroscopyTabControls->exportBtn->SetToolTip(wxT("Export the currently displayed spectroscopy histogram range as CSV or TXT."));

	buttonSizer->Add(m_SpectroscopyTabControls->exportBtn.get(), 0, wxLEFT, 5);

	sizerPage->AddStretchSpacer();

	sizerPage->Add(buttonSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

	m_SpectroscopyTabControls->statusText = std::make_unique<wxStaticText>
		(
			page,
			wxID_ANY,
			wxT("Frames: 0, events: 0")
		);

	sizerPage->Add(m_SpectroscopyTabControls->statusText.get(), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

	UpdateSpectroscopySettingsFromControls();
	UpdateSpectroscopyStatus();

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateGridMeshPage(wxWindow* parent) -> wxWindow*
{
	return CreateMeshPage(parent, cCamPreview::MeshKind::Grid, m_ToolsControls->gridMeshStepTxtCtrl,
		MainFrameVariables::ID::RIGHT_TOOLS_GRID_MESH_STEP_TXT_CTRL, wxT("100"));
}

auto cMain::CreateCircleMeshPage(wxWindow* parent) -> wxWindow*
{
	return CreateMeshPage(parent, cCamPreview::MeshKind::Circle, m_ToolsControls->circleMeshStepTxtCtrl,
		MainFrameVariables::ID::RIGHT_TOOLS_CIRCLE_MESH_STEP_TXT_CTRL, wxT("200"));
}

auto cMain::CreateMeshPage
(
	wxWindow* parent,
	cCamPreview::MeshKind kind,
	std::unique_ptr<wxTextCtrl>& stepTxtCtrl,
	const int stepCtrlId,
	const wxString& defaultStep
) -> wxWindow*
{
	if (!m_ToolsControls) return nullptr;

	const bool isGrid = kind == cCamPreview::MeshKind::Grid;
	wxPanel* page = new wxPanel(parent);
	auto sizerPage = new wxBoxSizer(wxVERTICAL);
	const wxSize txtCtrlSize = FromDIP(wxSize(64, 22));

	auto form = new wxFlexGridSizer(4, FromDIP(6), FromDIP(8));

	// Step
	{
		wxIntegerValidator<int> val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
		val.SetMin(1);
		val.SetMax(1'000'000);

		stepTxtCtrl = std::make_unique<wxTextCtrl>
			(
				page, stepCtrlId, defaultStep, wxDefaultPosition, txtCtrlSize,
				wxTE_CENTRE | wxTE_PROCESS_ENTER, val
			);
		stepTxtCtrl->SetToolTip(isGrid
			? "Distance between grid lines in image pixels. Press Enter to apply."
			: "Distance between circles in image pixels. Press Enter to apply.");

		form->Add(new wxStaticText(page, wxID_ANY, isGrid ? "Step [px]:" : "Ring step [px]:"), 0, wxALIGN_CENTER_VERTICAL);
		form->Add(stepTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
		form->AddSpacer(0);
		form->AddSpacer(0);
	}

	// Centre X / Y: empty = image centre
	auto makeCentreCtrl = [&](const wxString& axis) -> wxTextCtrl*
		{
			wxIntegerValidator<int> val(NULL, wxNUM_VAL_ZERO_AS_BLANK);
			val.SetMin(1);
			val.SetMax(1'000'000);
			auto ctrl = new wxTextCtrl(page, wxID_ANY, wxEmptyString, wxDefaultPosition, txtCtrlSize, wxTE_CENTRE | wxTE_PROCESS_ENTER, val);
			ctrl->SetHint("auto");
			ctrl->SetToolTip(wxString::Format("%s position of the %s centre in pixels (1-based). "
				"Leave empty to use the image centre. Press Enter to apply.", axis, isGrid ? "grid" : "circle"));
			ctrl->Bind(wxEVT_TEXT_ENTER, [this, kind](wxCommandEvent&) { ApplyMeshCentreFromControls(kind); });
			return ctrl;
		};
	auto centreX = makeCentreCtrl("Horizontal");
	auto centreY = makeCentreCtrl("Vertical");
	(isGrid ? m_ToolsControls->gridMeshCentreXTxtCtrl : m_ToolsControls->circleMeshCentreXTxtCtrl) = centreX;
	(isGrid ? m_ToolsControls->gridMeshCentreYTxtCtrl : m_ToolsControls->circleMeshCentreYTxtCtrl) = centreY;

	form->Add(new wxStaticText(page, wxID_ANY, "Centre X:"), 0, wxALIGN_CENTER_VERTICAL);
	form->Add(centreX, 0, wxALIGN_CENTER_VERTICAL);
	form->Add(new wxStaticText(page, wxID_ANY, "Y:"), 0, wxALIGN_CENTER_VERTICAL);
	form->Add(centreY, 0, wxALIGN_CENTER_VERTICAL);
	sizerPage->Add(form, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(8));

	// Quick centre presets
	auto buttons = new wxBoxSizer(wxHORIZONTAL);
	auto imageCentreBtn = new wxButton(page, wxID_ANY, "Image centre", wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	imageCentreBtn->SetToolTip("Centre the mesh on the middle of the image (follows the image size)");
	imageCentreBtn->Bind(wxEVT_BUTTON, [this, kind](wxCommandEvent&)
		{
			m_CamPreview->SetMeshCentre(kind, std::nullopt);
			ShowMeshCentreInControls(kind);
		});
	auto crossHairBtn = new wxButton(page, wxID_ANY, "Crosshair position", wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	crossHairBtn->SetToolTip("Copy the current crosshair position once; moving the crosshair later does not move the mesh");
	crossHairBtn->Bind(wxEVT_BUTTON, [this, kind](wxCommandEvent&)
		{
			m_CamPreview->SetMeshCentre(kind, m_CamPreview->GetCrossHairPixel());
			ShowMeshCentreInControls(kind);
		});
	buttons->Add(imageCentreBtn, 0, wxRIGHT, FromDIP(6));
	buttons->Add(crossHairBtn, 0);
	sizerPage->Add(buttons, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(8));

	auto hint = new wxStaticText(page, wxID_ANY, "Tip: drag the centre marker on the preview to move the mesh.");
	hint->SetForegroundColour(wxColour(150, 150, 155));
	sizerPage->Add(hint, 0, wxALL, FromDIP(8));

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::ShowMeshCentreInControls(cCamPreview::MeshKind kind) -> void
{
	if (!m_ToolsControls || !m_CamPreview) return;
	const bool isGrid = kind == cCamPreview::MeshKind::Grid;
	auto x = isGrid ? m_ToolsControls->gridMeshCentreXTxtCtrl : m_ToolsControls->circleMeshCentreXTxtCtrl;
	auto y = isGrid ? m_ToolsControls->gridMeshCentreYTxtCtrl : m_ToolsControls->circleMeshCentreYTxtCtrl;
	if (!x || !y) return;

	if (!m_CamPreview->IsMeshCentreCustom(kind))
	{
		x->ChangeValue(wxEmptyString);
		y->ChangeValue(wxEmptyString);
		return;
	}
	const wxPoint p = m_CamPreview->GetMeshCentrePixel(kind);
	x->ChangeValue(wxString::Format("%i", p.x + 1));
	y->ChangeValue(wxString::Format("%i", p.y + 1));
}

auto cMain::ApplyMeshCentreFromControls(cCamPreview::MeshKind kind) -> void
{
	if (!m_ToolsControls || !m_CamPreview) return;
	const bool isGrid = kind == cCamPreview::MeshKind::Grid;
	auto xCtrl = isGrid ? m_ToolsControls->gridMeshCentreXTxtCtrl : m_ToolsControls->circleMeshCentreXTxtCtrl;
	auto yCtrl = isGrid ? m_ToolsControls->gridMeshCentreYTxtCtrl : m_ToolsControls->circleMeshCentreYTxtCtrl;
	if (!xCtrl || !yCtrl) return;

	const wxString xs = xCtrl->GetValue().Strip(wxString::both), ys = yCtrl->GetValue().Strip(wxString::both);
	if (xs.empty() && ys.empty())
	{
		m_CamPreview->SetMeshCentre(kind, std::nullopt);
	}
	else
	{
		// A missing coordinate keeps its current value
		const wxPoint current = m_CamPreview->GetMeshCentrePixel(kind);
		long x = current.x + 1, y = current.y + 1;
		if (!xs.empty()) xs.ToLong(&x);
		if (!ys.empty()) ys.ToLong(&y);
		m_CamPreview->SetMeshCentre(kind, wxPoint((int)x - 1, (int)y - 1));
	}
	ShowMeshCentreInControls(kind); // shows the value after clamping to the image
}

auto cMain::CreateAnnulusPage(wxWindow* parent) -> wxWindow*
{
	if (!m_ToolsControls) return nullptr;

	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);
	
	auto gridSizerCenter = new wxGridSizer(2); 
	gridSizerCenter->SetVGap(5);

	wxSize txtCtrlSize = { 64, 20 };

	// Center X
	{
		gridSizerCenter->Add
		(
			new wxStaticText
			(
				page, 
				wxID_ANY, 
				wxT("X [px]:")
			), 
			0, 
			wxALIGN_CENTER
		);

		wxIntegerValidator<int>	val(NULL);
		val.SetMin(1);
		val.SetMax(1'000'000);

		m_ToolsControls->annulusCenterXTxtCtrl = std::make_unique<wxTextCtrl>
			(
				page, 
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_CENTER_X_TXT_CTRL, 
#ifdef _DEBUG
				wxT("0"), 
#else
				wxT("0"), 
#endif // _DEBUG
				wxDefaultPosition, 
				txtCtrlSize, 
				wxTE_CENTRE | wxTE_PROCESS_ENTER, 
				val
			);
		
		m_ToolsControls->annulusCenterXTxtCtrl->SetToolTip("Set desired horizontal position for annulus in [px] and press Enter");
		m_ToolsControls->annulusCenterXTxtCtrl->Disable();

		gridSizerCenter->Add(m_ToolsControls->annulusCenterXTxtCtrl.get(), 0, wxALIGN_CENTER);
	}

	// Center Y
	{
		gridSizerCenter->Add
		(
			new wxStaticText
			(
				page, 
				wxID_ANY, 
				wxT("Y [px]:")
			), 
			0, 
			wxALIGN_CENTER
		);

		wxIntegerValidator<int>	val(NULL);
		val.SetMin(1);
		val.SetMax(1'000'000);

		m_ToolsControls->annulusCenterYTxtCtrl = std::make_unique<wxTextCtrl>
			(
				page, 
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_CENTER_Y_TXT_CTRL, 
#ifdef _DEBUG
				wxT("0"), 
#else
				wxT("0"), 
#endif // _DEBUG
				wxDefaultPosition, 
				txtCtrlSize, 
				wxTE_CENTRE | wxTE_PROCESS_ENTER, 
				val
			);
		
		m_ToolsControls->annulusCenterYTxtCtrl->SetToolTip("Set desired vertical position for annulus in [px] and press Enter");
		m_ToolsControls->annulusCenterYTxtCtrl->Disable();

		gridSizerCenter->Add(m_ToolsControls->annulusCenterYTxtCtrl.get(), 0, wxALIGN_CENTER);
	}

	const auto centerStaticBox = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Center");
	centerStaticBox->Add(gridSizerCenter, 0, wxEXPAND | wxALL, 5);

	auto horizontalBoxSizer = new wxBoxSizer(wxHORIZONTAL);
	horizontalBoxSizer->Add(centerStaticBox, 0, wxALL, 5);

	sizerPage->Add(horizontalBoxSizer, 0, wxALL, 5);

	auto gridSizerAnnulus = new wxGridSizer(2); 
	gridSizerAnnulus->SetVGap(5);

	// R1
	{
		gridSizerAnnulus->Add
		(
			new wxStaticText
			(
				page, 
				wxID_ANY, 
				wxT("R1 [px]:")
			), 
			0, 
			wxALIGN_CENTER
		);

		wxFloatingPointValidator<double> val(NULL);
		val.SetMin(0.5);
		val.SetMax(1'000'000);

		val.SetPrecision(1);

		m_ToolsControls->annulusR1TxtCtrl = std::make_unique<wxTextCtrl>
			(
				page, 
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_R1_TXT_CTRL, 
#ifdef _DEBUG
				wxT("1"), 
#else
				wxT("1"), 
#endif // _DEBUG
				wxDefaultPosition, 
				txtCtrlSize, 
				wxTE_CENTRE | wxTE_PROCESS_ENTER, 
				val
			);
		
		m_ToolsControls->annulusR1TxtCtrl->SetToolTip("Set desired radius for the smaller circle R1 for annulus in [px] and press Enter");
		m_ToolsControls->annulusR1TxtCtrl->Disable();

		gridSizerAnnulus->Add(m_ToolsControls->annulusR1TxtCtrl.get(), 0, wxALIGN_CENTER);
	}

	// Center Y
	{
		gridSizerAnnulus->Add
		(
			new wxStaticText
			(
				page, 
				wxID_ANY, 
				wxT("R2 [px]:")
			), 
			0, 
			wxALIGN_CENTER
		);

		wxFloatingPointValidator<double> val(NULL);
		val.SetMin(0.5);
		val.SetMax(1'000'000);

		val.SetPrecision(1);

		m_ToolsControls->annulusR2TxtCtrl = std::make_unique<wxTextCtrl>
			(
				page, 
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_R2_TXT_CTRL, 
#ifdef _DEBUG
				wxT("1.0"), 
#else
				wxT("1"), 
#endif // _DEBUG
				wxDefaultPosition, 
				txtCtrlSize, 
				wxTE_CENTRE | wxTE_PROCESS_ENTER, 
				val
			);
		
		m_ToolsControls->annulusR2TxtCtrl->SetToolTip("Set desired radius for the bigger circle R2 for annulus in [px] and press Enter");
		m_ToolsControls->annulusR2TxtCtrl->Disable();

		gridSizerAnnulus->Add(m_ToolsControls->annulusR2TxtCtrl.get(), 0, wxALIGN_CENTER);
	}

	const auto annulusStaticBox = new wxStaticBoxSizer(wxHORIZONTAL, page, "&Annulus");
	annulusStaticBox->Add(gridSizerAnnulus, 0, wxEXPAND | wxALL, 5);

	horizontalBoxSizer->Add(annulusStaticBox, 0, wxALL, 5);

	// Annulus List Control
	{
		m_ToolsControls->annulusListCtrl = std::make_unique<wxListCtrl>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_LIST_CTRL,
				wxDefaultPosition,
				wxDefaultSize,
				wxLC_REPORT
			);

		m_ToolsControls->annulusListCtrl->Bind
		(
			wxEVT_LEFT_DOWN,
			&cMain::OnAnnulusListLeftDown,
			this
		);

		//m_ToolsControls->annulusListCtrl->Disable();

		auto id = 0;

		// #
		wxListItem columns;
		columns.SetId(id);
		columns.SetText(_("#"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// Center X
		columns.SetId(id);
		columns.SetText(_("X [px]"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// Center Y
		columns.SetId(id);
		columns.SetText(_("Y [px]"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// R1
		columns.SetId(id);
		columns.SetText(_("R1 [px]"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// R2
		columns.SetId(id);
		columns.SetText(_("R2 [px]"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// Annulus
		columns.SetId(id);
		columns.SetText(_("Annulus"));
		m_ToolsControls->annulusListCtrl->InsertColumn(id, columns);
		++id;

		// Set desired width of the columns
		{
			for (auto i{0}; i < id - 1; ++i)
				m_ToolsControls->annulusListCtrl->SetColumnWidth(i, wxLIST_AUTOSIZE_USEHEADER);
		}

		// Insert FAKE items
#ifdef FAKE
		// Insert a new row
		auto index = m_ToolsControls->annulusListCtrl->InsertItem(0, "1");
		m_ToolsControls->annulusListCtrl->SetItem(index, 1, "0");
		m_ToolsControls->annulusListCtrl->SetItem(index, 2, "0");
		m_ToolsControls->annulusListCtrl->SetItem(index, 3, "0");
		m_ToolsControls->annulusListCtrl->SetItem(index, 4, "0");
		m_ToolsControls->annulusListCtrl->SetItem(index, 5, "0");

		// Insert another row
		index = m_ToolsControls->annulusListCtrl->InsertItem(1, "2");
		m_ToolsControls->annulusListCtrl->SetItem(index, 1, "512");
		m_ToolsControls->annulusListCtrl->SetItem(index, 2, "480");
		m_ToolsControls->annulusListCtrl->SetItem(index, 3, "52");
		m_ToolsControls->annulusListCtrl->SetItem(index, 4, "108");
		m_ToolsControls->annulusListCtrl->SetItem(index, 5, "12031230");

#endif // _DEBUG

	}

	sizerPage->Add(m_ToolsControls->annulusListCtrl.get(), 0, wxEXPAND | wxALL, 5);

	auto size = wxSize(32, 32);
	// Add and Remove buttons
	// Remove button
	{
		wxBitmap removeBitmap{};
		{
			auto bitmap = wxART_REMOVE_CIRCLE;
			auto client = wxART_CLIENT_MATERIAL_FILLED;
			auto color = wxColour(255, 0, 128);
			removeBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_ToolsControls->removeAnnulusFromListBtn = std::make_unique<wxBitmapButton>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_REMOVE_FROM_LIST_BTN,
				removeBitmap
			);

		m_ToolsControls->removeAnnulusFromListBtn->Disable();
	}

	// Add button
	{
		wxBitmap addBitmap{};
		{
			auto bitmap = wxART_ADD_CIRCLE;
			auto client = wxART_CLIENT_MATERIAL_FILLED;
			auto color = wxColour(0, 255, 128);
			addBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_ToolsControls->addAnnulusToListBtn = std::make_unique<wxBitmapButton>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_ANNULUS_ADD_TO_LIST_BTN,
				addBitmap
			);
	}

	auto horizontalSizerButtons = new wxBoxSizer(wxHORIZONTAL);
	horizontalSizerButtons->Add(m_ToolsControls->removeAnnulusFromListBtn.get(), 0, wxALL, 2);
	horizontalSizerButtons->AddStretchSpacer();
	horizontalSizerButtons->Add(m_ToolsControls->addAnnulusToListBtn.get(), 0, wxALL, 2);

	sizerPage->Add(horizontalSizerButtons, 0, wxEXPAND | wxALL, 5);

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateCrosshairPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	wxSize txtCtrlSize = { 64, 20 };

	auto gridSizer = new wxGridSizer(2); 
	gridSizer->SetVGap(5);

	// Averaging Width
	{
		gridSizer->Add
		(
			new wxStaticText
			(
				page,
				wxID_ANY,
				wxT("Averaging Width [px]:")
			),
			0,
			wxALIGN_CENTER
		);

		wxIntegerValidator<int> val(NULL);
		val.SetMin(0);
		val.SetMax(1'000'000);

		m_ToolsControls->crosshairAveragingWidthTxtCtrl = std::make_unique<wxTextCtrl>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_CROSSHAIR_AVERAGING_WIDTH_TXT_CTRL,
#ifdef _DEBUG
				CameraPreviewVariables::CreateStringWithPrecision(1),
#else
				CameraPreviewVariables::CreateStringWithPrecision(1),
#endif // _DEBUG
				wxDefaultPosition,
				txtCtrlSize,
				wxTE_CENTRE | wxTE_PROCESS_ENTER,
				val
			);

		m_ToolsControls->crosshairAveragingWidthTxtCtrl->SetToolTip("Set desired averaging width in [px] and press Enter");
		//m_ToolsControls->crosshairAveragingWidthTxtCtrl->Disable();

		gridSizer->Add(m_ToolsControls->crosshairAveragingWidthTxtCtrl.get(), 0, wxALIGN_CENTER);
	}

	sizerPage->Add(gridSizer, 0, wxEXPAND | wxALL, 5);

	// Adaptive Scaling
	{
		m_ToolsControls->crosshairAdaptiveScalingCheckBox = std::make_unique<wxCheckBox>
			(
				page,
				MainFrameVariables::ID::RIGHT_TOOLS_CROSSHAIR_ADAPTIVE_SCALING_CHECKBOX,
				wxT("Adaptive Scaling")
			);
	}

	sizerPage->Add(m_ToolsControls->crosshairAdaptiveScalingCheckBox.get(), 0, wxCENTRE | wxALL, 5);

	page->SetSizer(sizerPage);
	return page;
}

auto cMain::CreateMeasurementPage(wxWindow* parent) -> wxWindow*
{
	wxPanel* page = new wxPanel(parent);
	wxSizer* sizerPage = new wxBoxSizer(wxVERTICAL);

	//wxSizer* const mmt_static_box_sizer = new wxStaticBoxSizer(wxVERTICAL, right_side_panel, "&Measurement");

	auto sectionCaption = [page](const wxString& text)
		{
			auto caption = new wxStaticText(page, wxID_ANY, text);
			caption->SetFont(caption->GetFont().Bold());
			return caption;
		};

	const int pad = FromDIP(10);

	/* Output directory */
	sizerPage->Add(sectionCaption("Output directory"), 0, wxLEFT | wxRIGHT | wxTOP, pad);
	{
		auto outDirSizer = new wxBoxSizer(wxHORIZONTAL);

		m_OutDirTextCtrl = std::make_unique<wxTextCtrl>(
			page,
			MainFrameVariables::ID::RIGHT_MT_OUT_FLD_TEXT_CTRL,
			wxT("Save directory..."),
			wxDefaultPosition,
			wxDefaultSize,
			wxTE_LEFT | wxTE_READONLY
			);
		m_OutDirTextCtrl->SetToolTip("Folder where captured images are saved");

		{
			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_FOLDER_OPEN,
				wxART_CLIENT_MATERIAL_ROUND,
				wxSize(20, 20),
				m_DefaultWidgetsColor
			);

			m_OutDirBtn = std::make_unique<wxBitmapButton>
				(
					page,
					MainFrameVariables::ID::RIGHT_MT_OUT_FLD_BTN,
					bmp
				);

			m_OutDirBtn->SetToolTip(wxT("Set the output directory"));
		}

		outDirSizer->Add(m_OutDirTextCtrl.get(), 1, wxALIGN_CENTER_VERTICAL);
		outDirSizer->AddSpacer(FromDIP(6));
		outDirSizer->Add(m_OutDirBtn.get(), 0, wxALIGN_CENTER_VERTICAL);

		sizerPage->Add(outDirSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, pad);
	}

	/* Scan definition: Stage | Start | Step | Finish as a compact table */
	sizerPage->Add(sectionCaption("Scan (first axis) [mm]"), 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(16));

	const wxSize numCtrlSize = FromDIP(wxSize(64, -1));
	auto defaultText = CameraPreviewVariables::CreateStringWithPrecision(123.456789, m_DecimalDigits);
	{
		auto grid = new wxFlexGridSizer(4, FromDIP(wxSize(8, 4)));
		grid->AddGrowableCol(0, 2);
		grid->AddGrowableCol(1, 1);
		grid->AddGrowableCol(2, 1);
		grid->AddGrowableCol(3, 1);

		for (const auto& header : { "Stage", "Start", "Step", "Finish" })
		{
			auto st = new wxStaticText(page, wxID_ANY, header);
			st->SetFont(st->GetFont().Smaller());
			grid->Add(st, 0, wxALIGN_BOTTOM);
		}

		m_FirstStage->stage = new wxChoice
		(
			page,
			MainFrameVariables::ID::RIGHT_MT_FIRST_STAGE_CHOICE,
			wxDefaultPosition,
			wxDefaultSize,
			m_FirstStage->motors
		);
		m_FirstStage->stage->SetSelection(0);
		m_FirstStage->stage->SetToolTip("Stage moved between the captured images");
		grid->Add(m_FirstStage->stage, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);

		auto makeNumber = [&](int id, const wxString& tooltip) -> wxTextCtrl*
			{
				wxFloatingPointValidator<float>	val(m_DecimalDigits, NULL, wxNUM_VAL_DEFAULT);
				val.SetMin(-1000.0);
				val.SetMax(1000.0);

				auto ctrl = new wxTextCtrl(page, id, defaultText, wxDefaultPosition, numCtrlSize, wxTE_CENTRE, val);
				ctrl->SetToolTip(tooltip);
				grid->Add(ctrl, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);
				return ctrl;
			};

		m_FirstStage->start = makeNumber(MainFrameVariables::ID::RIGHT_MT_FIRST_STAGE_START, "First stage position [mm]");
		m_FirstStage->step = makeNumber(MainFrameVariables::ID::RIGHT_MT_FIRST_STAGE_STEP, "Distance between two captures [mm]");
		m_FirstStage->finish = makeNumber(MainFrameVariables::ID::RIGHT_MT_FIRST_STAGE_FINISH, "Last stage position [mm]");

		sizerPage->Add(grid, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, pad);
	}

	// ProgressBar
	{
		m_ProgressBar = std::make_unique<wxGauge>
			(
				page,
				wxID_ANY,
				100,
				wxDefaultPosition,
				FromDIP(wxSize(-1, 8))
			);

		m_ProgressBar->Hide();

		sizerPage->Add(m_ProgressBar.get(), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, pad);
	}

	// Measurement progress static text
	{
		m_MeasurementProgressStaticText = std::make_unique<wxStaticText>
			(
				page,
				wxID_ANY,
				wxT("Measurement Progress: 0%")
			);

		m_MeasurementProgressStaticText->Hide();

		sizerPage->Add(m_MeasurementProgressStaticText.get(), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, pad);
	}

	sizerPage->AddStretchSpacer();

	/* Action buttons: Report | Start/Stop measurement */
	{
		sizerPage->Add(new wxStaticLine(page), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, pad);

		auto horizontal_sizer = new wxBoxSizer(wxHORIZONTAL);
		const wxSize btnMinSize = FromDIP(wxSize(-1, 36));

		{
			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_SETTINGS_OVERSCAN,
				wxART_CLIENT_MATERIAL_ROUND,
				wxSize(20, 20),
				m_DefaultWidgetsColor
			);

			m_GenerateReportBtn = std::make_unique<wxButton>
				(
					page,
					MainFrameVariables::ID::RIGHT_MY_GENERATE_REPORT_BTN,
					wxT("Report...")
				);
			m_GenerateReportBtn->SetBitmap(bmp);
			m_GenerateReportBtn->SetBitmapMargins(FromDIP(6), 0);
			m_GenerateReportBtn->SetMinSize(btnMinSize);
			m_GenerateReportBtn->SetToolTip("Generate a verbose report");
		}
		horizontal_sizer->Add(m_GenerateReportBtn.get(), 1, wxEXPAND | wxRIGHT, FromDIP(8));

		{
			m_StartStopMeasurementTglBtn = std::make_unique<wxToggleButton>
				(
					page,
					MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT,
					wxT("Start measurement")
				);
			m_StartStopMeasurementTglBtn->SetBitmap(GetMeasurementBitmap());
			m_StartStopMeasurementTglBtn->SetBitmapMargins(FromDIP(6), 0);
			m_StartStopMeasurementTglBtn->SetMinSize(btnMinSize);
			m_StartStopMeasurementTglBtn->SetToolTip("Start/Stop Measurement (M)\nRepeatedly move the stage, capture, and save images to disk.");
		}
		horizontal_sizer->Add(m_StartStopMeasurementTglBtn.get(), 2, wxEXPAND);

		sizerPage->Add(horizontal_sizer, 0, wxEXPAND | wxALL, pad);
	}

	page->SetSizer(sizerPage);
	return page;
}

void cMain::CreateSteppersControl(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer)
{
	wxSize absolute_text_ctrl_size = { 54, 20 }, relative_text_ctrl_size = {absolute_text_ctrl_size};
	wxSize set_btn_size = { 35, 20 };
	wxSize inc_dec_size = { 20, 20 };

	auto size = wxSize(16, 16);
	auto imageListDetector = new wxImageList(size.GetWidth(), size.GetHeight(), true);
	auto imageListOptics = new wxImageList(size.GetWidth(), size.GetHeight(), true);
	auto imageListAux = new wxImageList(size.GetWidth(), size.GetHeight(), true);

	/* Center bitmap */
	wxBitmap centerBitmap{};
	{
		auto bitmap = wxART_CENTER_HORIZONTAL;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(255, 128, 0);
		centerBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}

	/* Home bitmap */
	wxBitmap homeBitmap{};
	{
		auto bitmap = wxART_HOME;
		auto client = wxART_CLIENT_MATERIAL_FILLED;
		auto color = wxColour(0, 255, 128);
		homeBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}

	int detectorImgIndex{};

	/* Detector bitmap */
	{
		auto bitmap = wxART_CAMERA;
		auto client = wxART_CLIENT_MATERIAL_FILLED;
		auto color = wxColour(128, 0, 255);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		detectorImgIndex = imageListDetector->Add(bmp);
	}

	int opticsImgIndexSupport{};

	/* Optics bitmap */
	{
		auto bitmap = wxART_CIRCLE_HINT;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(255, 128, 128);
		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		opticsImgIndexSupport = imageListOptics->Add(bmp);
	}

	int auxImgIndex{};

	/* Aux bitmap */
	{
		auto bitmap = wxART_AUTO_AWESOME_MOTION;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(181, 230, 29);
		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		auxImgIndex = imageListAux->Add(bmp);
	}

	m_DetectorControlsNotebook = new wxNotebook(right_side_panel, wxID_ANY);

	m_DetectorControlsNotebook->AssignImageList(imageListDetector);

	m_DetectorControlsNotebook->AddPage
	(
		CreateDetectorPage
		(
			m_DetectorControlsNotebook, 
			absolute_text_ctrl_size, 
			relative_text_ctrl_size,
			set_btn_size,
			inc_dec_size,
			centerBitmap,
			homeBitmap
		), 
		"Detector",
		true,
		detectorImgIndex
	);

#ifndef _DEBUG
	m_DetectorControlsNotebook->Hide();
#endif // !_DEBUG

	m_OpticsControlsNotebook = new wxNotebook(right_side_panel, wxID_ANY);

	m_OpticsControlsNotebook->AssignImageList(imageListOptics);

	m_OpticsControlsNotebook->AddPage
	(
		CreateOpticsPage
		(
			m_OpticsControlsNotebook,
			absolute_text_ctrl_size,
			relative_text_ctrl_size,
			set_btn_size,
			inc_dec_size,
			centerBitmap,
			homeBitmap
		),
		"Optics",
		false,
		opticsImgIndexSupport
	);

#ifndef _DEBUG
	m_OpticsControlsNotebook->Hide();
#endif // !_DEBUG

	m_AuxControlsNotebook = new wxNotebook(right_side_panel, wxID_ANY);

	m_AuxControlsNotebook->AssignImageList(imageListAux);

	m_AuxControlsNotebook->AddPage
	(
		CreateAuxPage
		(
			m_AuxControlsNotebook,
			absolute_text_ctrl_size,
			relative_text_ctrl_size,
			set_btn_size,
			inc_dec_size,
			centerBitmap,
			homeBitmap
		),
		"Aux",
		false,
		auxImgIndex
	);

#ifndef _DEBUG
	m_AuxControlsNotebook->Hide();
#endif // !_DEBUG

	right_side_panel_sizer->Add(m_DetectorControlsNotebook, 0, wxEXPAND | wxALL, 5);
	right_side_panel_sizer->Add(m_OpticsControlsNotebook, 0, wxEXPAND | wxALL, 5);
	right_side_panel_sizer->Add(m_AuxControlsNotebook, 0, wxEXPAND | wxALL, 5);
	//right_side_panel_sizer->Add(sc_static_box_sizer, 0, wxEXPAND | wxLEFT | wxRIGHT, 2);

	/* Stop - shared across all three stage notebooks, always enabled, so a
	   move started on the wrong axis can be interrupted from one place */
	m_StopMotorsBtn = new wxButton
	(
		right_side_panel,
		MainFrameVariables::ID::RIGHT_SC_STOP_ALL_BTN,
		"STOP",
		wxDefaultPosition,
		wxSize(-1, 48)
	);
	m_StopMotorsBtn->SetBackgroundColour(wxColour(200, 30, 30));
	m_StopMotorsBtn->SetForegroundColour(*wxWHITE);
	{
		wxFont stopFont = m_StopMotorsBtn->GetFont();
		stopFont.SetPointSize(stopFont.GetPointSize() + 4);
		stopFont.SetWeight(wxFONTWEIGHT_BOLD);
		m_StopMotorsBtn->SetFont(stopFont);
	}

	right_side_panel_sizer->Add(m_StopMotorsBtn, 0, wxEXPAND | wxALL, 5);
}

void cMain::CreateCameraControls(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer)
{
	auto size = wxSize(16, 16);
	wxImageList* imageList = new wxImageList(size.GetWidth(), size.GetHeight(), true);

	int imgIndexCamera{}, imgIndexCameraROI{}, imgIndexCameraParameters{}, imgIndexPostprocessing{}, imgIndexSpectroscopy{};

	{
		auto bitmap = wxART_CAMERA;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(255, 128, 0);
		auto size = wxSize(16, 16);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexCamera = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_CROP_SQUARE;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(255, 0, 128);
		auto size = wxSize(16, 16);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexCameraROI = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_TEXTBOX_SETTINGS;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(128, 255, 255);
		auto size = wxSize(16, 16);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexCameraParameters = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_QUEUE_PLAY_NEXT;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(181, 230, 29);
		auto size = wxSize(16, 16);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexPostprocessing = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_ATTRACTIONS;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(112, 146, 190);
		auto size = wxSize(16, 16);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexSpectroscopy = imageList->Add(bmp);
	}

	m_CameraControlNotebook = new wxNotebook(right_side_panel, MainFrameVariables::ID::RIGHT_CAM_NOTEBOOK);

	m_CameraControlNotebook->AssignImageList(imageList);

	m_CameraControlNotebook->AddPage
	(
		CreateCameraPage(m_CameraControlNotebook), 
		"Camera",
#ifdef _DEBUG
		true,
#else
		true,
#endif // _DEBUG
		imgIndexCamera
	);

	m_CameraControlNotebook->AddPage
	(
		CreateCameraROIPage(m_CameraControlNotebook), 
		"ROI",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG
		imgIndexCameraROI
	);

	m_CameraControlNotebook->AddPage
	(
		CreateCameraParametersPage(m_CameraControlNotebook), 
		"Parameters",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG

		imgIndexCameraParameters
	);

	m_CameraControlNotebook->AddPage
	(
		CreateSpectroscopyPage(m_CameraControlNotebook), 
		"Spectroscopy",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG

		imgIndexSpectroscopy
	);

	m_CameraControlNotebook->AddPage
	(
		CreatePostprocessingPage(m_CameraControlNotebook), 
		"Postprocessing",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG

		imgIndexPostprocessing
	);

	right_side_panel_sizer->Add(m_CameraControlNotebook, 0, wxEXPAND | wxALL, 5);
}

void cMain::CreateTools(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer)
{
	auto size = wxSize(16, 16);
	wxImageList* imageList = new wxImageList(size.GetWidth(), size.GetHeight(), true);
	
	wxBitmap gridMeshBitmap{};
	{
		auto bitmap = wxART_GRID_4X4;
		auto client = wxART_CLIENT_MATERIAL_FILLED;
		auto color = wxColour(192, 192, 192);
		gridMeshBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}
		
	wxBitmap circleMeshBitmap{};
	{
		auto bitmap = wxART_CIRCLE;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(255, 128, 64);
		circleMeshBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}
	
	wxBitmap annulusBitmap{};
	{
		auto bitmap = wxART_TARGET;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(0, 255, 64);
		annulusBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}
	
	wxBitmap crosshairBitmap{};
	{
		auto bitmap = wxART_ARROW_TRENDING_LINES;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(128, 128, 255);
		crosshairBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}
	
	auto imgIndexGridMesh = imageList->Add(gridMeshBitmap);
	auto imgIndexCircleMesh = imageList->Add(circleMeshBitmap);
	auto imgIndexAnnulus = imageList->Add(annulusBitmap);
	auto imgIndexCrosshair = imageList->Add(crosshairBitmap);
	
	m_ToolsControlsNotebook = new wxNotebook(right_side_panel, wxID_ANY);

	m_ToolsControlsNotebook->AssignImageList(imageList);

	m_ToolsControls = std::make_unique<MainFrameVariables::ToolsTabControls>();

	m_ToolsControlsNotebook->AddPage
	(
		CreateCrosshairPage(m_ToolsControlsNotebook), 
		"Crosshair",
#ifdef _DEBUG
		true,
#else
		true,
#endif // _DEBUG
		imgIndexCrosshair
	);

	m_ToolsControlsNotebook->AddPage
	(
		CreateAnnulusPage(m_ToolsControlsNotebook), 
		"Annulus",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG
		imgIndexAnnulus
	);

	m_ToolsControlsNotebook->AddPage
	(
		CreateGridMeshPage(m_ToolsControlsNotebook), 
		"Grid Mesh",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG
		imgIndexGridMesh
	);

	m_ToolsControlsNotebook->AddPage
	(
		CreateCircleMeshPage(m_ToolsControlsNotebook), 
		"Circle Mesh",
#ifdef _DEBUG
		false,
#else
		false,
#endif // _DEBUG
		imgIndexCircleMesh
	);

	m_ToolsControlsNotebook->Show(false);
#ifndef _DEBUG
#endif // !_DEBUG

	right_side_panel_sizer->Add(m_ToolsControlsNotebook, 0, wxEXPAND | wxALL, 5);
}

void cMain::CreateMeasurement(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer)
{
	auto size = wxSize(16, 16);
	wxImageList* imageList = new wxImageList(size.GetWidth(), size.GetHeight(), true);

	wxBitmap measurementBitmap{};
	{
		auto bitmap = wxART_RULER;
		auto client = wxART_CLIENT_FLUENTUI_FILLED;
		auto color = wxColour(128, 0, 64);
		measurementBitmap = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);
	}

	m_MeasurementNotebook = new wxNotebook(right_side_panel, wxID_ANY);

	m_MeasurementNotebook->AssignImageList(imageList);
	auto imgIndexMeasurement = imageList->Add(measurementBitmap);

	m_MeasurementNotebook->AddPage
	(
		CreateMeasurementPage(m_MeasurementNotebook), 
		"Measurement",
#ifdef _DEBUG
		true,
#else
		true,
#endif // _DEBUG
		imgIndexMeasurement
	);

	right_side_panel_sizer->Add(m_MeasurementNotebook, 1, wxEXPAND | wxLEFT | wxRIGHT, 5);
}

auto cMain::OnEnableDarkMode(wxCommandEvent& evt) -> void
{
	auto currID = MainFrameVariables::ID::MENUBAR_WINDOW_ENABLE_DARK_MODE;
	auto currState = m_MenuBar->menu_window->IsChecked(currID);
	
	m_Config->dark_mode_on = currState;
	RewriteInitializationFile();

	auto bckgColour = m_DefaultAppearanceColor;

	m_CamPreview->SetBackgroundColour(m_DefaultAppearanceColor);
	
	if (currState)
	{
		m_CamPreview->SetBackgroundColour(m_BlackAppearanceColor);

		bckgColour = m_BlackAppearanceColor;
	}

	m_Settings->SetBackgroundColor(bckgColour);
	
	m_VerticalToolBar->tool_bar->SetBackgroundColour(bckgColour);

	m_HorizontalToolBar->tool_bar->SetBackgroundColour(bckgColour);

	m_RightSidePanel->SetBackgroundColour(bckgColour);
	
	m_DetectorControlsNotebook->SetBackgroundColour(bckgColour);
	
	m_OpticsControlsNotebook->SetBackgroundColour(bckgColour);

	m_AuxControlsNotebook->SetBackgroundColour(bckgColour);
	
	m_CameraControlNotebook->SetBackgroundColour(bckgColour);

	if (m_CameraTelemetryPanel) m_CameraTelemetryPanel->SetBackgroundColor(bckgColour);
	
	m_ToolsControlsNotebook->SetBackgroundColour(bckgColour);
	
	m_MeasurementNotebook->SetBackgroundColour(bckgColour);

	m_HistogramPanel->SetBackgroundColor(bckgColour);

	m_SpectroscopyHistogramPanel->SetBackgroundColor(bckgColour);
	
	Refresh();
}

auto cMain::OnAbout(wxCommandEvent& evt) -> void
{
	HelpLauncher::Open(wxEmptyString, this);
}

auto cMain::OnApplicationVersion(wxCommandEvent& evt) -> void
{
	wxAboutDialogInfo info;
	info.SetName(m_AppName);
	auto majorVerStr = wxString::Format(wxT("%i"), MAJOR_VERSION);
	auto minorVerStr = wxString::Format(wxT("%i"), MINOR_VERSION);
	info.SetVersion(majorVerStr + "." + minorVerStr + ".{#CommitNumber}");

	info.SetIcon(logo_xpm);

	wxString description = wxString::Format
	(
		"An application for scientists and engineers that integrates with Tucsen, Ximea and Moravian Instruments cameras and motorized stages.\n\n"
		"Build date: %s-%s-%s",
		wxT("{#CurrentYear}"),
		wxT("{#CurrentMonth}"),
		wxT("{#CurrentDay}")
	);

	info.SetDescription(description);

	info.SetCopyright("(C) {#CurrentYear} Rigaku Innovative Technologies Europe s.r.o.");
	info.SetWebSite("https://rigaku.com");
	info.AddDeveloper("Andrej Pcelovodov");

	wxAboutBox(info);
}

auto cMain::OnFWHMButton(wxCommandEvent& evt) -> void
{
	m_IsFWHMChecked = !m_IsFWHMChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING;
	auto currState = m_IsFWHMChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->ActivateFWHMDisplaying
	(
		currState
	);
}

auto cMain::OnGridMeshButton(wxCommandEvent& evt) -> void
{	
	m_IsGridMeshChecked = !m_IsGridMeshChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING;
	auto currState = m_IsGridMeshChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->ActivateGridMeshDisplaying
	(
		currState
	);

	auto displayTabs = m_IsCrossHairChecked || m_IsCircleMeshChecked || m_IsGridMeshChecked || m_IsAnnulusChecked;

	m_ToolsControlsNotebook->Show(displayTabs);

	if (currState)
		m_ToolsControlsNotebook->SetSelection(2);

	ReLayoutRightPanel();
}

auto cMain::OnGridMeshTxtCtrl(wxCommandEvent& evt) -> void
{
	int textInt{ 1 };
	m_ToolsControls->gridMeshStepTxtCtrl->GetValue().ToInt(&textInt);

	m_Config->grid_mesh_step_px = textInt;
	RewriteInitializationFile();

	m_CamPreview->SetGridMeshStepPX(m_Config->grid_mesh_step_px);
	Refresh();
}

auto cMain::OnFocusCenterButton(wxCommandEvent& evt) -> void
{
	m_IsFocusCenterChecked = !m_IsFocusCenterChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING;
	auto currState = m_IsFocusCenterChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->ActivateFocusCenterDisplaying
	(
		currState
	);
}

auto cMain::OnCircleMeshButton(wxCommandEvent& evt) -> void
{
	m_IsCircleMeshChecked = !m_IsCircleMeshChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING;
	auto currState = m_IsCircleMeshChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->ActivateCircleMeshDisplaying
	(
		currState
	);
	
	auto displayTabs = m_IsCrossHairChecked || m_IsCircleMeshChecked || m_IsGridMeshChecked || m_IsAnnulusChecked;

	m_ToolsControlsNotebook->Show(displayTabs);

	if (currState)
		m_ToolsControlsNotebook->SetSelection(3);

	ReLayoutRightPanel();
}

auto cMain::OnCircleMeshTxtCtrl(wxCommandEvent& evt) -> void
{
	int textInt{ 1 };
	m_ToolsControls->circleMeshStepTxtCtrl->GetValue().ToInt(&textInt);

	m_Config->circle_mesh_step_px = textInt;
	RewriteInitializationFile();

	m_CamPreview->SetCircleMeshStepPX(m_Config->circle_mesh_step_px);
	Refresh();
}

void cMain::CreateProgressBar()
{
	wxSize size_of_progress_bar{ 400, 190 };
	wxPoint start_point_progress_bar
	{ 
		0, 0
	};

#ifdef _DEBUG
	//m_ProgressBar->Show();
#endif // _DEBUG
}

void cMain::OnSingleShotCameraImage(wxCommandEvent& evt)
{
	constexpr auto raise_exception_msg = []()
		{
			wxString title = "Connection error";
			wxMessageBox(
				wxT
				(
					"Current camera can't provide a single shot."
					"\nPlease, check if the camera is connected properly and restart the program."
				),
				title,
				wxICON_ERROR);
		};

	LOG("Started: " + wxString(__FUNCSIG__));

	if (!m_CameraControl || !m_CameraControl->IsConnected())
	{
		raise_exception_msg();
		HandleCameraDisconnected();
		return;
	}

	wxBusyCursor busy_cursor{};

	auto out_dir = EnsureOutputDirectory();
	if (out_dir.IsEmpty())
		return;

	UpdateSpectroscopySettingsFromControls();

	wxString exposure_time_str = m_CameraTabControls->camExposure->GetValue().IsEmpty()
		? wxString("1")
		: m_CameraTabControls->camExposure->GetValue();

	int exposure_time = std::max(1, std::abs(wxAtoi(exposure_time_str))) * 1000; // [us]

	int spectroscopyFrameCount = 1;

	if (m_SpectroscopyEnabled)
	{
		const double smallExposureMs = std::clamp(m_SpectroscopySmallExposureMs, 0.001, 1'000'000.0);

		spectroscopyFrameCount = static_cast<int>(
			std::clamp<unsigned long long>(m_SpectroscopyCycleCount, 1ull, 1000000ull)
			);

		exposure_time = static_cast<int>(std::max(1.0, std::round(smallExposureMs * 1000.0))); // [us]

		ResetSpectroscopyHistogram(true);
	}

	auto start_live_capturing_after_ss = m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue();

	wxCommandEvent artStartStopLiveCapturing
	(
		wxEVT_TOGGLEBUTTON,
		MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN
	);

	if (start_live_capturing_after_ss)
	{
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);
		ProcessEvent(artStartStopLiveCapturing);
	}

	InitLogging();

	const auto file_name =
		std::string(out_dir.mb_str()) +
		std::string("\\") +
		MainFrameVariables::GenerateFilenameWithTimestamp(exposure_time, m_SpectroscopyEnabled ? "spectroscopy_ss" : "ss");

	const auto spectroscopy_histogram_base_name =
		std::string(out_dir.mb_str()) +
		std::string("\\") +
		MainFrameVariables::GenerateFilenameWithTimestamp(exposure_time, "spectroscopy_histogram");

	m_CameraControl->SetExposureTime(exposure_time);

	auto cameraDataType = m_CameraControl->GetCameraDataType();

	int binning{ 1 };
	m_CameraTabControls->camBinning->GetString(m_CameraTabControls->camBinning->GetCurrentSelection()).ToInt(&binning);

	m_ResumeLiveAfterSingleShot = start_live_capturing_after_ss;

	const int sensorW = static_cast<int>(m_CameraControl->GetWidth());
	const int sensorH = static_cast<int>(m_CameraControl->GetHeight());

	const wxRect roi = GetRequestedRoi0Based(m_CameraROIToolsControls.get(), sensorW, sensorH);
	const bool roiActive = (roi.width != sensorW) || (roi.height != sensorH) || (roi.x != 0) || (roi.y != 0);

	bool usedHardwareROI = false;

	if (roiActive)
	{
		m_CameraControl->SetHardwareROI(roi.x, roi.y, roi.width, roi.height);

		auto actualROI = m_CameraControl->GetHardwareROI();
		auto actualROIRect = wxRect(actualROI.startX, actualROI.startY, actualROI.width, actualROI.height);

		usedHardwareROI = roi == actualROIRect;
	}

	if (m_TemperatureThread)
		m_TemperatureThread->Pause();

	const int singleExposureMs = std::max(1, exposure_time / 1000);
	// The exposure gauge always represents one camera exposure, not the whole spectroscopy cycle.
	StartSingleShotExposureUI(singleExposureMs);

	// Counted so that OnExit can wait for this detached thread before the frame is destroyed
	m_SingleShotInFlight.fetch_add(1);

	std::thread
	(
		[
			this,
			exposure_time,
			binning,
			cameraDataType,
			file_name,
			spectroscopy_histogram_base_name,
			sensorW,
			sensorH,
			roiActive,
			usedHardwareROI,
			roi,
			spectroscopyFrameCount,
			spectroscopyEnabled = m_SpectroscopyEnabled
		]()
	{
		struct InFlightGuard
		{
			std::atomic<int>& counter;
			~InFlightGuard() { counter.fetch_sub(1); }
		} inFlightGuard{ m_SingleShotInFlight };

		try
		{
			if (!m_CameraControl || !m_CameraControl->IsConnected())
			{
				MainFrameVariables::SingleShotPayload payload;
				payload.ok = false;
				payload.err = "Camera disconnected.";
				payload.spectroscopyBatch = spectroscopyEnabled;
				payload.spectroscopyBatchFinished = true;

				auto* evt = new wxThreadEvent(wxEVT_THREAD, MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE);
				evt->SetPayload(payload);
				wxQueueEvent(this, evt);
				return;
			}

			m_CameraControl->SetExposureTime(exposure_time);

			for (int frameIndex = 0; frameIndex < spectroscopyFrameCount; ++frameIndex)
			{
				if (spectroscopyEnabled)
				{
					MainFrameVariables::SingleShotPayload exposureStartedPayload;
					
					exposureStartedPayload.exposureStarted = true;
					exposureStartedPayload.spectroscopyBatch = true;
					exposureStartedPayload.spectroscopyFrameIndex = frameIndex + 1;
					exposureStartedPayload.spectroscopyFrameCount = spectroscopyFrameCount;
					exposureStartedPayload.spectroscopyBatchFinished = false;
					
					auto* exposureStartedEvt = new wxThreadEvent
					 (
						wxEVT_THREAD,
						MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE
						 );
				
					exposureStartedEvt->SetPayload(exposureStartedPayload);
					wxQueueEvent(this, exposureStartedEvt);
				}

				MainFrameVariables::SingleShotPayload payload;

				payload.binning = binning;
				payload.dataType = cameraDataType;

				payload.spectroscopyBatch = spectroscopyEnabled;
				payload.spectroscopyFrameIndex = frameIndex + 1;
				payload.spectroscopyFrameCount = spectroscopyFrameCount;
				payload.spectroscopyBatchFinished = (frameIndex + 1) >= spectroscopyFrameCount;

				payload.spectroscopyHistogramBaseFilePath = spectroscopy_histogram_base_name;

				if (!spectroscopyEnabled)
				{
					payload.outFilePath = file_name;
				}
				else
				{
#ifdef _DEBUG
					/*
						Debug mode: keep the final filtered spectroscopy frame for diagnostics.
						Release mode must not create TIFF images during spectroscopy.
					*/
					payload.outFilePath = payload.spectroscopyBatchFinished ? file_name : std::string();
#else
					payload.outFilePath.clear();
#endif
				}

				auto imgPtr = m_CameraControl->GetImage(); // BLOCKS here

				if (!imgPtr)
				{
					payload.ok = false;
					payload.err = "GetImage() returned null.";
					payload.spectroscopyBatchFinished = true;

					auto* evt = new wxThreadEvent(wxEVT_THREAD, MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE);
					evt->SetPayload(payload);
					wxQueueEvent(this, evt);
					return;
				}

				int gotW = sensorW;
				int gotH = sensorH;

				if (roiActive && usedHardwareROI)
				{
					gotW = roi.width;
					gotH = roi.height;
				}

				payload.w = roiActive ? roi.width : gotW;
				payload.h = roiActive ? roi.height : gotH;

				payload.img.resize(static_cast<size_t>(payload.w) * static_cast<size_t>(payload.h));

				if (!roiActive)
				{
					std::memcpy
					(
						payload.img.data(),
						imgPtr,
						sizeof(unsigned short) * payload.img.size()
					);
				}
				else if (usedHardwareROI)
				{
					std::memcpy
					(
						payload.img.data(),
						imgPtr,
						sizeof(unsigned short) * payload.img.size()
					);
				}
				else
				{
					MainFrameVariables::CropU16Rect(imgPtr, gotW, gotH, roi, payload.img.data());
				}

				payload.ok = true;

				auto* evt = new wxThreadEvent(wxEVT_THREAD, MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE);
				evt->SetPayload(payload);
				wxQueueEvent(this, evt);
			}
		}
		catch (...)
		{
			MainFrameVariables::SingleShotPayload payload;
			payload.ok = false;
			payload.err = "Exception during single shot acquisition.";
			payload.spectroscopyBatch = spectroscopyEnabled;
			payload.spectroscopyBatchFinished = true;

			auto* evt = new wxThreadEvent(wxEVT_THREAD, MainFrameVariables::ID::THREAD_SINGLE_SHOT_CAPTURE);
			evt->SetPayload(payload);
			wxQueueEvent(this, evt);
		}

	}
	).detach();

	LOG("Finished: " + wxString(__FUNCSIG__));
}

void cMain::StartSingleShotExposureUI(int durationMs)
{
	m_SingleShotDurationMs = std::max(1, durationMs);
	m_SingleShotStartMs = wxGetUTCTimeMillis();

	m_ExposureGauge->Show();
	m_ExposureProgressStaticText->Show();

	DisableControlsBeforeCapturing();

	Layout();

	// 10 Hz update is plenty
	m_SingleShotExposureTimer.Start(100);
}

void cMain::StopSingleShotExposureUI()
{
	if (m_SingleShotExposureTimer.IsRunning())
		m_SingleShotExposureTimer.Stop();

	m_ExposureGauge->Hide();
	m_ExposureProgressStaticText->Hide();

	m_ExposureGauge->SetValue(0);
	m_ExposureProgressStaticText->SetLabel(wxString("Exposure finished."));

	Layout();

	// optional: clear status bar text
	// SetStatusText("", 0);
}

void cMain::RestartSingleShotExposureUI(int durationMs)
{
	m_SingleShotDurationMs = std::max(1, durationMs);
	m_SingleShotStartMs = wxGetUTCTimeMillis();
	
	if (m_ExposureGauge)
	{
		m_ExposureGauge->SetRange(100);
		m_ExposureGauge->SetValue(0);
		m_ExposureGauge->Show();
	}

	if (m_ExposureProgressStaticText)
	{
		m_ExposureProgressStaticText->SetLabel(wxString::Format("Exposing... 0.0s / %.1fs", m_SingleShotDurationMs / 1000.0));
		m_ExposureProgressStaticText->Show();
	}
}

void cMain::OnSingleShotExposureTimer(wxTimerEvent& evt)
{
	const wxLongLong now = wxGetUTCTimeMillis();
	const wxLongLong elapsed = now - m_SingleShotStartMs;

	auto elapsedMs = static_cast<int>(std::max<wxLongLong>(0, elapsed.GetValue()).GetValue());
	const int remainingMs = std::max(0, m_SingleShotDurationMs - elapsedMs);

	const double elapsedS = elapsedMs / 1000.0;
	const double totalS = m_SingleShotDurationMs / 1000.0;
	const double remS = remainingMs / 1000.0;

	int pct = (int)(100.0 * (double)elapsedMs / (double)m_SingleShotDurationMs);
	pct = std::clamp(pct, 0, 100);

	m_ExposureGauge->SetValue(pct);
	m_ExposureProgressStaticText->SetLabel
	(
		wxString::Format
		(
			wxT("Exposing... %.1fs / %.1fs (%.1fs left)"),
			elapsedS,
			totalS,
			remS
		)
	);

	// optional: also show in status bar
	// SetStatusText(wxString::Format("Exposure: %.1fs left", remS), 0);
}

void cMain::OnSingleShotCaptureFinished(wxThreadEvent& evt)
{
	MainFrameVariables::SingleShotPayload payload = evt.GetPayload<MainFrameVariables::SingleShotPayload>();

	if (payload.exposureStarted)
	 {
		RestartSingleShotExposureUI
		(
			static_cast<int>
			(
				std::max
				 (
					1.0,
					std::round(m_SpectroscopySmallExposureMs)
				 )
			)
		 );
	
		return;
	}

	if (!payload.ok)
	{
		StopSingleShotExposureUI();

		wxMessageBox
		(
			payload.err.IsEmpty() ? wxString("Single shot failed.") : payload.err,
			wxString("Connection error"),
			wxICON_ERROR
		);

		HandleCameraDisconnected();
		EnableControlsAfterCapturing();
		return;
	}

	if (payload.spectroscopyBatch && m_SpectroscopyHistogramPanel)
	{
		m_SpectroscopyHistogramPanel->SetAcquisitionPosition
		(
			static_cast<unsigned long long>(payload.spectroscopyFrameIndex),
			static_cast<unsigned long long>(payload.spectroscopyFrameCount),
			1
		);
	}

	DisplayAndSaveImageFromTheCamera
	(
		payload.img.data(),
		wxSize(payload.w, payload.h),
		m_RequestedRoi0,
		payload.binning,
		payload.dataType,
		payload.outFilePath,
		payload.spectroscopyBatchFinished
	);

	if (payload.spectroscopyBatch && m_ExposureProgressStaticText)
	{
		m_ExposureProgressStaticText->SetLabel
		(
			wxString::Format
			(
				wxT("Spectroscopy single shot... frame %i / %i"),
				payload.spectroscopyFrameIndex,
				payload.spectroscopyFrameCount
			)
		);
	}

	if (payload.spectroscopyBatch && !payload.spectroscopyBatchFinished)
		return;

	if (payload.spectroscopyBatch && payload.spectroscopyBatchFinished)
	{
		ExportSpectroscopyAccumulatedHistogramAfterBatch(payload.spectroscopyHistogramBaseFilePath);
	}

	if (m_TemperatureThread)
		m_TemperatureThread->Resume();

	StopSingleShotExposureUI();

	EnableControlsAfterCapturing();

	if (m_CamPreview)
		m_CamPreview->ResetFPS();

	if (m_ResumeLiveAfterSingleShot)
	{
		wxCommandEvent artStartStopLiveCapturing
		(
			wxEVT_TOGGLEBUTTON,
			MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN
		);

		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
		ProcessEvent(artStartStopLiveCapturing);
	}
}

auto cMain::StartContinuousExposureUI(int durationMs) -> void
{
	// durationMs is expected in [ms]
	m_ContinuousDurationMs = std::max(1, durationMs);
	m_ContinuousStartMs = wxGetUTCTimeMillis();
	m_ContinuousExposureEnabled = true;

	m_AppProgressIndicator = std::make_unique<wxAppProgressIndicator>(this, 100);
	m_AppProgressIndicator->SetValue(0);

	if (m_ExposureGauge)
	{
		m_ExposureGauge->SetRange(100);
		m_ExposureGauge->SetValue(0);
		m_ExposureGauge->Show();
	}
	if (m_ExposureProgressStaticText)
	{
		m_ExposureProgressStaticText->SetLabel(
			wxString::Format("Exposing... 0.0s / %.1fs", m_ContinuousDurationMs / 1000.0));
		m_ExposureProgressStaticText->Show();
	}

	Layout();

	// 10 Hz update is plenty
	if (!m_ContinuousExposureTimer.IsRunning())
		m_ContinuousExposureTimer.Start(100);
}

auto cMain::StopContinuousExposureUI() -> void
{
	m_ContinuousExposureEnabled = false;

	if (m_AppProgressIndicator)
		m_AppProgressIndicator->Reset();

	if (m_ContinuousExposureTimer.IsRunning())
		m_ContinuousExposureTimer.Stop();

	if (m_ExposureGauge)
	{
		m_ExposureGauge->SetValue(0);
		m_ExposureGauge->Hide();
	}
	if (m_ExposureProgressStaticText)
	{
		m_ExposureProgressStaticText->SetLabel(wxString(""));
		m_ExposureProgressStaticText->Hide();
	}

	Layout();
}

auto cMain::OnContinuousExposureTimer(wxTimerEvent& evt) -> void
{
	if (!m_ContinuousExposureEnabled)
		return;
	if (!m_ExposureGauge || !m_ExposureProgressStaticText)
		return;

	const wxLongLong now = wxGetUTCTimeMillis();
	const wxLongLong elapsed = now - m_ContinuousStartMs;

	const auto elapsedMsLL = std::max<wxLongLong>(0, elapsed.GetValue());
	const auto maxInt = static_cast<wxLongLong>(std::numeric_limits<int>::max());
	const int elapsedMs = static_cast<int>(std::min<wxLongLong>(elapsedMsLL, maxInt).GetValue());

	LOGI("Elapsed [ms]: ", elapsedMs);

	const int remainingMs = std::max(0, m_ContinuousDurationMs - elapsedMs);

	const double elapsedS = elapsedMs / 1000.0;
	const double totalS = m_ContinuousDurationMs / 1000.0;
	const double remS = remainingMs / 1000.0;

	int pct = (int)(100.0 * (double)elapsedMs / (double)m_ContinuousDurationMs);
	pct = std::clamp(pct, 0, 100);
	m_ExposureGauge->SetValue(pct);
	m_AppProgressIndicator->SetValue(pct);

	LOGI("Progress: ", pct);

	if (elapsedMs <= m_ContinuousDurationMs)
	{
		m_ExposureProgressStaticText->SetLabel(
			wxString::Format("Exposing... %.1fs / %.1fs (%.1fs left)", elapsedS, totalS, remS));
	}
	else
	{
		// Exposure time is over, waiting for readout/transfer.
		const double extraS = (elapsedMs - m_ContinuousDurationMs) / 1000.0;

		auto progressText = wxString("Readout");
		progressText += m_StartStopMeasurementTglBtn->GetValue() ? wxString("+ Stage Movement... ") : wxString("");
		progressText += wxString::Format
			(
				"+%.1fs (exp %.1fs)",
				extraS,
				totalS
			);

		m_ExposureProgressStaticText->SetLabel(progressText);
	}
}

auto cMain::RestartContinuousExposureUI() -> void
{
	if (!m_ContinuousExposureEnabled)
		return;

	// Restart countdown from "now".
	m_ContinuousStartMs = wxGetUTCTimeMillis();

	if (m_ExposureGauge)
	{
		m_ExposureGauge->SetRange(100);
		m_ExposureGauge->SetValue(0);
		m_ExposureGauge->Show();
	}

	if (m_AppProgressIndicator)
		m_AppProgressIndicator->SetValue(0);

	if (m_ExposureProgressStaticText)
	{
		m_ExposureProgressStaticText->SetLabel(
			wxString::Format("Exposing... 0.0s / %.1fs", m_ContinuousDurationMs / 1000.0));
		m_ExposureProgressStaticText->Show();
	}

	if (!m_ContinuousExposureTimer.IsRunning())
		m_ContinuousExposureTimer.Start(100);
}

auto cMain::DisplayAndSaveImageFromTheCamera
(
	unsigned short* const imgPtr,
	const wxSize& originalImgSize,
	const wxRect& roi0Based,
	const int& binning,
	const CameraControlVariables::ImageDataTypes dataType,
	const std::string outFilePath,
	const bool spectroscopyBatchFinished
) -> void
{
	SCOPE_TIMER("DisplayAndSaveImageFromTheCamera");

	auto extractSensorROI =
		[](const cv::Mat& fullFrame, const int targetW, const int targetH, const int start_X, const int start_Y) -> cv::Mat
		{
			if (fullFrame.empty() || targetW <= 0 || targetH <= 0)
				return cv::Mat();

			/*
				If the camera already returned the requested ROI, use it directly.
				This is the common path for hardware ROI and for Single Shot after
				the acquisition thread has already cropped the frame.
			*/
			if (fullFrame.cols == targetW && fullFrame.rows == targetH)
				return fullFrame;

			const int startX = std::clamp(start_X, 0, std::max(0, fullFrame.cols - 1));
			const int startY = std::clamp(start_Y, 0, std::max(0, fullFrame.rows - 1));

			const int roiW = std::min(targetW, fullFrame.cols - startX);
			const int roiH = std::min(targetH, fullFrame.rows - startY);

			if (roiW <= 0 || roiH <= 0)
				return cv::Mat();

			return fullFrame(cv::Rect(startX, startY, roiW, roiH));
		};

	m_rawMat = cv::Mat(originalImgSize.GetHeight(), originalImgSize.GetWidth(), CV_16UC1, imgPtr);

	/*
		Normalize the input for both Single Shot and Live View:
		- if the payload is already cropped to ROI, this returns m_rawMat;
		- if Live View sends a full frame and software ROI is active, this crops it here.
		All downstream processing must use captureRoiMat, not m_rawMat.
	*/
	cv::Mat captureRoiMat = extractSensorROI
	(
		m_rawMat,
		roi0Based.GetWidth(),
		roi0Based.GetHeight(),
		roi0Based.GetLeft(),
		roi0Based.GetTop()
	);

	if (captureRoiMat.empty())
		captureRoiMat = m_rawMat;

	const auto binningMode = m_Config->binning_sum_mode
		? MainFrameVariables::BINNING_SUM
		: MainFrameVariables::BINNING_AVERAGE;

	const int bin = std::max(1, binning);
	const bool sum = (binningMode == MainFrameVariables::BINNING_SUM);

	const int outW = std::max(1, captureRoiMat.cols / bin);
	const int outH = std::max(1, captureRoiMat.rows / bin);

	ensureMat(m_binnedMat, outH, outW);

	// Foreground binning
	cv::resize(captureRoiMat, m_binnedMat, m_binnedMat.size(), 0, 0, cv::INTER_AREA);

	if (sum)
	{
		m_binnedMat.convertTo(m_binnedMat, CV_32F);
		m_binnedMat *= static_cast<float>(bin * bin);
		cv::min(m_binnedMat, 65535.0f, m_binnedMat);
		m_binnedMat.convertTo(m_binnedMat, CV_16U);
	}

	const wxPoint captureRoiOrigin
	(
		roi0Based.GetLeft(),
		roi0Based.GetTop()
	);

	// Background: cached to current size and ROI origin
	if
		(
			m_BackgroundSubtractionCheckBox->IsChecked() &&
			(
				m_bgBinnedMat.empty() ||
				m_bgBinnedMat.size() != m_binnedMat.size() ||
				m_bgRoiOriginSS != captureRoiOrigin
				)
			)
	{
		const cv::Mat bgAtCaptureROI = extractSensorROI
		(
			m_bgMat,
			captureRoiMat.cols,
			captureRoiMat.rows,
			roi0Based.GetLeft(),
			roi0Based.GetTop()
		);

		if (bgAtCaptureROI.empty())
		{
			m_bgBinnedMat.release();
		}
		else
		{
			ensureMat(m_bgBinnedMat, outH, outW);
			cv::resize(bgAtCaptureROI, m_bgBinnedMat, m_bgBinnedMat.size(), 0, 0, cv::INTER_AREA);

			if (sum)
			{
				m_bgBinnedMat.convertTo(m_bgBinnedMat, CV_32F);
				m_bgBinnedMat *= static_cast<float>(bin * bin);
				cv::min(m_bgBinnedMat, 65535.0f, m_bgBinnedMat);
				m_bgBinnedMat.convertTo(m_bgBinnedMat, CV_16U);
			}
		}

		m_bgRoiOriginSS = captureRoiOrigin;
	}

	// Background subtraction
	if (m_BackgroundSubtractionCheckBox->IsChecked() && !m_bgBinnedMat.empty())
	{
		ensureMat(m_work1, outH, outW);
		cv::subtract(m_binnedMat, m_bgBinnedMat, m_work1, cv::noArray(), CV_16U);
	}
	else
	{
		m_work1.release();
	}

	// Flat Field Correction
	if
		(
			m_FlatFieldCorrectionCheckBox &&
			m_FlatFieldCorrectionCheckBox->IsChecked() &&
			!m_ffLoFull.empty() &&
			!m_ffHiFull.empty()
			)
	{
		const bool needRebin =
			m_ffLoBinned.empty() ||
			m_ffHiBinned.empty() ||
			m_ffLoBinned.cols != outW ||
			m_ffLoBinned.rows != outH ||
			(m_ffBinningSS != static_cast<unsigned short>(binning)) ||
			(m_ffModeSS != binningMode) ||
			(m_ffRoiOriginSS != captureRoiOrigin);

		if (needRebin)
		{
			m_ffLoBinned.create(outH, outW, CV_16UC1);
			m_ffHiBinned.create(outH, outW, CV_16UC1);

			const cv::Mat ffLoAtCaptureROI = extractSensorROI
			(
				m_ffLoFull,
				captureRoiMat.cols,
				captureRoiMat.rows,
				roi0Based.GetLeft(),
				roi0Based.GetTop()
			);

			const cv::Mat ffHiAtCaptureROI = extractSensorROI
			(
				m_ffHiFull,
				captureRoiMat.cols,
				captureRoiMat.rows,
				roi0Based.GetLeft(),
				roi0Based.GetTop()
			);

			if (ffLoAtCaptureROI.empty() || ffHiAtCaptureROI.empty())
			{
				m_ffLoBinned.release();
				m_ffHiBinned.release();
			}
			else
			{
				cv::resize(ffLoAtCaptureROI, m_ffLoBinned, m_ffLoBinned.size(), 0, 0, cv::INTER_AREA);
				cv::resize(ffHiAtCaptureROI, m_ffHiBinned, m_ffHiBinned.size(), 0, 0, cv::INTER_AREA);

				if (sum)
				{
					m_ffLoBinned.convertTo(m_ffLoBinned, CV_32F);
					m_ffHiBinned.convertTo(m_ffHiBinned, CV_32F);

					const float s = static_cast<float>(bin * bin);

					m_ffLoBinned *= s;
					m_ffHiBinned *= s;

					cv::min(m_ffLoBinned, 65535.0f, m_ffLoBinned);
					cv::min(m_ffHiBinned, 65535.0f, m_ffHiBinned);

					m_ffLoBinned.convertTo(m_ffLoBinned, CV_16U);
					m_ffHiBinned.convertTo(m_ffHiBinned, CV_16U);
				}
			}

			m_ffBinningSS = static_cast<unsigned short>(binning);
			m_ffModeSS = binningMode;
			m_ffRoiOriginSS = captureRoiOrigin;
		}

		if (!m_ffLoBinned.empty() && !m_ffHiBinned.empty())
		{
			cv::Mat src16 = m_work1.empty() ? m_binnedMat : m_work1;

			cv::Mat src32;
			cv::Mat blk32;
			cv::Mat wht32;

			src16.convertTo(src32, CV_32F);
			m_ffLoBinned.convertTo(blk32, CV_32F);
			m_ffHiBinned.convertTo(wht32, CV_32F);

			cv::Mat num32;
			cv::subtract(src32, blk32, num32);
			cv::max(num32, 0.0f, num32);

			cv::Mat denom32;
			cv::subtract(wht32, blk32, denom32);
			cv::max(denom32, 1.0f, denom32);

			double meanDen = cv::mean(denom32)[0];

			if (meanDen <= 0.0)
				meanDen = 1.0;

			cv::Mat gain32;
			cv::divide(static_cast<float>(meanDen), denom32, gain32);

			cv::Mat corr32;
			cv::multiply(num32, gain32, corr32);
			cv::min(corr32, 65535.0f, corr32);

			ensureMat(m_work1, outH, outW);
			corr32.convertTo(m_work1, CV_16U);
		}
	}

	// Median blur
	if (m_Config && m_Config->median_blur_on && m_Config->median_blur_ksize > 1)
	{
		const int k = (m_Config->median_blur_ksize % 2)
			? m_Config->median_blur_ksize
			: m_Config->median_blur_ksize + 1;

		ensureMat(m_work2, outH, outW);
		cv::medianBlur(m_work1.empty() ? m_binnedMat : m_work1, m_work2, k);
	}
	else
	{
		m_work2 = (m_work1.empty() ? m_binnedMat : m_work1);
	}

	cv::Mat m_final = m_work2;

	if (m_MirrorH)
		cv::flip(m_final, m_final, 1);

	if (m_MirrorV)
		cv::flip(m_final, m_final, 0);

	if (m_Rotation == Rotation90::CW)
		cv::rotate(m_final, m_final, cv::ROTATE_90_CLOCKWISE);

	if (m_Rotation == Rotation90::CCW)
		cv::rotate(m_final, m_final, cv::ROTATE_90_COUNTERCLOCKWISE);

	if (dataType == CameraControlVariables::ImageDataTypes::RAW_12BIT)
	{
		cv::min(m_final, 4095, m_final);
	}

	if (m_SpectroscopyEnabled)
	{
		ApplySpectroscopyProcessing
		(
			m_final,
			dataType,
			true,
#ifdef _DEBUG
			spectroscopyBatchFinished
#else
			false
#endif
		);

#ifdef _DEBUG
		if (spectroscopyBatchFinished && !outFilePath.empty())
		{
			wxFileName file(outFilePath);

			if (wxDir::Exists(file.GetPath()))
				cv::imwrite(file.GetFullPath().ToStdString(), m_final);
		}
#endif

		return;
	}

	const size_t totalPx =
		static_cast<size_t>(m_final.rows) *
		static_cast<size_t>(m_final.cols);

	const double frac = 2e-5;
	const unsigned int minimumCount = std::max(5u, static_cast<unsigned int>(totalPx * frac));

	unsigned short minValue{}, maxValue{};

	const size_t histSize =
		(dataType == CameraControlVariables::ImageDataTypes::RAW_12BIT)
		? 4096
		: 65536;

	auto histogram = std::make_unique<unsigned long long[]>(histSize);

	if
		(
			!CalculateHistogram
			(
				reinterpret_cast<unsigned short*>(m_final.data),
				m_final.cols,
				m_final.rows,
				minimumCount,
				histogram.get(),
				&minValue,
				&maxValue,
				dataType
			)
			)
	{
		return;
	}

	const bool wasHistogramRangeChanged = m_HistogramPanel->GetWasHistogramRangeChanged();
	const auto actLeftBorder = m_HistogramPanel->GetLeftBorderValue();
	const auto actRightBorder = m_HistogramPanel->GetRightBorderValue();

	m_HistogramPanel->SetHistogram
	(
		dataType == CameraControlVariables::ImageDataTypes::RAW_12BIT
		? HistogramPanelVariables::ImageDataTypes::RAW_12BIT
		: HistogramPanelVariables::ImageDataTypes::RAW_16BIT,
		std::move(histogram.release()),
		minValue,
		maxValue
	);

	m_LeftHistogramRange->ChangeValue
	(
		wxString::Format
		(
			wxT("%i"),
			wasHistogramRangeChanged ? static_cast<int>(actLeftBorder) : static_cast<int>(minValue)
		)
	);

	m_RightHistogramRange->SetValue
	(
		wxString::Format
		(
			wxT("%i"),
			wasHistogramRangeChanged ? static_cast<int>(actRightBorder) : static_cast<int>(maxValue)
		)
	);

	m_HistogramPanel->SetAutoBordersPos(minValue, maxValue);

	if (!outFilePath.empty())
	{
		wxFileName file(outFilePath);

		if (wxDir::Exists(file.GetPath()))
			cv::imwrite(file.GetFullPath().ToStdString(), m_final);
	}

	// Keep the preview's value range in step with the frame (a file opened earlier may have changed it)
	m_CamPreview->SetCameraDataType(dataType == CameraControlVariables::ImageDataTypes::RAW_12BIT
		? CameraPreviewVariables::ImageDataTypes::RAW_12BIT
		: CameraPreviewVariables::ImageDataTypes::RAW_16BIT);

	m_CamPreview->SetCameraCapturedImage
	(
		reinterpret_cast<unsigned short*>(m_final.data),
		wxSize(m_final.cols, m_final.rows),
		wasHistogramRangeChanged ? m_HistogramPanel->GetLeftBorderValue() : minValue,
		wasHistogramRangeChanged ? m_HistogramPanel->GetRightBorderValue() : maxValue
	);
}

void cMain::OnSetOutDirectoryBtn(wxCommandEvent& evt)
{
	wxString outDirPath{};
#ifdef _DEBUG
	outDirPath = ".\\src\\dbg_fld";
#else
	wxDirDialog save_dialog(NULL, "Choose save directory", "",
		wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);

	if (save_dialog.ShowModal() == wxID_CANCEL)
		return;
	outDirPath = save_dialog.GetPath();
#endif // _DEBUG


	if (!m_CameraControl || !m_CameraControl->IsConnected()) return;

	m_OutDirTextCtrl->SetValue(outDirPath);
	m_FirstStage->EnableAllControls();
	//m_SecondStage->EnableAllControls();
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, true);

	m_CameraTabControls->singleShotBtn->Enable();
	m_StartStopMeasurementTglBtn->Enable();
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, true);
}

auto cMain::OpenCameraTestDialog() -> void
{
	if (!m_CameraTestDialog)
	{
		CameraTestHooks hooks{};

		hooks.getCamera = [this]() { return m_CameraControl; };

		hooks.beginRun = [this](wxString& reason) -> bool
			{
				if (!m_CameraControl || !m_CameraControl->IsConnected())
				{
					reason = "The camera is not connected.";
					return false;
				}
				if (m_StartStopMeasurementTglBtn->GetValue())
				{
					reason = "A measurement is running. Stop it before starting a camera test.";
					return false;
				}
				if (m_SingleShotInFlight.load() > 0)
				{
					reason = "A single shot is still running. Please wait until it has finished.";
					return false;
				}

				// Stop Live View exactly like a measurement does
				if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
				{
					m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);
					wxCommandEvent stopLive(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
					ProcessEvent(stopLive);
				}

				// The test thread reads the temperature itself; keep only one thread on the camera.
				if (m_TemperatureThread)
					m_TemperatureThread->Pause();

				DisableControlsBeforeCapturing();

				m_MeasurementBtnEnabledBeforeCameraTest = m_StartStopMeasurementTglBtn->IsEnabled();
				m_StartStopMeasurementTglBtn->Disable();
				m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);
				return true;
			};

		hooks.endRun = [this](bool temperatureWasChanged)
			{
				// Give the camera its normal setpoint back after a temperature loop
				if (temperatureWasChanged && m_CameraControl && m_CameraControl->IsConnected())
				{
					double requested{};
					if (m_CameraTabControls->camSensorTemperature->GetValue().ToDouble(&requested))
						m_CameraControl->SetSensorTemperature(requested);
				}

				if (m_TemperatureThread)
					m_TemperatureThread->Resume();

				EnableControlsAfterCapturing();

				m_StartStopMeasurementTglBtn->Enable(m_MeasurementBtnEnabledBeforeCameraTest);
				m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, m_MeasurementBtnEnabledBeforeCameraTest);
			};

		hooks.showFrame = [this](const unsigned short* data, int w, int h)
			{
				if (!data || w <= 0 || h <= 0 || !m_CameraControl) return;

				int binning{ 1 };
				m_CameraTabControls->camBinning->GetString(m_CameraTabControls->camBinning->GetCurrentSelection()).ToInt(&binning);

				// Display only: an empty path means nothing is written by the preview.
				DisplayAndSaveImageFromTheCamera
				(
					const_cast<unsigned short*>(data),
					wxSize(w, h),
					wxRect(0, 0, w, h),
					std::max(1, binning),
					m_CameraControl->GetCameraDataType(),
					std::string(),
					false
				);
			};

		hooks.setStatus = [this](const wxString& text) { SetStatusText(text); };

		hooks.defaultOutputDir = [this]() -> wxString
			{
				const auto dir = m_OutDirTextCtrl->GetValue();
				return wxDir::Exists(dir) ? dir : wxString();
			};

		m_CameraTestDialog = new cCameraTestDialog(this, std::move(hooks));
	}
	else if (!m_CameraTestDialog->IsRunning())
	{
		m_CameraTestDialog->RefreshCamera();
	}

	m_CameraTestDialog->Show();
	m_CameraTestDialog->Raise();
}

auto cMain::EnsureOutputDirectory() -> wxString
{
	auto out_dir = m_OutDirTextCtrl->GetValue();
	if (!out_dir.IsEmpty() && wxDir::Exists(out_dir))
		return out_dir;

	// Ask once. Previously this was a `while` loop which never terminated when
	// the user pressed Cancel (or when no camera was connected).
	wxCommandEvent artSetOutDir(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_MT_OUT_FLD_BTN);
	ProcessEvent(artSetOutDir);
	out_dir = m_OutDirTextCtrl->GetValue();

#ifdef _DEBUG
	if (!out_dir.IsEmpty() && !wxDir::Exists(out_dir))
		wxFileName::Mkdir(out_dir, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
#endif // _DEBUG

	if (out_dir.IsEmpty() || !wxDir::Exists(out_dir))
	{
		wxMessageBox
		(
			"No valid output directory is selected.\nPlease choose a folder where the images should be saved.",
			"Output directory",
			wxICON_WARNING | wxOK,
			this
		);
		return {};
	}

	return out_dir;
}

auto cMain::ReadInitializationFile() -> void
{
	std::ifstream file(m_InitializationFilePath.ToStdString());
	if (!file.is_open())
	{
		// Log or handle the error if needed
		wxLogWarning("Failed to load 'MMCam' from config file: %s", m_InitializationFilePath);

		// Fallback to default values
		m_Config = std::make_unique<MainFrameVariables::InitializationFileStructure>();
		return;
	}

	nlohmann::json j;
	file >> j;
	file.close();

	try
	{
		m_Config = std::make_unique<MainFrameVariables::InitializationFileStructure>(j.at("MMCam").get<MainFrameVariables::InitializationFileStructure>());
	}
	catch (const nlohmann::json::exception& e)
	{
		// Log or handle the error if needed
		wxLogWarning("Failed to load 'MMCam' from config file: %s", e.what());

		// Fallback to default values
		m_Config = std::make_unique<MainFrameVariables::InitializationFileStructure>();
	}

	if (!m_Config->system_appearance_extracted)
	{
		m_Config->dark_mode_on = wxSystemSettings::GetAppearance().IsDark();

#ifndef _DEBUG
		m_Config->system_appearance_extracted = true;
#endif // !_DEBUG
	}
	
	m_Settings->SetCameraSelection
	(
		m_Config->camera_selection_mode,
		m_Config->camera_selection_manufacturer,
		m_Config->camera_selection_id,
		m_Config->camera_pixel_sizes_um
	);
	m_Settings->SetLastInitializedWorkStation(m_Config->work_station);

	// Map stored rotation
	switch (m_Config->transform_rotation) 
	{
		case 1:  m_Rotation = Rotation90::CW;  break;
		case 2:  m_Rotation = Rotation90::CCW; break;
		default: m_Rotation = Rotation90::None; break;
	}
	m_MirrorH = m_Config->transform_mirror_h;
	m_MirrorV = m_Config->transform_mirror_v;

	// Reflect state in menu/toolbar so it looks "pressed"
	SyncTransformationUI();
}

auto cMain::RewriteInitializationFile() -> void
{
	nlohmann::json j;
	j["MMCam"] = *m_Config;

	std::ofstream file(m_InitializationFilePath.ToStdString());
	if (!file.is_open()) 
		return;

	file << std::setw(4) << j << std::endl;  // Pretty-print the JSON with an indent of 4 spaces
	file.close();
}

auto cMain::UpdateMotorTabNamesAndStageChoices() -> void
{
	if (!m_Config) return;

	const wxString n1 = wxString(m_Config->default_motors_name_first_tab);
	const wxString n2 = wxString(m_Config->default_motors_name_second_tab);
	const wxString n3 = wxString(m_Config->default_motors_name_third_tab);

	// If these three notebooks are themselves pages inside a parent wxNotebook,
	// retitle their page tabs via the parent.
	auto relabel_page_if_any = [](wxWindow* page, const wxString& label) {
		if (!page) return;
		if (auto* parent_nb = wxDynamicCast(page->GetParent(), wxNotebook)) {
			const int idx = parent_nb->FindPage(page);
			if (idx != wxNOT_FOUND) parent_nb->SetPageText(idx, label);
		}
		};

	relabel_page_if_any(m_DetectorControlsNotebook, n1);
	relabel_page_if_any(m_OpticsControlsNotebook, n2);
	relabel_page_if_any(m_AuxControlsNotebook, n3);

	// Rebuild First Stage choice list with custom base names
	if (m_FirstStage && m_FirstStage->stage) 
	{
		wxArrayString items;
		items.Add("None");
		items.Add(n1 + " X"); items.Add(n1 + " Y"); items.Add(n1 + " Z");
		items.Add(n2 + " X"); items.Add(n2 + " Y"); items.Add(n2 + " Z");
		items.Add(n3 + " X"); items.Add(n3 + " Y"); items.Add(n3 + " Z");

		m_FirstStage->motors = items;           // keep the cache in struct
		m_FirstStage->stage->Set(items);         // update the UI
		if (m_FirstStage->stage->GetSelection() == wxNOT_FOUND)
			m_FirstStage->stage->SetSelection(0);
	}
}

void cMain::OnOpenSettings(wxCommandEvent& evt)
{
	m_CamPreview->SetFocus();

	// The open camera is listed from its own handle instead of being opened twice
	m_Settings->SetActiveCamera(m_CameraControl);
	const auto result = m_Settings->ShowModal();
	m_Settings->SetActiveCamera(nullptr);
	if (result != wxID_OK) return;

	wxBusyCursor busy;

	m_Config->work_station = m_Settings->GetInitializedWorkStation();
	m_Config->camera_selection_mode = m_Settings->GetCameraSelectionMode();
	m_Config->camera_selection_manufacturer = m_Settings->GetCameraSelectionManufacturer();
	m_Config->camera_selection_id = m_Settings->GetCameraSelectionID();
	m_Config->camera_pixel_sizes_um = m_Settings->GetCameraPixelSizes();
	RewriteInitializationFile();

	// Updating Preview panel variables
	{
		m_CamPreview->SetPixelSizeUM(m_Settings->GetPixelSizeUM());

		m_CamPreview->SetCropSizeMM(m_Config->crop_size_mm);
		m_CamPreview->SetCircleMeshStepPX(m_Config->circle_mesh_step_px);
		m_CamPreview->SetGridMeshStepPX(m_Config->grid_mesh_step_px);
	}

	InitializeSelectedCamera();

	// Stop previous thread if any (e.g., user re-initialized camera)
	if (m_TemperatureThread) { m_TemperatureThread->Stop(); }

	if (m_CameraControl && m_CameraControl->HasTelemetry())
	{
		m_TemperatureThread = std::make_unique<TemperatureThread>
			(
				this,
				m_CameraControl,
				300
			);

		// Always create the worker thread.
		m_TemperatureThread->Start();

		// If Live View is already running (Release startup),
		// keep it paused until Live View finishes.
		if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
			m_TemperatureThread->Pause();
	}

	// Data Type
	{
		auto cameraDataType = m_CameraControl ? m_CameraControl->GetCameraDataType() : CameraControlVariables::ImageDataTypes::RAW_12BIT;
		auto imagePanelDataType = cameraDataType == CameraControlVariables::ImageDataTypes::RAW_12BIT ? CameraPreviewVariables::ImageDataTypes::RAW_12BIT : CameraPreviewVariables::ImageDataTypes::RAW_16BIT;

		m_CamPreview->SetCameraDataType(imagePanelDataType);
	}

	m_HistogramPanel->ResetHistogramRange();
	m_HistogramPanel->Disable();

	UpdateStagePositions();
	EnableUsedAndDisableNonUsedMotors();	

	Refresh();
}

auto cMain::InitializeSelectedCamera() -> void
{
	// 1) What Settings resolved to (work station camera, automatic or a detected camera)
	const auto defaultCameraName = wxString("None");
	const auto selectedCamera = m_Settings->GetSelectedCamera();
	const auto cameraManufacturer = m_Settings->GetCameraManufacturer();
	const auto selectedKey = selectedCamera == defaultCameraName
		? wxString()
		: wxString::Format("%d:%s", static_cast<int>(cameraManufacturer), selectedCamera);

	// 2) The same camera is already open and connected -> nothing to do.
	// (Compare against what Settings selected, not the open camera's own serial number,
	// otherwise switching to another camera would never take effect.)
	if (m_CameraControl && m_CameraControl->IsConnected() && !selectedKey.IsEmpty() && selectedKey == m_ActiveCameraIdentifier)
		return;

	// 3) Release the current camera
	if (m_CameraControl)
	{
		if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
		{
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);
			wxCommandEvent evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
			ProcessEvent(evt);
		}

		if (m_TemperatureThread) m_TemperatureThread->Stop();
		m_CameraControl.reset();
	}
	m_ActiveCameraIdentifier.clear();

	if (selectedKey.IsEmpty())
	{
		DisableControlsAfterUnsuccessfulCameraInitialization();
		return;
	}

	if (cameraManufacturer == SettingsVariables::CameraManufacturers::ADVACAM)
		m_CameraControl = std::make_shared<AdvacamControl>(selectedCamera.ToStdString());
	else if (cameraManufacturer == SettingsVariables::CameraManufacturers::MORAVIAN_INSTRUMENTS)
		m_CameraControl = std::make_shared<MoravianInstrumentsControl>(selectedCamera.ToStdString());
	else if (cameraManufacturer == SettingsVariables::CameraManufacturers::TUCSEN)
		m_CameraControl = std::make_shared<TucsenControl>(selectedCamera.ToStdString());
	else if (cameraManufacturer == SettingsVariables::CameraManufacturers::XIMEA)
		m_CameraControl = std::make_shared<XimeaControl>(selectedCamera.ToStdString());

	if (m_CameraControl)
		m_CameraControl->Initialize();

	if (m_CameraTelemetryPanel)
		m_CameraTelemetryPanel->ClearTelemetry();

	UpdateTelemetryPanelVisibility();

	if (!m_CameraControl || !m_CameraControl->IsConnected())
	{
		DisableControlsAfterUnsuccessfulCameraInitialization();
		return;
	}

	m_ActiveCameraIdentifier = selectedKey;

	m_OutputImageSize = wxSize(m_CameraControl->GetWidth(), m_CameraControl->GetHeight());
	m_CamPreview->SetCameraSensorSize(m_OutputImageSize);

	// Successful initialization of the camera
	// Enabling controls
	EnableControlsAfterSuccessfulCameraInitialization();

	UpdateCameraROIParameters();
	UpdateCameraParameters();
	//CoolDownTheCamera();

#ifndef _DEBUG
	m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
	wxCommandEvent evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
	ProcessEvent(evt);
#endif // !_DEBUG
}

auto cMain::UpdateTelemetryPanelVisibility() -> void
{
	if (!m_CameraTelemetryPanel) return;

	const bool hasTelemetry = m_CameraControl && m_CameraControl->HasTelemetry();

	if (auto* sizer = m_CameraTelemetryPanel->GetContainingSizer())
	{
		sizer->Show(m_CameraTelemetryPanel, hasTelemetry);
		sizer->Layout();
	}
	else
	{
		m_CameraTelemetryPanel->Show(hasTelemetry);
	}
}

auto cMain::UpdateDefaultWidgetParameters() -> void
{
	// Enable Dark Mode
	{
		auto darkMode = m_Config->dark_mode_on;

		m_MenuBar->menu_window->Check(MainFrameVariables::ID::MENUBAR_WINDOW_ENABLE_DARK_MODE, darkMode);
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_WINDOW_ENABLE_DARK_MODE);
		ProcessEvent(artEvt);
	}

	// Display Pixel Value
	{
		auto displayPixelValue = m_Config->display_pixel_value;

		m_MenuBar->menu_tools->Check(MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING, displayPixelValue);
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING);
		ProcessEvent(artEvt);
	}

	// Display Image Statistics
	{
		auto state = m_Config->display_image_stats;

		m_MenuBar->menu_tools->Check(MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS, state);
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS);
		ProcessEvent(artEvt);
	}

	// Display FPS
	{
		auto state = m_Config->display_live_view_fps;

		m_MenuBar->menu_tools->Check(MainFrameVariables::ID::MENUBAR_TOOLS_FPS, state);
		wxCommandEvent artEvt(wxEVT_MENU, MainFrameVariables::ID::MENUBAR_TOOLS_FPS);
		ProcessEvent(artEvt);
	}

	// Enable Median Blur
	{
		auto enable = m_Config->median_blur_on;

		m_MedianBlurCheckBox->SetValue(enable);
	}

	// Display Histogram
	{
		const bool displayHistogram = m_Config->display_histogram;

		if (m_HistogramPanel)
			m_HistogramPanel->Show(displayHistogram);

		Layout();
	}
	
	// Disable Report Generator
	{
		auto disableReportGenerator = m_Config->disable_report_generator;

		m_GenerateReportBtn->Enable(!disableReportGenerator);
	}

	// Motor Tabs
	{
		m_DetectorControlsNotebook->SetPageText(0, m_Config->default_motors_name_first_tab);
		m_OpticsControlsNotebook->SetPageText(0, m_Config->default_motors_name_second_tab);
		m_AuxControlsNotebook->SetPageText(0, m_Config->default_motors_name_third_tab);
	}

	// Exposure
	{
		auto exposure_str = CameraPreviewVariables::CreateStringWithPrecision(m_Config->default_exposure_ms, 0);

		if (m_CameraTabControls && m_CameraTabControls->camExposure)
			m_CameraTabControls->camExposure->ChangeValue(exposure_str);

		if (m_SpectroscopyTabControls && m_SpectroscopyTabControls->smallExposureMsTxtCtrl)
			m_SpectroscopyTabControls->smallExposureMsTxtCtrl->ChangeValue(exposure_str);

		if (m_Config)
			m_Config->spectroscopy_small_exposure_ms = static_cast<double>(m_Config->default_exposure_ms);

		m_SpectroscopySmallExposureMs = static_cast<double>(m_Config->default_exposure_ms);
	}

	// Colormap
	{
		auto colormap = m_Config->default_colormap;

		if (colormap >= CameraPreviewVariables::Colormaps::GRAYSCALE_COLORMAP && colormap <= CameraPreviewVariables::Colormaps::COPPER_COLORMAP)
			m_ImageColormapComboBox->stylish_combo_box->SetSelection(colormap);

		wxCommandEvent artColormapPress(wxEVT_COMBOBOX, MainFrameVariables::ID::RIGHT_CAM_COLORMAP_COMBOBOX);
		ProcessEvent(artColormapPress);
	}

	// Binning
	{
		auto binning = m_Config->default_binning;
		auto binArrStringChoice = m_CameraTabControls->camBinning->GetStrings();
		int i{};
		for (const auto& bin : binArrStringChoice)
		{
			int binInt{};
			bin.ToInt(&binInt);

			if (binInt == binning)
				m_CameraTabControls->camBinning->SetSelection(i);
			++i;
		}

		wxCommandEvent artBinPress(wxEVT_CHOICE, MainFrameVariables::ID::RIGHT_CAM_BINNING_CHOICE);
		ProcessEvent(artBinPress);
	}

	// Sensor Temperature
	{
		auto sensor_temperature = m_Config->default_cooled_sensor_temperature_degC;
		auto sensor_temperature_str = CameraPreviewVariables::CreateStringWithPrecision(sensor_temperature, 1);
		m_CameraTabControls->camSensorTemperature->SetValue(sensor_temperature_str);
	}

	// CrossHair Averaging Width
	{
		auto avgWidth = CameraPreviewVariables::CreateStringWithPrecision(m_Config->crosshair_averaging_width);
		m_ToolsControls->crosshairAveragingWidthTxtCtrl->SetValue(avgWidth);
	}

	// CrossHair Adaptive Scaling
	{
		auto checked = m_Config->crosshair_adaptive_scaling;
		m_ToolsControls->crosshairAdaptiveScalingCheckBox->SetValue(checked);

		wxCommandEvent evt(wxEVT_CHECKBOX, MainFrameVariables::ID::RIGHT_TOOLS_CROSSHAIR_ADAPTIVE_SCALING_CHECKBOX);
		ProcessEvent(evt);
	}

	// Grid Mesh Step
	{
		auto step_str = CameraPreviewVariables::CreateStringWithPrecision(m_Config->grid_mesh_step_px, 0);
		m_ToolsControls->gridMeshStepTxtCtrl->SetValue(step_str);
	}

	// Circle Mesh Step
	{
		auto step_str = CameraPreviewVariables::CreateStringWithPrecision(m_Config->circle_mesh_step_px, 0);
		m_ToolsControls->circleMeshStepTxtCtrl->SetValue(step_str);
	}

	// Spectroscopy Histogram
	{
		auto checked = m_Config->spectroscopy_enabled;
		m_SpectroscopyTabControls->enableCheckBox->SetValue(checked);

		wxCommandEvent evt(wxEVT_CHECKBOX, MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_ENABLE_CHECKBOX);
		ProcessEvent(evt);
	}
}

auto cMain::UpdateCameraROIParameters() -> void
{
	wxCommandEvent evt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_CAM_ROI_REFRESH_BTN);
	ProcessEvent(evt);
}

auto cMain::UpdateCameraParameters() -> void
{
	auto cameraSN = wxString(m_CameraControl->GetSerialNumber());
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->id, cameraSN);

	auto tempString = CameraPreviewVariables::CreateStringWithPrecision(m_CameraControl->GetSensorTemperature(), 1);
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->temperature, tempString);

	auto supplyVoltage = m_CameraControl->GetSupplyVoltage();
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->voltage, supplyVoltage);

	auto powerUtilization = std::max(0, m_CameraControl->GetPowerUtilization()); // -1 = not supported
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->power_utilization, powerUtilization);

	auto shortestExposureMS = m_CameraControl->GetShortestExposureMS();
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->shortest_exposure_ms, shortestExposureMS);

	auto longestExposureMS = m_CameraControl->GetLongestExposureMS();
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->longest_exposure_ms, longestExposureMS);

	auto depth = m_CameraControl->GetCameraDataType() == CameraControlVariables::ImageDataTypes::RAW_12BIT ? wxString("12") : wxString("16");
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->depth, depth);

	// Sensor size [px]
	{
		auto width_px = (int)m_CameraControl->GetWidth();
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->sensor_width_px, width_px);

		auto height_px = (int)m_CameraControl->GetHeight();
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->sensor_height_px, height_px);
	}

	// Sensor size [um]
	{
		auto pixel_size_um = m_Settings->GetPixelSizeUM();
		
		auto width_um = m_CameraControl->GetWidth() * pixel_size_um;
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->sensor_width_um, width_um);

		auto height_um = m_CameraControl->GetHeight() * pixel_size_um;
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->sensor_height_um, height_um);
	}

	// Firmware Version
	auto firmwareVer = wxString(m_CameraControl->GetFirmwareVersion());
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->firmware_version, firmwareVer);
}

auto cMain::CoolDownTheCamera() -> void
{
	if (!m_CameraControl) return;

	m_CameraControlNotebook->SetSelection(MainFrameVariables::CameraControlNotebookPage::CAMERA_PARAMETERS);

	auto propertyColor = wxColour(0, 162, 232);

	auto currentTemperature = m_CameraControl->GetSensorTemperature();

	double requestedTemperature{};
	m_CameraTabControls->camSensorTemperature->GetValue().ToDouble(&requestedTemperature);
	m_CameraControl->SetSensorTemperature(requestedTemperature);

	if (currentTemperature < requestedTemperature)
		propertyColor = wxColour(237, 28, 36); // Red

	m_CurrentCameraSettingsPropertyGrid->SetPropertyBackgroundColour(m_PropertiesNames->temperature, propertyColor);
}

void cMain::OnFullScreen(wxCommandEvent& evt)
{
	if (!IsMaximized())
	{
		Maximize(true);
		//m_MenuBar->menu_window->Check(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN, true);
	}
	else
	{
		Maximize(false);
		//m_MenuBar->menu_window->Check(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN, false);
	}
}

void cMain::OnMaximizeButton(wxMaximizeEvent& evt)
{
	//if (m_MenuBar->menu_window->IsChecked(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN))
	//{
	//	m_MenuBar->menu_window->Check(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN, false);
	//}
	//else
	//{
	//	m_MenuBar->menu_window->Check(MainFrameVariables::ID_MENUBAR_WINDOW_FULLSCREEN, true);
	//}
}

auto cMain::OnOpen(wxCommandEvent& evt) -> void
{
	std::string filePath{};

#ifdef _DEBUG
	//filePath = ".\\src\\dbg_fld\\goodSmooth.tif";
	//filePath = ".\\src\\dbg_fld\\black_6252x4176.tif";
	filePath = "D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_01_09H_48M_52S_150000us_1A_8_910_2A_0_000.tif";
	//filePath = ".\\src\\dbg_fld\\badSmooth.tif";
	//filePath = ".\\src\\dbg_fld\\ss_14H_01M_23S_1500000us.tif";
#else
	wxFileDialog dlg
	(
		this,
		"Open TIF File",
		wxEmptyString,
		wxEmptyString,
		"TIF Files (*.tif)|*.tif",
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);

	if (dlg.ShowModal() != wxID_OK) return;

	filePath = std::string(dlg.GetPath().mbc_str());
#endif // _DEBUG

	wxBusyCursor busy;

	wxFileName fileName(filePath);

	if (!wxFileExists(fileName.GetFullPath()))
		return;

	cv::Mat image = cv::imread(filePath, cv::IMREAD_UNCHANGED);

	if (image.empty())
		return;

	// The preview and the histogram work on single-channel 16-bit data. Reading an
	// 8-bit or colour TIFF as 16-bit used to run past the end of its pixel buffer.
	if (image.channels() == 3)
		cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
	else if (image.channels() == 4)
		cv::cvtColor(image, image, cv::COLOR_BGRA2GRAY);

	const bool is16Bit = image.depth() == CV_16U;
	if (!is16Bit)
		image.convertTo(image, CV_16U);
	if (!image.isContinuous())
		image = image.clone();

	const auto dataType = is16Bit
		? HistogramPanelVariables::ImageDataTypes::RAW_16BIT
		: HistogramPanelVariables::ImageDataTypes::RAW_12BIT;

	// Otherwise a 16-bit file opened while no (or a 12-bit) camera is connected is shown
	// with every value above 4095 clipped to the same colour.
	m_CamPreview->SetCameraDataType(is16Bit
		? CameraPreviewVariables::ImageDataTypes::RAW_16BIT
		: CameraPreviewVariables::ImageDataTypes::RAW_12BIT);

	const wxSize imageSize(image.cols, image.rows);
	const size_t pixelCount = static_cast<size_t>(image.rows) * static_cast<size_t>(image.cols);
	auto dataPtr = std::make_unique<unsigned short[]>(pixelCount);
	std::memcpy(dataPtr.get(), image.ptr<unsigned short>(), pixelCount * sizeof(unsigned short));
	image.release(); // the copy above is all we need; frees ~200 MB for a 100 MP frame

	auto histogram = std::make_unique<unsigned long long[]>(USHRT_MAX + 1);

	unsigned short minValue{}, maxValue{};
	const size_t totalPx =
		static_cast<size_t>(imageSize.GetWidth()) *
		static_cast<size_t>(imageSize.GetHeight());

	// ~0.002% of pixels, but never below 5.
	// Example: 1 MP -> 20 counts; 16 MP -> 320 counts.
	const double frac = 2e-5;
	const unsigned int minimumCount = std::max(5u, static_cast<unsigned int>(totalPx * frac));

	if (!CalculateHistogram
	(
		dataPtr.get(),
		imageSize.GetWidth(),
		imageSize.GetHeight(),
		minimumCount,
		histogram.get(),
		&minValue,
		&maxValue,
		dataType == HistogramPanelVariables::ImageDataTypes::RAW_12BIT ? CameraControlVariables::ImageDataTypes::RAW_12BIT : CameraControlVariables::ImageDataTypes::RAW_16BIT
	))
		return;

	auto wasHistogramRangeChanged = m_HistogramPanel->GetWasHistogramRangeChanged();
	auto actLeftBorder = m_HistogramPanel->GetLeftBorderValue();
	auto actRightBorder = m_HistogramPanel->GetRightBorderValue();

	// Set Histogram
	LOG("Set histogram");
	m_HistogramPanel->SetHistogram
	(
		dataType, // As default camera works in 16-bit mode
		std::move(histogram.release()),
		minValue,
		maxValue
	);

	m_LeftHistogramRange->ChangeValue(wxString::Format(wxT("%i"), wasHistogramRangeChanged ? (int)actLeftBorder : (int)minValue));
	m_RightHistogramRange->SetValue(wxString::Format(wxT("%i"), wasHistogramRangeChanged ? (int)actRightBorder : (int)maxValue));

	m_HistogramPanel->SetAutoBordersPos(minValue, maxValue);

	// Set Image
	LOG("Set camera captured image");
	m_CamPreview->SetCameraCapturedImage
	(
		dataPtr.get(),
		imageSize,
		wasHistogramRangeChanged ? m_HistogramPanel->GetLeftBorderValue() : minValue,
		wasHistogramRangeChanged ? m_HistogramPanel->GetRightBorderValue() : maxValue
	);

	EnableControlsAfterCapturing();

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, true);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, true);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, true);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, true);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, true);
	m_VerticalToolBar->tool_bar->Enable();
	m_VerticalToolBar->tool_bar->EnableTool(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, true);
}

auto cMain::OnSave(wxCommandEvent& evt) -> void
{
	if (!m_CamPreview) return;

	auto imgSize = m_CamPreview->GetImageSize();
	auto dataPtr = m_CamPreview->GetDataPtr();

	if (!dataPtr) return;

	wxString timestamp = wxDateTime::Now().FormatISOCombined('_');
	timestamp.Replace("-", "_");
	timestamp.Replace(":", "_");
	timestamp += ".tif";

	// Ask user for a file path to save
	wxFileDialog saveDialog
	(
		this,
		"Save TIF Image",
		wxEmptyString,
		timestamp,
		"TIF files (*.tif)|*.tif",
		wxFD_SAVE | wxFD_OVERWRITE_PROMPT
	);

	if (saveDialog.ShowModal() != wxID_OK)
		return;

	// Construct cv::Mat from raw data
	cv::Mat cv_img
	(
		cv::Size(imgSize.GetWidth(), imgSize.GetHeight()),
		CV_16U,
		dataPtr,
		cv::Mat::AUTO_STEP
	);

	// Save using OpenCV
	const std::string outPath = saveDialog.GetPath().ToStdString();
	if (!cv::imwrite(outPath, cv_img))
	{
		wxLogError("Failed to save the image to %s", saveDialog.GetPath());
	}
}

void cMain::OnExit(wxCloseEvent& evt)
{
#ifndef _DEBUG
	if (evt.CanVeto())
	{
		if (wxMessageBox("Are you sure?",
			"Exit application",
			wxICON_QUESTION | wxYES_NO) != wxYES)
		{
			evt.Veto();
			return;
		}
	}
#endif // !_DEBUG

	// A running camera test drives the camera from its own thread: stop it first.
	if (m_CameraTestDialog && m_CameraTestDialog->IsRunning())
	{
		if (evt.CanVeto() &&
			wxMessageBox("A camera test is running.\n\nStop it and exit? Frames saved so far are kept and the run can be resumed later.",
				"Exit application", wxICON_WARNING | wxYES_NO, this) != wxYES)
		{
			evt.Veto();
			return;
		}

		wxBusyCursor waitCursor;
		SetStatusText("Stopping the camera test...");
		m_CameraTestDialog->StopAndWait();
	}

	// Background operations hold raw pointers to this frame and to cSettings. Let them
	// finish (stage moves are stopped) before the window is destroyed; otherwise closing
	// during a move or a long single shot was a use-after-free.
	{
		auto busy = [this]()
			{
				return m_MotorMoveInProgress.load() || m_StopInProgress.load() || m_SingleShotInFlight.load() > 0;
			};

		if (busy())
		{
			wxBusyCursor waitCursor;
			SetStatusText("Waiting for running operations to finish before closing...");

			if (m_MotorMoveInProgress.load() && !m_StopInProgress.load())
			{
				wxCommandEvent stopEvt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_SC_STOP_ALL_BTN);
				OnStopAllMotors(stopEvt);
			}

			const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
			while (busy() && std::chrono::steady_clock::now() < deadline)
			{
				wxYield(); // lets the "finished" events reset the in-progress flags
				wxMilliSleep(50);
			}
		}
	}

	if (m_CameraControl && m_CameraControl->IsConnected())
	{
		if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
		{
			m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(!m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue());
			wxCommandEvent artStopLiveCapturing(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
			ProcessEvent(artStopLiveCapturing);
		}

		if (m_StartStopMeasurementTglBtn->GetValue())
		{
			m_StartStopMeasurementTglBtn->SetValue(!m_StartStopMeasurementTglBtn->GetValue());
			wxCommandEvent artStopMeasurement(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT);
			ProcessEvent(artStopMeasurement);
		}

		if (m_TemperatureThread)
		{
			m_TemperatureThread->Stop();
			m_TemperatureThread.reset();
		}

		m_CameraControl->SetSensorTemperature(m_Config->default_sensor_temperature_degC);
	}

	Destroy();  // you may also do:  event.Skip();
	evt.Skip();
	// since the default event handler does call Destroy(), too
}

auto cMain::UpdateStagePositions() -> void
{
	// Detector
	{
		m_Detector[0].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(	m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_X), m_DecimalDigits)
		);

		m_Detector[1].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_Y), m_DecimalDigits)
		);

		m_Detector[2].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_Z), m_DecimalDigits)
		);
	}

	// Optics
	{
		m_Optics[0].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_X), m_DecimalDigits)
		);

		m_Optics[1].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_Y), m_DecimalDigits)
		);

		m_Optics[2].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_Z), m_DecimalDigits)
		);
	}

	// Optics
	{
		m_Aux[0].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_X), m_DecimalDigits)
		);

		m_Aux[1].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_Y), m_DecimalDigits)
		);

		m_Aux[2].absolute_text_ctrl->SetValue(
			CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_Z), m_DecimalDigits)
		);
	}
}

auto cMain::GoStageToAbsPos(SettingsVariables::MotorsNames motorName, float position) -> float
{
	return m_Settings->GoToAbsPos(motorName, position);
}

void cMain::LaunchMotorMove(int index, SettingsVariables::MotorsNames motorType, std::function<float()> operation)
{
	if (m_MotorMoveInProgress.exchange(true))
		return; // a move is already running; ignore this click

	wxBeginBusyCursor();
	m_DetectorControlsNotebook->Enable(false);
	m_OpticsControlsNotebook->Enable(false);
	m_AuxControlsNotebook->Enable(false);

	auto* thread = new MotorMoveThread(this, std::move(operation), index, motorType);

	if (thread->Create() != wxTHREAD_NO_ERROR || thread->Run() != wxTHREAD_NO_ERROR)
	{
		delete thread;

		m_DetectorControlsNotebook->Enable(true);
		m_OpticsControlsNotebook->Enable(true);
		m_AuxControlsNotebook->Enable(true);
		wxEndBusyCursor();
		m_MotorMoveInProgress = false;
	}
}

void cMain::OnStopAllMotors(wxCommandEvent& evt)
{
	if (m_StopInProgress.exchange(true))
		return; // a stop sequence is already running; ignore repeat clicks

	auto* thread = new StopAllMotorsThread(this, m_Settings.get());

	if (thread->Create() != wxTHREAD_NO_ERROR || thread->Run() != wxTHREAD_NO_ERROR)
	{
		delete thread;
		m_StopInProgress = false;
	}
}

void cMain::OnStopAllMotorsFinished(wxThreadEvent& evt)
{
	// Refreshes every position text ctrl from cSettings/IMotorArray, which
	// now reflects the stage's true post-stop position for whichever
	// Xeryon motor(s) actually got stopped (see XeryonMotor::Stop).
	UpdateStagePositions();

	m_StopInProgress = false;
}

void cMain::OnMotorMoveFinished(wxThreadEvent& evt)
{
	const auto payload = evt.GetPayload<MainFrameVariables::MotorMovePayload>();
	const auto motorType = static_cast<SettingsVariables::MotorsNames>(payload.motorType);

	auto& controlArray = (motorType <= SettingsVariables::MotorsNames::DETECTOR_Z) ? m_Detector : ((motorType <= SettingsVariables::MotorsNames::OPTICS_Z) ? m_Optics : m_Aux);

	controlArray[payload.controlIndex % 3].absolute_text_ctrl->SetValue
	(
		CameraPreviewVariables::CreateStringWithPrecision(payload.newPosition, m_DecimalDigits)
	);

	m_DetectorControlsNotebook->Enable(true);
	m_OpticsControlsNotebook->Enable(true);
	m_AuxControlsNotebook->Enable(true);

	wxEndBusyCursor();

	m_MotorMoveInProgress = false;
}

void cMain::OnExit(wxCommandEvent& evt)
{
	wxCloseEvent artificialExit(wxEVT_CLOSE_WINDOW);
	ProcessEvent(artificialExit);
}

auto cMain::OnSpectroscopyEnableCheckBox(wxCommandEvent& evt) -> void
{
	UpdateSpectroscopySettingsFromControls();
	ResetSpectroscopyHistogram();
	UpdateSpectroscopyPreviewLayout();

	if (m_Config)
	{
		m_Config->spectroscopy_enabled = m_SpectroscopyEnabled;
		RewriteInitializationFile();
	}

	if (m_SpectroscopyTabControls)
		m_SpectroscopyTabControls->EnableAllControls(m_SpectroscopyEnabled);
}

auto cMain::OnSpectroscopyTextCtrl(wxCommandEvent& evt) -> void
{
	if (m_IsSynchronizingExposureControls)
		return;

	const int eventId = evt.GetId();

	if (eventId == MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL)
	{
		SynchronizeExposureControlsFromSpectroscopyExposure();
	}

	UpdateSpectroscopySettingsFromControls();
	ResetSpectroscopyHistogram();

	if (m_Config)
	{
		m_Config->spectroscopy_enabled = m_SpectroscopyEnabled;
		m_Config->spectroscopy_small_exposure_ms = m_SpectroscopySmallExposureMs;
		m_Config->spectroscopy_cycle_count = static_cast<int>
			(
				std::clamp<unsigned long long>
				(
					m_SpectroscopyCycleCount,
					1ull,
					1'000'000ull
				)
				);
		m_Config->spectroscopy_threshold = static_cast<int>(m_SpectroscopyThreshold);
		m_Config->spectroscopy_neighbor_radius_px = m_SpectroscopyNeighborRadiusPx;

		int exposureMs{ 1 };

		if (m_CameraTabControls && m_CameraTabControls->camExposure)
			m_CameraTabControls->camExposure->GetValue().ToInt(&exposureMs);

		m_Config->default_exposure_ms = std::clamp(exposureMs, 1, 1'000'000);

		RewriteInitializationFile();
	}

	/*
		If live spectroscopy is already running, restart it with the new exposure.
		Same behavior as Camera exposure changes.
	*/
	if
		(
			eventId == MainFrameVariables::ID::RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL &&
			m_CameraTabControls &&
			m_CameraTabControls->startStopLiveCapturingTglBtn &&
			m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue()
			)
	{
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);

		wxCommandEvent stopEvt
		(
			wxEVT_TOGGLEBUTTON,
			MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN
		);

		ProcessEvent(stopEvt);

		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
		ProcessEvent(stopEvt);
	}
}

auto cMain::OnSpectroscopyResetButton(wxCommandEvent& evt) -> void
{
	ResetSpectroscopyHistogram();
}

auto cMain::OnSpectroscopyExportButton(wxCommandEvent& evt) -> void
{
	if (m_SpectroscopyAccumulatedHistogram.empty() || m_SpectroscopyTotalEvents == 0)
	{
		wxMessageBox
		(
			wxT("There is no spectroscopy histogram data to export."),
			wxT("Export spectroscopy histogram"),
			wxOK | wxICON_INFORMATION,
			this
		);

		return;
	}

	const wxString timestamp = wxDateTime::Now().Format(wxT("%Y_%m_%d_%H_%M_%S"));
	const wxString extension = GetSpectroscopyOutputExtension();

	wxFileDialog saveDialog
	(
		this,
		wxT("Export spectroscopy histogram"),
		wxEmptyString,
		wxString::Format(wxT("spectroscopy_histogram_%s.%s"), timestamp, extension),
		wxT("CSV files (*.csv)|*.csv|Text files (*.txt)|*.txt"),
		wxFD_SAVE | wxFD_OVERWRITE_PROMPT
	);

	saveDialog.SetFilterIndex(GetSelectedSpectroscopyOutputFormat() == SpectroscopyOutputFormat::Csv ? 0 : 1);

	if (saveDialog.ShowModal() != wxID_OK)
		return;

	wxFileName fileName(saveDialog.GetPath());

	const bool exportCsv = saveDialog.GetFilterIndex() == 0;

	if (fileName.GetExt().IsEmpty())
		fileName.SetExt(exportCsv ? wxT("csv") : wxT("txt"));

	if (m_SpectroscopyTabControls && m_SpectroscopyTabControls->outputFormatChoice)
		m_SpectroscopyTabControls->outputFormatChoice->SetSelection(exportCsv ? 0 : 1);

	wxString errorMessage;

	if (!ExportSpectroscopyAccumulatedHistogram(fileName.GetFullPath(), &errorMessage))
	{
		wxMessageBox
		(
			errorMessage.IsEmpty() ? wxString("Failed to export spectroscopy histogram.") : errorMessage,
			wxT("Export spectroscopy histogram"),
			wxOK | wxICON_ERROR,
			this
		);
	}
}

auto cMain::GetSelectedSpectroscopyOutputFormat() const -> SpectroscopyOutputFormat
{
	if
		(
			m_SpectroscopyTabControls &&
			m_SpectroscopyTabControls->outputFormatChoice &&
			m_SpectroscopyTabControls->outputFormatChoice->GetSelection() == 1
			)
	{
		return SpectroscopyOutputFormat::Txt;
	}

	return SpectroscopyOutputFormat::Csv;
}

auto cMain::GetSpectroscopyOutputExtension() const -> wxString
{
	return GetSelectedSpectroscopyOutputFormat() == SpectroscopyOutputFormat::Csv
		? wxT("csv")
		: wxT("txt");
}

auto cMain::ExportSpectroscopyAccumulatedHistogram(const wxString& filePath, wxString* errorMessage) -> bool
{
	std::lock_guard<std::mutex> lock(m_SpectroscopyMutex);

	if (m_SpectroscopyAccumulatedHistogram.empty())
	{
		if (errorMessage)
			*errorMessage = wxT("There is no accumulated spectroscopy histogram to export.");

		return false;
	}

	wxString content;

	const auto outputFormat = GetSelectedSpectroscopyOutputFormat();

	if (outputFormat == SpectroscopyOutputFormat::Csv)
	{
		content += wxT("Position,Value\n");

		for (size_t i = 0; i < m_SpectroscopyAccumulatedHistogram.size(); ++i)
		{
			const auto value = m_SpectroscopyAccumulatedHistogram[i];

			if (value == 0)
				continue;

			content += wxString::Format(wxT("%zu,%llu\n"), i, value);
		}
	}
	else
	{
		content += wxT("# MMCam spectroscopy accumulated histogram\n");
		content += wxString::Format(wxT("# Frames: %llu\n"), m_SpectroscopyFrameCount);
		content += wxString::Format(wxT("# Total events: %llu\n"), m_SpectroscopyTotalEvents);
		content += wxT("# Columns: Position\tValue\n");
		content += wxT("Position\tValue\n");

		for (size_t i = 0; i < m_SpectroscopyAccumulatedHistogram.size(); ++i)
		{
			const auto value = m_SpectroscopyAccumulatedHistogram[i];

			if (value == 0)
				continue;

			content += wxString::Format(wxT("%zu\t%llu\n"), i, value);
		}
	}

	wxFile file(filePath, wxFile::write);

	if (!file.IsOpened())
	{
		if (errorMessage)
			*errorMessage = wxString::Format(wxT("Cannot open file for writing:\n%s"), filePath);

		return false;
	}

	if (!file.Write(content, wxConvUTF8))
	{
		if (errorMessage)
			*errorMessage = wxString::Format(wxT("Cannot write spectroscopy histogram:\n%s"), filePath);

		return false;
	}

	return true;
}

auto cMain::ExportSpectroscopyAccumulatedHistogramAfterBatch(const std::string& baseFilePath) -> void
{
	if (baseFilePath.empty())
		return;

	wxFileName fileName(wxString::FromUTF8(baseFilePath));
	fileName.SetExt(GetSpectroscopyOutputExtension());

	wxString errorMessage;

	if (!ExportSpectroscopyAccumulatedHistogram(fileName.GetFullPath(), &errorMessage))
	{
		wxMessageBox
		(
			errorMessage.IsEmpty() ? wxString("Failed to export spectroscopy histogram.") : errorMessage,
			wxT("Spectroscopy export"),
			wxOK | wxICON_ERROR,
			this
		);
	}
}

auto cMain::UpdateSpectroscopyPreviewLayout() -> void
{
	if (!m_MainSplitter ||
		!m_TopSplitter ||
		!m_BottomPanel ||
		!m_LeftPreviewSplitter ||
		!m_CamPreviewPane ||
		!m_SpectroscopyHistogramPanel)
	{
		return;
	}

	Freeze();

	if (m_SpectroscopyEnabled)
	{
		/*
			Do NOT hide m_HistogramPanel here.

			The normal histogram belongs to m_BottomPanel, and m_BottomPanel
			is the second pane of m_MainSplitter.

			Instead of hiding/unsplitting the bottom pane, keep the splitter
			split and move the sash to the bottom. This makes the bottom pane
			effectively invisible without destroying/restoring its layout.
		*/
		if (m_MainSplitter->IsSplit())
		{
			const int currentSashPosition = m_MainSplitter->GetSashPosition();

			/*
				Only remember a meaningful normal position.

				When spectroscopy is enabled, the sash will be moved close to
				the bottom. We do not want to accidentally store that collapsed
				position as the "normal" position.
			*/
			const int splitterHeight = m_MainSplitter->GetClientSize().GetHeight();
			const int minUsefulBottomHeight = FromDIP(80);

			if (currentSashPosition > 0 &&
				currentSashPosition < splitterHeight - minUsefulBottomHeight)
			{
				m_MainSplitterNormalSashPosition = currentSashPosition;
			}

			/*
				Your splitter was created with SetMinimumPaneSize(100).
				That prevents the bottom pane from collapsing fully, so reduce
				the minimum temporarily.
			*/
			m_MainSplitter->SetMinimumPaneSize(0);

#if wxCHECK_VERSION(3, 1, 0)
			m_MainSplitter->SetSashInvisible(true);
#endif

			m_MainSplitter->SetSashPosition(splitterHeight, true);
			m_MainSplitter->UpdateSize();
		}

		/*
			Switch the left preview area to the spectroscopy histogram.
		*/
		if (m_LeftPreviewSplitter->IsSplit())
			m_LeftPreviewSplitter->Unsplit(m_CamPreviewPane);

		m_CamPreviewPane->Hide();

		m_SpectroscopyHistogramPanel->Show();

		if (!m_LeftPreviewSplitter->IsSplit())
			m_LeftPreviewSplitter->Initialize(m_SpectroscopyHistogramPanel.get());
	}
	else
	{
		/*
			Restore the bottom histogram pane by moving the sash back.
			No SplitHorizontally() call is needed because we never unsplit
			m_MainSplitter.
		*/
		if (m_MainSplitter->IsSplit())
		{
#if wxCHECK_VERSION(3, 1, 0)
			m_MainSplitter->SetSashInvisible(false);
#endif

			m_MainSplitter->SetMinimumPaneSize(FromDIP(100));

			const int sashPosition =
				m_MainSplitterNormalSashPosition > 0
				? m_MainSplitterNormalSashPosition
				: -FromDIP(150); // negative = height of the histogram pane

			m_MainSplitter->SetSashPosition(sashPosition, true);
			m_MainSplitter->UpdateSize();
		}

		/*
			Restore normal camera preview.
		*/
		if (m_LeftPreviewSplitter->IsSplit())
			m_LeftPreviewSplitter->Unsplit(m_SpectroscopyHistogramPanel.get());

		m_SpectroscopyHistogramPanel->Hide();

		m_CamPreviewPane->Show();

		if (!m_LeftPreviewSplitter->IsSplit())
			m_LeftPreviewSplitter->Initialize(m_CamPreviewPane);

		/*
			Do not use !m_SpectroscopyEnabled here anymore.

			The bottom pane is already collapsed in spectroscopy mode. The
			histogram widget itself should keep its natural visibility state
			according to the config, so its layout is valid when restored.
		*/
		const bool displayHistogram = m_Config && m_Config->display_histogram;

		if (m_HistogramPanel)
			m_HistogramPanel->Show(displayHistogram);
	}

	m_LeftPreviewSplitter->Layout();
	m_TopSplitter->Layout();
	m_MainSplitter->Layout();

	if (m_BottomPanel)
		m_BottomPanel->Layout();

	if (m_LeftPanel)
		m_LeftPanel->Layout();

	if (m_RightSidePanel)
	{
		m_RightSidePanel->Layout();
		m_RightSidePanel->FitInside();
	}

	Layout();
	SendSizeEvent();

	Thaw();
}

auto cMain::UpdateSpectroscopySettingsFromControls() -> void
{
	if (!m_SpectroscopyTabControls)
		return;

	m_SpectroscopyEnabled = m_SpectroscopyTabControls->enableCheckBox
		? m_SpectroscopyTabControls->enableCheckBox->GetValue()
		: false;

	double smallExposureMs = m_SpectroscopySmallExposureMs;

	if (m_SpectroscopyTabControls->smallExposureMsTxtCtrl)
		m_SpectroscopyTabControls->smallExposureMsTxtCtrl->GetValue().ToDouble(&smallExposureMs);

	m_SpectroscopySmallExposureMs = std::clamp(smallExposureMs, 0.001, 1'000'000.0);

	int cycleCount = static_cast<int>(std::clamp<unsigned long long>(m_SpectroscopyCycleCount, 1ull, 1000000ull));

	if (m_SpectroscopyTabControls->cycleCountTxtCtrl)
		m_SpectroscopyTabControls->cycleCountTxtCtrl->GetValue().ToInt(&cycleCount);

	m_SpectroscopyCycleCount = static_cast<unsigned long long>(std::clamp(cycleCount, 1, 1000000));

	int threshold = static_cast<int>(m_SpectroscopyThreshold);

	if (m_SpectroscopyTabControls->thresholdTxtCtrl)
		m_SpectroscopyTabControls->thresholdTxtCtrl->GetValue().ToInt(&threshold);

	m_SpectroscopyThreshold = static_cast<unsigned short>(std::clamp(threshold, 0, 65535));

	int radius = m_SpectroscopyNeighborRadiusPx;

	if (m_SpectroscopyTabControls->neighborRadiusTxtCtrl)
		m_SpectroscopyTabControls->neighborRadiusTxtCtrl->GetValue().ToInt(&radius);

	m_SpectroscopyNeighborRadiusPx = std::clamp(radius, 0, 8);
}

auto cMain::ResetSpectroscopyHistogram(const bool keepPreviousVisible) -> void
{
	std::lock_guard<std::mutex> lock(m_SpectroscopyMutex);

	m_SpectroscopyAccumulatedHistogram.clear();
	m_SpectroscopyFilteredFrame.release();

	m_SpectroscopyFrameCount = 0;
	m_SpectroscopyTotalEvents = 0;
	m_SpectroscopyBatchStart = std::chrono::steady_clock::now();

	if (m_SpectroscopyHistogramPanel)
		m_SpectroscopyHistogramPanel->ResetHistogram(keepPreviousVisible);

	UpdateSpectroscopyStatus();
}

auto cMain::ApplySpectroscopyProcessing
(
	cv::Mat& frame,
	const CameraControlVariables::ImageDataTypes dataType,
	const bool updatePanel,
	const bool copyFilteredFrameBack
) -> void
{
	if (frame.empty() || frame.type() != CV_16UC1)
		return;

	std::lock_guard<std::mutex> lock(m_SpectroscopyMutex);

	FilterSpectroscopyEvents(frame, m_SpectroscopyFilteredFrame);

	if (m_SpectroscopyFilteredFrame.empty())
		return;

	const size_t histSize = (dataType == CameraControlVariables::ImageDataTypes::RAW_12BIT) ? 4096 : 65536;

	if (m_SpectroscopyAccumulatedHistogram.size() != histSize)
		m_SpectroscopyAccumulatedHistogram.assign(histSize, 0ull);

	auto currentHistogram = std::make_unique<unsigned long long[]>(histSize);

	unsigned short minValue{}, maxValue{};

	if (!CalculateHistogram
	(
		reinterpret_cast<unsigned short*>(m_SpectroscopyFilteredFrame.data),
		m_SpectroscopyFilteredFrame.cols,
		m_SpectroscopyFilteredFrame.rows,
		1,
		currentHistogram.get(),
		&minValue,
		&maxValue,
		dataType
	))
	{
		return;
	}

	unsigned long long frameEvents = 0;

	for (size_t i = 1; i < histSize; ++i)
	{
		m_SpectroscopyAccumulatedHistogram[i] += currentHistogram[i];
		frameEvents += currentHistogram[i];
	}

	++m_SpectroscopyFrameCount;
	m_SpectroscopyTotalEvents += frameEvents;

	if (updatePanel && m_SpectroscopyHistogramPanel)
	{
		m_SpectroscopyHistogramPanel->SetHistogram
		(
			m_SpectroscopyAccumulatedHistogram.data(),
			m_SpectroscopyAccumulatedHistogram.size(),
			m_SpectroscopyTotalEvents
		);

		m_SpectroscopyHistogramPanel->SetAcquisitionPosition
		(
			m_SpectroscopyFrameCount,
			m_SpectroscopyCycleCount,
			0
		);
	}

	if (copyFilteredFrameBack)
		frame = m_SpectroscopyFilteredFrame;

	UpdateSpectroscopyStatus();
}

auto cMain::FilterSpectroscopyEvents(const cv::Mat& src, cv::Mat& dst) -> void
{
	if (src.empty() || src.type() != CV_16UC1)
		return;

	dst.create(src.rows, src.cols, CV_16UC1);
	dst.setTo(0);

	const int rows = src.rows;
	const int cols = src.cols;

	const int radius = m_SpectroscopyNeighborRadiusPx;
	const unsigned short threshold = m_SpectroscopyThreshold;

	const unsigned threadCount =
		std::max(1u, std::thread::hardware_concurrency());

	const int chunk =
		(rows + static_cast<int>(threadCount) - 1) /
		static_cast<int>(threadCount);

	auto worker = [&](const int yBegin, const int yEnd)
		{
			for (int y = yBegin; y < yEnd; ++y)
			{
				const auto* srcRow = src.ptr<unsigned short>(y);
				auto* dstRow = dst.ptr<unsigned short>(y);

				for (int x = 0; x < cols; ++x)
				{
					const unsigned short seedValue = srcRow[x];

					if (seedValue <= threshold)
						continue;

					//
					// First determine whether this pixel is the deterministic
					// local maximum of the event.
					//
					bool isLocalMaximum = true;

					const int y0 = std::max(0, y - radius);
					const int y1 = std::min(rows - 1, y + radius);
					const int x0 = std::max(0, x - radius);
					const int x1 = std::min(cols - 1, x + radius);

					for (int yy = y0; yy <= y1 && isLocalMaximum; ++yy)
					{
						const auto* neighborRow =
							src.ptr<unsigned short>(yy);

						for (int xx = x0; xx <= x1; ++xx)
						{
							if (yy == y && xx == x)
								continue;

							const unsigned short neighborValue =
								neighborRow[xx];

							//
							// Deterministic tie-breaking:
							// if two pixels have the same value,
							// only the first one is treated as the seed.
							//
							if (
								neighborValue > seedValue ||
								(
									neighborValue == seedValue &&
									(
										yy < y ||
										(yy == y && xx < x)
										)
									)
								)
							{
								isLocalMaximum = false;
								break;
							}
						}
					}

					if (!isLocalMaximum)
						continue;

					//
					// Find the strongest neighboring split component.
					//
					unsigned short strongestNeighbor = 0;

					if (radius > 0)
					{
						for (int yy = y0; yy <= y1; ++yy)
						{
							const auto* neighborRow =
								src.ptr<unsigned short>(yy);

							for (int xx = x0; xx <= x1; ++xx)
							{
								if (yy == y && xx == x)
									continue;

								const unsigned short neighborValue =
									neighborRow[xx];

								if (
									neighborValue > threshold &&
									neighborValue <= seedValue &&
									neighborValue > strongestNeighbor
									)
								{
									strongestNeighbor = neighborValue;
								}
							}
						}
					}

					const uint32_t reconstructedValue =
						static_cast<uint32_t>(seedValue) +
						static_cast<uint32_t>(strongestNeighbor);

					dstRow[x] = static_cast<unsigned short>(
						std::min<uint32_t>(
							reconstructedValue,
							std::numeric_limits<unsigned short>::max()
						)
						);
				}
			}
		};

	std::vector<std::thread> threads;
	threads.reserve(threadCount);

	for (unsigned t = 0; t < threadCount; ++t)
	{
		const int yBegin =
			static_cast<int>(t) * chunk;

		if (yBegin >= rows)
			break;

		const int yEnd =
			std::min(rows, yBegin + chunk);

		threads.emplace_back(worker, yBegin, yEnd);
	}

	for (auto& thread : threads)
		thread.join();
}

auto cMain::UpdateSpectroscopyStatus() -> void
{
	if (!m_SpectroscopyTabControls || !m_SpectroscopyTabControls->statusText)
		return;

	double elapsedSec = 0.0;

	if (m_SpectroscopyFrameCount > 0)
	{
		elapsedSec = std::chrono::duration<double>
			(
				std::chrono::steady_clock::now() - m_SpectroscopyBatchStart
			).count();
	}

	m_SpectroscopyTabControls->statusText->SetLabel
	(
		wxString::Format
		(
			wxT("Frames: %llu / %llu, Events: %s, Elapsed: %.1f s"),
			m_SpectroscopyFrameCount,
			m_SpectroscopyCycleCount,
			FormatCompactEventCount(m_SpectroscopyTotalEvents),
			elapsedSec
		)
	);
}

void cMain::EnableUsedAndDisableNonUsedMotors()
{
	bool isAnyDetectorActive{}, isAnyOpticsActive{}, isAnyAuxActive{};

	// Detector 
	{
		/* X */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::DETECTOR_X))
		{
			isAnyDetectorActive = true;
			m_Detector[0].EnableAllControls();
		}
		else m_Detector[0].EnableAllControls(false);
		/* Y */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::DETECTOR_Y))
		{
			isAnyDetectorActive = true;
			m_Detector[1].EnableAllControls();
		}
		else m_Detector[1].EnableAllControls(false);
		/* Z */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::DETECTOR_Z))
		{
			isAnyDetectorActive = true;
			m_Detector[2].EnableAllControls();
		}
		else m_Detector[2].EnableAllControls(false);

		if (!isAnyDetectorActive) m_DetectorControlsNotebook->Hide();
		else m_DetectorControlsNotebook->Show();

	}

	// Optics
	{
		/* X */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::OPTICS_X))
		{
			m_Optics[0].EnableAllControls();
			isAnyOpticsActive = true;
		}
		else m_Optics[0].EnableAllControls(false);

		/* Y */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::OPTICS_Y))
		{
			m_Optics[1].EnableAllControls();
			isAnyOpticsActive = true;
		}
		else m_Optics[1].EnableAllControls(false);

		/* Z */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::OPTICS_Z))
		{
			m_Optics[2].EnableAllControls();
			isAnyOpticsActive = true;
		}
		else m_Optics[2].EnableAllControls(false);

		if (!isAnyOpticsActive) m_OpticsControlsNotebook->Hide();
		else m_OpticsControlsNotebook->Show();

	}

	// Aux
	{
		/* X */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::AUX_X))
		{
			m_Aux[0].EnableAllControls();
			isAnyAuxActive = true;
		}
		else m_Aux[0].EnableAllControls(false);

		/* Y */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::AUX_Y))
		{
			m_Aux[1].EnableAllControls();
			isAnyAuxActive = true;
		}
		else m_Aux[1].EnableAllControls(false);

		/* Z */
		if (m_Settings->MotorHasSerialNumber(SettingsVariables::AUX_Z))
		{
			m_Aux[2].EnableAllControls();
			isAnyAuxActive = true;
		}
		else m_Aux[2].EnableAllControls(false);

		if (!isAnyAuxActive) m_AuxControlsNotebook->Hide();
		else m_AuxControlsNotebook->Show();
	}

#ifndef _DEBUG
	if (!isAnyDetectorActive && !isAnyOpticsActive && !isAnyAuxActive)
		m_FirstStage->EnableAllControls(false);
	else
		m_FirstStage->EnableAllControls();
#endif // !_DEBUG

	if (!isAnyDetectorActive && !isAnyOpticsActive && !isAnyAuxActive)
		m_StopMotorsBtn->Hide();
	else
		m_StopMotorsBtn->Show();

	ReLayoutRightPanel();
}

void cMain::CreateVerticalToolBar()
{
	m_VerticalToolBar = std::make_unique<MainFrameVariables::ToolBar>();
	m_VerticalToolBar->tool_bar = new wxToolBar
	(
		this, 
		wxID_ANY, 
		wxDefaultPosition, 
		wxDefaultSize, 
		wxTB_VERTICAL
	);

	/* CrossHair */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_ARROW_TRENDING_LINES;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = wxColour(128, 128, 255);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, 
			_("Crosshair"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, 
			wxT("Crosshair (C)")
		);
	}

	/* Focus Center */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_CENTER_FOCUS_WEAK;
			auto client = wxART_CLIENT_MATERIAL_FILLED;
			auto color = wxColour(255, 0, 128);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, 
			_("Focus Center"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, 
			wxT("Focus Center (Ctrl+F)")
		);
	}

	/* FWHM */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_AUTOSUM;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = wxColour(128, 255, 0);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, 
			_("FWHM"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, 
			wxT("FWHM (F)")
		);
	}

	m_VerticalToolBar->tool_bar->AddSeparator();

	/* Annulus */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_TARGET;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = wxColour(0, 255, 64);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, 
			_("Annulus"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, 
			wxT("Annulus (A)")
		);
	}

	m_VerticalToolBar->tool_bar->AddSeparator();
	m_VerticalToolBar->tool_bar->AddStretchableSpace();

	/* Grid Mesh */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_GRID_4X4;
			auto client = wxART_CLIENT_MATERIAL_FILLED;
			auto color = wxColour(192, 192, 192);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, 
			_("Grid Mesh"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, 
			wxT("Grid Mesh (Ctrl+G)")
		);
	}

	/* Circle Mesh */
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_CIRCLE;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = wxColour(255, 128, 64);
			auto size = wxSize(32, 32);
			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		m_VerticalToolBar->tool_bar->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, 
			_("Circle Mesh"), 
			toolBitmap
		);

		m_VerticalToolBar->tool_bar->SetToolShortHelp
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, 
			wxT("Circle Mesh (Ctrl+C)")
		);
	}

	m_VerticalToolBar->tool_bar->SetToolBitmapSize(wxSize(30, 30));
	m_VerticalToolBar->tool_bar->Disable();
	m_VerticalToolBar->tool_bar->Realize();
}

auto cMain::CreateHorizontalToolBar() -> void
{
	m_HorizontalToolBar = std::make_unique<MainFrameVariables::ToolBar>();
	m_HorizontalToolBar->tool_bar = new wxToolBar
	(
		this, 
		wxID_ANY, 
		wxDefaultPosition, 
		wxDefaultSize, 
		wxTB_HORIZONTAL
	);

	auto iconSize = wxSize(30, 30);

	AddTransformationTools(iconSize);

	m_HorizontalToolBar->tool_bar->SetToolBitmapSize(iconSize);
	m_HorizontalToolBar->tool_bar->Realize();
	m_HorizontalToolBar->tool_bar->Disable();

	SyncTransformationUI();
}


auto cMain::LiveCapturingFinishedCapturingAndDrawing(bool is_finished) -> void
{
	//m_LiveCapturingEndedDrawingOnCamPreview = is_finished;
}

auto cMain::WorkerThreadFinished(bool is_finished) -> void
{
	if (!is_finished) return;

	wxCommandEvent live_capturing_evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
	ProcessEvent(live_capturing_evt);
}

// Annulus
auto cMain::OnAnnulusButton(wxCommandEvent& evt) -> void
{
	m_IsAnnulusChecked = !m_IsAnnulusChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING;
	auto currState = m_IsAnnulusChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->SetAnnulusDisplayingActive
	(
		currState
	);

	auto displayTabs = m_IsCrossHairChecked || m_IsCircleMeshChecked || m_IsGridMeshChecked || m_IsAnnulusChecked;

	m_ToolsControlsNotebook->Show(displayTabs);

	if (currState)
		m_ToolsControlsNotebook->SetSelection(1);

	ReLayoutRightPanel();

	m_CamPreview->SetFocus();

	Refresh();
}

auto cMain::OnAnnulusTxtCtrl(wxCommandEvent& evt) -> void
{
	long selectedIndex = m_ToolsControls->annulusListCtrl->GetNextItem
	(
		-1, 
		wxLIST_NEXT_ALL, 
		wxLIST_STATE_SELECTED
	);

	if (selectedIndex == -1) return;

	CameraPreviewVariables::Annulus annulus{};

	long annulusID = m_ToolsControls->annulusListCtrl->GetItemData(selectedIndex);
	annulus.SetID(annulusID);

	m_ToolsControls->annulusCenterXTxtCtrl->GetValue().ToInt(&annulus.m_Center.x);
	--annulus.m_Center.x;
	m_ToolsControls->annulusCenterYTxtCtrl->GetValue().ToInt(&annulus.m_Center.y);
	--annulus.m_Center.y;

	m_ToolsControls->annulusR1TxtCtrl->GetValue().ToDouble(&annulus.m_InnerRadius);
	m_ToolsControls->annulusR2TxtCtrl->GetValue().ToDouble(&annulus.m_OuterRadius);

	m_CamPreview->UpdateAnnulusValues(annulus);

	UpdateAnnulusTextCtrls(selectedIndex, annulus);

	Refresh();
}

auto cMain::OnColBeginDrag(wxListEvent& evt) -> void
{
	if (evt.GetColumn() == 0)
	{
		evt.Veto();
	}
}

auto cMain::OnAddAnnulusButton(wxCommandEvent& evt) -> void
{
	auto annulus = m_CamPreview->AddAnnulusOnCurrentImage();

	auto index = m_ToolsControls->annulusListCtrl->InsertItem
	(
		m_ToolsControls->annulusListCtrl->GetItemCount(),
		CameraPreviewVariables::CreateStringWithPrecision(m_ToolsControls->annulusListCtrl->GetItemCount() + 1)
	);

	if (!index)
		m_ToolsControls->removeAnnulusFromListBtn->Enable();

	auto id = annulus.GetID();

	wxLogDebug("Adding annulus with ID: %ld", id);

	m_ToolsControls->annulusListCtrl->SetItemData(index, id);

	UpdateAnnulusTextCtrls(index, annulus);

	// Working with wxListCtrl selection
	{
		// First: Deselect all items
		long item = -1;
		while ((item = m_ToolsControls->annulusListCtrl->GetNextItem(item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1)
		{
			m_ToolsControls->annulusListCtrl->SetItemState(item, 0, wxLIST_STATE_SELECTED);
		}
		// Then: Select the one you want
		m_ToolsControls->annulusListCtrl->SetItemState(index, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
		m_CamPreview->SetAnnulusIDSelected(id);
	}

	// Enabling the TxtCtrls if they are not
	{
		m_ToolsControls->annulusCenterXTxtCtrl->Enable();
		m_ToolsControls->annulusCenterYTxtCtrl->Enable();
		m_ToolsControls->annulusR1TxtCtrl->Enable();
		m_ToolsControls->annulusR2TxtCtrl->Enable();
	}

	Refresh();
}

auto cMain::OnRemoveAnnulusButton(wxCommandEvent& evt) -> void
{
	auto listCtrl = m_ToolsControls->annulusListCtrl.get();

	// Get the selected item
	long selected = listCtrl->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
	if (selected == -1)
		return; // Nothing selected

	// Get ID before deletion (so we can inform CamPreview)
	auto annulusID = listCtrl->GetItemData(selected);

	wxLogDebug("Removing annulus with ID: %ld", (long)annulusID);

	m_CamPreview->RemoveAnnulusByID(annulusID); // You should have this method in m_CamPreview

	// Remove the item from the list
	listCtrl->DeleteItem(selected);

	// Renumber remaining items
	long itemCount = listCtrl->GetItemCount();
	for (long i = 0; i < itemCount; ++i)
	{
		listCtrl->SetItem(i, 0, CameraPreviewVariables::CreateStringWithPrecision(i + 1));
	}

	// If list becomes empty, disable controls
	if (itemCount == 0)
	{
		m_ToolsControls->removeAnnulusFromListBtn->Disable();
		m_ToolsControls->annulusCenterXTxtCtrl->Disable();
		m_ToolsControls->annulusCenterYTxtCtrl->Disable();
		m_ToolsControls->annulusR1TxtCtrl->Disable();
		m_ToolsControls->annulusR2TxtCtrl->Disable();
		m_CamPreview->SetAnnulusIDSelected(-1); // or an invalid state
	}
	else
	{
		// Optionally select the next item or the last one
		long newSelection = std::min(selected, itemCount - 1);
		listCtrl->SetItemState(newSelection, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);

		auto newID = listCtrl->GetItemData(newSelection);
		auto currAnnulus = m_CamPreview->SetAnnulusIDSelected(newID);

		UpdateAnnulusTextCtrls(newSelection, currAnnulus);
	}

	Refresh();
}

auto cMain::OnAnnulusItemSelected(wxListEvent& evt) -> void
{
	long selectedIndex = evt.GetIndex();

	auto itemID = m_ToolsControls->annulusListCtrl->GetItemData(selectedIndex);

	auto selectedAnnulus = m_CamPreview->SetAnnulusIDSelected(itemID);

	UpdateAnnulusTextCtrls(selectedIndex, selectedAnnulus);

	Refresh();
}

auto cMain::OnAnnulusListLeftDown(wxMouseEvent& evt) -> void
{
	// Convert mouse position to item index
	int flags = 0;
	long index = m_ToolsControls->annulusListCtrl->HitTest(evt.GetPosition(), flags);

	if (index == wxNOT_FOUND)
	{
		// Click is on empty space — ignore it
		return; // Don't call event.Skip()
	}

	evt.Skip(); // Allow default behavior for clicks on items
}

auto cMain::UpdateAnnulusTextCtrls(const long& index, const CameraPreviewVariables::Annulus& annulus) -> void
{
	auto columnNumber = 1;

	// Center X
	{
		auto strVal = CameraPreviewVariables::CreateStringWithPrecision(annulus.m_Center.x + 1);
		m_ToolsControls->annulusListCtrl->SetItem
		(
			index,
			columnNumber,
			strVal
		);

		m_ToolsControls->annulusCenterXTxtCtrl->ChangeValue(strVal);
	}
	++columnNumber;

	// Center Y
	{
		auto strVal = CameraPreviewVariables::CreateStringWithPrecision(annulus.m_Center.y + 1);
		m_ToolsControls->annulusListCtrl->SetItem
		(
			index,
			columnNumber,
			strVal
		);

		m_ToolsControls->annulusCenterYTxtCtrl->ChangeValue(strVal);
	}
	++columnNumber;

	// Inner Radius
	{
		auto strVal = CameraPreviewVariables::CreateStringWithPrecision(annulus.m_InnerRadius, 1);
		m_ToolsControls->annulusListCtrl->SetItem
		(
			index,
			columnNumber,
			strVal
		);

		m_ToolsControls->annulusR1TxtCtrl->ChangeValue(strVal);
	}
	++columnNumber;

	// Outer Radius
	{
		auto strVal = CameraPreviewVariables::CreateStringWithPrecision(annulus.m_OuterRadius, 1);
		m_ToolsControls->annulusListCtrl->SetItem
		(
			index,
			columnNumber,
			strVal
		);

		m_ToolsControls->annulusR2TxtCtrl->ChangeValue(strVal);
	}
	++columnNumber;

	// Sum
	{
		auto precision = 2;
		auto strVal = CameraPreviewVariables::CreateScientificString(annulus.m_Sum, precision);
		m_ToolsControls->annulusListCtrl->SetItem
		(
			index,
			columnNumber,
			strVal
		);
	}
	++columnNumber;
}

auto cMain::ExtractAnnulusFromTextCtrls() const -> CameraPreviewVariables::Annulus
{
	CameraPreviewVariables::Annulus annulus{};
	return CameraPreviewVariables::Annulus();
}

void cMain::UnCheckAllTools()
{
	/* Unchecking CrossHair Button */
	m_VerticalToolBar->tool_bar->ToggleTool(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, false);
	m_MenuBar->menu_tools->Check(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, false);
	m_CamPreview->ActivateCrossHairDisplaying(false);
	m_CameraTabControls->crossHairPosXTxtCtrl->Disable();
	m_CameraTabControls->crossHairPosYTxtCtrl->Disable();

	m_VerticalToolBar->tool_bar->ToggleTool(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, false);
	m_MenuBar->menu_tools->Check(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, false);
}

void cMain::OnFirstStageChoice(wxCommandEvent& evt)
{
	auto motorType = m_FirstStage->stage->GetCurrentSelection();
	if (!motorType) return;
	
	--motorType;
	
#ifndef _DEBUG
	if (!m_Settings->MotorHasSerialNumber(static_cast<SettingsVariables::MotorsNames>(motorType)))
	{
		m_FirstStage->stage->SetSelection(0);
		return;
	}
#endif // !_DEBUG

	double startStageValue{}, stepStageValue{}, finishStageValue{};

	auto& controlArray = (motorType <= SettingsVariables::DETECTOR_Z) 
		? m_Detector 
		: (motorType > SettingsVariables::MotorsNames::DETECTOR_Z && motorType <= SettingsVariables::MotorsNames::OPTICS_Z ? m_Optics : m_Aux);
	if (!controlArray[motorType % 3].absolute_text_ctrl->GetValue().ToDouble(&startStageValue)) return;

	/* Set Start To Current position of motor */
	m_FirstStage->start->SetValue
	(
		CameraPreviewVariables::CreateStringWithPrecision(startStageValue, m_DecimalDigits)
	);

	if (!m_FirstStage->step->GetValue().ToDouble(&stepStageValue)) return;

	/* Set Finish To Current position of motor + Step */
	finishStageValue = startStageValue + 10 * stepStageValue;

	m_FirstStage->finish->SetValue
	(
		CameraPreviewVariables::CreateStringWithPrecision(finishStageValue, m_DecimalDigits)
	);
}

void cMain::OnSecondStageChoice(wxCommandEvent& evt)
{
	//auto second_stage_selection = m_SecondStage->stage->GetCurrentSelection() - 1;
	//double start_stage_value{}, step_stage_value{}, finish_stage_value{};
	//switch (second_stage_selection)
	//{
	///* Detector */
	//case 0:
	//	if (!m_Detector[0].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	//case 1:
	//	if (!m_Detector[1].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	//case 2:
	//	if (!m_Detector[2].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	///* Optics */
	//case 3:
	//	if (!m_Optics[0].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	//case 4:
	//	if (!m_Optics[1].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	//case 5:
	//	if (!m_Optics[2].absolute_text_ctrl->GetValue().ToDouble(&start_stage_value)) return;
	//	break;
	//default:
	//	break;
	//}
	///* Set Start To Current position of motor */
	//m_SecondStage->start->SetValue
	//(
	//	wxString::Format
	//	(
	//		wxT("%.3f"), 
	//		(float)start_stage_value
	//	)
	//);
	///* Set Finish To Current position of motor + Step */
	//if (!m_SecondStage->step->GetValue().ToDouble(&step_stage_value)) return;
	//finish_stage_value = start_stage_value + step_stage_value;
	//m_SecondStage->finish->SetValue
	//(
	//	wxString::Format
	//	(
	//		wxT("%.3f"), 
	//		(float)finish_stage_value
	//	)
	//);
}

void cMain::OnStartStopCapturingTglButton(wxCommandEvent& evt)
{
	constexpr auto raise_exception_msg = [](wxString axis) 
	{
		wxString title = "Finish position error";
		wxMessageBox(
			wxT
			(
				"Finish position of " + axis + " axis is not correct!"
				"\nPlease, check if STEP and FINISH values are correct!"
			),
			title,
			wxICON_ERROR);
	};

	auto timePointToWxString = []()
		{
			auto now = std::chrono::system_clock::now().time_since_epoch().count();
			wxString formattedTime = wxString::Format(wxT("%lld"), now);
			return formattedTime;
		};


	if (!m_StartStopMeasurementTglBtn->GetValue())
	{
		if (m_StartedThreads.size())
		{
			LOGI("StartedThreads.size(): ", (int)m_StartedThreads.size());
			m_StartedThreads.back().alive.store(false);
			LOG("StartedThreads.back(): " + m_StartedThreads.back().id);

			{
				m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);
				m_StartStopMeasurementTglBtn->Disable();

				m_CameraTabControls->EnableAllControls(false);
			}

			while (!m_StartedThreads.back().finished.load(std::memory_order_acquire))
				wxMilliSleep(50);

			m_StartedThreads.back().Release();
			m_StartedThreads.pop_back();

			{
				m_StartStopMeasurementTglBtn->Enable();
				m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, true);
				m_MenuBar->menu_edit->Check(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);

				m_CameraTabControls->EnableAllControls();
			}
		}

		m_ProgressBar->SetValue(0);
		m_ProgressBar->Hide();
		m_MeasurementProgressStaticText->Hide();
		SetStatusText(wxString(""));
		m_MeasurementProgressStaticText->SetLabel(wxString::Format("Progress: %i%%", 0));

		// Measurement finished: reset FPS overlay to 0
		if (m_CamPreview)
			m_CamPreview->ResetFPS();

		if (m_TemperatureThread)
		{
			//m_TemperatureThread->Start();
			m_TemperatureThread->Resume();
		}
		
		EnableControlsAfterCapturing();
		//m_StartStopMeasurementTglBtn->SetLabel("Start Measurement (M)");
		m_StartStopMeasurementTglBtn->SetBitmap(GetMeasurementBitmap());
		m_StartStopMeasurementTglBtn->SetLabel("Start measurement");

		StopContinuousExposureUI();
		ReLayoutRightPanel();

		return;
	}

	// Any validation failure below must leave the UI exactly as it was:
	// toggle released, controls enabled, temperature polling running.
	auto abortStart = [this](const wxString& message, const wxString& title)
		{
			m_StartStopMeasurementTglBtn->SetValue(false);
			m_MenuBar->menu_edit->Check(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, false);
			if (!message.IsEmpty())
				wxMessageBox(message, title, wxICON_WARNING | wxOK, this);
		};

	auto first_axis = std::make_unique<MainFrameVariables::AxisMeasurement>();
	auto second_axis = std::make_unique<MainFrameVariables::AxisMeasurement>();
	double start_first_stage_value{}, step_first_stage_value{}, finish_first_stage_value{};

	/* Validate everything BEFORE switching the UI into the "measuring" state */
	{
		// Two threads must never drive the same stage controller concurrently
		if (m_MotorMoveInProgress.load() || m_StopInProgress.load())
		{
			abortStart("A stage is still moving. Please wait until the move has finished.", "Measurement");
			return;
		}

		if (m_FirstStage->stage->GetCurrentSelection() <= 0)
		{
			abortStart("Please select a stage for the first axis before starting the measurement.", "Measurement");
			return;
		}
		first_axis->axis_number = m_FirstStage->stage->GetCurrentSelection() - 1;

		if (!m_FirstStage->start->GetValue().ToDouble(&start_first_stage_value)
			|| !m_FirstStage->step->GetValue().ToDouble(&step_first_stage_value)
			|| !m_FirstStage->finish->GetValue().ToDouble(&finish_first_stage_value))
		{
			abortStart("START, STEP and FINISH must be valid numbers.", "Measurement");
			return;
		}

		// Work in integer micrometres; round (not truncate) so e.g. 4.35 mm -> 4350 um, not 4349 um.
		const long start_um = std::lround(start_first_stage_value * 1000.0);
		const long step_um = std::lround(step_first_stage_value * 1000.0);
		const long finish_um = std::lround(finish_first_stage_value * 1000.0);

		if (step_um == 0)
		{
			abortStart("STEP must be non-zero (at least 0.001 mm).", "Measurement");
			return;
		}

		if ((finish_um - start_um < 0 && step_um > 0) || (finish_um - start_um > 0 && step_um < 0))
		{
			raise_exception_msg("first");
			abortStart({}, {});
			return;
		}

		first_axis->start = start_um / 1000.f;
		first_axis->step = step_um / 1000.f;
		first_axis->finish = finish_um / 1000.f;
		first_axis->step_number = static_cast<int>((finish_um - start_um) / step_um) + 1;
	}

	auto out_dir = EnsureOutputDirectory();
	if (out_dir.IsEmpty())
	{
		abortStart({}, {});
		return;
	}

	if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
	{
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);
		wxCommandEvent evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
		ProcessEvent(evt);
	}

	if (m_TemperatureThread)
		m_TemperatureThread->Pause();

	DisableControlsBeforeCapturing();
	m_StartStopMeasurementTglBtn->SetBitmap(GetMeasurementBitmap(true));
	m_StartStopMeasurementTglBtn->SetLabel("Stop measurement");

	{
		CreateMetadataFile();
		m_StartCalculationTime = std::chrono::steady_clock::now();
		wxPoint start_point_progress_bar
		{ 
			GetPosition().x, 
			GetPosition().y
			//this->GetPosition().x + this->GetSize().x - m_ProgressBar->GetSize().x, 
			//this->GetPosition().y + this->GetSize().y - m_ProgressBar->GetSize().y 
		};
		m_Settings->ResetCapturing();

		m_ProgressBar->Show();
		m_ProgressBar->SetValue(0);
		m_MeasurementProgressStaticText->Show();
		SetStatusText(wxString(""));
		m_MeasurementProgressStaticText->SetLabel(wxString::Format("Progress: %i%%", 0));

		ReLayoutRightPanel();

		SetFocus();
	}

	auto currThreadTimeStamp = timePointToWxString();
	m_StartedThreads.emplace_back(currThreadTimeStamp);

	int binning{ 1 };
	m_CameraTabControls->camBinning->GetString(m_CameraTabControls->camBinning->GetCurrentSelection()).ToInt(&binning);

	auto binningMode = m_Config->binning_sum_mode ? MainFrameVariables::BinningModes::BINNING_SUM : MainFrameVariables::BinningModes::BINNING_AVERAGE;

	m_OutputImageSize = wxSize(m_RequestedRoi0.GetWidth() / binning, m_RequestedRoi0.GetHeight() / binning);

	/* Worker and Progress Threads */
	{
		wxString exposure_time_str = m_CameraTabControls->camExposure->GetValue().IsEmpty() 
			? wxString("0") 
			: m_CameraTabControls->camExposure->GetValue();
		unsigned long exposure_time = abs(wxAtoi(exposure_time_str)) * 1000; // Because user input is in [ms], we need to recalculate the value to [us]

		StartContinuousExposureUI(exposure_time / 1000);

		auto isDrawExecutionFinished = m_CamPreview->GetExecutionFinishedPtr();

		WorkerThread* worker_thread = new WorkerThread
		(
			this,
			m_CameraControl.get(),
			m_BackgroundSubtractionCheckBox->GetValue() ? m_BackgroundSubtractionData.get() : nullptr,
			m_RequestedRoi0,
			exposure_time,
			binning,
			binningMode,
			m_MedianBlurCheckBox->IsChecked() ? m_Config->median_blur_ksize : 0,
			&m_StartedThreads.back().finished,
			&m_StartedThreads.back().alive,
			isDrawExecutionFinished,
			out_dir,
			first_axis.release(), 
			second_axis.release(),
			m_Settings->GetPixelSizeUM(),
			m_DecimalDigits
		);

		// If the worker cannot be started, roll the UI back to the idle state
		// (otherwise the toggle stays pressed and the controls stay disabled).
		auto rollBack = [this]()
			{
				m_StartedThreads.pop_back();
				m_StartStopMeasurementTglBtn->SetValue(false);
				wxCommandEvent stopEvt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT);
				ProcessEvent(stopEvt);
				wxMessageBox("The measurement thread could not be started.", "Measurement", wxICON_ERROR | wxOK, this);
			};

		m_StartedThreads.back().helper.reset(worker_thread); // owned; freed after the thread finished

		if (worker_thread->CreateThread() != wxTHREAD_NO_ERROR
			|| worker_thread->GetThread()->Run() != wxTHREAD_NO_ERROR)
		{
			m_StartedThreads.back().helper.reset();
			rollBack();
			return;
		}
	}
}

auto cMain::OnStartStopCapturingMenuButton(wxCommandEvent& evt) -> void
{
	m_StartStopMeasurementTglBtn->SetValue(!m_StartStopMeasurementTglBtn->GetValue());

	wxCommandEvent art_evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT);
	ProcessEvent(art_evt);
}

void cMain::StartLiveCapturing()
{
	auto timePointToWxString = []()
		{
			auto now = std::chrono::system_clock::now().time_since_epoch().count();
			wxString formattedTime = wxString::Format(wxT("%lld"), now);
			return formattedTime;
		};
	
	m_LiveDataType = m_CameraControl ? m_CameraControl->GetCameraDataType()
		: CameraControlVariables::RAW_12BIT;

	UpdateSpectroscopySettingsFromControls();

	const bool spectroscopyMode = m_SpectroscopyEnabled;

	const unsigned long long spectroscopyFrameCount = spectroscopyMode
		? std::clamp<unsigned long long>(m_SpectroscopyCycleCount, 1ull, 1'000'000ull)
		: 0ull;

	wxString exposure_time_str = m_CameraTabControls->camExposure->GetValue().IsEmpty()
		? wxString("0")
		: m_CameraTabControls->camExposure->GetValue();

	unsigned long exposure_time = abs(wxAtoi(exposure_time_str)) * 1000; // Because user input is in [ms], we need to recalculate the value to [us]

	if (m_SpectroscopyEnabled)
	{
		exposure_time = static_cast<unsigned long>(std::max(1.0, m_SpectroscopySmallExposureMs * 1000.0));
		ResetSpectroscopyHistogram();
	}

	// The exposure gauge always represents one camera exposure.
	StartContinuousExposureUI(static_cast<int>(std::max(1, (int)(exposure_time / 1000))));

	auto currThreadTimeStamp = timePointToWxString();
	m_StartedThreads.emplace_back(currThreadTimeStamp);

	auto isDrawExecutionFinished = m_CamPreview->GetExecutionFinishedPtr();

	int binning{ 1 };
	m_CameraTabControls->camBinning->GetString(m_CameraTabControls->camBinning->GetCurrentSelection()).ToInt(&binning);
	
	const int sensorW = (int)m_CameraControl->GetWidth();
	const int sensorH = (int)m_CameraControl->GetHeight();

	// Decide what we *actually* got back
	int expectedW = sensorW;
	int expectedH = sensorH;

	if (m_RoiActive && m_UseHardwareRoi)
	{
		expectedW = m_RequestedRoi0.width;
		expectedH = m_RequestedRoi0.height;
	}

	m_OutputImageSize = wxSize(expectedW / binning, expectedH / binning);

	auto binningMode = m_Config->binning_sum_mode ? MainFrameVariables::BinningModes::BINNING_SUM : MainFrameVariables::BinningModes::BINNING_AVERAGE;

	m_LiveViewStartTimeStamp = MainFrameVariables::GenerateTimeStamp();
	m_LiveViewFrameCount = 0;

	LiveCapturing* live_capturing = new LiveCapturing
	(
		this,
		m_CameraControl.get(),
		m_BackgroundSubtractionCheckBox->GetValue() ? m_BackgroundSubtractionData.get() : nullptr,
		m_RequestedRoi0,
		exposure_time,
		binning,
		binningMode,
		m_MedianBlurCheckBox->IsChecked() ? m_Config->median_blur_ksize : 0,
		&m_StartedThreads.back().finished,
		&m_StartedThreads.back().alive,
		isDrawExecutionFinished,
		spectroscopyMode,
		spectroscopyFrameCount
	);

	m_StartedThreads.back().helper.reset(live_capturing); // owned; freed after the thread finished

	if (live_capturing->CreateThread() != wxTHREAD_NO_ERROR
		|| live_capturing->GetThread()->Run() != wxTHREAD_NO_ERROR)
	{
		// Don't leave a stale entry behind; let the UI return to idle via the normal error path
		m_StartedThreads.back().helper.reset();
		m_StartedThreads.pop_back();
		StopContinuousExposureUI();
		wxThreadEvent failEvt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_LIVE_CAPTURING);
		failEvt.SetInt(-1);
		wxQueueEvent(this, failEvt.Clone());
		return;
	}
}

auto cMain::OnSaveCapturedImagesCheckBox(wxCommandEvent& evt) -> void
{
}

void cMain::StopAllCameraThreads()
{
	// Stop temperature thread
	if (m_TemperatureThread)
	{
		m_TemperatureThread->Stop();      // Delete + Wait + wake if paused
		m_TemperatureThread.reset();
	}

	// IMPORTANT:
	// If you have timers that poll camera state, stop them too:
	// m_CameraStateTimer.Stop();
	// Unbind events if you have a dedicated handler that continues to fire.
}

void cMain::ChangeCameraManufacturerChoice(wxCommandEvent& evt)
{
	wxCommandEvent simulate_change_exposure_value(wxEVT_TEXT_ENTER, MainFrameVariables::ID::RIGHT_CAM_EXPOSURE_TXT_CTL);
	ProcessEvent(simulate_change_exposure_value);
}

auto cMain::OnCrossHairButton(wxCommandEvent& evt) -> void
{
	m_IsCrossHairChecked = !m_IsCrossHairChecked;

	auto currID = MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR;
	auto currState = m_IsCrossHairChecked;

	m_MenuBar->menu_tools->Check(currID, currState);
	m_VerticalToolBar->tool_bar->ToggleTool(currID, currState);

	m_CamPreview->ActivateCrossHairDisplaying
	(
		currState
	);

	m_CameraTabControls->crossHairPosXTxtCtrl->Enable(currState);
	m_CameraTabControls->crossHairPosYTxtCtrl->Enable(currState);

	if (currState)
	{
		auto xPos = 1, yPos = 1;
		m_CameraTabControls->crossHairPosXTxtCtrl->GetValue().ToInt(&xPos);
		m_CameraTabControls->crossHairPosYTxtCtrl->GetValue().ToInt(&yPos);
		if (xPos == 1 && yPos == 1)
		{
			auto img_size = m_CamPreview->GetImageSize();
			m_CameraTabControls->crossHairPosXTxtCtrl->SetValue(wxString::Format(wxT("%i"), img_size.GetWidth() / 2));
			m_CameraTabControls->crossHairPosYTxtCtrl->SetValue(wxString::Format(wxT("%i"), img_size.GetHeight() / 2));
		}
	}

	auto displayTabs = m_IsCrossHairChecked || m_IsCircleMeshChecked || m_IsGridMeshChecked || m_IsAnnulusChecked;

	m_ToolsControlsNotebook->Show(displayTabs);

	if (currState)
		m_ToolsControlsNotebook->SetSelection(0);

	ReLayoutRightPanel();

	m_CamPreview->SetFocus();

	Refresh();
}

auto cMain::OnCrossHairAveragingWidthTxtCtrl(wxCommandEvent& evt) -> void
{
	int textInt{ 1 };
	m_ToolsControls->crosshairAveragingWidthTxtCtrl->GetValue().ToInt(&textInt);

	textInt = std::clamp(textInt, 1, 10'000);

	m_CamPreview->SetCrossHairAveragingWidthPX(textInt);

	m_Config->crosshair_averaging_width = textInt;
	RewriteInitializationFile();

	Refresh();
}

auto cMain::OnCrossHairAdaptiveScalingCheckBox(wxCommandEvent& evt) -> void
{
	auto checked = m_ToolsControls->crosshairAdaptiveScalingCheckBox->GetValue();

	m_CamPreview->ActivateCrossHairAdaptiveScaling(checked);

	m_Config->crosshair_adaptive_scaling = checked;
	RewriteInitializationFile();

	Refresh();
}

auto cMain::LiveCapturingThread(wxThreadEvent& evt) -> void
{
	auto stopCapturing = [&]()
		{
			if (m_StartStopMeasurementTglBtn->GetValue())
			{
				m_StartStopMeasurementTglBtn->SetValue(false);

				wxCommandEvent evt
				(
					wxEVT_TOGGLEBUTTON,
					MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT
				);

				ProcessEvent(evt);
			}
			else
			{
				m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);

				wxCommandEvent evt
				(
					wxEVT_TOGGLEBUTTON,
					MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN
				);

				ProcessEvent(evt);
			}
		};

	auto curr_code = evt.GetInt();

	if (curr_code == 2)
	{
		RestartContinuousExposureUI();
		return;
	}

	if (curr_code == 1)
	{
		stopCapturing();
		return;
	}

	if (curr_code == -1)
	{
		stopCapturing();
		HandleCameraDisconnected();
		return;
	}

	auto payload = evt.GetPayload<std::shared_ptr<MainFrameVariables::LiveFramePayload>>();

	if (!payload || !payload->img)
		return;

	auto progress = evt.GetExtraLong();

	if (curr_code == 0)
	{
		if (!m_CameraControl)
			return;

		LOG("Set camera captured image");

		int binning{ 1 };

		m_CameraTabControls->camBinning->GetString
		(
			m_CameraTabControls->camBinning->GetCurrentSelection()
		).ToInt(&binning);

		const bool saveChecked =
			m_CameraTabControls &&
			m_CameraTabControls->saveCapturedImagesCheckBox &&
			m_CameraTabControls->saveCapturedImagesCheckBox->GetValue();

		const bool saveNormalLiveTiff =
			!m_SpectroscopyEnabled && saveChecked;

		const bool saveSpectroscopyDebugTiff =
#ifdef _DEBUG
			m_SpectroscopyEnabled && saveChecked && payload->spectroscopyBatchFinished;
#else
			false;
#endif

		auto savePath = wxString();

		if (saveNormalLiveTiff)
		{
			savePath += m_OutDirTextCtrl->GetValue();
			savePath += wxFileName::GetPathSeparator() + wxString::Format("lv_%s", m_LiveViewStartTimeStamp.c_str());
			savePath += wxString::Format("_%dus", payload->exposure_us);
			savePath += wxString::Format("_%04llu", m_LiveViewFrameCount + 1);
			savePath += wxString::Format("_%dx%d", payload->width, payload->height);
			savePath += wxString(".tif");

			++m_LiveViewFrameCount;
		}
		else if (saveSpectroscopyDebugTiff)
		{
			savePath += m_OutDirTextCtrl->GetValue();
			savePath += wxFileName::GetPathSeparator();
			savePath += MainFrameVariables::GenerateFilenameWithTimestamp
			(
				static_cast<unsigned long>(std::max(1, payload->exposure_us)),
				"spectroscopy_live"
			);
		}

		/*
			Spectroscopy mode must not be throttled by cCamPreview draw completion.
			In spectroscopy mode we do not need to update cCamPreview at all.
		*/
		if (m_SpectroscopyEnabled || *m_CamPreview->GetExecutionFinishedPtr())
		{
			if (payload->spectroscopyBatch && m_SpectroscopyHistogramPanel)
			{
				m_SpectroscopyHistogramPanel->SetAcquisitionPosition
				(
					payload->spectroscopyFrameIndex,
					payload->spectroscopyFrameCount,
					payload->spectroscopyCycleIndex
				);
			}

			/*
				Important ordering rule for live spectroscopy:

				Do NOT reset when the previous cycle finishes. That hides the final
				accumulated frame from the user.

				Instead, keep the final histogram visible until the first frame of the
				next cycle arrives. Then reset the accumulator immediately before
				processing that first frame.

				This gives the visual sequence:
					cycle 1 frame 10 accumulated histogram
					cycle 2 frame 1 accumulated histogram
			*/
			if
				(
					payload->spectroscopyBatch &&
					payload->spectroscopyFrameIndex == 1 &&
					payload->spectroscopyCycleIndex > 1
					)
			{
				ResetSpectroscopyHistogram(true);
			}

			DisplayAndSaveImageFromTheCamera
			(
				payload->img.get(),
				wxSize(payload->width, payload->height),
				m_RequestedRoi0,
				binning,
				m_LiveDataType,
				savePath.ToStdString(),
				payload->spectroscopyBatchFinished
			);

			if (payload->spectroscopyBatch)
			{
				if (m_ExposureProgressStaticText)
				{
					m_ExposureProgressStaticText->SetLabel
					(
						wxString::Format
						(
							wxT("Spectroscopy live cycle %llu: frame %llu / %llu"),
							payload->spectroscopyCycleIndex,
							payload->spectroscopyFrameIndex,
							payload->spectroscopyFrameCount
						)
					);
				}

				if (payload->spectroscopyBatchFinished)
				{
					if (saveChecked)
					{
						ExportSpectroscopyAccumulatedHistogramAfterBatch
						(
							std::string(m_OutDirTextCtrl->GetValue().mb_str()) +
							std::string("\\") +
							MainFrameVariables::GenerateFilenameWithTimestamp
							(
								static_cast<unsigned long>(std::max(1, payload->exposure_us)),
								"spectroscopy_live_histogram"
							)
						);
					}
				}
			}
		}

		if (m_StartStopMeasurementTglBtn->GetValue())
		{
			m_ProgressBar->SetValue(progress);
			SetStatusText(wxString::Format("Measurement progress: %i%%", progress));
			m_MeasurementProgressStaticText->SetLabel(wxString::Format("Progress: %i%%", progress));
		}

		if (m_CameraTelemetryPanel)
		{
			m_CameraTelemetryPanel->AddTelemetrySample
			(
				payload->telemetry.temperature_degC,
				payload->telemetry.power_utilization_pct
			);
		}

		if (m_CurrentCameraSettingsPropertyGrid)
		{
			auto tempString = CameraPreviewVariables::CreateStringWithPrecision
			(
				payload->telemetry.temperature_degC,
				1
			);

			m_CurrentCameraSettingsPropertyGrid->SetPropertyValue
			(
				m_PropertiesNames->temperature,
				tempString
			);

			auto supplyVoltage = payload->telemetry.supply_voltage_V;

			m_CurrentCameraSettingsPropertyGrid->SetPropertyValue
			(
				m_PropertiesNames->voltage,
				supplyVoltage
			);

			auto powerUtilization = payload->telemetry.power_utilization_pct;

			m_CurrentCameraSettingsPropertyGrid->SetPropertyValue
			(
				m_PropertiesNames->power_utilization,
				powerUtilization
			);
		}
	}
}

void cMain::UpdateProgress(wxThreadEvent& evt)
{
	auto progress = evt.GetInt();
	auto msg = evt.GetString();
	unsigned long long elapsed_seconds{};

	if (progress >= 0)
	{
		auto current_time = std::chrono::steady_clock::now();
		elapsed_seconds = std::chrono::duration_cast<std::chrono::seconds>(current_time - m_StartCalculationTime).count();
		m_ProgressBar->SetValue(progress);
		LOGI("Progress: ", progress);

		SetStatusText(wxString::Format("Measurement progress %i.", progress));
	}
	// Finished
	else if (progress == -1)
	{
		m_StartStopMeasurementTglBtn->SetValue(false);
		wxCommandEvent art_evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT);
		ProcessEvent(art_evt);

		SetStatusText(wxString("Measurement finished."));
	}
	// Interrupted
	else if (progress == -2)
	{
		//m_StartStopMeasurementTglBtn->SetValue(false);
		//wxCommandEvent art_evt(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID_RIGHT_MT_START_MEASUREMENT);
		//ProcessEvent(art_evt);
		//this->Enable();
	}

}

auto cMain::CalculateHistogram
(
	unsigned short* data, 
	int w, int h, 
	int minimumCount,
	unsigned long long* histogram, 
	unsigned short* minValue, 
	unsigned short* maxValue,
	CameraControlVariables::ImageDataTypes type
) -> bool
{
	if (!data || w <= 0 || h <= 0 || !histogram || !minValue || !maxValue) return false;

	const unsigned short cap = (type == CameraControlVariables::ImageDataTypes::RAW_12BIT) ? 4095u : 65535u;

	// Zero only the active range
	std::fill(histogram, histogram + (size_t)cap + 1, 0ull);

#if defined(__cpp_lib_execution)
	// Parallel histogram with thread-local bins then reduce
	const size_t N = (size_t)w * (size_t)h;
	const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
	std::vector<std::vector<uint32_t>> locals(hw, std::vector<uint32_t>(cap + 1, 0));

	const size_t chunk = (N + hw - 1) / hw;
	std::vector<std::thread> ts;
	ts.reserve(hw);
	for (unsigned t = 0; t < hw; ++t) {
		size_t begin = t * chunk;
		if (begin >= N) break;
		size_t end = std::min(N, begin + chunk);
		ts.emplace_back([&, data, begin, end, t]()
			{
				auto& H = locals[t];
				for (size_t i = begin; i < end; ++i) {
					unsigned v = data[i];
					if (v > cap) v = cap;      // safety
					++H[v];
				}
			});
	}
	for (auto& th : ts) th.join();

	// Reduce into the output histogram
	for (unsigned v = 0; v <= cap; ++v) {
		uint64_t s = 0;
		for (unsigned t = 0; t < locals.size(); ++t) s += locals[t][v];
		histogram[v] = s;
	}
#else
	// Single-threaded fallback
	const size_t N = (size_t)w * (size_t)h;
	for (size_t i = 0; i < N; ++i) {
		unsigned v = data[i];
		if (v > cap) v = cap;
		++histogram[v];
	}
#endif

	// Find min/max bins that meet minimumCount
	unsigned short minv = 0, maxv = 0;
	bool foundMin = false;
	for (unsigned v = 0; v <= cap; ++v) if (histogram[v] >= (uint64_t)minimumCount) { minv = (unsigned short)v; foundMin = true; break; }
	bool foundMax = false;
	for (int v = (int)cap; v >= 0; --v) if (histogram[v] >= (uint64_t)minimumCount) { maxv = (unsigned short)v; foundMax = true; break; }

	if (!foundMin || !foundMax) { *minValue = 0; *maxValue = cap; return true; }

	// Uniform image -> force full range for rendering
	if (minv == maxv) { *minValue = 0; *maxValue = cap; return true; }

	*minValue = minv;
	*maxValue = maxv;

	return true;
}

auto cMain::CreateMetadataFile() -> void
{
	wxString exposure_time_str = m_CameraTabControls->camExposure->GetValue().IsEmpty() 
		? wxString("0") 
		: m_CameraTabControls->camExposure->GetValue();
	unsigned long exposure_time = abs(wxAtoi(exposure_time_str)) * 1000; // Because user input is in [ms], we need to recalculate the value to [us]

	double det_x_pos{}, det_y_pos{}, det_z_pos{};
	double opt_x_pos{}, opt_y_pos{}, opt_z_pos{};
	double aux_x_pos{}, aux_y_pos{}, aux_z_pos{};

	{
		/* Detector */
		if (!m_Detector[0].absolute_text_ctrl->GetValue().ToDouble(&det_x_pos)) return;
		if (!m_Detector[1].absolute_text_ctrl->GetValue().ToDouble(&det_y_pos)) return;
		if (!m_Detector[2].absolute_text_ctrl->GetValue().ToDouble(&det_z_pos)) return;

		/* Optics */
		if (!m_Optics[0].absolute_text_ctrl->GetValue().ToDouble(&opt_x_pos)) return;
		if (!m_Optics[1].absolute_text_ctrl->GetValue().ToDouble(&opt_y_pos)) return;
		if (!m_Optics[2].absolute_text_ctrl->GetValue().ToDouble(&opt_z_pos)) return;

		/* Aux */
		if (!m_Aux[0].absolute_text_ctrl->GetValue().ToDouble(&aux_x_pos)) return;
		if (!m_Aux[1].absolute_text_ctrl->GetValue().ToDouble(&aux_y_pos)) return;
		if (!m_Aux[2].absolute_text_ctrl->GetValue().ToDouble(&aux_z_pos)) return;
	}

	std::string selected_axis{};
	switch (m_FirstStage->stage->GetCurrentSelection() - 1)
	{
	/* Detector */
	case 0:
		selected_axis = std::string("detector_x");
		break;
	case 1:
		selected_axis = std::string("detector_y");
		break;
	case 2:
		selected_axis = std::string("detector_z");
		break;
	/* Optics */
	case 3:
		selected_axis = std::string("optics_x");
		break;
	case 4:
		selected_axis = std::string("optics_y");
		break;
	case 5:
		selected_axis = std::string("optics_z");
		break;
	case 6:
		selected_axis = std::string("aux_x");
		break;
	case 7:
		selected_axis = std::string("aux_y");
		break;
	case 8:
		selected_axis = std::string("aux_z");
		break;
	default:
		break;
	}

	double start_first_stage_value{}, step_first_stage_value{}, finish_first_stage_value{};
	{
		if (!m_FirstStage->start->GetValue().ToDouble(&start_first_stage_value)) return;
		if (!m_FirstStage->step->GetValue().ToDouble(&step_first_stage_value)) return;
		if (!m_FirstStage->finish->GetValue().ToDouble(&finish_first_stage_value)) return;
	}

	auto now = std::chrono::system_clock::now();
	auto cur_time = std::chrono::system_clock::to_time_t(now);
	std::string time_metadata_filename{};
	std::string cur_date_and_time{};
	{
		std::string cur_date(30, '\0');
		std::strftime(&cur_date[0], cur_date.size(), "%Y%m%d", std::localtime(&cur_time));
		cur_date_and_time = cur_date.substr(0, 8); 
		auto str_time = std::string(std::ctime(&cur_time)).substr(11, 8); // Cut date in format: 20230223
		auto cur_hours = str_time.substr(0, 2);
		auto cur_mins = str_time.substr(3, 2);
		auto cur_secs = str_time.substr(6, 2);
		time_metadata_filename = cur_hours + std::string("H_") + cur_mins + std::string("M_") + cur_secs + std::string("S");
		cur_date_and_time += std::string("_") + cur_hours + cur_mins + cur_secs;
	}

	nlohmann::json main_table{};
	main_table = 
	{
		{"units", "mm"},
		{"pos_source", 0.000},
		{"pos_optics", 123.456},
		{"pos_detector", 234.567},
		{"stage_1", 
			{
				{"title", "detector_x"}, 
				{"position", det_x_pos}
			}
		},
		{"stage_2", 
			{
				{"title", "detector_y"}, 
				{"position", det_y_pos}
			}
		},
		{"stage_3", 
			{
				{"title", "detector_z"}, 
				{"position", det_z_pos}
			}
		},
		{"stage_4", 
			{
				{"title", "optics_x"}, 
				{"position", opt_x_pos}
			}
		},
		{"stage_5", 
			{
				{"title", "optics_y"}, 
				{"position", opt_y_pos}
			}
		},
		{"stage_6", 
			{
				{"title", "optics_z"}, 
				{"position", opt_z_pos}
			}
		},
		{"stage_7", 
			{
				{"title", "aux_x"}, 
				{"position", aux_x_pos}
			}
		},
		{"stage_8", 
			{
				{"title", "aux_y"}, 
				{"position", aux_y_pos}
			}
		},
		{"stage_9", 
			{
				{"title", "aux_z"}, 
				{"position", aux_z_pos}
			}
		},

		{"measurement", 
			{
				{"stage", selected_axis}, 
				{"start", start_first_stage_value},
				{"step", step_first_stage_value},
				{"finish", finish_first_stage_value},
				{"exposure", 
					{
						{"units", "us"}, 
						{"time", exposure_time}, 
						{"gain", 1}
					}
				},
				{"date_time", cur_date_and_time}
			}
		},
		{"message", ""}
	};
	
	auto out_dir_with_filename = 
		m_OutDirTextCtrl->GetValue() + 
		wxString("\\metadata_") + 
		wxString(time_metadata_filename) + 
		wxString(".json");
	std::ofstream out_file(out_dir_with_filename.ToStdString());
	if (out_file.is_open())
	{
		out_file << main_table;
		out_file.close();
	}
}

auto cMain::FindSpotCenterCoordinates
(
	const cv::Mat& signal, 
	int* bestX, 
	int* bestY
) -> void
{
	auto findCenterFWHM = []
	(
		const cv::Mat& data1D, 
		const int maxI, 
		const double hMax, 
		int* left, 
		int* right
		) 
		{
			auto leftFWHM = -1, rightFWHM = -1;

			// Looking for the left FWHM value
			for (auto i = 0; i <= maxI; ++i) 
			{
				auto value = data1D.at<float>(i);
				if (leftFWHM == -1 && value >= hMax)
				{
					leftFWHM = i;
					break;
				}
			}

			// Looking for the right FWHM value
			for (auto i = data1D.total() - 1; i > maxI; --i) 
			{
				auto value = data1D.at<float>(i);
				if (leftFWHM != -1 && value >= hMax)
				{
					rightFWHM = i + 1;
					break;
				}
			}

			// No half-maximum crossing (flat or noisy profile): use the maximum itself
			if (leftFWHM == -1 || rightFWHM == -1)
			{
				leftFWHM = maxI;
				rightFWHM = maxI;
			}

			*left = leftFWHM;
			*right = rightFWHM;
		};

	// Rows
	{
		double minVal{}, maxVal{};
		cv::Point maxPoint{};
		// 1D array for row sums
		cv::Mat rowSums;
		cv::reduce(signal, rowSums, 1, cv::REDUCE_SUM, CV_32F); // Reduce along columns (dim=1)
		cv::minMaxLoc(rowSums, &minVal, &maxVal, nullptr, &maxPoint);

		auto halfMax = (maxVal - minVal) / 2.0 + minVal;
		auto threshold = (maxVal - minVal) * 0.1 + minVal;
		int maxIndex = maxPoint.y; // x is used for 1D row data

		auto leftFWHM = -1, rightFWHM = -1;

		findCenterFWHM
		(
			rowSums, 
			maxIndex, 
			halfMax, 
			&leftFWHM, 
			&rightFWHM
		);

		*bestY = (rightFWHM - leftFWHM) / 2 + leftFWHM;
	}

	// Columns
	{
		double minVal{}, maxVal{};
		cv::Point maxPoint{};
		// 1D array for column sums
		cv::Mat colSums;
		cv::reduce(signal, colSums, 0, cv::REDUCE_SUM, CV_32F); // Reduce along rows (dim=0)
		cv::minMaxLoc(colSums, &minVal, &maxVal, nullptr, &maxPoint);

		auto halfMax = (maxVal - minVal) / 2.0 + minVal;
		int maxIndex = maxPoint.x; // x is used for 1D row data

		auto leftFWHM = -1, rightFWHM = -1;

		findCenterFWHM
		(
			colSums, 
			maxIndex, 
			halfMax, 
			&leftFWHM, 
			&rightFWHM
		);

		*bestX = (rightFWHM - leftFWHM) / 2 + leftFWHM;
	}

}

auto cMain::CropDataIntoArray
(
	const cv::Mat& inData, 
	const int startX, 
	const int startY, 
	const int windowWidth, 
	unsigned short* const outData
) -> void
{
	for (auto y = startY; y < startY + windowWidth; ++y)
	{
		for (auto x = startX; x < startX + windowWidth; ++x)
		{
			outData[(y - startY) * windowWidth + (x - startX)] = inData.at<unsigned short>(y * inData.cols + x);
		}
	}
}

auto cMain::CropDataIntoArray
(
	unsigned short* const inData, 
	const int origDataWidth,
	const int startX, 
	const int startY, 
	const int windowWidth, 
	unsigned short* const outData
) -> void
{	
	for (auto y = startY; y < startY + windowWidth; ++y)
	{
		for (auto x = startX; x < startX + windowWidth; ++x)
		{
			outData[(y - startY) * windowWidth + (x - startX)] = inData[y * origDataWidth + x];
		}
	}

}

auto cMain::ApplyFFCOnData
(
	unsigned short* const inRawData, 
	unsigned short* const inBlackData, 
	unsigned short* const inWhiteData, 
	const int imgWidth
) -> void
{
	if (!inRawData || !inBlackData) return;
	if (imgWidth <= 0) return;

	const size_t N = static_cast<size_t>(imgWidth) * static_cast<size_t>(imgWidth);

	// Without a white image only the dark image is subtracted (the circle series)
	if (!inWhiteData)
	{
		for (size_t i = 0; i < N; ++i)
			inRawData[i] = inRawData[i] > inBlackData[i] ? static_cast<unsigned short>(inRawData[i] - inBlackData[i]) : 0;
		return;
	}
	const double meanDen = (m_ffMeanDenom > 0.0) ? m_ffMeanDenom : 1.0;

	auto worker = [&](size_t begin, size_t end) noexcept {
		for (size_t i = begin; i < end; ++i) {
			const int raw = static_cast<int>(inRawData[i]);
			const int black = static_cast<int>(inBlackData[i]);
			const int white = static_cast<int>(inWhiteData[i]);

			const int denom = white - black;      // flat − dark
			const int num = raw - black;       // signal − dark

			if (denom <= 0 || num <= 0) {
				inRawData[i] = 0;
				continue;
			}

			double v = (static_cast<double>(num) * meanDen) / static_cast<double>(denom);
			if (v < 0.0)      v = 0.0;
			if (v > 65535.0)  v = 65535.0;
			inRawData[i] = static_cast<unsigned short>(v + 0.5);
		}
		};

	// Single-thread for small buffers
	const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
	if (N < 65536 || hw == 1) { worker(0, N); return; }

	// Multi-thread for larger buffers
	const size_t chunk = (N + hw - 1) / hw;
	std::vector<std::thread> ts;
	ts.reserve(hw);
	for (unsigned t = 0; t < hw; ++t) {
		const size_t b = t * chunk;
		if (b >= N) break;
		const size_t e = std::min(N, b + chunk);
		ts.emplace_back(worker, b, e);
	}
	for (auto& th : ts) th.join();
}

auto cMain::RemoveBackgroundFromTheImage(wxString imagePath) -> void
{
	wxImage image;

	// Load the PNG image
	if (!image.LoadFile(imagePath, wxBITMAP_TYPE_PNG))
	{
		wxLogError("Failed to load image: %s", imagePath);
		return;
	}

	int minX = image.GetWidth();
	int minY = image.GetHeight();
	int maxX = 0;
	int maxY = 0;

	// Scan the image to find the non-white border
	for (int y = 0; y < image.GetHeight(); ++y)
	{
		for (int x = 0; x < image.GetWidth(); ++x)
		{
			auto red = image.GetRed(x, y);
			auto green = image.GetGreen(x, y);
			auto blue = image.GetBlue(x, y);

			// Check if the pixel is non-white (you can adjust the tolerance if necessary)
			if (red < 255 || green < 255 || blue < 255)
			{
				minX = std::min(minX, x);
				minY = std::min(minY, y);
				maxX = std::max(maxX, x);
				maxY = std::max(maxY, y);
			}
		}
	}

	// An all-white picture has nothing to crop to
	if (maxX < minX || maxY < minY) return;

	// Now, crop the image to remove the white border
	wxImage croppedImage = image.GetSubImage(wxRect(minX, minY, maxX - minX + 1, maxY - minY + 1));
	if (!croppedImage.SaveFile(imagePath, wxBITMAP_TYPE_PNG)) return;
}

auto cMain::Create2DImageInGrayscale(unsigned short* const inData, const int imgWidth) -> wxBitmap
{
	auto scaleFactor = 2500 / imgWidth;
	scaleFactor = scaleFactor < 1 ? 1 : scaleFactor;
	wxImage colormapImage(scaleFactor * imgWidth, scaleFactor * imgWidth);

	//auto outImageSize = wxSize(1.2 * colormapImage.GetWidth(), 1.2 * colormapImage.GetHeight());
	auto outImageSize = wxSize(colormapImage.GetWidth(), colormapImage.GetHeight());

	wxBitmap bitmap(outImageSize.GetWidth(), outImageSize.GetHeight());
	wxMemoryDC dc(bitmap);

	// Clear the bitmap
	dc.SetBackground(*wxWHITE_BRUSH);
	dc.Clear();

	{
		auto maxValue = *std::max_element(inData, inData + imgWidth * imgWidth);
		unsigned short current_value{};
		unsigned char red{}, green{}, blue{};
		unsigned long long position_in_data_pointer{};

		for (auto y{ 0 }; y < colormapImage.GetHeight(); y += scaleFactor)
		{
			for (auto x{ 0 }; x < colormapImage.GetWidth(); x += scaleFactor)
			{
				current_value = inData[position_in_data_pointer];
				red = static_cast<unsigned char>((maxValue - current_value) * UCHAR_MAX / maxValue);
				//colormapImage.SetRGB(x, y, red, red, red);
				//m_CamPreview->CalculateMatlabJetColormapPixelRGB12bit(current_value, red, green, blue);
				for (auto yInside{ y }; yInside < y + scaleFactor; ++yInside)
				{
					for (auto xInside{ x }; xInside < x + scaleFactor; ++xInside)
					{
						colormapImage.SetRGB(xInside, yInside, red, red, red);
					}
				}
				++position_in_data_pointer;
			}
		}
	}
	wxBitmap imageBitmap(colormapImage);
	//wxBitmap imageBitmap(colormapImage.Scale(imgWidth * 4, imgWidth * 4, wxIMAGE_QUALITY_HIGH));
	dc.DrawBitmap
	(
		imageBitmap, 
		(outImageSize.GetWidth() - colormapImage.GetWidth()) / 2, 
		(outImageSize.GetHeight() - colormapImage.GetHeight()) / 2,
		true
	);

	dc.SelectObject(wxNullBitmap);
	return bitmap;
}

auto cMain::GeneratePDFReportUsingLatex
(
	wxString folderContainingTEXFile,
	wxString folderWithData,
	wxString pdfFileName,
	const MainFrameVariables::ImagesFilePaths& imageFilePaths,
	const GenerateReportVariables::ReportParameters& reportParameters,
	const wxString timeStamp
) -> wxString
{
	using ReportUtils::EscapeLatex;

	// Read the template
	const auto templatePath = wxFileName(folderContainingTEXFile, "ReportTemplate.tex").GetFullPath();
	wxString tex{};
	{
		wxFile in{};
		if (!wxFileExists(templatePath) || !in.Open(templatePath) || !in.ReadAll(&tex, wxConvUTF8) || tex.IsEmpty())
		{
			ShowReportError("The report template could not be read:\n" + templatePath);
			return "";
		}
	}

	// Pictures from elsewhere are copied into the working folder under plain names,
	// so LaTeX never sees the user's paths (spaces, '#', '%', accented letters...)
	auto bringIn = [&](const wxString& source, const wxString& targetName, wxString& texName) -> bool
		{
			wxFileName target(folderWithData, targetName);
			target.SetExt(wxFileName(source).GetExt().Lower());
			if (!wxFileExists(source) || !wxCopyFile(source, target.GetFullPath(), true))
			{
				ShowReportError("This picture could not be copied into the report:\n" + source);
				return false;
			}
			texName = target.GetFullName();
			return true;
		};

	// Generated pictures are already in the working folder (the LaTeX working directory)
	auto local = [](const wxString& path) { return wxFileName(path).GetFullName(); };

	auto replace = [&tex](const wxString& key, const wxString& value)
		{
			tex.Replace("{#" + key + "}", value);
		};

	auto insertAfterMarker = [&tex](const wxString& marker, const wxArrayString& blocks) -> bool
		{
			const auto markerPos = tex.find(marker);
			if (markerPos == wxString::npos) return false;
			auto lineEnd = tex.find('\n', markerPos);
			lineEnd = lineEnd == wxString::npos ? tex.length() : lineEnd + 1;

			wxString text{};
			for (const auto& block : blocks) text << block << "\n";
			tex.insert(lineEnd, text);
			return true;
		};

	// Text typed by the user
	replace("ReportName", EscapeLatex(reportParameters.reportName));
	replace("Customer", EscapeLatex(reportParameters.customer));
	replace("Author", EscapeLatex(reportParameters.author));
	replace("SerialNumber", EscapeLatex(reportParameters.serialNumber));
	replace("OpticsProductNumber", EscapeLatex(reportParameters.opticsProductNumber));
	replace("OpticsType", EscapeLatex(reportParameters.opticsType));

	// Numbers
	replace("Focus", CameraPreviewVariables::CreateStringWithPrecision(reportParameters.focus, m_DecimalDigits));
	replace("Step", CameraPreviewVariables::CreateStringWithPrecision(reportParameters.step, m_DecimalDigits));
	replace("FocusExposure", wxString::Format(wxT("%i"), reportParameters.focusExposure));
	replace("CircleExposure", wxString::Format(wxT("%i"), reportParameters.circleExposure));

	// Pictures
	wxString texName{};
	if (!bringIn(imageFilePaths.logoPath, "logo", texName)) return "";
	replace("LogoImage", texName);
	if (!bringIn(imageFilePaths.opticsScheme, "optics_scheme", texName)) return "";
	replace("OpticsScheme", texName);

	replace("FWHMDiagram", local(imageFilePaths.fwhmPath));
	replace("GainDiagram", local(imageFilePaths.gainPath));

	// Focus images, three per row and the best one ending its row
	{
		wxArrayString texBlocks;
		int generateBlockCalls{};
		for (size_t i{}; i < imageFilePaths.optimalPositionArray.GetCount(); ++i)
		{
			const auto position = reportParameters.optimalPositionsArray[i];
			const auto isBest = position == reportParameters.focus;
			const auto outSign = isBest ? wxString("= ") : (position > 0.0 ? wxString("+") : wxString(""));

			texBlocks.Add(GenerateLatexSmallImageBlock
			(
				local(imageFilePaths.optimalPositionArray[i]),
				outSign + FormatNumber(position),
				isBest || generateBlockCalls == 2
			));

			generateBlockCalls = generateBlockCalls == 2 || isBest ? 0 : generateBlockCalls + 1;
		}
		if (!insertAfterMarker("% BEGIN_FOCUSIMAGES", texBlocks))
		{
			ShowReportError("The report template has no \"% BEGIN_FOCUSIMAGES\" marker:\n" + templatePath);
			return "";
		}
	}

	// Best position
	replace("Best2DImage", local(imageFilePaths.best2DImage));
	replace("Best3DImage", local(imageFilePaths.best3DImage));
	replace("BestHorizontalProfile", local(imageFilePaths.bestHorizontalProfile));
	replace("BestVerticalProfile", local(imageFilePaths.bestVerticalProfile));
	replace("BestGreyscaleImage", local(imageFilePaths.bestGreyscaleImage));

	// Circle positions
	for (size_t i{}; i < imageFilePaths.circleArray.GetCount(); ++i)
		replace(wxString::Format(wxT("CirclePosition%zu"), i + 1), local(imageFilePaths.circleArray[i]));

	// X-Ray images (optional)
	if (!imageFilePaths.xRayArray.IsEmpty())
	{
		wxArrayString texBlocks;
		texBlocks.Add("\\newpage\n\\section{X-Ray Test}");

		for (size_t i{}; i < imageFilePaths.xRayArray.GetCount(); ++i)
		{
			if (!bringIn(imageFilePaths.xRayArray[i], wxString::Format("xray_%zu", i + 1), texName)) return "";
			const auto caption = i < reportParameters.xRayImagesCaption.GetCount() ? reportParameters.xRayImagesCaption[i] : wxString();
			texBlocks.Add(GenerateLatexBigImageBlock(texName, EscapeLatex(caption)));
		}

		if (!insertAfterMarker("% BEGIN_XRAYIMAGES", texBlocks))
		{
			ShowReportError("The report template has no \"% BEGIN_XRAYIMAGES\" marker:\n" + templatePath);
			return "";
		}
	}

	// Every placeholder must have a value, otherwise LaTeX fails with a confusing message
	{
		const auto start = tex.find("{#");
		if (start != wxString::npos)
		{
			const auto end = tex.find('}', start);
			ShowReportError
			(
				"The report template contains a placeholder MMCam does not fill: " +
				tex.Mid(start, end == wxString::npos ? 20 : end - start + 1) + "\n" + templatePath
			);
			return "";
		}
	}

	// Write the LaTeX file (UTF-8, so accented letters in names work)
	const auto texPath = wxFileName(folderWithData, "Report_" + timeStamp + ".tex").GetFullPath();
	{
		wxFile out{};
		if (!out.Create(texPath, true) || !out.Write(tex, wxConvUTF8))
		{
			ShowReportError("The LaTeX file could not be written:\n" + texPath);
			return "";
		}
	}

	if (!ExecuteLatex(texPath))
		return "";

	wxFileName builtPdf(texPath);
	builtPdf.SetExt("pdf");

	// Move the PDF to the name the user chose
	bool moved{};
	{
		wxLogNull noLog;
		if (wxFileExists(pdfFileName)) wxRemoveFile(pdfFileName);
		moved = wxRenameFile(builtPdf.GetFullPath(), pdfFileName, true);
	}

	if (!moved)
	{
		ShowReportError
		(
			"The report was created, but it could not be saved as:\n" + pdfFileName +
			"\n\nIs that file open in a PDF viewer? The report is kept here:\n" + builtPdf.GetFullPath()
		);
		return "";
	}

	return pdfFileName;
}

auto cMain::RemoveAllUnnecessaryFilesFromFolder(const wxString& folder, wxArrayString removeExtensions) -> void
{
	if (!wxDir::Exists(folder)) {
		wxLogError("Folder does not exist: %s", folder);
		return;
	}

	wxDir dir(folder);
	if (!dir.IsOpened()) {
		wxLogError("Failed to open directory: %s", folder);
		return;
	}

	wxString filename;
	bool cont = dir.GetFirst(&filename, wxEmptyString, wxDIR_FILES);

	while (cont) 
	{
		wxFileName filePath(folder, filename);
		wxString ext = filePath.GetExt().Lower();

		if (removeExtensions.Index(ext, /*caseSensitive=*/false) != wxNOT_FOUND) 
		{
			if (!wxRemoveFile(filePath.GetFullPath())) 
			{
				wxLogError("Failed to delete: %s", filePath.GetFullPath());
			}
		}

		cont = dir.GetNext(&filename);
	}
}

bool cMain::Cancelled()
{
	wxCriticalSectionLocker lock(m_CSCancelled);
	return m_Cancelled;
}

void cMain::OnValueDisplayingCheck(wxCommandEvent& evt)
{
	auto id = MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING;
	auto isChecked = m_MenuBar->menu_tools->IsChecked(id);

	m_IsValueDisplayingChecked = isChecked;

	m_Config->display_pixel_value = m_IsValueDisplayingChecked;
	RewriteInitializationFile();

	m_CamPreview->SetValueDisplayingActive(m_IsValueDisplayingChecked);

	Refresh();
}

auto cMain::OnImageStatisticsDisplayingCheck(wxCommandEvent& evt) -> void
{
	auto id = MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS;
	auto isChecked = m_MenuBar->menu_tools->IsChecked(id);

	m_IsImageStatisticsDisplayingChecked = isChecked;

	m_Config->display_image_stats = m_IsImageStatisticsDisplayingChecked;
	RewriteInitializationFile();

	m_CamPreview->SetImageStatisticsDisplayingActive(m_IsImageStatisticsDisplayingChecked);

	Refresh();
}

auto cMain::OnLiveViewFPSCheck(wxCommandEvent& evt) -> void
{
	auto id = MainFrameVariables::ID::MENUBAR_TOOLS_FPS;
	auto isChecked = m_MenuBar->menu_tools->IsChecked(id);

	m_IsLiveViewFPSChecked = isChecked;

	m_Config->display_live_view_fps = m_IsLiveViewFPSChecked;
	RewriteInitializationFile();

	m_CamPreview->ActivateFPSDisplaying(m_IsLiveViewFPSChecked);

	Refresh();
}

void cMain::OnTemperatureUpdate(wxThreadEvent& evt)
{
	const auto td = evt.GetPayload<MainFrameVariables::TelemetryData>();

	// special case: camera got disconnected, stop polling & disable UI
	if (td.power_utilization_pct == -999)
	{
		if (m_CameraTelemetryPanel)
			m_CameraTelemetryPanel->ClearTelemetry();

		HandleCameraDisconnected();
		return;
	}

	if (m_CameraTelemetryPanel)
	{
		m_CameraTelemetryPanel->AddTelemetrySample
		(
			td.temperature_degC,
			td.power_utilization_pct
		);
	}

	if (!m_CurrentCameraSettingsPropertyGrid || !m_PropertiesNames) return;

	auto* pg = m_CurrentCameraSettingsPropertyGrid;

	if (auto* p = pg->GetProperty(m_PropertiesNames->temperature); p)
		p->SetValue(CameraPreviewVariables::CreateStringWithPrecision(td.temperature_degC, 1));

	if (auto* p = pg->GetProperty(m_PropertiesNames->voltage); p)
		p->SetValue(td.supply_voltage_V);

	if (auto* p = pg->GetProperty(m_PropertiesNames->power_utilization); p)
		p->SetValue(td.power_utilization_pct);

	// If we're cooling, check if we've reached target within tolerance
	if (m_IsCoolingDown)
	{
		const bool reached = std::fabs(td.temperature_degC - m_TargetSensorTempDegC) <= m_TempReachedToleranceDegC;

		// Consider "reached" when current <= target + tol (most sensors overshoot slightly, tweak logic if heating)
		if (reached)
		{
			m_IsCoolingDown = false;

			// End busy cursor + re-enable UI
			if (wxIsBusy()) wxEndBusyCursor();
			m_CameraTabControls->EnableAllControls();
			SetStatusText(wxString::Format("Temperature stable at %.1f [degC].", td.temperature_degC));
			m_CurrentCameraSettingsPropertyGrid->SetPropertyBackgroundColour(m_PropertiesNames->temperature, m_DefaultCellColor);
		}
		else
		{
			// still cooling – optional UI pulse/update text here
			 SetStatusText(wxString::Format("Cooling: %.1f -> %.1f [degC]", td.temperature_degC, m_TargetSensorTempDegC));
		}
	}
}

void cMain::UpdateAllAxisGlobalPositions()
{
	/* Detectors */
	m_Detector[0].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_X), m_DecimalDigits));
	m_Detector[1].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_Y), m_DecimalDigits));
	m_Detector[2].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::DETECTOR_Z), m_DecimalDigits));

	/* Optics */
	m_Optics[0].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_X), m_DecimalDigits));
	m_Optics[1].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_Y), m_DecimalDigits));
	m_Optics[2].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::OPTICS_Z), m_DecimalDigits));

	/* Aux */
	m_Aux[0].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_X), m_DecimalDigits));
	m_Aux[1].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_Y), m_DecimalDigits));
	m_Aux[2].absolute_text_ctrl->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(m_Settings->GetActualMotorPosition(SettingsVariables::AUX_Z), m_DecimalDigits));
}

void cMain::ExposureValueChanged(wxCommandEvent& evt)
{
	if (m_IsSynchronizingExposureControls)
		return;

	int exposure_ms{ 1 };

	if (m_CameraTabControls && m_CameraTabControls->camExposure)
		m_CameraTabControls->camExposure->GetValue().ToInt(&exposure_ms);

	exposure_ms = std::clamp(exposure_ms, 1, 1'000'000);

	SynchronizeExposureControlsFromCameraExposure();

	if (m_Config)
	{
		m_Config->default_exposure_ms = exposure_ms;
		m_Config->spectroscopy_small_exposure_ms = static_cast<double>(exposure_ms);
		RewriteInitializationFile();
	}

	if
		(
			!m_CameraTabControls ||
			!m_CameraTabControls->startStopLiveCapturingTglBtn ||
			!m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue()
			)
	{
		return;
	}

	// Stop acquisition.
	m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);

	wxCommandEvent artStartStopLiveCapturingPressed
	(
		wxEVT_TOGGLEBUTTON,
		MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN
	);

	ProcessEvent(artStartStopLiveCapturingPressed);

	// Start acquisition.
	m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
	ProcessEvent(artStartStopLiveCapturingPressed);
}

auto cMain::OnSensorTemperatureChanged(wxCommandEvent& evt) -> void
{
	//wxBusyCursor busy;

	double desiredDegC{};
	if (!m_CameraTabControls->camSensorTemperature->GetValue().ToDouble(&desiredDegC))
		return;

	// 1) Tell the camera about the new target (whatever your API is)
	// Example: m_CameraControl->SetSensorTargetTemperature(desiredDegC);
	// Or if you only have "CoolDownTheCamera()" you can pass/remember target here.
	CoolDownTheCamera();

	m_TargetSensorTempDegC = desiredDegC;
	m_IsCoolingDown = true;

	// 3) UI feedback but NON-BLOCKING
	//wxBeginBusyCursor();                  // stays until wxEndBusyCursor() is called later
	//wxWindowDisabler disabler(this);      // optional: temporarily disable clicks
	//m_CameraTabControls->EnableAllControls(); // keep Live toggle if you want

	// If you have a status bar/progress text:
	SetStatusText(wxString::Format("Cooling to %.1f °C…", desiredDegC));

	m_Config->default_cooled_sensor_temperature_degC = m_TargetSensorTempDegC;
	RewriteInitializationFile();
	//m_Settings->SetTemperature(temperature);

}

auto cMain::OnCameraNotebookPageChanged(wxBookCtrlEvent& evt) -> void
{
	auto pageNum = m_CameraControlNotebook->GetSelection();

	if (pageNum != 1) return;

	if (!m_CameraControl || !m_CameraControl->IsConnected()) return;

	auto currentTemperature = m_CameraControl->GetSensorTemperature();

	auto tempString = CameraPreviewVariables::CreateStringWithPrecision(currentTemperature, 1);
	m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->temperature, tempString);
}

auto cMain::OnBinningChoice(wxCommandEvent& evt) -> void
{
	int binning{ 1 };
	m_CameraTabControls->camBinning->GetString(m_CameraTabControls->camBinning->GetCurrentSelection()).ToInt(&binning);

	m_Config->default_binning = binning;
	RewriteInitializationFile();

	if (m_CameraControl)
		m_OutputImageSize = wxSize(m_RequestedRoi0.GetWidth() / binning, m_RequestedRoi0.GetHeight() / binning);
}

auto cMain::OnColormapComboBox(wxCommandEvent& evt) -> void
{
	auto colormap = m_ImageColormapComboBox->stylish_combo_box->GetSelection();

	m_CamPreview->SetImageColormapMode
	(
		static_cast<CameraPreviewVariables::Colormaps>(colormap)
	);

	m_Config->default_colormap = colormap;
	RewriteInitializationFile();
	//m_Settings->SetColormap(colormap);

	if (!m_CamPreview->IsImageSet()) return;

	//if (!m_CameraParametersControls->startCapturing->GetValue())

	wxCommandEvent artEvt(wxEVT_TEXT, MainFrameVariables::ID::HISTOGRAM_LEFT_BORDER_TXT_CTRL);
	ProcessEvent(artEvt);
}

auto cMain::OnCentricalModeROICheckBox(wxCommandEvent& evt) -> void
{
	if (!m_CameraControl || !m_CameraControl->IsConnected()) return;

	auto isCentricalModeOn = m_CameraROIToolsControls->centricalMode->GetValue();

	m_CameraROIToolsControls->EnableStartPositionControls(!isCentricalModeOn);

	wxCommandEvent event(wxEVT_TEXT, MainFrameVariables::ID::RIGHT_CAM_ROI_WIDTH_TXT_CTRL);
	ProcessEvent(event);
}

auto cMain::OnROITxtCtrls(wxCommandEvent& evt) -> void
{
	if (!m_CameraROIToolsControls) return;
	if (!m_CameraControl || !m_CameraControl->IsConnected()) return;

	const auto sensorWidth = static_cast<int>(m_CameraControl->GetWidth());
	const auto sensorHeight = static_cast<int>(m_CameraControl->GetHeight());

	auto width = 0;
	{
		m_CameraROIToolsControls->width_px->GetValue().ToInt(&width);

		width = std::max(1, width); // also rejects negative input

		width = width > sensorWidth ? sensorWidth : width;
	}

	auto height = 0;
	{
		m_CameraROIToolsControls->height_px->GetValue().ToInt(&height);

		height = std::max(1, height);

		height = height > sensorHeight ? sensorHeight : height;
	}

	auto isCentricalModeOn = m_CameraROIToolsControls->centricalMode->GetValue();

	auto centricalStartX = 0, centricalStartY = 0;

	if (isCentricalModeOn)
	{
		/* Width */
		centricalStartX = (sensorWidth - width) / 2;
		centricalStartX += 1; // Because humans count starting from 1

		/* Height */
		centricalStartY = (sensorHeight - height) / 2;
		centricalStartY += 1; // Because humans count starting from 1

	}
	else
	{
		m_CameraROIToolsControls->startX_px->GetValue().ToInt(&centricalStartX);
		centricalStartX = std::max(1, centricalStartX);
		centricalStartX = centricalStartX > sensorWidth - 1 ? sensorWidth : centricalStartX;

		m_CameraROIToolsControls->startY_px->GetValue().ToInt(&centricalStartY);
		centricalStartY = std::max(1, centricalStartY);
		centricalStartY = centricalStartY > sensorHeight - 1 ? sensorHeight : centricalStartY;

		width = centricalStartX - 1 + width > sensorWidth ? sensorWidth - centricalStartX + 1 : width;
		height = centricalStartY - 1 + height > sensorHeight ? sensorHeight - centricalStartY + 1 : height;
	}

	/* Updating the UI */
	{
		m_CameraROIToolsControls->startX_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(centricalStartX, 0));
		m_CameraROIToolsControls->startY_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(centricalStartY, 0));
		m_CameraROIToolsControls->width_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(width, 0));
		m_CameraROIToolsControls->height_px->ChangeValue(CameraPreviewVariables::CreateStringWithPrecision(height, 0));
	}

	// Normalizing the start
	{
		--centricalStartX;
		--centricalStartY;
	}

	LOG2I("X: ", centricalStartX, " Y: ", centricalStartY);

	// Updating the ROI inside the Preview Panel
	m_RequestedRoi0 = wxRect
	(
		centricalStartX, 
		centricalStartY, 
		width, 
		height
	);

	m_RoiActive = (m_RequestedRoi0.GetWidth() < sensorWidth) || (m_RequestedRoi0.GetHeight() < sensorHeight);

	if (m_CameraControl) m_CameraControl->SetHardwareROI
	(
		m_RequestedRoi0.GetLeft(), 
		m_RequestedRoi0.GetTop(), 
		m_RequestedRoi0.GetWidth(), 
		m_RequestedRoi0.GetHeight()
	);

	if (m_CamPreview) m_CamPreview->SetROI(m_RequestedRoi0);

	const auto actualROI = m_CameraControl->GetHardwareROI();
	const auto actualROIRect = wxRect(actualROI.startX, actualROI.startY, actualROI.width, actualROI.height);

	m_UseHardwareRoi = m_RoiActive && (actualROIRect == m_RequestedRoi0);
}

auto cMain::OnRefreshROISettingsBtn(wxCommandEvent& evt) -> void
{
	if (!m_CameraControl || !m_CameraControl->IsConnected()) return;

	auto start_px = CameraPreviewVariables::CreateStringWithPrecision(1, 0);
	m_CameraROIToolsControls->startX_px->SetValue(start_px);
	m_CameraROIToolsControls->startY_px->SetValue(start_px);

	auto width_px = CameraPreviewVariables::CreateStringWithPrecision((int)m_CameraControl->GetWidth(), 0);
	m_CameraROIToolsControls->width_px->SetValue(width_px);

	auto height_px = CameraPreviewVariables::CreateStringWithPrecision((int)m_CameraControl->GetHeight(), 0);
	m_CameraROIToolsControls->height_px->SetValue(height_px);
}

auto cMain::OnBackgroundSubtractionCheckBox(wxCommandEvent& evt) -> void
{
	if (!m_BackgroundSubtractionData)
	{
		wxCommandEvent evt(wxEVT_BUTTON, MainFrameVariables::ID::RIGHT_TOOLS_BACKGROUND_SUBTRACTION_LOAD_FILE_BTN);
		ProcessEvent(evt);

		if (!m_BackgroundSubtractionData) return;
	}
}

auto cMain::OnBackgroundSubtractionLoadFileBtn(wxCommandEvent& evt) -> void
{
	const auto fail = [&](const wxString& msg)
		{
			wxMessageBox(msg, "Background Subtraction Load Error", wxICON_ERROR);
			m_BackgroundSubtractionCheckBox->SetValue(false);
		};

	constexpr auto sizeError = []() {
		wxMessageBox("Selected image size is not equal to the initialized camera sensor size.",
			"Incompatible image size", wxICON_ERROR);
		};

	// Reset UI + old buffers
	m_BackgroundSubtractionFileNameTxtCtrl->SetValue("No file selected");
	m_BackgroundSubtractionFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

	m_BackgroundSubtractionData.reset();   // legacy buffer, no longer used
	m_BinnedBgSS.reset();                  // legacy single-shot cache
	m_BgSizeSS = {};
	m_BgBinningSS = 0;
	m_BgModeSS = MainFrameVariables::BinningModes::BINNING_AVERAGE;

	// Clear OpenCV background mats so they rebuild on next frame
	m_bgMat.release();
	m_bgBinnedMat.release();

	std::string filePath;

#ifdef _DEBUG
	filePath = std::format(".\\src\\dbg_fld\\black_{}x{}.tif", m_OutputImageSize.GetWidth(), m_OutputImageSize.GetHeight());
#else
	wxFileDialog dlg
	(
		this, 
		"Open TIF File", 
		wxEmptyString, 
		wxEmptyString,
		"TIF Files (*.tif)|*.tif", 
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);

	if (dlg.ShowModal() != wxID_OK)
	{
		m_BackgroundSubtractionCheckBox->SetValue(false);
		return;
	}
	filePath = std::string(dlg.GetPath().mbc_str());
#endif

	wxBusyCursor busy;

	wxFileName fn(filePath);
	if (!wxFileExists(fn.GetFullPath())) { fail("File not found."); return; }

	cv::Mat img = cv::imread(filePath, cv::IMREAD_UNCHANGED);
	if (img.empty()) { fail("Failed to read the image."); return; }

	// Force single-channel 16-bit
	if (img.channels() == 3 || img.channels() == 4) {
		cv::cvtColor(img, img, cv::COLOR_BGR2GRAY);
	}
	if (img.type() != CV_16U) {
		// Scale common types into 16U range
		if (img.type() == CV_8U)      img.convertTo(img, CV_16U, 257.0);     // 255->65535
		else if (img.type() == CV_32F) img.convertTo(img, CV_16U, 1.0);       // assume already in range
		else if (img.type() == CV_32S) img.convertTo(img, CV_16U, 1.0);
		else                           img.convertTo(img, CV_16U);
	}

	// Check exact sensor size
	wxAny v = m_CurrentCameraSettingsPropertyGrid->GetPropertyValue(m_PropertiesNames->sensor_width_px);
	int sensorW = v.As<int>();
	v = m_CurrentCameraSettingsPropertyGrid->GetPropertyValue(m_PropertiesNames->sensor_height_px);
	int sensorH = v.As<int>();

	if (img.cols != sensorW || img.rows != sensorH) {
		sizeError();
		m_BackgroundSubtractionCheckBox->SetValue(false);
		return;
	}

	// Store full-resolution background
	m_bgMat = img.clone();     // CV_16UC1
	m_bgBinnedMat.release();   // force rebuild for current binning next frame

	// Update UI
	m_BackgroundSubtractionFileNameTxtCtrl->SetValue(fn.GetFullName());
	m_BackgroundSubtractionFileNameTxtCtrl->SetForegroundColour(m_CorrectFilePathColor);
}

auto cMain::OnMedianBlueCheckBox(wxCommandEvent& evt) -> void
{
	m_Config->median_blur_on = evt.IsChecked();
	RewriteInitializationFile();
}

auto cMain::OnGenerateReportBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	if (m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue())
	{
		// Stop acquisition
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(!m_CameraTabControls->startStopLiveCapturingTglBtn->GetValue());
		wxCommandEvent artStartStopLiveCapturingPressed(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
		ProcessEvent(artStartStopLiveCapturingPressed);
	}

	if (m_StartStopMeasurementTglBtn->GetValue())
	{
		// Stop acquisition
		m_StartStopMeasurementTglBtn->SetValue(!m_StartStopMeasurementTglBtn->GetValue());
		wxCommandEvent artStartStopMeasurementPressed(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT);
		ProcessEvent(artStartStopMeasurementPressed);
	}

	const wxString reportGeneratorPath = wxFileName(wxGetCwd(), wxEmptyString).GetPathWithSep() + "src\\ReportGenerator";
	if (!wxFileExists(wxFileName(reportGeneratorPath, "ReportTemplate.tex").GetFullPath()))
	{
		ShowReportError
		(
			"The report generator files were not found in:\n" + reportGeneratorPath +
			"\n\nPlease reinstall MMCam."
		);
		return;
	}

	auto inputParameters = GenerateReportVariables::InputParameters();
	inputParameters.pixelSizeUM = m_Settings->GetPixelSizeUM();
	inputParameters.widthROIMM = m_Config->crop_size_mm;
	inputParameters.widthCircleROIMM = m_Config->crop_size_circle_mm;
	inputParameters.xRayImagesDefaultCaption = m_Settings->GetXRayImagesDefaultCaption();
	auto uploadReportFolder = m_Settings->GetUploadReportFolder();

	if (inputParameters.pixelSizeUM <= 0.0)
	{
		ShowReportError
		(
			"The pixel size of the selected work station is not set (pixel_size_um must be > 0).\n"
			"Please fix the work station file before generating a report."
		);
		return;
	}

	const auto cropWindowSize = static_cast<int>(std::ceil(inputParameters.widthROIMM / (inputParameters.pixelSizeUM / 1000.0)));
	const auto cropCircleWindowSize = static_cast<int>(std::ceil(inputParameters.widthCircleROIMM / (inputParameters.pixelSizeUM / 1000.0)));
	constexpr int minimumCropWindowSize = 8;

	if (cropWindowSize < minimumCropWindowSize || cropCircleWindowSize < minimumCropWindowSize)
	{
		ShowReportError
		(
			wxString::Format
			(
				"The report crop sizes are too small: %.3f mm (%d px) and %.3f mm (%d px) for the circles.\n"
				"Please set larger crop sizes in the settings.",
				inputParameters.widthROIMM, cropWindowSize, inputParameters.widthCircleROIMM, cropCircleWindowSize
			)
		);
		return;
	}

	cGenerateReportDialog dialog
	(
		this,
		inputParameters
	);

	if (dialog.ShowModal() != wxID_OK) return;

	auto reportParameters = dialog.GetReportParameters();

	wxString outDirName{}, outDirWithFileName{};

#ifdef _DEBUG
	outDirName = wxString("D:\\Projects\\RIGAKU\\MMCam\\MMCam\\src\\dbg_fld");
	outDirWithFileName = wxFileName(outDirName, "Test.pdf").GetFullPath();
#else
	{
		// Suggest "<product number>_<serial number>_<date>.pdf"
		wxString defaultName = reportParameters.opticsProductNumber.Strip(wxString::both);
		const auto serial = reportParameters.serialNumber.Strip(wxString::both);
		if (!serial.IsEmpty()) defaultName << (defaultName.IsEmpty() ? "" : "_") << serial;
		defaultName << (defaultName.IsEmpty() ? "Report_" : "_") << wxDateTime::Now().Format("%Y-%m-%d");
		for (const auto ch : wxFileName::GetForbiddenChars())
			defaultName.Replace(wxString(ch), "_");

		wxFileDialog save_dialog
		(
			this,
			"Save the report as",
			wxEmptyString,
			defaultName + ".pdf",
			"PDF files (*.pdf)|*.pdf",
			wxFD_SAVE | wxFD_OVERWRITE_PROMPT
		);

		if (save_dialog.ShowModal() == wxID_CANCEL)
			return;

		outDirWithFileName = save_dialog.GetPath();
		if (!outDirWithFileName.Lower().EndsWith(".pdf")) outDirWithFileName += ".pdf";
		outDirName = wxFileName(outDirWithFileName).GetPath();
	}
#endif // _DEBUG

	// A PDF that is open in a viewer cannot be replaced: say so now, not after the whole run
	if (wxFileExists(outDirWithFileName))
	{
		wxFile probe{};
		bool isLocked{};
		{
			wxLogNull noLog;
			isLocked = !probe.Open(outDirWithFileName, wxFile::read_write);
		}
		if (isLocked)
		{
			ShowReportError
			(
				"The file cannot be replaced, probably because it is open in a PDF viewer:\n" + outDirWithFileName +
				"\n\nClose it, or choose another file name, and try again."
			);
			return;
		}
	}

	// Working folder for the plots and the LaTeX file, next to the PDF
	const wxString timestamp = wxDateTime::Now().Format(wxT("%d_%m_%Y_%H_%M_%S"));
	const wxString tempFolderPath = wxFileName(outDirName, wxEmptyString).GetPathWithSep() + "ReportGeneration_" + timestamp + "\\";

	if (!wxFileName::Mkdir(tempFolderPath, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL))
	{
		ShowReportError("The working folder could not be created:\n" + tempFolderPath + "\n\nPlease choose a folder you can write to.");
		return;
	}

	// The working folder is removed unless the report was built (or LaTeX failed, then its log is useful)
	struct WorkingFolderGuard
	{
		wxString path{};
		bool keep{};
		~WorkingFolderGuard()
		{
			if (keep || path.IsEmpty()) return;
			wxLogNull noLog;
			wxFileName::Rmdir(path, wxPATH_RMDIR_RECURSIVE);
		}
	} workingFolder{ tempFolderPath };

	wxProgressDialog progress
	(
		"Generate Report",
		"Checking the report tools...",
		100,
		this,
		wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_CAN_ABORT | wxPD_ELAPSED_TIME
	);
	progress.SetMinSize(FromDIP(wxSize(460, -1)));
	progress.Fit();

	// false when the user pressed Cancel
	auto step = [&progress](int percent, const wxString& message) -> bool
		{
			return progress.Update(std::clamp(percent, 0, 99), message);
		};

	const auto imagesForCalculationPath = dialog.GetImagesForCalculationPaths();
	const auto circleImagesForCalculationPath = dialog.GetCircleImagesForCalculationPaths();
	const auto imagesCount = static_cast<int>(imagesForCalculationPath.GetCount());
	const auto circleImagesCount = static_cast<int>(circleImagesForCalculationPath.GetCount());

	try
	{
		/* ------------------------------ Tools ------------------------------ */
		if (!step(1, "Checking Python...")) return;
		if (!EnsureReportPythonEnvironment(reportGeneratorPath, progress)) return;

		if (!step(4, "Checking LaTeX...")) return;
		if (!IsLatexAvailable())
		{
			ShowReportError
			(
				"LaTeX (pdflatex) was not found.\n\n"
				"Please install MiKTeX (https://miktex.org) and make sure pdflatex is on the PATH, then try again."
			);
			return;
		}

		/* ------------------------- Reference images ------------------------ */
		if (!step(5, "Loading the reference images...")) return;

		auto loadReference = [&](const wxString& path, const wxString& name, cv::Mat& image) -> bool
			{
				image = ReportUtils::ReadImage(path, cv::IMREAD_UNCHANGED);
				if (image.empty() || image.type() != CV_16UC1)
				{
					ShowReportError("The " + name + " could not be read as a 16-bit greyscale image:\n" + path);
					return false;
				}
				return true;
			};

		cv::Mat originalWhiteImage{}, originalBlackImage{}, circleBlackImage{};
		if (!loadReference(dialog.GetOriginalWhiteImagePath(), "original white image", originalWhiteImage)) return;
		if (!loadReference(dialog.GetOriginalBlackImagePath(), "original black image", originalBlackImage)) return;
		if (!loadReference(dialog.GetCircleBlackImagePath(), "circle black image", circleBlackImage)) return;

		if (originalWhiteImage.size() != originalBlackImage.size())
		{
			ShowReportError("The original black and white images have different sizes.");
			return;
		}

		auto checkCropFits = [&](int window, double windowMM, const cv::Mat& image, const wxString& what) -> bool
			{
				if (window <= image.cols && window <= image.rows) return true;
				ShowReportError
				(
					wxString::Format
					(
						"The %s crop size (%.3f mm = %d px) is larger than the images (%d x %d px).\n"
						"Please reduce it in the settings.",
						what, windowMM, window, image.cols, image.rows
					)
				);
				return false;
			};
		if (!checkCropFits(cropWindowSize, inputParameters.widthROIMM, originalBlackImage, "focus")) return;
		if (!checkCropFits(cropCircleWindowSize, inputParameters.widthCircleROIMM, circleBlackImage, "circle")) return;

		if (imagesCount < 1 || circleImagesCount < 1)
		{
			ShowReportError("No measurement images were selected.");
			return;
		}

		// Crop window around the spot centre, kept inside the image
		auto cropStart = [](int centre, int window, int imageSize) -> int
			{
				return std::clamp(centre - window / 2, 0, std::max(0, imageSize - window));
			};

		MainFrameVariables::ImagesFilePaths imageFilePaths{};
		imageFilePaths.logoPath = wxFileName(reportGeneratorPath, "logo.png").GetFullPath();
		imageFilePaths.opticsScheme = dialog.GetOpticsSchemePath();
		imageFilePaths.xRayArray = dialog.GetXRayImagesPaths();

		auto txtFor = [](const wxString& pngPath) -> wxString
			{
				wxFileName file(pngPath);
				file.SetExt("txt");
				return file.GetFullPath();
			};

		/* --------------------------- Focus series -------------------------- */
		const auto cropPixels = static_cast<size_t>(cropWindowSize) * cropWindowSize;
		auto croppedRAWData = std::make_unique<unsigned short[]>(cropPixels);
		auto croppedBlackRAWData = std::make_unique<unsigned short[]>(cropPixels);
		auto croppedWhiteRAWData = std::make_unique<unsigned short[]>(cropPixels);
		auto bestCroppedRAWData = std::make_unique<unsigned short[]>(cropPixels);
		auto darkSubtractedRAWData = std::make_unique<unsigned short[]>(cropPixels);

		auto horizontalFWHM = std::make_unique<double[]>(imagesCount);
		auto verticalFWHM = std::make_unique<double[]>(imagesCount);
		auto gainMax = std::make_unique<double[]>(imagesCount);
		auto gainFWHM = std::make_unique<double[]>(imagesCount);

		auto bestHorizontalIntensityProfile = std::make_unique<unsigned short[]>(cropWindowSize);
		auto bestVerticalIntensityProfile = std::make_unique<unsigned short[]>(cropWindowSize);

		double bestGainMax{ -1.0 };
		int bestI{};
		int lineProfileX{ cropWindowSize / 2 }, lineProfileY{ cropWindowSize / 2 };
		double bestHorizontalFWHM{}, bestVerticalFWHM{};
		reportParameters.focus = reportParameters.start;

		wxArrayString plots2D{};
		wxString problems{};

		for (int i = 0; i < imagesCount; ++i)
		{
			const auto& filePath = imagesForCalculationPath[i];
			const auto fileName = wxFileName(filePath).GetFullName();

			if (!step(5 + 30 * i / imagesCount, wxString::Format("Analysing focus image %d of %d...\n%s", i + 1, imagesCount, fileName)))
				return;

			cv::Mat rawImage = ReportUtils::ReadImage(filePath, cv::IMREAD_UNCHANGED);
			if (rawImage.empty())
			{
				problems << "- " << fileName << ": could not be read\n";
				continue;
			}
			if (rawImage.size() != originalBlackImage.size() || rawImage.type() != originalBlackImage.type())
			{
				problems << "- " << fileName << ": size or bit depth differs from the black image\n";
				continue;
			}

			int spotX{}, spotY{};
			FindSpotCenterCoordinates(rawImage, &spotX, &spotY);

			const auto startX = cropStart(spotX, cropWindowSize, rawImage.cols);
			const auto startY = cropStart(spotY, cropWindowSize, rawImage.rows);

			CropDataIntoArray(rawImage, startX, startY, cropWindowSize, croppedRAWData.get());
			CropDataIntoArray(originalBlackImage, startX, startY, cropWindowSize, croppedBlackRAWData.get());
			CropDataIntoArray(originalWhiteImage, startX, startY, cropWindowSize, croppedWhiteRAWData.get());

			gainMax[i] = FindGainMaxInArrayData(croppedRAWData.get(), croppedWhiteRAWData.get(), cropWindowSize);

			// Gain FWHM compares the signal (dark subtracted, not flat-field corrected) with the white image
			std::copy_n(croppedRAWData.get(), cropPixels, darkSubtractedRAWData.get());
			ApplyFFCOnData(darkSubtractedRAWData.get(), croppedBlackRAWData.get(), nullptr, cropWindowSize);
			gainFWHM[i] = FindGainFWHMInArrayData(darkSubtractedRAWData.get(), croppedWhiteRAWData.get(), cropWindowSize);

			ApplyFFCOnData(croppedRAWData.get(), croppedBlackRAWData.get(), croppedWhiteRAWData.get(), cropWindowSize);

			auto horizontalSumArray = std::make_unique<unsigned int[]>(cropWindowSize);
			auto verticalSumArray = std::make_unique<unsigned int[]>(cropWindowSize);

			PostprocessingAlgorithms::CalculateSumVertically(croppedRAWData.get(), cropWindowSize, cropWindowSize, horizontalSumArray.get());
			verticalFWHM[i] = PostprocessingAlgorithms::CalculateVerticalFWHM
			(
				croppedRAWData.get(),
				horizontalSumArray.get(),
				cropWindowSize,
				cropWindowSize
			);
			verticalFWHM[i] = verticalFWHM[i] == -1.0 ? 0.0 : verticalFWHM[i];
			verticalFWHM[i] *= inputParameters.pixelSizeUM;

			PostprocessingAlgorithms::CalculateSumHorizontally(croppedRAWData.get(), cropWindowSize, cropWindowSize, verticalSumArray.get());
			horizontalFWHM[i] = PostprocessingAlgorithms::CalculateHorizontalFWHM
			(
				croppedRAWData.get(),
				verticalSumArray.get(),
				cropWindowSize,
				cropWindowSize
			);
			horizontalFWHM[i] = horizontalFWHM[i] == -1.0 ? 0.0 : horizontalFWHM[i];
			horizontalFWHM[i] *= inputParameters.pixelSizeUM;

			if (gainMax[i] > bestGainMax)
			{
				bestGainMax = gainMax[i];
				bestI = i;
				reportParameters.focus = reportParameters.start + i * reportParameters.step;
				lineProfileX = std::clamp(spotX - startX, 0, cropWindowSize - 1);
				lineProfileY = std::clamp(spotY - startY, 0, cropWindowSize - 1);
				bestHorizontalFWHM = horizontalFWHM[i];
				bestVerticalFWHM = verticalFWHM[i];

				memcpy(bestCroppedRAWData.get(), croppedRAWData.get(), sizeof(unsigned short) * cropPixels);

				// Horizontal Intensity Profile
				memcpy(bestHorizontalIntensityProfile.get(), croppedRAWData.get() + cropWindowSize * lineProfileY, sizeof(unsigned short) * cropWindowSize);

				// Vertical Intensity Profile
				for (auto y{ 0 }; y < cropWindowSize; ++y)
					bestVerticalIntensityProfile[y] = croppedRAWData[y * cropWindowSize + lineProfileX];
			}

			// Plain ASCII names: LaTeX only ever sees files it can handle
			const auto pngPath = tempFolderPath + wxString::Format("focus_%02d.png", i + 1);
			imageFilePaths.optimalPositionArray.Add(pngPath);
			plots2D.Add(txtFor(pngPath));

			WriteTempJSONImageDataToTXTFile(croppedRAWData.get(), cropWindowSize, cropWindowSize, "plasma", inputParameters.pixelSizeUM, pngPath);
		}

		if (!problems.IsEmpty())
		{
			ShowReportError
			(
				"Some focus images could not be used, so the positions would not match the images:\n\n" + problems +
				"\nPlease check the selected images and try again."
			);
			return;
		}

		/* ------------------------ Best focus position ---------------------- */
		if (!step(36, "Preparing the plots of the best focus position...")) return;

		imageFilePaths.best2DImage = tempFolderPath + "best2D.png";
		WriteTempJSONImageDataToTXTFile(bestCroppedRAWData.get(), cropWindowSize, cropWindowSize, "plasma", inputParameters.pixelSizeUM, imageFilePaths.best2DImage);
		plots2D.Add(txtFor(imageFilePaths.best2DImage));

		imageFilePaths.best3DImage = tempFolderPath + "best3D.png";
		WriteTempJSONImageDataToTXTFile(bestCroppedRAWData.get(), cropWindowSize, cropWindowSize, "plasma", inputParameters.pixelSizeUM, imageFilePaths.best3DImage);

		wxArrayString profilePlots{};
		auto writeProfile = [&](const wxString& pngPath, unsigned short* profile, int centre, const wxString& name, double fwhm)
			{
				auto axis = std::make_unique<double[]>(cropWindowSize);
				for (auto k{ 0 }; k < cropWindowSize; ++k)
					axis[k] = (k - centre) * (inputParameters.pixelSizeUM / 1000.0);

				const auto title = name + " FWHM = " + CameraPreviewVariables::CreateStringWithPrecision(fwhm, 2) + " [um]";
				WriteTempJSONLineProfileDataToTXTFile
				(
					profile, axis.get(), cropWindowSize,
					title.ToStdString(), "Distance [mm]", "Intensity [a.u.]", "#ed1c24",
					pngPath
				);
				profilePlots.Add(txtFor(pngPath));
			};

		imageFilePaths.bestHorizontalProfile = tempFolderPath + "bestHorizontalProfile.png";
		writeProfile(imageFilePaths.bestHorizontalProfile, bestHorizontalIntensityProfile.get(), lineProfileX, "Horizontal", bestHorizontalFWHM);
		imageFilePaths.bestVerticalProfile = tempFolderPath + "bestVerticalProfile.png";
		writeProfile(imageFilePaths.bestVerticalProfile, bestVerticalIntensityProfile.get(), lineProfileY, "Vertical", bestVerticalFWHM);

		// Greyscale close-up of the spot: twice the larger FWHM, kept inside the crop window
		{
			imageFilePaths.bestGreyscaleImage = tempFolderPath + "bestGreyscale.png";

			// The FWHM values are in um: convert them to pixels of the crop
			const auto largerFWHMPixels = std::max(bestHorizontalFWHM, bestVerticalFWHM) / inputParameters.pixelSizeUM;
			auto greyscaleWidth = static_cast<int>(std::ceil(2.0 * largerFWHMPixels));
			greyscaleWidth = std::clamp(greyscaleWidth, std::min(minimumCropWindowSize * 2, cropWindowSize), cropWindowSize);

			const auto startX = cropStart(lineProfileX, greyscaleWidth, cropWindowSize);
			const auto startY = cropStart(lineProfileY, greyscaleWidth, cropWindowSize);

			auto greyscaleData = std::make_unique<unsigned short[]>(static_cast<size_t>(greyscaleWidth) * greyscaleWidth);
			CropDataIntoArray(bestCroppedRAWData.get(), cropWindowSize, startX, startY, greyscaleWidth, greyscaleData.get());

			WriteTempJSONImageDataToTXTFile(greyscaleData.get(), greyscaleWidth, greyscaleWidth, "gist_yarg", inputParameters.pixelSizeUM, imageFilePaths.bestGreyscaleImage);
			plots2D.Add(txtFor(imageFilePaths.bestGreyscaleImage));
		}

		// FWHM and gain against the focus position
		wxArrayString graphPlots{};
		imageFilePaths.fwhmPath = tempFolderPath + "fwhm_data.png";
		WriteTempJSONDataToTXTFile
		(
			horizontalFWHM.get(), "Horizontal", "b", "Focal length [mm]",
			verticalFWHM.get(), "Vertical", "g", "FWHM [um]",
			imagesCount, reportParameters.start, reportParameters.step, bestI,
			imageFilePaths.fwhmPath
		);
		graphPlots.Add(txtFor(imageFilePaths.fwhmPath));

		imageFilePaths.gainPath = tempFolderPath + "gain_data.png";
		WriteTempJSONDataToTXTFile
		(
			gainMax.get(), "Gain MAX", "c", "Focal length [mm]",
			gainFWHM.get(), "Gain FWHM", "m", "Gain [a.u.]",
			imagesCount, reportParameters.start, reportParameters.step, bestI,
			imageFilePaths.gainPath
		);
		graphPlots.Add(txtFor(imageFilePaths.gainPath));

		/* -------------------------- Circle series -------------------------- */
		const auto circlePixels = static_cast<size_t>(cropCircleWindowSize) * cropCircleWindowSize;
		croppedRAWData = std::make_unique<unsigned short[]>(circlePixels);
		croppedBlackRAWData = std::make_unique<unsigned short[]>(circlePixels);

		for (int i = 0; i < circleImagesCount; ++i)
		{
			const auto& filePath = circleImagesForCalculationPath[i];
			const auto fileName = wxFileName(filePath).GetFullName();

			if (!step(37 + 13 * i / circleImagesCount, wxString::Format("Analysing circle image %d of %d...\n%s", i + 1, circleImagesCount, fileName)))
				return;

			cv::Mat rawImage = ReportUtils::ReadImage(filePath, cv::IMREAD_UNCHANGED);
			if (rawImage.empty())
			{
				problems << "- " << fileName << ": could not be read\n";
				continue;
			}
			if (rawImage.size() != circleBlackImage.size() || rawImage.type() != circleBlackImage.type())
			{
				problems << "- " << fileName << ": size or bit depth differs from the circle black image\n";
				continue;
			}

			int spotX{}, spotY{};
			FindSpotCenterCoordinates(rawImage, &spotX, &spotY);

			const auto startX = cropStart(spotX, cropCircleWindowSize, rawImage.cols);
			const auto startY = cropStart(spotY, cropCircleWindowSize, rawImage.rows);

			CropDataIntoArray(rawImage, startX, startY, cropCircleWindowSize, croppedRAWData.get());
			CropDataIntoArray(circleBlackImage, startX, startY, cropCircleWindowSize, croppedBlackRAWData.get());

			// There is no white image for the circles: subtract the dark image only
			ApplyFFCOnData(croppedRAWData.get(), croppedBlackRAWData.get(), nullptr, cropCircleWindowSize);

			const auto pngPath = tempFolderPath + wxString::Format("circle_%02d.png", i + 1);
			imageFilePaths.circleArray.Add(pngPath);
			plots2D.Add(txtFor(pngPath));

			WriteTempJSONImageDataToTXTFile(croppedRAWData.get(), cropCircleWindowSize, cropCircleWindowSize, "plasma", inputParameters.pixelSizeUM, pngPath);
		}

		if (!problems.IsEmpty())
		{
			ShowReportError("Some circle images could not be used:\n\n" + problems + "\nPlease check the selected images and try again.");
			return;
		}

		// The seventh circle is the best focus picture
		if (imageFilePaths.circleArray.GetCount() > 6)
			imageFilePaths.circleArray[6] = imageFilePaths.best2DImage;

		/* ------------------------------ Plots ------------------------------ */
		if (!step(52, wxString::Format("Drawing %zu images (this takes a while)...", plots2D.GetCount()))) return;
		if (!RunReportPythonScript(reportGeneratorPath, "visualize2DPlot", plots2D)) return;

		if (!step(70, "Drawing the 3D view of the best focus...")) return;
		wxArrayString plots3D{};
		plots3D.Add(txtFor(imageFilePaths.best3DImage));
		if (!RunReportPythonScript(reportGeneratorPath, "plot3DGraph", plots3D)) return;

		if (!step(78, "Drawing the line profiles...")) return;
		if (!RunReportPythonScript(reportGeneratorPath, "plotLineProfileGraph", profilePlots)) return;

		if (!step(81, "Drawing the FWHM and gain graphs...")) return;
		if (!RunReportPythonScript(reportGeneratorPath, "plotGraph", graphPlots)) return;

		if (!step(84, "Trimming the pictures...")) return;
		{
			wxArrayString allPlots = plots2D;
			for (const auto& p : plots3D) allPlots.Add(p);
			for (const auto& p : profilePlots) allPlots.Add(p);
			for (const auto& p : graphPlots) allPlots.Add(p);

			for (const auto& txt : allPlots)
			{
				wxFileName png(txt);
				png.SetExt("png");
				if (!png.FileExists())
				{
					ShowReportError("A plot was not created:\n" + png.GetFullPath());
					return;
				}
				RemoveBackgroundFromTheImage(png.GetFullPath());
			}
		}

		// Positions relative to the best focus, shown under the focus images
		reportParameters.optimalPositionsArray = std::make_unique<double[]>(imagesCount);
		for (int i = 0; i < imagesCount; ++i)
		{
			reportParameters.optimalPositionsArray[i] = (i - bestI) * reportParameters.step;
			if (i == bestI)
				reportParameters.optimalPositionsArray[i] = reportParameters.focus;
		}

		/* ------------------------------- PDF ------------------------------- */
		if (!step(87, "Building the PDF with LaTeX...")) return;

		workingFolder.keep = true; // from here on, keep the LaTeX log if something fails
		const auto reportFilePath = GeneratePDFReportUsingLatex
		(
			reportGeneratorPath,
			tempFolderPath,
			outDirWithFileName,
			imageFilePaths,
			reportParameters,
			timestamp
		);

		if (reportFilePath.IsEmpty()) return;

		// Keep the pictures and the .tex file; remove the intermediate files
		{
			wxArrayString extensionsToRemove{};
			extensionsToRemove.Add("txt");
			extensionsToRemove.Add("aux");
			extensionsToRemove.Add("log");
			extensionsToRemove.Add("out");
			RemoveAllUnnecessaryFilesFromFolder(tempFolderPath, extensionsToRemove);
		}

		if (!uploadReportFolder.IsEmpty())
		{
			step(97, "Copying the report to the upload folder...");
			wxString targetFolder{};
			if (EnsureFolderHierarchy(uploadReportFolder, targetFolder))
				UploadReportToDestinationFolder(reportFilePath, targetFolder);
		}

		progress.Update(100, "Done.");

		wxLaunchDefaultApplication(reportFilePath);
		wxExecute("explorer /select,\"" + reportFilePath + "\"", wxEXEC_ASYNC);
	}
	catch (const std::exception& e)
	{
		ShowReportError("The report could not be generated because of an unexpected error.", wxString::FromUTF8(e.what()));
	}
}

auto cMain::ShowReportError(const wxString& message, const wxString& details) -> void
{
	wxRichMessageDialog dialog(this, message, "Generate Report", wxOK | wxICON_ERROR);
	if (!details.IsEmpty())
		dialog.ShowDetailedText(details);
	dialog.ShowModal();
}

auto cMain::GetReportPythonPath(const wxString& reportGeneratorPath) const -> wxString
{
	return wxFileName(reportGeneratorPath, wxEmptyString).GetPathWithSep() + ".venv\\Scripts\\python.exe";
}

auto cMain::EnsureReportPythonEnvironment(const wxString& reportGeneratorPath, wxProgressDialog& progress) -> bool
{
	using ReportUtils::Quote;
	using ReportUtils::Run;

	constexpr int minimumMinorVersion = 12;

	const auto venvPath = wxFileName(reportGeneratorPath, wxEmptyString).GetPathWithSep() + ".venv";
	const auto python = GetReportPythonPath(reportGeneratorPath);
	const auto requirements = wxFileName(reportGeneratorPath, "requirements.txt").GetFullPath();
	const auto checkCommand = Quote(python) + " -c \"import numpy, matplotlib\"";

	if (wxFileExists(python) && Run(checkCommand, reportGeneratorPath).Succeeded())
		return true;

	// First run (or a broken installation): create the environment and install the packages
	if (!wxFileExists(python))
	{
		if (!progress.Pulse("Looking for Python...")) return false;

		wxString basePython{}, foundVersion{};
		for (const wxString candidate : { wxString("py -3"), wxString("python") })
		{
			const auto result = Run(candidate + " -c \"import sys; print('%d.%d' % sys.version_info[:2])\"");
			if (!result.Succeeded() || result.output.IsEmpty()) continue;

			const auto version = result.output.Last().Strip(wxString::both);
			long major{}, minor{};
			if (!version.BeforeFirst('.').ToLong(&major) || !version.AfterFirst('.').ToLong(&minor)) continue;

			if (major == 3 && minor >= minimumMinorVersion)
			{
				basePython = candidate;
				break;
			}
			if (foundVersion.IsEmpty()) foundVersion = version;
		}

		if (basePython.IsEmpty())
		{
			ShowReportError
			(
				wxString::Format
				(
					"The report needs Python 3.%d or newer%s.\n\n"
					"Please install it from https://www.python.org (keep the \"py launcher\" option), then try again.",
					minimumMinorVersion,
					foundVersion.IsEmpty() ? wxString(", but no Python was found") : ", but only Python " + foundVersion + " was found"
				)
			);
			return false;
		}

		if (!progress.Pulse("Creating the Python environment for the report (first time only)...")) return false;
		const auto result = Run(basePython + " -m venv " + Quote(venvPath), reportGeneratorPath);
		if (!result.Succeeded() || !wxFileExists(python))
		{
			ShowReportError("The Python environment could not be created in:\n" + venvPath, result.Tail());
			return false;
		}
	}

	if (!progress.Pulse("Installing numpy and matplotlib (first time only, needs an internet connection)...")) return false;
	const auto install = Run
	(
		Quote(python) + " -m pip install --disable-pip-version-check -r " + Quote(requirements),
		reportGeneratorPath
	);
	if (!install.Succeeded())
	{
		ShowReportError
		(
			"The Python packages for the report could not be installed.\n"
			"Please check the internet connection and try again.",
			install.Tail(25)
		);
		return false;
	}

	const auto check = Run(checkCommand, reportGeneratorPath);
	if (!check.Succeeded())
	{
		ShowReportError("The Python packages were installed, but they cannot be loaded.", check.Tail());
		return false;
	}
	return true;
}

auto cMain::RunReportPythonScript(const wxString& reportGeneratorPath, const wxString& scriptName, const wxArrayString& dataFiles) -> bool
{
	using ReportUtils::Quote;

	const auto python = GetReportPythonPath(reportGeneratorPath);
	const auto script = wxFileName(reportGeneratorPath, scriptName + ".py").GetFullPath();
	// Stay well below the 32767 character limit of a Windows command line
	constexpr size_t maxCommandLength = 8000;

	size_t next{};
	while (next < dataFiles.GetCount())
	{
		wxString command = Quote(python) + " -X utf8 " + Quote(script);
		size_t added{};
		while (next < dataFiles.GetCount() && (added == 0 || command.length() + dataFiles[next].length() + 3 < maxCommandLength))
		{
			command << " " << Quote(dataFiles[next]);
			++next;
			++added;
		}

		const auto result = ReportUtils::Run(command, reportGeneratorPath);
		if (!result.Succeeded())
		{
			ShowReportError
			(
				wxString::Format("Drawing the plots failed (%s.py, exit code %ld).", scriptName, result.exitCode),
				result.Tail(25)
			);
			return false;
		}
	}
	return true;
}

auto cMain::IsLatexAvailable() -> bool
{
	return ReportUtils::Run("pdflatex --version").Succeeded();
}

auto cMain::ExecuteLatex(const wxString& latexFilePath) -> bool
{
	const wxFileName file(latexFilePath);
	wxFileName pdf(file), log(file);
	pdf.SetExt("pdf");
	log.SetExt("log");

	// nonstopmode: never wait for keyboard input on an error (it would hang invisibly)
	const auto result = ReportUtils::Run
	(
		"pdflatex -interaction=nonstopmode -halt-on-error -file-line-error " + ReportUtils::Quote(file.GetFullName()),
		file.GetPath()
	);

	if (result.Succeeded() && pdf.FileExists())
		return true;

	auto details = ReportUtils::LatexErrorFromLog(log.GetFullPath());
	if (details.IsEmpty()) details = result.Tail();

	ShowReportError
	(
		wxString::Format("LaTeX could not build the PDF (exit code %ld).\n\nThe full log is in:\n", result.exitCode) + log.GetFullPath(),
		details
	);
	return false;
}

auto cMain::EnableControlsAfterCapturing() -> void
{
	if (m_CameraControl && m_CameraControl->IsConnected())
	{
		m_CameraTabControls->camSensorTemperature->Enable();
		m_CameraTabControls->camExposure->Enable();
		m_CameraTabControls->camBinning->Enable();

		if (m_OutDirTextCtrl->GetValue() != "Save directory...")
			m_CameraTabControls->singleShotBtn->Enable();

		m_CameraTabControls->startStopLiveCapturingTglBtn->Enable();

		m_CameraROIToolsControls->EnableAllControls(true);

		m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, true);
		m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, true);

		m_OutDirBtn->Enable();
		m_FirstStage->EnableAllControls();
	}

	m_VerticalToolBar->tool_bar->EnableTool(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, true);
	m_MenuBar->submenu_intensity_profile->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, true);
	if (m_MenuBar->submenu_intensity_profile->IsChecked(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR))
	{
		m_CameraTabControls->crossHairPosXTxtCtrl->Enable();
		m_CameraTabControls->crossHairPosYTxtCtrl->Enable();
	}

	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS, true);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING, true);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS, true);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_FPS, true);

	m_ImageColormapComboBox->stylish_combo_box->Enable();

	m_HistogramPanel->Enable();
	
	EnableUsedAndDisableNonUsedMotors();

	// Background Subtraction
	m_BackgroundSubtractionCheckBox->Enable();
	m_BackgroundSubtractionLoadFileBtn->Enable();

	// Flat Field
	m_FlatFieldCorrectionCheckBox->Enable();
	m_HiGainFlatFieldLoadFileBtn->Enable();
	m_LoGainFlatFieldLoadFileBtn->Enable();

	// Median Blur
	m_MedianBlurCheckBox->Enable();
}

auto cMain::EnableControlsAfterSuccessfulCameraInitialization() -> void
{
	auto enableWidget = true;

	if (m_CameraControlNotebook)
		m_CameraControlNotebook->Enable(enableWidget);

	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, enableWidget);
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, enableWidget);

	m_CameraTabControls->EnableAllControls(enableWidget);

	m_ImageColormapComboBox->stylish_combo_box->Enable(enableWidget);

	m_MenuBar->submenu_intensity_profile->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, enableWidget);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING, enableWidget);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, enableWidget);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING, enableWidget);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING, enableWidget);
	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING, enableWidget);

	m_VerticalToolBar->tool_bar->Enable(enableWidget);
	m_HorizontalToolBar->tool_bar->Enable(enableWidget);
	{
		m_MenuBar->submenu_transformation->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90, enableWidget);
		m_MenuBar->submenu_transformation->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90, enableWidget);
		m_MenuBar->submenu_transformation->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H, enableWidget);
		m_MenuBar->submenu_transformation->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V, enableWidget);
	}

	m_OutDirBtn->Enable(enableWidget);
	
	m_VerticalToolBar->tool_bar->EnableTool(MainFrameVariables::ID::MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING, enableWidget);

	// ROI
	m_CameraROIToolsControls->EnableAllControls(true);

	// Background Subtraction
	m_BackgroundSubtractionCheckBox->Enable(enableWidget);
	m_BackgroundSubtractionLoadFileBtn->Enable(enableWidget);

	// Flat Field
	m_FlatFieldCorrectionCheckBox->Enable(enableWidget);
	m_HiGainFlatFieldLoadFileBtn->Enable(enableWidget);
	m_LoGainFlatFieldLoadFileBtn->Enable(enableWidget);

	// Median Blur
	m_MedianBlurCheckBox->Enable(enableWidget);

	// Enable Measurement Controls
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, enableWidget);
	m_StartStopMeasurementTglBtn->Enable(enableWidget);
}

auto cMain::DisableControlsAfterUnsuccessfulCameraInitialization() -> void
{
	auto enableWidget = false;
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, enableWidget);

	m_StartStopMeasurementTglBtn->Disable();
	//DisableControlsBeforeCapturing();
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS, !enableWidget);
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, enableWidget);
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, enableWidget);
}

auto cMain::DisableControlsBeforeCapturing() -> void
{
	for (auto i = 0; i < 3; ++i)
	{
		m_Detector[i].EnableAllControls(false);
		m_Optics[i].EnableAllControls(false);
		m_Aux[i].EnableAllControls(false);
	}

	m_ImageColormapComboBox->stylish_combo_box->Disable();

	m_CameraTabControls->EnableAllControls(false);

	m_CameraROIToolsControls->EnableAllControls(false);

	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, false);
	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN, false);

	m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::MENUBAR_EDIT_SETTINGS, false);
	m_MenuBar->submenu_intensity_profile->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_CROSSHAIR, false);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_VALUE_DISPLAYING, false);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_IMAGE_STATISTICS, false);

	m_MenuBar->menu_tools->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_FPS, false);

	m_OutDirBtn->Disable();
	m_FirstStage->EnableAllControls(false);

	m_HistogramPanel->Disable();

	// Background Subtraction
	m_BackgroundSubtractionCheckBox->Disable();
	m_BackgroundSubtractionLoadFileBtn->Disable();

	// Flat Field
	m_FlatFieldCorrectionCheckBox->Disable();
	m_HiGainFlatFieldLoadFileBtn->Disable();
	m_LoGainFlatFieldLoadFileBtn->Disable();

	// Median Blur
	m_MedianBlurCheckBox->Disable();
}

void cMain::OnStartStopLiveCapturingMenu(wxCommandEvent& evt)
{
	if (m_MenuBar->menu_edit->IsChecked(MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN))
	{
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(true);
	}
	else
	{
		m_CameraTabControls->startStopLiveCapturingTglBtn->SetValue(false);
	}
	wxCommandEvent art_start_live_pressed(wxEVT_TOGGLEBUTTON, MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN);
	ProcessEvent(art_start_live_pressed);
}

void cMain::OnStartStopLiveCapturingTglBtn(wxCommandEvent& evt)
{
	auto* btn = m_CameraTabControls->startStopLiveCapturingTglBtn.get();

	// Sync button label and corresponding menu item
	auto setLiveLabelAndMenu = [&](bool live)
		{
			m_CameraTabControls->SetLiveCapturingBitmapColor(live);
			//btn->SetLabel(live ? wxT("Stop Live (L)") : wxT("Start Live (L)"));

			const auto id = MainFrameVariables::ID::RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN;
			if (m_MenuBar && m_MenuBar->menu_edit)
			{
				if (m_MenuBar->menu_edit->IsChecked(id) != live)
					m_MenuBar->menu_edit->Check(id, live);
			}
		};

	// Enable/disable all controls that depend on live view being off
	auto setLiveDependentControlsEnabled = [&](bool enable)
		{
			// Color map + histogram
			m_ImageColormapComboBox->stylish_combo_box->Enable(enable);
			m_HistogramPanel->Enable(enable);

			// Single shot + menu
			m_CameraTabControls->singleShotBtn->Enable(enable);
			m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_CAM_SINGLE_SHOT_BTN, enable);

			// Measurement controls + menu
			m_StartStopMeasurementTglBtn->Enable(enable);
			m_MenuBar->menu_edit->Enable(MainFrameVariables::ID::RIGHT_MT_START_STOP_MEASUREMENT, enable);

			// Background subtraction
			m_BackgroundSubtractionCheckBox->Enable(enable);
			m_BackgroundSubtractionLoadFileBtn->Enable(enable);

			// Flat field
			m_FlatFieldCorrectionCheckBox->Enable(enable);
			m_HiGainFlatFieldLoadFileBtn->Enable(enable);
			m_LoGainFlatFieldLoadFileBtn->Enable(enable);

			// Median blur
			m_MedianBlurCheckBox->Enable(enable);

			m_StartStopMeasurementTglBtn->Enable(enable);

			// Don't disable all controls, only those that really affect image acquisition
			//m_CameraTabControls->Enable(enable);
			m_CameraTabControls->camExposure->Enable(enable);
			m_CameraTabControls->camBinning->Enable(enable);
			m_CameraTabControls->camSensorTemperature->Enable(enable);
			m_CameraTabControls->singleShotBtn->Enable(enable);

			m_CameraROIToolsControls->EnableAllControls(enable);
		};

	const bool startLive = btn->GetValue();

	if (startLive)
	{
		// Guard: camera must be connected
		if (!m_CameraControl || !m_CameraControl->IsConnected())
		{
			btn->SetValue(false);
			setLiveLabelAndMenu(false);
			return;
		}

		// Starting live
		setLiveDependentControlsEnabled(false);

		if (m_TemperatureThread)
			m_TemperatureThread->Pause();

		StartLiveCapturing();

		setLiveLabelAndMenu(true);
	}
	else
	{
		// Stopping live: coordinate with worker thread(s) if any
		if (!m_StartedThreads.empty())
		{
			LOGI("StartedThreads.size(): ", static_cast<int>(m_StartedThreads.size()));
			m_StartedThreads.back().alive.store(false);
			LOG("StartedThreads.back(): " + m_StartedThreads.back().id);

			while (!m_StartedThreads.back().finished.load(std::memory_order_acquire))
				wxMilliSleep(50);

			m_StartedThreads.back().Release();
			m_StartedThreads.pop_back();
		}

		// Live view stopped: reset FPS overlay to 0
		if (m_CamPreview)
			m_CamPreview->ResetFPS();

		if (m_TemperatureThread)
			m_TemperatureThread->Resume();

		StopContinuousExposureUI();

		setLiveDependentControlsEnabled(true);
		setLiveLabelAndMenu(false);
	}
}

void cMain::OnXPosCrossHairTextCtrl(wxCommandEvent& evt)
{
	wxString str_x_pos = m_CameraTabControls->crossHairPosXTxtCtrl->IsEmpty() ? wxString("1") : m_CameraTabControls->crossHairPosXTxtCtrl->GetValue();
	int x_pos = wxAtoi(str_x_pos);
	m_CamPreview->SetXCrossHairPosFromParentWindow(x_pos);
}

void cMain::OnYPosCrossHairTextCtrl(wxCommandEvent& evt)
{
	wxString str_y_pos = m_CameraTabControls->crossHairPosYTxtCtrl->IsEmpty() ? wxString("1") : m_CameraTabControls->crossHairPosYTxtCtrl->GetValue();
	int y_pos = wxAtoi(str_y_pos);
	m_CamPreview->SetYCrossHairPosFromParentWindow(y_pos);
}

auto cMain::OnHistogramLeftBorderPosChanged(wxCommandEvent& evt) -> void
{
	if (!m_CamPreview->IsImageSet()) return;
	UpdateUIHistogram();
}

auto cMain::OnHistogramRightBorderPosChanged(wxCommandEvent& evt) -> void
{
	if (!m_CamPreview->IsImageSet()) return;
	UpdateUIHistogram();
}

auto cMain::UpdateUIHistogram() -> void
{
	int left_border{};
	if (!m_LeftHistogramRange->GetValue().ToInt(&left_border)) return;
	int right_border{};
	if (!m_RightHistogramRange->GetValue().ToInt(&right_border)) return;

	if (left_border > right_border)
	{
		auto temp = right_border;
		right_border = left_border;
		left_border = temp;
	}

	left_border = left_border > USHRT_MAX - 1 ? USHRT_MAX - 1 : left_border;
	right_border = right_border > USHRT_MAX ? USHRT_MAX : right_border;

	m_CamPreview->UpdateBlackAndWhiteRange(left_border, right_border);
	m_HistogramPanel->SetBordersPos(left_border, right_border);
}

/* ___ Start Live Capturing Thread ___ */
LiveCapturing::LiveCapturing
(
	cMain* main_frame,
	CameraControl* cameraControl,
	unsigned short* backgroundSubtractionDataPtr,
	const wxRect& requestedRoi0,
	const int& exposure_us,
	const unsigned short& binning,
	const MainFrameVariables::BinningModes& binningMode,
	const int& medianBlurRadius,
	std::atomic<bool>* threadFinished,
	std::atomic<bool>* aliveOrDeadThread,
	std::atomic<bool>* isDrawExecutionFinished,
	const bool spectroscopyMode,
	const unsigned long long spectroscopyFrameCount
)
	: m_MainFrame(main_frame),
	m_CameraControl(cameraControl),
	m_BackgroundSubtractionDataPtr(backgroundSubtractionDataPtr),
	m_RequestedRoi0(requestedRoi0),
	m_ExposureUS(exposure_us),
	m_Binning(binning),
	m_BinningMode(binningMode),
	m_MedianBlurRadius(medianBlurRadius),
	m_ThreadFinished(threadFinished),
	m_AliveOrDeadThread(aliveOrDeadThread),
	m_IsDrawExecutionFinished(isDrawExecutionFinished),
	m_SpectroscopyMode(spectroscopyMode),
	m_SpectroscopyFrameCount(spectroscopyFrameCount)
{
	if (m_CameraControl)
		m_ImageSize = wxSize(m_CameraControl->GetWidth(), m_CameraControl->GetHeight());
}

wxThread::ExitCode LiveCapturing::Entry()
{
	// No message boxes from this worker thread (GUI calls are only allowed on the main
	// thread); the -1 event below makes the UI report the problem.
	constexpr auto raise_exception_msg = []()
		{
			LOG("Live capturing: current camera can't capture an image.");
		};

	auto exit_thread = [&]()
		{
			m_CameraControl = nullptr;
			m_ThreadFinished->store(true, std::memory_order_release);
		};

	wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_LIVE_CAPTURING);

	LOG("LiveCapturing thread started");

	if (!m_CameraControl || !m_CameraControl->IsConnected())
	{
		raise_exception_msg();

		evt.SetInt(-1);
		wxQueueEvent(m_MainFrame, evt.Clone());

		exit_thread();
		return static_cast<wxThread::ExitCode>(0);
	}

	m_CameraControl->SetExposureTime(m_ExposureUS);

	/*
		Use the actual hardware ROI returned by the camera.
		Do not divide by binning here. Binning is done later by
		cMain::DisplayAndSaveImageFromTheCamera().
	*/
	m_ImageSize.Set
	(
		m_CameraControl->GetHardwareROI().width,
		m_CameraControl->GetHardwareROI().height
	);

	const bool began = m_CameraControl->BeginContinuousAcquisition();

	if (!began)
	{
		evt.SetInt(-1);
		wxQueueEvent(m_MainFrame, evt.Clone());

		exit_thread();
		return static_cast<wxThread::ExitCode>(0);
	}

	const int w = m_ImageSize.GetWidth();
	const int h = m_ImageSize.GetHeight();

	unsigned long long spectroscopyFrameIndex = 0;
	unsigned long long spectroscopyCycleIndex = 1;

	while (m_MainFrame && *m_AliveOrDeadThread)
	{
		auto payload = std::make_shared<MainFrameVariables::LiveFramePayload>();

		payload->exposure_us = m_ExposureUS;
		payload->width = w;
		payload->height = h;
		payload->img = std::make_unique<unsigned short[]>(static_cast<size_t>(w) * h);

		if (m_SpectroscopyMode && m_SpectroscopyFrameCount > 0)
		{
			++spectroscopyFrameIndex;

			if (spectroscopyFrameIndex > m_SpectroscopyFrameCount)
			{
				spectroscopyFrameIndex = 1;
				++spectroscopyCycleIndex;
			}

			payload->spectroscopyBatch = true;
			payload->spectroscopyFrameIndex = spectroscopyFrameIndex;
			payload->spectroscopyFrameCount = m_SpectroscopyFrameCount;
			payload->spectroscopyCycleIndex = spectroscopyCycleIndex;
			payload->spectroscopyBatchFinished = spectroscopyFrameIndex == m_SpectroscopyFrameCount;
		}
		else
		{
			payload->spectroscopyBatch = false;
			payload->spectroscopyFrameIndex = 0;
			payload->spectroscopyFrameCount = 1;
			payload->spectroscopyCycleIndex = 0;
			payload->spectroscopyBatchFinished = true;
		}

		{
			wxThreadEvent exposureEvt
			(
				wxEVT_THREAD,
				MainFrameVariables::ID::THREAD_LIVE_CAPTURING
			);

			exposureEvt.SetInt(2);
			wxQueueEvent(m_MainFrame, exposureEvt.Clone());
		}

		if (!m_CameraControl->IsConnected() || !CaptureImage(payload->img.get()))
		{
			evt.SetInt(-1);
			wxQueueEvent(m_MainFrame, evt.Clone());

			exit_thread();
			return static_cast<wxThread::ExitCode>(0);
		}

		/*
			Normal Live View is still throttled by preview drawing.
			Spectroscopy Live View is not, because it does not need cCamPreview.
		*/
		if (!m_SpectroscopyMode)
		{
			const auto interval = std::chrono::microseconds(std::max(1000, m_ExposureUS / 3));
			int spins = 0;

			while
				(
					*m_AliveOrDeadThread &&
					!m_IsDrawExecutionFinished->load(std::memory_order_acquire) &&
					spins++ < 100
					)
			{
				LOG("Waiting for the Execution finishing.");
				std::this_thread::sleep_for(interval);
			}
		}

		GrabTelemetry(&payload->telemetry);

		evt.SetInt(0);
		evt.SetPayload(payload);
		wxQueueEvent(m_MainFrame, evt.Clone());
	}

	m_CameraControl->EndContinuousAcquisition();

	exit_thread();

	return static_cast<wxThread::ExitCode>(0);
}

auto LiveCapturing::CaptureImage
(
	unsigned short* dataPtr
) -> bool
{
	InitLogging();

	SCOPE_TIMER("CaptureImage");

	if (!dataPtr || !m_CameraControl)
		return false;

	auto* imgPtr = m_CameraControl->GetImage();

	if (!imgPtr || !m_CameraControl->IsConnected())
		return false;

	/*
		Keep Live View acquisition semantically identical to Single Shot:
		CaptureImage only copies the camera frame. Binning, software ROI,
		background subtraction, FFC, median blur, transforms, and spectroscopy
		filtering are all applied later by DisplayAndSaveImageFromTheCamera().
	*/
	const size_t pixelCount =
		static_cast<size_t>(m_ImageSize.GetWidth()) *
		static_cast<size_t>(m_ImageSize.GetHeight());

	std::memcpy(dataPtr, imgPtr, sizeof(unsigned short) * pixelCount);

	return true;
}

auto LiveCapturing::UpdateCachedBackground(int imgWidth, int imgHeight) -> void
{
	if (!m_BackgroundSubtractionDataPtr) { m_BinnedBg.reset(); return; }
	if (m_BinnedBg && m_BgSize == wxSize(imgWidth / m_Binning, imgHeight / m_Binning)
		&& m_BgBinning == m_Binning && m_BgMode == m_BinningMode) return;

	m_BgSize = { imgWidth / m_Binning, imgHeight / m_Binning };
	m_BinnedBg = std::make_unique<unsigned short[]>(m_BgSize.GetWidth() * m_BgSize.GetHeight());

	MainFrameVariables::BinImageData
	(
		m_BackgroundSubtractionDataPtr,
		m_BinnedBg.get(),
		m_Binning,
		imgWidth,
		m_BgSize,
		m_BinningMode
	);

	m_BgBinning = m_Binning;
	m_BgMode = m_BinningMode;
}

auto LiveCapturing::GrabTelemetry(MainFrameVariables::TelemetryData* telemetry) -> void
{
	if (!telemetry || !m_CameraControl || !m_CameraControl->IsConnected()) return;

	telemetry->temperature_degC = m_CameraControl->GetSensorTemperature();
	telemetry->supply_voltage_V = m_CameraControl->GetSupplyVoltage();
	telemetry->power_utilization_pct = m_CameraControl->GetPowerUtilization();
}

LiveCapturing::~LiveCapturing()
{
	m_MainFrame = nullptr;
}
/* ___ End Live Capturing Thread ___ */

/* ___ Start Worker Thread ___ */
WorkerThread::WorkerThread
(
	cMain* main_frame,
	CameraControl* cameraControl,
	unsigned short* backgroundSubtractionDataPtr,
	const wxRect& requestedRoi0,
	const int& exposure_us,
	const unsigned short& binning,
	const MainFrameVariables::BinningModes& binningMode,
	const int& medianBlurRadius,
	std::atomic<bool>* threadFinished,
	std::atomic<bool>* aliveOrDeadThread,
	std::atomic<bool>* isDrawExecutionFinished,
	const wxString& path, 
	MainFrameVariables::AxisMeasurement* first_axis, 
	MainFrameVariables::AxisMeasurement* second_axis,
	const double pixelSizeUM,
	const int decimalDigits
) 
	: LiveCapturing
	(
		main_frame, 
		cameraControl, 
		backgroundSubtractionDataPtr,
		requestedRoi0,
		exposure_us,
		binning,
		binningMode,
		medianBlurRadius,
		threadFinished, 
		aliveOrDeadThread, 
		isDrawExecutionFinished
	),
	m_ImagePath(path), 
	m_FirstAxis(first_axis), 
	m_SecondAxis(second_axis),
	m_PixelSizeUM(pixelSizeUM),
	m_DecimalDigits(decimalDigits)
{}

WorkerThread::~WorkerThread()
{
	m_MainFrame = nullptr;
	m_CameraControl = nullptr;
	delete m_FirstAxis;
	m_FirstAxis = nullptr;
	delete m_SecondAxis;
	m_SecondAxis = nullptr;
}

wxThread::ExitCode WorkerThread::Entry()
{
	wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_LIVE_CAPTURING);
	
	// No message boxes from this worker thread (GUI calls are only allowed on the main
	// thread); the -1 event makes the UI report the problem.
	auto raise_exception_msg = [](const wxString& camera_name)
	{
		LOG("Measurement: the " + camera_name + " camera can't capture an image.");
	};

	auto exit_thread = [&](const int exitCode = -1)
	{
		evt.SetInt(exitCode);
		wxQueueEvent(m_MainFrame, evt.Clone());
		m_ThreadFinished->store(true, std::memory_order_release);
	};

	if (!m_CameraControl)
	{
		raise_exception_msg("current");
		exit_thread();
		return (wxThread::ExitCode)0;
	}

	m_MainFrame->WorkerThreadFinished(false);

	auto now = std::chrono::system_clock::now();
	auto cur_time = std::chrono::system_clock::to_time_t(now);
	auto str_time = std::string(std::ctime(&cur_time)).substr(11, 8);
	auto cur_hours = str_time.substr(0, 2);
	auto cur_mins = str_time.substr(3, 2);
	auto cur_secs = str_time.substr(6, 2);

	auto graphFileName = m_ImagePath + wxString("\\") + wxString("measurement_result_") + cur_hours + wxString("H_") + cur_mins + wxString("M_") + cur_secs + wxString("S");

	auto measurementGraphFilePath = graphFileName + wxString(".bmp");
	wxFileName measurementFileName(measurementGraphFilePath);

	if (!m_CameraControl->IsConnected())
	{
		exit_thread();
		return (wxThread::ExitCode)0;
	}

	/*
		The camera delivers frames of its *hardware* ROI size (the full sensor when the
		camera has no hardware ROI). Copy exactly that (like Live View does); the preview
		path crops/bins it later. For saving and FWHM we build a separate buffer that is
		cropped to the requested ROI and binned once.
		Previously the raw frame was read as if it were already binned (wrong stride and
		only a fraction of the frame), and then divided by the binning a second time.
	*/
	const auto hwRoi = m_CameraControl->GetHardwareROI();
	const int frameW = hwRoi.width ? static_cast<int>(hwRoi.width) : static_cast<int>(m_CameraControl->GetWidth());
	const int frameH = hwRoi.height ? static_cast<int>(hwRoi.height) : static_cast<int>(m_CameraControl->GetHeight());
	m_ImageSize.Set(frameW, frameH);

	// Requested ROI expressed relative to the delivered frame
	wxRect roiInFrame
	(
		m_RequestedRoi0.GetX() - static_cast<int>(hwRoi.width ? hwRoi.startX : 0),
		m_RequestedRoi0.GetY() - static_cast<int>(hwRoi.height ? hwRoi.startY : 0),
		m_RequestedRoi0.GetWidth(),
		m_RequestedRoi0.GetHeight()
	);
	if (roiInFrame.GetWidth() <= 0 || roiInFrame.GetHeight() <= 0
		|| !wxRect(0, 0, frameW, frameH).Contains(roiInFrame))
	{
		roiInFrame = wxRect(0, 0, frameW, frameH);
	}
	const bool needsCrop = roiInFrame != wxRect(0, 0, frameW, frameH);

	const int binning = std::max<int>(1, m_Binning);
	const wxSize processedSize(roiInFrame.GetWidth() / binning, roiInFrame.GetHeight() / binning);
	if (processedSize.GetWidth() <= 0 || processedSize.GetHeight() <= 0)
	{
		exit_thread();
		return (wxThread::ExitCode)0;
	}

	auto croppedBuffer = needsCrop
		? std::make_unique<unsigned short[]>(static_cast<size_t>(roiInFrame.GetWidth()) * roiInFrame.GetHeight())
		: nullptr;
	auto processedBuffer = std::make_unique<unsigned short[]>(static_cast<size_t>(processedSize.GetWidth()) * processedSize.GetHeight());

	m_CameraControl->SetExposureTime(m_ExposureUS);
	m_HorizontalFWHMData = std::make_unique<double[]>(m_FirstAxis->step_number);
	m_VerticalFWHMData = std::make_unique<double[]>(m_FirstAxis->step_number);
	m_HEWData = std::make_unique<double[]>(m_FirstAxis->step_number);
	m_SpotResults.assign(m_FirstAxis->step_number, SpotAnalysis::Result{});
	m_FirstAxisPositionsData = std::make_unique<float[]>(m_FirstAxis->step_number);

	const auto checkingInterval = m_ExposureUS / 3;
	const auto interval = std::chrono::microseconds(checkingInterval);  

	auto w = m_ImageSize.GetWidth();
	auto h = m_ImageSize.GetHeight();

	float first_axis_rounded_go_to{};
	float first_axis_position{}, second_axis_position{};
	for (auto i{ 0 }; i < m_FirstAxis->step_number; ++i)
	{
		if (!*m_AliveOrDeadThread)
		{
			exit_thread(1);
			return (wxThread::ExitCode)0;
		}

		/* Here we need to round values, for the correct positioning of motors */
		auto correctedStart = static_cast<int>(std::round(m_FirstAxis->start * 1000.f));
		auto correctedStep = static_cast<int>(std::round(m_FirstAxis->step * 1000.f));
		auto correctedPos = static_cast<float>(correctedStart + i * correctedStep);
		first_axis_rounded_go_to = correctedPos / 1000.f;

		first_axis_position = MoveFirstStage(first_axis_rounded_go_to);
		m_FirstAxisPositionsData[i] = first_axis_position;
		// Marshal to the UI thread: calling wx controls from this worker thread can deadlock
		// with the UI thread, which waits for this thread to finish when Stop is pressed.
		m_MainFrame->CallAfter([frame = m_MainFrame]() { frame->UpdateStagePositions(); });

		auto fileName = PrepareFileName
		(
			i + 1, 
			first_axis_position, 
			second_axis_position, 
			cur_hours, cur_mins, cur_secs
		);

		auto payload = std::make_shared<MainFrameVariables::LiveFramePayload>();
		payload->exposure_us = m_ExposureUS;
		payload->width = w;
		payload->height = h;
		payload->img = std::make_unique<unsigned short[]>(static_cast<size_t>(w) * h);

		// Updating the Gauge
		{
			wxThreadEvent exposureEvt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_LIVE_CAPTURING);
			exposureEvt.SetInt(2);
			wxQueueEvent(m_MainFrame, exposureEvt.Clone());
		}

		if (
			!m_CameraControl->IsConnected() || 
			!CaptureImage(payload->img.get())
			)
		{
			exit_thread(1);
			return (wxThread::ExitCode)0;
		}

		// Crop to the requested ROI (software ROI) and bin once
		{
			unsigned short* roiData = payload->img.get();
			if (needsCrop)
			{
				MainFrameVariables::CropU16Rect(payload->img.get(), frameW, frameH, roiInFrame, croppedBuffer.get());
				roiData = croppedBuffer.get();
			}

			MainFrameVariables::BinImageData
			(
				roiData,
				processedBuffer.get(),
				static_cast<unsigned short>(binning),
				roiInFrame.GetWidth(),
				processedSize,
				m_BinningMode
			);
		}

		if (
			!SaveImage(processedBuffer.get(), processedSize.GetWidth(), processedSize.GetHeight(), fileName) ||
			!CalculateFWHM(processedBuffer.get(), processedSize.GetWidth(), processedSize.GetHeight(), i)
			)
		{
			exit_thread(1);
			return (wxThread::ExitCode)0;
		}

		const auto interval = std::chrono::microseconds(std::max(1000, m_ExposureUS / 3));
		int spins = 0;

		while (*m_AliveOrDeadThread && !m_IsDrawExecutionFinished->load(std::memory_order_acquire) && spins++ < 100)
		{
			LOG("Waiting for the Execution finishing.");
			std::this_thread::sleep_for(interval);
		}

		{
			payload->telemetry.temperature_degC = m_CameraControl->GetSensorTemperature();
			payload->telemetry.supply_voltage_V = m_CameraControl->GetSupplyVoltage();
			payload->telemetry.power_utilization_pct = m_CameraControl->GetPowerUtilization();
		}

		auto progress = (double)(i + 1) / m_FirstAxis->step_number * 100.0;

		evt.SetInt(0);
		evt.SetExtraLong((long)progress);
		evt.SetPayload(payload);
		wxQueueEvent(m_MainFrame, evt.Clone());
	}

#ifdef ENABLE_SECOND_AXIS
	switch (m_SecondAxis->axis_number)
	{
	/* Detector */
	case 0:
		m_Settings->GoToAbsDetectorX(m_FirstAxis->start);
		break;
	case 1:
		m_Settings->GoToAbsDetectorY(m_FirstAxis->start);
		break;
	case 2:
		m_Settings->GoToAbsDetectorZ(m_FirstAxis->start);
		break;
	/* Optics */
	case 3:
		break;
	case 4:
		m_Settings->GoToAbsOpticsY(m_FirstAxis->start);
		break;
	case 5:
		break;
	default:
		break;
	}
#endif // FALSE

	// Go to the best captured position
#ifndef _DEBUG
	if (m_HorizontalFWHMData && m_VerticalFWHMData)
	{
#endif // !_DEBUG

		wxDateTime nowDateTime = wxDateTime::Now();
		// Format the date and time
		wxString timestamp = nowDateTime.Format(wxT("%d-%m-%Y, %H:%M:%S"));

		auto bmpSize = wxSize(1920, 1080);

		// Best focus = minimum of a parabola fitted to the half-energy width
		const double bestIndex = FindBestFocusIndex(m_HEWData.get(), m_FirstAxis->step_number);
		wxString bestFocusText{};
		if (bestIndex >= 0.0)
		{
			const int i0 = std::clamp((int)std::floor(bestIndex), 0, m_FirstAxis->step_number - 1);
			const int i1 = std::min(i0 + 1, m_FirstAxis->step_number - 1);
			const double t = bestIndex - i0;
			const double z = m_FirstAxisPositionsData[i0] + t * (m_FirstAxisPositionsData[i1] - m_FirstAxisPositionsData[i0]);
			bestFocusText = wxString::Format("Best focus (parabolic fit of HEW): %s = %.*f mm", AxisNameToString(m_FirstAxis->axis_number).c_str(), m_DecimalDigits, z);
		}

		auto bmp = CreateGraph
		(
			m_HorizontalFWHMData.get(),
			m_VerticalFWHMData.get(),
			m_FirstAxisPositionsData.get(),
			m_FirstAxis->step_number,
			bmpSize.GetWidth(), bmpSize.GetHeight(),
			"Measurement Number [-]",
			"FWHM / HEW [um]",
			timestamp,
			m_HEWData.get(),
			bestIndex,
			bestFocusText
		);

		SaveGraph(bmp, measurementFileName.GetFullPath());

		// Open the image with the default application
		if (!wxLaunchDefaultApplication(measurementFileName.GetFullPath()))
			wxLogError("Could not open file '%s' with the default application.", measurementFileName.GetFullPath());

		measurementFileName.SetExt("txt");
		SaveFWHMTXTData
		(
			measurementFileName.GetFullPath(), 
			m_FirstAxis->step_number, 
			m_HorizontalFWHMData.get(),
			m_VerticalFWHMData.get(),
			m_FirstAxisPositionsData.get()
		);

		// Marshal to the UI thread: calling wx controls from this worker thread can deadlock
		// with the UI thread, which waits for this thread to finish when Stop is pressed.
		m_MainFrame->CallAfter([frame = m_MainFrame]() { frame->UpdateStagePositions(); });

		//if (wxMessageBox
		//(
		//	message,
		//	"Move stage?",
		//	wxICON_QUESTION | wxYES_NO
		//) == wxYES)
		//{
		//	MoveFirstStage(m_BestFirstAxisPosition);
		//}
#ifndef _DEBUG
	}
#endif // !_DEBUG
	exit_thread(1);
	return (wxThread::ExitCode)0;
}

auto WorkerThread::MoveFirstStage(const float position) -> float
{
	float firstAxisPos{};

	firstAxisPos = m_MainFrame->GoStageToAbsPos
	(
		static_cast<SettingsVariables::MotorsNames>(m_FirstAxis->axis_number), 
		position
	);

	return firstAxisPos;
}

auto WorkerThread::SaveImage
(
	unsigned short* dataPtr, 
	const int& imgWidth,
	const int& imgHeight,
	const std::string& fileName
) -> bool
{
	if (!*m_AliveOrDeadThread) return false;
	cv::Mat cv_img
	(
		cv::Size(imgWidth, imgHeight),
		CV_16U, 
		dataPtr, 
		cv::Mat::AUTO_STEP
	);

	if (!cv::imwrite(fileName, cv_img)) return false;

	return true;
}

auto WorkerThread::CalculateFWHM
(
	unsigned short* dataPtr,
	const int& imgWidth,
	const int& imgHeight,
	const int& stepNumber
) -> bool
{
	if (!m_AliveOrDeadThread || !m_AliveOrDeadThread->load()) return false;
	if (stepNumber < 0 || stepNumber >= static_cast<int>(m_SpotResults.size())) return false;

	// Saturation level of the processed data: 12-bit cameras stop at 4095
	unsigned short maxValue = 0;
	{
		const size_t n = static_cast<size_t>(imgWidth) * imgHeight;
		for (size_t i = 0; i < n; i += 7) maxValue = std::max(maxValue, dataPtr[i]);
	}
	const unsigned saturation = maxValue <= 4095 ? 4095u : maxValue <= 16383 ? 16383u : 65535u;

	const auto result = SpotAnalysis::Analyze(dataPtr, imgWidth, imgHeight, saturation);
	m_SpotResults[stepNumber] = result;

	// Pixel size of the binned frames (the old code ignored binning)
	const double um = UmPerProcessedPixel();
	m_HorizontalFWHMData[stepNumber] = result.valid && result.fwhmXValid ? result.fwhmX * um : 0.0;
	m_VerticalFWHMData[stepNumber] = result.valid && result.fwhmYValid ? result.fwhmY * um : 0.0;
	m_HEWData[stepNumber] = result.valid ? result.hew * um : 0.0;
	return true;
}

auto WorkerThread::FindBestFocusIndex(const double* hew, unsigned int count) -> double
{
	if (!hew || count < 3) return -1.0;

	int best = -1;
	for (unsigned i = 0; i < count; ++i)
		if (hew[i] > 0.0 && (best < 0 || hew[i] < hew[best])) best = static_cast<int>(i);
	if (best < 0) return -1.0;
	if (best == 0 || best == static_cast<int>(count) - 1) return best; // minimum at the scan edge

	// Least-squares parabola through up to 2 valid points on each side of the minimum
	double sx = 0, sx2 = 0, sx3 = 0, sx4 = 0, sy = 0, sxy = 0, sx2y = 0; int n = 0;
	for (int i = std::max(0, best - 2); i <= std::min(static_cast<int>(count) - 1, best + 2); ++i)
	{
		if (hew[i] <= 0.0) continue;
		const double x = i - best, y = hew[i];
		sx += x; sx2 += x * x; sx3 += x * x * x; sx4 += x * x * x * x;
		sy += y; sxy += x * y; sx2y += x * x * y; ++n;
	}
	if (n < 3) return best;

	// Solve [sx4 sx3 sx2; sx3 sx2 sx; sx2 sx n] [a b c] = [sx2y sxy sy]
	const double m[3][4] = { { sx4, sx3, sx2, sx2y }, { sx3, sx2, sx, sxy }, { sx2, sx, double(n), sy } };
	auto det3 = [](double a, double b, double c, double d, double e, double f, double g, double h, double k)
		{ return a * (e * k - f * h) - b * (d * k - f * g) + c * (d * h - e * g); };
	const double D = det3(m[0][0], m[0][1], m[0][2], m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2]);
	if (std::abs(D) < 1e-12) return best;
	const double a = det3(m[0][3], m[0][1], m[0][2], m[1][3], m[1][1], m[1][2], m[2][3], m[2][1], m[2][2]) / D;
	const double b = det3(m[0][0], m[0][3], m[0][2], m[1][0], m[1][3], m[1][2], m[2][0], m[2][3], m[2][2]) / D;
	if (a <= 0.0) return best; // not a minimum
	const double offset = std::clamp(-b / (2.0 * a), -1.0, 1.0);
	return best + offset;
}

wxBitmap WorkerThread::CreateGraph
(
	const double* const horizontalFWHMData,
	const double* const verticalFWHMData,
	const float* const positionsData,
	unsigned int dataSize,
	int width,
	int height,
	const wxString& xAxisLabel,
	const wxString& leftYAxisLabel,
	const wxString& timestamp,
	const double* const hewData,
	const double bestFocusIndex,
	const wxString& bestFocusText
)
{
	wxBitmap bitmap(width, height);
	wxMemoryDC dc(bitmap);

	// Clear the bitmap
	dc.SetBackground(*wxWHITE_BRUSH);

	dc.Clear();

	if (dataSize <= 1 || !horizontalFWHMData || !verticalFWHMData)
	{
		dc.SelectObject(wxNullBitmap);
		return bitmap;
	}

	wxFont font = wxFont(12, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
	wxFont axisFont = wxFont(164, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
	dc.SetFont(font);

	wxColour leftAxisColour = wxColour(163, 73, 164);
	wxColour rightAxisColour = wxColour(255, 127, 39);
	wxColour hewColour = wxColour(0, 140, 90);
	wxColour horizontalAxisColour = wxColour(0, 0, 0);
	wxColour cellColour = wxColour(90, 90, 90, 80);
	wxColour axisColour = wxColour(0, 162, 232, 64);

	auto graphRect = wxRect
	(
		100,
		20,
		width - 100 - 100,
		height - 80 - 20
	);

	wxString currTextValue{};
	// Draw Axis Name
	{
		// Draw text to a temporary wxImage
		currTextValue = wxString(AxisNameToString(m_FirstAxis->axis_number));
		dc.SetFont(axisFont);
		wxSize textSize = dc.GetTextExtent(currTextValue);
		wxBitmap tempBitmap(textSize.GetWidth(), textSize.GetHeight());
		wxMemoryDC tempDC;
		tempDC.SelectObject(tempBitmap);

		// Clear temporary DC
		tempDC.SetBackground(wxBrush(*wxWHITE));
		tempDC.Clear();

		// Set color and draw text onto the temporary DC
		tempDC.SetTextForeground(axisColour);
		tempDC.SetFont(axisFont);
		tempDC.DrawText(currTextValue, 0, 0);

		// Copy temporary bitmap to the main bitmap with alpha blending
		wxImage tempImage = tempBitmap.ConvertToImage();
		tempImage.InitAlpha(); // Ensure alpha channel is initialized
		// Set the alpha channel for the text color
		auto alpha = 16;
		for (int y = 0; y < tempImage.GetHeight(); ++y) {
			for (int x = 0; x < tempImage.GetWidth(); ++x) {
				tempImage.SetAlpha(x, y, alpha);
			}
		}
		wxBitmap finalBitmap = wxBitmap(tempImage);

		dc.DrawBitmap(finalBitmap,
			graphRect.GetLeft() + graphRect.GetWidth() / 2 - textSize.GetWidth() / 2,
			graphRect.GetBottom() - graphRect.GetHeight() / 2 - textSize.GetHeight() / 2
		); // Draw final bitmap on memory DC
	}

	dc.SetFont(font);
	wxDouble widthText{}, heightText{};
	// Draw the axes
	// X - Axis
	{
		auto verticalLineHeight = 4;
		auto horizontalStep = (wxDouble)graphRect.GetWidth() / (dataSize - 1);

		// Draw Cell
		// Vertical Lines
		{
			dc.SetPen(wxPen(cellColour, 1, wxPENSTYLE_LONG_DASH));
			dc.SetTextForeground(cellColour);
			for (auto i{ 0 }; i < static_cast<int>(dataSize); ++i)
			{

				currTextValue = CameraPreviewVariables::CreateStringWithPrecision(positionsData[i], m_DecimalDigits);
				auto textSize = dc.GetTextExtent(currTextValue);

				if (dataSize < 80 || i == 0 || (i + 1) % 10 == 0)
					dc.DrawRotatedText
					(
						currTextValue,
						i == dataSize - 1 ? graphRect.GetRight() - textSize.GetHeight() + 12
						: graphRect.GetLeft() + i * horizontalStep + textSize.GetHeight() + 2,
						graphRect.GetBottom() - textSize.GetWidth() - 15,
						270
					);

				if (!i) continue;

				dc.DrawLine
				(
					graphRect.GetLeft() + i * horizontalStep,
					graphRect.GetTop(),
					graphRect.GetLeft() + i * horizontalStep,
					graphRect.GetBottom()
				);
			}
		}

		dc.SetPen(wxPen(horizontalAxisColour));
		dc.DrawLine
		(
			graphRect.GetLeft(),
			graphRect.GetBottom(),
			graphRect.GetRight(),
			graphRect.GetBottom()
		); // X-axis

		dc.SetTextForeground(horizontalAxisColour);

		// Draw vertical lines
		for (auto i{ 0 }; i < static_cast<int>(dataSize); ++i)
		{
			currTextValue = wxString::Format(wxT("%i"), i + 1);
			auto textSize = dc.GetTextExtent(currTextValue);

			dc.DrawLine
			(
				i == dataSize - 1 ? graphRect.GetRight() : graphRect.GetLeft() + i * horizontalStep,
				graphRect.GetBottom(),
				i == dataSize - 1 ? graphRect.GetRight() : graphRect.GetLeft() + i * horizontalStep,
				graphRect.GetBottom() + verticalLineHeight
			);

			if (dataSize < 80 || i == 0 || (i + 1) % 10 == 0)
				dc.DrawText
				(
					currTextValue,
					i == dataSize - 1 ? graphRect.GetRight() - textSize.GetWidth() / 2 : graphRect.GetLeft() + i * horizontalStep - textSize.GetWidth() / 2,
					graphRect.GetBottom() + verticalLineHeight + 4
				);
		}

	}

	dc.SetPen(wxPen(leftAxisColour));
	dc.DrawLine(graphRect.GetLeft(), graphRect.GetBottom(), graphRect.GetLeft(), graphRect.GetTop()); // Left Y-axis

	// Label the axes
	{
		dc.SetFont(font);
		dc.SetTextForeground(horizontalAxisColour);
		dc.DrawText
		(
			xAxisLabel,
			(width / 2) - (dc.GetTextExtent(xAxisLabel).GetWidth() / 2),
			height - 40
		);

		dc.SetTextForeground(leftAxisColour);
		dc.DrawRotatedText
		(
			leftYAxisLabel,
			10,
			(height / 2) + (dc.GetTextExtent(leftYAxisLabel).GetWidth() / 2),
			90
		);
	}

	// Draw the data curves
	double minGlobalValue{}, maxGlobalValue{};
	auto minmaxHorizontalValues = std::minmax_element(horizontalFWHMData, horizontalFWHMData + dataSize);
	auto minmaxVerticalValues = std::minmax_element(verticalFWHMData, verticalFWHMData + dataSize);
	
	//minGlobalValue = std::min(*minmaxHorizontalValues.first, *minmaxVerticalValues.first);
	maxGlobalValue = std::max(*minmaxHorizontalValues.second, *minmaxVerticalValues.second);
	if (hewData)
		maxGlobalValue = std::max(maxGlobalValue, *std::max_element(hewData, hewData + dataSize));

	// Scaling minmaxGlobalValues
	//minGlobalValue = std::floor((minGlobalValue - 0.1 * (maxGlobalValue - minGlobalValue)) * 10.0) / 10.0;
	maxGlobalValue = std::ceil(maxGlobalValue / 10.0);

	auto i = 1;
	while (maxGlobalValue > 10.0)
	{
		maxGlobalValue = std::ceil(maxGlobalValue / 10.0);
		++i;
	}

	maxGlobalValue *= pow(10, i);
	
	// Draw the Left Axis Ruler
	{
		auto verticalAxisHorizontalLinesCount = 10;
		auto verticalStep = graphRect.GetHeight() / verticalAxisHorizontalLinesCount;
		auto widthHorizontalLine = 8;

		// Draw Cell
		// Horizontal Lines
		{
			dc.SetPen(wxPen(cellColour, 1, wxPENSTYLE_LONG_DASH));
			for (auto i{ 0 }; i <= verticalAxisHorizontalLinesCount; ++i)
			{
				if (!i) continue;

				dc.DrawLine
				(
					graphRect.GetLeft(),
					graphRect.GetBottom() - i * verticalStep,
					graphRect.GetRight(),
					graphRect.GetBottom() - i * verticalStep
				);
			}
		}

		dc.SetPen(wxPen(leftAxisColour));
		dc.SetTextForeground(leftAxisColour);

		for (auto i{ 0 }; i <= verticalAxisHorizontalLinesCount; ++i)
		{
			currTextValue = wxString::Format(wxT("%.f"), (maxGlobalValue - minGlobalValue) / verticalAxisHorizontalLinesCount * i + minGlobalValue);
			auto textSize = dc.GetTextExtent(currTextValue);
			dc.DrawText
			(
				currTextValue,
				graphRect.GetLeft() - textSize.GetWidth() - widthHorizontalLine / 2 - 2,
				graphRect.GetBottom() - textSize.GetHeight() / 2 - verticalStep * i
			);

			if (!i) continue;

			dc.DrawLine
			(
				graphRect.GetLeft() - widthHorizontalLine / 2,
				graphRect.GetBottom() - i * verticalStep,
				graphRect.GetLeft() + widthHorizontalLine / 2,
				graphRect.GetBottom() - i * verticalStep
			); // Left Y-axis
		}
	}

#ifdef DRAW_NORMALDISTRIBUTION
	// Calculation the Normal Distribution from sumData and Draw them
	{
		// Calculate mean
		double mean = std::accumulate(sumData, sumData + dataSize, 0.0) / dataSize;
		// Calculate standard deviation
		double sum_squared_diff = 0.0;
		for (auto i{ 0 }; i < dataSize; ++i)
		{
			auto value = sumData[i];
			sum_squared_diff += (value - mean) * (value - mean);
		}
		double stddev = std::sqrt(sum_squared_diff / dataSize);

		auto pdfArray = std::make_unique<double[]>(dataSize);
		// Calculating the normal distribution for a value
		for (auto i{ 0 }; i < dataSize; ++i)
		{
			auto x = (double)sumData[i];
			// Probability Density Function
			double pdf = (1.0 / (stddev * std::sqrt(2 * M_PI))) * std::exp(-0.5 * std::pow((x - mean) / stddev, 2));
			pdfArray[i] = pdf;
		}

		// Draw Gaussian curve
		dc.SetPen(wxPen(gaussianCurveColour, 2));
		for (auto i{ 1 }; i < dataSize; ++i)
		{
			int x1 = graphRect.GetLeft() + (i - 1) * graphRect.GetWidth() / (dataSize - 1);
			//int x1 = 50 + (i - 1) * (width - 100) / (dataSize - 1);
			int y1 = graphRect.GetBottom() - (pdfArray[i - 1] - minSumValue) * graphRect.GetHeight() / (maxSumValue - minSumValue);
			//int y1 = height - 50 - sumData[i - 1] * (height - 60) / maxSumValue;
			int x2 = graphRect.GetLeft() + i * graphRect.GetWidth() / (dataSize - 1);
			//int x2 = 50 + i * (width - 100) / (dataSize - 1);
			int y2 = graphRect.GetBottom() - (pdfArray[i] - minSumValue) * graphRect.GetHeight() / (maxSumValue - minSumValue);
			//int y2 = height - 50 - sumData[i] * (height - 60) / maxSumValue;
			dc.DrawLine(x1, y1, x2, y2);
		}
	}
#endif // DRAW_NORMALDISTRIBUTION

	// Checking if data are all zeroes
	auto horDataSum = std::accumulate(horizontalFWHMData, horizontalFWHMData + dataSize, 0.0) +
		std::accumulate(verticalFWHMData, verticalFWHMData + dataSize, 0.0) +
		(hewData ? std::accumulate(hewData, hewData + dataSize, 0.0) : 0.0);
	if (horDataSum == 0.0 || maxGlobalValue <= minGlobalValue)
	{
		dc.SelectObject(wxNullBitmap);
		return bitmap;
	}

	auto curveSize = 4;
	// Draw the actual data
	for (auto i = 0; i < static_cast<int>(dataSize) - 1; ++i)
	{
		// Draw horizontal data curve
		dc.SetPen(wxPen(leftAxisColour, curveSize));
		auto x1 = graphRect.GetLeft() + i * graphRect.GetWidth() / (dataSize - 1);
		auto y1 = graphRect.GetBottom() - (horizontalFWHMData[i] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
		auto x2 = graphRect.GetLeft() + (i + 1) * graphRect.GetWidth() / (dataSize - 1);
		auto y2 = graphRect.GetBottom() - (horizontalFWHMData[i + 1] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
		dc.DrawLine(x1, y1, x2, y2);

		// Highlighting the best Sum value
		//if (m_MaxSumDuringCapturing == sumData[i])
		//{
		//	dc.SetPen(wxPen(highlightingBestMeasurementColour, 2));
		//	dc.DrawCircle(wxPoint(x2, y2), 5);
		//}

		// Draw vertical data curve
		dc.SetPen(wxPen(rightAxisColour, curveSize));
		y1 = graphRect.GetBottom() - (verticalFWHMData[i] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
		y2 = graphRect.GetBottom() - (verticalFWHMData[i + 1] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
		dc.DrawLine(x1, y1, x2, y2);

		// Half-energy width (diameter holding 50 % of the spot's signal)
		if (hewData)
		{
			dc.SetPen(wxPen(hewColour, curveSize));
			y1 = graphRect.GetBottom() - (hewData[i] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
			y2 = graphRect.GetBottom() - (hewData[i + 1] - minGlobalValue) * graphRect.GetHeight() / (maxGlobalValue - minGlobalValue);
			dc.DrawLine(x1, y1, x2, y2);
		}

		//// Highlighting the best value
		//if (m_MaxElementDuringCapturing == countData[i])
		//{
		//	dc.SetPen(wxPen(highlightingBestMeasurementColour, 2));
		//	dc.DrawCircle(wxPoint(x2, y2), 5);
		//}
	}

	// Placing a Legend
	{
		// Horizontal 
		dc.SetTextForeground(leftAxisColour);
		currTextValue = wxString("Horizontal");
		widthText = dc.GetTextExtent(currTextValue).GetWidth();
		heightText = dc.GetTextExtent(currTextValue).GetHeight();

		auto finishDrawTextY = graphRect.GetBottom() + (dc.GetSize().GetHeight() - graphRect.GetBottom()) / 3;
		dc.DrawText
		(
			currTextValue,
			graphRect.GetRight() - widthText - 5,
			finishDrawTextY
		);
		finishDrawTextY += heightText;

		// Vertical 
		dc.SetTextForeground(rightAxisColour);
		currTextValue = wxString("Vertical");
		widthText = dc.GetTextExtent(currTextValue).GetWidth();
		heightText = dc.GetTextExtent(currTextValue).GetHeight();

		dc.DrawText
		(
			currTextValue,
			graphRect.GetRight() - widthText - 5,
			finishDrawTextY + 5
		);

		if (hewData)
		{
			dc.SetTextForeground(hewColour);
			currTextValue = wxString("HEW");
			widthText = dc.GetTextExtent(currTextValue).GetWidth();
			dc.DrawText(currTextValue, graphRect.GetRight() - widthText - 5, finishDrawTextY + 10 + heightText);
		}
	}

	// Best focus marker
	if (bestFocusIndex >= 0.0 && dataSize > 1)
	{
		const int bx = graphRect.GetLeft() + static_cast<int>(bestFocusIndex * graphRect.GetWidth() / (dataSize - 1));
		dc.SetPen(wxPen(hewColour, 2, wxPENSTYLE_SHORT_DASH));
		dc.DrawLine(bx, graphRect.GetTop(), bx, graphRect.GetBottom());
		if (!bestFocusText.empty())
		{
			dc.SetTextForeground(hewColour);
			const auto ts = dc.GetTextExtent(bestFocusText);
			const int tx = std::clamp(bx + 8, graphRect.GetLeft() + 4, graphRect.GetRight() - ts.GetWidth() - 4);
			dc.DrawText(bestFocusText, tx, graphRect.GetTop() + 6);
		}
	}

	// Placing an Exposure value
	auto exposureFinishX = 0;
	{
		dc.SetTextForeground(wxColour(0, 0, 0));
		auto exposureStr = wxString::Format(wxT("%i"), (int)m_ExposureUS / 1000);
		exposureStr += " [ms]";
		auto textSize = dc.GetTextExtent(exposureStr);
		auto startExposureTextX = 5;
		exposureFinishX = startExposureTextX + textSize.GetWidth();

		dc.DrawText
		(
			exposureStr,
			startExposureTextX,
			height - textSize.GetHeight() - 5
		);
	}

	// Placing a time stamp
	{
		dc.SetTextForeground(wxColour(255, 0, 0));

		auto textSize = dc.GetTextExtent(timestamp);
		dc.DrawText
		(
			timestamp,
			exposureFinishX + 15,
			height - textSize.GetHeight() - 5
		);
	}

	// Placing an application name
	{
		dc.SetTextForeground(wxColour(0, 0, 0));
		currTextValue = wxString("MMCam");

		widthText = dc.GetTextExtent(currTextValue).GetWidth();
		heightText = dc.GetTextExtent(currTextValue).GetHeight();
		dc.DrawText
		(
			currTextValue,
			dc.GetSize().GetWidth() - widthText - 5,
			graphRect.GetTop() / 2 - heightText / 2
		);
	}

	// Release the device context
	dc.SelectObject(wxNullBitmap);
	return bitmap;
}
auto WorkerThread::SaveGraph
(
	const wxBitmap& bitmap, 
	const wxString filePath
) -> void
{
	if (!bitmap.IsOk()) return;

	// Save the bitmap as a BMP file
	if (!bitmap.SaveFile(filePath, wxBITMAP_TYPE_BMP)) return;
}

auto WorkerThread::SaveFWHMTXTData
(
	const wxString& filePath,
	const size_t dataSize,
	const double* horizontalFWHMData,
	const double* verticalFWHMData,
	const float* firstAxisData,
	const float* secondAxisData
) -> void
{
	std::ofstream file(filePath.ToStdString()); // Create a file

	if (!file.is_open()) return;

	const double um = UmPerProcessedPixel();
	const bool haveSpots = m_SpotResults.size() >= dataSize;

	// Header: the original columns first, then the full spot analysis
	file << "First Axis Position [mm]" << '\t';

	if (secondAxisData)
		file << "Second Axis Position [mm]" << '\t';

	file << "Horizontal FWHM [um]" << '\t';
	file << "Vertical FWHM [um]";
	if (haveSpots)
	{
		file << '\t' << "HEW (EE50 diameter) [um]" << '\t' << "EE80 diameter [um]"
			<< '\t' << "D4sigma X [um]" << '\t' << "D4sigma Y [um]"
			<< '\t' << "Centroid X [px]" << '\t' << "Centroid Y [px]"
			<< '\t' << "Ellipticity" << '\t' << "Peak above background [counts]"
			<< '\t' << "Background [counts]" << '\t' << "Noise [counts]" << '\t' << "SNR"
			<< '\t' << "Integrated signal [counts]" << '\t' << "Saturated pixels" << '\t' << "Note";
	}
	file << '\n';

	for (auto i{ 0 }; i < dataSize; ++i)
	{
		file << firstAxisData[i] << '\t';

		if (secondAxisData)
			file << secondAxisData[i] << '\t';

		file << horizontalFWHMData[i] << '\t';
		file << verticalFWHMData[i];
		if (haveSpots)
		{
			const auto& r = m_SpotResults[i];
			file << '\t' << r.hew * um << '\t' << r.ee80 * um
				<< '\t' << r.d4SigmaX * um << '\t' << r.d4SigmaY * um
				<< '\t' << r.centroidX << '\t' << r.centroidY
				<< '\t' << r.ellipticity << '\t' << r.peak
				<< '\t' << r.background << '\t' << r.noise << '\t' << r.snr
				<< '\t' << r.integrated << '\t' << r.saturatedPixels << '\t' << r.status;
		}
		file << '\n';
	}

	if (haveSpots && m_HEWData)
	{
		const double bestIndex = FindBestFocusIndex(m_HEWData.get(), static_cast<unsigned>(dataSize));
		if (bestIndex >= 0.0)
		{
			const int i0 = std::clamp((int)std::floor(bestIndex), 0, (int)dataSize - 1);
			const int i1 = std::min(i0 + 1, (int)dataSize - 1);
			const double z = firstAxisData[i0] + (bestIndex - i0) * (firstAxisData[i1] - firstAxisData[i0]);
			file << "# Best focus (parabolic fit of HEW): " << z << " mm" << '\n';
		}
		file << "# Pixel size used: " << um << " um per (binned) pixel" << '\n';
	}
	file.close();  // Close the file
}
/* ___ End Worker Thread ___ */

/* ___ Start Progress Thread ___ */
ProgressThread::ProgressThread(
	cSettings* settings,
	cMain* main_frame)
	: m_Frame(main_frame), m_Settings(settings)
{}

wxThread::ExitCode ProgressThread::Entry()
{
	m_Progress = 0;
	m_ProgressMsg = "";

	wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_PROGRESS_CAPTURING);

	while (!m_Settings->IsCapturingFinished())
	{
		evt.SetInt(m_Settings->ProvideProgressValue());
		evt.SetString(m_Settings->ProvideProgressMessage());

		wxQueueEvent(m_Frame, evt.Clone());

		wxThread::This()->Sleep(100);
	}
	evt.SetInt(-1);
	wxQueueEvent(m_Frame, evt.Clone());

	return (wxThread::ExitCode)0;
}

ProgressThread::~ProgressThread()
{
	m_Frame = nullptr;
	m_Settings = nullptr;
}
/* ___ End Progress Thread ___ */

/* ___ Start ProgressBar ___ */
BEGIN_EVENT_TABLE(ProgressBar, wxFrame)
END_EVENT_TABLE()

ProgressBar::ProgressBar(wxWindow* parent, const wxPoint& pos, const wxSize& size)
	: wxFrame(parent, wxID_ANY, wxT("Progress"), pos, size, wxFRAME_FLOAT_ON_PARENT), m_MainSize(size)
{
	CreateProgressBar();
}

void ProgressBar::UpdateProgressWithMessage(const wxString& msg, const int& progress)
{
	m_ProgressPanel->SetProgress(progress);
	m_ProgressPanel->SetComment(msg);
}

void ProgressBar::UpdateElapsedTime(const uint64_t& elapsed_seconds)
{
	m_ProgressPanel->SetElapsedTime(elapsed_seconds);
}

void ProgressBar::UpdateEstimatedTime(const int& prgs, const uint64_t& elapsed_seconds)
{
	m_ProgressPanel->SetEstimatedTime(prgs, elapsed_seconds);
}

void ProgressBar::CreateProgressBar()
{
	wxSizer* const main_sizer = new wxBoxSizer(wxVERTICAL);
	m_ProgressPanel = new ProgressPanel(this, m_MainSize);
	main_sizer->Add(m_ProgressPanel, wxSizerFlags(1).Expand().Border());
	SetBackgroundColour(wxColour(255, 255, 255));
	SetSizerAndFit(main_sizer);
}

ProgressBar::~ProgressBar()
{
	//m_ProgressPanel->Destroy();
}
/* ___ End ProgressBar ___ */

/* ___ Start ProgressPanel ___ */
BEGIN_EVENT_TABLE(ProgressPanel, wxPanel)
	EVT_PAINT(ProgressPanel::PaintEvent)
	EVT_SIZE(ProgressPanel::OnSize)
END_EVENT_TABLE()

ProgressPanel::ProgressPanel(
	wxFrame* parent, const wxSize& size)
	: wxPanel(parent)
{
	SetDoubleBuffered(true);
	SetBackgroundColour(wxColour(*wxWHITE));

	SetMinSize(size);
}

void ProgressPanel::SetSize(const wxSize& new_size)
{
	m_Width = new_size.x;
	m_Height = new_size.y;
	Refresh();
}

void ProgressPanel::SetProgress(const int& progress)
{
	m_Progress = progress <= 100 && progress >= 0 ? progress : 100;
}

void ProgressPanel::SetElapsedTime(const int& elapsed_time)
{
	m_ElapsedTime = elapsed_time;

	m_ElapsedHours = elapsed_time / 3600;
	m_ElapsedMinutes = elapsed_time / 60 - m_ElapsedHours * 60;
	m_ElapsedSeconds = elapsed_time - m_ElapsedHours * 3600 - m_ElapsedMinutes * 60;
}

void ProgressPanel::SetEstimatedTime(const int& progress, const int& elapsed_time)
{
	if (progress > 0 && progress != m_PreviousEstimateProgress)
	{
		m_EstimatedTime = (double)elapsed_time / (double)progress * 100.0 - elapsed_time;
		m_PreviousEstimateProgress = progress;
	}
	else if (progress == 0)
	{
		/* Reset Estimated time variables */
		m_EstimatedTime = 0;
		m_PreviousEstimateProgress = 0;
	}

	Refresh();
}

void ProgressPanel::SetComment(const wxString& progress_comment)
{
	m_ProgressComment = progress_comment;
}

void ProgressPanel::PaintEvent(wxPaintEvent& evt)
{
	wxBufferedPaintDC dc(this);
	Render(dc);
}

void ProgressPanel::Render(wxBufferedPaintDC& dc)
{
	dc.Clear();
	wxGraphicsContext* gc{};
	gc = wxGraphicsContext::Create(dc);
	if (gc)
	{
		int borderWidthProgressRectangle{ 1 };
		gc->SetPen(wxPen(wxColour(0, 0, 0), borderWidthProgressRectangle));
		wxFont font = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
		gc->SetFont(font, *wxBLACK);
		wxGraphicsPath path = gc->CreatePath();

		wxDouble widthText{}, heightText{};
		wxString text_01("Progress");
		gc->GetTextExtent(text_01, &widthText, &heightText);

		wxDouble drawPointXText = this->GetSize().x / 2 - widthText / 2;
		wxDouble offsetYText{ 10 };
		wxDouble drawPointYText = offsetYText;
		gc->DrawText(text_01, drawPointXText, drawPointYText);

		// Progress in percents
		drawPointYText += heightText + offsetYText;
		wxString text_progress = wxString::Format(wxT("%i"), m_Progress) + "%";
		gc->GetTextExtent(text_progress, &widthText, &heightText);
		drawPointXText = this->GetSize().x / 2 - widthText / 2;
		gc->DrawText(text_progress, drawPointXText, drawPointYText);

		int leftAndRightOffsetRectangle{ 10 }; // [%]
		wxPoint startUpperLeftBorderRectangle{ this->GetSize().x * leftAndRightOffsetRectangle / 100, (int)(drawPointYText + heightText + offsetYText) };
		wxSize sizeBorderRectangle{ this->GetSize().x - this->GetSize().x * leftAndRightOffsetRectangle / 100 * 2, 40 };

		unsigned char red{}, green{}, blue{};
		green = (unsigned char)(255 * (int)m_Progress / 100);
		red = 255 - green;
		wxColour currentRectangleColour{ red, green, blue };

		gc->SetBrush(wxBrush(currentRectangleColour));
		wxDouble widthProgress = (100 - (wxDouble)m_Progress) * (wxDouble)sizeBorderRectangle.x / 100.0;
		path.AddRectangle(
			(wxDouble)startUpperLeftBorderRectangle.x + (wxDouble)sizeBorderRectangle.x - widthProgress,
			startUpperLeftBorderRectangle.y,
			widthProgress,
			(wxDouble)sizeBorderRectangle.y);
		//gc->FillPath(path);

		path.AddRectangle(
			startUpperLeftBorderRectangle.x,
			startUpperLeftBorderRectangle.y,
			sizeBorderRectangle.x,
			sizeBorderRectangle.y);
		// Drawing buffered path
		gc->DrawPath(path);

		// Progress comment
		gc->GetTextExtent(m_ProgressComment, &widthText, &heightText);
		drawPointXText = (wxDouble)startUpperLeftBorderRectangle.x + 5.0;
		drawPointYText = (wxDouble)startUpperLeftBorderRectangle.y + (wxDouble)sizeBorderRectangle.y + offsetYText;
		gc->DrawText(m_ProgressComment, drawPointXText, drawPointYText);

		// Elapsed time
		{
			wxString elapsed_text("Elapsed time: ");
			wxString elapsed_hours = m_ElapsedHours >= 10 ? wxString::Format(wxT("%i"), m_ElapsedHours) : wxString::Format(wxT("0%i"), m_ElapsedHours);
			wxString elapsed_minutes = m_ElapsedMinutes >= 10 ? wxString::Format(wxT("%i"), m_ElapsedMinutes) : wxString::Format(wxT("0%i"), m_ElapsedMinutes);
			wxString elapsed_seconds = m_ElapsedSeconds >= 10 ? wxString::Format(wxT("%i"), m_ElapsedSeconds) : wxString::Format(wxT("0%i"), m_ElapsedSeconds);
			elapsed_text += elapsed_hours + ":" + elapsed_minutes + ":" + elapsed_seconds;

			drawPointYText += heightText + offsetYText;
			gc->GetTextExtent(elapsed_text, &widthText, &heightText);
			drawPointXText = (wxDouble)startUpperLeftBorderRectangle.x + 5.0;
			gc->DrawText(elapsed_text, drawPointXText, drawPointYText);
		}

		delete gc;
	}
}

void ProgressPanel::OnSize(wxSizeEvent& evt)
{
	int newWidth{ evt.GetSize().x }, newHeight{ evt.GetSize().y };
	if (newWidth != m_Width || newHeight != m_Height)
	{
		m_Width = newWidth;
		m_Height = newHeight;
		Refresh();
	}
}
/* ___ End ProgressPanel ___ */

void cMain::CreateTransformationMenu(const wxSize& initSize, const wxColour& color)
{
	// ensure Tools menu exists
	auto transform = m_MenuBar->submenu_transformation;
	transform->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90, "Rotate 90 [deg] Left\tCtrl+Shift+R");
	transform->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90, false);
	transform->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90, "Rotate 90 [deg] Right\tCtrl+R");
	transform->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90, false);
	transform->AppendSeparator();
	transform->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H, "Mirror Horizontally");
	transform->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H, false);
	transform->AppendCheckItem(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V, "Mirror Vertically");
	transform->Enable(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V, false);

	wxMenuItem* item = new wxMenuItem
	(
		m_MenuBar->menu_tools,
		wxID_ANY,
		"Transformation",
		wxEmptyString,
		wxITEM_NORMAL,
		m_MenuBar->submenu_transformation
	);

	// Setting a bitmap to the Flip menu item
	{
		wxVector<wxBitmap> bitmaps;
		auto bitmap = wxART_SCREEN_ROTATION_ALT;
		auto client = wxART_CLIENT_MATERIAL_ROUND;

		for (auto i{ 0 }; i < 3; ++i)
			bitmaps.push_back
			(
				wxMaterialDesignArtProvider::GetBitmap
				(
					bitmap,
					client,
					wxSize(initSize.GetWidth() + i * initSize.GetWidth(), initSize.GetHeight() + i * initSize.GetHeight()),
					color
				)
			);

		item->SetBitmap(wxBitmapBundle::FromBitmaps(bitmaps));
	}

	m_MenuBar->menu_tools->Append(item);
}

void cMain::AddTransformationTools(const wxSize& size)
{
	auto* tb = m_HorizontalToolBar->tool_bar;

	// Rotate 90 [deg] CCW
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_ROTATE_LEFT;
			auto client = wxART_CLIENT_MATERIAL_ROUND;
			auto color = m_DefaultWidgetsColor;

			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		// Replace wxArtIDs with your bitmaps if you have them
		tb->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90,
			"Rot CCW",
			toolBitmap,
			wxNullBitmap,
			"Rotate 90° CCW (Ctrl+Shift+R)"
		);
	}

	// Rotate 90 [deg] CW
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_ROTATE_RIGHT;
			auto client = wxART_CLIENT_MATERIAL_ROUND;
			auto color = m_DefaultWidgetsColor;

			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		// Replace wxArtIDs with your bitmaps if you have them
		tb->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90,
			"Rot CW",
			toolBitmap,
			wxNullBitmap,
			"Rotate 90° CW (Ctrl+R)"
		);
	}

	tb->AddSeparator();

	// Mirror horizontally
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_FLIP_HORIZONTAL;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = m_DefaultWidgetsColor;

			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		// Replace wxArtIDs with your bitmaps if you have them
		tb->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H,
			"Mirror H",
			toolBitmap,
			wxNullBitmap,
			"Mirror Horizontally"
		);
	}

	// Mirror vertically
	{
		wxBitmap toolBitmap{};
		{
			auto bitmap = wxART_FLIP_VERTICAL;
			auto client = wxART_CLIENT_FLUENTUI_FILLED;
			auto color = m_DefaultWidgetsColor;

			toolBitmap = wxMaterialDesignArtProvider::GetBitmap
			(
				bitmap,
				client,
				size,
				color
			);
		}

		// Replace wxArtIDs with your bitmaps if you have them
		tb->AddCheckTool
		(
			MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V,
			"Mirror V",
			toolBitmap,
			wxNullBitmap,
			"Mirror Vertically"
		);
	}

	// route toolbar clicks via the same handlers
	tb->Bind(wxEVT_TOOL, &cMain::OnRotateCW90, this, MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90);
	tb->Bind(wxEVT_TOOL, &cMain::OnRotateCCW90, this, MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90);
	tb->Bind(wxEVT_TOOL, &cMain::OnMirrorH, this, MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H);
	tb->Bind(wxEVT_TOOL, &cMain::OnMirrorV, this, MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V);
}

void cMain::SyncTransformationUI()
{
	const bool cw = (m_Rotation == Rotation90::CW);
	const bool ccw = (m_Rotation == Rotation90::CCW);

	auto set = [&](int id, bool on) 
		{
			if (!m_MenuBar) return;
			// menu
			if (auto* it = m_MenuBar->menu_bar->FindItem(id))
				it->Check(on);
			// toolbar
			if (m_HorizontalToolBar && m_HorizontalToolBar->tool_bar)
				m_HorizontalToolBar->tool_bar->ToggleTool(id, on);
		};

	set(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90, cw);
	set(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90, ccw);
	set(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_H, m_MirrorH);
	set(MainFrameVariables::ID::MENUBAR_TOOLS_TRANSFORM_MIRROR_V, m_MirrorV);
}

void cMain::OnRotateCW90(wxCommandEvent& evt)
{
	// Toggle CW: if already CW -> None, otherwise -> CW
	m_Rotation = (m_Rotation == Rotation90::CW)
		? Rotation90::None
		: Rotation90::CW;

	if (m_Config)
	{
		// 0 = none, 1 = CW, 2 = CCW (keep your existing mapping)
		m_Config->transform_rotation =
			(m_Rotation == Rotation90::CW ? 1 :
				m_Rotation == Rotation90::CCW ? 2 : 0);

		m_Config->transform_mirror_h = m_MirrorH;
		m_Config->transform_mirror_v = m_MirrorV;

		RewriteInitializationFile();
	}

	SyncTransformationUI();

	Refresh();
	Update();
}

void cMain::OnRotateCCW90(wxCommandEvent& evt)
{
	m_Rotation = (m_Rotation == Rotation90::CCW) ? Rotation90::None : Rotation90::CCW;

	if (m_Config) 
	{
		m_Config->transform_rotation = (m_Rotation == Rotation90::CW ? 1 :
			m_Rotation == Rotation90::CCW ? 2 : 0);
		m_Config->transform_mirror_h = m_MirrorH;
		m_Config->transform_mirror_v = m_MirrorV;
		RewriteInitializationFile();
	}

	SyncTransformationUI();

	Refresh(); Update();
}

void cMain::OnMirrorH(wxCommandEvent& evt)
{
	m_MirrorH = !m_MirrorH;

	if (m_Config) 
	{
		m_Config->transform_rotation = (m_Rotation == Rotation90::CW ? 1 :
			m_Rotation == Rotation90::CCW ? 2 : 0);
		m_Config->transform_mirror_h = m_MirrorH;
		m_Config->transform_mirror_v = m_MirrorV;
		RewriteInitializationFile();
	}

	SyncTransformationUI();

	Refresh(); Update();
}

void cMain::OnMirrorV(wxCommandEvent& evt)
{
	m_MirrorV = !m_MirrorV;

	if (m_Config) 
	{
		m_Config->transform_rotation = (m_Rotation == Rotation90::CW ? 1 :
			m_Rotation == Rotation90::CCW ? 2 : 0);
		m_Config->transform_mirror_h = m_MirrorH;
		m_Config->transform_mirror_v = m_MirrorV;
		RewriteInitializationFile();
	}

	SyncTransformationUI();

	Refresh(); Update();
}

void cMain::ApplyTransformationsU16(unsigned short* data, wxSize& size)
{
	if (!data || size.GetWidth() <= 0 || size.GetHeight() <= 0)
		return;

	const int width = size.GetWidth();
	const int height = size.GetHeight();
	cv::Mat src(height, width, CV_16UC1, data);
	cv::Mat tmp;

	// Apply rotation
	if (m_Rotation == Rotation90::CW)
		cv::rotate(src, tmp, cv::ROTATE_90_CLOCKWISE);
	else if (m_Rotation == Rotation90::CCW)
		cv::rotate(src, tmp, cv::ROTATE_90_COUNTERCLOCKWISE);
	else
		src.copyTo(tmp);

	// Apply mirroring
	if (m_MirrorH)
		cv::flip(tmp, tmp, 1);  // horizontal
	if (m_MirrorV)
		cv::flip(tmp, tmp, 0);  // vertical

	// Copy transformed data back to original buffer (same pointer)
	const int newWidth = tmp.cols;
	const int newHeight = tmp.rows;
	const size_t totalPixels = static_cast<size_t>(newWidth) * newHeight;

	// If the rotation changed dimensions, you must ensure your buffer is large enough.
	// Here we just overwrite up to the original allocated space.
	std::memcpy(data, tmp.ptr<unsigned short>(), totalPixels * sizeof(unsigned short));

	// Update size to reflect new dimensions
	size.SetWidth(newWidth);
	size.SetHeight(newHeight);
}

auto cMain::OnFlatFieldCorrectionCheckBox(wxCommandEvent& evt) -> void
{
	const bool enabled = m_FlatFieldCorrectionCheckBox && m_FlatFieldCorrectionCheckBox->IsChecked();

	if (!enabled) 
	{
		m_ffHiFull.release();   m_ffLoFull.release();
		m_ffHiBinned.release(); m_ffLoBinned.release();

		m_HiGainFlatFieldFileNameTxtCtrl->SetValue("No file selected");
		m_HiGainFlatFieldFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

		m_LoGainFlatFieldFileNameTxtCtrl->SetValue("No file selected");
		m_LoGainFlatFieldFileNameTxtCtrl->SetForegroundColour(m_IncorrectFilePathColor);

		return;
	}

	// Ask for Hi first
	LoadSingleFlat("Select Hi-Gain flat", m_HiGainFlatFieldFileNameTxtCtrl.get(), m_ffHiFull);

	// Then ask for Lo
	LoadSingleFlat("Select Lo-Gain flat", m_LoGainFlatFieldFileNameTxtCtrl.get(), m_ffLoFull);

	if (m_ffHiFull.empty() || m_ffLoFull.empty()) 
	{
		if (m_FlatFieldCorrectionCheckBox)
			m_FlatFieldCorrectionCheckBox->SetValue(false);
		wxMessageBox("Flat field correction disabled due to missing flat fields.", "Info", wxOK | wxICON_INFORMATION);
	}
}

auto cMain::OnHiGainFlatFieldLoadFileBtn(wxCommandEvent& evt) -> void
{
	LoadSingleFlat("Select Hi-Gain flat", m_HiGainFlatFieldFileNameTxtCtrl.get(), m_ffHiFull);
}

auto cMain::OnLoGainFlatFieldLoadFileBtn(wxCommandEvent& evt) -> void
{
	LoadSingleFlat("Select Lo-Gain flat", m_LoGainFlatFieldFileNameTxtCtrl.get(), m_ffLoFull);
}

auto cMain::LoadSingleFlat(const wxString& title, wxTextCtrl* targetTxtCtrl, cv::Mat& dstFull) -> bool
{
	wxFileDialog dlg(
		this, 
		title,
		wxEmptyString, 
		wxEmptyString,
		"TIFF images (*.tif;*.tiff)|*.tif;*.tiff|All files (*.*)|*.*",
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);

	if (dlg.ShowModal() != wxID_OK) return false;

	const wxString path = dlg.GetPath();
	cv::Mat tmp;

	if (!MainFrameVariables::LoadU16TiffToMat(path, tmp)) 
	{
		wxMessageBox("Failed to load 16-bit TIFF.", "Error", wxOK | wxICON_ERROR);
		return false;
	}
	dstFull = std::move(tmp);

	wxFileName fn(path);
	if (targetTxtCtrl)
	{
		targetTxtCtrl->ChangeValue(fn.GetFullName());
		targetTxtCtrl->SetForegroundColour(m_CorrectFilePathColor);
	}

	// Invalidate cached binned copy
	if (&dstFull == &m_ffHiFull) m_ffHiBinned.release();
	if (&dstFull == &m_ffLoFull) m_ffLoBinned.release();
	return true;
}

auto cMain::HandleCameraDisconnected() -> void
{
	StopAllCameraThreads();

	// 1) Stop temperature polling
	if (m_TemperatureThread)
	{
		m_TemperatureThread->Stop();   // joins and deletes thread
		m_TemperatureThread.reset();
	}

	// 2) Make sure the camera object is not used anymore
	if (m_CameraControl)
	{
		// optional: if API has a disconnect/close, call it here
		// m_CameraControl->Disconnect();
		m_CameraControl.reset();
	}

	// 3) Disable all UI that assumes a live camera

	// Reuse what you already have for “no camera initialized”
	DisableControlsAfterUnsuccessfulCameraInitialization();

	if (m_CameraTelemetryPanel)
		m_CameraTelemetryPanel->ClearTelemetry();

	// Optionally hard-disable the camera notebook itself
	if (m_CameraControlNotebook)
		m_CameraControlNotebook->Enable(false);

	// Clear / neutralize camera-dependent widgets
	if (m_CameraTabControls)
	{
		//m_CameraTabControls->camSensorTemperature->ChangeValue("");
		//m_CameraTabControls->camExposure->ChangeValue("");
		m_CameraTabControls->EnableAllControls(false);
	}

	if (m_CurrentCameraSettingsPropertyGrid)
	{
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->temperature, 0.0);
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->voltage, 0.0);
		m_CurrentCameraSettingsPropertyGrid->SetPropertyValue(m_PropertiesNames->power_utilization, 0);
	}

	// Cooling state should not be considered active anymore
	m_IsCoolingDown = false;

	// Status bar info
	SetStatusText("Camera disconnected. Reconnect and reinitialize the camera.");
}

auto cMain::GetMeasurementBitmap(const bool isCapturing) -> wxBitmap
{
	const wxSize bitmapSize = wxSize(20, 20);
	const char* bitmap = wxART_MOVE_UP;
	const char* client = wxART_CLIENT_MATERIAL_ROUND;
	const wxColour startBitmapColor = wxColour(34, 177, 76);
	const wxColour stopBitmapColor = wxColour(237, 28, 36);

	return wxMaterialDesignArtProvider::GetBitmap
	(
		bitmap,
		client,
		bitmapSize,
		isCapturing ? stopBitmapColor : startBitmapColor
	);
}

auto cMain::SynchronizeExposureControlsFromCameraExposure() -> void
{
	if (m_IsSynchronizingExposureControls)
		return;

	if
		(
			!m_CameraTabControls ||
			!m_CameraTabControls->camExposure ||
			!m_SpectroscopyTabControls ||
			!m_SpectroscopyTabControls->smallExposureMsTxtCtrl
			)
	{
		return;
	}

	long exposureMs{ 1 };

	if (!m_CameraTabControls->camExposure->GetValue().ToLong(&exposureMs))
		return;

	exposureMs = std::clamp(exposureMs, 1L, 1'000'000L);

	const wxString mirroredValue = wxString::Format(wxT("%ld"), exposureMs);

	if (m_SpectroscopyTabControls->smallExposureMsTxtCtrl->GetValue() == mirroredValue)
		return;

	m_IsSynchronizingExposureControls = true;
	m_SpectroscopyTabControls->smallExposureMsTxtCtrl->ChangeValue(mirroredValue);
	m_IsSynchronizingExposureControls = false;

	m_SpectroscopySmallExposureMs = static_cast<double>(exposureMs);

	if (m_Config)
		m_Config->spectroscopy_small_exposure_ms = m_SpectroscopySmallExposureMs;
}

auto cMain::SynchronizeExposureControlsFromSpectroscopyExposure() -> void
{
	if (m_IsSynchronizingExposureControls)
		return;

	if
		(
			!m_CameraTabControls ||
			!m_CameraTabControls->camExposure ||
			!m_SpectroscopyTabControls ||
			!m_SpectroscopyTabControls->smallExposureMsTxtCtrl
			)
	{
		return;
	}

	double smallExposureMs{ 1.0 };

	if (!m_SpectroscopyTabControls->smallExposureMsTxtCtrl->GetValue().ToDouble(&smallExposureMs))
		return;

	smallExposureMs = std::clamp(smallExposureMs, 1.0, 1'000'000.0);

	/*
		The Camera tab uses integer milliseconds.
		Keep it that way unless you decide to make the Camera exposure field double-based too.
	*/
	const long cameraExposureMs = static_cast<long>(std::round(smallExposureMs));
	const wxString mirroredValue = wxString::Format(wxT("%ld"), cameraExposureMs);

	if (m_CameraTabControls->camExposure->GetValue() == mirroredValue)
		return;

	m_IsSynchronizingExposureControls = true;
	m_CameraTabControls->camExposure->ChangeValue(mirroredValue);
	m_IsSynchronizingExposureControls = false;

	m_SpectroscopySmallExposureMs = smallExposureMs;

	if (m_Config)
	{
		m_Config->default_exposure_ms = static_cast<int>(cameraExposureMs);
		m_Config->spectroscopy_small_exposure_ms = m_SpectroscopySmallExposureMs;
	}
}
