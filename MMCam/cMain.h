#pragma once
#ifndef CMAIN_H
#define CMAIN_H

#include "wx/wx.h"
#include "wx/scrolwin.h"
#include "wx/imaglist.h"
#include "wx/filefn.h"
#include "wx/textfile.h"
#include "wx/tglbtn.h"
#include "wx/statline.h"
#include "wx/valnum.h"
#include "wx/thread.h"
#include "wx/appprogress.h"
#include "wx/propgrid/propgrid.h"
#include "wx/propgrid/advprops.h"
#include "wx/progdlg.h"
#include "wx/gauge.h"
#include "wx/listctrl.h"
#include "wx/splitter.h"
#include "wx/msw/window.h"
#include "wx/timer.h"
#include "wx/aboutdlg.h"
#include "wx/file.h"

#include <string>
#include <memory>
#include <chrono>
#include <regex>
#include <algorithm>
#include <mutex>
#include <thread>
#include <vector>
#include <cmath>
#include <cstring>
#include <functional>
#include <atomic>
#include <list>

#include <nlohmann/json.hpp>

#include "cStylishComboBox.h"
#include "cHistogramPanel.h"
#include "cSpectroscopyHistogramPanel.h"
#include "cCamPreview.h"
#include "HelpLauncher.h"
#include "cSettings.h"
#include "cGenerateReportDialog.h"
#include "cCameraTelemetryPanel.h"
#include "cCameraTestDialog.h"

#include "AdvacamControl.h"
#include "MoravianInstrumentsControl.h"
#include "TucsenControl.h"
#include "XimeaControl.h"

#include "src/img/logo.xpm"

#define MAJOR_VERSION 3
#define MINOR_VERSION 1

#ifdef _DEBUG
	//#define OPEN
	//#define ANNULUS
	//#define ROI_CHECK
	//#define BACKGROUND_SUBTRACTION
#endif // _DEBUG


namespace MainFrameVariables
{
	/// State shared between the UI thread and one capture thread (live view or measurement).
	/// Stored in a std::list so addresses stay valid while threads hold pointers into it.
	struct ThreadControl
	{
		explicit ThreadControl(const wxString& id_) : id(id_) {}

		wxString id;
		std::atomic<bool> alive{ true };      ///< UI -> thread: keep running
		std::atomic<bool> finished{ false };  ///< thread -> UI: Entry() has returned / is returning
		std::unique_ptr<wxThreadHelper> helper{}; ///< owns the LiveCapturing/WorkerThread object

		/// Waits for the OS thread and frees the helper (fixes the per-start leak of thread objects)
		auto Release() -> void
		{
			if (!helper) return;
			if (auto* t = helper->GetThread(); t && t->IsAlive())
				t->Wait();
			helper.reset();
		}
	};

	enum ID
	{
		/* Menu Bar */
		MENUBAR_FILE_OPEN,
		MENUBAR_FILE_SAVE,
		MENUBAR_FILE_QUIT,
		MENUBAR_EDIT_SETTINGS,
		MENUBAR_TOOLS_ENABLE_FWHM_DISPLAYING,
		MENUBAR_TOOLS_ENABLE_FOCUS_CENTER_DISPLAYING,
		MENUBAR_TOOLS_COPY_SPOT_ANALYSIS,
		MENUBAR_TOOLS_CAMERA_TEST,
		MENUBAR_TOOLS_ENABLE_ANNULUS_DISPLAYING,
		MENUBAR_TOOLS_ENABLE_GRID_MESH_DISPLAYING,
		MENUBAR_TOOLS_ENABLE_CIRCLE_MESH_DISPLAYING,
		MENUBAR_TOOLS_CROSSHAIR,
		MENUBAR_TOOLS_VALUE_DISPLAYING,
		MENUBAR_TOOLS_IMAGE_STATISTICS,
		MENUBAR_TOOLS_FPS,
		
		MENUBAR_TOOLS_TRANSFORM_ROTATE_CW90,
		MENUBAR_TOOLS_TRANSFORM_ROTATE_CCW90,
		MENUBAR_TOOLS_TRANSFORM_MIRROR_H,
		MENUBAR_TOOLS_TRANSFORM_MIRROR_V,

		MENUBAR_WINDOW_ENABLE_DARK_MODE,
		MENUBAR_WINDOW_FULLSCREEN,
		MENUBAR_HELP_ABOUT,
		MENUBAR_HELP_APPS_VERSION,

		/* Detector X */
		RIGHT_SC_DET_X_ABS_TE_CTL,
		RIGHT_SC_DET_X_SET_BTN,
		RIGHT_SC_DET_X_REL_TE_CTL,
		RIGHT_SC_DET_X_DEC_BTN,
		RIGHT_SC_DET_X_INC_BTN,
		RIGHT_SC_DET_X_CENTER_BTN,
		RIGHT_SC_DET_X_HOME_BTN,
		/* Detector Y */
		RIGHT_SC_DET_Y_ABS_TE_CTL,
		RIGHT_SC_DET_Y_SET_BTN,
		RIGHT_SC_DET_Y_REL_TE_CTL,
		RIGHT_SC_DET_Y_DEC_BTN,
		RIGHT_SC_DET_Y_INC_BTN,
		RIGHT_SC_DET_Y_CENTER_BTN,
		RIGHT_SC_DET_Y_HOME_BTN,
		/* Detector Z */
		RIGHT_SC_DET_Z_ABS_TE_CTL,
		RIGHT_SC_DET_Z_SET_BTN,
		RIGHT_SC_DET_Z_REL_TE_CTL,
		RIGHT_SC_DET_Z_DEC_BTN,
		RIGHT_SC_DET_Z_INC_BTN,
		RIGHT_SC_DET_Z_CENTER_BTN,
		RIGHT_SC_DET_Z_HOME_BTN,

		/* Optics X */
		RIGHT_SC_OPT_X_ABS_TE_CTL,
		RIGHT_SC_OPT_X_SET_BTN,
		RIGHT_SC_OPT_X_REL_TE_CTL,
		RIGHT_SC_OPT_X_DEC_BTN,
		RIGHT_SC_OPT_X_INC_BTN,
		RIGHT_SC_OPT_X_CENTER_BTN,
		RIGHT_SC_OPT_X_HOME_BTN,	
		/* Optics Y */
		RIGHT_SC_OPT_Y_ABS_TE_CTL,
		RIGHT_SC_OPT_Y_SET_BTN,
		RIGHT_SC_OPT_Y_REL_TE_CTL,
		RIGHT_SC_OPT_Y_DEC_BTN,
		RIGHT_SC_OPT_Y_INC_BTN,
		RIGHT_SC_OPT_Y_CENTER_BTN,
		RIGHT_SC_OPT_Y_HOME_BTN,
		/* Optics Z */
		RIGHT_SC_OPT_Z_ABS_TE_CTL,
		RIGHT_SC_OPT_Z_SET_BTN,
		RIGHT_SC_OPT_Z_REL_TE_CTL,
		RIGHT_SC_OPT_Z_DEC_BTN,
		RIGHT_SC_OPT_Z_INC_BTN,
		RIGHT_SC_OPT_Z_CENTER_BTN,
		RIGHT_SC_OPT_Z_HOME_BTN,

		/* Aux X */
		RIGHT_SC_AUX_X_ABS_TE_CTL,
		RIGHT_SC_AUX_X_SET_BTN,
		RIGHT_SC_AUX_X_REL_TE_CTL,
		RIGHT_SC_AUX_X_DEC_BTN,
		RIGHT_SC_AUX_X_INC_BTN,
		RIGHT_SC_AUX_X_CENTER_BTN,
		RIGHT_SC_AUX_X_HOME_BTN,	
		/* Aux Y */
		RIGHT_SC_AUX_Y_ABS_TE_CTL,
		RIGHT_SC_AUX_Y_SET_BTN,
		RIGHT_SC_AUX_Y_REL_TE_CTL,
		RIGHT_SC_AUX_Y_DEC_BTN,
		RIGHT_SC_AUX_Y_INC_BTN,
		RIGHT_SC_AUX_Y_CENTER_BTN,
		RIGHT_SC_AUX_Y_HOME_BTN,
		/* Aux Z */
		RIGHT_SC_AUX_Z_ABS_TE_CTL,
		RIGHT_SC_AUX_Z_SET_BTN,
		RIGHT_SC_AUX_Z_REL_TE_CTL,
		RIGHT_SC_AUX_Z_DEC_BTN,
		RIGHT_SC_AUX_Z_INC_BTN,
		RIGHT_SC_AUX_Z_CENTER_BTN,
		RIGHT_SC_AUX_Z_HOME_BTN,

		/* Stage controllers - shared stop button, below all three notebooks */
		RIGHT_SC_STOP_ALL_BTN,

		/* Tools */
		RIGHT_TOOLS_CROSSHAIR_AVERAGING_WIDTH_TXT_CTRL,
		RIGHT_TOOLS_CROSSHAIR_ADAPTIVE_SCALING_CHECKBOX,
		RIGHT_TOOLS_GRID_MESH_STEP_TXT_CTRL,
		RIGHT_TOOLS_CIRCLE_MESH_STEP_TXT_CTRL,
		RIGHT_TOOLS_ANNULUS_CENTER_X_TXT_CTRL,
		RIGHT_TOOLS_ANNULUS_CENTER_Y_TXT_CTRL,
		RIGHT_TOOLS_ANNULUS_R1_TXT_CTRL,
		RIGHT_TOOLS_ANNULUS_R2_TXT_CTRL,
		RIGHT_TOOLS_ANNULUS_LIST_CTRL,
		RIGHT_TOOLS_ANNULUS_ADD_TO_LIST_BTN,
		RIGHT_TOOLS_ANNULUS_REMOVE_FROM_LIST_BTN,

		/* Postprocessing */
		// Background Subtraction
		RIGHT_TOOLS_BACKGROUND_SUBTRACTION_CHECKBOX,
		RIGHT_TOOLS_BACKGROUND_SUBTRACTION_FILENAME_TXT_CTRL,
		RIGHT_TOOLS_BACKGROUND_SUBTRACTION_LOAD_FILE_BTN,

		// Flat Field Correction
		RIGHT_TOOLS_FLAT_FIELD_CORRECTION_CHECKBOX,
		RIGHT_TOOLS_HI_GAIN_FLAT_FIELD_FILENAME_TXT_CTRL,
		RIGHT_TOOLS_LO_GAIN_FLAT_FIELD_FILENAME_TXT_CTRL,
		RIGHT_TOOLS_HI_GAIN_FLAT_FIELD_LOAD_FILE_BTN,
		RIGHT_TOOLS_LO_GAIN_FLAT_FIELD_LOAD_FILE_BTN,

		// Filtering
		RIGHT_TOOLS_MEDIAN_BLUR_CHECKBOX,

		/* Camera */
		RIGHT_CAM_NOTEBOOK,
		RIGHT_CAM_TEMPERATURE_TXT_CTL,
		RIGHT_CAM_EXPOSURE_TXT_CTL,
		RIGHT_CAM_BINNING_CHOICE,
		RIGHT_CAM_COLORMAP_COMBOBOX,
		RIGHT_CAM_MANUFACTURER_CHOICE,
		RIGHT_CAM_SINGLE_SHOT_BTN,
		RIGHT_CAM_SAVE_LIVE_IMAGES_CHECKBOX,
		RIGHT_CAM_START_STOP_LIVE_CAPTURING_TGL_BTN,

		// ROI
		RIGHT_CAM_ROI_CENTRICAL_MODE_CHECK_BOX,
		RIGHT_CAM_ROI_START_X_TXT_CTRL,
		RIGHT_CAM_ROI_START_Y_TXT_CTRL,
		RIGHT_CAM_ROI_WIDTH_TXT_CTRL,
		RIGHT_CAM_ROI_HEIGHT_TXT_CTRL,
		RIGHT_CAM_ROI_REFRESH_BTN,

		RIGHT_CAM_CROSS_HAIR_POS_X_TXT_CTRL,
		RIGHT_CAM_CROSS_HAIR_POS_Y_TXT_CTRL,
		RIGHT_CAM_CROSS_HAIR_SET_POS_TGL_BTN,
		RIGHT_CAM_ACTUAL_PARAMETERS_PROPERTY_GRID,

		/* Spectroscopy */
		RIGHT_CAM_SPECTROSCOPY_ENABLE_CHECKBOX,
		RIGHT_CAM_SPECTROSCOPY_SMALL_EXPOSURE_MS_TXT_CTRL,
		RIGHT_CAM_SPECTROSCOPY_CYCLE_COUNT_TXT_CTRL,
		RIGHT_CAM_SPECTROSCOPY_THRESHOLD_TXT_CTRL,
		RIGHT_CAM_SPECTROSCOPY_NEIGHBOR_RADIUS_TXT_CTRL,
		RIGHT_CAM_SPECTROSCOPY_OUTPUT_FORMAT_CHOICE,
		RIGHT_CAM_SPECTROSCOPY_RESET_BTN,
		RIGHT_CAM_SPECTROSCOPY_EXPORT_BTN,

		/* Histogram */
		HISTOGRAM_LEFT_BORDER_TXT_CTRL,
		HISTOGRAM_RIGHT_BORDER_TXT_CTRL,

		/* Measurement */
		RIGHT_MT_OUT_FLD_TEXT_CTRL,
		RIGHT_MT_OUT_FLD_BTN,
		RIGHT_MT_FIRST_STAGE_CHOICE,
		RIGHT_MT_FIRST_STAGE_START,
		RIGHT_MT_FIRST_STAGE_STEP,
		RIGHT_MT_FIRST_STAGE_FINISH,
		RIGHT_MT_SECOND_STAGE_CHOICE,
		RIGHT_MT_SECOND_STAGE_START,
		RIGHT_MT_SECOND_STAGE_STEP,
		RIGHT_MT_SECOND_STAGE_FINISH,
		RIGHT_MY_GENERATE_REPORT_BTN,
		RIGHT_MT_START_STOP_MEASUREMENT,

