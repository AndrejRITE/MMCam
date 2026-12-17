#include "TucsenControl.h"
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <limits>

using std::size_t;

static inline bool ok(TUCAMRET r) { return r == TUCAMRET_SUCCESS; }

// ---------- Ctor / Dtor ----------
TucsenControl::TucsenControl(std::string cameraSNOrIndex)
    : m_CameraSN(std::move(cameraSNOrIndex))
{
    m_ImageDataType = CameraControlVariables::ImageDataTypes::RAW_16BIT;
}

TucsenControl::~TucsenControl()
{
    Close();
}

// ---------- Private helpers ----------
auto TucsenControl::parseIndexOrDefault() const -> unsigned int
{
    try { return static_cast<unsigned int>(std::stoul(m_CameraSN)); }
    catch (...) { return 0U; }
}

void TucsenControl::ensureFrameBufferAllocated()
{
    if (!m_CameraOpened) return;
    if (m_frame.pBuffer) return;

	m_frame.pBuffer = NULL;
	m_frame.ucFormatGet = TUFRM_FMT_USUAl;
	m_frame.uiRsdSize = 1;

	TUCAM_Buf_Alloc(m_opCam.hIdxTUCam, &m_frame);

	m_Width = m_frame.usWidth;
	m_Height = m_frame.usHeight;
}

auto TucsenControl::toMsFromUs(int us) -> double
{
    return static_cast<double>(us) / 1000.0;
}

TUCAMRET TucsenControl::InitApi()
{
    /* Get the current directory */
    m_itApi.uiCamCount = 0;
    m_itApi.pstrConfigPath = const_cast<char*>("./");

    TUCAM_Api_Init(&m_itApi);

    if (0 == m_itApi.uiCamCount) return TUCAMRET_NO_CAMERA;

	m_ApiInitialized = true;

    return TUCAMRET_SUCCESS;
}

TUCAMRET TucsenControl::UnInitApi()
{
    // The frame buffer is released in CloseCamera() (it needs the still-open device handle)

	m_ApiInitialized = false;

    return TUCAM_Api_Uninit();
}

TUCAMRET TucsenControl::OpenCamera(UINT uiIdx)
{
    if (uiIdx >= m_itApi.uiCamCount) return TUCAMRET_OUT_OF_RANGE;

    m_opCam.uiIdxOpen = uiIdx;

    return TUCAM_Dev_Open(&m_opCam);
}

TUCAMRET TucsenControl::CloseCamera()
{
    if (NULL != m_opCam.hIdxTUCam)
    {
        // Release the frame buffer BEFORE closing the device. Previously it was released
        // after TUCAM_Dev_Close (on a closed handle), leaking the buffer on every reconnect.
        if (m_frame.pBuffer)
        {
            TUCAM_Buf_Release(m_opCam.hIdxTUCam);
            m_frame.pBuffer = NULL;
        }
        TUCAM_Dev_Close(m_opCam.hIdxTUCam);
        m_opCam.hIdxTUCam = NULL;
    }

	m_CameraOpened = false;

    return TUCAMRET_SUCCESS;
}

std::string TucsenControl::GetCameraName()
{
    TUCAM_VALUE_INFO m_viCam; // Value info object
    m_viCam.nID = (int)TUIDI_CAMERA_MODEL;

    if (TUCAMRET_SUCCESS == TUCAM_Dev_GetInfo(m_opCam.hIdxTUCam, &m_viCam)) return m_viCam.pText;

    return "";
}

int TucsenControl::GetVID()
{
    TUCAM_VALUE_INFO m_viCam; // Value info object
    m_viCam.nID = (int)TUIDI_VENDOR;

    if (TUCAMRET_SUCCESS == TUCAM_Dev_GetInfo(m_opCam.hIdxTUCam, &m_viCam)) return m_viCam.nValue;

    return 0;
}

int TucsenControl::GetPID()
{
    TUCAM_VALUE_INFO m_viCam; // Value info object
    m_viCam.nID = (int)TUIDI_PRODUCT;

    if (TUCAMRET_SUCCESS == TUCAM_Dev_GetInfo(m_opCam.hIdxTUCam, &m_viCam)) return m_viCam.nValue;

    return 0;
}

int TucsenControl::GetCameraChannels()
{
    TUCAM_VALUE_INFO m_viCam; // Value info object
    m_viCam.nID = (int)TUIDI_CAMERA_CHANNELS;

    if (TUCAMRET_SUCCESS == TUCAM_Dev_GetInfo(m_opCam.hIdxTUCam, &m_viCam)) return m_viCam.nValue;

    return 0;
}

