#include "cGenerateReportDialog.h"

#include "wx/fileconf.h"
#include "wx/statline.h"
#include "wx/imaglist.h"

wxIMPLEMENT_CLASS(cGenerateReportDialog, wxPropertySheetDialog);

namespace
{
	constexpr auto DialogTitle = "Generate Report";
	constexpr auto TiffFilter = "TIFF images (*.tif;*.tiff)|*.tif;*.tiff|All files (*.*)|*.*";

	const wxColour AccentColour(0, 120, 212);
	const wxColour DoneColour(16, 150, 72);
	const wxColour PendingColour(150, 150, 150);
	const wxColour WarningColour(214, 130, 0);

	auto DescribeImageType(const cv::Mat& image) -> wxString
	{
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
		return image.channels() == 1 ? depth + " greyscale" : wxString::Format("%s, %d channels", depth, image.channels());
	}

	// "optics_demagnification_1.png" -> "Demagnification 1"
	auto PrettySchemeName(const wxString& fileName) -> wxString
	{
		auto name = wxFileName(fileName).GetName();
		if (name.Lower().StartsWith("optics_")) name = name.Mid(7);
		name.Replace("_", " ");
		if (!name.IsEmpty()) name[0] = wxToupper(name[0]);
		return name;
	}

	auto MakeHintText(wxWindow* parent, const wxString& text) -> wxStaticText*
	{
		auto hint = new wxStaticText(parent, wxID_ANY, text);
		hint->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
		return hint;
	}

	auto MakeSectionBox(wxWindow* parent, const wxString& title) -> wxStaticBoxSizer*
	{
		auto box = new wxStaticBoxSizer(wxVERTICAL, parent, title);
		auto font = box->GetStaticBox()->GetFont();
		font.MakeBold();
		box->GetStaticBox()->SetFont(font);
		return box;
	}

	auto OpenReportDialogConfig() -> std::unique_ptr<wxFileConfig>
	{
		// Next to MMCam.ini (the working directory), so it moves with the installation
		const auto path = wxFileName(wxGetCwd(), "GenerateReport.ini").GetFullPath();
		return std::make_unique<wxFileConfig>(wxEmptyString, wxEmptyString, path, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
	}
}

cGenerateReportDialog::cGenerateReportDialog
(
	wxWindow* parent,
	GenerateReportVariables::InputParameters inputParameters
)
	: m_InputParameters(std::move(inputParameters))
{
	Create(parent, wxID_ANY, DialogTitle, wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);

	CreateButtons(wxOK | wxCANCEL);
	Bind(wxEVT_BUTTON, &cGenerateReportDialog::OnExitButtonClicked, this);

	// Images slots
	m_FocusBlack.name = "Black (dark) image";
	m_FocusBlack.dialogTitle = "Select the black (dark) image of the focus series";
	m_FocusBlack.debugPath = "D:\\Data_RIGAKU\\2025\\VM\\Data\\tmavy.tif";

	m_FocusWhite.name = "White (flat) image";
	m_FocusWhite.dialogTitle = "Select the white (flat) image of the focus series";
	m_FocusWhite.debugPath = "D:\\Data_RIGAKU\\2025\\VM\\Data\\svetly.tif";

	m_CircleBlack.name = "Black (dark) image";
	m_CircleBlack.dialogTitle = "Select the black (dark) image of the circle series";
	m_CircleBlack.debugPath = "D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\tmavy.tif";

	m_FocusSeries.name = "Focus series";
	m_FocusSeries.dialogTitle = "Select the focus series images";
	m_FocusSeries.showPositions = true;

	m_CircleSeries.name = "Circle series";
	m_CircleSeries.dialogTitle = "Select the circle series images";

#ifdef _DEBUG
	for (const auto* name :
		{
			"img_01_11H_15M_09S_8000us_1A_11_280_2A_0_000.tif", "img_02_11H_15M_09S_8000us_1A_11_305_2A_0_000.tif",
			"img_03_11H_15M_09S_8000us_1A_11_330_2A_0_000.tif", "img_04_11H_15M_09S_8000us_1A_11_355_2A_0_000.tif",
			"img_05_11H_15M_09S_8000us_1A_11_380_2A_0_000.tif", "img_06_11H_15M_09S_8000us_1A_11_405_2A_0_000.tif",
			"img_07_11H_15M_09S_8000us_1A_11_430_2A_0_000.tif", "img_08_11H_15M_09S_8000us_1A_11_455_2A_0_000.tif",
			"img_09_11H_15M_09S_8000us_1A_11_480_2A_0_000.tif", "img_10_11H_15M_09S_8000us_1A_11_505_2A_0_000.tif",
			"img_11_11H_15M_09S_8000us_1A_11_530_2A_0_000.tif", "img_12_11H_15M_09S_8000us_1A_11_555_2A_0_000.tif",
			"img_13_11H_15M_09S_8000us_1A_11_580_2A_0_000.tif"
		})
		m_FocusSeries.debugPaths.Add(wxString("D:\\Data_RIGAKU\\2025\\VM\\Data\\") + name);

	for (const auto* name :
		{
			"img_01_09H_48M_52S_150000us_1A_8_910_2A_0_000.tif", "img_02_09H_48M_52S_150000us_1A_9_410_2A_0_000.tif",
			"img_03_09H_48M_52S_150000us_1A_9_910_2A_0_000.tif", "img_04_09H_48M_52S_150000us_1A_10_410_2A_0_000.tif",
			"img_05_09H_48M_52S_150000us_1A_10_910_2A_0_000.tif", "img_06_09H_48M_52S_150000us_1A_11_410_2A_0_000.tif",
			"img_07_09H_48M_52S_150000us_1A_11_910_2A_0_000.tif", "img_08_09H_48M_52S_150000us_1A_12_410_2A_0_000.tif",
			"img_09_09H_48M_52S_150000us_1A_12_910_2A_0_000.tif", "img_10_09H_48M_52S_150000us_1A_13_410_2A_0_000.tif",
			"img_11_09H_48M_52S_150000us_1A_13_910_2A_0_000.tif", "img_12_09H_48M_52S_150000us_1A_14_410_2A_0_000.tif",
			"img_13_09H_48M_52S_150000us_1A_14_910_2A_0_000.tif"
		})
		m_CircleSeries.debugPaths.Add(wxString("D:\\Data_RIGAKU\\2025\\VM\\kruhy\\kruhy\\") + name);
#endif // _DEBUG

	// Tab images
	auto notebook = GetBookCtrl();
	{
		const auto size = FromDIP(wxSize(16, 16));
		auto imageList = new wxImageList(size.GetWidth(), size.GetHeight(), true);
		m_ImgDetails = imageList->Add(Icon(wxART_DESCRIPTION, AccentColour));
		m_ImgReference = imageList->Add(Icon(wxART_FLIP_TO_BACK, AccentColour));
		m_ImgMeasurement = imageList->Add(Icon(wxART_PHOTO_LIBRARY, AccentColour));
		m_ImgXRay = imageList->Add(Icon(wxART_SCIENCE, AccentColour));
		m_ImgComplete = imageList->Add(Icon(wxART_CHECK_CIRCLE, DoneColour));
		notebook->AssignImageList(imageList);
	}

	notebook->AddPage(CreateDetailsPage(notebook), "Details", true, m_ImgDetails);
	notebook->AddPage(CreateReferencePage(notebook), "Reference images", false, m_ImgReference);
	notebook->AddPage(CreateMeasurementPage(notebook), "Measurement images", false, m_ImgMeasurement);
	notebook->AddPage(CreateXRayPage(notebook), "X-Ray test (optional)", false, m_ImgXRay);

	CreateStatusBar();

	if (auto* button = wxDynamicCast(FindWindow(wxID_OK), wxButton))
	{
		button->SetLabel("&Generate...");
		button->SetToolTip("Check the inputs, then choose where to save the PDF report");
	}

	LoadRememberedValues();

	m_StartPositionTxtCtrl->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) { UpdatePositionsSummary(); e.Skip(); });
	m_StepTxtCtrl->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) { UpdatePositionsSummary(); e.Skip(); });
	m_OpticsSchemeChoice->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { UpdateOpticsSchemePreview(); });

	UpdatePositionsSummary();
	UpdateOpticsSchemePreview();
	for (auto* slot : { &m_FocusBlack, &m_FocusWhite, &m_CircleBlack }) UpdateImageSlot(*slot);
	for (auto* slot : { &m_FocusSeries, &m_CircleSeries }) UpdateSeriesSlot(*slot);
	for (auto& slot : m_XRay) slot.clear->Disable(), slot.caption->Disable();
	UpdateImageSizeText();
	UpdateStatus();

	LayoutDialog();
	SetMinSize(GetSize());
	CentreOnParent();
}