		/* Live Capturing */
		THREAD_LIVE_CAPTURING,

		/* Progress */
		THREAD_PROGRESS_CAPTURING,

		/* Temperature polling */
		THREAD_TEMPERATURE,

		/* Stage moves triggered from the UI - run off the main thread so the
		   Stop button stays clickable while a move is in progress */
		THREAD_MOTOR_MOVE_FINISHED,
		THREAD_STOP_ALL_FINISHED,

		THREAD_SINGLE_SHOT_CAPTURE,	
		SINGLE_SHOT_EXPOSURE_TIMER,

		CONTINUOUS_EXPOSURE_TIMER,
	};

	enum CameraControlNotebookPage
	{
		CAMERA,
		ROI,
		CAMERA_PARAMETERS,
		SPECTROSCOPY,
		POSTPROCESSING
	};

	enum BinningModes
	{
		BINNING_SUM,
		BINNING_AVERAGE
	};
	
	struct InitializationFileStructure 
	{
		bool dark_mode_on{ true };
		bool system_appearance_extracted{ false };
		bool display_histogram{ true };
		bool display_pixel_value{ true };
		bool display_image_stats{ true };
		bool display_live_view_fps{ true };
		bool disable_report_generator{};
		bool crosshair_adaptive_scaling{ true };

		bool binning_sum_mode{ false };
		bool median_blur_on{ false };

		// image transform persistence
		int  transform_rotation{ 0 }; // 0=None, 1=CW90, 2=CCW90
		bool transform_mirror_h{ false };
		bool transform_mirror_v{ false };

		double crop_size_mm = 0.5;
		double crop_size_circle_mm = 1.5;
		double default_sensor_temperature_degC = 25.0;
		double default_cooled_sensor_temperature_degC = 15.0;

		double default_motors_step_first_tab = 1.0;
		double default_motors_step_second_tab = 0.1;
		double default_motors_step_third_tab = 0.1;

		int crosshair_averaging_width = 1;
		int circle_mesh_step_px = 100;
		int grid_mesh_step_px = 150;
		int default_colormap = 0;
		int default_binning = 1;
		int default_exposure_ms = 100;

		bool spectroscopy_enabled{ false };
		double spectroscopy_small_exposure_ms{ 300.0 };
		int spectroscopy_cycle_count{ 10 };
		int spectroscopy_threshold{ 500 };
		int spectroscopy_neighbor_radius_px{ 1 };

		int median_blur_ksize = 3;
		
		std::string default_motors_name_first_tab{ "Detector" };
		std::string default_motors_name_second_tab{ "Optics" };
		std::string default_motors_name_third_tab{ "Aux" };

		std::string upload_report_folder{};
		std::string work_station{};
		std::vector<std::string> xrayImagesCaptions{};

		// Camera chosen in Settings: "work_station", "automatic" or "detected"
		std::string camera_selection_mode{ "work_station" };
		std::string camera_selection_manufacturer{};   // for "detected", e.g. MORAVIAN_INSTRUMENTS
		std::string camera_selection_id{};             // for "detected", e.g. 21140
		std::map<std::string, double> camera_pixel_sizes_um{}; // "MORAVIAN_INSTRUMENTS:21140" -> 3.76

		// Serialize/Deserialize; keys missing in an older MMCam.ini keep their defaults
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT
		(
			InitializationFileStructure, 
			dark_mode_on,
			system_appearance_extracted,
			display_histogram,
			display_pixel_value,
			display_image_stats,
			display_live_view_fps,
			disable_report_generator,
			crosshair_adaptive_scaling,

			binning_sum_mode,
			median_blur_on,

			transform_rotation,
			transform_mirror_h,
			transform_mirror_v,

			crop_size_mm, 
			crop_size_circle_mm, 
			default_sensor_temperature_degC,
			default_cooled_sensor_temperature_degC,

			default_motors_step_first_tab,
			default_motors_step_second_tab,
			default_motors_step_third_tab,

			crosshair_averaging_width,
			circle_mesh_step_px,
			grid_mesh_step_px,
			default_colormap,
			default_binning,
			default_exposure_ms,

			spectroscopy_enabled,
			spectroscopy_small_exposure_ms,
			spectroscopy_cycle_count,
			spectroscopy_threshold,
			spectroscopy_neighbor_radius_px,

			median_blur_ksize,

			default_motors_name_first_tab,
			default_motors_name_second_tab,
			default_motors_name_third_tab,

			upload_report_folder,
			work_station,
			xrayImagesCaptions,

			camera_selection_mode,
			camera_selection_manufacturer,
			camera_selection_id,
			camera_pixel_sizes_um
		)
	};

	struct MenuBar
	{
		wxMenuBar* menu_bar{};
		wxMenu* menu_file{};
		wxMenu* menu_edit{};
		wxMenu* menu_tools{};
		wxMenu* submenu_transformation{}, *submenu_intensity_profile{};
		wxMenu* menu_window{};
		wxMenu* menu_help{};

		MenuBar() :
			menu_bar(new wxMenuBar()),
			menu_file(new wxMenu()),
			menu_edit(new wxMenu()),
			menu_tools(new wxMenu()),
			submenu_transformation(new wxMenu()),
			submenu_intensity_profile(new wxMenu()),
			menu_window(new wxMenu()),
			menu_help(new wxMenu()) {};
		~MenuBar()
		{
			menu_file->~wxMenu();
			menu_edit->~wxMenu();
			submenu_transformation->~wxMenu();
			submenu_intensity_profile->~wxMenu();
			menu_tools->~wxMenu();
			menu_window->~wxMenu();
			menu_help->~wxMenu();
			menu_bar->~wxMenuBar();
		}
	};
	
	struct ToolBar
	{
		wxToolBar* tool_bar{};
		ToolBar() {};
	};

	struct ImageColormapComboBox
	{
		std::unique_ptr<cStylishComboBox> stylish_combo_box{};
		wxArrayString colormap_names{};
		ImageColormapComboBox()
		{
			colormap_names.Add("Grayscale");
			colormap_names.Add("Invert");
			colormap_names.Add("Jet");
			colormap_names.Add("16 Colors");
			colormap_names.Add("Cool");
			colormap_names.Add("Hot");
			colormap_names.Add("Winter");
			colormap_names.Add("Copper");
		};
	};

	struct CameraTabControls
	{
		std::unique_ptr<wxTextCtrl> camSensorTemperature{}, camExposure{};
		std::unique_ptr<wxChoice> camBinning{};
		std::unique_ptr<wxButton> singleShotBtn{};
		std::unique_ptr<wxCheckBox> saveCapturedImagesCheckBox{};
		std::unique_ptr<wxToggleButton> startStopLiveCapturingTglBtn{};
		std::unique_ptr<wxTextCtrl> crossHairPosXTxtCtrl{}, crossHairPosYTxtCtrl{};

		auto SetLiveCapturingBitmapColor(const bool isCapturing) -> void
		{
			if (!startStopLiveCapturingTglBtn) return;

			startStopLiveCapturingTglBtn->SetBitmap(GetLiveCapturingBitmap(isCapturing));
			startStopLiveCapturingTglBtn->SetLabel(isCapturing ? "Stop live view" : "Live view");
		}

		auto GetLiveCapturingBitmap(const bool isCapturing) -> wxBitmap
		{
			const wxSize bitmapSize = wxSize(20, 20);
			const char* liveCapturingBitmap = wxART_VIDEOCAM;
			const char* liveCapturingClient = wxART_CLIENT_MATERIAL_ROUND;
			const wxColour liveCapturingStartBitmapColor = wxColour(34, 177, 76);
			const wxColour liveCapturingStopBitmapColor = wxColour(237, 28, 36);

			return wxMaterialDesignArtProvider::GetBitmap
			(
				liveCapturingBitmap,
				liveCapturingClient,
				bitmapSize,
				isCapturing ? liveCapturingStopBitmapColor : liveCapturingStartBitmapColor
			);
		}

		auto EnableAllControls(const bool enable = true) -> void
		{
			camSensorTemperature->Enable(enable);
			camExposure->Enable(enable);

			camBinning->Enable(enable);

			singleShotBtn->Enable(enable);

			saveCapturedImagesCheckBox->Enable(enable);
			startStopLiveCapturingTglBtn->Enable(enable);

			crossHairPosXTxtCtrl->Enable(enable);
			crossHairPosYTxtCtrl->Enable(enable);
		};

	};

	struct SpectroscopyTabControls
	{
		std::unique_ptr<wxCheckBox> enableCheckBox{};
		std::unique_ptr<wxTextCtrl> smallExposureMsTxtCtrl{};
		std::unique_ptr<wxTextCtrl> cycleCountTxtCtrl{};
		std::unique_ptr<wxTextCtrl> thresholdTxtCtrl{};
		std::unique_ptr<wxTextCtrl> neighborRadiusTxtCtrl{};
		std::unique_ptr<wxChoice> outputFormatChoice{};
		std::unique_ptr<wxBitmapButton> resetBtn{};
		std::unique_ptr<wxBitmapButton> exportBtn{};
		std::unique_ptr<wxStaticText> statusText{};

		auto EnableAllControls(const bool enable = true) -> void
		{
			if (smallExposureMsTxtCtrl) smallExposureMsTxtCtrl->Enable(enable);
			if (cycleCountTxtCtrl) cycleCountTxtCtrl->Enable(enable);
			if (thresholdTxtCtrl) thresholdTxtCtrl->Enable(enable);
			if (neighborRadiusTxtCtrl) neighborRadiusTxtCtrl->Enable(enable);
			if (outputFormatChoice) outputFormatChoice->Enable(enable);
			if (resetBtn) resetBtn->Enable(enable);
			if (exportBtn) exportBtn->Enable(enable);
		}
	};

	struct CameraROITabControls
	{
		std::unique_ptr<wxCheckBox> centricalMode{};

		std::unique_ptr<wxTextCtrl> startX_px{}, startY_px{};
		std::unique_ptr<wxTextCtrl> width_px{}, height_px{};

		std::unique_ptr<wxBitmapButton> refresh{};

		auto EnableStartPositionControls(const bool enable = true) -> void
		{
			startX_px->Enable(enable);
			startY_px->Enable(enable);
		}

		auto EnableAllControls(const bool enable = true) -> void
		{
			if (!centricalMode) return;
			if (!startX_px || !startY_px) return;
			if (!width_px || !height_px) return;
			if (!refresh) return;

			centricalMode->Enable(enable);

			auto isCentricalModeOn = centricalMode->GetValue();

			if (isCentricalModeOn)
			{
				startX_px->Enable(false);
				startY_px->Enable(false);
			}
			else
			{
				startX_px->Enable(enable);
				startY_px->Enable(enable);
			}

			width_px->Enable(enable);
			height_px->Enable(enable);

			refresh->Enable(enable);
		}
	};

	struct ToolsTabControls
	{
		std::unique_ptr<wxTextCtrl> crosshairAveragingWidthTxtCtrl{};
		std::unique_ptr<wxCheckBox> crosshairAdaptiveScalingCheckBox{};
		std::unique_ptr<wxTextCtrl> gridMeshStepTxtCtrl{}, circleMeshStepTxtCtrl{};
		/// Mesh centre (1-based pixels); empty = follow the image centre. Owned by their page.
		wxTextCtrl* gridMeshCentreXTxtCtrl{}, * gridMeshCentreYTxtCtrl{};
		wxTextCtrl* circleMeshCentreXTxtCtrl{}, * circleMeshCentreYTxtCtrl{};
		std::unique_ptr<wxTextCtrl> annulusCenterXTxtCtrl{}, annulusCenterYTxtCtrl{}, annulusR1TxtCtrl{}, annulusR2TxtCtrl{};
		std::unique_ptr<wxListCtrl> annulusListCtrl{};
		std::unique_ptr<wxBitmapButton> addAnnulusToListBtn{}, removeAnnulusFromListBtn{};
	};

	struct StepperControl
	{
		wxTextCtrl* absolute_text_ctrl{}, *relative_text_ctrl{};
		wxButton* set_btn{}, * increment_btn{}, * decrement_btn{};
		wxBitmapButton* center_btn{}, * home_btn{};

		void EnableAllControls(bool enable = true)
		{
			absolute_text_ctrl->Enable(enable);
			relative_text_ctrl->Enable(enable);
			set_btn->Enable(enable);
			increment_btn->Enable(enable);
			decrement_btn->Enable(enable);
			center_btn->Enable(enable);
			home_btn->Enable(enable);
		}
	};

	struct MeasurementStage
	{
		wxChoice* stage{};
		wxTextCtrl* start{}, * step{}, * finish{};
		wxArrayString motors;

		MeasurementStage()
		{
			motors.Add("None");
			motors.Add("Detector X");
			motors.Add("Detector Y");
			motors.Add("Detector Z");
			motors.Add("Optics X");
			motors.Add("Optics Y");
			motors.Add("Optics Z");
			motors.Add("Aux X");
			motors.Add("Aux Y");
			motors.Add("Aux Z");
		};

		void SetMotorBaseNames(const wxString& n1, const wxString& n2, const wxString& n3)
		{
			motors.Clear();
			motors.Add("None");
			motors.Add(n1 + " X"); motors.Add(n1 + " Y"); motors.Add(n1 + " Z");
			motors.Add(n2 + " X"); motors.Add(n2 + " Y"); motors.Add(n2 + " Z");
			motors.Add(n3 + " X"); motors.Add(n3 + " Y"); motors.Add(n3 + " Z");
			if (stage) { stage->Set(motors); if (stage->GetSelection() == wxNOT_FOUND) stage->SetSelection(0); }
		}

