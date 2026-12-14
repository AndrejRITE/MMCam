#include "cGenerateReportDialog.h"

#include "wx/fileconf.h"

wxIMPLEMENT_CLASS(cGenerateReportDialog, wxPropertySheetDialog);
wxBEGIN_EVENT_TABLE(cGenerateReportDialog, wxPropertySheetDialog)
    EVT_CHOICE(GenerateReportVariables::ID_IMG_DATA_TYPE, cGenerateReportDialog::OnDataTypeChoice)
wxEND_EVENT_TABLE()

cGenerateReportDialog::cGenerateReportDialog
(
    wxWindow* parent, 
	GenerateReportVariables::InputParameters inputParameters
)
{
    m_InputParameters = std::make_unique<GenerateReportVariables::InputParameters>(inputParameters);

    Create(parent, wxID_ANY, "Generate Report", wxDefaultPosition, wxDefaultSize,
        wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);

	CreateButtons(wxOK | wxCANCEL);
    Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnExitButtonClicked, this);

    auto notebook = GetBookCtrl();

	auto size = wxSize(16, 16);
	auto imageList = new wxImageList(size.GetWidth(), size.GetHeight(), true);

    notebook->SetImageList(imageList);
    int imgIndexReportVariables{}, imgIndexFFC{}, imgIndexInputImages{};

	{
		auto bitmap = wxART_FILE_PRESENT;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(0, 162, 232);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexReportVariables = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_FLIP_TO_BACK;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(238, 138, 248);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexFFC = imageList->Add(bmp);
	}

	{
		auto bitmap = wxART_IMAGE_SEARCH;
		auto client = wxART_CLIENT_MATERIAL_ROUND;
		auto color = wxColour(117, 250, 97);

		auto bmp = wxMaterialDesignArtProvider::GetBitmap
		(
			bitmap,
			client,
			size,
			color
		);

		imgIndexInputImages = imageList->Add(bmp);
	}

    auto reportVariables = CreateReportVariablesPage(notebook);
    auto flatFieldPage = CreateFlatFieldPage(notebook);
    auto inputImagesPage = CreateInputImagesPage(notebook);

    notebook->AddPage
    (
        reportVariables, 
        "Report Details", 
#ifdef _DEBUG
        false,
#else
        true, 
#endif // _DEBUG
        imgIndexReportVariables
    );
    
    notebook->AddPage
    (
        flatFieldPage, 
        "Reference Images", 
        false, 
        imgIndexFFC
    );
    
    notebook->AddPage
    (
        inputImagesPage, 
        "Measurement Images", 
#ifdef _DEBUG
        true,
#else
        false, 
#endif // _DEBUG
        imgIndexInputImages
    );

    LoadRememberedValues();

    m_StartPositionTxtCtrl->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) { UpdatePositionsSummary(); e.Skip(); });
    m_StepTxtCtrl->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) { UpdatePositionsSummary(); e.Skip(); });
    UpdatePositionsSummary();

    if (auto* okButton = FindWindow(wxID_OK))
    {
        if (auto* button = wxDynamicCast(okButton, wxButton))
        {
            button->SetLabel("&Generate...");
            button->SetToolTip("Check the inputs, then choose where to save the PDF report");
        }
    }

    LayoutDialog();
    SetMinSize(GetSize());
}