auto cGenerateReportDialog::Icon(const wxString& id, const wxColour& colour, int size) const -> wxBitmap
{
	return wxMaterialDesignArtProvider::GetBitmap(id, wxART_CLIENT_MATERIAL_ROUND, FromDIP(wxSize(size, size)), colour);
}

/* ------------------------------------------------------------------ Pages */

auto cGenerateReportDialog::AddField(wxWindow* parent, wxSizer* grid, const wxString& label, wxWindow* control, const wxString& unit) -> void
{
	grid->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL | wxALIGN_RIGHT);

	if (unit.IsEmpty())
	{
		grid->Add(control, 1, wxEXPAND);
		return;
	}

	auto row = new wxBoxSizer(wxHORIZONTAL);
	row->Add(control, 1, wxALIGN_CENTER_VERTICAL);
	auto unitText = new wxStaticText(parent, wxID_ANY, unit);
	unitText->SetMinSize(FromDIP(wxSize(28, -1)));
	row->Add(unitText, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
	grid->Add(row, 1, wxEXPAND);
}

auto cGenerateReportDialog::CreateHint(wxWindow* parent, const wxString& text) -> wxSizer*
{
	auto row = new wxBoxSizer(wxHORIZONTAL);
	row->Add(new wxStaticBitmap(parent, wxID_ANY, Icon(wxART_INFO, AccentColour)), 0, wxRIGHT | wxALIGN_TOP, FromDIP(8));
	row->Add(MakeHintText(parent, text), 1, wxALIGN_CENTER_VERTICAL);
	return row;
}