		void EnableAllControls(const bool enable = true)
		{
			stage->Enable(enable);
			start->Enable(enable);
			step->Enable(enable);
			finish->Enable(enable);
		}
	};
	/* Struct to transfer axis data to WorkerThread */
	struct AxisMeasurement
	{
		int axis_number{ -1 };
		float start{}, step{}, finish{};
		int step_number{};
	};

	struct ImagesFilePaths
	{
		wxString opticsScheme{}, logoPath{}, fwhmPath{}, gainPath{};
		wxArrayString optimalPositionArray{};
		wxString best2DImage{}, best3DImage{}, bestHorizontalProfile{}, bestVerticalProfile{}, bestGreyscaleImage{};
		wxArrayString circleArray{};
		wxArrayString xRayArray{};
	};

	struct PropertiesNames
	{
		wxString id{ "ID" };
		wxString temperature{ "Sensor Temperature [degC]" };
		wxString voltage{ "Supply Voltage [V]" };
		wxString power_utilization{ "Power Utilization [%]" };
		wxString depth{ "Depth [bit]" };
		wxString shortest_exposure_ms{ "Shortest Exposure [ms]" };
		wxString longest_exposure_ms{ "Longest Exposure [ms]" };
		wxString sensor_width_px{ "Sensor Width [px]" };
		wxString sensor_height_px{ "Sensor Height [px]" };
		wxString sensor_width_um{ "Sensor Width [um]" };
		wxString sensor_height_um{ "Sensor Height [um]" };

		wxString firmware_version{ "Firmware Version" };
	};

	struct TelemetryData
	{
		double temperature_degC{};
		double supply_voltage_V{};
		int power_utilization_pct{ -1 }; // -1 if unknown/unavailable
	};

	struct MotorMovePayload
	{
		float newPosition{};
		int controlIndex{};
		int motorType{}; // SettingsVariables::MotorsNames, stored as int for the payload
	};

	struct LiveFramePayload
	{
		std::unique_ptr<unsigned short[]> img; // owns image buffer
		int width = 0;
		int height = 0;
		int exposure_us = 0;

		TelemetryData telemetry{};

		bool spectroscopyBatch{ false };
		bool spectroscopyBatchFinished{ true };
		unsigned long long spectroscopyFrameIndex{ 0 };
		unsigned long long spectroscopyFrameCount{ 1 };
		unsigned long long spectroscopyCycleIndex{ 0 };
	};

	struct SingleShotPayload
	{
		bool ok{ false };
		bool exposureStarted{ false };
		wxString err;

		std::vector<unsigned short> img; // copied buffer
		int w{ 0 };
		int h{ 0 };
		int binning{ 1 };
		CameraControlVariables::ImageDataTypes dataType{};
		std::string outFilePath;

		bool spectroscopyBatch{ false };
		bool spectroscopyBatchFinished{ true };
		int spectroscopyFrameIndex{ 0 };
		int spectroscopyFrameCount{ 1 };

		std::string spectroscopyHistogramBaseFilePath;
	};

	static auto BinImageData
	(
		unsigned short* inDataPtr, 
		unsigned short* outDataPtr, 
		const unsigned short binning, 
		const int originalImgWidth,
		const wxSize outImgSize,
		const BinningModes binningMode
	) -> void
	{
		if (!inDataPtr || !outDataPtr) return;

		if (binning == 1)
		{
			memcpy
			(
				outDataPtr, 
				inDataPtr, 
				sizeof(unsigned short) * outImgSize.GetWidth() * outImgSize.GetHeight()
			);
		}

		auto calculatePixelsInsideTheBinning = [&]
		(
			unsigned short* dataStart,
			int currStartX = 0, // Remove after DUBUG
			int currStartY = 0 // Remove after DUBUG
			)
			{
				unsigned long long sum{};
				unsigned long long position{};
				for (auto y{ 0 }; y < binning; ++y)
				{
					for (auto x{ 0 }; x < binning; ++x)
					{
						position = y * originalImgWidth + x;
						sum += static_cast<unsigned long long>(dataStart[position]);
					}
				}
				auto value = binningMode == MainFrameVariables::BINNING_SUM
					? sum
					: static_cast<unsigned long long>(sum / pow(binning, 2));
				auto valueInBounds = static_cast<unsigned short>(
					std::max((unsigned long long)0,
						std::min((unsigned long long)std::numeric_limits<unsigned short>::max(), value)
					));

				return valueInBounds;
			};

		auto calculateBinningPixelsOnTile = [&]
		(
			unsigned short* origDataStart,
			unsigned short* outDataStart,
			wxPoint start,
			wxPoint finish
			)
			{
				unsigned long long inPosition{};
				unsigned long long outPosition{};

				const auto width = finish.x - start.x;
				const auto height = finish.y - start.y;
				for (auto y{ 0 }; y < height; ++y)
				{
					for (auto x{ start.x }; x < finish.x; ++x)
					{
						inPosition = (y * originalImgWidth + x) * binning;
						outPosition = y * width + x;
						outDataStart[outPosition] = calculatePixelsInsideTheBinning(&origDataStart[inPosition], x, y);
					}
				}
			};

		auto applySoftwareBinningMultithread = [&]()
			{
				// Check number of threads on the current machine
				auto numThreads = std::thread::hardware_concurrency();
	#ifdef _DEBUG
				numThreads = 1;
	#endif // _DEBUG

				std::vector<std::thread> threads;
				threads.reserve(numThreads);

				unsigned int tileSize{};
				unsigned int outImgWidth = outImgSize.GetWidth();
				unsigned int outImgHeight = outImgSize.GetHeight();

				tileSize = outImgHeight % numThreads > 0 ? outImgHeight / numThreads + 1 : outImgHeight / numThreads;
				tileSize = tileSize > 0 ? tileSize : 1;

				for (auto i{ 0 }; i < (int)numThreads; ++i)
				{
					wxPoint start{}, finish{};
					start.x = 0;
					finish.x = outImgWidth;

					start.y = i * tileSize;
					finish.y = (i + 1) * tileSize > outImgHeight ? outImgHeight : (i + 1) * tileSize;

					unsigned long long position = (start.y * originalImgWidth + start.x) * binning;
					threads.emplace_back
					(
						std::thread
						(
							calculateBinningPixelsOnTile,
							&inDataPtr[position],
							&outDataPtr[start.y * outImgWidth + start.x],
							start, finish
						)
					);
				}
				for (auto& thread : threads)
				{
					thread.join();
				}

				// Here we can deallocate input data pointer because it's not necessary to hold this huge amount of memory in buffer
				inDataPtr = nullptr;
			};

		applySoftwareBinningMultithread();
	}

	static auto SubtractImages
	(
		unsigned short* const imgDataPtr,
		unsigned short* const backgroundImgDataPtr,
		const wxSize& imgSize
	) -> void
	{
		if (!imgDataPtr || !backgroundImgDataPtr) return;
		const auto total = static_cast<size_t>(imgSize.GetWidth()) * static_cast<size_t>(imgSize.GetHeight());

		const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
		const size_t chunk = (total + hw - 1) / hw;

		auto worker = [&](size_t begin, size_t end) {
			for (size_t i = begin; i < end; ++i) {
				int v = static_cast<int>(imgDataPtr[i]) - static_cast<int>(backgroundImgDataPtr[i]);
				imgDataPtr[i] = static_cast<unsigned short>(v > 0 ? v : 0);
			}
			};

		std::vector<std::thread> ts;
		ts.reserve(hw);
		for (unsigned t = 0; t < hw; ++t) {
			size_t begin = t * chunk;
			if (begin >= total) break;
			size_t end = std::min(total, begin + chunk);
			ts.emplace_back(worker, begin, end);
		}
		for (auto& th : ts) th.join();
	}

	static auto ApplyMedianFilter
	(
		unsigned short* const imgDataPtr,
		const wxSize& imgSize,
		const CameraControlVariables::ImageDataTypes& imgDataType,
		int ksize // odd >= 1
	) -> void
	{
		if (!imgDataPtr || ksize < 1 || (ksize % 2) == 0) return;

		unsigned short max_value = imgDataType == CameraControlVariables::ImageDataTypes::RAW_12BIT ? 4'095 : USHRT_MAX;

		const int W = imgSize.GetWidth();
		const int H = imgSize.GetHeight();
		if (W <= 0 || H <= 0) return;

		const size_t total = static_cast<size_t>(W) * static_cast<size_t>(H);
		std::vector<uint16_t> out(total);

		const int r = ksize / 2;
		const uint32_t target = static_cast<uint32_t>((ksize * ksize) / 2);

		auto clamp = [](int v, int lo, int hi) -> int {
			return v < lo ? lo : (v > hi ? hi : v);
			};

		const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
		const int rows_per = (H + static_cast<int>(hw) - 1) / static_cast<int>(hw);

		auto worker = [&](int y0, int y1) {
			std::vector<uint32_t> hist(max_value + 1);

			auto find_median = [&]() -> uint16_t {
				uint32_t acc = 0;
				for (int v = 0; v < max_value + 1; ++v) {
					acc += hist[static_cast<size_t>(v)];
					if (acc > target) return static_cast<uint16_t>(v);
				}
				return max_value;
				};

			for (int y = y0; y < y1; ++y) {
				std::fill(hist.begin(), hist.end(), 0u);

				const int wy0 = y - r;
				const int wy1 = y + r;

				// Build initial histogram for x = 0 window
				for (int yy = wy0; yy <= wy1; ++yy) {
					const int cy = clamp(yy, 0, H - 1);
					for (int xx = -r; xx <= r; ++xx) {
						const int cx = clamp(xx, 0, W - 1);
						const uint16_t v = imgDataPtr[static_cast<size_t>(cy) * W + cx];
						++hist[v];
					}
				}

				// x = 0
				out[static_cast<size_t>(y) * W + 0] = find_median();

				// Slide window across x
				for (int x = 1; x < W; ++x) {
					const int x_remove = x - 1 - r;
					const int x_add = x + r;

					for (int yy = wy0; yy <= wy1; ++yy) {
						const int cy = clamp(yy, 0, H - 1);

						const int cxr = clamp(x_remove, 0, W - 1);
						const uint16_t vr = imgDataPtr[static_cast<size_t>(cy) * W + cxr];
						--hist[vr];

						const int cxa = clamp(x_add, 0, W - 1);
						const uint16_t va = imgDataPtr[static_cast<size_t>(cy) * W + cxa];
						++hist[va];
					}

					out[static_cast<size_t>(y) * W + x] = find_median();
				}
			}
			};

		std::vector<std::thread> ts;
		ts.reserve(hw);
		for (unsigned t = 0; t < hw; ++t) {
			const int y_begin = static_cast<int>(t) * rows_per;
			if (y_begin >= H) break;
			const int y_end = std::min(H, y_begin + rows_per);
			ts.emplace_back(worker, y_begin, y_end);
		}
		for (auto& th : ts) th.join();

		std::copy(out.begin(), out.end(), imgDataPtr);
	}

	static bool LoadU16TiffToMat(const wxString& path, cv::Mat& out)
	{
		// wxImage can't read 16-bit grayscale well; use OpenCV
		// imread with IMREAD_UNCHANGED to keep 16UC1
		cv::Mat m = cv::imread(std::string(path.mb_str()), cv::IMREAD_UNCHANGED);
		if (m.empty() || m.type() != CV_16UC1) return false;
		out = m;
		return true;
	}

	static double MeanU16(const cv::Mat& m)
	{
		// fast mean on 16-bit
		cv::Scalar meanV = cv::mean(m);
		return meanV[0];
	}

	static wxRect GetRequestedRoi0Based
	(
		const CameraROITabControls* roiUi,
		int sensorW, int sensorH
	)
	{
		// Defaults
		int sx1 = 1, sy1 = 1, w = sensorW, h = sensorH;

		if (roiUi && roiUi->startX_px) roiUi->startX_px->GetValue().ToInt(&sx1);
		if (roiUi && roiUi->startY_px) roiUi->startY_px->GetValue().ToInt(&sy1);
		if (roiUi && roiUi->width_px)  roiUi->width_px->GetValue().ToInt(&w);
		if (roiUi && roiUi->height_px) roiUi->height_px->GetValue().ToInt(&h);

		// Guard / clamp 1-based inputs
		sx1 = std::max(1, std::min(sx1, sensorW));
		sy1 = std::max(1, std::min(sy1, sensorH));
		w = std::max(1, std::min(w, sensorW));
		h = std::max(1, std::min(h, sensorH));

		// Clamp size so end stays inside sensor (note sx1/sy1 are 1-based here)
		if (sx1 - 1 + w > sensorW) w = sensorW - (sx1 - 1);
		if (sy1 - 1 + h > sensorH) h = sensorH - (sy1 - 1);

		// Convert to 0-based
		const int sx0 = sx1 - 1;
		const int sy0 = sy1 - 1;

		return wxRect(sx0, sy0, w, h);
	}

	static void CropU16Rect
	(
		const unsigned short* src,
		int srcW, int srcH,
		const wxRect& roi,
		unsigned short* dst // roi.w * roi.h
	) 
	{
		if (!src || !dst) return;
		if (roi.x < 0 || roi.y < 0) return;
		if (roi.x + roi.width > srcW) return;
		if (roi.y + roi.height > srcH) return;

		for (int y = 0; y < roi.height; ++y)
		{
			const unsigned short* row = src + (roi.y + y) * srcW + roi.x;
			std::memcpy(dst + y * roi.width, row, sizeof(unsigned short) * roi.width);
		}
	}