// ---------- Lifecycle ----------
auto TucsenControl::Initialize() -> bool
{
    if (m_ApiInitialized) return true;

    if (TUCAMRET_SUCCESS != InitApi()) return false;

    if (TUCAMRET_SUCCESS != OpenCamera(0))
    {
        UnInitApi();
        return false;
    }

	m_CameraOpened = true;
    m_CameraSN = GetCameraName();
	m_CameraSerialNumber = m_CameraSN;

    // Get Sensor Parameters
    {
        m_frame.pBuffer = NULL;
        m_frame.ucFormatGet = TUFRM_FMT_USUAl;
        m_frame.uiRsdSize = 1;

        TUCAM_Buf_Alloc(m_opCam.hIdxTUCam, &m_frame);

        m_Width = m_frame.usWidth;
		m_Height = m_frame.usHeight;

        TUCAM_PROP_ATTR attrProp;

        attrProp.nIdxChn = 0;
        attrProp.idProp = TUIDP_EXPOSURETM;

        if (ok(TUCAM_Prop_GetAttr(m_opCam.hIdxTUCam, &attrProp)))
        {
           m_ExposureStep = attrProp.dbValStep;
        }
    }

    return true;
}

auto TucsenControl::Close() -> bool
{
    if (m_Capturing) StopAcquisition();

    if (m_CameraOpened) {
		CloseCamera();
    }
	if (m_ApiInitialized) UnInitApi();

    m_ImageBuffer.reset();
    m_ImageBufferElems = 0;
    m_Width = m_Height = 0;
    return true;
}

// ---------- Capture ----------
auto TucsenControl::StartAcquisition() -> bool
{
    if (!m_CameraOpened) return false;
    ensureFrameBufferAllocated();
    if (!m_frame.pBuffer) return false;

    // Sequence (continuous) mode; continues until Cap_Stop (per SDK) :contentReference[oaicite:12]{index=12}
    auto ret = TUCAM_Cap_Start(m_opCam.hIdxTUCam, (UINT32)TUCCM_SEQUENCE);
    if (!ok(ret))
        return false;

    m_Capturing = true;
    return true;
}

auto TucsenControl::StopAcquisition() -> bool
{
    if (!m_CameraOpened) return false;

    if (m_Capturing) 
    {
        TUCAM_Buf_AbortWait(m_opCam.hIdxTUCam);
        TUCAM_Cap_Stop(m_opCam.hIdxTUCam);
        m_Capturing = false;
    }
    return true;
}

// ---------- Frames ----------
auto TucsenControl::GetImage() -> unsigned short*
{
    if (!m_CameraOpened) return nullptr;
	if (m_ExposureUS <= 0) return nullptr;

    const bool startedHere = !m_Capturing;
    if (startedHere && !StartAcquisition()) return nullptr;

    const int exp_ms = (m_ExposureUS > 0) ? (m_ExposureUS / 1000) : 0;

	auto maxTimeout = exp_ms * 2 < 2000 ? 2000 : exp_ms * 2;
    const int timeout_ms = std::clamp(int(exp_ms * 1.5), 200, maxTimeout);

    // Wait with timeout; must be after Cap_Start, else NOT_READY (per doc) :contentReference[oaicite:15]{index=15}
    if (!ok(TUCAM_Buf_WaitForFrame(m_opCam.hIdxTUCam, &m_frame, timeout_ms))) 
    {
        if (startedHere) StopAcquisition();
        return nullptr;
    }

    // Buffer layout: header (usHeader bytes) + image (uiImgSize) + reserved (uiHstSize) - use offset to image. :contentReference[oaicite:16]{index=16}
    const auto* raw = static_cast<const std::uint8_t*>(m_frame.pBuffer);
    const auto* img = raw ? (raw + m_frame.usHeader) : nullptr;

    // Dimensions (these are returned in TUCAM_FRAME upon wait)
    m_Width = m_frame.usWidth;
    m_Height = m_frame.usHeight;

    const size_t elems = static_cast<size_t>(m_Width) * static_cast<size_t>(m_Height);
    if (elems != m_ImageBufferElems) {
        m_ImageBuffer = std::make_unique<unsigned short[]>(elems);
        m_ImageBufferElems = elems;
    }

    // SDK delivers 8/16; we requested "USUAl". For RAW16, ucElemBytes==2.
    if (img && m_ImageBuffer) {
        const size_t bytes = elems * sizeof(unsigned short);
        // Only copy if the SDK frame really holds that many 16-bit samples
        // (an 8-bit or truncated frame would otherwise be read past its end).
        if (m_frame.uiImgSize >= bytes)
            std::memcpy(m_ImageBuffer.get(), img, bytes);
        else
        {
            if (startedHere) StopAcquisition();
            return nullptr;
        }
    }

    if (startedHere) StopAcquisition();
    return m_ImageBuffer.get();
}