auto cGenerateReportDialog::CreateDetailsPage(wxWindow* parent) -> wxPanel*
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto top = new wxBoxSizer(wxVERTICAL);
	const auto gap = FromDIP(8);
	const auto fieldWidth = FromDIP(wxSize(220, -1));

	auto makeGrid = []()
		{
			auto grid = new wxFlexGridSizer(2, wxSize(12, 8));
			grid->AddGrowableCol(1, 1);
			return grid;
		};
	auto makeText = [&](const wxString& value, const wxString& tooltip)
		{
			auto text = new wxTextCtrl(panel, wxID_ANY, value, wxDefaultPosition, fieldWidth);
			text->SetToolTip(tooltip);
			return text;
		};

	// Report
	{
		auto box = MakeSectionBox(panel, "Report");
		auto grid = makeGrid();
		m_ReportNameTxtCtrl = makeText("TEST REPORT", "Title on the first page of the report");
		m_AuthorTxtCtrl = makeText("Veronika Marsikova", "Who made the measurement");
		m_CustomerTxtCtrl = makeText("BRU", "Customer the optic is for");
		AddField(panel, grid, "Report name:", m_ReportNameTxtCtrl);
		AddField(panel, grid, "Author:", m_AuthorTxtCtrl);
		AddField(panel, grid, "Customer:", m_CustomerTxtCtrl);
		box->Add(grid, 0, wxEXPAND | wxALL, gap);
		top->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap);
	}

	// Optics, with a preview of the scheme
	{
		auto box = MakeSectionBox(panel, "Optics");
		auto row = new wxBoxSizer(wxHORIZONTAL);
		auto grid = makeGrid();

		m_OpticsProductNumberTxtCtrl = makeText("037-066", "Product number of the optic");
		m_OpticsSerialNumberTxtCtrl = makeText("037", "Serial number of the optic");
		m_OpticsTypeTxtCtrl = makeText("C0-06-19", "Optics type");

		{
			wxDir dir(m_ReportGeneratorPath);
			wxString fileName{};
			bool more = dir.IsOpened() && dir.GetFirst(&fileName, "*.png", wxDIR_FILES);
			while (more)
			{
				if (!fileName.IsSameAs("logo.png", false)) m_OpticsSchemeFiles.Add(fileName);
				more = dir.GetNext(&fileName);
			}
			m_OpticsSchemeFiles.Sort();
		}
		wxArrayString schemeNames{};
		for (const auto& file : m_OpticsSchemeFiles) schemeNames.Add(PrettySchemeName(file));

		m_OpticsSchemeChoice = new wxChoice(panel, wxID_ANY, wxDefaultPosition, fieldWidth, schemeNames);
		m_OpticsSchemeChoice->SetToolTip("Picture of the optics set-up shown in the report");
		if (!schemeNames.IsEmpty()) m_OpticsSchemeChoice->SetSelection(0);

		AddField(panel, grid, "Product number:", m_OpticsProductNumberTxtCtrl);
		AddField(panel, grid, "Serial number:", m_OpticsSerialNumberTxtCtrl);
		AddField(panel, grid, "Optics type:", m_OpticsTypeTxtCtrl);
		AddField(panel, grid, "Optics scheme:", m_OpticsSchemeChoice);

		row->Add(grid, 1, wxALIGN_CENTER_VERTICAL);

		m_OpticsSchemePreview = new wxStaticBitmap(panel, wxID_ANY, wxNullBitmap, wxDefaultPosition, FromDIP(wxSize(200, 110)));
		row->Add(m_OpticsSchemePreview, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, FromDIP(16));

		box->Add(row, 0, wxEXPAND | wxALL, gap);
		top->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap);
	}

	// Scan
	{
		auto box = MakeSectionBox(panel, "Scan");
		auto grid = new wxFlexGridSizer(4, wxSize(12, 8));
		grid->AddGrowableCol(1, 1);
		grid->AddGrowableCol(3, 1);

		auto makeNumber = [&](const wxString& value, const wxValidator& validator, const wxString& tooltip)
			{
				auto text = new wxTextCtrl(panel, wxID_ANY, value, wxDefaultPosition, FromDIP(wxSize(90, -1)), wxTE_RIGHT, validator);
				text->SetToolTip(tooltip);
				return text;
			};

		wxFloatingPointValidator<double> startValidator(3, nullptr);
		wxFloatingPointValidator<double> stepValidator(3, nullptr);
		wxIntegerValidator<unsigned int> exposureValidator(nullptr);
		exposureValidator.SetMin(1);

		m_StartPositionTxtCtrl = makeNumber("22.500", startValidator, "Position of the first focus image");
		m_StepTxtCtrl = makeNumber("0.025", stepValidator, "Distance between two focus images");
		m_FocusExposureTxtCtrl = makeNumber("8", exposureValidator, "Exposure of the focus images");
		m_CircleExposureTxtCtrl = makeNumber("150", exposureValidator, "Exposure of the circle images");

		AddField(panel, grid, "Start position:", m_StartPositionTxtCtrl, "mm");
		AddField(panel, grid, "Focus exposure:", m_FocusExposureTxtCtrl, "ms");
		AddField(panel, grid, "Step:", m_StepTxtCtrl, "mm");
		AddField(panel, grid, "Circle exposure:", m_CircleExposureTxtCtrl, "ms");

		box->Add(grid, 0, wxEXPAND | wxALL, gap);

		auto summaryRow = new wxBoxSizer(wxHORIZONTAL);
		summaryRow->Add(new wxStaticBitmap(panel, wxID_ANY, Icon(wxART_INFO, AccentColour)), 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
		m_PositionsSummaryText = MakeHintText(panel, wxEmptyString);
		summaryRow->Add(m_PositionsSummaryText, 1, wxALIGN_CENTER_VERTICAL);
		box->Add(summaryRow, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

		top->Add(box, 0, wxEXPAND | wxALL, gap);
	}

	panel->SetSizerAndFit(top);
	return panel;
}

auto cGenerateReportDialog::CreateImageRow(wxWindow* parent, wxFlexGridSizer* grid, ImageSlot& slot) -> void
{
	slot.status = new wxStaticBitmap(parent, wxID_ANY, Icon(wxART_RADIO_BUTTON_UNCHECKED, PendingColour));
	slot.pathCtrl = new wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(320, -1)), wxTE_READONLY);
	slot.pathCtrl->SetHint("Not selected");

	slot.browse = new wxButton(parent, wxID_ANY, "Browse...");
	slot.browse->SetBitmap(Icon(wxART_FOLDER_OPEN, AccentColour));
	slot.browse->SetToolTip(slot.dialogTitle);
	slot.browse->Bind(wxEVT_BUTTON, [this, &slot](wxCommandEvent&) { PickImage(slot); });

	slot.clear = new wxBitmapButton(parent, wxID_ANY, Icon(wxART_CLOSE, PendingColour));
	slot.clear->SetToolTip("Clear");
	slot.clear->Bind(wxEVT_BUTTON, [this, &slot](wxCommandEvent&) { ClearImage(slot); });

	grid->Add(slot.status, 0, wxALIGN_CENTER_VERTICAL);
	grid->Add(new wxStaticText(parent, wxID_ANY, slot.name), 0, wxALIGN_CENTER_VERTICAL);
	grid->Add(slot.pathCtrl, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);
	grid->Add(slot.browse, 0, wxALIGN_CENTER_VERTICAL);
	grid->Add(slot.clear, 0, wxALIGN_CENTER_VERTICAL);
}