	static auto GenerateTimeStamp() -> std::string
	{
		auto now = std::chrono::system_clock::now();
		auto cur_time = std::chrono::system_clock::to_time_t(now);
		auto str_time = std::string(std::ctime(&cur_time)).substr(11, 8);
		auto cur_hours = str_time.substr(0, 2);
		auto cur_mins = str_time.substr(3, 2);
		auto cur_secs = str_time.substr(6, 2);
		return std::format("{}H_{}M_{}S", cur_hours, cur_mins, cur_secs);
	}

	static auto GenerateFilenameWithTimestamp(const size_t& exposure_time_us, const std::string& filenamePrefix = "", const std::string& filenameSuffix = "") -> std::string
	{
		auto filename = filenamePrefix.empty() ? "" : filenamePrefix + "_";
		filename += GenerateTimeStamp();

		filename += std::format
		(
			"_{}us",
			exposure_time_us
		);

		filename += filenameSuffix.empty() ? "" : "_" + filenameSuffix;
		filename += ".tif";

		return filename;
	}
}

class ProgressBar;
class ProgressPanel;
class WorkerThread;
class ProgressThread;
class TemperatureThread;
class MotorMoveThread;
class StopAllMotorsThread;

#define USE_MULTITHREAD

/* ___ Start cMain ___ */
class cMain final : public wxFrame
{
public:
	cMain(const wxString& title_);
	auto LiveCapturingFinishedCapturingAndDrawing(bool is_finished) -> void;
	auto WorkerThreadFinished(bool is_finished) -> void;
	auto UpdateStagePositions() -> void;

	auto GoStageToAbsPos(SettingsVariables::MotorsNames motorName, float position) -> float;

	/* Stop button - interrupts whatever is currently moving, regardless of
	   which axis was commanded */
	void OnStopAllMotors(wxCommandEvent& evt);
	void OnStopAllMotorsFinished(wxThreadEvent& evt);
	void OnMotorMoveFinished(wxThreadEvent& evt);

private:
	void CreateMainFrame();
	void InitComponents();
	auto InitializeAboutHTML() -> void;
	void InitDefaultStateWidgets();
	void CreateMenuBarOnFrame();
	void CreateVerticalToolBar();
	auto CreateHorizontalToolBar() -> void;
	void CreateLeftAndRightSide();
	void CreateLeftSide(wxWindow* parent, wxSizer* left_side_sizer);
	void CreateRightSide(wxWindow* parent, wxSizer* right_side_sizer);

	auto CreateBottomPanel(wxSizer* sizer, const int borderSize) -> void;

	auto CreateStatusBarOnFrame() -> void;

	auto CreateDetectorPage
	(
		wxWindow* parent, 
		const wxSize& absoluteTxtCtrlSize, 
		const wxSize& relativeTxtCtrlSize,
		const wxSize& setBtnSize,
		const wxSize& incrementDecrementBtnSize,
		const wxBitmap& centerBitmap,
		const wxBitmap& homeBitmap
	) -> wxWindow*;

	auto CreateOpticsPage
	(
		wxWindow* parent, 
		const wxSize& absoluteTxtCtrlSize, 
		const wxSize& relativeTxtCtrlSize,
		const wxSize& setBtnSize,
		const wxSize& incrementDecrementBtnSize,
		const wxBitmap& centerBitmap,
		const wxBitmap& homeBitmap
	) -> wxWindow*;

	auto CreateAuxPage
	(
		wxWindow* parent, 
		const wxSize& absoluteTxtCtrlSize, 
		const wxSize& relativeTxtCtrlSize,
		const wxSize& setBtnSize,
		const wxSize& incrementDecrementBtnSize,
		const wxBitmap& centerBitmap,
		const wxBitmap& homeBitmap
	) -> wxWindow*;

	auto CreateCameraPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateCameraROIPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateCameraParametersPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreatePostprocessingPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateSpectroscopyPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateGridMeshPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateCircleMeshPage
	(
		wxWindow* parent
	) -> wxWindow*;

	/// Shared layout of the grid and circle mesh pages: step plus an independent centre
	auto CreateMeshPage
	(
		wxWindow* parent,
		cCamPreview::MeshKind kind,
		std::unique_ptr<wxTextCtrl>& stepTxtCtrl,
		const int stepCtrlId,
		const wxString& defaultStep
	) -> wxWindow*;
	/// Shows the mesh centre in its X / Y boxes (empty when it follows the image centre)
	auto ShowMeshCentreInControls(cCamPreview::MeshKind kind) -> void;
	auto ApplyMeshCentreFromControls(cCamPreview::MeshKind kind) -> void;

	auto CreateAnnulusPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateCrosshairPage
	(
		wxWindow* parent
	) -> wxWindow*;

	auto CreateMeasurementPage
	(
		wxWindow* parent
	) -> wxWindow*;


	void CreateSteppersControl(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer);
	void CreateCameraControls(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer);
	void CreateTools(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer);
	void CreateMeasurement(wxWindow* right_side_panel, wxSizer* right_side_panel_sizer);

	auto OnEnableDarkMode(wxCommandEvent& evt) -> void;
	auto OnAbout(wxCommandEvent& evt) -> void;
	auto OnApplicationVersion(wxCommandEvent& evt) -> void;

	auto OnFWHMButton(wxCommandEvent& evt) -> void;
	auto OnGridMeshButton(wxCommandEvent& evt) -> void;
	auto OnGridMeshTxtCtrl(wxCommandEvent& evt) -> void;
	
	auto OnCircleMeshButton(wxCommandEvent& evt) -> void;
	auto OnCircleMeshTxtCtrl(wxCommandEvent& evt) -> void;
	
	auto OnFocusCenterButton(wxCommandEvent& evt) -> void;
	auto OnCrossHairButton(wxCommandEvent& evt) -> void;
	auto OnCrossHairAveragingWidthTxtCtrl(wxCommandEvent& evt) -> void;
	auto OnCrossHairAdaptiveScalingCheckBox(wxCommandEvent& evt) -> void;

	/* Annulus */
	auto OnAnnulusButton(wxCommandEvent& evt) -> void;
	auto OnAnnulusTxtCtrl(wxCommandEvent& evt) -> void;
	auto OnAddAnnulusButton(wxCommandEvent& evt) -> void;
	auto OnRemoveAnnulusButton(wxCommandEvent& evt) -> void;
	auto OnColBeginDrag(wxListEvent& evt) -> void;
	auto OnAnnulusItemSelected(wxListEvent& evt) -> void;
	auto OnAnnulusListLeftDown(wxMouseEvent& evt) -> void;

	auto UpdateAnnulusTextCtrls(const long& index, const CameraPreviewVariables::Annulus& annulus) -> void;
	auto ExtractAnnulusFromTextCtrls() const -> CameraPreviewVariables::Annulus;

	void UnCheckAllTools();
	/* ProgressBar */
	void CreateProgressBar();

	/* Live Capturing */
	void StartLiveCapturing();
	auto OnSaveCapturedImagesCheckBox(wxCommandEvent& evt) -> void;

	void StopAllCameraThreads();

	void ChangeCameraManufacturerChoice(wxCommandEvent& evt);
	void OnSingleShotCameraImage(wxCommandEvent& evt);

	void StartSingleShotExposureUI(int durationMs);
	void StopSingleShotExposureUI();
	void RestartSingleShotExposureUI(int durationMs);
	void OnSingleShotExposureTimer(wxTimerEvent& evt);
	void OnSingleShotCaptureFinished(wxThreadEvent& evt);

	auto StartContinuousExposureUI(int durationMs) -> void;
	auto StopContinuousExposureUI() -> void;
	auto OnContinuousExposureTimer(wxTimerEvent& evt) -> void;
	auto RestartContinuousExposureUI() -> void;

	auto DisplayAndSaveImageFromTheCamera
	(
		unsigned short* const imgPtr,
		const wxSize& originalImgSize,
		const wxRect& roi,
		const int& binning,
		const CameraControlVariables::ImageDataTypes dataType,
		const std::string outFilePath = "",
		const bool spectroscopyBatchFinished = true
	) -> void;

	void OnSetOutDirectoryBtn(wxCommandEvent& evt);
	/// Returns an existing output directory, asking the user (once) if needed.
	/// Returns an empty string if the user cancelled or the folder is unusable.
	auto EnsureOutputDirectory() -> wxString;

	auto ReadInitializationFile() -> void;
	auto RewriteInitializationFile() -> void;

	auto UpdateMotorTabNamesAndStageChoices() -> void;

	void OnOpenSettings(wxCommandEvent& evt);
	auto InitializeSelectedCamera() -> void;
	auto UpdateTelemetryPanelVisibility() -> void;
	auto UpdateDefaultWidgetParameters() -> void;
	auto UpdateCameraROIParameters() -> void;
	auto UpdateCameraParameters() -> void;
	auto CoolDownTheCamera() -> void;
	void EnableUsedAndDisableNonUsedMotors();

	void OnValueDisplayingCheck(wxCommandEvent& evt);
	auto OnImageStatisticsDisplayingCheck(wxCommandEvent& evt) -> void;
	auto OnLiveViewFPSCheck(wxCommandEvent& evt) -> void;

	void OnFullScreen(wxCommandEvent& evt);
	void OnMaximizeButton(wxMaximizeEvent& evt);

	auto OnOpen(wxCommandEvent& evt) -> void;
	auto OnSave(wxCommandEvent& evt) -> void;

	void OnExit(wxCloseEvent& evt);
	void OnExit(wxCommandEvent& evt);

	enum class SpectroscopyOutputFormat
	{
		Csv,
		Txt
	};

	auto GetSelectedSpectroscopyOutputFormat() const -> SpectroscopyOutputFormat;
	auto GetSpectroscopyOutputExtension() const -> wxString;
	auto ExportSpectroscopyAccumulatedHistogram(const wxString& filePath, wxString* errorMessage = nullptr) -> bool;
	auto ExportSpectroscopyAccumulatedHistogramAfterBatch(const std::string& baseFilePath) -> void;
	auto UpdateSpectroscopyPreviewLayout() -> void;

	auto OnSpectroscopyEnableCheckBox(wxCommandEvent& evt) -> void;
	auto OnSpectroscopyTextCtrl(wxCommandEvent& evt) -> void;
	auto OnSpectroscopyResetButton(wxCommandEvent& evt) -> void;
	auto OnSpectroscopyExportButton(wxCommandEvent& evt) -> void;

	auto UpdateSpectroscopySettingsFromControls() -> void;
	auto ResetSpectroscopyHistogram(const bool keepPreviousVisible = false) -> void;
	auto ApplySpectroscopyProcessing
	(
		cv::Mat& frame,
		const CameraControlVariables::ImageDataTypes dataType,
		const bool updatePanel,
		const bool copyFilteredFrameBack
	) -> void;

	auto FilterSpectroscopyEvents(const cv::Mat& src, cv::Mat& dst) -> void;
	auto UpdateSpectroscopyStatus() -> void;

	/* Stepper Control Functions */
	void OnEnterTextCtrlAbsPos(wxCommandEvent& evt, int index, int buttonID)
	{
		wxCommandEvent enter_evt(wxEVT_BUTTON, buttonID);
		ProcessEvent(enter_evt);
	}

	// Dispatches one motor operation to a background MotorMoveThread instead
	// of calling cSettings directly on the UI thread. This is what makes the
	// Stop button able to interrupt a move instead of freezing behind it -
	// see OnStopAllMotors/OnMotorMoveFinished. While a move is in flight,
	// further move commands are ignored (not queued) and the three stage
	// notebooks are disabled so the operator can't queue up a second command
	// on top of one that hasn't finished yet; the Stop button itself is a
	// sibling control and stays enabled throughout.
	//
	// Defined out-of-line in cMain.cpp (not inline here) because
	// MotorMoveThread's full definition sits after cMain's closing brace -
	// an inline body here would only ever see it as forward-declared.
	void LaunchMotorMove(int index, SettingsVariables::MotorsNames motorType, std::function<float()> operation);

	void OnSetAbsPos(wxCommandEvent& evt, int index, SettingsVariables::MotorsNames motorType)
	{
		double absolute_position{};
		auto& controlArray = (motorType <= SettingsVariables::MotorsNames::DETECTOR_Z) ? m_Detector : ((motorType <= SettingsVariables::MotorsNames::OPTICS_Z) ? m_Optics : m_Aux);

		if (!controlArray[index % 3].absolute_text_ctrl->GetValue().ToDouble(&absolute_position)) return;

		auto settings = m_Settings.get();
		const float target = (float)absolute_position;

		LaunchMotorMove(index, motorType, [settings, motorType, target]() { return settings->GoToAbsPos(motorType, target); });
	}

	void OnOffsetAbsPos(wxCommandEvent& evt, int index, SettingsVariables::MotorsNames motorType, bool isIncrement)
	{
		double delta_position{};
		auto& controlArray = (motorType <= SettingsVariables::MotorsNames::DETECTOR_Z) ? m_Detector : ((motorType <= SettingsVariables::MotorsNames::OPTICS_Z) ? m_Optics : m_Aux);

		if (!controlArray[index % 3].relative_text_ctrl->GetValue().ToDouble(&delta_position)) return;

		auto settings = m_Settings.get();
		const float delta = (float)(isIncrement ? delta_position : -delta_position);

		LaunchMotorMove(index, motorType, [settings, motorType, delta]() { return settings->GoOffsetMotor(motorType, delta); });
	}

	void OnCenterMotor(wxCommandEvent& evt, int index, SettingsVariables::MotorsNames motorType)
	{
		auto settings = m_Settings.get();
		LaunchMotorMove(index, motorType, [settings, motorType]() { return settings->CenterMotor(motorType); });
	}

	void OnHomeMotor(wxCommandEvent& evt, int index, SettingsVariables::MotorsNames motorType)
	{
		auto settings = m_Settings.get();
		LaunchMotorMove(index, motorType, [settings, motorType]() { return settings->HomeMotor(motorType); });
	}

