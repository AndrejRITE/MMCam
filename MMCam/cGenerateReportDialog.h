#pragma once
#ifndef CGENERATEREPORTDIALOG_H
#define CGENERATEREPORTDIALOG_H

#include "wx/wx.h"
#include "wx/dir.h"
#include "wx/propdlg.h"
#include "wx/filename.h"
#include "wx/bookctrl.h"
#include "wx/artprov.h"
#include "wx/valnum.h"
#include "wx/listctrl.h"
#include "MaterialDesign/wxMaterialDesignArtProvider.hpp"
#include "ReportGeneratorUtils.h"

#include <opencv2/opencv.hpp>

#include <memory>
#include <array>
#include <vector>
#include <algorithm>

namespace GenerateReportVariables
{
    struct InputParameters
    {
        double pixelSizeUM{};
        double widthROIMM{}, widthCircleROIMM{};
        wxArrayString xRayImagesDefaultCaption{};
    };

    struct ReportParameters
    {
        wxString serialNumber{}, opticsProductNumber{}, opticsType{}, author{}, customer{}, reportName{};
        double start{}, step{}, focus{};
        std::unique_ptr<double[]> optimalPositionsArray{};
        int focusExposure{}, circleExposure{};
        wxArrayString xRayImagesCaption{};
    };
}

// Generate Report: collects the report details and the images, and checks them,
// before cMain analyses the images and builds the PDF.
class cGenerateReportDialog: public wxPropertySheetDialog
{
    wxDECLARE_CLASS(cGenerateReportDialog);
public:
    cGenerateReportDialog
    (
        wxWindow* parent,
        GenerateReportVariables::InputParameters inputParameters
    );

    // One image per focus position (and per circle position): the report template has 13 slots.
    static constexpr int MeasurementImagesCount = 13;
    static constexpr std::size_t XRayImageCount = 5;

    // Getters
    auto GetOriginalBlackImagePath() const -> wxString { return m_FocusBlack.path; };
    auto GetOriginalWhiteImagePath() const -> wxString { return m_FocusWhite.path; };
    auto GetCircleBlackImagePath() const -> wxString { return m_CircleBlack.path; };
    auto GetImagesForCalculationPaths() const -> wxArrayString { return m_FocusSeries.paths; };
    auto GetCircleImagesForCalculationPaths() const -> wxArrayString { return m_CircleSeries.paths; };
    auto GetOpticsSchemePath() const -> wxString;
    auto GetReportParameters() const -> GenerateReportVariables::ReportParameters;
    auto GetXRayImagesPaths() const -> wxArrayString;
    auto GetXRayImagesCaptions() const -> wxArrayString;

private:
    enum Page { DetailsPage, ReferencePage, MeasurementPage, XRayPage };

    // A single image the report needs (dark or flat image)
    struct ImageSlot
    {
        wxString name{}, dialogTitle{}, debugPath{};
        wxString path{};
        wxStaticBitmap* status{};
        wxTextCtrl* pathCtrl{};
        wxButton* browse{};
        wxBitmapButton* clear{};
        auto IsSet() const -> bool { return !path.IsEmpty(); }
    };

    // A series of MeasurementImagesCount images, one per position
    struct SeriesSlot
    {
        wxString name{}, dialogTitle{};
        wxArrayString debugPaths{};
        wxArrayString paths{};
        bool showPositions{};
        wxStaticBitmap* status{};
        wxStaticText* summary{};
        wxListCtrl* list{};
        wxButton* browse{};
        wxBitmapButton* clear{};
        auto IsSet() const -> bool { return !paths.IsEmpty(); }
    };

    struct XRaySlot
    {
        wxString path{};
        wxTextCtrl* pathCtrl{};
        wxButton* browse{};
        wxBitmapButton* clear{};
        wxTextCtrl* caption{};
    };

    // Pages
    auto CreateDetailsPage(wxWindow* parent) -> wxPanel*;
    auto CreateReferencePage(wxWindow* parent) -> wxPanel*;
    auto CreateMeasurementPage(wxWindow* parent) -> wxPanel*;
    auto CreateXRayPage(wxWindow* parent) -> wxPanel*;
    auto CreateStatusBar() -> void;

    // Building blocks
    auto AddField(wxWindow* parent, wxSizer* grid, const wxString& label, wxWindow* control, const wxString& unit = wxEmptyString) -> void;
    auto CreateImageRow(wxWindow* parent, wxFlexGridSizer* grid, ImageSlot& slot) -> void;
    auto CreateSeriesColumn(wxWindow* parent, SeriesSlot& slot) -> wxSizer*;
    auto CreateHint(wxWindow* parent, const wxString& text) -> wxSizer*;

    // Actions
    auto PickImage(ImageSlot& slot) -> void;
    auto ClearImage(ImageSlot& slot) -> void;
    auto PickSeries(SeriesSlot& slot) -> void;
    auto ClearSeries(SeriesSlot& slot) -> void;
    auto PickXRayImage(XRaySlot& slot, std::size_t index) -> void;
    auto ClearXRayImage(XRaySlot& slot) -> void;

    // State shown to the user
    auto UpdateImageSlot(ImageSlot& slot) -> void;
    auto UpdateSeriesSlot(SeriesSlot& slot) -> void;
    auto UpdateSeriesList(SeriesSlot& slot) -> void;
    auto UpdatePositionsSummary() -> void;
    auto UpdateOpticsSchemePreview() -> void;
    auto UpdateImageSizeText() -> void;
    auto UpdateStatus() -> void;

    // The size every image must have, or wxSize() before the first image is chosen
    auto GetExpectedImageSize() const -> wxSize;
    auto ResetImageSizeIfEmpty() -> void;

    auto LoadRememberedValues() -> void;
    auto SaveRememberedValues() const -> void;

    auto OnExitButtonClicked(wxCommandEvent& evt) -> void;

    auto Icon(const wxString& id, const wxColour& colour, int size = 16) const -> wxBitmap;

private:
	wxString m_ReportGeneratorPath = wxGetCwd() + "\\src\\ReportGenerator\\";
    GenerateReportVariables::InputParameters m_InputParameters{};
    wxString m_LastDirectory{};
    wxSize m_ImageSize{};

    // Details
    wxTextCtrl* m_ReportNameTxtCtrl{}, * m_AuthorTxtCtrl{}, * m_CustomerTxtCtrl{};
    wxTextCtrl* m_OpticsProductNumberTxtCtrl{}, * m_OpticsSerialNumberTxtCtrl{}, * m_OpticsTypeTxtCtrl{};
    wxChoice* m_OpticsSchemeChoice{};
    wxArrayString m_OpticsSchemeFiles{};
    wxStaticBitmap* m_OpticsSchemePreview{};
    wxTextCtrl* m_StartPositionTxtCtrl{}, * m_StepTxtCtrl{}, * m_FocusExposureTxtCtrl{}, * m_CircleExposureTxtCtrl{};
    wxStaticText* m_PositionsSummaryText{};

    // Images
    ImageSlot m_FocusBlack{}, m_FocusWhite{}, m_CircleBlack{};
    SeriesSlot m_FocusSeries{}, m_CircleSeries{};
    std::array<XRaySlot, XRayImageCount> m_XRay{};
    wxStaticText* m_ImageSizeText{};

    // Status line above the buttons
    wxStaticBitmap* m_StatusIcon{};
    wxStaticText* m_StatusText{};

    // Tab images
    int m_ImgDetails{}, m_ImgReference{}, m_ImgMeasurement{}, m_ImgXRay{}, m_ImgComplete{};
};
#endif // !CGENERATEREPORTDIALOG_H