// ---------- Properties ----------
auto TucsenControl::SetExposureTime(int exposure_us) -> void
{
    int nVal;
    if (ok(TUCAM_Capa_GetValue(m_opCam.hIdxTUCam, TUIDC_ATEXPOSURE, &nVal)))
    {
        if (nVal != 0)
        {
            // Close auto exposure
            TUCAM_Capa_SetValue(m_opCam.hIdxTUCam, TUIDC_ATEXPOSURE, 0);
        }
    }

	auto desired_exposure_ms = toMsFromUs(exposure_us);

	// We need to correct the exposure time to the nearest step supported by the camera.
	if (m_ExposureStep > 0.0) // step stays 0 if reading the attribute failed -> avoid NaN
		desired_exposure_ms = std::round(desired_exposure_ms / m_ExposureStep) * m_ExposureStep;

    TUCAM_Prop_SetValue(m_opCam.hIdxTUCam, TUIDP_EXPOSURETM, desired_exposure_ms);

    m_ExposureUS = static_cast<int>(desired_exposure_ms * 1000.0);
}

auto TucsenControl::SetSensorTemperature(const double requiredTemperature) -> void
{
    // Manual states 0..100 maps to -50..+50 degC. Clamp and convert. :contentReference[oaicite:18]{index=18}
    double target = std::clamp(requiredTemperature, -50.0, 50.0);

    const int sdkVal = static_cast<int>(target + 50.0); // -50->0, +50->100
    auto ret = TUCAM_Capa_SetValue(m_opCam.hIdxTUCam, TUIDC_ENABLETEC, 1);
    ret = TUCAM_Prop_SetValue(m_opCam.hIdxTUCam, TUIDP_TEMPERATURE_TARGET, sdkVal);
}

auto TucsenControl::GetSensorTemperature() -> double
{
    // Report "no data" (NaN) instead of a made-up 1.0 degC when the read fails
    double v = std::numeric_limits<double>::quiet_NaN();
    if (!m_CameraOpened || !m_opCam.hIdxTUCam
        || TUCAM_Prop_GetValue(m_opCam.hIdxTUCam, TUIDP_TEMPERATURE, &v) != TUCAMRET_SUCCESS)
        v = std::numeric_limits<double>::quiet_NaN();
    m_SensorTemperature = v;
    return m_SensorTemperature;
}

auto TucsenControl::GetShortestExposureMS() -> double
{
	TUCAM_PROP_ATTR attrProp;

	attrProp.nIdxChn = 0;
	attrProp.idProp = TUIDP_EXPOSURETM;

    if (ok(TUCAM_Prop_GetAttr(m_opCam.hIdxTUCam, &attrProp)))
    {
       return attrProp.dbValMin;
	}

    return 0.0;
}

auto TucsenControl::GetLongestExposureMS() -> double
{
	TUCAM_PROP_ATTR attrProp;

	attrProp.nIdxChn = 0;
	attrProp.idProp = TUIDP_EXPOSURETM;

    if (ok(TUCAM_Prop_GetAttr(m_opCam.hIdxTUCam, &attrProp)))
    {
       return attrProp.dbValMax;
	}

    return 0.0;
}

auto TucsenControl::BeginContinuousAcquisition() -> bool
{
    // Start once in sequence mode; stays running until Cap_Stop.
    return StartAcquisition();  // sets m_Capturing=true on success
}

auto TucsenControl::EndContinuousAcquisition() -> void
{
    // Stop once after the loop finishes.
    StopAcquisition();
}

auto TucsenControl::GetFirmwareVersion() -> std::string
{
    TUCAM_VALUE_INFO m_viCam; // Value info object
    m_viCam.nID = (int)TUIDI_VERSION_FRMW;

    if (ok(TUCAM_Dev_GetInfo(m_opCam.hIdxTUCam, &m_viCam))) return std::to_string(m_viCam.nValue);

    return "";
}