auto cGenerateReportDialog::CreateReferencePage(wxWindow* parent) -> wxPanel*
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto top = new wxBoxSizer(wxVERTICAL);
	const auto gap = FromDIP(8);

	top->Add
	(
		CreateHint
		(
			panel,
			"16-bit greyscale TIFF images, the same size as the measurement images.\n"
			"The focus series is corrected with its black and white images, the circle series with its black image."
		),
		0, wxEXPAND | wxALL, gap
	);

	auto makeGrid = [this]()
		{
			auto grid = new wxFlexGridSizer(5, FromDIP(wxSize(8, 8)));
			grid->AddGrowableCol(2, 1);
			return grid;
		};

	{
		auto box = MakeSectionBox(panel, "Focus series");
		auto grid = makeGrid();
		CreateImageRow(panel, grid, m_FocusBlack);
		CreateImageRow(panel, grid, m_FocusWhite);
		box->Add(grid, 0, wxEXPAND | wxALL, gap);
		top->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);
	}

	{
		auto box = MakeSectionBox(panel, "Circle series");
		auto grid = makeGrid();
		CreateImageRow(panel, grid, m_CircleBlack);
		box->Add(grid, 0, wxEXPAND | wxALL, gap);
		top->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);
	}

	m_ImageSizeText = MakeHintText(panel, wxEmptyString);
	top->Add(m_ImageSizeText, 0, wxLEFT | wxRIGHT, gap + FromDIP(4));

	panel->SetSizerAndFit(top);
	return panel;
}

auto cGenerateReportDialog::CreateSeriesColumn(wxWindow* parent, SeriesSlot& slot) -> wxSizer*
{
	auto box = MakeSectionBox(parent, wxString::Format("%s (%d images)", slot.name, MeasurementImagesCount));
	const auto gap = FromDIP(8);

	auto header = new wxBoxSizer(wxHORIZONTAL);
	slot.status = new wxStaticBitmap(parent, wxID_ANY, Icon(wxART_RADIO_BUTTON_UNCHECKED, PendingColour));
	slot.summary = new wxStaticText(parent, wxID_ANY, "Not selected");

	slot.browse = new wxButton(parent, wxID_ANY, "Browse...");
	slot.browse->SetBitmap(Icon(wxART_FOLDER_OPEN, AccentColour));
	slot.browse->SetToolTip(wxString::Format("%s: select all %d at once", slot.dialogTitle, MeasurementImagesCount));
	slot.browse->Bind(wxEVT_BUTTON, [this, &slot](wxCommandEvent&) { PickSeries(slot); });

	slot.clear = new wxBitmapButton(parent, wxID_ANY, Icon(wxART_CLOSE, PendingColour));
	slot.clear->SetToolTip("Clear");
	slot.clear->Bind(wxEVT_BUTTON, [this, &slot](wxCommandEvent&) { ClearSeries(slot); });

	header->Add(slot.status, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
	header->Add(slot.summary, 1, wxALIGN_CENTER_VERTICAL);
	header->Add(slot.browse, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, gap);
	header->Add(slot.clear, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, FromDIP(4));
	box->Add(header, 0, wxEXPAND | wxALL, gap);

	slot.list = new wxListCtrl
	(
		parent, wxID_ANY, wxDefaultPosition, FromDIP(wxSize(330, 260)),
		wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES
	);
	slot.list->InsertColumn(0, "#", wxLIST_FORMAT_RIGHT, FromDIP(30));
	if (slot.showPositions)
	{
		slot.list->InsertColumn(1, "Position [mm]", wxLIST_FORMAT_RIGHT, FromDIP(90));
		slot.list->InsertColumn(2, "File", wxLIST_FORMAT_LEFT, FromDIP(190));
	}
	else
	{
		slot.list->InsertColumn(1, "File", wxLIST_FORMAT_LEFT, FromDIP(280));
	}
	box->Add(slot.list, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

	return box;
}

auto cGenerateReportDialog::CreateMeasurementPage(wxWindow* parent) -> wxPanel*
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto top = new wxBoxSizer(wxVERTICAL);
	const auto gap = FromDIP(8);

	top->Add
	(
		CreateHint
		(
			panel,
			wxString::Format
			(
				"Select all %d images of a series at once (click the first file, then Shift+click the last).\n"
				"They are sorted by file name; check that the order below matches the positions.",
				MeasurementImagesCount
			)
		),
		0, wxEXPAND | wxALL, gap
	);

	auto columns = new wxBoxSizer(wxHORIZONTAL);
	columns->Add(CreateSeriesColumn(panel, m_FocusSeries), 1, wxEXPAND | wxRIGHT, gap / 2);
	columns->Add(CreateSeriesColumn(panel, m_CircleSeries), 1, wxEXPAND | wxLEFT, gap / 2);
	top->Add(columns, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

	panel->SetSizerAndFit(top);
	return panel;
}

auto cGenerateReportDialog::CreateXRayPage(wxWindow* parent) -> wxPanel*
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto top = new wxBoxSizer(wxVERTICAL);
	const auto gap = FromDIP(8);

	top->Add
	(
		CreateHint(panel, "Optional pictures (PNG or JPEG) added at the end of the report, in an \"X-Ray Test\" section, with their captions."),
		0, wxEXPAND | wxALL, gap
	);

	auto box = MakeSectionBox(panel, "Pictures");
	auto grid = new wxFlexGridSizer(5, FromDIP(wxSize(8, 8)));
	grid->AddGrowableCol(1, 1);
	grid->AddGrowableCol(4, 1);

	for (auto* heading : { "", "Picture", "", "", "Caption" })
	{
		auto text = new wxStaticText(panel, wxID_ANY, heading);
		text->SetForegroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT));
		grid->Add(text, 0, wxALIGN_BOTTOM);
	}

	for (std::size_t i = 0; i < XRayImageCount; ++i)
	{
		auto& slot = m_XRay[i];

		slot.pathCtrl = new wxTextCtrl(panel, wxID_ANY, wxEmptyString, wxDefaultPosition, FromDIP(wxSize(220, -1)), wxTE_READONLY);
		slot.pathCtrl->SetHint("No picture");

		slot.browse = new wxButton(panel, wxID_ANY, "Browse...");
		slot.browse->SetBitmap(Icon(wxART_FOLDER_OPEN, AccentColour));
		slot.browse->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { PickXRayImage(m_XRay[i], i); });

		slot.clear = new wxBitmapButton(panel, wxID_ANY, Icon(wxART_CLOSE, PendingColour));
		slot.clear->SetToolTip("Remove this picture");
		slot.clear->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { ClearXRayImage(m_XRay[i]); });

		const auto defaultCaption = i < m_InputParameters.xRayImagesDefaultCaption.GetCount()
			? m_InputParameters.xRayImagesDefaultCaption[i]
			: wxString::Format("X-Ray image %zu", i + 1);
		slot.caption = new wxTextCtrl(panel, wxID_ANY, defaultCaption, wxDefaultPosition, FromDIP(wxSize(220, -1)));

		grid->Add(new wxStaticText(panel, wxID_ANY, wxString::Format("%zu.", i + 1)), 0, wxALIGN_CENTER_VERTICAL | wxALIGN_RIGHT);
		grid->Add(slot.pathCtrl, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);
		grid->Add(slot.browse, 0, wxALIGN_CENTER_VERTICAL);
		grid->Add(slot.clear, 0, wxALIGN_CENTER_VERTICAL);
		grid->Add(slot.caption, 1, wxEXPAND | wxALIGN_CENTER_VERTICAL);
	}

	box->Add(grid, 0, wxEXPAND | wxALL, gap);
	top->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

	panel->SetSizerAndFit(top);
	return panel;
}