wxPanel* cGenerateReportDialog::CreateReportVariablesPage(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent, wxID_ANY);
    wxBoxSizer* topSizer = new wxBoxSizer(wxVERTICAL);

    wxStaticBox* reportParametersStaticBox = new wxStaticBox(panel, wxID_ANY, "Report Parameters");


    {
        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(reportParametersStaticBox, wxVERTICAL);

        wxSizer* const settings_grid_sizer = new wxGridSizer(2);

        // Report Name
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Report Name:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_ReportNameTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_REPORT_NAME_TXT_CTRL,
                    wxString("TEST REPORT"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_ReportNameTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Optics Scheme
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Optics Scheme:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxArrayString pngFiles;
            GetPngFiles(m_ReportGeneratorPath, pngFiles);

            m_OpticsSchemeChoice = std::make_unique<wxChoice>
                (
                    panel,
                    GenerateReportVariables::ID_OPTICS_CHEME_CHOICE,
                    wxDefaultPosition,
                    wxDefaultSize,
                    pngFiles
                );

            if (!pngFiles.IsEmpty())
				m_OpticsSchemeChoice->SetSelection(0);

            settings_grid_sizer->Add(m_OpticsSchemeChoice.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }


        // Author
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Author:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_AuthorTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_REPORT_AUTHOR_TXT_CTRL,
#ifdef _DEBUG
                    wxString("Andrej"),
#else
                    wxString("Veronika Marsikova"),
#endif // _DEBUG
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_AuthorTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Customer
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Customer:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_CustomerTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_CUSTOMER_TXT_CTRL,
                    wxString("BRU"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_CustomerTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Optics Serial Number
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Serial Number:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_OpticsSerialNumberTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_OPTICS_SERIAL_NUMBER_TXT_CTRL,
                    wxString("037"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_OpticsSerialNumberTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Optics Product Number
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Product Number:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_OpticsProductNumberTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_OPTICS_PRODUCT_NUMBER_TXT_CTRL,
                    wxString("037-066"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_OpticsProductNumberTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Optics Type
        {
            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Optics Type:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            m_OpticsTypeTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_OPTICS_TYPE_TXT_CTRL,
                    wxString("C0-06-19"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            settings_grid_sizer->Add(m_OpticsTypeTxtCtrl.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }

        // Start Position
        {
            wxBoxSizer* horSizer = new wxBoxSizer(wxHORIZONTAL);

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Start Position:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxFloatingPointValidator<double> val(2, NULL, wxNUM_VAL_ZERO_AS_BLANK);
            //val.SetMin(1);
            m_StartPositionTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_START_POSITION_TXT_CTRL,
                    wxString("22.50"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_StartPositionTxtCtrl->SetValidator(val);

            horSizer->Add(m_StartPositionTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
            horSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[mm]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(horSizer, 0, wxEXPAND);
        }

        // Step
        {
            wxBoxSizer* horSizer = new wxBoxSizer(wxHORIZONTAL);

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Step:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxFloatingPointValidator<double> val(3, NULL, wxNUM_VAL_ZERO_AS_BLANK);
            m_StepTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_STEP_TXT_CTRL,
                    wxString("0.025"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_StepTxtCtrl->SetValidator(val);

            horSizer->Add(m_StepTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
            horSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[mm]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(horSizer, 0, wxEXPAND);
        }

        // Focus Exposure
        {
            wxBoxSizer* horSizer = new wxBoxSizer(wxHORIZONTAL);

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Focus Exposure:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxIntegerValidator<unsigned int> val(NULL);
            val.SetMin(1);
            m_FocusExposureTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_FOCUS_EXPOSURE_TXT_CTRL,
                    wxString("8"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_FocusExposureTxtCtrl->SetValidator(val);

            horSizer->Add(m_FocusExposureTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
            horSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[ms]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(horSizer, 0, wxEXPAND);
        }

        // Circle Exposure
        {
            wxBoxSizer* horSizer = new wxBoxSizer(wxHORIZONTAL);

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Circle Exposure:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxIntegerValidator<unsigned int> val(NULL);
            val.SetMin(1);
            m_CircleExposureTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_CIRCLE_EXPOSURE_TXT_CTRL,
                    wxString("150"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_CircleExposureTxtCtrl->SetValidator(val);

            horSizer->Add(m_CircleExposureTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
            horSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[ms]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(horSizer, 0, wxEXPAND);
        }


        staticBoxSizer->Add(settings_grid_sizer, 0, wxEXPAND | wxALL, 5);

        m_PositionsSummaryText = new wxStaticText(panel, wxID_ANY, wxEmptyString);
        m_PositionsSummaryText->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
        staticBoxSizer->Add(m_PositionsSummaryText, 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
		topSizer->Add(staticBoxSizer, wxSizerFlags(1).Expand().Border(wxALL, 5));
    }


    panel->SetSizerAndFit(topSizer);
    return panel;
}

wxPanel* cGenerateReportDialog::CreateFlatFieldPage(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent, wxID_ANY);
    wxBoxSizer* topSizer = new wxBoxSizer(wxVERTICAL);

    {
        auto hint = new wxStaticText
        (
            panel, wxID_ANY,
            "Dark (black) and flat (white) 16-bit TIFF images, the same size as the measurement images.\n"
            "The black and white images correct the focus series; the circle black image corrects the circle series."
        );
        hint->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
        topSizer->Add(hint, 0, wxALL, 8);
    }

    wxStaticBox* imageParametersStaticBox = new wxStaticBox(panel, wxID_ANY, "Image Parameters");
    {
        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(imageParametersStaticBox, wxVERTICAL);

        wxSizer* const settings_grid_sizer = new wxGridSizer(2);
        // Data Type
        {
            wxArrayString dataTypeChoices;
            {
                dataTypeChoices.Add("8-bit");
                dataTypeChoices.Add("16-bit Signed");
                dataTypeChoices.Add("16-bit Unsigned");
            }

            m_ImgDataTypeChoice = std::make_unique<wxChoice>
                (
                    panel,
                    GenerateReportVariables::ID_IMG_DATA_TYPE,
                    wxDefaultPosition,
                    wxDefaultSize,
                    dataTypeChoices
                );
            m_ImgDataTypeChoice->SetSelection(2);
            m_ImgDataTypeChoice->Disable();

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Data type:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            settings_grid_sizer->Add(m_ImgDataTypeChoice.get(), wxSizerFlags(1).Expand().Align(wxALIGN_CENTER_VERTICAL));
        }
        // Image Width
        {
            wxBoxSizer* imageWidthSizer = new wxBoxSizer(wxHORIZONTAL);


            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Width:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxIntegerValidator<unsigned int> val(NULL, wxNUM_VAL_THOUSANDS_SEPARATOR);
            val.SetMin(1);
            m_ImgWidthTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_IMG_WIDTH,
                    wxString("0"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_ImgWidthTxtCtrl->SetToolTip("Only non-zero positive values are accepted");
            m_ImgWidthTxtCtrl->SetValidator(val);
            m_ImgWidthTxtCtrl->Disable();

#ifdef _DEBUG
            //m_ImgWidthTxtCtrl->ChangeValue(wxString::Format(wxT("%i"), 2592));
#endif // _DEBUG

            imageWidthSizer->Add(m_ImgWidthTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);
            imageWidthSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[px]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(imageWidthSizer, 0, wxEXPAND);
        }
        // Image Height
        {
            wxBoxSizer* imageHeightSizer = new wxBoxSizer(wxHORIZONTAL);

            settings_grid_sizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "&Height:"
                ),
                0, wxALL | wxALIGN_CENTER_VERTICAL, 5
            );

            wxIntegerValidator<unsigned int> val(NULL, wxNUM_VAL_THOUSANDS_SEPARATOR);
            val.SetMin(1);
            m_ImgHeightTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_IMG_HEIGHT,
                    wxString("0"),
                    wxDefaultPosition,
                    wxDefaultSize,
                    wxTE_CENTRE
                );
            m_ImgHeightTxtCtrl->SetToolTip("Only non-zero positive values are accepted");
            m_ImgHeightTxtCtrl->SetValidator(val);
            m_ImgHeightTxtCtrl->Disable();

#ifdef _DEBUG
            //m_ImgHeightTxtCtrl->ChangeValue(wxString::Format(wxT("%i"), 1944));
#endif // _DEBUG

            imageHeightSizer->Add(m_ImgHeightTxtCtrl.get(), 0, wxALIGN_CENTER_VERTICAL);

            imageHeightSizer->Add
            (
                new wxStaticText
                (
                    panel,
                    wxID_ANY,
                    "[px]"
                ),
                0, wxLEFT | wxALIGN_CENTER_VERTICAL, 5
            );
            settings_grid_sizer->Add(imageHeightSizer, 0, wxEXPAND);
        }
        staticBoxSizer->Add(settings_grid_sizer, 0, wxCENTER | wxALL, 5);
		//topSizer->Add(staticBoxSizer, wxSizerFlags(1).Expand().Border(wxALL, 5));
		topSizer->Add(staticBoxSizer, 0, wxEXPAND | wxALL, 5);
    }


	// Original Black Image
    wxStaticBox* blackStaticBox = new wxStaticBox(panel, wxID_ANY, "Original Black Image");
    {
        blackStaticBox->SetBackgroundColour(wxColor(90, 90, 90));

        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(blackStaticBox, wxVERTICAL);
        {
            wxBoxSizer* horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

            m_OriginalBlackImgPathTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_ORIGINAL_BLACK_PATH_TXT_CTRL,
                    wxT("Black Image Path..."),
                    wxDefaultPosition, wxDefaultSize,
					wxTE_LEFT | wxTE_READONLY
                );

            horizontalSizer->Add(m_OriginalBlackImgPathTxtCtrl.get(), 1, wxLEFT | wxRIGHT | wxEXPAND, 2);

			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_TOGGLE_OFF, 
				wxART_CLIENT_AWESOME_SOLID, 
				wxSize(16, 16), 
				wxColour(255, 0, 0)
			);

            m_OpenOriginalBlackImgBtn = std::make_unique<wxBitmapButton>
                (
                    panel,
                    GenerateReportVariables::ID_OPEN_ORIGINAL_BLACK_BTN,
                    bmp
                );
			m_OpenOriginalBlackImgBtn->SetToolTip("Select the image (click again to clear it)");
			m_OpenOriginalBlackImgBtn->Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnOpenOriginalBlackImageBtn, this);

            horizontalSizer->Add(m_OpenOriginalBlackImgBtn.get(), 0, wxRIGHT, 2);

            staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);
        }
		topSizer->Add(staticBoxSizer, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    }

	// Original White Image
    wxStaticBox* whiteStaticBox = new wxStaticBox(panel, wxID_ANY, "Original White Image");
    {
        whiteStaticBox->SetBackgroundColour(wxColor(162, 162, 162));
        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(whiteStaticBox, wxVERTICAL);
        {
            wxBoxSizer* horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

            m_OriginalWhiteImgPathTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_ORIGINAL_WHITE_PATH_TXT_CTRL,
                    wxT("White Image Path..."),
                    wxDefaultPosition, wxDefaultSize,
					wxTE_LEFT | wxTE_READONLY
                );

            horizontalSizer->Add(m_OriginalWhiteImgPathTxtCtrl.get(), 1, wxLEFT | wxRIGHT | wxEXPAND, 2);

			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_TOGGLE_OFF, 
				wxART_CLIENT_AWESOME_SOLID, 
				wxSize(16, 16), 
				wxColour(255, 0, 0)
			);

            m_OpenOriginalWhiteImgBtn = std::make_unique<wxBitmapButton>
                (
                    panel,
                    GenerateReportVariables::ID_OPEN_ORIGINAL_WHITE_BTN,
                    bmp
                );

			m_OpenOriginalWhiteImgBtn->SetToolTip("Select the image (click again to clear it)");
			m_OpenOriginalWhiteImgBtn->Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnOpenOriginalWhiteImageBtn, this);

            horizontalSizer->Add(m_OpenOriginalWhiteImgBtn.get(), 0, wxRIGHT, 2);
            staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);
        }
		topSizer->Add(staticBoxSizer,0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    }

    topSizer->AddStretchSpacer();

	// Circle Black Image
    wxStaticBox* circleBlackStaticBox = new wxStaticBox(panel, wxID_ANY, "Circle Black Image");
    {
        circleBlackStaticBox->SetBackgroundColour(wxColor(90, 90, 90));

        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(circleBlackStaticBox, wxVERTICAL);
        {
            wxBoxSizer* horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

            m_CircleBlackImgPathTxtCtrl = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_CIRCLE_BLACK_PATH_TXT_CTRL,
                    wxT("Black Image Path..."),
                    wxDefaultPosition, wxDefaultSize,
					wxTE_LEFT | wxTE_READONLY
                );

            horizontalSizer->Add(m_CircleBlackImgPathTxtCtrl.get(), 1, wxLEFT | wxRIGHT | wxEXPAND, 2);

			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_TOGGLE_OFF, 
				wxART_CLIENT_AWESOME_SOLID, 
				wxSize(16, 16), 
				wxColour(255, 0, 0)
			);

            m_OpenCircleBlackImgBtn = std::make_unique<wxBitmapButton>
                (
                    panel,
                    GenerateReportVariables::ID_OPEN_CIRCLE_BLACK_BTN,
                    bmp
                );
			m_OpenCircleBlackImgBtn->SetToolTip("Select the image (click again to clear it)");
			m_OpenCircleBlackImgBtn->Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnOpenCircleBlackImageBtn, this);

            horizontalSizer->Add(m_OpenCircleBlackImgBtn.get(), 0, wxRIGHT, 2);

            staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);
        }
		topSizer->Add(staticBoxSizer, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    }



    panel->SetSizerAndFit(topSizer);
    return panel;
}

wxPanel* cGenerateReportDialog::CreateInputImagesPage(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent, wxID_ANY);
    wxBoxSizer* topSizer = new wxBoxSizer(wxVERTICAL);

    {
        auto hint = new wxStaticText
        (
            panel, wxID_ANY,
            wxString::Format
            (
                "Select all %d images of each series at once. They are sorted by file name,\n"
                "and that order must match the positions (start + n x step). Hover a list to see the order.",
                MeasurementImagesCount
            )
        );
        hint->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
        topSizer->Add(hint, 0, wxALL, 8);
    }

	// Images for Calculation
    wxStaticBox* calculatedImagesStaticBox = new wxStaticBox(panel, wxID_ANY, "Images for Calculation");
    {
        calculatedImagesStaticBox->SetBackgroundColour(wxColor(34, 177, 76));
        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(calculatedImagesStaticBox, wxVERTICAL);
        {
            wxBoxSizer* horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

            m_ImagesForCalculationPaths = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_IMAGES_FOR_CALCULATION_PATHS_TXT_CTRL,
                    wxT("Images Paths..."),
                    wxDefaultPosition, wxDefaultSize,
					wxTE_LEFT | wxTE_READONLY
                );

            horizontalSizer->Add(m_ImagesForCalculationPaths.get(), 1, wxLEFT | wxRIGHT | wxEXPAND, 2);

			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_TOGGLE_OFF, 
				wxART_CLIENT_AWESOME_SOLID, 
				wxSize(16, 16), 
				wxColour(255, 0, 0)
			);

            m_OpenImagesForCalculationBtn = std::make_unique<wxBitmapButton>
                (
                    panel,
                    GenerateReportVariables::ID_OPEN_IMAGES_FOR_CALCULATION_BTN,
                    bmp
                );

			m_OpenImagesForCalculationBtn->SetToolTip(wxString::Format("Select all %d images (click again to clear them)", MeasurementImagesCount));
			m_OpenImagesForCalculationBtn->Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnOpenImagesForCalculationBtn, this);

            horizontalSizer->Add(m_OpenImagesForCalculationBtn.get(), 0, wxRIGHT, 2);
            staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);
        }
		topSizer->Add(staticBoxSizer,0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    }

	topSizer->AddSpacer(5);

	// Circle Images for Calculation
    wxStaticBox* circleImagesStaticBox = new wxStaticBox(panel, wxID_ANY, "Circle Images for Calculation");
    {
        circleImagesStaticBox->SetBackgroundColour(wxColor(0, 162, 232));
        wxStaticBoxSizer* staticBoxSizer = new wxStaticBoxSizer(circleImagesStaticBox, wxVERTICAL);
        {
            wxBoxSizer* horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

            m_CircleImagesForCalculationPaths = std::make_unique<wxTextCtrl>
                (
                    panel,
                    GenerateReportVariables::ID_CIRCLE_IMAGES_FOR_CALCULATION_PATHS_TXT_CTRL,
                    wxT("Circle Images Paths..."),
                    wxDefaultPosition, wxDefaultSize,
					wxTE_LEFT | wxTE_READONLY
                );

            horizontalSizer->Add(m_CircleImagesForCalculationPaths.get(), 1, wxLEFT | wxRIGHT | wxEXPAND, 2);

			auto bmp = wxMaterialDesignArtProvider::GetBitmap
			(
				wxART_TOGGLE_OFF, 
				wxART_CLIENT_AWESOME_SOLID, 
				wxSize(16, 16), 
				wxColour(255, 0, 0)
			);

            m_OpenCircleImagesForCalculationBtn = std::make_unique<wxBitmapButton>
                (
                    panel,
                    GenerateReportVariables::ID_OPEN_CIRCLE_IMAGES_FOR_CALCULATION_BTN,
                    bmp
                );

			m_OpenCircleImagesForCalculationBtn->SetToolTip(wxString::Format("Select all %d images (click again to clear them)", MeasurementImagesCount));
			m_OpenCircleImagesForCalculationBtn->Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnOpenCircleImagesForCalculationBtn, this);

            horizontalSizer->Add(m_OpenCircleImagesForCalculationBtn.get(), 0, wxRIGHT, 2);
            staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);
        }
		topSizer->Add(staticBoxSizer,0, wxEXPAND | wxLEFT | wxRIGHT, 5);
    }

	topSizer->AddStretchSpacer();

    auto xRayTestStaticBox = new wxStaticBoxSizer
    (
        wxVERTICAL,
        panel,
        "X-Ray Test (Optional)"
    );

    for (std::size_t i = 0; i < XRayImageCount; ++i)
    {
        CreateXRayImageControls(panel, xRayTestStaticBox, i);

        if (i + 1 < XRayImageCount)
        {
            xRayTestStaticBox->AddSpacer(5);
        }
    }

	topSizer->Add(xRayTestStaticBox, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);

    panel->SetSizerAndFit(topSizer);
    return panel;
}