	/* _____________________Detector X_____________________ */
	void OnEnterTextCtrlDetectorXAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 0, MainFrameVariables::ID::RIGHT_SC_DET_X_SET_BTN); }
	void OnSetDetectorXAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 0, SettingsVariables::DETECTOR_X); }
	void OnDecrementDetectorXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 0, SettingsVariables::DETECTOR_X, false); }
	void OnIncrementDetectorXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 0, SettingsVariables::DETECTOR_X, true); }
	void OnCenterDetectorX(wxCommandEvent& evt) { OnCenterMotor(evt, 0, SettingsVariables::DETECTOR_X); }
	void OnHomeDetectorX(wxCommandEvent& evt) { OnHomeMotor(evt, 0, SettingsVariables::DETECTOR_X); }

	/* _____________________Detector Y_____________________ */
	void OnEnterTextCtrlDetectorYAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 1, MainFrameVariables::ID::RIGHT_SC_DET_Y_SET_BTN); }
	void OnSetDetectorYAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 1, SettingsVariables::DETECTOR_Y); }
	void OnDecrementDetectorYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 1, SettingsVariables::DETECTOR_Y, false); }
	void OnIncrementDetectorYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 1, SettingsVariables::DETECTOR_Y, true); }
	void OnCenterDetectorY(wxCommandEvent& evt) { OnCenterMotor(evt, 1, SettingsVariables::DETECTOR_Y); }
	void OnHomeDetectorY(wxCommandEvent& evt) { OnHomeMotor(evt, 1, SettingsVariables::DETECTOR_Y); }

	/* _____________________Detector Z_____________________ */
	void OnEnterTextCtrlDetectorZAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 2, MainFrameVariables::ID::RIGHT_SC_DET_Z_SET_BTN); }
	void OnSetDetectorZAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 2, SettingsVariables::DETECTOR_Z); }
	void OnDecrementDetectorZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 2, SettingsVariables::DETECTOR_Z, false); }
	void OnIncrementDetectorZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 2, SettingsVariables::DETECTOR_Z, true); }
	void OnCenterDetectorZ(wxCommandEvent& evt) { OnCenterMotor(evt, 2, SettingsVariables::DETECTOR_Z); }
	void OnHomeDetectorZ(wxCommandEvent& evt) { OnHomeMotor(evt, 2, SettingsVariables::DETECTOR_Z); }

	/* _____________________Optics X_____________________ */
	void OnEnterTextCtrlOpticsXAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 3, MainFrameVariables::ID::RIGHT_SC_OPT_X_SET_BTN); }
	void OnSetOpticsXAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 3, SettingsVariables::OPTICS_X); }
	void OnDecrementOpticsXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 3, SettingsVariables::OPTICS_X, false); }
	void OnIncrementOpticsXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 3, SettingsVariables::OPTICS_X, true); }
	void OnCenterOpticsX(wxCommandEvent& evt) { OnCenterMotor(evt, 3, SettingsVariables::OPTICS_X); }
	void OnHomeOpticsX(wxCommandEvent& evt) { OnHomeMotor(evt, 3, SettingsVariables::OPTICS_X); }

	/* _____________________Optics Y_____________________ */
	void OnEnterTextCtrlOpticsYAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 4, MainFrameVariables::ID::RIGHT_SC_OPT_Y_SET_BTN); }
	void OnSetOpticsYAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 4, SettingsVariables::OPTICS_Y); }
	void OnDecrementOpticsYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 4, SettingsVariables::OPTICS_Y, false); }
	void OnIncrementOpticsYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 4, SettingsVariables::OPTICS_Y, true); }
	void OnCenterOpticsY(wxCommandEvent& evt) { OnCenterMotor(evt, 4, SettingsVariables::OPTICS_Y); }
	void OnHomeOpticsY(wxCommandEvent& evt) { OnHomeMotor(evt, 4, SettingsVariables::OPTICS_Y); }

	/* _____________________Optics Z_____________________ */
	void OnEnterTextCtrlOpticsZAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 5, MainFrameVariables::ID::RIGHT_SC_OPT_Z_SET_BTN); }
	void OnSetOpticsZAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 5, SettingsVariables::OPTICS_Z); }
	void OnDecrementOpticsZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 5, SettingsVariables::OPTICS_Z, false); }
	void OnIncrementOpticsZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 5, SettingsVariables::OPTICS_Z, true); }
	void OnCenterOpticsZ(wxCommandEvent& evt) { OnCenterMotor(evt, 5, SettingsVariables::OPTICS_Z); }
	void OnHomeOpticsZ(wxCommandEvent& evt) { OnHomeMotor(evt, 5, SettingsVariables::OPTICS_Z); }

	/* _____________________Aux X_____________________ */
	void OnEnterTextCtrlAuxXAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 6, MainFrameVariables::ID::RIGHT_SC_AUX_X_SET_BTN); }
	void OnSetAuxXAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 6, SettingsVariables::AUX_X); }
	void OnAuxXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 6, SettingsVariables::AUX_X, false); }
	void OnIncrementAuxXAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 6, SettingsVariables::AUX_X, true); }
	void OnCenterAuxX(wxCommandEvent& evt) { OnCenterMotor(evt, 6, SettingsVariables::AUX_X); }
	void OnHomeAuxX(wxCommandEvent& evt) { OnHomeMotor(evt, 6, SettingsVariables::AUX_X); }

	/* _____________________Aux Y_____________________ */
	void OnEnterTextCtrlAuxYAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 7, MainFrameVariables::ID::RIGHT_SC_AUX_Y_SET_BTN); }
	void OnSetAuxYAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 7, SettingsVariables::AUX_Y); }
	void OnAuxYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 7, SettingsVariables::AUX_Y, false); }
	void OnIncrementAuxYAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 7, SettingsVariables::AUX_Y, true); }
	void OnCenterAuxY(wxCommandEvent& evt) { OnCenterMotor(evt, 7, SettingsVariables::AUX_Y); }
	void OnHomeAuxY(wxCommandEvent& evt) { OnHomeMotor(evt, 7, SettingsVariables::AUX_Y); }

	/* _____________________Aux Z_____________________ */
	void OnEnterTextCtrlAuxZAbsPos(wxCommandEvent& evt) { OnEnterTextCtrlAbsPos(evt, 8, MainFrameVariables::ID::RIGHT_SC_AUX_Z_SET_BTN); }
	void OnSetAuxZAbsPos(wxCommandEvent& evt) { OnSetAbsPos(evt, 8, SettingsVariables::AUX_Z); }
	void OnAuxZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 8, SettingsVariables::AUX_Z, false); }
	void OnIncrementAuxZAbsPos(wxCommandEvent& evt) { OnOffsetAbsPos(evt, 8, SettingsVariables::AUX_Z, true); }
	void OnCenterAuxZ(wxCommandEvent& evt) { OnCenterMotor(evt, 8, SettingsVariables::AUX_Z); }
	void OnHomeAuxZ(wxCommandEvent& evt) { OnHomeMotor(evt, 8, SettingsVariables::AUX_Z); }

	/* First Stage */
	void OnFirstStageChoice(wxCommandEvent& evt);
	
	/* Second Stage */
	void OnSecondStageChoice(wxCommandEvent& evt);
	
	/* Changed Exposure value */
	void ExposureValueChanged(wxCommandEvent& evt);
	auto OnSensorTemperatureChanged(wxCommandEvent& evt) -> void;
	auto OnCameraNotebookPageChanged(wxBookCtrlEvent& evt) -> void;
	auto OnBinningChoice(wxCommandEvent& evt) -> void;
	auto OnColormapComboBox(wxCommandEvent& evt) -> void;

	/* ROI */
	auto OnCentricalModeROICheckBox(wxCommandEvent& evt) -> void;
	auto OnROITxtCtrls(wxCommandEvent& evt) -> void;
	auto OnRefreshROISettingsBtn(wxCommandEvent& evt) -> void;

	/* Postprocessing */
	auto OnBackgroundSubtractionCheckBox(wxCommandEvent& evt) -> void;
	auto OnBackgroundSubtractionLoadFileBtn(wxCommandEvent& evt) -> void;
	auto OnMedianBlueCheckBox(wxCommandEvent& evt) -> void;

	/* Generate Report */
	auto OnGenerateReportBtn(wxCommandEvent& evt) -> void;
	auto IsPythonInstalledOnTheCurrentMachine() -> bool;
	auto IsVirtualEnvironmentAlreadyCreated(wxString pathToVenv) -> bool;
	auto CreateVirtualEnvironment(wxString pathToVenv, wxString pathToRequirements) -> bool;

	/* Start Capturing */
	void OnStartStopCapturingTglButton(wxCommandEvent& evt);
	auto OnStartStopCapturingMenuButton(wxCommandEvent& evt) -> void;
	auto EnableControlsAfterCapturing() -> void;
	auto EnableControlsAfterSuccessfulCameraInitialization() -> void;
	auto DisableControlsAfterUnsuccessfulCameraInitialization() -> void;
	auto DisableControlsBeforeCapturing() -> void;
	void OnStartStopLiveCapturingMenu(wxCommandEvent& evt);
	void OnStartStopLiveCapturingTglBtn(wxCommandEvent& evt);

	/* Thread Live Capturing */
	auto LiveCapturingThread(wxThreadEvent& evt) -> void;
	/* Progress */
	void UpdateProgress(wxThreadEvent& evt);
	bool Cancelled();

	/* Camera temperature update (from TemperatureThread) */
	void OnTemperatureUpdate(wxThreadEvent& evt);

	void UpdateAllAxisGlobalPositions();

	/* CrossHair */
	void OnXPosCrossHairTextCtrl(wxCommandEvent& evt);
	void OnYPosCrossHairTextCtrl(wxCommandEvent& evt);
	//auto OnSetPosCrossHairTglBtn(wxCommandEvent& evt) -> void;

	auto OnHistogramLeftBorderPosChanged(wxCommandEvent& evt) -> void;
	auto OnHistogramRightBorderPosChanged(wxCommandEvent& evt) -> void;
	auto UpdateUIHistogram() -> void;

	auto CalculateHistogram
	(
		unsigned short* data,
		int w, int h, 
		int minimumCount,
		unsigned long long* histogram, 
		unsigned short* minValue, 
		unsigned short* maxValue,
		CameraControlVariables::ImageDataTypes type
	) -> bool;

	auto CreateMetadataFile() -> void;

	auto FindSpotCenterCoordinates
	(
		const cv::Mat& signal, 
		int* bestX, 
		int* bestY
	) -> void;

	auto CropDataIntoArray
	(
		const cv::Mat& inData, 
		const int startX, 
		const int startY, 
		const int windowWidth,
		unsigned short* const outData
	) -> void;

	auto CropDataIntoArray
	(
		unsigned short* const inData, 
		const int origDataWidth,
		const int startX, 
		const int startY, 
		const int windowWidth,
		unsigned short* const outData
	) -> void;

	auto ApplyFFCOnData
	(
		unsigned short* const inRawData, 
		unsigned short* const inBlackData, 
		unsigned short* const inWhiteData, 
		const int imgWidth
	) -> void;

	auto WriteJSONDataToFile(const std::string& filePath, const std::string& data) -> void
	{
		std::ofstream outFile(filePath);
		if (!outFile) 
		{
			throw std::runtime_error("Failed to create temporary file for data.");
		}

		outFile << data;
		outFile.close();
	}

	auto WriteTempJSONImageDataToTXTFile
	(
		unsigned short* const dataPtr,
		int width,
		int height,
		wxString colormap,
		double pixelSizeUM,
		wxString filePath
	) -> void
	{
		using json = nlohmann::json;

		// Prepare JSON string with data
		json j;
		j["data"] = std::vector<unsigned short>(dataPtr, dataPtr + (width * height));
		j["width"] = width;
		j["height"] = height;
		j["colormap"] = colormap;
		j["pixelSizeUM"] = pixelSizeUM;
		j["filePath"] = std::string(filePath.utf8_string());

		std::string jsonString = j.dump();

		// Create wxFileName object
		wxFileName fileName(filePath);

		// Change the file extension
		fileName.SetExt("txt");

		WriteJSONDataToFile(fileName.GetFullPath().ToStdString(), jsonString);
	};

	auto WriteTempJSONDataToTXTFile
	(
		double* const firstData,
		std::string firstSmallLabel,
		std::string firstColor,
		std::string xLabel,
		double* const secondData,
		std::string secondSmallLabel,
		std::string secondColor,
		std::string yLabel,
		const int dataSize,
		double startX,
		double step,
		int bestInGain,
		wxString filePath
	) -> void
	{
		using json = nlohmann::json;

		// Prepare JSON string with data
		json j;

		j["firstData"] = std::vector<double>(firstData, firstData + dataSize);
		j["firstSmallLabel"] = firstSmallLabel;
		j["firstColor"] = firstColor;
		j["xLabel"] = xLabel;

		j["secondData"] = std::vector<double>(secondData, secondData + dataSize);
		j["secondSmallLabel"] = secondSmallLabel;
		j["secondColor"] = secondColor;
		j["yLabel"] = yLabel;

		j["dataSize"] = dataSize;
		j["startX"] = startX;
		j["step"] = step;
		j["bestInGain"] = bestInGain;
		j["filePath"] = std::string(filePath.utf8_string());

		std::string jsonString = j.dump();

		// Create wxFileName object
		wxFileName fileName(filePath);

		// Change the file extension
		fileName.SetExt("txt");

		WriteJSONDataToFile(fileName.GetFullPath().ToStdString(), jsonString);
	};

	auto WriteTempJSONLineProfileDataToTXTFile
	(
		unsigned short* const lineProfileData,
		double* const horizontalAxisData,
		int width,	
		std::string title,
		std::string xLabel,
		std::string yLabel,
		std::string lineColour,
		wxString filePath
	) -> void
	{
		using json = nlohmann::json;

		// Prepare JSON string with data
		json j;
		j["lineProfileData"] = std::vector<unsigned short>(lineProfileData, lineProfileData + width);
		j["horizontalAxisData"] = std::vector<double>(horizontalAxisData, horizontalAxisData + width);
		j["width"] = width;
		j["title"] = title;
		j["xLabel"] = xLabel;
		j["yLabel"] = yLabel;
		j["lineColour"] = lineColour;
		j["filePath"] = std::string(filePath.utf8_string());

		std::string jsonString = j.dump();

		// Create wxFileName object
		wxFileName fileName(filePath);

		// Change the file extension
		fileName.SetExt("txt");

		WriteJSONDataToFile(fileName.GetFullPath().ToStdString(), jsonString);
	};

	auto RaisePythonExceptionMSG(const std::string& command, int code) -> void
	{
		wxString title = "Python execution error";
		wxMessageBox(
			wxT
			(
				"Failed to run Python script.\n" 
				+ wxString(command)
				+ "\nError code: " + wxString::Format(wxT("%i"), code)
			),
			title,
			wxICON_ERROR);
	};

	std::string EscapeSpecialChars(const std::string& str) 
	{
		std::unordered_map<char, std::string> replacements = 
		{
			{'&', "^&"},
			{'%', "^%"},
			{'(', "^("},
			{')', "^)"}
		};

		std::string result;
		for (char ch : str) 
		{
			if (replacements.find(ch) != replacements.end()) 
			{
				result += replacements[ch];  // Replace special character
			}
			else 
			{
				result += ch;  // Keep normal character
			}
		}
		return result;
	};

	wxString CheckForDisallowedCharacters(const wxString& dirPath)
	{
		// Convert wxString to std::string for easier manipulation
		std::string path = dirPath.ToStdString();

		const std::vector<char> disallowedChars = { ' ', '&', '#', '%', '$', '^', '(', ')', '@', '!', '+', '=', ';', '<', '>', '?', '[', ']', '{', '}', '`' };

		wxString retChars{};
		// Loop through the list of disallowed characters
		for (char ch : disallowedChars)
		{
			if (path.find(ch) != std::string::npos)
				retChars += wxString(ch) + " ";
		}

		// If no disallowed characters are found
		return retChars;
	}

	auto Invoke2DPlotsCreation( wxArrayString filePaths) -> bool
	{
		std::string command = "cmd /c"; 

		command += " \"src\\ReportGenerator\\.venv\\Scripts\\activate && ";

		for (const auto& filePath : filePaths)
		{
			wxFileName fileName(filePath);
			fileName.SetExt("txt");
			//std::string fileNameString = "R(" + fileName.GetFullPath().ToStdString() + ")";
			command += "py.exe -X utf8 src\\ReportGenerator\\visualize2DPlot.py \"" 
				//+ EscapeSpecialChars(fileName.GetFullPath().ToStdString()) 
				+ fileName.GetFullPath().ToStdString()
				+ "\" && ";
		}
		command += "deactivate";

#ifdef _DEBUG
		//command += " && pause";
#endif // _DEBUG

		command += "\"";

		// Execute the Python script
		int result{};

		result = std::system(command.c_str());
		if (result != 0)
		{
			RaisePythonExceptionMSG(command, result);
			return false;
		}

		return true;
	}

	auto InvokePlotGraphCreation(wxString pythonFileName, wxString filePath) -> bool
	{
		std::string command = "cmd /c \"src\\ReportGenerator\\.venv\\Scripts\\activate && ";

		//command += "py.exe src\\ReportGenerator\\plotGraph.py \"" + filePath.ToStdString() + "\" && ";
		command += "py.exe src\\ReportGenerator\\" + pythonFileName + ".py \"" + filePath.ToStdString() + "\" && ";
		command += "deactivate\"";

		// Execute the Python script
		int result{};

		result = std::system(command.c_str());
		if (result != 0)
		{
			RaisePythonExceptionMSG(command, result);
			return false;
		}

		return true;
	}

	auto ExecuteLatex(wxString latexFilePath) -> bool
	{
		constexpr auto raise_exception_msg = [](int code) 
		{
			wxString title = "CMD execution error";
			wxMessageBox(
				wxT
				(
					"Failed to run CMD script. Error code: " + wxString::Format(wxT("%i"), code)
				),
				title,
				wxICON_ERROR);
		};


		wxFileName file(latexFilePath);
		std::string command = "cmd /c \"cd \"" + file.GetPath().ToStdString() + "\" && pdflatex \"";

		command += file.GetFullName();
		command += "\"\"";

		// Execute the CMD script
		int result{};

		result = std::system(command.c_str());
		if (result != 0)
		{
			raise_exception_msg(result);
			return false;
		}

		return true;
	}


	auto FindGainMaxInArrayData
	(
		unsigned short* const inRawData,
		unsigned short* const inWhiteData,
		const int imgWidth
	) -> double
	{
		auto maxInRawData = *std::max_element(inRawData, inRawData + imgWidth * imgWidth);
		auto sum = std::accumulate(inWhiteData, inWhiteData + imgWidth * imgWidth, 0);
		auto mean = (double)sum / imgWidth / imgWidth;

		return maxInRawData / mean;
	};

	auto FindGainFWHMInArrayData
	(
		unsigned short* const inRawData,
		unsigned short* const inWhiteData,
		const int imgWidth
	) -> double
	{
		auto dataSize = imgWidth * imgWidth;
		auto minMaxElement = std::minmax_element(inRawData, inRawData + dataSize);
		auto halfMaxValue = (*minMaxElement.second - *minMaxElement.first) / 2 + *minMaxElement.first;

		unsigned long long sumRAW{}, sumWhite{};

		for (auto i{ 0 }; i < dataSize; ++i)
		{
			auto value = inRawData[i];
			if (value > halfMaxValue)
			{
				sumRAW += value;
				sumWhite += inWhiteData[i];
			}
		}

		return (double)sumRAW / sumWhite;
	};

	auto RemoveBackgroundFromTheImage(wxString imagePath) -> void;

	auto Create2DImageInGrayscale(unsigned short* const inData, const int imgWidth) -> wxBitmap;

	auto GeneratePDFReportUsingLatex
	(
		wxString folderContainingTEXFile, 
		wxString folderWithData,
		wxString pdfFileName,
		const MainFrameVariables::ImagesFilePaths& imageFilePaths,
		const GenerateReportVariables::ReportParameters& reportParameters,
		const wxString timeStamp
	) -> wxString;

	void ReplacePlaceholderInTexFile
	(
		const wxString& texFilePath, 
		const wxString& placeholder, 
		const wxString& imagePath
	) 
	{
		wxTextFile file(texFilePath);

		if (!file.Open()) 
		{
			wxLogError("Failed to open the TEX file: %s", texFilePath);
			return;
		}

		// Store modified content
		wxArrayString lines;
		for (size_t i = 0; i < file.GetLineCount(); ++i) 
		{
			wxString line = file.GetLine(i);
			line.Replace(placeholder, imagePath);
			lines.Add(line);
		}

		// Rewrite the file
		file.Clear();  // Clears the file contents
		for (const auto& line : lines) {
			file.AddLine(line);
		}
		file.Write();
		file.Close();
	}

	void RemoveSectionFromFile
	(
		const wxString& filePath, 
		const wxString& startMarker, 
		const wxString& endMarker
	) 
	{
		wxTextFile file(filePath);

		if (!file.Open()) 
		{
			wxLogError("Failed to open file: %s", filePath);
			return;
		}

		bool insideSection = false;

		for (size_t i = 0; i < file.GetLineCount(); /* no increment here */) 
		{
			wxString line = file.GetLine(i);

			if (line.Contains(startMarker)) 
			{
				insideSection = true;
			}

			if (insideSection) 
			{
				file.RemoveLine(i);  // Remove the current line
			}
			else 
			{
				i++;  // Only increment if we don't remove a line
			}

			if (line.Contains(endMarker)) 
			{
				insideSection = false;
			}
		}

		file.Write();
		file.Close();
	}

	wxString ConvertToForwardSlashes(const wxString & path) 
	{
		wxString convertedPath = path;
		convertedPath.Replace("\\", "/");  // Replace all backslashes with forward slashes
		return convertedPath;
	}

	wxString FormatNumber(double number) 
	{
		std::ostringstream oss;
		oss << std::fixed << std::setprecision(5) << number;  // Convert with fixed precision
		std::string str = oss.str();

		// Remove trailing zeros and possible trailing decimal point
		str.erase(str.find_last_not_of('0') + 1, std::string::npos);
		if (str.back() == '.') {
			str.pop_back();
		}

		return wxString(str);
	}

	bool CheckLatexPresence() 
	{
		wxString latexCommand = "xelatex --version"; // You can also use "pdflatex --version"

		// Execute the command silently and capture the return code
		int exitCode = wxExecute(latexCommand, wxEXEC_NODISABLE | wxEXEC_SYNC);

		if (exitCode != 0) 
		{
			wxLogError("LaTeX is not installed on this system. Please install a LaTeX distribution (such as TeX Live or MiKTeX) and ensure it's added to the system PATH.");
			return false;
		}
		return true;
	}

	auto RemoveAllUnnecessaryFilesFromFolder(const wxString& folder, wxArrayString removeExtensions) -> void;

	wxString GenerateLatexSmallImageBlock(const wxString& imgTag, const wxString& positionTag, bool isBestPosition) 
	{
		wxString latex;

		latex << "\t\\begin{minipage}[b]{0.22\\textwidth}\n"
			<< "\t\t\\includegraphics[width=\\textwidth]{" << imgTag << "}\n"
			<< "\t\t\\centering\n"
			<< "\t\t\\text{Z " << positionTag << " [mm]}\n"
			<< "\t\\end{minipage} \\hfill";

		if (isBestPosition) 
		{
			latex << " \\\\[1ex]"; // Add line break if it's the best position
		}

		return latex;
	}

	wxString GenerateLatexBigImageBlock(const wxString& imgTag, const wxString& caption) 
	{
		wxString latex;

		latex 
			<< "\t\\begin{figure}[H]" << "\n"
			<< "\t\t\\centering" << "\n"
			<< "\t\t\\includegraphics[width=0.7\\textwidth]{" << imgTag << "}\n"
			<< "\t\t\\caption{" << caption << "}\n"
			<< "\t\\end{figure}" << "\n";

		return latex;
	}


	void InsertLatexAtMarker
	(
		const wxString& filePath, 
		const wxString& marker, 
		const wxArrayString& generatedBlocks
	) 
	{
		wxTextFile file(filePath);

		if (!file.Open()) 
		{
			wxLogError("Failed to open LaTeX file: %s", filePath);
			return;
		}

		bool markerFound = false;

		for (size_t i = 0; i < file.GetLineCount(); ++i) 
		{
			if (file[i].Contains(marker)) 
			{
				markerFound = true;

				// Insert generated LaTeX blocks after the marker
				for (auto k{0}; k < generatedBlocks.GetCount(); ++k)
					file.InsertLine(generatedBlocks[generatedBlocks.GetCount() - k - 1], i + 1);
				break;
			}
		}

		if (!markerFound) 
		{
			wxLogError("Marker not found: %s", marker);
		}
		else 
		{
			file.Write();
			//wxLogMessage("Successfully inserted LaTeX blocks into: %s", filePath);
		}

		file.Close();
	}

	bool EnsureFolderHierarchy(const wxString& basePath, wxString& targetFolder) 
	{
		wxDateTime now = wxDateTime::Now();
		wxString yearFolder = basePath + wxFileName::GetPathSeparator() + now.Format("%Y");
		wxString monthFolder = yearFolder + wxFileName::GetPathSeparator() + now.Format("%m");

		// Ensure Year Folder
		if (!wxDirExists(yearFolder)) 
		{
			if (!wxMkdir(yearFolder)) 
			{
				wxLogError("Failed to create year folder: %s", yearFolder);
				return false;
			}
		}

		// Ensure Month Folder
		if (!wxDirExists(monthFolder)) 
		{
			if (!wxMkdir(monthFolder)) 
			{
				wxLogError("Failed to create month folder: %s", monthFolder);
				return false;
			}
		}

		targetFolder = monthFolder; // Set the final target folder path
		return true;
	}

	auto UploadReportToDestinationFolder(const wxString& report, const wxString& destinationFolder) -> void
	{
		if (!wxFileExists(report)) 
		{
			wxLogError("Source file does not exist: %s", report);
			return;
		}

		wxFileName source(report);
		wxString destination = destinationFolder.EndsWith("\\") ? destinationFolder : destinationFolder + wxFileName::GetPathSeparator();
		destination += source.GetFullName();

		if (!wxCopyFile(report, destination, true)) { // true = overwrite if exists
			wxLogError("Failed to copy file to: %s", destination);
			return;
		}
		//wxLogMessage("File successfully copied to: %s", destination);
	}

	void ReLayoutRightPanel()
	{
		if (!m_RightSidePanel) return;

		m_RightSidePanel->Freeze();

		// Invalidate cached sizes so Hide()/Show() take immediate effect
		if (m_DetectorControlsNotebook)   m_DetectorControlsNotebook->InvalidateBestSize();
		if (m_OpticsControlsNotebook)     m_OpticsControlsNotebook->InvalidateBestSize();
		if (m_AuxControlsNotebook)        m_AuxControlsNotebook->InvalidateBestSize();
		if (m_CameraControlNotebook)      m_CameraControlNotebook->InvalidateBestSize();
		if (m_ToolsControlsNotebook)      m_ToolsControlsNotebook->InvalidateBestSize();
		if (m_MeasurementNotebook)        m_MeasurementNotebook->InvalidateBestSize();

		if (auto* s = m_RightSidePanel->GetSizer())
		{
			s->Layout();
			s->Fit(m_RightSidePanel);      // recompute best size for the scrolled window
		}

		// Critical for wxScrolledWindow: refresh virtual size/scrollbars
		m_RightSidePanel->FitInside();
		m_RightSidePanel->SendSizeEvent();

		// If you want to be extra safe:
		if (m_TopSplitter)  m_TopSplitter->Layout();
		if (m_MainSplitter) m_MainSplitter->Layout();
		this->Layout();

		m_RightSidePanel->Thaw();

		m_RightSidePanel->Layout();

		if (m_TopSplitter)     m_TopSplitter->SendSizeEvent();
		if (m_MainSplitter)    m_MainSplitter->SendSizeEvent();
	}

	// menu/toolbar wiring
	void CreateTransformationMenu(const wxSize& initSize, const wxColour& color);      // called from CreateMenuBarOnFrame()
	void AddTransformationTools(const wxSize& size);        // called from CreateHorizontalToolBar()
	void SyncTransformationUI();          // keep menu+toolbar in sync

	// handlers
	void OnRotateCW90(wxCommandEvent& evt);
	void OnRotateCCW90(wxCommandEvent& evt);
	void OnMirrorH(wxCommandEvent& evt);
	void OnMirrorV(wxCommandEvent& evt);

	void ApplyTransformationsU16(unsigned short* data, wxSize& size);

	inline void ensureMat(cv::Mat& m, int h, int w) { if (m.rows != h || m.cols != w || m.type() != CV_16UC1) m.create(h, w, CV_16UC1); }

	/* Flat Field */
	auto OnFlatFieldCorrectionCheckBox(wxCommandEvent& evt) -> void;
	auto OnHiGainFlatFieldLoadFileBtn(wxCommandEvent& evt) -> void;
	auto OnLoGainFlatFieldLoadFileBtn(wxCommandEvent& evt) -> void;

	auto LoadSingleFlat
	(
		const wxString& title,
		wxTextCtrl* targetTxtCtrl,
		cv::Mat& dstFull
	) -> bool;

	auto HandleCameraDisconnected() -> void;

	auto GetMeasurementBitmap(const bool isCapturing = false) -> wxBitmap;

	auto SynchronizeExposureControlsFromCameraExposure() -> void;
	auto SynchronizeExposureControlsFromSpectroscopyExposure() -> void;