auto cGenerateReportDialog::CreateStatusBar() -> void
{
	// Between the tabs and the buttons: what is still missing, or that all is ready
	auto row = new wxBoxSizer(wxHORIZONTAL);
	m_StatusIcon = new wxStaticBitmap(this, wxID_ANY, Icon(wxART_ERROR_OUTLINE, WarningColour));
	m_StatusText = new wxStaticText(this, wxID_ANY, wxEmptyString);
	row->Add(m_StatusIcon, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
	row->Add(m_StatusText, 1, wxALIGN_CENTER_VERTICAL);

	auto inner = GetInnerSizer();
	const auto index = inner->GetItemCount() > 0 ? inner->GetItemCount() - 1 : 0; // before the buttons
	inner->Insert(index, row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(10));
}

/* ---------------------------------------------------------------- Getters */

auto cGenerateReportDialog::GetOpticsSchemePath() const -> wxString
{
	const auto selection = m_OpticsSchemeChoice->GetSelection();
	if (selection == wxNOT_FOUND || selection >= static_cast<int>(m_OpticsSchemeFiles.GetCount())) return {};
	return wxFileName(m_ReportGeneratorPath, m_OpticsSchemeFiles[selection]).GetFullPath();
}

auto cGenerateReportDialog::GetReportParameters() const -> GenerateReportVariables::ReportParameters
{
	GenerateReportVariables::ReportParameters parameters{};

	parameters.serialNumber = m_OpticsSerialNumberTxtCtrl->GetValue().Strip(wxString::both);
	parameters.opticsProductNumber = m_OpticsProductNumberTxtCtrl->GetValue().Strip(wxString::both);
	parameters.opticsType = m_OpticsTypeTxtCtrl->GetValue().Strip(wxString::both);
	parameters.author = m_AuthorTxtCtrl->GetValue().Strip(wxString::both);
	parameters.customer = m_CustomerTxtCtrl->GetValue().Strip(wxString::both);
	parameters.reportName = m_ReportNameTxtCtrl->GetValue().Strip(wxString::both);
	parameters.xRayImagesCaption = GetXRayImagesCaptions();

	m_StartPositionTxtCtrl->GetValue().ToDouble(&parameters.start);
	m_StepTxtCtrl->GetValue().ToDouble(&parameters.step);

	long value{};
	if (m_FocusExposureTxtCtrl->GetValue().ToLong(&value)) parameters.focusExposure = static_cast<int>(value);
	if (m_CircleExposureTxtCtrl->GetValue().ToLong(&value)) parameters.circleExposure = static_cast<int>(value);

	return parameters;
}

auto cGenerateReportDialog::GetXRayImagesPaths() const -> wxArrayString
{
	wxArrayString paths{};
	for (const auto& slot : m_XRay)
		if (!slot.path.IsEmpty()) paths.Add(slot.path);
	return paths;
}

auto cGenerateReportDialog::GetXRayImagesCaptions() const -> wxArrayString
{
	wxArrayString captions{};
	for (const auto& slot : m_XRay)
		if (!slot.path.IsEmpty()) captions.Add(slot.caption->GetValue());
	return captions;
}

/* --------------------------------------------------------------- Pickers */

auto cGenerateReportDialog::GetExpectedImageSize() const -> wxSize
{
	return m_ImageSize;
}

auto cGenerateReportDialog::ResetImageSizeIfEmpty() -> void
{
	// Once nothing is selected any more, images of another size may be chosen
	if (!m_FocusBlack.IsSet() && !m_FocusWhite.IsSet() && !m_CircleBlack.IsSet() && !m_FocusSeries.IsSet() && !m_CircleSeries.IsSet())
		m_ImageSize = wxSize();
	UpdateImageSizeText();
}

auto cGenerateReportDialog::PickImage(ImageSlot& slot) -> void
{
	wxString path{};
#ifdef _DEBUG
	path = slot.debugPath;
#else
	wxFileDialog dlg(this, slot.dialogTitle, m_LastDirectory, wxEmptyString, TiffFilter, wxFD_OPEN | wxFD_FILE_MUST_EXIST);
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
		wxMessageBox("The image could not be read:\n" + path + "\n\nPlease select a TIFF image saved by MMCam.", DialogTitle, wxICON_ERROR | wxOK, this);
		return;
	}

	if (image.type() != CV_16UC1)
	{
		wxMessageBox("The image is " + DescribeImageType(image) + ", but the report needs 16-bit greyscale images:\n" + path, DialogTitle, wxICON_ERROR | wxOK, this);
		return;
	}

	// Replacing the only selected image may change the size
	const auto replacingOnlyImage = slot.IsSet() &&
		static_cast<int>(m_FocusBlack.IsSet()) + m_FocusWhite.IsSet() + m_CircleBlack.IsSet() + m_FocusSeries.IsSet() + m_CircleSeries.IsSet() == 1;
	const auto expected = replacingOnlyImage ? wxSize() : GetExpectedImageSize();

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
			DialogTitle, wxICON_ERROR | wxOK, this
		);
		return;
	}

	m_ImageSize = wxSize(image.cols, image.rows);
	slot.path = path;
	UpdateImageSlot(slot);
	UpdateImageSizeText();
	UpdateStatus();
}