namespace
{
	auto MakeToggleBitmap(bool isOn) -> wxBitmap
	{
		return wxMaterialDesignArtProvider::GetBitmap
		(
			isOn ? wxART_TOGGLE_ON : wxART_TOGGLE_OFF,
			wxART_CLIENT_AWESOME_SOLID,
			wxSize(16, 16),
			isOn ? wxColour(0, 200, 0) : wxColour(255, 0, 0)
		);
	}

	auto DescribeImageType(const cv::Mat& image) -> wxString
	{
		const auto channels = image.channels();
		wxString depth{};
		switch (image.depth())
		{
		case CV_8U:  depth = "8-bit"; break;
		case CV_8S:  depth = "8-bit signed"; break;
		case CV_16U: depth = "16-bit"; break;
		case CV_16S: depth = "16-bit signed"; break;
		case CV_32F: depth = "32-bit float"; break;
		default:     depth = "unsupported"; break;
		}
		return channels == 1 ? depth + " greyscale" : wxString::Format("%s, %d channels", depth, channels);
	}

	constexpr auto ReportDialogTitle = "Generate Report";
	constexpr auto TiffFilter = "TIFF images (*.tif;*.tiff)|*.tif;*.tiff|All files (*.*)|*.*";
}

auto cGenerateReportDialog::GetExpectedImageSize() const -> wxSize
{
	long width{}, height{};
	m_ImgWidthTxtCtrl->GetValue().ToLong(&width);
	m_ImgHeightTxtCtrl->GetValue().ToLong(&height);
	if (width <= 0 || height <= 0) return {};
	return wxSize(static_cast<int>(width), static_cast<int>(height));
}