private:
	CameraControlVariables::ImageDataTypes m_LiveDataType{ CameraControlVariables::RAW_12BIT };

	/* Initialization file */
	wxString m_AppName{}, m_InitializationFilePath{};
	std::unique_ptr<MainFrameVariables::InitializationFileStructure> m_Config{};

	/* Settings Menu */
	std::unique_ptr<cSettings> m_Settings{};

	/* Help */
	/* Menu Bar */
	std::unique_ptr<MainFrameVariables::MenuBar> m_MenuBar{};
	/* Tool Bar */
	std::unique_ptr<MainFrameVariables::ToolBar> m_VerticalToolBar{}, m_HorizontalToolBar{};
	/* Preview Panel */
	std::unique_ptr<cCamPreview> m_CamPreview{};
	std::unique_ptr<cSpectroscopyHistogramPanel> m_SpectroscopyHistogramPanel{};

	/* Steppers Control */
	std::unique_ptr<MainFrameVariables::StepperControl[]> m_Detector = std::make_unique<MainFrameVariables::StepperControl[]>(3);
	std::unique_ptr<MainFrameVariables::StepperControl[]> m_Optics = std::make_unique<MainFrameVariables::StepperControl[]>(3);
	std::unique_ptr<MainFrameVariables::StepperControl[]> m_Aux = std::make_unique<MainFrameVariables::StepperControl[]>(3);

	// Colormap ComboBox
	std::unique_ptr<MainFrameVariables::ImageColormapComboBox> m_ImageColormapComboBox{};

	/* Camera */
	wxString m_ActiveCameraIdentifier{};
	std::shared_ptr<CameraControl> m_CameraControl{};
	std::unique_ptr<MainFrameVariables::CameraTabControls> m_CameraTabControls{};
	std::unique_ptr<MainFrameVariables::CameraROITabControls> m_CameraROIToolsControls{};
	std::unique_ptr<MainFrameVariables::ToolsTabControls> m_ToolsControls{};
	std::unique_ptr<MainFrameVariables::SpectroscopyTabControls> m_SpectroscopyTabControls{};

	wxSize m_OutputImageSize{};

	/* Measurement */

	std::unique_ptr<wxTextCtrl> m_OutDirTextCtrl{};
	std::unique_ptr<wxBitmapButton> m_OutDirBtn{};
	std::unique_ptr<MainFrameVariables::MeasurementStage> m_FirstStage{};
	std::unique_ptr<wxToggleButton> m_StartStopMeasurementTglBtn{};

	/* Report Generation */
	std::unique_ptr<wxButton> m_GenerateReportBtn{};

	/* Progress */
	bool m_Cancelled{}, m_DataCalculatedInThisApp{};
	wxCriticalSection m_CSCancelled{};
	//std::unique_ptr<ProgressBar> m_ProgressBar{};
	std::chrono::steady_clock::time_point m_StartCalculationTime;
	std::unique_ptr<wxAppProgressIndicator> m_AppProgressIndicator{};

	int m_Progress{};
	wxString m_ProgressMsg{};

	// Tools
	bool m_IsCrossHairChecked{}, m_IsFWHMChecked{}, m_IsGridMeshChecked{}, m_IsCircleMeshChecked{}, m_IsFocusCenterChecked{}, m_IsAnnulusChecked{};

	/* Value Displaying */
	bool m_IsValueDisplayingChecked{};

	/* Image Statistics */
	bool m_IsImageStatisticsDisplayingChecked{};

	/* Live View FPS */
	bool m_IsLiveViewFPSChecked{};

	/* Appearance Colors */
	const wxColour m_DefaultAppearanceColor = wxColour(230, 230, 230);
	const wxColour m_BlackAppearanceColor = wxColour(75, 75, 75);

	const wxColour m_DefaultWidgetsColor = wxColour(255, 128, 64);

	const wxColour m_CorrectFilePathColor = wxColour(34, 177, 76);
	const wxColour m_IncorrectFilePathColor = wxColour(237, 28, 36);

	std::unique_ptr<wxStatusBar> m_StatusBar{};
	std::unique_ptr<wxGauge> m_ProgressBar{}, m_ExposureGauge{};
	std::unique_ptr<wxStaticText> m_MeasurementProgressStaticText{}, m_ExposureProgressStaticText{};

	// Histogram Variables
	std::unique_ptr<cHistogramPanel> m_HistogramPanel{};
	std::unique_ptr<wxTextCtrl> m_LeftHistogramRange{}, m_RightHistogramRange{};

	/* wxPanels */
	wxSplitterWindow* m_MainSplitter{};   // outer: top (Left+Right) vs bottom
	wxSplitterWindow* m_TopSplitter{};    // inner: Left vs Right
	wxSplitterWindow* m_LeftPreviewSplitter{};   // camera preview vs spectroscopy histogram

	wxPanel* m_LeftPanel{};      // container for left side
	wxPanel* m_CamPreviewPane{};         // top pane inside m_LeftPreviewSplitter
	wxScrolledWindow* m_RightSidePanel{}; // you already have this member - keep it
	wxPanel* m_BottomPanel{};    // container for bottom side

	int m_MainSplitterNormalSashPosition{ -1 };

	wxNotebook* m_DetectorControlsNotebook{}, * m_OpticsControlsNotebook{}, * m_AuxControlsNotebook{};
	wxButton* m_StopMotorsBtn{};
	std::atomic<bool> m_MotorMoveInProgress{ false };
	std::atomic<bool> m_StopInProgress{ false };
	std::atomic<int> m_SingleShotInFlight{ 0 };
	
	wxNotebook* m_CameraControlNotebook{};
	
	wxNotebook* m_ToolsControlsNotebook{};

	wxNotebook* m_MeasurementNotebook{};

	wxPropertyGrid* m_CurrentCameraSettingsPropertyGrid{};
	cCameraTelemetryPanel* m_CameraTelemetryPanel{};

	wxColour m_DefaultCellColor{};
	std::unique_ptr<MainFrameVariables::PropertiesNames> m_PropertiesNames{};

	std::list<MainFrameVariables::ThreadControl> m_StartedThreads{};

	int m_DecimalDigits = 4;

	bool m_IsDark{};

	/* Postprocessing */
	std::unique_ptr<wxCheckBox> m_BackgroundSubtractionCheckBox{};
	std::unique_ptr<wxTextCtrl> m_BackgroundSubtractionFileNameTxtCtrl{};
	std::unique_ptr<wxBitmapButton> m_BackgroundSubtractionLoadFileBtn{};

	std::unique_ptr<wxCheckBox> m_FlatFieldCorrectionCheckBox{};
	std::unique_ptr<wxTextCtrl> m_HiGainFlatFieldFileNameTxtCtrl{}, m_LoGainFlatFieldFileNameTxtCtrl{};
	std::unique_ptr<wxBitmapButton> m_HiGainFlatFieldLoadFileBtn{}, m_LoGainFlatFieldLoadFileBtn{};

	std::unique_ptr<wxCheckBox> m_MedianBlurCheckBox{};


	std::unique_ptr<unsigned short[]> m_BackgroundSubtractionData{};

	// Cached (binned) background for single-shot / DisplayAndSaveImageFromTheCamera()
	std::unique_ptr<unsigned short[]> m_BinnedBgSS{};
	wxSize m_BgSizeSS{};
	unsigned short m_BgBinningSS{};
	MainFrameVariables::BinningModes m_BgModeSS{};

	std::unique_ptr<TemperatureThread> m_TemperatureThread{};

	// Unattended camera test (Tools > Camera Test). Owned by wx (child of this frame).
	cCameraTestDialog* m_CameraTestDialog{};
	bool m_MeasurementBtnEnabledBeforeCameraTest{};
	auto OpenCameraTestDialog() -> void;

	// --- Cooling state ---
	bool   m_IsCoolingDown{ false };
	double m_TargetSensorTempDegC{ 0.0 };
	double m_TempReachedToleranceDegC{ 0.2 }; // adjust as you like (0.2–0.5 is typical)

	// Transformation
	enum class Rotation90 { None, CW, CCW };
	Rotation90 m_Rotation{ Rotation90::None };
	bool m_MirrorH{ false };
	bool m_MirrorV{ false };

	cv::Mat m_rawMat;        // wrapped camera buffer (no-own)
	cv::Mat m_binnedMat;     // software-binned frame
	cv::Mat m_bgMat;         // full-res loaded background
	cv::Mat m_bgBinnedMat;   // cached binned background
	wxPoint m_bgRoiOriginSS{ -1, -1 };
	cv::Mat m_work1, m_work2; // scratch buffers for ops (median, subtract, rotate)

	// --- Flat Field Correction state ---
	cv::Mat m_ffHiFull, m_ffLoFull;
	cv::Mat m_ffHiBinned, m_ffLoBinned;

	unsigned short m_ffBinningSS{ 0 };
	MainFrameVariables::BinningModes m_ffModeSS{ MainFrameVariables::BINNING_AVERAGE };
	wxPoint m_ffRoiOriginSS{ -1, -1 };
	double m_ffMeanDenom{ 1.0 }; // mean(white-black) at full res for normalization

	// Exposure UI
	wxTimer m_SingleShotExposureTimer{ this, MainFrameVariables::ID::SINGLE_SHOT_EXPOSURE_TIMER };
	wxLongLong m_SingleShotStartMs{ 0 };
	int m_SingleShotDurationMs{ 0 };

	bool m_ResumeLiveAfterSingleShot{ false };

	wxTimer m_ContinuousExposureTimer{ this, MainFrameVariables::ID::CONTINUOUS_EXPOSURE_TIMER };
	wxLongLong m_ContinuousStartMs{ 0 };
	int m_ContinuousDurationMs{ 0 };
	bool m_ContinuousExposureEnabled{ false };

	wxRect m_RequestedRoi0{};
	bool m_RoiActive{ false };
	bool m_UseHardwareRoi{ false };

	unsigned long long m_LiveViewFrameCount{ 0 };
	std::string m_LiveViewStartTimeStamp{};

	// Spectroscopy mode keeps only the current filtered frame plus the accumulated histogram.
	bool m_SpectroscopyEnabled{ false };
	double m_SpectroscopySmallExposureMs{ 300.0 };
	unsigned long long m_SpectroscopyCycleCount{ 200 };
	unsigned short m_SpectroscopyThreshold{ 1000 };
	int m_SpectroscopyNeighborRadiusPx{ 1 };
	unsigned long long m_SpectroscopyFrameCount{ 0 };
	unsigned long long m_SpectroscopyTotalEvents{ 0 };
	std::chrono::steady_clock::time_point m_SpectroscopyBatchStart{};
	std::vector<unsigned long long> m_SpectroscopyAccumulatedHistogram{};
	cv::Mat m_SpectroscopyFilteredFrame;
	std::mutex m_SpectroscopyMutex;

	bool m_IsSynchronizingExposureControls{ false };

	wxDECLARE_EVENT_TABLE();
};
/* ___ End cMain ___ */