auto cGenerateReportDialog::ClearImage(ImageSlot& slot) -> void
{
	slot.path.clear();
	UpdateImageSlot(slot);
	ResetImageSizeIfEmpty();
	UpdateStatus();
}

auto cGenerateReportDialog::PickSeries(SeriesSlot& slot) -> void
{
	wxArrayString filePaths{};
#ifdef _DEBUG
	filePaths = slot.debugPaths;
#else
	wxFileDialog dlg
	(
		this,
		wxString::Format("%s (select all %d)", slot.dialogTitle, MeasurementImagesCount),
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
			DialogTitle, wxICON_WARNING | wxOK, this
		);
	}
#endif // _DEBUG

	if (filePaths.IsEmpty()) return;

	// The order of the files is the order of the positions (start + i * step).
	// A multiple selection comes back in click order, so sort it by file name.
	ReportUtils::SortNaturally(filePaths);
	m_LastDirectory = wxFileName(filePaths[0]).GetPath();

	// Check every image now, rather than after the user has waited for the report
	const auto onlyThisSet = slot.IsSet() &&
		static_cast<int>(m_FocusBlack.IsSet()) + m_FocusWhite.IsSet() + m_CircleBlack.IsSet() + m_FocusSeries.IsSet() + m_CircleSeries.IsSet() == 1;
	auto expected = onlyThisSet ? wxSize() : GetExpectedImageSize();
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
		wxMessageBox("These images cannot be used for the report:\n\n" + problems, DialogTitle, wxICON_ERROR | wxOK, this);
		return;
	}

	m_ImageSize = expected;
	slot.paths = filePaths;
	UpdateSeriesSlot(slot);
	UpdateImageSizeText();
	UpdateStatus();
}

auto cGenerateReportDialog::ClearSeries(SeriesSlot& slot) -> void
{
	slot.paths.Clear();
	UpdateSeriesSlot(slot);
	ResetImageSizeIfEmpty();
	UpdateStatus();
}

auto cGenerateReportDialog::PickXRayImage(XRaySlot& slot, std::size_t index) -> void
{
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
	filePath = DebugXRayImagePaths[index];
#else
	wxFileDialog dlg
	(
		this,
		wxString::Format("Select X-Ray test picture %zu", index + 1),
		m_LastDirectory,
		wxEmptyString,
		"Pictures (*.png;*.jpg;*.jpeg)|*.png;*.jpg;*.jpeg",
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);
	if (dlg.ShowModal() != wxID_OK) return;
	filePath = dlg.GetPath();
#endif // _DEBUG

	if (filePath.IsEmpty()) return;

	m_LastDirectory = wxFileName(filePath).GetPath();
	slot.path = filePath;
	slot.pathCtrl->ChangeValue(wxFileName(filePath).GetFullName());
	slot.pathCtrl->SetToolTip(filePath);
	slot.clear->Enable();
	slot.caption->Enable();
	UpdateStatus();
}

auto cGenerateReportDialog::ClearXRayImage(XRaySlot& slot) -> void
{
	slot.path.clear();
	slot.pathCtrl->ChangeValue(wxEmptyString);
	slot.pathCtrl->UnsetToolTip();
	slot.clear->Disable();
	slot.caption->Disable();
	UpdateStatus();
}

/* ------------------------------------------------------------ Displaying */

auto cGenerateReportDialog::UpdateImageSlot(ImageSlot& slot) -> void
{
	const auto isSet = slot.IsSet();
	slot.status->SetBitmap(isSet ? Icon(wxART_CHECK_CIRCLE, DoneColour) : Icon(wxART_RADIO_BUTTON_UNCHECKED, PendingColour));
	slot.pathCtrl->ChangeValue(isSet ? wxFileName(slot.path).GetFullName() : wxString());
	if (isSet) slot.pathCtrl->SetToolTip(slot.path); else slot.pathCtrl->UnsetToolTip();
	slot.browse->SetLabel(isSet ? "Change..." : "Browse...");
	slot.clear->Enable(isSet);
	slot.status->GetParent()->Layout();
}

auto cGenerateReportDialog::UpdateSeriesSlot(SeriesSlot& slot) -> void
{
	const auto isSet = slot.IsSet();
	slot.status->SetBitmap(isSet ? Icon(wxART_CHECK_CIRCLE, DoneColour) : Icon(wxART_RADIO_BUTTON_UNCHECKED, PendingColour));
	slot.summary->SetLabel(isSet ? wxString::Format("%zu images selected", slot.paths.GetCount()) : wxString("Not selected"));
	slot.browse->SetLabel(isSet ? "Change..." : "Browse...");
	slot.clear->Enable(isSet);
	UpdateSeriesList(slot);
	slot.status->GetParent()->Layout();
}