auto cGenerateReportDialog::UpdateImageSizeFields() -> void
{
	// Once nothing is selected any more, images of another size may be chosen
	if (!m_IsOriginalBlackImgToggled && !m_IsOriginalWhiteImageToggled && !m_IsCircleBlackImgToggled
		&& !m_IsOpenImagesForCalculationToggled && !m_IsOpenCircleImagesForCalculationToggled)
	{
		m_ImgWidthTxtCtrl->ChangeValue("0");
		m_ImgHeightTxtCtrl->ChangeValue("0");
	}
}

auto cGenerateReportDialog::PickReferenceImage
(
	wxTextCtrl* pathCtrl,
	wxBitmapButton* button,
	bool& isSet,
	wxString& storedPath,
	const wxString& placeholder,
	const wxString& dialogTitle,
	const wxString& debugPath
) -> void
{
	if (isSet)
	{
		storedPath.clear();
		pathCtrl->ChangeValue(placeholder);
		pathCtrl->UnsetToolTip();
		button->SetBitmap(MakeToggleBitmap(false));
		isSet = false;
		UpdateImageSizeFields();
		return;
	}

	wxString path{};
#ifdef _DEBUG
	path = debugPath;
#else
	wxFileDialog dlg(this, dialogTitle, m_LastDirectory, wxEmptyString, TiffFilter, wxFD_OPEN | wxFD_FILE_MUST_EXIST);
	if (dlg.ShowModal() != wxID_OK) return;
	path = dlg.GetPath();
#endif // _DEBUG

	m_LastDirectory = wxFileName(path).GetPath();

	cv::Mat image{};
	{
		wxBusyCursor busy;
		image = ReportUtils::ReadImage(path, cv::IMREAD_UNCHANGED);
	}

	if (image.empty())
	{
		wxMessageBox
		(
			"The image could not be read:\n" + path + "\n\nPlease select a TIFF image saved by MMCam.",
			ReportDialogTitle, wxICON_ERROR | wxOK, this
		);
		return;
	}

	if (image.type() != CV_16UC1)
	{
		wxMessageBox
		(
			"The image is " + DescribeImageType(image) + ", but the report needs 16-bit greyscale images:\n" + path,
			ReportDialogTitle, wxICON_ERROR | wxOK, this
		);
		return;
	}

	const auto expected = GetExpectedImageSize();
	if (expected != wxSize() && (image.cols != expected.GetWidth() || image.rows != expected.GetHeight()))
	{
		wxMessageBox
		(
			wxString::Format
			(
				"The image is %d x %d px, but the images already selected are %d x %d px:\n%s\n\n"
				"All images of one report must have the same size.",
				image.cols, image.rows, expected.GetWidth(), expected.GetHeight(), path
			),
			ReportDialogTitle, wxICON_ERROR | wxOK, this
		);
		return;
	}

	if (expected == wxSize())
	{
		m_ImgWidthTxtCtrl->ChangeValue(wxString::Format("%i", image.cols));
		m_ImgHeightTxtCtrl->ChangeValue(wxString::Format("%i", image.rows));
	}

	storedPath = path;
	pathCtrl->ChangeValue(path);
	pathCtrl->SetInsertionPointEnd(); // show the file name, not the drive
	pathCtrl->SetToolTip(path);
	button->SetBitmap(MakeToggleBitmap(true));
	isSet = true;
}