/* ___ Start Live Capturing Theread ___ */
class LiveCapturing : public wxThreadHelper
{
public:
	LiveCapturing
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
		const bool spectroscopyMode = false,
		const unsigned long long spectroscopyFrameCount = 0
	);
	~LiveCapturing();

	virtual void* Entry();

protected:
	virtual auto CaptureImage
	(
		unsigned short* dataPtr
	) -> bool;

	auto UpdateCachedBackground(int imgWidth, int imgHeight) -> void;

	auto GrabTelemetry(MainFrameVariables::TelemetryData* telemetry) -> void;

protected:
	cMain* m_MainFrame{};
	CameraControl* m_CameraControl{};
	unsigned short* m_BackgroundSubtractionDataPtr{};
	unsigned short m_Binning{ 1 };
	MainFrameVariables::BinningModes m_BinningMode{ MainFrameVariables::BinningModes::BINNING_AVERAGE };
	int m_MedianBlurRadius{ 0 };

	int m_ExposureUS{};
	wxSize m_ImageSize{};

	// Thread
	std::atomic<bool>* m_ThreadFinished{};
	std::atomic<bool>* m_AliveOrDeadThread{};

	std::atomic<bool>* m_IsDrawExecutionFinished{};

	std::unique_ptr<unsigned short[]> m_BinnedBg;
	wxSize m_BgSize{};
	unsigned short m_BgBinning{};
	MainFrameVariables::BinningModes m_BgMode{};

	// ROI (0-based, sensor coordinates)
	wxRect m_RequestedRoi0{};
	bool m_RoiActive{ false };
	bool m_UseHardwareRoi{ false };
	int m_SensorW{ 0 };
	int m_SensorH{ 0 };
	std::unique_ptr<unsigned short[]> m_RoiTmp; // used when cropping from full frame

	bool m_SpectroscopyMode{ false };
	unsigned long long m_SpectroscopyFrameCount{ 0 };
};
/* ___ End Worker Thread ___ */