auto cGenerateReportDialog::UpdateSeriesList(SeriesSlot& slot) -> void
{
	if (!slot.list) return;

	double start{}, step{};
	const bool positionsKnown = m_StartPositionTxtCtrl && m_StepTxtCtrl
		&& m_StartPositionTxtCtrl->GetValue().ToDouble(&start) && m_StepTxtCtrl->GetValue().ToDouble(&step);

	slot.list->Freeze();
	slot.list->DeleteAllItems();
	for (size_t i = 0; i < slot.paths.GetCount(); ++i)
	{
		const auto row = slot.list->InsertItem(static_cast<long>(i), wxString::Format("%zu", i + 1));
		int column = 1;
		if (slot.showPositions)
			slot.list->SetItem(row, column++, positionsKnown ? wxString::Format("%.3f", start + i * step) : wxString("?"));
		slot.list->SetItem(row, column, wxFileName(slot.paths[i]).GetFullName());
	}
	slot.list->Thaw();
}

auto cGenerateReportDialog::UpdatePositionsSummary() -> void
{
	if (!m_PositionsSummaryText) return;

	double start{}, step{};
	const bool startOk = m_StartPositionTxtCtrl->GetValue().ToDouble(&start);
	const bool stepOk = m_StepTxtCtrl->GetValue().ToDouble(&step);

	if (!startOk || !stepOk || step == 0.0)
		m_PositionsSummaryText->SetLabel("Enter the start position and a non-zero step.");
	else
		m_PositionsSummaryText->SetLabel
		(
			wxString::Format
			(
				"%d focus images from %.3f mm to %.3f mm",
				MeasurementImagesCount, start, start + (MeasurementImagesCount - 1) * step
			)
		);

	m_PositionsSummaryText->GetParent()->Layout();
	UpdateSeriesList(m_FocusSeries);
}

auto cGenerateReportDialog::UpdateOpticsSchemePreview() -> void
{
	if (!m_OpticsSchemePreview) return;

	const auto boxSize = FromDIP(wxSize(200, 110));
	wxBitmap preview{};
	const auto path = GetOpticsSchemePath();

	wxImage image{};
	if (!path.IsEmpty() && wxFileExists(path))
	{
		wxLogNull noLog;
		image.LoadFile(path, wxBITMAP_TYPE_PNG);
	}

	if (image.IsOk() && image.GetWidth() > 0 && image.GetHeight() > 0)
	{
		const auto scale = std::min(static_cast<double>(boxSize.GetWidth()) / image.GetWidth(), static_cast<double>(boxSize.GetHeight()) / image.GetHeight());
		const auto width = std::max(1, static_cast<int>(image.GetWidth() * scale));
		const auto height = std::max(1, static_cast<int>(image.GetHeight() * scale));
		preview = wxBitmap(image.Scale(width, height, wxIMAGE_QUALITY_HIGH));
		m_OpticsSchemePreview->SetToolTip(m_OpticsSchemeChoice->GetStringSelection());
	}

	m_OpticsSchemePreview->SetBitmap(preview);
	m_OpticsSchemePreview->GetParent()->Layout();
}

auto cGenerateReportDialog::UpdateImageSizeText() -> void
{
	if (!m_ImageSizeText) return;

	m_ImageSizeText->SetLabel
	(
		m_ImageSize == wxSize()
			? wxString("All images must have the same size; the first image chosen sets it.")
			: wxString::Format("Image size: %d x %d px", m_ImageSize.GetWidth(), m_ImageSize.GetHeight())
	);
	m_ImageSizeText->GetParent()->Layout();
}

auto cGenerateReportDialog::UpdateStatus() -> void
{
	auto notebook = GetBookCtrl();

	const auto referenceDone = m_FocusBlack.IsSet() && m_FocusWhite.IsSet() && m_CircleBlack.IsSet();
	const auto measurementDone = m_FocusSeries.IsSet() && m_CircleSeries.IsSet();
	const auto xRayCount = GetXRayImagesPaths().GetCount();

	if (notebook && notebook->GetPageCount() > XRayPage)
	{
		notebook->SetPageImage(ReferencePage, referenceDone ? m_ImgComplete : m_ImgReference);
		notebook->SetPageImage(MeasurementPage, measurementDone ? m_ImgComplete : m_ImgMeasurement);
		notebook->SetPageImage(XRayPage, xRayCount > 0 ? m_ImgComplete : m_ImgXRay);
	}

	if (!m_StatusText) return;

	wxArrayString missing{};
	if (!m_FocusBlack.IsSet()) missing.Add("focus black image");
	if (!m_FocusWhite.IsSet()) missing.Add("focus white image");
	if (!m_CircleBlack.IsSet()) missing.Add("circle black image");
	if (!m_FocusSeries.IsSet()) missing.Add("focus series");
	if (!m_CircleSeries.IsSet()) missing.Add("circle series");

	if (missing.IsEmpty())
	{
		m_StatusIcon->SetBitmap(Icon(wxART_CHECK_CIRCLE, DoneColour));
		m_StatusText->SetLabel
		(
			xRayCount > 0
				? wxString::Format("Ready: all images selected, with %zu X-Ray picture(s).", xRayCount)
				: wxString("Ready: all images selected.")
		);
	}
	else
	{
		wxString list{};
		for (size_t i = 0; i < missing.GetCount(); ++i)
			list << (i == 0 ? "" : (i + 1 == missing.GetCount() ? " and " : ", ")) << missing[i];
		m_StatusIcon->SetBitmap(Icon(wxART_ERROR_OUTLINE, WarningColour));
		m_StatusText->SetLabel("Still needed: " + list + ".");
	}
	m_StatusText->GetParent()->Layout();
}

/* ------------------------------------------------------------ Persistence */