auto cGenerateReportDialog::PickMeasurementImages
(
	wxTextCtrl* pathsCtrl,
	wxBitmapButton* button,
	bool& isSet,
	wxArrayString& storedPaths,
	const wxString& placeholder,
	const wxString& dialogTitle,
	const wxArrayString& debugPaths
) -> void
{
	if (isSet)
	{
		storedPaths.Clear();
		pathsCtrl->ChangeValue(placeholder);
		pathsCtrl->UnsetToolTip();
		button->SetBitmap(MakeToggleBitmap(false));
		isSet = false;
		UpdateImageSizeFields();
		return;
	}

	wxArrayString filePaths{};
#ifdef _DEBUG
	filePaths = debugPaths;
#else
	wxFileDialog dlg
	(
		this,
		wxString::Format("%s (select all %d images)", dialogTitle, MeasurementImagesCount),
		m_LastDirectory,
		wxEmptyString,
		TiffFilter,
		wxFD_OPEN | wxFD_MULTIPLE | wxFD_FILE_MUST_EXIST
	);

	while (true)
	{
		if (dlg.ShowModal() != wxID_OK) return;
		dlg.GetPaths(filePaths);
		if (static_cast<int>(filePaths.GetCount()) == MeasurementImagesCount) break;

		wxMessageBox
		(
			wxString::Format
			(
				"You selected %zu image(s), but the report needs exactly %d: one per position.\n\n"
				"Tip: click the first file, then Shift+click the last one.",
				filePaths.GetCount(), MeasurementImagesCount
			),
			ReportDialogTitle, wxICON_WARNING | wxOK, this
		);
	}
#endif // _DEBUG

	if (filePaths.IsEmpty()) return;

	// The order of the files is the order of the positions (start + i * step).
	// A multiple selection comes back in click order, so sort it by file name.
	ReportUtils::SortNaturally(filePaths);
	m_LastDirectory = wxFileName(filePaths[0]).GetPath();

	// Check every image now, rather than after the user has waited for the report
	auto expected = GetExpectedImageSize();
	wxString problems{};
	{
		wxBusyCursor busy;
		for (const auto& path : filePaths)
		{
			const auto image = ReportUtils::ReadImage(path, cv::IMREAD_UNCHANGED);
			const auto name = wxFileName(path).GetFullName();
			if (image.empty())
				problems << "- " << name << ": could not be read\n";
			else if (image.type() != CV_16UC1)
				problems << "- " << name << ": " << DescribeImageType(image) << " (16-bit greyscale needed)\n";
			else if (expected == wxSize())
				expected = wxSize(image.cols, image.rows);
			else if (image.cols != expected.GetWidth() || image.rows != expected.GetHeight())
				problems << wxString::Format("- %s: %d x %d px (expected %d x %d px)\n",
					name, image.cols, image.rows, expected.GetWidth(), expected.GetHeight());
		}
	}

	if (!problems.IsEmpty())
	{
		wxMessageBox
		(
			"These images cannot be used for the report:\n\n" + problems,
			ReportDialogTitle, wxICON_ERROR | wxOK, this
		);
		return;
	}

	if (GetExpectedImageSize() == wxSize())
	{
		m_ImgWidthTxtCtrl->ChangeValue(wxString::Format("%i", expected.GetWidth()));
		m_ImgHeightTxtCtrl->ChangeValue(wxString::Format("%i", expected.GetHeight()));
	}

	storedPaths = filePaths;

	wxString tooltip{};
	for (size_t i = 0; i < filePaths.GetCount(); ++i)
		tooltip << wxString::Format("%2zu. ", i + 1) << wxFileName(filePaths[i]).GetFullName() << "\n";
	tooltip.RemoveLast();

	pathsCtrl->ChangeValue
	(
		wxString::Format
		(
			"%zu images: %s ... %s",
			filePaths.GetCount(),
			wxFileName(filePaths.front()).GetFullName(),
			wxFileName(filePaths.back()).GetFullName()
		)
	);
	pathsCtrl->SetToolTip(tooltip);
	button->SetBitmap(MakeToggleBitmap(true));
	isSet = true;
}