/* ___ Start Worker Thread ___ */
class WorkerThread final: public LiveCapturing
{
public:
	WorkerThread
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
	);
	~WorkerThread();

	virtual void* Entry() override;

private:
	auto MoveFirstStage(const float position) -> float;

	auto SaveImage
	(
		unsigned short* dataPtr, 
		const int& imgWidth,
		const int& imgHeight,
		const std::string& fileName
	) -> bool;

	auto CalculateFWHM
	(
		unsigned short* dataPtr, 
		const int& imgWidth,
		const int& imgHeight,
		const int& stepNumber
	) -> bool;

	wxBitmap CreateGraph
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
		const double* const hewData = nullptr,
		const double bestFocusIndex = -1.0,
		const wxString& bestFocusText = wxEmptyString
	);

	/// Best focus from the HEW curve: a parabola through the minimum and its neighbours.
	/// Returns the (fractional) step index, or -1 when there are not enough valid points.
	static auto FindBestFocusIndex(const double* hew, unsigned int count) -> double;

	auto SaveGraph
	(
		const wxBitmap& bitmap, 
		const wxString filePath
	) -> void;

	auto SaveFWHMTXTData
	(
		const wxString& filePath,
		const size_t dataSize,
		const double* horizontalFWHMData, 
		const double* verticalFWHMData, 
		const float* firstAxisData, 
		const float* secondAxisData = nullptr
	) -> void;

	/// Micrometres per pixel of the processed (binned) frames
	auto UmPerProcessedPixel() const -> double { return m_PixelSizeUM * std::max<int>(1, m_Binning); }


	auto PrepareFileName
	(
		const int imageNumber,
		const float firstStagePosition,
		const float secondStagePosition,
		const std::string hours,
		const std::string minutes,
		const std::string seconds
	) -> std::string
	{
		std::string fileName{};
		{
			std::string first_axis_position_str = std::format("{:.3f}", firstStagePosition);
			std::replace(first_axis_position_str.begin(), first_axis_position_str.end(), '.', '_');

			std::string second_axis_position_str = std::format("{:.3f}", secondStagePosition);
			std::replace(second_axis_position_str.begin(), second_axis_position_str.end(), '.', '_');

			fileName = std::string(m_ImagePath.mb_str()) + std::string("\\") +
				std::string("img_");
			fileName += imageNumber < 10 ? std::string("0") : std::string("");
			fileName += std::to_string(imageNumber) + std::string("_") +
				hours + std::string("H_") +
				minutes + std::string("M_") +
				seconds + std::string("S_") +
				std::to_string(m_ExposureUS) + std::string("us")
				+ std::string("_1A_") + first_axis_position_str;
			fileName += secondStagePosition != 0.f ? std::string("_2A_") + second_axis_position_str : "";

			fileName += std::string(".tif");
		}

		return fileName;
	};

	auto AxisNameToString(const int axis) -> std::string
	{
		switch (axis) {
		case SettingsVariables::DETECTOR_X:   return "DETECTOR X";
		case SettingsVariables::DETECTOR_Y:   return "DETECTOR Y";
		case SettingsVariables::DETECTOR_Z:   return "DETECTOR Z";
		case SettingsVariables::OPTICS_X:   return "OPTICS X";
		case SettingsVariables::OPTICS_Y:   return "OPTICS Y";
		case SettingsVariables::OPTICS_Z:   return "OPTICS Z";
		case SettingsVariables::AUX_X:   return "AUX X";
		case SettingsVariables::AUX_Y:   return "AUX Y";
		case SettingsVariables::AUX_Z:   return "AUX Z";
		default:           return "Unknown";
		}
	};

private:
	//cSettings* m_Settings{};
	wxString m_ImagePath{};
	MainFrameVariables::AxisMeasurement* m_FirstAxis{}, * m_SecondAxis{};
	int m_DecimalDigits{ 3 };

	// FWHM / spot analysis of every step (values in um, 0 = not measurable)
	std::unique_ptr<double[]> m_HorizontalFWHMData{}, m_VerticalFWHMData{};
	std::unique_ptr<double[]> m_HEWData{};
	std::vector<SpotAnalysis::Result> m_SpotResults{};
	std::unique_ptr<float[]> m_FirstAxisPositionsData{};
	double m_PixelSizeUM{};
};
/* ___ End Worker Thread ___ */

/* ___ Start Temperature Thread ___ */
class TemperatureThread final : public wxThread
{
public:
	TemperatureThread(cMain* frame, std::shared_ptr<CameraControl> camera, int interval_ms = 300)
		: 
		wxThread(wxTHREAD_JOINABLE), 
		m_Frame(frame), 
		m_CameraControlW(std::move(camera)), 
		m_IntervalMS(interval_ms), 
		m_PauseCond(m_PauseMtx) 
	{ }

	~TemperatureThread() override { Stop(); }

	bool Start()
	{
		if (IsRunning())
		{
			if (IsPaused())
				Resume();
			return true;
		}

		if (Create() != wxTHREAD_NO_ERROR) return false;
		SetPriority(WXTHREAD_MIN_PRIORITY);
		return Run() == wxTHREAD_NO_ERROR;
	}

	void Stop()
	{
		{
			wxMutexLocker lock(m_PauseMtx);
			m_Paused = false;
			m_PauseCond.Broadcast(); // wake if paused
		}

		if (IsRunning())
		{
			Delete();  // signals TestDestroy()
			Wait();    // join
		}
	}

	void Pause()
	{
		wxMutexLocker lock(m_PauseMtx);
		m_Paused = true;
	}

	void Resume()
	{
		if (!IsRunning())
		{
			Start();
			return;
		}

		wxMutexLocker lock(m_PauseMtx);

		if (!m_Paused)
			return;

		m_Paused = false;
		m_PauseCond.Broadcast();
	}

	bool IsPaused() const
	{
		wxMutexLocker lock(m_PauseMtx);
		return m_Paused;
	}

protected:
	ExitCode Entry() override
	{
		while (!TestDestroy())
		{
			// Pause gate
			{
				wxMutexLocker lock(m_PauseMtx);
				while (m_Paused && !TestDestroy())
				{
					// timeout keeps responsiveness to Delete()
					m_PauseCond.WaitTimeout(200);
				}
			}

			if (TestDestroy())
				break;

			auto cam = m_CameraControlW.lock();

			if (!m_Frame || !cam)
				break;

			// If camera is gone, notify main and stop this thread
			if (!cam->IsConnected())
			{
				wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_TEMPERATURE);
				// Use a sentinel: power_utilization_pct = -999 to mean “disconnected”
				MainFrameVariables::TelemetryData td{};
				td.temperature_degC = 0.0;
				td.supply_voltage_V = 0.0;
				td.power_utilization_pct = -999;
				evt.SetPayload(td);
				wxQueueEvent(m_Frame, evt.Clone());
				break;
			}

			const double t = cam->GetSensorTemperature();
			const double v = cam->GetSupplyVoltage();

			const int pu = cam->GetPowerUtilization();

			MainFrameVariables::TelemetryData td;
			td.temperature_degC = t;
			td.supply_voltage_V = v;
			td.power_utilization_pct = pu;

			wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_TEMPERATURE);
			evt.SetPayload(td);
			wxQueueEvent(m_Frame, evt.Clone());

			wxThread::Sleep(m_IntervalMS);
		}
		return (ExitCode)0;
	}

private:
	cMain* m_Frame{};
	std::weak_ptr<CameraControl> m_CameraControlW{};
	int m_IntervalMS{ 300 };

	mutable wxMutex m_PauseMtx{};
	wxCondition m_PauseCond;
	bool m_Paused{ false };
};
/* ___ End Temperature Thread ___ */

/* ___ Start Motor Move Thread ___ */
// Runs a single stage move (set/offset/center/home) off the UI thread, so the
// main event loop keeps pumping and a Stop click can be delivered and acted
// on while the move is still in progress. One-shot: it performs exactly one
// operation, posts the resulting position back to cMain, and exits.
class MotorMoveThread final : public wxThread
{
public:
	MotorMoveThread
	(
		cMain* frame,
		std::function<float()> operation,
		int controlIndex,
		SettingsVariables::MotorsNames motorType
	)
		: wxThread(wxTHREAD_DETACHED),
		m_Frame(frame),
		m_Operation(std::move(operation)),
		m_ControlIndex(controlIndex),
		m_MotorType(motorType)
	{ }

protected:
	ExitCode Entry() override
	{
		const float newPosition = m_Operation ? m_Operation() : 0.f;

		if (m_Frame)
		{
			MainFrameVariables::MotorMovePayload payload{};
			payload.newPosition = newPosition;
			payload.controlIndex = m_ControlIndex;
			payload.motorType = static_cast<int>(m_MotorType);

			wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_MOTOR_MOVE_FINISHED);
			evt.SetPayload(payload);
			wxQueueEvent(m_Frame, evt.Clone());
		}

		return (ExitCode)0;
	}

private:
	cMain* m_Frame{};
	std::function<float()> m_Operation{};
	int m_ControlIndex{};
	SettingsVariables::MotorsNames m_MotorType{};
};
/* ___ End Motor Move Thread ___ */

/* ___ Start Stop-All Thread ___ */
// Runs cSettings::StopAllMotors() off the UI thread. Standa's stop is a
// fast direct command_stop() call, but a real Xeryon stop has to terminate
// a stuck helper process and then run another short script to send an
// actual STOP=0 to the controller (see XeryonMotor::Stop), which can take
// up to ~2 seconds. Keeping this off the UI thread means clicking Stop is
// never itself the thing that freezes the app.
class StopAllMotorsThread final : public wxThread
{
public:
	StopAllMotorsThread(cMain* frame, cSettings* settings)
		: wxThread(wxTHREAD_DETACHED), m_Frame(frame), m_Settings(settings)
	{ }

protected:
	ExitCode Entry() override
	{
		if (m_Settings)
			m_Settings->StopAllMotors();

		if (m_Frame)
		{
			wxThreadEvent evt(wxEVT_THREAD, MainFrameVariables::ID::THREAD_STOP_ALL_FINISHED);
			wxQueueEvent(m_Frame, evt.Clone());
		}

		return (ExitCode)0;
	}

private:
	cMain* m_Frame{};
	cSettings* m_Settings{};
};
/* ___ End Stop-All Thread ___ */

/* ___ Start Progress Thread ___ */
class ProgressThread final : public wxThreadHelper
{
public:
	ProgressThread(cSettings* settings, cMain* main_frame);
	virtual void* Entry();
	~ProgressThread();

private:
	cSettings* m_Settings{};
	cMain* m_Frame{};
	int m_Progress{};
	wxString m_ProgressMsg{};
};
/* ___ End  Progress Thread ___ */

/* ___ Start ProgressBar ___ */
class ProgressBar final : public wxFrame
{
public:
	ProgressBar(wxWindow* parent, const wxPoint& pos, const wxSize& size);
	void UpdateProgressWithMessage(const wxString& msg, const int& progress);
	void UpdateElapsedTime(const uint64_t& elapsed_seconds);
	void UpdateEstimatedTime(const int& prgs, const uint64_t& estimated_seconds);
	~ProgressBar();
private:
	void CreateProgressBar();

private:
	ProgressPanel* m_ProgressPanel{};
	wxSize m_MainSize{};

	DECLARE_EVENT_TABLE()
};
/* ___ End ProgressBar ___ */

/* ___ Start ProgressPanel ___ */
class ProgressPanel final : public wxPanel
{
public:
	ProgressPanel(wxFrame* parent, const wxSize& size);
	void SetSize(const wxSize& new_size);
	void SetProgress(const int& progress);
	void SetElapsedTime(const int& elapsed_time);
	void SetEstimatedTime(const int& progress, const int& estimated_time);
	void SetComment(const wxString& progress_comment);

private:
	void PaintEvent(wxPaintEvent& evt);
	void Render(wxBufferedPaintDC& dc);
	void OnSize(wxSizeEvent& evt);

private:
	int m_Width{}, m_Height{};
	int m_Progress{}, m_PreviousEstimateProgress{};
	int m_ElapsedTime{}, m_EstimatedTime{}; // Time in seconds
	int m_ElapsedHours{}, m_ElapsedMinutes{}, m_ElapsedSeconds{};
	wxString m_ProgressComment{ "Moving to start position" };

	DECLARE_EVENT_TABLE()
};
/* ___ End ProgressPanel ___ */

#endif // !CMAIN_H