auto cGenerateReportDialog::LoadRememberedValues() -> void
{
	wxLogNull noLog;
	auto config = OpenReportDialogConfig();

	const std::pair<const char*, wxTextCtrl*> fields[] =
	{
		{ "ReportName", m_ReportNameTxtCtrl }, { "Author", m_AuthorTxtCtrl }, { "Customer", m_CustomerTxtCtrl },
		{ "SerialNumber", m_OpticsSerialNumberTxtCtrl }, { "ProductNumber", m_OpticsProductNumberTxtCtrl },
		{ "OpticsType", m_OpticsTypeTxtCtrl }, { "StartPosition", m_StartPositionTxtCtrl }, { "Step", m_StepTxtCtrl },
		{ "FocusExposure", m_FocusExposureTxtCtrl }, { "CircleExposure", m_CircleExposureTxtCtrl },
	};

	for (const auto& [key, control] : fields)
	{
		wxString value{};
		if (config->Read(wxString("/Report/") + key, &value))
			control->ChangeValue(value);
	}

	for (std::size_t i = 0; i < XRayImageCount; ++i)
	{
		wxString value{};
		if (config->Read(wxString::Format("/Report/XRayCaption%zu", i + 1), &value))
			m_XRay[i].caption->ChangeValue(value);
	}

	wxString scheme{};
	if (config->Read("/Report/OpticsScheme", &scheme))
	{
		const auto index = m_OpticsSchemeFiles.Index(scheme, false);
		if (index != wxNOT_FOUND) m_OpticsSchemeChoice->SetSelection(index);
	}

	config->Read("/Report/LastDirectory", &m_LastDirectory);
	if (!m_LastDirectory.IsEmpty() && !wxDirExists(m_LastDirectory)) m_LastDirectory.clear();
}

auto cGenerateReportDialog::SaveRememberedValues() const -> void
{
	wxLogNull noLog; // a read-only installation folder must not stop the report
	auto config = OpenReportDialogConfig();

	const std::pair<const char*, wxTextCtrl*> fields[] =
	{
		{ "ReportName", m_ReportNameTxtCtrl }, { "Author", m_AuthorTxtCtrl }, { "Customer", m_CustomerTxtCtrl },
		{ "SerialNumber", m_OpticsSerialNumberTxtCtrl }, { "ProductNumber", m_OpticsProductNumberTxtCtrl },
		{ "OpticsType", m_OpticsTypeTxtCtrl }, { "StartPosition", m_StartPositionTxtCtrl }, { "Step", m_StepTxtCtrl },
		{ "FocusExposure", m_FocusExposureTxtCtrl }, { "CircleExposure", m_CircleExposureTxtCtrl },
	};

	for (const auto& [key, control] : fields)
		config->Write(wxString("/Report/") + key, control->GetValue());

	for (std::size_t i = 0; i < XRayImageCount; ++i)
		config->Write(wxString::Format("/Report/XRayCaption%zu", i + 1), m_XRay[i].caption->GetValue());

	const auto selection = m_OpticsSchemeChoice->GetSelection();
	if (selection != wxNOT_FOUND && selection < static_cast<int>(m_OpticsSchemeFiles.GetCount()))
		config->Write("/Report/OpticsScheme", m_OpticsSchemeFiles[selection]);

	if (!m_LastDirectory.IsEmpty())
		config->Write("/Report/LastDirectory", m_LastDirectory);

	config->Flush();
}

/* ------------------------------------------------------------------ OK */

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
			wxMessageBox(message, DialogTitle, wxICON_WARNING | wxOK, this);
			if (focus) focus->SetFocus();
		};

	// Details
	if (m_ReportNameTxtCtrl->GetValue().Strip(wxString::both).IsEmpty())
	{
		complain("Please enter a report name.", DetailsPage, m_ReportNameTxtCtrl);
		return;
	}

	if (GetOpticsSchemePath().IsEmpty())
	{
		complain("No optics scheme is available. Put the scheme pictures (*.png) in\n" + m_ReportGeneratorPath, DetailsPage, m_OpticsSchemeChoice);
		return;
	}

	double start{}, step{};
	if (!m_StartPositionTxtCtrl->GetValue().ToDouble(&start))
	{
		complain("Please enter the start position in mm.", DetailsPage, m_StartPositionTxtCtrl);
		return;
	}
	if (!m_StepTxtCtrl->GetValue().ToDouble(&step) || step == 0.0)
	{
		complain("Please enter a non-zero step in mm.", DetailsPage, m_StepTxtCtrl);
		return;
	}

	long exposure{};
	if (!m_FocusExposureTxtCtrl->GetValue().ToLong(&exposure) || exposure < 1)
	{
		complain("Please enter the focus exposure in ms (at least 1).", DetailsPage, m_FocusExposureTxtCtrl);
		return;
	}
	if (!m_CircleExposureTxtCtrl->GetValue().ToLong(&exposure) || exposure < 1)
	{
		complain("Please enter the circle exposure in ms (at least 1).", DetailsPage, m_CircleExposureTxtCtrl);
		return;
	}

	// Images
	wxString missing{};
	int firstMissingPage = -1;
	auto require = [&](bool isSet, const wxString& name, int page)
		{
			if (isSet) return;
			missing << "- " << name << "\n";
			if (firstMissingPage < 0) firstMissingPage = page;
		};

	require(m_FocusBlack.IsSet(), "Focus series: black image", ReferencePage);
	require(m_FocusWhite.IsSet(), "Focus series: white image", ReferencePage);
	require(m_CircleBlack.IsSet(), "Circle series: black image", ReferencePage);
	require(m_FocusSeries.IsSet(), wxString::Format("Focus series: %d images", MeasurementImagesCount), MeasurementPage);
	require(m_CircleSeries.IsSet(), wxString::Format("Circle series: %d images", MeasurementImagesCount), MeasurementPage);

	if (!missing.IsEmpty())
	{
		complain("Please select these images first:\n\n" + missing, firstMissingPage, nullptr);
		return;
	}

	SaveRememberedValues();
	EndModal(buttonId);
}