auto cGenerateReportDialog::OnOpenOriginalBlackImageBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	PickReferenceImage
	(
		m_OriginalBlackImgPathTxtCtrl.get(), m_OpenOriginalBlackImgBtn.get(),
		m_IsOriginalBlackImgToggled, m_OriginalBlackImagePath,
		"Black Image Path...", "Select the black (dark) image for the focus series",
		"D:\\Data_RIGAKU\\2025\\VM\\Data\\tmavy.tif"
	);
}

auto cGenerateReportDialog::OnOpenOriginalWhiteImageBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	PickReferenceImage
	(
		m_OriginalWhiteImgPathTxtCtrl.get(), m_OpenOriginalWhiteImgBtn.get(),
		m_IsOriginalWhiteImageToggled, m_OriginalWhiteImagePath,
		"White Image Path...", "Select the white (flat) image for the focus series",
		"D:\\Data_RIGAKU\\2025\\VM\\Data\\svetly.tif"
	);
}

auto cGenerateReportDialog::OnOpenCircleBlackImageBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	PickReferenceImage
	(
		m_CircleBlackImgPathTxtCtrl.get(), m_OpenCircleBlackImgBtn.get(),
		m_IsCircleBlackImgToggled, m_CircleBlackImagePath,
		"Black Image Path...", "Select the black (dark) image for the circle series",
		"D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\tmavy.tif"
	);
}

auto cGenerateReportDialog::OnOpenImagesForCalculationBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	wxArrayString debugPaths{};
#ifdef _DEBUG
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_01_11H_15M_09S_8000us_1A_11_280_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_02_11H_15M_09S_8000us_1A_11_305_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_03_11H_15M_09S_8000us_1A_11_330_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_04_11H_15M_09S_8000us_1A_11_355_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_05_11H_15M_09S_8000us_1A_11_380_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_06_11H_15M_09S_8000us_1A_11_405_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_07_11H_15M_09S_8000us_1A_11_430_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_08_11H_15M_09S_8000us_1A_11_455_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_09_11H_15M_09S_8000us_1A_11_480_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_10_11H_15M_09S_8000us_1A_11_505_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_11_11H_15M_09S_8000us_1A_11_530_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_12_11H_15M_09S_8000us_1A_11_555_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\Data\\img_13_11H_15M_09S_8000us_1A_11_580_2A_0_000.tif");
#endif // _DEBUG

	PickMeasurementImages
	(
		m_ImagesForCalculationPaths.get(), m_OpenImagesForCalculationBtn.get(),
		m_IsOpenImagesForCalculationToggled, m_ImagesForCalculationPathsArray,
		"Images Paths...", "Select the focus series images", debugPaths
	);
}

auto cGenerateReportDialog::OnOpenCircleImagesForCalculationBtn(wxCommandEvent& WXUNUSED(evt)) -> void
{
	wxArrayString debugPaths{};
#ifdef _DEBUG
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_01_09H_48M_52S_150000us_1A_8_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_02_09H_48M_52S_150000us_1A_9_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_03_09H_48M_52S_150000us_1A_9_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_04_09H_48M_52S_150000us_1A_10_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_05_09H_48M_52S_150000us_1A_10_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_06_09H_48M_52S_150000us_1A_11_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_07_09H_48M_52S_150000us_1A_11_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_08_09H_48M_52S_150000us_1A_12_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_09_09H_48M_52S_150000us_1A_12_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_10_09H_48M_52S_150000us_1A_13_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_11_09H_48M_52S_150000us_1A_13_910_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_12_09H_48M_52S_150000us_1A_14_410_2A_0_000.tif");
	debugPaths.Add("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\img_13_09H_48M_52S_150000us_1A_14_910_2A_0_000.tif");
#endif // _DEBUG

	PickMeasurementImages
	(
		m_CircleImagesForCalculationPaths.get(), m_OpenCircleImagesForCalculationBtn.get(),
		m_IsOpenCircleImagesForCalculationToggled, m_CircleImagesForCalculationPathsArray,
		"Circle Images Paths...", "Select the circle series images", debugPaths
	);
}


auto cGenerateReportDialog::OnOpenXRayImageBtn(wxCommandEvent& event_) -> void
{
    const int eventId = event_.GetId();

    const auto it = std::find
    (
        OpenXRayImageButtonIds.begin(),
        OpenXRayImageButtonIds.end(),
        eventId
    );

    if (it == OpenXRayImageButtonIds.end())
    {
        event_.Skip();
        return;
    }

    const auto imageIndex = static_cast<std::size_t>
        (
            std::distance(OpenXRayImageButtonIds.begin(), it)
            );

    OpenXRayImage(imageIndex);
}

auto cGenerateReportDialog::OpenXRayImage(std::size_t imageIndex_) -> void
{
    if (imageIndex_ >= XRayImageCount)
    {
        return;
    }

    auto make_toggle_bitmap = [](bool isToggled_) -> wxBitmap
        {
            return wxMaterialDesignArtProvider::GetBitmap
            (
                isToggled_ ? wxART_TOGGLE_ON : wxART_TOGGLE_OFF,
                wxART_CLIENT_AWESOME_SOLID,
                wxSize(16, 16),
                isToggled_ ? wxColour(0, 255, 0) : wxColour(255, 0, 0)
            );
        };

    const auto imageNumber = imageIndex_ + 1;

    if (m_IsOpenXRayImageToggled[imageIndex_])
    {
        m_XRayImagePaths[imageIndex_]->ChangeValue
        (
            wxString::Format("X-Ray %zu Image Path...", imageNumber)
        );

        m_XRayImagePaths[imageIndex_]->UnsetToolTip();
        m_XRayImageCaptions[imageIndex_]->Disable();
        m_OpenXRayImageBtns[imageIndex_]->SetBitmap(make_toggle_bitmap(false));

        m_IsOpenXRayImageToggled[imageIndex_] = false;
        return;
    }

    wxString filePath{};

#ifdef _DEBUG
    static const std::array<wxString, XRayImageCount> DebugXRayImagePaths =
    {
        wxString("D:\\Data_RIGAKU\\2025\\VM\\037-066\\mca_graf.png"),
        wxString("D:\\Data_RIGAKU\\2025\\VM\\037-066\\Gain.png"),
        wxString("D:\\Data_RIGAKU\\2025\\VM\\037-066\\Gain_compare.png"),
        wxString("D:\\Data_RIGAKU\\2025\\VM\\037-066\\mca_graf.png"),
        wxString("D:\\Data_RIGAKU\\2025\\VM\\037-066\\mca_graf.png")
    };

    filePath = DebugXRayImagePaths[imageIndex_];
#else
    wxFileDialog dlg
    (
        this,
        wxString::Format("Select X-Ray test image %zu", imageNumber),
        m_LastDirectory,
        wxEmptyString,
        "Images (*.png;*.jpg;*.jpeg)|*.png;*.jpg;*.jpeg",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST
    );

    if (dlg.ShowModal() != wxID_OK)
    {
        return;
    }

    filePath = dlg.GetPath();
#endif

    if (filePath.IsEmpty())
    {
        return;
    }

    m_LastDirectory = wxFileName(filePath).GetPath();
    m_XRayImagePaths[imageIndex_]->ChangeValue(filePath);
    m_XRayImagePaths[imageIndex_]->SetInsertionPointEnd();
    m_XRayImagePaths[imageIndex_]->SetToolTip(filePath);
    m_XRayImageCaptions[imageIndex_]->Enable();
    m_OpenXRayImageBtns[imageIndex_]->SetBitmap(make_toggle_bitmap(true));

    m_IsOpenXRayImageToggled[imageIndex_] = true;
}

auto cGenerateReportDialog::OnDataTypeChoice(wxCommandEvent& evt) -> void
{
    wxLogDebug("Pressed");
}

auto cGenerateReportDialog::UpdatePositionsSummary() -> void
{
	if (!m_PositionsSummaryText) return;

	double start{}, step{};
	const bool startOk = m_StartPositionTxtCtrl->GetValue().ToDouble(&start);
	const bool stepOk = m_StepTxtCtrl->GetValue().ToDouble(&step);

	if (!startOk || !stepOk || step == 0.0)
	{
		m_PositionsSummaryText->SetLabel("Enter the start position and a non-zero step.");
	}
	else
	{
		const auto end = start + (MeasurementImagesCount - 1) * step;
		m_PositionsSummaryText->SetLabel
		(
			wxString::Format("%d focus images from %.3f to %.3f mm", MeasurementImagesCount, start, end)
		);
	}
	m_PositionsSummaryText->GetParent()->Layout();
}

namespace
{
	auto OpenReportDialogConfig() -> std::unique_ptr<wxFileConfig>
	{
		// Next to MMCam.ini (the working directory), so it moves with the installation
		const auto path = wxFileName(wxGetCwd(), "GenerateReport.ini").GetFullPath();
		return std::make_unique<wxFileConfig>
			(
				wxEmptyString, wxEmptyString, path, wxEmptyString, wxCONFIG_USE_LOCAL_FILE
			);
	}

	struct RememberedField
	{
		const char* key;
		wxTextCtrl* control;
	};
}

auto cGenerateReportDialog::LoadRememberedValues() -> void
{
	wxLogNull noLog;
	auto config = OpenReportDialogConfig();

	const RememberedField fields[] =
	{
		{ "ReportName", m_ReportNameTxtCtrl.get() },
		{ "Author", m_AuthorTxtCtrl.get() },
		{ "Customer", m_CustomerTxtCtrl.get() },
		{ "SerialNumber", m_OpticsSerialNumberTxtCtrl.get() },
		{ "ProductNumber", m_OpticsProductNumberTxtCtrl.get() },
		{ "OpticsType", m_OpticsTypeTxtCtrl.get() },
		{ "StartPosition", m_StartPositionTxtCtrl.get() },
		{ "Step", m_StepTxtCtrl.get() },
		{ "FocusExposure", m_FocusExposureTxtCtrl.get() },
		{ "CircleExposure", m_CircleExposureTxtCtrl.get() },
	};

	for (const auto& field : fields)
	{
		wxString value{};
		if (config->Read(wxString("/Report/") + field.key, &value))
			field.control->ChangeValue(value);
	}

	for (std::size_t i = 0; i < XRayImageCount; ++i)
	{
		wxString value{};
		if (config->Read(wxString::Format("/Report/XRayCaption%zu", i + 1), &value))
			m_XRayImageCaptions[i]->ChangeValue(value);
	}

	wxString scheme{};
	if (config->Read("/Report/OpticsScheme", &scheme))
	{
		const auto index = m_OpticsSchemeChoice->FindString(scheme);
		if (index != wxNOT_FOUND) m_OpticsSchemeChoice->SetSelection(index);
	}

	config->Read("/Report/LastDirectory", &m_LastDirectory);
	if (!m_LastDirectory.IsEmpty() && !wxDirExists(m_LastDirectory)) m_LastDirectory.clear();
}

auto cGenerateReportDialog::SaveRememberedValues() const -> void
{
	wxLogNull noLog; // a read-only installation folder must not stop the report
	auto config = OpenReportDialogConfig();

	const RememberedField fields[] =
	{
		{ "ReportName", m_ReportNameTxtCtrl.get() },
		{ "Author", m_AuthorTxtCtrl.get() },
		{ "Customer", m_CustomerTxtCtrl.get() },
		{ "SerialNumber", m_OpticsSerialNumberTxtCtrl.get() },
		{ "ProductNumber", m_OpticsProductNumberTxtCtrl.get() },
		{ "OpticsType", m_OpticsTypeTxtCtrl.get() },
		{ "StartPosition", m_StartPositionTxtCtrl.get() },
		{ "Step", m_StepTxtCtrl.get() },
		{ "FocusExposure", m_FocusExposureTxtCtrl.get() },
		{ "CircleExposure", m_CircleExposureTxtCtrl.get() },
	};

	for (const auto& field : fields)
		config->Write(wxString("/Report/") + field.key, field.control->GetValue());

	for (std::size_t i = 0; i < XRayImageCount; ++i)
		config->Write(wxString::Format("/Report/XRayCaption%zu", i + 1), m_XRayImageCaptions[i]->GetValue());

	if (m_OpticsSchemeChoice->GetSelection() != wxNOT_FOUND)
		config->Write("/Report/OpticsScheme", m_OpticsSchemeChoice->GetStringSelection());

	if (!m_LastDirectory.IsEmpty())
		config->Write("/Report/LastDirectory", m_LastDirectory);

	config->Flush();
}

auto cGenerateReportDialog::OnExitButtonClicked(wxCommandEvent& evt) -> void
{
	const int buttonId = evt.GetId();
	if (buttonId != wxID_OK)
	{
		if (buttonId == wxID_CANCEL) EndModal(buttonId);
		else evt.Skip();
		return;
	}

	auto* notebook = GetBookCtrl();
	auto complain = [&](const wxString& message, int page, wxWindow* focus)
		{
			if (notebook && page >= 0 && page < static_cast<int>(notebook->GetPageCount()))
				notebook->SetSelection(page);
			wxMessageBox(message, "Generate Report", wxICON_WARNING | wxOK, this);
			if (focus) focus->SetFocus();
		};

	constexpr int detailsPage = 0, referencePage = 1, measurementPage = 2;

	// Report details
	if (m_ReportNameTxtCtrl->GetValue().Trim().Trim(false).IsEmpty())
	{
		complain("Please enter a report name.", detailsPage, m_ReportNameTxtCtrl.get());
		return;
	}

	if (m_OpticsSchemeChoice->GetSelection() == wxNOT_FOUND)
	{
		complain
		(
			"No optics scheme is available. Put the scheme pictures (*.png) in\n" + m_ReportGeneratorPath,
			detailsPage, m_OpticsSchemeChoice.get()
		);
		return;
	}

	double start{}, step{};
	if (!m_StartPositionTxtCtrl->GetValue().ToDouble(&start))
	{
		complain("Please enter the start position in mm.", detailsPage, m_StartPositionTxtCtrl.get());
		return;
	}
	if (!m_StepTxtCtrl->GetValue().ToDouble(&step) || step == 0.0)
	{
		complain("Please enter a non-zero step in mm.", detailsPage, m_StepTxtCtrl.get());
		return;
	}

	// We end the dialog ourselves, so the validators (e.g. minimum exposure) must be run explicitly
	if (notebook) notebook->SetSelection(detailsPage);
	if (!Validate() || !TransferDataFromWindow())
		return;

	// Images
	wxString missing{};
	int firstMissingPage = -1;
	auto require = [&](bool isSet, const wxString& name, int page)
		{
			if (isSet) return;
			missing << "- " << name << "\n";
			if (firstMissingPage < 0) firstMissingPage = page;
		};

	require(m_IsOriginalBlackImgToggled, "Original black image", referencePage);
	require(m_IsOriginalWhiteImageToggled, "Original white image", referencePage);
	require(m_IsCircleBlackImgToggled, "Circle black image", referencePage);
	require(m_IsOpenImagesForCalculationToggled, wxString::Format("%d images for calculation", MeasurementImagesCount), measurementPage);
	require(m_IsOpenCircleImagesForCalculationToggled, wxString::Format("%d circle images", MeasurementImagesCount), measurementPage);

	if (!missing.IsEmpty())
	{
		complain("Please select these images first:\n\n" + missing, firstMissingPage, nullptr);
		return;
	}

	SaveRememberedValues();
	EndModal(buttonId);
}


auto cGenerateReportDialog::CreateXRayImageControls(wxWindow* parent_, wxStaticBoxSizer* parentSizer_, std::size_t imageIndex_) -> void
{
    if (imageIndex_ >= XRayImageCount)
    {
        return;
    }

    const auto imageNumber = imageIndex_ + 1;

    auto staticBox = new wxStaticBox
    (
        parent_,
        wxID_ANY,
        wxString::Format("Image %zu", imageNumber)
    );

    const wxColour backgroundColour = wxColour(173, 172, 58);

    staticBox->SetBackgroundColour(backgroundColour);

    auto staticBoxSizer = new wxStaticBoxSizer(staticBox, wxVERTICAL);
    auto horizontalSizer = new wxBoxSizer(wxHORIZONTAL);

    m_XRayImagePaths[imageIndex_] = std::make_unique<wxTextCtrl>
        (
            parent_,
            XRayImagePathTextCtrlIds[imageIndex_],
            wxString::Format("X-Ray %zu Image Path...", imageNumber),
            wxDefaultPosition,
            wxDefaultSize,
            wxTE_LEFT | wxTE_READONLY
        );

    horizontalSizer->Add
    (
        m_XRayImagePaths[imageIndex_].get(),
        1,
        wxLEFT | wxRIGHT | wxEXPAND,
        2
    );

    auto bmp = wxMaterialDesignArtProvider::GetBitmap
    (
        wxART_TOGGLE_OFF,
        wxART_CLIENT_AWESOME_SOLID,
        wxSize(16, 16),
        wxColour(255, 0, 0)
    );

    m_OpenXRayImageBtns[imageIndex_] = std::make_unique<wxBitmapButton>
        (
            parent_,
            OpenXRayImageButtonIds[imageIndex_],
            bmp
        );

    m_OpenXRayImageBtns[imageIndex_]->SetToolTip("Add an image to the X-Ray Test section (click again to remove it)");
    m_OpenXRayImageBtns[imageIndex_]->Bind
    (
        wxEVT_BUTTON,
        &cGenerateReportDialog::OnOpenXRayImageBtn,
        this
    );

    horizontalSizer->Add
    (
        m_OpenXRayImageBtns[imageIndex_].get(),
        0,
        wxRIGHT,
        2
    );

    staticBoxSizer->Add(horizontalSizer, 0, wxEXPAND);

    m_XRayImageCaptions[imageIndex_] = std::make_unique<wxTextCtrl>
        (
            parent_,
            XRayImageCaptionTextCtrlIds[imageIndex_],
            imageIndex_ < m_InputParameters->xRayImagesDefaultCaption.GetCount()
                ? m_InputParameters->xRayImagesDefaultCaption[imageIndex_]
                : wxString::Format("X-Ray image %zu", imageNumber),
            wxDefaultPosition,
            wxDefaultSize,
            wxTE_LEFT
        );

    m_XRayImageCaptions[imageIndex_]->Disable();

    staticBoxSizer->AddSpacer(2);
    staticBoxSizer->Add
    (
        m_XRayImageCaptions[imageIndex_].get(),
        0,
        wxEXPAND
    );

    parentSizer_->Add
    (
        staticBoxSizer,
        0,
        wxEXPAND | wxLEFT | wxRIGHT,
        5
    );
}
