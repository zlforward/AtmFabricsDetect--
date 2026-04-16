Ôª?
#include "stdafx.h"
#include "AtmFabricsDetect.h"
#include "Check.h"
#include <string>
#include "omp.h"

using std::string;
using std::vector;
HINSTANCE            m_hCaffeDll1 = NULL;
//__declspec(dllimport) void NetInit(string model_file,
//								   string trained_file,
//								   string mean_file,
//								   string label_file);
typedef std::pair<string, float> Prediction;
__declspec(dllimport) std::vector<Prediction>UseNet(cv::Mat& img, int N);
void* MultiCheckLightDefect(void *hcthread);
void* MultiCheckDarkDefect(void *hcthread);
void* MultiCheckLocalLightDefect(void* hcthread);
void* MultiCheckLightThresholdDefect(void * hcthread);
void* MultiCheckLightLocalThresholdDefect(void *hcthread);
void* MultiCheckDarkThresholdDefect(void * hcthread);
void* MultiCheckDarkLocalThresholdDefect(void * hcthread);
#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// Ê£?ÊµãÁÆóÊ≥ïÁöÑÂÆûÁé∞ÂáΩÊï∞
CString GetLocLogPath()
{
	CString strPath;
	try
	{
		char str[MAX_PATH], drive[_MAX_DIR], dir[_MAX_DIR], fname[_MAX_FNAME], ext[_MAX_EXT];
		GetModuleFileName(NULL, str, sizeof(str));
		_splitpath_s(str, drive, dir, fname, ext);
		strcat_s(drive, dir);
		strPath.Format("%s", drive);

		CString strt, strlogFile;
		strt.Format("%sLog\\CheckExp\\", strPath);
		strPath = strt;
	}
	catch(...)
	{
		strPath = "D://CheckExp.ini";
	}
	return strPath;
}

//Áº∫Èô∑ÂàóË°®‰∏?ÁöÑÊéíÂ∫èË?ÑÂàô
BOOL Comp(s_sErrorInfo first, s_sErrorInfo second)
{
	//// [6/21/2017 zhaoliang] ÂÖàÊåâÁº∫Èô∑Á±ªÂûãÊéíÂ∫è Âêå‰∏ÄÁ±ªÂûãÂÜçÊåâÈù¢ÁßØÊéíÂ∫è
	//if (first.bytErrorType > second.bytErrorType) //‰ªéÂ∞èÂà∞Â§ßÊéíÂ∫è 
	//{
	//	return FALSE;
	//}
	//else if (first.bytErrorType == second.bytErrorType&&first.dArea <= second.dArea)
	//{
	//	return FALSE;
	//}

	// [6/21/2017 zhaoliang] ÂÖàÊåâÈù¢ÁßØ Âêå‰∏ÄÈù¢ÁßØÊåâÁº∫Èô∑Á±ªÂû?
	if (first.dArea < second.dArea) //‰ªéÂ§ßÂà∞Â∞èÊéíÂ∫è 
	{
		return FALSE;
	}
	else if (first.dArea == second.dArea&&first.bytErrorType <= second.bytErrorType)
	{
		return FALSE;
	}

	//ÂÖàÊåâÁº∫Èô∑Â∫èÂè∑ÊéíÂ∫è ÂÜçÊåâÈù¢ÁßØÊéíÂ∫è
	//if(first.nErrIDInSplit > second.nErrIDInSplit) //‰ªéÂ§ßÂà∞Â∞èÊéíÂ∫è 
	//{
	//	return FALSE;
	//}
	//else if(first.nErrIDInSplit == second.nErrIDInSplit&&first.dArea <= second.dArea)
	//{
	//	return FALSE;
	//}
	return TRUE;
}
// Ê£?ÊµãÁÆóÊ≥ïÁöÑÂÆûÁé∞Á±ªÊûÑÈÄ†ÂáΩÊï∞ÂíåÊûêÊûÑÂáΩÊï∞
//******************************************************************************//
CCheck::CCheck()
{
	memset(&m_sStatus, 0, sizeof(s_Status));

	m_DeviceHandle = HTuple();
	m_nAlgType = -1;
	m_nProductType = -1;
	m_nAppType = 0;
	m_dCurImageCol = 0;
	GenEmptyObj(&m_hWorkStationImage);
	GenEmptyRegion(&m_hValidRegion);
	GenEmptyRegion(&m_hoAutoExtReg);
	m_bIsAutoExt = FALSE;
	m_bIsMeargeCheck = TRUE;
	m_dResolution = 1;
	m_dResolutionH = 1;
	m_dResolutionV = 1;
	SetRect(m_rcCheckReg, 0, 0, 0, 0);
	m_nFrameIndex = 0;
	//  [7/11/2023 zhaoliang]Ë£ÅÂâ™Â∞∫Â?? ‰ø?Êî? 456*376 ‰∏? 208*170
	m_nZoomWidth = 208;
	m_nZoomHeight = 170;
	m_nCropSizeByCls=208;
	m_nMaxClassifyNum = 0;
	m_bIsEnableGPU = 0;
	//m_bIsUnFold=FALSE;
	/*m_hCaffeDll1=NULL;*/
	m_bInitCaffeDll = FALSE;
	m_bInitHalDeep = FALSE;
	m_htMsrHandleMeasure = -1;
	m_bMsrHandle = FALSE;
	m_nComMsrHandle = -1;
	m_nComMark = -1;
	m_bStationHole = FALSE;
	GenEmptyObj(&m_hoDarkErr);
	GenEmptyObj(&m_hoLightErr);
	//  [3/13/2023 zhaoliang]
	m_EnhancdeDispay = FALSE;
	//  [3/18/2023 zhaoliang]
	GenEmptyObj(&m_hoFinalErr);
	//  [3/28/2023 zhaoliang]
	m_nCurWorkStationID = 0;
	GenEmptyObj(&m_hoLowCotrastLine);
	m_nLeft = -1;
	m_nRight = -1;
	m_bFirstCheck = TRUE;
	m_dCombinoField = 0;
	m_pImageBuffer = NULL;
	m_pImageBufferR = NULL;
	m_pImageBufferG = NULL;
	m_pImageBufferB = NULL;
	m_pImageDataSys = NULL;      //ÂõæÂÉèÊï∞ÊçÆ
	m_cx = 0;
	m_cy = 0;
}
CCheck::~CCheck()
{
	memset(&m_sStatus, 0, sizeof(s_Status));

	m_DeviceHandle = HTuple();
	m_nAlgType = -1;
	m_nProductType = -1;
	m_nAppType = 0;
	m_dCurImageCol = 0;
	GenEmptyObj(&m_hWorkStationImage);
	GenEmptyRegion(&m_hValidRegion);
	GenEmptyRegion(&m_hoAutoExtReg);
	m_bIsAutoExt = FALSE;
	m_bIsMeargeCheck = TRUE;
	m_dResolution = 1;
	m_dResolutionH = 1;
	m_dResolutionV = 1;
	//	hv_MsrHandle_Measure_01_0=-1;
	SetRect(m_rcCheckReg, 0, 0, 0, 0);
	m_nFrameIndex = 0;
	if (m_pImageBuffer != NULL)
	{
		delete[]m_pImageBuffer;
		m_pImageBuffer = NULL;
	}
	if (m_pImageBufferR != NULL)
	{
		delete[]m_pImageBufferR;
		m_pImageBufferR = NULL;
	}
	if (m_pImageBufferG != NULL)
	{
		delete[]m_pImageBufferG;
		m_pImageBufferG = NULL;
	}
	if (m_pImageBufferB != NULL)
	{
		delete[]m_pImageBufferB;
		m_pImageBufferB = NULL;
	}
	m_MutiLocalThreshCheckAllLight.Free();
	m_MutiLocalThreshCheckAllDark.Free();
	/*if (m_pthread != NULL)
	{
		delete   m_pthread;
		m_pthread = NULL;
	}*/
}
BOOL CCheck::InitAlgParam(s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType)
{
	CString strCn;
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;

	//ÂàùÂ?ãÂåñÂèÇÊï∞
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = nAlgTypID;
	m_nAlgType = nAlgTypID;

	sTypeParam.nInnerTypeID = LB_AT_ALL;
	
	sprintf_s(sTypeParam.cInnerTypeName, "ÂÖ®Â±ÄÊ£?Êµ?");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn).GetBuffer());
	
	sTypeParam.lstInnerTypeParam.clear();

	//  [5/25/2017 zhaoliang]ÁïåÈù¢‰∏äÂè™ÊòæÁ§∫ÂØπÂ?¢Êà∑ÊúâÂΩ±ÂìçÁöÑÂèÇÊï∞
	if (nAppType == 1)
	{
		if (m_nProductType == 2)
		{
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞µ±ﬂ»±œ›");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));

			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));

			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "¡¡±ﬂ»±œ›");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			
			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬À∫⁄µ„");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∫⁄µ„–ﬁ’˝");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∫⁄µ„–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "≤Ó∑÷–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 30;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬À∞◊µ„");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞◊µ„–ﬁ’˝");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞◊µ„–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 255;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬ÀœﬂÃı");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı–ﬁ’˝„–÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 7 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı–ﬁ’˝„–÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 15 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı≥§∂»");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 50 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		
		sprintf_s(sInnerTypeParam.cParamName, "—πÀıºÏ≤‚");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÀı±»¿˝");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1;
		sInnerTypeParam.dMinValue = 0.1;
		sInnerTypeParam.dMaxValue = 2;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		if (m_nProductType == 2)
		{
			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞µ±ﬂ»±œ›");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "¡¡±ﬂ»±œ›");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬À∫⁄µ„");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∫⁄µ„–ﬁ’˝");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∫⁄µ„–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "≤Ó∑÷–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 30;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬À∞◊µ„");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞◊µ„–ﬁ’˝");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "∞◊µ„–ﬁ’˝¬ ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 255;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "π˝¬ÀœﬂÃı");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı–ﬁ’˝„–÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 7 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı–ﬁ’˝„–÷µ");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 15 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "œﬂÃı≥§∂»");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÀıºÏ≤‚");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		sprintf_s(sInnerTypeParam.cParamName, "—πÀı±»¿˝");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 2;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "»±œ›∫œ≤¢æ‡¿Î");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "»±œ›∑÷±Ê¬ ");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm2/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0.01 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "»±œ›øÌ∂»∑÷±Ê¬ ");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0.01 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "»±œ›∏ﬂ∂»∑÷±Ê¬ ");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0.01 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "∆¥Ω”«¯”Ú∑ΩœÚ∆´≤Ó");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		
		sprintf_s(sInnerTypeParam.cParamName, "◊Ó¥Û±®æØ ˝");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "??");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.dCurValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "µ•œﬂ≥Ã ˝¡ø");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "??");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.dCurValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		sprintf_s(sInnerTypeParam.cParamName, "ºÏ≤‚ƒ£ Ω");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;

		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));

		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "??????");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

		sInnerTypeParam.sEnum[3].nindex = 3;
		sprintf_s(sInnerTypeParam.sEnum[3].cName, "????????");
		strCn.Format("%s", sInnerTypeParam.sEnum[3].cName);
		sprintf_s(sInnerTypeParam.sEnum[3].cName, m_cLanguage.GetLanguage(strCn));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		sprintf_s(sInnerTypeParam.cParamName, "∑÷¿‡∑Ω∑®");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;

		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "???????");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;

		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "Caf?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[2].nindex = 2;

		
		
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "Hal?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		//  [11/18/2022 zhaoliang]???????????
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "◊Ó¥Û±®æØ ˝");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex = 0;
		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????ÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;
		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "ÔøΩÔøΩ?ÔøΩÔøΩ?ÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????ÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		if (m_nProductType == 2)
		{
			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 2;
			sInnerTypeParam.nEnumIndex = 0;
			sInnerTypeParam.sEnum[0].nindex = 0;

			
			
			sprintf_s(sInnerTypeParam.sEnum[0].cName, "????");
			strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
			sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
			sInnerTypeParam.sEnum[1].nindex = 1;

			
			
			sprintf_s(sInnerTypeParam.sEnum[1].cName, "?????");
			strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
			sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	if (m_nProductType == 2 && m_nClassfiyMethod == 2)
	{
		//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??????
		sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
		
		
		sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
		sTypeParam.lstInnerTypeParam.clear();
		if (m_vecErrorType.size() > 0)
		{
			char cValue[100];
			for (int i = 0; i < m_vecErrorType.size(); i++)
			{
				sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
				if(m_sClientName == "?????")
				{
					sprintf_s(sInnerTypeParam.cParamUnit, "mm");
					sprintf_s(sInnerTypeParam.cRelationParamName, "");
					if (m_vecErrorType[i].bIsJudgeDX)
					{
						sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName,  "S-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						//  [3/18/2023 zhaoliang]???????????
						sprintf_s(sInnerTypeParam.cRelationParamName, "??%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cRelationParamName,  "B-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
						sInnerTypeParam.dCurValue = 0.5 * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = FALSE;
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

						sprintf_s(sInnerTypeParam.cParamName, "??%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName,  "B-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						//  [3/18/2023 zhaoliang]???????????
						sprintf_s(sInnerTypeParam.cRelationParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cRelationParamName,  "S-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = MAXSIZE * PARAMRATIO;
						sInnerTypeParam.dCurValue = MAXSIZE* PARAMRATIO;
						sInnerTypeParam.bIsHighParam = TRUE;

						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
					}
					else
					{
						sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
						sInnerTypeParam.dCurValue = 0.5 * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = FALSE;
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
					}
				}
				else
				{
					if (m_vecErrorType[i].nJudgeType == 1) //????ÔøΩÔøΩ?
					{
						sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
					}
					else if (m_vecErrorType[i].nJudgeType == 2) //????ÔøΩÔøΩ?
					{
						sprintf_s(sInnerTypeParam.cParamUnit, "mm");
					}
					sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
					if(m_cLanguage.m_nLanguage>0)
					{
						sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
					}

					sInnerTypeParam.nTypeFlag = 1;
					sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
					sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
					sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
					sInnerTypeParam.dCurValue = 0.5 * PARAMRATIO;
					sInnerTypeParam.bIsHighParam = FALSE;
					//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
					sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
					sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
				}
			}
		}

		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	else
	{
		//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
		sTypeParam.nInnerTypeID = LB_AT_ERRSET;
		
		
		sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????");
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sTypeParam.lstInnerTypeParam.clear();

		//  [5/25/2017 zhaoliang]??????????????ÔøΩÔøΩ??????ÔøΩÔøΩ?????????????
		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}

	CopyParam(psCheckParams);
	return TRUE;
}
void  CCheck::CopyRegParam(s_AlgRegion &sAlgRegion)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;

	lstInnerParam = sAlgRegion.sRegionProperty.sTypeCheckParam[0].lstInnerTypeParam.begin();
	int i = 0;
	if (sAlgRegion.sRegionProperty.sTypeCheckParam[0].nInnerTypeID == LB_AT_ALL)
	{
		for (; lstInnerParam != sAlgRegion.sRegionProperty.sTypeCheckParam[0].lstInnerTypeParam.end(); lstInnerParam++, i++)
		{
			if (m_nAppType == 1)
			{
				switch (i)
				{
				case 0:
					sAlgRegion.sTagCfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
					break;
				case 1:
					sAlgRegion.sTagCfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 2:
					sAlgRegion.sTagCfgData.dToleranceBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 3:
					sAlgRegion.sTagCfgData.dDynBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 4:
					sAlgRegion.sTagCfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
					break;
				case 5:
					sAlgRegion.sTagCfgData.dMinWhiteArea =
						lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 6:
					sAlgRegion.sTagCfgData.dToleranceWhite =
						int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 7:
					sAlgRegion.sTagCfgData.dDynWhite = int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 8:
					sAlgRegion.sTagCfgData.bIsCheckSilk = (int)lstInnerParam->dCurValue;
					break;
				case 9:
					sAlgRegion.sTagCfgData.nLineThreshLow =
						int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 10:
					sAlgRegion.sTagCfgData.nLineThreshHigh =
						int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 11:
					sAlgRegion.sTagCfgData.dLineLength =
						(lstInnerParam->dCurValue / PARAMRATIO);
					break;
				case 12:
					sAlgRegion.sTagCfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
					break;
				case 13:
					sAlgRegion.sTagCfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				default:
					break;
				}
			}
			else
			{
				switch (i)
				{

				case 0:
					sAlgRegion.sTagCfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
					break;
				case 1:
					sAlgRegion.sTagCfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 2:
					sAlgRegion.sTagCfgData.dToleranceBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 3:
					sAlgRegion.sTagCfgData.dDynBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 4:
					sAlgRegion.sTagCfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
					break;
				case 5:
					sAlgRegion.sTagCfgData.dMinWhiteArea =
						lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 6:
					sAlgRegion.sTagCfgData.dToleranceWhite =
						int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 7:
					sAlgRegion.sTagCfgData.dDynWhite = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 8:
					sAlgRegion.sTagCfgData.bIsCheckSilk = (int)lstInnerParam->dCurValue;
					break;
				case 9:
					sAlgRegion.sTagCfgData.nLineThreshLow =
						int((lstInnerParam->dCurValue / PARAMRATIO));
				case 10:
					sAlgRegion.sTagCfgData.nLineThreshHigh =
						int((lstInnerParam->dCurValue / PARAMRATIO));
				case 11:
					sAlgRegion.sTagCfgData.dLineLength =
						(lstInnerParam->dCurValue / PARAMRATIO);

				case 12:
					sAlgRegion.sTagCfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
					break;
				case 13:
					sAlgRegion.sTagCfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
					break;

				case 14:
					sAlgRegion.sTagCfgData.dMergeDis =
						(lstInnerParam->dCurValue / PARAMRATIO);
					break;
				case 15:
					sAlgRegion.sTagCfgData.nMaxErrNum =
						int((lstInnerParam->dCurValue / PARAMRATIO));
					break;
				case 16:
					sAlgRegion.sTagCfgData.nCheckMode =
						int(lstInnerParam->nEnumIndex);
					break;
				case 17:
					sAlgRegion.sTagCfgData.nClassfiyMethod =
						int(lstInnerParam->nEnumIndex);
					break;
				case 18:
					sAlgRegion.sTagCfgData.bIsUnFold = (int)lstInnerParam->dCurValue;
					break;
				default:
					break;
				}
			}
		}
	}
	lstInnerParam = sAlgRegion.sRegionProperty.sTypeCheckParam[1].lstInnerTypeParam.begin();
	i = 0;
	if (sAlgRegion.sRegionProperty.sTypeCheckParam[1].nInnerTypeID == LB_AT_ERRSET)
	{
		int i = 0;
		for (; lstInnerParam != sAlgRegion.sRegionProperty.sTypeCheckParam[1].lstInnerTypeParam.end(); lstInnerParam++, i++)
		{
			switch (i)
			{
			case 0:
				m_CfgData.dMinErrBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
				break;
			case 1:
				m_CfgData.dMinErrLineArea = lstInnerParam->dCurValue / PARAMRATIO;
				break;
			case 2:
				m_CfgData.dMinErrFoldArea = lstInnerParam->dCurValue / PARAMRATIO;
				break;
			}
		}
	}
}

void CCheck::CopyParam(const s_ALGCheckParam* psCheckParams)
{
	std::list<s_TypeCheckParam>::const_iterator lstTypeParam;
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstTypeParam = psCheckParams->lstTypeCheckParam.begin();
	for (; lstTypeParam != psCheckParams->lstTypeCheckParam.end(); lstTypeParam++)
	{
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_STIFF_FILAMENT)
		{
			CopyStiffFilamentParam(lstTypeParam);
		}
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_LOWCONTRAST_LINE)
		{
			CopyLowCotrastLineParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_STRGCHROMA)
		{
			CopyStrgChromatismParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_TFRATE)//  [1/21/2026 iforw]  ???????
		{
			CopyCoatingRateParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_CUTEDGE)//  [1/21/2026 iforw]  ???????
		{
			CopyCutEdgeParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_IMAGEPRO)
		{
			CopyImageProParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_CAMSET)
		{
			CopyCameraParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_CAMLIBRATE)
		{
			CopyCalibrateParam(lstTypeParam);
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_ALL)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			int i = 0;
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
			{

				if (m_nAppType == 1)
				{
					if (m_nProductType == 2)
					{
						switch (i)
						{
						case 0:
							m_CfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
							break;
						
						case 1:
							m_CfgData.dToleranceBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 2:
							m_CfgData.dDynBlack = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 3:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
						case 4:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
						case 5:
							m_CfgData.dDynWhite = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 6:
							m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
							break;
						case 7:
							m_CfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						default:
							break;
						}
					}
					else
					{
						switch (i)
						{
						case 0:
							m_CfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
							break;
						case 1:
							m_CfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 2:
							m_CfgData.dToleranceBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 3:
							m_CfgData.dDynBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 4:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
						case 5:
							m_CfgData.dMinWhiteArea =
								lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 6:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
						case 7:
							m_CfgData.dDynWhite = int(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 8:
							m_CfgData.bIsCheckSilk = (int)lstInnerParam->dCurValue;
							break;
						case 9:
							m_CfgData.nLineThreshLow =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 10:
							m_CfgData.nLineThreshHigh =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 11:
							m_CfgData.dLineLength =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 12:
							m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
							break;
						case 13:
							m_CfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						default:
							break;
						}
					}
				}
				else
				{
					if (m_nProductType == 2)
					{
						switch (i)
						{

						case 0:
							m_CfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
							break;
						case 1:
							m_CfgData.dToleranceBlack = int(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 2:
							m_CfgData.dDynBlack = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 3:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
						case 4:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 5:
							m_CfgData.dDynWhite = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 6:
							m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
							break;
						case 7:
							m_CfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 8:
							m_CfgData.dMergeDis =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 9:
							m_CfgData.dErrAreaRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 10:
							m_CfgData.dErrWidRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 11:
							m_CfgData.dErrHeiRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 12:
							m_CfgData.nMergeRegionDev =
								int(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 13:
							m_CfgData.nMaxErrNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 14:
							m_CfgData.nSingleThreadNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 15:
							m_CfgData.nCheckMode =
								int(lstInnerParam->nEnumIndex);
							break;
						case 16:
							m_CfgData.nClassfiyMethod =
								int(lstInnerParam->nEnumIndex);
							break;
						case 17:
							m_CfgData.nCalibMethod = int(lstInnerParam->nEnumIndex);
							break;
						case 18:
							m_CfgData.nFrontType = int(lstInnerParam->nEnumIndex);
							break;
						case 19:
							m_CfgData.nFrontProductDiffer = (int)lstInnerParam->dCurValue;
							break;
						case 20:
							m_CfgData.nFoilGrayMin = (int)lstInnerParam->dCurValue;
							break;
						case 21:
							m_CfgData.nFoilGrayMax = (int)lstInnerParam->dCurValue;
							break;
						case 22:
							m_CfgData.bIsUnFold = (int)lstInnerParam->dCurValue;
							break;
						case 23:
							m_CfgData.bMultiThread = (int)lstInnerParam->dCurValue;
							break;
						case 24:
							m_CfgData.bSecondThreshold = (int)lstInnerParam->dCurValue;
							break;
						default:
							break;
						}
					}
					else
					{
						switch (i)
						{

						case 0:
							m_CfgData.bIsCheckBlack = (int)lstInnerParam->dCurValue;
							break;
						case 1:
							m_CfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 2:
							m_CfgData.dToleranceBlack = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 3:
							m_CfgData.dDynBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 4:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
						case 5:
							m_CfgData.dMinWhiteArea =
								lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 6:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 7:
							m_CfgData.dDynWhite = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 8:
							m_CfgData.bIsCheckSilk = (int)lstInnerParam->dCurValue;
							break;
						case 9:
							m_CfgData.nLineThreshLow =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 10:
							m_CfgData.nLineThreshHigh =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 11:
							m_CfgData.dLineLength =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 12:
							m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
							break;
						case 13:
							m_CfgData.dComPressRatio = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 14:
							m_CfgData.dMergeDis =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 15:
							m_CfgData.dErrAreaRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 16:
							m_CfgData.dErrWidRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 17:
							m_CfgData.dErrHeiRes =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 18:
							m_CfgData.nMergeRegionDev =
								int(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 19:
							m_CfgData.nMaxErrNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 20:
							m_CfgData.nSingleThreadNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 21:
							m_CfgData.nCheckMode =
								int(lstInnerParam->nEnumIndex);
							break;
						case 22:
							m_CfgData.nClassfiyMethod =
								int(lstInnerParam->nEnumIndex);
							break;
						case 23:
							m_CfgData.nFrontType = int(lstInnerParam->nEnumIndex);
							break;
						case 24:
							m_CfgData.nFrontProductDiffer = (int)lstInnerParam->dCurValue;
							break;
						case 25:
							m_CfgData.nFoilGrayMin = (int)lstInnerParam->dCurValue;
							break;
						case 26:
							m_CfgData.nFoilGrayMax = (int)lstInnerParam->dCurValue;
							break;
						case 27:
							m_CfgData.bIsUnFold = (int)lstInnerParam->dCurValue;
							break;
						case 28:
							m_CfgData.bMultiThread = (int)lstInnerParam->dCurValue;
							break;
						case 29:
							m_CfgData.bSecondThreshold = (int)lstInnerParam->dCurValue;
							break;
						default:
							break;
						}
					}
				}
			}
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_ERRSET)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			int i = 0;
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
			{
				switch (i)
				{
				case 0:
					m_CfgData.dMinErrBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 1:
					m_CfgData.dMinErrWhiteArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 2:
					m_CfgData.dMinErrLineArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 3:
					m_CfgData.dMinErrFoldArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				}
			}
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_AREA)
		{
			m_CfgData.m_vecErrRangeSet.clear();
			m_CfgData.m_vecErrRangeSet.resize(100);

			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			int i = 0;
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
			{
				if (m_sClientName == "?????")
				{
					m_CfgData.m_vecErrRangeSet[lstInnerParam->nMeasureNum].nErrType = lstInnerParam->nMeasureNum;
					if (lstInnerParam->bIsHighParam)
					{
						m_CfgData.m_vecErrRangeSet[lstInnerParam->nMeasureNum].dMax = lstInnerParam->dCurValue / PARAMRATIO;
					}
					else
					{
						m_CfgData.m_vecErrRangeSet[lstInnerParam->nMeasureNum].dMin = lstInnerParam->dCurValue / PARAMRATIO;
					}
				}
				else
				{
					switch (lstInnerParam->nMeasureNum)
					{
					case 1:
					m_CfgData.dMinErrBlackArea = lstInnerParam->dCurValue;
					break;
					case 5:
					m_CfgData.dMinErrLineArea = lstInnerParam->dCurValue;
					break;
					case 14:
					m_CfgData.dMinErrFoldArea = lstInnerParam->dCurValue;
					break;
					case 2:
					m_CfgData.dMinErrWhiteArea = lstInnerParam->dCurValue;
					break;
					case 4:
					m_CfgData.dMinErrHoleArea = lstInnerParam->dCurValue;
					break;
					case 6:
					m_CfgData.dMinErrForeignArea = lstInnerParam->dCurValue;
					break;
					case 7:
					m_CfgData.dMinErrGlueBlockArea = lstInnerParam->dCurValue;
					break;
					case 8:
					m_CfgData.dMinErrDushArea = lstInnerParam->dCurValue;
					break;
					case 11:
					m_CfgData.dMinErrPotHoleArea = lstInnerParam->dCurValue;
					break;
					case 12:
					m_CfgData.dMinErrChromaticsPotArea = lstInnerParam->dCurValue;
					break;
					case 13:
					m_CfgData.dMinErrBlueDotArea = lstInnerParam->dCurValue;
					break;
					case 3:
					m_CfgData.dMinErrBumpDotArea = lstInnerParam->dCurValue;
					break;
					case 15:
					m_CfgData.dMinErrStreakArea = lstInnerParam->dCurValue;
					break;
					case 16:
					m_CfgData.dMinErrLacerationsArea = lstInnerParam->dCurValue;
					break;
					case 17:
					m_CfgData.dMinBlackLineArea = lstInnerParam->dCurValue;
					break;
					default:
					break;
					}
				}
			}
		}
	}
}
//?????????
s_Status CCheck::GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType)
{
	//??y???????????
	CString  strFileName;
	strFileName.Format("%s\\AtmFabricsDetectPara.ini", m_strTaskPath);
	char cValue[100];
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = m_nAlgType;

	CString strCn=" ";
	sTypeParam.nInnerTypeID = LB_AT_ALL;
	
	
	sprintf_s(sTypeParam.cInnerTypeName, "???????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn).GetBuffer());
	sTypeParam.lstInnerTypeParam.clear();

	if (nAppType == 1)
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?????", "30", cValue, 255, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?????", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01* PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "?????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "??????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = FALSE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "7", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = TRUE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "15", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "???");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø??????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "0", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 2;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø???????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?????", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?????", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			
			sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "?????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "255", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "??????", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));

			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = FALSE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "7", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = TRUE;
			GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "15", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}


		sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 2;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø???????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm2/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????", "0.01", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????", "0.01", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.01", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		sprintf_s(sInnerTypeParam.cParamName, "∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "??");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "??");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "???????????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩƒ£ ?");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;

		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;

		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "??????");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[2].nindex = 2;

		
		
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[3].nindex = 3;

		
		
		sprintf_s(sInnerTypeParam.sEnum[3].cName, "????????");
		strCn.Format("%s", sInnerTypeParam.sEnum[3].cName);
		sprintf_s(sInnerTypeParam.sEnum[3].cName, m_cLanguage.GetLanguage(strCn));
		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩƒ£ ?", "0", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam = sInnerTypeParamClassfiy;
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;

		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "???????");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;

		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "Caf?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[2].nindex = 2;

		
		
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "Hal?????");
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));
		GetPrivateProfileString("??????", "??????", "2", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		//  [11/18/2022 zhaoliang]???????????
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex = 0;
		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????ÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
		sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;
		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "ÔøΩÔøΩ?ÔøΩÔøΩ?ÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
		sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????ÔøΩÔøΩ?");
		
		strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
		sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

		GetPrivateProfileString("??????", "??????", "1", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		if (m_nProductType == 2)
		{
			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 2;
			sInnerTypeParam.nEnumIndex = 0;
			sInnerTypeParam.sEnum[0].nindex = 0;
			
			
			
			sprintf_s(sInnerTypeParam.sEnum[0].cName, "????");
			strCn.Format("%s",sInnerTypeParam.sEnum[0].cName);
			sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
			sInnerTypeParam.sEnum[1].nindex = 1;
			
			
			
			sprintf_s(sInnerTypeParam.sEnum[1].cName, "?????");
			strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
			sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));
			GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFileName);
			sInnerTypeParam.nEnumIndex = atoi(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			sprintf_s(sInnerTypeParam.cParamName, "?????????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "?????????", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "???????", "0", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "dn");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("??????", "???????", "255", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "?????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

	if (m_nProductType == 2 && m_nClassfiyMethod == 2)
	{
		//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??????
		sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
		
		CString strChinese;
		sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
		sTypeParam.lstInnerTypeParam.clear();
		if (m_vecErrorType.size() > 0)
		{
			for (int i = 0; i < m_vecErrorType.size(); i++)
			{
				if(m_sClientName == "?????")
				{
					sprintf_s(sInnerTypeParam.cParamUnit, "mm");
					sprintf_s(sInnerTypeParam.cRelationParamName, "");
					if (m_vecErrorType[i].bIsJudgeDX)
					{
						sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName,  "S-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						//  [3/18/2023 zhaoliang]???????????
						sprintf_s(sInnerTypeParam.cRelationParamName, "??%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cRelationParamName,  "B-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}

						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
						sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = FALSE;
						GetPrivateProfileString("??????", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFileName);
						sInnerTypeParam.dCurValue = atof(cValue);
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);



						sprintf_s(sInnerTypeParam.cParamName, "??%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName, "B-%s", m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						//  [3/18/2023 zhaoliang]???????????
						sprintf_s(sInnerTypeParam.cRelationParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName,  "S-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = MAXSIZE * PARAMRATIO;
						sInnerTypeParam.dCurValue = MAXSIZE * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = TRUE;

						GetPrivateProfileString("??????", m_vecErrorType[i].strErrorType, "10000", cValue, 100, strFileName);
						sInnerTypeParam.dCurValue = atof(cValue);
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
					}
					else
					{
						sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}

						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
						sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = FALSE;
						GetPrivateProfileString("??????", m_vecErrorType[i].strErrorType, "0.5", cValue, 100, strFileName);
						sInnerTypeParam.dCurValue = atof(cValue);
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
					}
				}
				else
				{
					if (m_vecErrorType[i].nJudgeType == 1)
					{
						sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
					}
					else if (m_vecErrorType[i].nJudgeType == 2)
					{
						sprintf_s(sInnerTypeParam.cParamUnit, "mm");
					}

					sprintf_s(sInnerTypeParam.cParamName,  m_vecErrorType[i].strErrorType);
					if(m_cLanguage.m_nLanguage>0)
					{
						sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
					}
					sInnerTypeParam.nTypeFlag = 1;
					sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
					sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
					sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
					sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
					sInnerTypeParam.bIsHighParam = FALSE;
					GetPrivateProfileString("??????", m_vecErrorType[i].strErrorType, "0.5", cValue, 100, strFileName);
					sInnerTypeParam.dCurValue = atof(cValue);
					//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
					sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
					sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
				}
			}
		}


		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	else
	{
		//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
		sTypeParam.nInnerTypeID = LB_AT_ERRSET;
		
		
		sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????");
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
		sTypeParam.lstInnerTypeParam.clear();

		//  [5/25/2017 zhaoliang]??????????????ÔøΩÔøΩ??????ÔøΩÔøΩ?????????????
		sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.3", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 10000 * PARAMRATIO;
		GetPrivateProfileString("??????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	if (m_sClientName == "???????")
	{
		GetStiffFilamentParam(psCheckParams->lstTypeCheckParam, strFileName);
	}

	if (m_sClientName == "???????"|| m_sClientName == "???????"|| m_sClientName == "???????")
	{
		GetLowCotrastLineParam(psCheckParams->lstTypeCheckParam, strFileName);
	}

	//  [11/5/2023 zhaoliang]???????????
	GetStrgChromatismParamParam(psCheckParams->lstTypeCheckParam, strFileName);

	//  [3/17/2023 zhaoliang]?????????????
	GetImageProParam(psCheckParams->lstTypeCheckParam, strFileName);

	//  [1/21/2026 iforw]???????????
	GetCoatingRateParam(psCheckParams->lstTypeCheckParam, strFileName);

	//  [4/1/2026 iforw]??????ÔøΩÔøΩ????????
	GetCutEdgeParam(psCheckParams->lstTypeCheckParam, strFileName);

	//  [3/28/2023 zhaoliang]?????ÔøΩÔøΩ???????
	GetCameraParam(psCheckParams->lstTypeCheckParam, m_strCamSetFile);

	//  [4/13/2023 zhaoliang]?????ÔøΩÔøΩ??????
	//GetCalibrateParam(psCheckParams->lstTypeCheckParam);


	CopyParam(psCheckParams);
	return m_sStatus;
}

void CCheck::ReadStiffFilamentParam(CString strFileName)
{
	char cValue[100];
	GetPrivateProfileString("??????", "???????", "3", cValue, 100, strFileName);
	m_sStiffFilamentParam.nMinMeanRange = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "??????", "10", cValue, 100, strFileName);
	m_sStiffFilamentParam.nTresh = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "????????", "0", cValue, 100, strFileName);
	m_sStiffFilamentParam.bBackLight = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "??????????", "50", cValue, 100, strFileName);
	m_sStiffFilamentParam.nThrehBackLight = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "??????????", "51", cValue, 100, strFileName);
	m_sStiffFilamentParam.nMergeDis = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "??????", "0", cValue, 100, strFileName);
	m_sStiffFilamentParam.bCheckStiffFilament = atoi(cValue) * PARAMRATIO;
}
//  [4/15/2023 zhaoliang]???????????
void CCheck::ReadLowCotrastLineParam(CString strFileName)
{
	char cValue[100];
	GetPrivateProfileString("??????????", "??????????", "0", cValue, 100, strFileName);
	m_sLowCotrastLineParam.bCheckLowCotrastLine = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "?????????", "21", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nMeanMaskSize = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "?????????", "3", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nMedianMaskSize = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "???????????", "7", cValue, 100, strFileName);
	m_sLowCotrastLineParam.dEnFactor = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "???????mask???", "31", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nEnMaskSize = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "??????", "28", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nTresh = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "??????????", "51", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nHXMergeDis = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "Rb???", "6", cValue, 100, strFileName);
	m_sLowCotrastLineParam.dQHXRbThresh = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "?????????", "2", cValue, 100, strFileName);
	m_sLowCotrastLineParam.dQHXStructFactorThresh = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "?????", "4", cValue, 100, strFileName);
	m_sLowCotrastLineParam.nThreadNum = atoi(cValue) * PARAMRATIO;
}
//  [3/17/2023 zhaoliang]????????halcon???????
BOOL CCheck::ConvertStiffFilamentParam2Dict(s_StiffFilamentParam sStiffFilamentParam, HTuple &hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "???????", sStiffFilamentParam.nMinMeanRange);
		SetDictTuple(hv_Dict, "??????", sStiffFilamentParam.nTresh);
		SetDictTuple(hv_Dict, "????????", sStiffFilamentParam.bBackLight);
		SetDictTuple(hv_Dict, "??????????", sStiffFilamentParam.nThrehBackLight);
		SetDictTuple(hv_Dict, "??????????", sStiffFilamentParam.nMergeDis);
		SetDictTuple(hv_Dict, "??????", sStiffFilamentParam.bCheckStiffFilament);
	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertStiffFilamentParam2Dict():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertStiffFilamentParam2Dict()-??");
	}
}
//  [3/17/2023 zhaoliang]???halcon????????????
BOOL CCheck::ConvertDict2StiffFilamentParam(HTuple hv_Dict, s_StiffFilamentParam &sStiffFilamentParam)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "???????", &hv_Value);
		sStiffFilamentParam.nMinMeanRange = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??????", &hv_Value);
		sStiffFilamentParam.nTresh = hv_Value[0].I();
		GetDictTuple(hv_Dict, "????????", &hv_Value);
		sStiffFilamentParam.bBackLight = hv_Value[0].D();
		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sStiffFilamentParam.nThrehBackLight = hv_Value[0].D();
		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sStiffFilamentParam.nMergeDis = hv_Value[0].D();
		GetDictTuple(hv_Dict, "??????", &hv_Value);
		sStiffFilamentParam.bCheckStiffFilament = hv_Value[0].D();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2StiffFilamentParam():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2StiffFilamentParam()-??");
	}
}
BOOL CCheck::ConvertLowCotrastLineParam2Dict(s_LowCotrastLineParam sLowCotrastLineParam, HTuple &hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "??????????", sLowCotrastLineParam.bCheckLowCotrastLine);
		SetDictTuple(hv_Dict, "?????????", sLowCotrastLineParam.nMeanMaskSize);
		SetDictTuple(hv_Dict, "?????????", sLowCotrastLineParam.nMedianMaskSize);
		SetDictTuple(hv_Dict, "???????????", sLowCotrastLineParam.dEnFactor);
		SetDictTuple(hv_Dict, "???????mask???", sLowCotrastLineParam.nEnMaskSize);
		SetDictTuple(hv_Dict, "??????", sLowCotrastLineParam.nTresh);
		SetDictTuple(hv_Dict, "??????????", sLowCotrastLineParam.nHXMergeDis);
		SetDictTuple(hv_Dict, "Rb???", sLowCotrastLineParam.dQHXRbThresh);
		SetDictTuple(hv_Dict, "?????????", sLowCotrastLineParam.dQHXStructFactorThresh);
		SetDictTuple(hv_Dict, "?????", sLowCotrastLineParam.nThreadNum);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertLowCotrastLineParam2Dict():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertLowCotrastLineParam2Dict()-??");
	}
}
BOOL CCheck::ConvertDict2LowCotrastLineParam(HTuple hv_Dict, s_LowCotrastLineParam &sLowCotrastLineParam)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sLowCotrastLineParam.bCheckLowCotrastLine = hv_Value[0].I();
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sLowCotrastLineParam.nMeanMaskSize = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????????", &hv_Value);
		sLowCotrastLineParam.dEnFactor = hv_Value[0].D();
		GetDictTuple(hv_Dict, "???????mask???", &hv_Value);
		sLowCotrastLineParam.nEnMaskSize = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??????", &hv_Value);
		sLowCotrastLineParam.nTresh = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sLowCotrastLineParam.nHXMergeDis = hv_Value[0].D();
		GetDictTuple(hv_Dict, "Rb???", &hv_Value);
		sLowCotrastLineParam.dQHXRbThresh = hv_Value[0].D();
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sLowCotrastLineParam.dQHXStructFactorThresh = hv_Value[0].D();
		GetDictTuple(hv_Dict, "?????", &hv_Value);
		sLowCotrastLineParam.nThreadNum = hv_Value[0].D();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2LowCotrastLineParam():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2LowCotrastLineParam()-??");
	}
}
//  [3/17/2023 zhaoliang]????????????
void CCheck::ReadImageProParam(CString strFileName)
{
	char cValue[100];
	GetPrivateProfileString("??????", "???????????ÔøΩÔøΩ??", "0", cValue, 100, strFileName);
	m_sImageProc.bCorNonUniform = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFileName);
	m_sImageProc.bEnContrast = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "???????????", "5", cValue, 100, strFileName);
	m_sImageProc.dEnFactor = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "????mask???", "21", cValue, 100, strFileName);
	m_sImageProc.nEnMaskSize = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "????????????", "51", cValue, 100, strFileName);
	m_sImageProc.bStrongCorner = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "HDR???", "0", cValue, 100, strFileName);
	m_sImageProc.bSendHDRImage = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "HDR???", "0", cValue, 100, strFileName);
	m_sImageProc.nHDRProType = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "HDR????", "1", cValue, 100, strFileName);
	m_sImageProc.dErrEnFactor = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFileName);
	m_sImageProc.nRGBtype = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "????????", "0", cValue, 100, strFileName);
	m_sImageProc.bBackPro = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFileName);
	m_sImageProc.nBackProtype = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFileName);
	m_sImageProc.bIsSendImage2Sys = atoi(cValue) * PARAMRATIO;
}
//  [3/17/2023 zhaoliang]????????halcon???????
BOOL CCheck::ConvertImageProParam2Dict(s_ImageProc sImageProc, HTuple &hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "???????????ÔøΩÔøΩ??", sImageProc.bCorNonUniform);
		SetDictTuple(hv_Dict, "???????????", sImageProc.bEnContrast);
		SetDictTuple(hv_Dict, "???????????", sImageProc.dEnFactor);
		SetDictTuple(hv_Dict, "????mask???", sImageProc.nEnMaskSize);
		SetDictTuple(hv_Dict, "????????????", sImageProc.bStrongCorner);
		SetDictTuple(hv_Dict, "HDR???", sImageProc.bSendHDRImage);
		SetDictTuple(hv_Dict, "HDR???", sImageProc.nHDRProType);
		SetDictTuple(hv_Dict, "HDR????", sImageProc.dErrEnFactor);
		SetDictTuple(hv_Dict, "?????????", sImageProc.nRGBtype);
		SetDictTuple(hv_Dict, "????????", sImageProc.bSendHDRImage);
		SetDictTuple(hv_Dict, "???????????", sImageProc.nHDRProType);
		SetDictTuple(hv_Dict, "???????", sImageProc.nHDRProType);
	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertImageProParam2Hidt():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertImageProParam2Hidt()-??");
	}
}
//  [3/17/2023 zhaoliang]???halcon????????????
BOOL CCheck::ConvertDict2ImageProParam(HTuple hv_Dict, s_ImageProc &sImageProc)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "???????????ÔøΩÔøΩ??", &hv_Value);
		sImageProc.bCorNonUniform = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????????", &hv_Value);
		sImageProc.bEnContrast = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????????", &hv_Value);
		sImageProc.dEnFactor = hv_Value[0].D();
		GetDictTuple(hv_Dict, "????mask???", &hv_Value);
		sImageProc.nEnMaskSize = hv_Value[0].D();
		GetDictTuple(hv_Dict, "????????????", &hv_Value);
		sImageProc.bStrongCorner = hv_Value[0].D();
		GetDictTuple(hv_Dict, "HDR???", &hv_Value);
		sImageProc.bSendHDRImage = hv_Value[0].D();
		GetDictTuple(hv_Dict, "HDR???", &hv_Value);
		sImageProc.nHDRProType = hv_Value[0].I();
		GetDictTuple(hv_Dict, "HDR????", &hv_Value);
		sImageProc.dErrEnFactor = hv_Value[0].D();
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sImageProc.nRGBtype = hv_Value[0].I();
		GetDictTuple(hv_Dict, "????????", &hv_Value);
		sImageProc.bBackPro = hv_Value[0].D();
		GetDictTuple(hv_Dict, "???????????", &hv_Value);
		sImageProc.nBackProtype = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????", &hv_Value);
		sImageProc.bIsSendImage2Sys = hv_Value[0].I();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2ImageProParam():" + strP + strE;
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2ImageProParam()-??");
	}
}
//[2/22/2023 ZhangD]
void CCheck::GetStiffFilamentParam(std::list<s_TypeCheckParam> &lstTypeCheckParam, CString strFileName)
{
	//?????????????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_DEFECT_STIFF_FILAMENT;
	sprintf_s(sTypeParam.cInnerTypeName, "??????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "Pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 3 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 31 * PARAMRATIO;
	GetPrivateProfileString("??????", "???????", "3", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "dn");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 2 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
	GetPrivateProfileString("??????", "??????", "10", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "dn");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 2 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 200 * PARAMRATIO;
	GetPrivateProfileString("??????", "??????????", "50", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "Pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 3 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 101 * PARAMRATIO;
	GetPrivateProfileString("??????", "??????????", "51", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "??????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::GetStrgChromatismParamParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName)
{
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_DEFECT_STRGCHROMA;
	sprintf_s(sTypeParam.cInnerTypeName, "??????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("?????????", "?????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.25", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.25", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 9999 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "100", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 9999 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "100", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??????????", "13", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("?????????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.35", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("?????????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.35", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 9999 * PARAMRATIO;
	GetPrivateProfileString("?????????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "500", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 9999 * PARAMRATIO;
	GetPrivateProfileString("?????????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "500", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("?????????", "?????????", "11", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??????????", "30", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", "10", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", "10", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 10 * PARAMRATIO;
	GetPrivateProfileString("?????????", "?????", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::ReadStrgChromatismParam(CString strFileName)
{
	char cValue[100];
	CString strKey;

	GetPrivateProfileString("?????????", "?????????", "0", cValue, 100, strFileName);
	m_sStrgChromatismParam.bCheckStrgChromatism= atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.25", cValue, 100, strFileName);
	m_sStrgChromatismParam.dWeightDark = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.25", cValue, 100, strFileName);
	m_sStrgChromatismParam.dWeightLight = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "100", cValue, 100, strFileName);
	m_sStrgChromatismParam.dAreaDark = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "100", cValue, 100, strFileName);
	m_sStrgChromatismParam.dAreaLight = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", "10", cValue, 100, strFileName);
	m_sStrgChromatismParam.nMaxNumDark = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", "10", cValue, 100, strFileName);
	m_sStrgChromatismParam.nMaxNumLight = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??????????", "13", cValue, 100, strFileName);
	m_sStrgChromatismParam.dJHEmpScale = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.35", cValue, 100, strFileName);
	m_sStrgChromatismParam.dJHWeightDark = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.35", cValue, 100, strFileName);
	m_sStrgChromatismParam.dJHWeightLight = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "500", cValue, 100, strFileName);
	m_sStrgChromatismParam.dJHAreaDark = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", "500", cValue, 100, strFileName);
	m_sStrgChromatismParam.dJHAreaLight = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "?????????", "11", cValue, 100, strFileName);
	m_sStrgChromatismParam.nJHMergeDis = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "??????????", "30", cValue, 100, strFileName);
	m_sStrgChromatismParam.nJHZoom = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("?????????", "?????", "1", cValue, 100, strFileName);
	m_sStrgChromatismParam.nThreadNum = atoi(cValue) * PARAMRATIO;

}
//  [11/5/2023 zhaoliang]????????halcon???????
BOOL CCheck::ConvertStrgChromatismaram2Dict(s_StrgChromatismParam sStrgChromatismParam, HTuple &hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "?????????", sStrgChromatismParam.bCheckStrgChromatism);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", sStrgChromatismParam.dWeightDark);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", sStrgChromatismParam.dWeightLight);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", sStrgChromatismParam.dAreaDark);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", sStrgChromatismParam.dAreaLight);

		SetDictTuple(hv_Dict, "??????????", sStrgChromatismParam.dJHEmpScale);
		SetDictTuple(hv_Dict, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", sStrgChromatismParam.dJHWeightDark);
		SetDictTuple(hv_Dict, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", sStrgChromatismParam.dJHWeightLight);
		SetDictTuple(hv_Dict, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", sStrgChromatismParam.dJHAreaDark);
		SetDictTuple(hv_Dict, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", sStrgChromatismParam.dJHAreaLight);
		SetDictTuple(hv_Dict, "?????????", sStrgChromatismParam.nJHMergeDis);
		SetDictTuple(hv_Dict, "??????????", sStrgChromatismParam.nJHZoom);

		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", sStrgChromatismParam.nMaxNumDark);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", sStrgChromatismParam.nMaxNumLight);
		SetDictTuple(hv_Dict, "?????", sStrgChromatismParam.nThreadNum);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertStrgChromatismaram2Dict():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertImageProParam2Hidt()-??");
	}
}
BOOL CCheck::ConvertDict2StrgChromatism(HTuple hv_Dict, s_StrgChromatismParam &sStrgChromatismParam)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sStrgChromatismParam.bCheckStrgChromatism = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", &hv_Value);
		sStrgChromatismParam.dWeightDark = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", &hv_Value);
		sStrgChromatismParam.dWeightLight = hv_Value[0].D();
		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", &hv_Value);
		sStrgChromatismParam.dAreaDark = hv_Value[0].D();
		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", &hv_Value);
		sStrgChromatismParam.dAreaLight = hv_Value[0].D();

		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sStrgChromatismParam.dJHEmpScale = hv_Value[0].I();
		GetDictTuple(hv_Dict, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", &hv_Value);
		sStrgChromatismParam.dJHWeightDark = hv_Value[0].I();
		GetDictTuple(hv_Dict, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", &hv_Value);
		sStrgChromatismParam.dJHWeightLight = hv_Value[0].D();
		GetDictTuple(hv_Dict, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", &hv_Value);
		sStrgChromatismParam.dJHAreaDark = hv_Value[0].D();
		GetDictTuple(hv_Dict, "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????", &hv_Value);
		sStrgChromatismParam.dJHAreaLight = hv_Value[0].D();
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sStrgChromatismParam.nJHMergeDis = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??????????", &hv_Value);
		sStrgChromatismParam.nJHZoom = hv_Value[0].I();

		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", &hv_Value);
		sStrgChromatismParam.nMaxNumDark = hv_Value[0].I();
		GetDictTuple(hv_Dict, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", &hv_Value);
		sStrgChromatismParam.nMaxNumLight = hv_Value[0].I();
		GetDictTuple(hv_Dict, "?????", &hv_Value);
		sStrgChromatismParam.nThreadNum = hv_Value[0].I();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2StrgChromatism():" + strP + strE;
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2StrgChromatism()-??");
	}
}
void CCheck::CopyStrgChromatismParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{

		switch (i)
		{
		case 0:
			m_sStrgChromatismParam.bCheckStrgChromatism = (int)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sStrgChromatismParam.dWeightDark = lstInnerParam->dCurValue;
			break;
		case 2:
			m_sStrgChromatismParam.dWeightLight = lstInnerParam->dCurValue;
			break;
		case 3:
			m_sStrgChromatismParam.dAreaDark = lstInnerParam->dCurValue;
			break;
		case 4:
			m_sStrgChromatismParam.dAreaLight = lstInnerParam->dCurValue;
			break;

		case 5:
			m_sStrgChromatismParam.dJHEmpScale = lstInnerParam->dCurValue;
			break;
		case 6:
			m_sStrgChromatismParam.dJHWeightDark = lstInnerParam->dCurValue;
			break;
		case 7:
			m_sStrgChromatismParam.dJHWeightLight = lstInnerParam->dCurValue;
			break;
		case 8:
			m_sStrgChromatismParam.dJHAreaDark = lstInnerParam->dCurValue;
			break;
		case 9:
			m_sStrgChromatismParam.dJHAreaLight = lstInnerParam->dCurValue;
			break;
		case 10:
			m_sStrgChromatismParam.nJHMergeDis = (int)lstInnerParam->dCurValue;
			break;
		case 11:
			m_sStrgChromatismParam.nJHZoom = (int)lstInnerParam->dCurValue;
			break;
		case 12:
			m_sStrgChromatismParam.nMaxNumDark = (int)lstInnerParam->dCurValue;
			break;
		case 13:
			m_sStrgChromatismParam.nMaxNumLight = (int)lstInnerParam->dCurValue;
			break;
		case 14:
			m_sStrgChromatismParam.nThreadNum = (int)lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}
//  [4/15/2023 zhaoliang]??????????????
void CCheck::GetLowCotrastLineParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName)
{
	//????????????????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_DEFECT_LOWCONTRAST_LINE;
	sprintf_s(sTypeParam.cInnerTypeName, "???????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????????", "??????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "Pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 101 * PARAMRATIO;
	GetPrivateProfileString("??????????", "?????????", "21", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "Pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 101 * PARAMRATIO;
	GetPrivateProfileString("??????????", "?????????", "3", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "dn");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 15 * PARAMRATIO;
	GetPrivateProfileString("??????????", "???????????", "7", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????mask???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 2 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 300 * PARAMRATIO;
	GetPrivateProfileString("??????????", "???????mask???", "31", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "dn");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 2 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 300 * PARAMRATIO;
	GetPrivateProfileString("??????????", "??????", "28", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("??????????", "??????????", "51", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "Rb???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("??????????", "Rb???", "6", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("??????????", "?????????", "2", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 20 * PARAMRATIO;
	GetPrivateProfileString("??????????", "?????", "4", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	lstTypeCheckParam.push_back(sTypeParam);
}
//  [3/17/2023 zhaoliang]?????????????
void CCheck::GetImageProParam(std::list<s_TypeCheckParam> &lstTypeCheckParam, CString strFileName)
{
	//????????????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_IMAGEPRO;
	sprintf_s(sTypeParam.cInnerTypeName, "?????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????????ÔøΩÔøΩ??");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "???????????ÔøΩÔøΩ??", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
	GetPrivateProfileString("??????", "???????????", "5", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????mask???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 2 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 500 * PARAMRATIO;
	GetPrivateProfileString("??????", "????mask???", "21", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "????????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "HDR???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "HDR???", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	//  [3/18/2023 zhaoliang]
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "HDR???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 2;
	sInnerTypeParam.sEnum[0].nindex = 0;

	sprintf_s(sInnerTypeParam.sEnum[0].cName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
	strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
	sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
	sInnerTypeParam.sEnum[1].nindex = 1;

	sprintf_s(sInnerTypeParam.sEnum[1].cName, "?????");
	strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
	sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[2].nindex = 2;
	sprintf_s(sInnerTypeParam.sEnum[2].cName, "???????");
	strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
	sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

	GetPrivateProfileString("??????", "HDR???", "0", cValue, 100, strFileName);
	sInnerTypeParam.nEnumIndex = atoi(cValue);
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "HDR????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
	GetPrivateProfileString("??????", "HDR????", "1.3", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 2;
	sInnerTypeParam.sEnum[0].nindex = 0;

	sprintf_s(sInnerTypeParam.sEnum[0].cName, "??");
	strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
	sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));
	sInnerTypeParam.sEnum[1].nindex = 1;

	sprintf_s(sInnerTypeParam.sEnum[1].cName, "??");
	strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
	sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[2].nindex = 2;
	sprintf_s(sInnerTypeParam.sEnum[2].cName, "??");
	strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
	sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[3].nindex = 3;
	sprintf_s(sInnerTypeParam.sEnum[3].cName, "???");
	strCn.Format("%s", sInnerTypeParam.sEnum[3].cName);
	sprintf_s(sInnerTypeParam.sEnum[3].cName, m_cLanguage.GetLanguage(strCn));

	GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.nEnumIndex = atoi(cValue);
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	//  [11/29/2023 zhaoliang]???????????
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	//  [3/18/2023 zhaoliang]
	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 2;

	sInnerTypeParam.sEnum[0].nindex = 0;
	sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????????");
	strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
	sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[1].nindex = 1;
	sprintf_s(sInnerTypeParam.sEnum[1].cName, "??????????");
	strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
	sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[2].nindex = 2;
	sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????????");
	strCn.Format("%s", sInnerTypeParam.sEnum[2].cName);
	sprintf_s(sInnerTypeParam.sEnum[2].cName, m_cLanguage.GetLanguage(strCn));

	GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.nEnumIndex = atoi(cValue);
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	lstTypeCheckParam.push_back(sTypeParam);
}
/************************************************?????***********************************************/
void CCheck::GetCoatingRateParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName)
{
	//?????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_DEFECT_TFRATE;
	sprintf_s(sTypeParam.cInnerTypeName, "?????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("??????????", "?????????", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
	GetPrivateProfileString("??????????", "???????", "10", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩ??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
	sInnerTypeParam.dMinValue =0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("??????????", "??ÔøΩÔøΩ??????", "0.1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::ReadCoatingRateParam(CString strFileName)
{
	char cValue[100];
	GetPrivateProfileString("??????????", "?????????", "0", cValue, 100, strFileName);
	m_sCoatingRateParam.bCheckTRate = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "???????", "0", cValue, 100, strFileName);
	m_sCoatingRateParam.nTFnum = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("??????????", "??ÔøΩÔøΩ??????", "0.1", cValue, 100, strFileName);
	m_sCoatingRateParam.dMinRate = atof(cValue) * PARAMRATIO;
}
//  [1/20/2026 iforw]????????halcon???????
BOOL CCheck::ConvertCoatingRateParam2Dict(s_CoatingRateParam sCoatingRateParam, HTuple& hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "?????????", sCoatingRateParam.bCheckTRate);
		SetDictTuple(hv_Dict, "???????", sCoatingRateParam.nTFnum);
		SetDictTuple(hv_Dict, "??ÔøΩÔøΩ??????", sCoatingRateParam.dMinRate);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertImageProParam2Hidt():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertCoatingRateParam2Dict()-??");
	}
}
//  [1/20/2026 iforw]???halcon????????????
BOOL CCheck::ConvertDict2CoatingRateParam(HTuple hv_Dict, s_CoatingRateParam& sCoatingRateParam)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "?????????", &hv_Value);
		sCoatingRateParam.bCheckTRate = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????", &hv_Value);
		sCoatingRateParam.nTFnum = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????????", &hv_Value);
		sCoatingRateParam.dMinRate = hv_Value[0].D();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2ImageProParam():" + strP + strE;
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2ImageProParam()-??");
	}
}
void CCheck::CopyCoatingRateParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		switch (i)
		{
		case 0:
			m_sCoatingRateParam.bCheckTRate = (int)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sCoatingRateParam.nTFnum = (int)lstInnerParam->dCurValue;
			break;
		case 2:
			m_sCoatingRateParam.dMinRate = lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}

//  [4/1/2026 iforw]???ÔøΩÔøΩ?????
void CCheck::GetCutEdgeParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName)
{
	//?????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_DEFECT_CUTEDGE;
	sprintf_s(sTypeParam.cInnerTypeName, "???ÔøΩÔøΩ?????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩ??ÔøΩÔøΩ???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 4;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???ÔøΩÔøΩ??ÔøΩÔøΩ???", "0", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 500 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "20", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 200 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???????", "50", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "??????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 200 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "??????", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	s_InnerTypeParam sInnerTypeParamTmp;
	sInnerTypeParam = sInnerTypeParamTmp;

	sprintf_s(sInnerTypeParam.cParamName, "???????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 2;

	sInnerTypeParam.sEnum[0].nindex = 0;
	sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????????");
	strCn.Format("%s", sInnerTypeParam.sEnum[0].cName);
	sprintf_s(sInnerTypeParam.sEnum[0].cName, m_cLanguage.GetLanguage(strCn));

	sInnerTypeParam.sEnum[1].nindex = 1;
	sprintf_s(sInnerTypeParam.sEnum[1].cName, "???????");
	strCn.Format("%s", sInnerTypeParam.sEnum[1].cName);
	sprintf_s(sInnerTypeParam.sEnum[1].cName, m_cLanguage.GetLanguage(strCn));


	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???????", "0", cValue, 100, strFileName);
	sInnerTypeParam.nEnumIndex = int(atof(cValue));

	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "8", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "8", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "10", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩ????ÔøΩÔøΩ???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "pix");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?ÔøΩÔøΩ????ÔøΩÔøΩ???", "5", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩ?????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?ÔøΩÔøΩ?????", "9", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "????????");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.0001 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	if (sInnerTypeParam.dCurValue == 1)
	{
		sInnerTypeParam.dCurValue=m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
	}
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????ÔøΩÔøΩ???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????ÔøΩÔøΩ???", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????????ÔøΩÔøΩ???");
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 1000 * PARAMRATIO;
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????ÔøΩÔøΩ???", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::ReadCutEdgeParam(CString strFileName)
{
	char cValue[100];
	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???ÔøΩÔøΩ??ÔøΩÔøΩ???", "0", cValue, 100, strFileName);
	m_sCutEdgeParam.bRemoveCutEdge = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "0", cValue, 100, strFileName);
	m_sCutEdgeParam.nZoomHeight = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???????", "50", cValue, 100, strFileName);
	m_sCutEdgeParam.nMeanMaskWidth = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "??????", "1", cValue, 100, strFileName);
	m_sCutEdgeParam.nMeanMaskHeight = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???????", "0", cValue, 100, strFileName);
	m_sCutEdgeParam.nCheckType = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "8", cValue, 100, strFileName);
	m_sCutEdgeParam.nLightThresh = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "8", cValue, 100, strFileName);
	m_sCutEdgeParam.nDarkThresh = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????", "1", cValue, 100, strFileName);
	m_sCutEdgeParam.nOpeningH = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "10", cValue, 100, strFileName);
	m_sCutEdgeParam.nOpeningV = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?ÔøΩÔøΩ????ÔøΩÔøΩ???", "5", cValue, 100, strFileName);
	m_sCutEdgeParam.nCutEdgeW = atoi(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?ÔøΩÔøΩ?????", "9", cValue, 100, strFileName);
	m_sCutEdgeParam.nCutNum = atoi(cValue) * PARAMRATIO;


	GetPrivateProfileString("???ÔøΩÔøΩ????????", "????????", "1", cValue, 100, strFileName);
	m_sCutEdgeParam.dHRes = atof(cValue) * PARAMRATIO;
	if (m_sCutEdgeParam.dHRes==1)
	{
		m_sCutEdgeParam.dHRes = m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
	}


	GetPrivateProfileString("???ÔøΩÔøΩ????????", "???ÔøΩÔøΩ???", "1", cValue, 100, strFileName);
	m_sCutEdgeParam.dCutWidth = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????ÔøΩÔøΩ???", "50", cValue, 100, strFileName);
	m_sCutEdgeParam.dLSideWidth = atof(cValue) * PARAMRATIO;

	GetPrivateProfileString("???ÔøΩÔøΩ????????", "?????????ÔøΩÔøΩ???", "50", cValue, 100, strFileName);
	m_sCutEdgeParam.dRSideWidth = atof(cValue) * PARAMRATIO;


}
//  [4/1/2026 iforw]????????halcon???????
BOOL CCheck::ConvertCutEdgeParam2Dict(s_CutEdgeParam sCutEdgeParam, HTuple& hv_Dict)
{
	try
	{
		CreateDict(&hv_Dict);
		SetDictTuple(hv_Dict, "???ÔøΩÔøΩ??ÔøΩÔøΩ???", sCutEdgeParam.bRemoveCutEdge);
		SetDictTuple(hv_Dict, "—πÔøΩÔøΩÔøΩÔøΩÔø??????", sCutEdgeParam.nZoomHeight);
		SetDictTuple(hv_Dict, "???????", sCutEdgeParam.nMeanMaskWidth);
		SetDictTuple(hv_Dict, "??????", sCutEdgeParam.nMeanMaskHeight);
		SetDictTuple(hv_Dict, "???????", sCutEdgeParam.nCheckType);
		SetDictTuple(hv_Dict, "????????", sCutEdgeParam.nLightThresh);
		SetDictTuple(hv_Dict, "????????", sCutEdgeParam.nDarkThresh);
		SetDictTuple(hv_Dict, "?????????", sCutEdgeParam.nOpeningH);
		SetDictTuple(hv_Dict, "?????????", sCutEdgeParam.nOpeningV);
		SetDictTuple(hv_Dict, "?ÔøΩÔøΩ????ÔøΩÔøΩ???", sCutEdgeParam.nCutEdgeW);

		SetDictTuple(hv_Dict, "?ÔøΩÔøΩ?????", sCutEdgeParam.nCutNum);
		SetDictTuple(hv_Dict, "????????", sCutEdgeParam.dHRes);
		SetDictTuple(hv_Dict, "???ÔøΩÔøΩ???", sCutEdgeParam.dCutWidth);
		SetDictTuple(hv_Dict, "?????????ÔøΩÔøΩ???", sCutEdgeParam.dLSideWidth);
		SetDictTuple(hv_Dict, "?????????ÔøΩÔøΩ???", sCutEdgeParam.dRSideWidth);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertCutEdgeParam2Dict():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertCutEdgeParam2Dict()-??");
	}
}
//  [4/1/2026 iforw]???halcon????????????
BOOL CCheck::ConvertDict2CutEdgeParam(HTuple hv_Dict, s_CutEdgeParam& sCutEdgeParam)
{
	try
	{
		HTuple hv_Value;
		GetDictTuple(hv_Dict, "???ÔøΩÔøΩ??ÔøΩÔøΩ???", &hv_Value);
		sCutEdgeParam.bRemoveCutEdge = hv_Value[0].I();
		GetDictTuple(hv_Dict, "—πÔøΩÔøΩÔøΩÔøΩÔø??????", &hv_Value);
		sCutEdgeParam.nZoomHeight = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???????", &hv_Value);
        sCutEdgeParam.nMeanMaskWidth = hv_Value[0].I();
        GetDictTuple(hv_Dict, "??????", &hv_Value);
		sCutEdgeParam.nMeanMaskHeight = hv_Value[0].I();
        GetDictTuple(hv_Dict, "???????", &hv_Value);
		sCutEdgeParam.nCheckType = hv_Value[0].I();
        GetDictTuple(hv_Dict, "????????", &hv_Value);
        sCutEdgeParam.nLightThresh = hv_Value[0].D();
        GetDictTuple(hv_Dict, "????????", &hv_Value);
        sCutEdgeParam.nDarkThresh = hv_Value[0].D();
        GetDictTuple(hv_Dict, "?????????", &hv_Value);
        sCutEdgeParam.nOpeningH = hv_Value[0].I();
        GetDictTuple(hv_Dict, "????????", &hv_Value);
        sCutEdgeParam.nOpeningV = hv_Value[0].I();
        GetDictTuple(hv_Dict, "?ÔøΩÔøΩ????ÔøΩÔøΩ???", &hv_Value);
        sCutEdgeParam.nCutEdgeW = hv_Value[0].I();

		GetDictTuple(hv_Dict, "?ÔøΩÔøΩ?????", &hv_Value);
		sCutEdgeParam.nCutNum = hv_Value[0].I();
		GetDictTuple(hv_Dict, "????????", &hv_Value);
		sCutEdgeParam.dHRes = hv_Value[0].I();
		GetDictTuple(hv_Dict, "???ÔøΩÔøΩ???", &hv_Value);
		sCutEdgeParam.dCutWidth = hv_Value[0].I();
		GetDictTuple(hv_Dict, "?????????ÔøΩÔøΩ???", &hv_Value);
		sCutEdgeParam.dLSideWidth = hv_Value[0].I();
		GetDictTuple(hv_Dict, "?????????ÔøΩÔøΩ???", &hv_Value);
		sCutEdgeParam.dRSideWidth = hv_Value[0].I();

	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ConvertDict2CutEdgeParam():" + strP + strE;
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate  FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "ConvertDict2CutEdgeParam()-??");
	}
}
void CCheck::CopyCutEdgeParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		switch (i)
		{
		case 0:
			m_sCutEdgeParam.bRemoveCutEdge = (bool)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sCutEdgeParam.nZoomHeight = (int)lstInnerParam->dCurValue;
			break;
		case 2:
			m_sCutEdgeParam.nMeanMaskWidth = (int)lstInnerParam->dCurValue;
			break;
        case 3:
            m_sCutEdgeParam.nMeanMaskHeight = (int)lstInnerParam->dCurValue;
            break;
        case 4:
            m_sCutEdgeParam.nCheckType = lstInnerParam->nEnumIndex;
            break;
        case 5:
            m_sCutEdgeParam.nLightThresh = (int)lstInnerParam->dCurValue;
            break;
        case 6:
            m_sCutEdgeParam.nDarkThresh = (int)lstInnerParam->dCurValue;
            break;
        case 7:
            m_sCutEdgeParam.nOpeningH = (int)lstInnerParam->dCurValue;
            break;
        case 8:
            m_sCutEdgeParam.nOpeningV = (int)lstInnerParam->dCurValue;
            break;
        case 9:
            m_sCutEdgeParam.nCutEdgeW = (int)lstInnerParam->dCurValue;
            break;
		case 10:
			m_sCutEdgeParam.nCutNum = (int)lstInnerParam->dCurValue;
			break;
		case 11:
			m_sCutEdgeParam.dHRes = lstInnerParam->dCurValue;
			break;
		case 12:
			m_sCutEdgeParam.dCutWidth = lstInnerParam->dCurValue;
			break;
		case 13:
			m_sCutEdgeParam.dLSideWidth = lstInnerParam->dCurValue;
			break;
		case 14:
			m_sCutEdgeParam.dRSideWidth = lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}

//  [3/28/2023 zhaoliang]???ÔøΩÔøΩ?ÔøΩÔøΩ?????????
void CCheck::ReadCameraParam(CString strFileName)
{
	char cValue[100];
	CString strKey;

	list<s_StationImageInfo>::iterator itStationImageInfo;
	itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();
	for (; itStationImageInfo != m_sAlgInitParam.lstImageInfo.end(); itStationImageInfo++)
	{
		strKey.Format("???%d????", itStationImageInfo->nImageInCamID);

		GetPrivateProfileString("???????", strKey, "1", cValue, 100, strFileName);
		m_sCameraParam[itStationImageInfo->nImageInCamID].dGain = atof(cValue) * PARAMRATIO;

		strKey.Format("???%d???", itStationImageInfo->nImageInCamID);
		GetPrivateProfileString(strKey, strKey, "50", cValue, 100, strFileName);
		m_sCameraParam[itStationImageInfo->nImageInCamID].dExp = atof(cValue) * PARAMRATIO;

		strKey.Format("???%d????",itStationImageInfo->nImageInCamID);
		GetPrivateProfileString(strKey, strKey, "0", cValue, 100, strFileName);
		m_sCameraParam[itStationImageInfo->nImageInCamID].nUserSetIndex = atoi(cValue) * PARAMRATIO;
	}
}
void CCheck::GetCameraParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName)
{
	//????????????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_CAMSET;
	sprintf_s(sTypeParam.cInnerTypeName, "???????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	CString strKey;

	list<s_StationImageInfo>::iterator itStationImageInfo;
	itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();
	for (; itStationImageInfo != m_sAlgInitParam.lstImageInfo.end(); itStationImageInfo++)
	{
		strKey.Format("???%d", itStationImageInfo->nImageInCamID);

		sInnerTypeParam = sInnerTypeParamTemp;
		sprintf_s(sInnerTypeParam.cParamName, "%s????",strKey);
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 20 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("???????", sInnerTypeParam.cParamName, "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sInnerTypeParam = sInnerTypeParamTemp;
		sprintf_s(sInnerTypeParam.cParamName, "%s???", strKey);
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 300* PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("???????", sInnerTypeParam.cParamName, "50", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		//  [3/18/2023 zhaoliang]
		sInnerTypeParam = sInnerTypeParamTemp;
		sprintf_s(sInnerTypeParam.cParamName, "%s????", strKey);
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;

		for (int i = 0; i < MAXUSERSETNUM; i++)
		{
			sprintf_s(sInnerTypeParam.sEnum[i].cName, "UserSet%d", i + 1);
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sInnerTypeParam.sEnum[i].nindex = i;
		}

		GetPrivateProfileString("???????", sInnerTypeParam.cParamName, "0", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::GetCalibrateParam(std::list<s_TypeCheckParam>& lstTypeCheckParam)
{
	//????????????????
	s_TypeCheckParam sTypeParam;
	char cValue[100];

	CString strCn;
	s_InnerTypeParam sInnerTypeParam;
	s_InnerTypeParam sInnerTypeParamTemp;

	sTypeParam.nInnerTypeID = LB_AT_CAMLIBRATE;
	sprintf_s(sTypeParam.cInnerTypeName, "??????");
	strCn.Format("%s", sTypeParam.cInnerTypeName);
	sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
	sTypeParam.lstInnerTypeParam.clear();

	CString strName;
	CString strInitValueRes;
	double   dInitValueRes = 0;
	int  nImageH;
	dInitValueRes = m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
	nImageH = m_sAlgInitParam.lstImageInfo.begin()->nHeight;
	strInitValueRes.Format("%lf", dInitValueRes);
	double dResolution;

	CString strParamName, strTemp, strDefaultName;
	CString strModifyInfo;
	CString strModelPath, strWorkStation;
	strModelPath.Format("%s", m_sAlgInitParam.cAlgModePath);
	strParamName.Format("%s\\CamAndTask\\AlgTask\\AtmFabricsDetect\\AtmFabricsDetectPara.ini",
		strModelPath);

	CString strKey;
	s_ErrResSplit stErrResSplit;

	strKey.Format("?????????");

	sInnerTypeParam = sInnerTypeParamTemp;
	sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩ???", strKey);
	strCn.Format("%s", sInnerTypeParam.cParamName);
	sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
	sprintf_s(sInnerTypeParam.cParamUnit, "");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
	sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
	sInnerTypeParam.dMaxValue = 300 * PARAMRATIO;
	sInnerTypeParam.bHaveTightNess = FALSE;
	GetPrivateProfileString(strKey, sInnerTypeParam.cParamName, "20", cValue, 100, strParamName);
	sInnerTypeParam.dCurValue = atoi(cValue) * PARAMRATIO;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	int nErrSplitNum = atoi(cValue);
	HObject hoRegionSplit;
	GenEmptyObj(&hoRegionSplit);
	GenEmptyObj(&m_HoMeterObjectSplit);
	m_vecMeterResSplit.clear();
	double dSegPosLength = m_dCombinoField / nErrSplitNum;
	for (int i = 0; i < nErrSplitNum; i++)
	{
		s_ErrSplitCalib  sErrSplitCalib;
		CString  csTemp, csDefPixel;
		csTemp.Format("???%d?????", i);
		csDefPixel.Format("%d", i * 5);
		GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
		sErrSplitCalib.nMin = atoi(cValue);

		csTemp.Format("???ÔøΩÔøΩ??%d??", i);
		csDefPixel.Format("%0.0f", i *dSegPosLength);
		GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
		sErrSplitCalib.nMinPos = atoi(cValue);

		if (i == nErrSplitNum - 1)
		{
			sErrSplitCalib.nMax = 9999999;
			sErrSplitCalib.nMaxPos = m_dCombinoField;
		}
		else
		{
			csTemp.Format("???%d?????", i);
			csDefPixel.Format("%d", (i + 1) * 5);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.nMax = atoi(cValue);

			csTemp.Format("???ÔøΩÔøΩ??%d??", i);
			csDefPixel.Format("%0.0f", (i + 1) * dSegPosLength);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.nMaxPos = atoi(cValue);
		}


		csTemp.Format("???%d?????", i);
		csDefPixel.Format("%.16lf", dInitValueRes);
		GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
		sErrSplitCalib.dRes = atof(cValue);

		csTemp.Format("???ÔøΩÔøΩ??%d?????", i);
		csDefPixel.Format("%.16lf", dInitValueRes);

		sInnerTypeParam = sInnerTypeParamTemp;
		sprintf_s(sInnerTypeParam.cParamName, "%d(%d-%d)", i + 1,sErrSplitCalib.nMinPos,sErrSplitCalib.nMaxPos);
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pix");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.00001 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.00001 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strKey, sInnerTypeParam.cParamName, csDefPixel, cValue, 100, strParamName);
		sInnerTypeParam.dCurValue = atof(cValue) * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sErrSplitCalib.dPosRes = sInnerTypeParam.dCurValue;

		m_vecMeterResSplit.push_back(sErrSplitCalib);
		
		GenRectangle1(&hoRegionSplit, 0, sErrSplitCalib.nMinPos, nImageH - 1, sErrSplitCalib.nMaxPos);
		ConcatObj(m_HoMeterObjectSplit, hoRegionSplit, &m_HoMeterObjectSplit);
	}
	lstTypeCheckParam.push_back(sTypeParam);
}
void CCheck::CopyCalibrateParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		if (i > 0)
		{
			m_vecMeterResSplit[i-1].dPosRes = lstInnerParam->dCurValue;
		}
	}
}
void CCheck::CopyCameraParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{

		switch (i)
		{
		case 0:
			m_sCameraParam[i/3].dGain = lstInnerParam->dCurValue;
			break;
		case 1:
			m_sCameraParam[i/3].dExp = lstInnerParam->dCurValue;
			break;
		case 2:
			m_sCameraParam[i/3].nUserSetIndex = (int)lstInnerParam->nEnumIndex;
			break;
		default:
			break;
		}
	}
}

void CCheck::CopyStiffFilamentParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		switch (i)
		{
		case 0:
			m_sStiffFilamentParam.nMinMeanRange = (int)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sStiffFilamentParam.nTresh = (int)lstInnerParam->dCurValue;
			break;
		case 2:
			m_sStiffFilamentParam.bBackLight = (int)lstInnerParam->dCurValue;
			break;
		case 3:
			m_sStiffFilamentParam.nThrehBackLight = (int)lstInnerParam->dCurValue;
			break;
		case 4:
			m_sStiffFilamentParam.nMergeDis = (int)lstInnerParam->dCurValue;
			break;
		case 5:
			m_sStiffFilamentParam.bCheckStiffFilament = (int)lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}
//  [4/15/2023 zhaoliang]
void CCheck::CopyLowCotrastLineParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		switch (i)
		{
		case 0:
			m_sLowCotrastLineParam.bCheckLowCotrastLine = (int)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sLowCotrastLineParam.nMeanMaskSize = (int)lstInnerParam->dCurValue;
			break;
		case 2:
			m_sLowCotrastLineParam.nMedianMaskSize = (int)lstInnerParam->dCurValue;
			break;
		case 3:
			m_sLowCotrastLineParam.dEnFactor = lstInnerParam->dCurValue;
			break;
		case 4:
			m_sLowCotrastLineParam.nEnMaskSize = (int)lstInnerParam->dCurValue;
			break;
		case 5:
			m_sLowCotrastLineParam.nTresh = (int)lstInnerParam->dCurValue;
			break;
		case 6:
			m_sLowCotrastLineParam.nHXMergeDis = (int)lstInnerParam->dCurValue;
			break;
		case 7:
			m_sLowCotrastLineParam.dQHXRbThresh = lstInnerParam->dCurValue;
			break;
		case 8:
			m_sLowCotrastLineParam.dQHXStructFactorThresh = lstInnerParam->dCurValue;
			break;
		case 9:
			m_sLowCotrastLineParam.nThreadNum = (int)lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}
//  [3/17/2023 zhaoliang]
void CCheck::CopyImageProParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
	int i = 0;
	for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
	{
		switch (i)
		{
		case 0:
			m_sImageProc.bCorNonUniform = (int)lstInnerParam->dCurValue;
			break;
		case 1:
			m_sImageProc.bEnContrast = (int)lstInnerParam->dCurValue;
			break;
		case 2:
			m_sImageProc.dEnFactor = lstInnerParam->dCurValue;
			break;
		case 3:
			m_sImageProc.nEnMaskSize = (int)lstInnerParam->dCurValue;
			break;
		case 4:
			m_sImageProc.bStrongCorner = (int)lstInnerParam->dCurValue;
			break;
		case 5:
			m_sImageProc.bSendHDRImage = (int)lstInnerParam->dCurValue;
			break;
		case 6:
			m_sImageProc.nHDRProType = (int)lstInnerParam->nEnumIndex;
			break;
		case 7:
			m_sImageProc.dErrEnFactor = lstInnerParam->dCurValue;
			break;
		case 8:
			m_sImageProc.nRGBtype = (int)lstInnerParam->nEnumIndex;
			break;
		case 9:
			m_sImageProc.bBackPro = lstInnerParam->dCurValue;
			break;
		case 10:
			m_sImageProc.nBackProtype = (int)lstInnerParam->nEnumIndex;
			break;
		case 11:
			m_sImageProc.bSendHDRImage = (int)lstInnerParam->dCurValue;
			break;
		default:
			break;
		}
	}
}
//??????????
s_Status CCheck::GetStandParam(s_StandParam  * psCheckParams, int nAppType)
{
	return m_sStatus;
}


//???ÔøΩÔøΩ?????
s_Status CCheck::SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType)
{

	CopyParam(&sCheckParams);
	if (nAppType != 4)		//4??????????? ????????????????
	{
		CString  strFileName;
		CFileOperate fileop;
		fileop.CreateMultiLevelPath(m_strTaskPath);
		strFileName.Format("%s\\AtmFabricsDetectPara.ini", m_strTaskPath);
		//ÔøΩÔøΩ??????????????
		WritePara(strFileName, sCheckParams, nAppType);

		//ÔøΩÔøΩ???????
		CString strFile, strTemp;
		strTemp.Format("%d", m_lstRegion->size());
		WritePrivateProfileString("???????", "???????", strTemp, strFileName);
		list<s_RegionProperty>::iterator itSReg;
		itSReg = m_lstRegion->begin();
		for (; itSReg != m_lstRegion->end(); itSReg++)
		{
			WritePara(strFileName, *itSReg, nAppType);
		}
	}
	return m_sStatus;
}

//??????????
s_Status CCheck::SetStandParam(const s_StandParam sStandParam, int nAppType)
{
	m_sStandParam = sStandParam;
	return m_sStatus;
}

s_Status CCheck::ReadPara(CString strFile)
{
	m_lstAlgRegion.clear();
	s_AlgRegion sAlgRegion;
	//?????????????????
	char cValue[100];

	ReadStiffFilamentParam(strFile);
	//  [4/15/2023 zhaoliang]???????
	ReadLowCotrastLineParam(strFile);
	//  [11/5/2023 zhaoliang]??????
	ReadStrgChromatismParam(strFile);
	//  [1/21/2026 iforw] ???????
	ReadCoatingRateParam(strFile);
	//  [4/1/2026 iforw]
	ReadCutEdgeParam(strFile);
	//  [3/18/2023 zhaoliang]
	ReadImageProParam(strFile);
	if (m_nProductType == 1)
	{
		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckBlack = atoi(cValue);


		GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????", "1.0", cValue, 100, strFile);
		m_CfgData.dMinBlackArea = atof(cValue);

		GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFile);
		m_CfgData.dToleranceBlack = atof(cValue);

		GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "30", cValue, 100, strFile);
		m_CfgData.dDynBlack = atof(cValue);

		GetPrivateProfileString("??????", "?????", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckWhite = atoi(cValue);

		GetPrivateProfileString("??????", "??????", "1.0", cValue, 100, strFile);
		m_CfgData.dMinWhiteArea = atof(cValue);


		GetPrivateProfileString("??????", "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFile);
		m_CfgData.dToleranceWhite = atof(cValue);

		GetPrivateProfileString("??????", "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "255", cValue, 100, strFile);
		m_CfgData.dDynWhite = atof(cValue);

		GetPrivateProfileString("??????", "??????", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckSilk = atoi(cValue);

		GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "7", cValue, 100, strFile);
		m_CfgData.nLineThreshLow = int(atof(cValue));


		GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "15", cValue, 100, strFile);
		m_CfgData.nLineThreshHigh = int(atof(cValue));

		GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??", "5", cValue, 100, strFile);
		m_CfgData.dLineLength = atof(cValue);
	}
	else
	{
		GetPrivateProfileString("??????", "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckBlack = atoi(cValue);

		GetPrivateProfileString("??????", "?????", "30", cValue, 100, strFile);
		m_CfgData.dToleranceBlack = atof(cValue);

		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFile);
		m_CfgData.dDynBlack = atof(cValue);

		GetPrivateProfileString("??????", "?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckWhite = atoi(cValue);

		GetPrivateProfileString("??????", "?????", "30", cValue, 100, strFile);
		m_CfgData.dToleranceWhite = atof(cValue);

		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "0.25", cValue, 100, strFile);
		m_CfgData.dDynWhite = atof(cValue);
	}

	GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "0", cValue, 100, strFile);
	m_CfgData.bIsComPressCheck = atoi(cValue);

	GetPrivateProfileString("??????", "—πÔøΩÔøΩÔøΩÔøΩÔø???????", "1", cValue, 100, strFile);
	m_CfgData.dComPressRatio = atof(cValue);


	GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "5", cValue, 100, strFile);
	m_CfgData.dMergeDis = atof(cValue);

	GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????", "0.01", cValue, 100, strFile);
	m_CfgData.dErrAreaRes = atof(cValue);

	GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????", "0.01", cValue, 100, strFile);
	m_CfgData.dErrWidRes = atof(cValue);

	GetPrivateProfileString("??????", "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.01", cValue, 100, strFile);
	m_CfgData.dErrHeiRes = atof(cValue);

	GetPrivateProfileString("??????", "∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????", "5", cValue, 100, strFile);
	m_CfgData.nMergeRegionDev = atoi(cValue);

	GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFile);
	m_CfgData.nMaxErrNum = int(atof(cValue));

	GetPrivateProfileString("??????", "???????????", "1", cValue, 100, strFile);
	m_CfgData.nSingleThreadNum = int(atof(cValue));

	GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩƒ£ ?", "0", cValue, 100, strFile);
	m_CfgData.nCheckMode = int(atof(cValue));


	GetPrivateProfileString("??????", "?????? ", "2", cValue, 100, strFile);
	m_CfgData.nClassfiyMethod = int(atof(cValue));

	//  [11/18/2022 zhaoliang]
	GetPrivateProfileString("??????", "?????? ", "1", cValue, 100, strFile);
	m_CfgData.nCalibMethod = int(atof(cValue));

	GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFile);
	m_CfgData.nFrontType = int(atof(cValue));

	GetPrivateProfileString("??????", "?????????", "30", cValue, 100, strFile);
	m_CfgData.nFrontProductDiffer = int(atof(cValue));

	GetPrivateProfileString("??????", "???????", "0", cValue, 100, strFile);
	m_CfgData.nFoilGrayMin = int(atof(cValue));

	GetPrivateProfileString("??????", "???????", "255", cValue, 100, strFile);
	m_CfgData.nFoilGrayMax = int(atof(cValue));


	CString strWrite;
	m_nMaxClassifyNum = GetPrivateProfileInt("??????", "?????????????", -1, strFile);//????????
	if (m_nMaxClassifyNum == -1)
	{
		m_nMaxClassifyNum = 3;
		strWrite.Format("%d", m_nMaxClassifyNum);
		WritePrivateProfileString("??????", "?????????????", strWrite, strFile);
	}

	m_bIsEnableGPU = GetPrivateProfileInt("??????", "???????GPU", -1, strFile);//????????
	if (m_bIsEnableGPU == -1)
	{
		m_bIsEnableGPU = 0;
		strWrite.Format("%d", m_bIsEnableGPU);
		WritePrivateProfileString("??????", "???????GPU", strWrite, strFile);
	}
	GetPrivateProfileString("??????", "???????????", "0", cValue, 100, strFile);
	m_CfgData.bIsUnFold = int(atof(cValue));

	GetPrivateProfileString("??????", "???????", "1", cValue, 100, strFile);
	m_CfgData.bMultiThread = int(atof(cValue));

	GetPrivateProfileString("??????", "?????????", "0", cValue, 100, strFile);
	m_CfgData.bSecondThreshold = int(atof(cValue));

	//bIsUnFold = GetPrivateProfileInt("??????", "???????????", -1, strFile);//????????
	if (m_CfgData.bIsUnFold == -1)
	{
		m_CfgData.bIsUnFold = 0;
		strWrite.Format("%d", m_CfgData.bIsUnFold);
		WritePrivateProfileString("??????", "???????????", strWrite, strFile);
	}
	if (m_CfgData.nClassfiyMethod == 0)
	{
		GetPrivateProfileString("??????", "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFile);
		m_CfgData.dMinErrBlackArea = atof(cValue);

		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFile);
		m_CfgData.dMinErrWhiteArea = atof(cValue);

		GetPrivateProfileString("??????", "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.3", cValue, 100, strFile);
		m_CfgData.dMinErrLineArea = atof(cValue);

		GetPrivateProfileString("??????", "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "1", cValue, 100, strFile);
		m_CfgData.dMinErrFoldArea = atof(cValue);
	}

	//????????????
	CString strTitle, strTemp;
	list<s_RegionProperty>::iterator itSReg;
	for (itSReg = m_lstRegion->begin(); itSReg != m_lstRegion->end(); itSReg++)
	{

		s_TypeCheckParam sTypeParam;
		s_InnerTypeParam sInnerTypeParam;

		char cValue[100];
		CString strCn;

		strTitle.Format("????%d????", itSReg->nROIIndex);

		sTypeParam.nInnerTypeID = LB_AT_ALL;
		
		{
			sprintf_s(sTypeParam.cInnerTypeName, "???????");
		}
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn).GetBuffer());
		sTypeParam.lstInnerTypeParam.clear();

		
		
		{
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?");
		}
		strCn.Format("%s", sTypeParam.cInnerTypeName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckBlack = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinBlackArea = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceBlack = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "30", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynBlack = atof(cValue);
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "?????", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckWhite = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "??????", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinWhiteArea = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceWhite = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "??????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?", "255", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynWhite = atof(cValue);
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "??????", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckSilk = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "7", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshLow = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		sprintf_s(sInnerTypeParam.cParamName, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "dn");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "?????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ??", "15", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshHigh = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "??ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??", "5", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.dLineLength = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "—πÔøΩÔøΩÔøΩÔøΩÔø??????", "0", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsComPressCheck = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "—πÔøΩÔøΩÔøΩÔøΩÔø???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.25*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 2 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "—πÔøΩÔøΩÔøΩÔøΩÔø???????", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dComPressRatio = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMergeDis = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm2/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????", "0.01", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dErrAreaRes = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????", "0.01", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dErrAreaRes = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "mm/pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.0001*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0;
		sInnerTypeParam.dMaxValue = 0.1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????", "0.01", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dErrAreaRes = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "??");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "???????", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nMaxErrNum = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩƒ£ ?");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[2].nindex = 2;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[3].nindex = 3;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[3].cName, "????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		GetPrivateProfileString(strTitle, "???ÔøΩÔøΩÔøΩƒ£ ?", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nCheckMode = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam = sInnerTypeParamClassfiy;
		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "??????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[1].nindex = 1;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "Caf?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sInnerTypeParam.sEnum[2].nindex = 2;
		
		
		
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "Hal?????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		GetPrivateProfileString(strTitle, "??????", "2", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nClassfiyMethod = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "???????????", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.bIsUnFold = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		
		
		
		sprintf_s(sInnerTypeParam.cParamName, "???????");
		strCn.Format("%s", sInnerTypeParam.cParamName);
		sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "???????", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.bIsUnFold = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		itSReg->sTypeCheckParam[0] = sTypeParam;
		if (m_nProductType == 2 && m_nClassfiyMethod == 2)
		{
			//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ??????
			sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
			
			
			sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ???");
			strCn.Format("%s", sTypeParam.cInnerTypeName);
			sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
			sTypeParam.lstInnerTypeParam.clear();
			if (m_vecErrorType.size() > 0)
			{
				for (int i = 0; i < m_vecErrorType.size(); i++)
				{
					if(m_sClientName == "?????")
					{
						sprintf_s(sInnerTypeParam.cParamUnit, "mm");
						sprintf_s(sInnerTypeParam.cRelationParamName, "");
						if (m_vecErrorType[i].bIsJudgeDX)
						{
							sprintf_s(sInnerTypeParam.cParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
							if(m_cLanguage.m_nLanguage>0)
							{
								sprintf_s(sInnerTypeParam.cParamName, "s-%s", m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
							}
							//  [3/18/2023 zhaoliang]???????????
							sprintf_s(sInnerTypeParam.cRelationParamName, "B-%s", m_vecErrorType[i].strErrorType);
							if(m_cLanguage.m_nLanguage>0)
							{
								sprintf_s(sInnerTypeParam.cRelationParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
							}

							sInnerTypeParam.nTypeFlag = 1;
							sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
							sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
							sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
							sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
							sInnerTypeParam.bIsHighParam = FALSE;
							GetPrivateProfileString("??????", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFile);
							sInnerTypeParam.dCurValue = atof(cValue);
							//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
							sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
							sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

							sprintf_s(sInnerTypeParam.cParamName, "??%s", m_vecErrorType[i].strErrorType);
							if(m_cLanguage.m_nLanguage>0)
							{
								sprintf_s(sInnerTypeParam.cParamName,  "B-%s",m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
							}
							//  [3/18/2023 zhaoliang]???????????
							sprintf_s(sInnerTypeParam.cRelationParamName, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
							if(m_cLanguage.m_nLanguage>0)
							{
								sprintf_s(sInnerTypeParam.cRelationParamName, "S-%s", m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
							}

							sInnerTypeParam.nTypeFlag = 1;
							sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
							sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
							sInnerTypeParam.dMaxValue = MAXSIZE * PARAMRATIO;
							sInnerTypeParam.dCurValue = MAXSIZE * PARAMRATIO;
							sInnerTypeParam.bIsHighParam = TRUE;

							GetPrivateProfileString("??????", sInnerTypeParam.cParamName, "10000", cValue, 100, strFile);
							sInnerTypeParam.dCurValue = atof(cValue);
							//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
							sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
							sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
						}
						else
						{
							sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
							if(m_cLanguage.m_nLanguage>0)
							{
								sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
							}
							sInnerTypeParam.nTypeFlag = 1;
							sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
							sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
							sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
							sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
							sInnerTypeParam.bIsHighParam = FALSE;
							GetPrivateProfileString("??????", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFile);
							sInnerTypeParam.dCurValue = atof(cValue);
							//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
							sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
							sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
						}
					}
					else
					{
						if (m_vecErrorType[i].nJudgeType == 1)
						{
							sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
						}
						else if (m_vecErrorType[i].nJudgeType == 2)
						{
							sprintf_s(sInnerTypeParam.cParamUnit, "mm");
						}

						sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
						if(m_cLanguage.m_nLanguage>0)
						{
							sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]);
						}
						sInnerTypeParam.nTypeFlag = 1;
						sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
						sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
						sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
						sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
						sInnerTypeParam.bIsHighParam = FALSE;
						GetPrivateProfileString("??????", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFile);
						sInnerTypeParam.dCurValue = atof(cValue);
						//  [1/7/2020 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
						sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
						sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
					}
				}
			}

		}
		else
		{
			//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????ÔøΩÔøΩ???
			sTypeParam.nInnerTypeID = LB_AT_ERRSET;
			
			
			
			sprintf_s(sTypeParam.cInnerTypeName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????");
			strCn.Format("%s", sTypeParam.cInnerTypeName);
			sprintf_s(sTypeParam.cInnerTypeName, m_cLanguage.GetLanguage(strCn));
			sTypeParam.lstInnerTypeParam.clear();

			//  [5/25/2017 zhaoliang]??????????????ÔøΩÔøΩ??????ÔøΩÔøΩ?????????????
			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.5", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "0.3", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			
			
			
			sprintf_s(sInnerTypeParam.cParamName, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????");
			strCn.Format("%s", sInnerTypeParam.cParamName);
			sprintf_s(sInnerTypeParam.cParamName, m_cLanguage.GetLanguage(strCn));
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "1", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		itSReg->sTypeCheckParam[1] = sTypeParam;

		sAlgRegion.sRegionProperty = *itSReg;

		HObject hoGaussFilter1, hoGaussFilter2;
		HTuple htRow1, htCol1, htRow2, htCol2, htFilterWid, htFilterHei;
		SmallestRectangle1(itSReg->hRegion, &htRow1, &htCol1, &htRow2, &htCol2);
		htFilterWid = htCol2 - htCol1 + 1;
		htFilterHei = htRow2 - htRow1 + 1;

		CString strFftData;

		strFftData.Format("%s\\FftData.dat", m_strTaskPath);
		//if(m_FileOperate.IsFileExist(strFftData))
		{
			//ReadFftOptimizationData(HTuple(strFftData));
			GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft", htFilterWid,
				htFilterHei);
			GenGaussFilter(&hoGaussFilter2, SIGMA2, SIGMA2, 0.0, "none", "rft", htFilterWid,
				htFilterHei);
			SubImage(hoGaussFilter1, hoGaussFilter2, &sAlgRegion.hoFilter, 1, 0);
			//WriteObject(sAlgRegion.hoFilter,"D://hoFilter.hobj");
		}


		m_lstAlgRegion.push_back(sAlgRegion);
	}
	return m_sStatus;
}
s_Status CCheck::WritePara(CString strFile, const s_ALGCheckParam sAlgCheckParam, int nAppType)
{
	//?????????????? ÔøΩÔøΩ????
	std::list<s_TypeCheckParam>::const_iterator lstTypeParam;
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	CString strkey,strTemp;

	lstTypeParam = sAlgCheckParam.lstTypeCheckParam.begin();
	for (; lstTypeParam != sAlgCheckParam.lstTypeCheckParam.end(); lstTypeParam++)
	{
		//ÔøΩÔøΩ???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????
		if (lstTypeParam->nInnerTypeID == LB_AT_ALL || lstTypeParam->nInnerTypeID == LB_AT_DEFECT_STIFF_FILAMENT 
			|| lstTypeParam->nInnerTypeID == LB_AT_IMAGEPRO)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s",lstInnerParam->cParamName);
				CString str=m_cLanguage.GetLanguage(strkey,TRUE);
				WritePrivateProfileString("??????", str, strTemp, strFile);
			}
		}
		//  [4/15/2023 zhaoliang]ÔøΩÔøΩ??????????
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_LOWCONTRAST_LINE)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str=m_cLanguage.GetLanguage(strkey,TRUE);
				WritePrivateProfileString("??????????", str, strTemp, strFile);
			}
		}
		//  [4/15/2023 zhaoliang]ÔøΩÔøΩ??????????
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_TFRATE)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str = m_cLanguage.GetLanguage(strkey, TRUE);
				WritePrivateProfileString("??????????", str, strTemp, strFile);
			}
		}
		//  [4/15/2023 zhaoliang]ÔøΩÔøΩ??????????
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_CUTEDGE)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str = m_cLanguage.GetLanguage(strkey, TRUE);
				WritePrivateProfileString("???ÔøΩÔøΩ????????", str, strTemp, strFile);
			}
		}
		//  [4/15/2023 zhaoliang]ÔøΩÔøΩ??????????
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_STRGCHROMA)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str = m_cLanguage.GetLanguage(strkey, TRUE);
				WritePrivateProfileString("?????????", str, strTemp, strFile);
			}
		}
		if (lstTypeParam->nInnerTypeID == LB_AT_ERRSET)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.2f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s",lstInnerParam->cParamName);
				CString str=m_cLanguage.GetLanguage(strkey,TRUE);
				WritePrivateProfileString("??????", str, strTemp, strFile);
			}
		}
		if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_AREA)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.2f", lstInnerParam->dCurValue);

				}
				strkey.Format("%s",lstInnerParam->cParamName);

				//  [8/8/2023 zhaoliang]??????????????????????
				CString str;
				if (m_cLanguage.m_nLanguage > 0)
				{
					//  [8/11/2023 zhaoliang]????????????ÔøΩÔøΩ??????????
					for (int i = 0; i < m_vecErrorType.size(); i++)
					{
						if (strkey == m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage - 1])
						{
							str = m_vecErrorType[i].strErrorType;
							break;
						}
					}
				}
				else if (m_cLanguage.m_nLanguage == 0)
				{
					str = strkey;
				}
				
				WritePrivateProfileString("??????", str, strTemp, strFile);
			}
		}
		//  [3/28/2023 zhaoliang]??????ÔøΩÔøΩ???
		if (lstTypeParam->nInnerTypeID == LB_AT_CAMSET)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str=m_cLanguage.GetLanguage(strkey,TRUE);
				WritePrivateProfileString("???????", str, strTemp, m_strCamSetFile);
			}
		}

		//  [3/28/2023 zhaoliang]??????ÔøΩÔøΩ???
		if (lstTypeParam->nInnerTypeID == LB_AT_CAMLIBRATE)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++)
			{
				if (lstInnerParam->nTypeFlag == 1)
				{
					strTemp.Format("%.4f", lstInnerParam->dCurValue);

				}
				else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
				{
					strTemp.Format("%d", (int)lstInnerParam->dCurValue);
				}
				else if (lstInnerParam->nTypeFlag == 2)
				{
					strTemp.Format("%d", lstInnerParam->nEnumIndex);
				}
				strkey.Format("%s", lstInnerParam->cParamName);
				CString str=m_cLanguage.GetLanguage(strkey,TRUE);
				WritePrivateProfileString("?????????", str, strTemp, strFile);
			}
		}
	}
	return m_sStatus;
}

s_Status CCheck::WritePara(CString strFile, const s_RegionProperty sRegionProperty, int nAppType)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	CString strTitle, strTemp;

	for (int i = 0; i < 2; i++)
	{
		lstInnerParam = sRegionProperty.sTypeCheckParam[i].lstInnerTypeParam.begin();
		for (; lstInnerParam != sRegionProperty.sTypeCheckParam[i].lstInnerTypeParam.end(); lstInnerParam++)
		{
			if (lstInnerParam->nTypeFlag == 1)
			{
				strTemp.Format("%.2f", lstInnerParam->dCurValue);
			}
			else if (lstInnerParam->nTypeFlag == 0 || lstInnerParam->nTypeFlag == 4)
			{
				strTemp.Format("%d", (int)lstInnerParam->dCurValue);
			}
			else if (lstInnerParam->nTypeFlag == 2)
			{
				strTemp.Format("%d", lstInnerParam->nEnumIndex);
			}
			strTitle.Format("????%d????", sRegionProperty.nROIIndex);
			WritePrivateProfileString(strTitle, lstInnerParam->cParamName, strTemp, strFile);
		}
	}
	return m_sStatus;
}
void CCheck::GetModelPathvecGlobalModelPathPart1(CString strModelPath, CString &strModelStandPath)
{
	if (strModelPath.GetAt(strModelPath.GetLength() - 1) != '\\')
	{
		strModelStandPath.Format("%s\\StandParam.ini", strModelPath);
	}
	else
	{
		strModelStandPath.Format("%sStandParam.ini", strModelPath);
	}
	m_FileOperate.CreateMultiLevelPath(strModelPath);
}

void CCheck::GetModelPathvecGlobalModelPath(CString &strModelPath, vector<CString> &vecStrGlobalModelPath)
{
	vecStrGlobalModelPath.clear();
	CString tmpPath = strModelPath;
	CString strTempStandPath;
	int nStrLen;
	nStrLen = tmpPath.GetLength();
	if (nStrLen <= 0)
		return;
	int nPos = tmpPath.Find('*');
	if (nPos < 0)
	{
		strModelPath = tmpPath;
		GetModelPathvecGlobalModelPathPart1(strModelPath, strTempStandPath);
		vecStrGlobalModelPath.push_back(strTempStandPath);
		//if (strModelPath.GetAt(strModelPath.GetLength() - 1) != '\\')
		//	strModelPath = strModelPath + "\\";
		//else
		//	strModelPath = strModelPath;
		strModelPath = strModelPath;
		return;
	}
	for (;;)
	{
		int i = 0;
		nStrLen = tmpPath.GetLength();
		if (nStrLen <= 0)
			break;
		nPos = tmpPath.Find('*');
		if (nPos >= 0)
		{
			CString strTempPath;
			strTempPath = tmpPath.Left(nPos);
			if (i == 0)
				strModelPath = strTempPath;
			GetModelPathvecGlobalModelPathPart1(strTempPath, strTempStandPath);
			vecStrGlobalModelPath.push_back(strTempStandPath);
			tmpPath.Delete(0, nPos + 1);
			i++;
		}
		else
		{
			GetModelPathvecGlobalModelPathPart1(tmpPath, strTempStandPath);
			vecStrGlobalModelPath.push_back(strTempStandPath);
			break;
		}
	}
	//if (strModelPath.GetAt(strModelPath.GetLength() - 1) != '\\')
	//	strModelPath = strModelPath + "\\";
	//else
	//	strModelPath = strModelPath;
	strModelPath = strModelPath;
}
//  [11/1/2023 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩ??????
void CCheck::ReadErrSizeAdjByPixAreaParam()
{
	CString strParamName, strTemp, strDefaultName;
	CString strModifyInfo;
	CString strModelPath, strWorkStation;
	strModelPath.Format("%s", m_sAlgInitParam.cAlgModePath);
	strParamName.Format("%s\\CamAndTask\\AlgTask\\AtmFabricsDetect\\PixelAreaAdjPara.ini",
		strModelPath);
	char   cValue[1000];

	CString strErrorTypeFile, strCurrentPath;
	strCurrentPath = m_FileOperate.GetCurrentAppPath();

	strErrorTypeFile.Format("%s\\SysConfig\\SysErrType.ini", strCurrentPath);
	CString strKey;
	GetPrivateProfileString("??0", "??????????", "14", cValue, 100, strErrorTypeFile);
	int nTypeNum = atoi(cValue);
	double dInitAdjValue = 1;
	for (int i = 0; i < nTypeNum; i++)
	{
		s_ErrSizeAdjByPixAreaParam sErrSizeAdjByPixAreaParam;
		CString strName;
		strName.Format("??0????%d", i);
		GetPrivateProfileString(strName, "???", "1", cValue, 100, strErrorTypeFile);
		sErrSizeAdjByPixAreaParam.nErrorType = atoi(cValue);

		GetPrivateProfileString(strName, "????", "1", cValue, 100, strErrorTypeFile);

		if (m_cLanguage.m_nLanguage == 1)
		{
			GetPrivateProfileString(strName, "???????", "1", cValue, 100, strErrorTypeFile);
		}
		sErrSizeAdjByPixAreaParam.strErrorType.Format("%s", cValue);


		strKey.Format("%s-????????%dÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??ÔøΩÔøΩ??????", sErrSizeAdjByPixAreaParam.strErrorType,sErrSizeAdjByPixAreaParam.nErrorType);
		GetPrivateProfileString(strKey, "?????????ÔøΩÔøΩ???", "3", cValue, 100, strParamName);
		sErrSizeAdjByPixAreaParam.nSplitNum= atoi(cValue);
		WritePrivateProfileString(strKey, "?????????ÔøΩÔøΩ???", cValue, strParamName);

		GetPrivateProfileString(strKey, "??????ÔøΩÔøΩ??", "0", cValue, 100, strParamName);
		sErrSizeAdjByPixAreaParam.bIsEnableAdj = atoi(cValue);
		WritePrivateProfileString(strKey, "??????ÔøΩÔøΩ??", cValue, strParamName);


		int nErrSplitNum = sErrSizeAdjByPixAreaParam.nSplitNum;
	
		for (int i = 0; i < nErrSplitNum; i++)
		{
			CString  csTemp, csDefPixel;
			csTemp.Format("???%d?????", i);
			csDefPixel.Format("%d", i * 55);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.nPixelMin[i] = atoi(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%d?????", i);
			csDefPixel.Format("%d", (i + 1) * 55);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.nPixelMax[i] = atoi(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%d???????", i);
			csDefPixel.Format("%d", 0);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.nGrayMeanMin[i] = atoi(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%d???????", i);
			csDefPixel.Format("%d", 255);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.nGrayMeanMax[i] = atoi(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%dRaÔøΩÔøΩ?????", i);
			csDefPixel.Format("%.6lf", dInitAdjValue);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.dRaAdjCoff[i] = atof(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%dRbÔøΩÔøΩ?????", i);
			csDefPixel.Format("%.6lf", dInitAdjValue);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.dRbAdjCoff[i] = atof(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);

			csTemp.Format("???%d???ÔøΩÔøΩ?????", i);
			csDefPixel.Format("%.6lf", dInitAdjValue);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSizeAdjByPixAreaParam.dAreaAdjCoff[i] = atof(cValue);
			WritePrivateProfileString(strKey, csTemp, cValue, strParamName);
		}
		m_vecErrSizeAdjByPixels.push_back(sErrSizeAdjByPixAreaParam);
	}
}
//  [11/1/2023 zhaoliang]???ÔøΩÔøΩ???????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????ÔøΩÔøΩ??
void CCheck::AdjErrSizeByPixel(s_sErrorInfo &sErrorInfo)
{
	for (int i = 0; i < m_vecErrSizeAdjByPixels.size(); i++)
	{
		if (sErrorInfo.bytErrorType == m_vecErrSizeAdjByPixels[i].nErrorType)
		{
			if (m_vecErrSizeAdjByPixels[i].bIsEnableAdj)
			{
				for (int j = 0; j < m_vecErrSizeAdjByPixels[i].nSplitNum; j++)
				{
					//?????ÔøΩÔøΩ??????????????????area
					if (sErrorInfo.vcCheckResultCode.size() == 1)
					{
						if (sErrorInfo.nResvered[9] >= m_vecErrSizeAdjByPixels[i].nPixelMin[j] &&
							sErrorInfo.nResvered[9] < m_vecErrSizeAdjByPixels[i].nPixelMax[j])
						{
							if (sErrorInfo.vcCheckResultCode[0] >= m_vecErrSizeAdjByPixels[i].nGrayMeanMin[j] &&
								sErrorInfo.vcCheckResultCode[0] < m_vecErrSizeAdjByPixels[i].nGrayMeanMax[j])
							{
								sErrorInfo.dRa *= m_vecErrSizeAdjByPixels[i].dRaAdjCoff[j];
								sErrorInfo.dRb *= m_vecErrSizeAdjByPixels[i].dRbAdjCoff[j];
								sErrorInfo.dArea *= m_vecErrSizeAdjByPixels[i].dAreaAdjCoff[j];
							}
							else  if (sErrorInfo.vcCheckResultCode[0] > m_vecErrSizeAdjByPixels[i].nGrayMeanMax[j])
							{
								if (i != m_vecErrSizeAdjByPixels.size() - 1)
								{
									sErrorInfo.dRa *= m_vecErrSizeAdjByPixels[i+1].dRaAdjCoff[j];
									sErrorInfo.dRb *= m_vecErrSizeAdjByPixels[i+1].dRbAdjCoff[j];
									sErrorInfo.dArea *= m_vecErrSizeAdjByPixels[i+1].dAreaAdjCoff[j];
								}
							}
							else if (sErrorInfo.vcCheckResultCode[0] < m_vecErrSizeAdjByPixels[i].nGrayMeanMin[j])
							{
								if (i>0)
								{
									sErrorInfo.dRa *= m_vecErrSizeAdjByPixels[i - 1].dRaAdjCoff[j];
									sErrorInfo.dRb *= m_vecErrSizeAdjByPixels[i - 1].dRbAdjCoff[j];
									sErrorInfo.dArea *= m_vecErrSizeAdjByPixels[i - 1].dAreaAdjCoff[j];
								}
							}
						}
					}
				}
			}
			break;
		}
	}
}
//  [11/5/2023 zhaoliang]????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????? ?????????????????ÔøΩÔøΩ??ÔøΩÔøΩ????????
BOOL CCheck::CalSizeByPythagorean(HObject hoErrReg, HTuple &hv_Ra, HTuple &hv_Rb, double dResH, double dResV)
{
	try
	{
		HTuple hv_Ra1, hv_Rb1, hv_Phi,hv_sinRa, hv_cosRa, hv_A, hv_Row, hv_Column, hv_RealRa, hv_RealRb;
		HTuple hv_sinRb, hv_cosRb, hv_phiRb, hv_raC1, hv_raC2, hv_rbC1, hv_rbC2;
		EllipticAxis(hoErrReg, &hv_Ra1, &hv_Rb1, &hv_Phi);
		AreaCenter(hoErrReg, &hv_A, &hv_Row, &hv_Column);

		hv_RealRa = hv_Ra;
		hv_RealRb = hv_Rb;
		
		//??ÔøΩÔøΩ?????2?????? ??ÔøΩÔøΩ??????????????????
		TupleSin(hv_Phi, &hv_sinRa);
		TupleCos(hv_Phi, &hv_cosRa);
		hv_raC1 = ((hv_RealRa * 2)*hv_sinRa)*dResV;
		hv_raC2 = ((hv_RealRa * 2)*hv_cosRa)*dResH;
		TupleSqrt((hv_raC1*hv_raC1) + (hv_raC2*hv_raC2), &hv_Ra);
		//*??????????????????
		if (hv_Phi > 0)
		{
			hv_phiRb = 1.57 - hv_Phi;
		}
		else
		{
			hv_phiRb = -1.57 - hv_Phi;
		}
		TupleSin(hv_phiRb, &hv_sinRb);
		TupleCos(hv_phiRb, &hv_cosRb);
		hv_rbC1 = ((hv_RealRb * 2)*hv_sinRb)*dResV;
		hv_rbC2 = ((hv_RealRb * 2)*hv_cosRb)*dResH;
		TupleSqrt((hv_rbC1*hv_rbC1) + (hv_rbC2*hv_rbC2), &hv_Rb);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CalSizeByPythagorean():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CalSizeByPythagorean()-??");
		return TRUE;
	}
	return FALSE;
}
BOOL CCheck::AdjErrSizebyPieceWise(HObject ho_Image, HObject hoErrReg, double dResH, double dResV, BOOL blight, s_sErrorInfo &sErrorInfo)
{
	try
	{
		HObject  ho_ConnectedRegions, ho_RegionTrans, ho_ObjectSelected;
		HObject  ho_ImageReduced, ho_Region1, ho_Region2, ho_RegionTrans1;
		HObject  ho_RegionDifference, ho_ConnectedRegions1, ho_VerF;
		HObject  ho_VerZ, ho_Ver, ho_Hor;

		HTuple  hv_Ra1, hv_Rb1, hv_Phi1;
		HTuple  hv_sinRa, hv_cosRa, hv_raC1;
		HTuple  hv_raC2, hv_ra, hv_phiRb, hv_DegRb, hv_sinRb, hv_cosRb;
		HTuple  hv_rbC1, hv_rbC2, hv_rb, hv_scale, hv_Area, hv_Row;
		HTuple  hv_Column, hv_phi, hv_Deg, hv_Number, hv_Indices;
		HTuple  hv_Index, hv_Mean, hv_Deviation;
		HTuple  hv_weight, hv_RealA, hv_RealRa, hv_RealRb, hv_Mean1;
		HTuple  hv_Deviation1, hv_Area2, hv_weight2, hv_rbV, hv_SumRa;
		HTuple  hv_LengthRa, hv_rbH, hv_SumRb, hv_LengthRb, hv_Deg3;
		HTuple  hv_A1, hv_Ra, hv_Rb, hv_A;

		hv_weight = 1;
		hv_RealA = 0;
		hv_RealRa = 0;
		hv_RealRb = 0;
		Intensity(hoErrReg, ho_Image, &hv_Mean, &hv_Deviation);
		//??????????ÔøΩÔøΩ?????
		ReduceDomain(ho_Image, hoErrReg, &ho_ImageReduced);
		if (blight)
		{
			Threshold(ho_ImageReduced, &ho_Region1, hv_Mean, 255);
		}
		else
		{
			Threshold(ho_ImageReduced, &ho_Region1, 0, hv_Mean);
		}
		
		AreaCenter(ho_Region1, &hv_Area, &hv_Row, &hv_Column);
		RegionFeatures(ho_Region1, "ra", &hv_ra);
		RegionFeatures(ho_Region1, "rb", &hv_rb);
		if (0 != (hv_Area <= 2))
		{
			RegionFeatures(hoErrReg, "width", &hv_ra);
			RegionFeatures(hoErrReg, "height", &hv_rb);
			hv_ra = hv_ra / 4;
			hv_rb = hv_rb / 4;
		}
		else
		{
			TupleMax2(hv_ra, 0.25, &hv_ra);
			TupleMax2(hv_rb, 0.25, &hv_rb);
		}

		hv_RealA += hv_Area*hv_weight;
		hv_RealRa += hv_ra*hv_weight;
		hv_RealRb += hv_rb*hv_weight;

		if (blight)
		{
			Threshold(ho_ImageReduced, &ho_Region2, 0, hv_Mean);
		}
		else
		{
			Threshold(ho_ImageReduced, &ho_Region2, hv_Mean, 255);
		}
		
		ShapeTrans(ho_Region1, &ho_RegionTrans1, "rectangle1");
		Difference(ho_Region2, ho_RegionTrans1, &ho_RegionDifference);
		Intensity(ho_RegionDifference, ho_Image, &hv_Mean1, &hv_Deviation1);
		AreaCenter(ho_Region2, &hv_Area2, &hv_Row, &hv_Column);
		if (hv_Mean > 0 && hv_Mean1 > 0)
		{
			hv_weight2 = hv_Mean / hv_Mean1;
		}
		else
		{
			hv_weight2 = 1;
		}

		Connection(ho_RegionDifference, &ho_ConnectedRegions1);

		SelectShape(ho_ConnectedRegions1, &ho_VerF, "phi", "and", -1.6, -1.5);
		SelectShape(ho_ConnectedRegions1, &ho_VerZ, "phi", "and", 1.5, 1.6);
		ConcatObj(ho_VerF, ho_VerZ, &ho_Ver);
		RegionFeatures(ho_Ver, "width", &hv_rbV);
		TupleSum(hv_rbV, &hv_SumRa);
		TupleLength(hv_SumRa, &hv_LengthRa);
		if (0 != (hv_LengthRa == 0))
		{
			hv_SumRa = 0;
		}

		SelectShape(ho_ConnectedRegions1, &ho_Hor, "phi", "and", -0.1, 0.1);
		RegionFeatures(ho_Hor, "height", &hv_rbH);
		TupleSum(hv_rbH, &hv_SumRb);
		TupleLength(hv_SumRb, &hv_LengthRb);
		if (0 != (hv_LengthRb == 0))
		{
			hv_SumRb = 0;
		}

		if (0 != (hv_Area <= 2))
		{
			if (0 != (hv_ra > hv_rb))
			{
				hv_SumRa = 1.0 / 2;
				hv_SumRb = 1.0 / 2;
			}
			else
			{
				hv_SumRa = 0;
				hv_SumRb = 1;
			}
		}
		else
		{
			TupleMax2(hv_SumRa, 0.25, &hv_SumRa);
			TupleMax2(hv_SumRb, 0.25, &hv_SumRb);
		}

		if (0 != (hv_Area <= 2))
		{
			hv_RealA += (hv_Area2*hv_weight2) / 2;
		}
		else
		{
			hv_RealA += hv_Area2*hv_weight2;
		}

		hv_RealRa += (hv_SumRa*hv_weight2) / 2;
		hv_RealRb += (hv_SumRb*hv_weight2) / 2 * (dResH / dResV);
		
		/*if (0 != (hv_Area == 1))
		{
			hv_RealRa = 0.5;
			hv_RealRb = 0.5;
		}*/

		CalSizeByPythagorean(hoErrReg, hv_RealRa, hv_RealRb, dResH, dResV);

		sErrorInfo.dArea = hv_RealA[0].D()*dResH*dResV;
		sErrorInfo.dRa = hv_RealRa[0].D();
		sErrorInfo.dRb = hv_RealRb[0].D();
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "AdjErrSizebyPieceWise():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "AdjErrSizebyPieceWise()-??");
		return TRUE;
	}
}
//  [11/10/2022 zhaoliang]??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩ????
void CCheck::ReadErrTypeSplitRes()
{
	CString strName;
	CString strInitValueRes;
	double   dInitValueRes = 0;
	dInitValueRes = m_sAlgInitParam.lstImageInfo.begin()->dResolutionH*m_sAlgInitParam.lstImageInfo.begin()->dResolutionV;
	strInitValueRes.Format("%lf", dInitValueRes);
	double dResolution;

	CString strParamName, strTemp,strDefaultName;
	CString strModifyInfo;
	CString strModelPath, strWorkStation;
	strModelPath.Format("%s", m_sAlgInitParam.cAlgModePath);
	strParamName.Format("%s\\CamAndTask\\AlgTask\\AtmFabricsDetect\\AtmFabricsDetectPara.ini",
		strModelPath);
	char   cValue[1000];


	CString strErrorTypeFile, strCurrentPath;
	strCurrentPath = m_FileOperate.GetCurrentAppPath();

	strErrorTypeFile.Format("%s\\SysConfig\\SysErrType.ini", strCurrentPath);
	CString strKey;
	GetPrivateProfileString("??0", "??????????", "14", cValue, 100, strErrorTypeFile);
	int nTypeNum = atoi(cValue);

	m_vecErrResSplit.clear();
	//  [11/18/2022 zhaoliang]?????????ÔøΩÔøΩ
	int nCamNum = m_sAlgInitParam.lstImageInfo.size();

	if (nCamNum > 1)
	{
		m_dCombinoField = m_sAlgInitParam.lstImageInfo.begin()->nWidth*nCamNum - m_sAlgInitParam.lstOverLapRange.begin()->dOverLapRange / m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
	}
	else if (nCamNum == 1)
	{
		m_dCombinoField = m_sAlgInitParam.lstImageInfo.begin()->nWidth;
	}
	
	for (int i = 0; i < nTypeNum; i++)
	{
		s_ErrResSplit stErrResSplit;

		strName.Format("??0????%d", i);
		GetPrivateProfileString(strName, "???", "1", cValue, 100, strErrorTypeFile);
		stErrResSplit.nErrorType = atoi(cValue);

		GetPrivateProfileString(strName, "????", "1", cValue, 100, strErrorTypeFile);
		
		if(m_cLanguage.m_nLanguage==1)
		{
			GetPrivateProfileString(strName, "???????", "1", cValue, 100, strErrorTypeFile);
		}
		stErrResSplit.strErrorType.Format("%s", cValue);


		strKey.Format("????????%d??????", stErrResSplit.nErrorType);
		GetPrivateProfileString(strKey, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩ???", "15",cValue, 100, strParamName);

		int nErrSplitNum = atoi(cValue);
		double dSegPosLength = m_dCombinoField / nErrSplitNum;
		for (int i = 0; i < nErrSplitNum; i++)
		{
			s_ErrSplitCalib  sErrSplitCalib;
			CString  csTemp, csDefPixel;
			csTemp.Format("???%d?????", i);
			csDefPixel.Format("%d", i * 5);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.nMin = atoi(cValue);

			csTemp.Format("???ÔøΩÔøΩ??%d??", i);
			csDefPixel.Format("%0.0f", i *dSegPosLength);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.nMinPos = atoi(cValue);

			if (i == nErrSplitNum - 1)
			{
				sErrSplitCalib.nMax = 9999999;
				sErrSplitCalib.nMaxPos = m_dCombinoField;
			}
			else
			{
				csTemp.Format("???%d?????", i);
				csDefPixel.Format("%d", (i + 1) * 5);
				GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
				sErrSplitCalib.nMax = atoi(cValue);

				csTemp.Format("???ÔøΩÔøΩ??%d??", i);
				csDefPixel.Format("%0.0f", (i + 1) * dSegPosLength);
				GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
				sErrSplitCalib.nMaxPos = atoi(cValue);
			}


			csTemp.Format("???%d?????", i);
			csDefPixel.Format("%.16lf", dInitValueRes);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.dRes = atof(cValue);

			csTemp.Format("???ÔøΩÔøΩ??%d?????", i);
			csDefPixel.Format("%.16lf", dInitValueRes);
			GetPrivateProfileString(strKey, csTemp, csDefPixel, cValue, 100, strParamName);
			sErrSplitCalib.dPosRes = atof(cValue);

			stErrResSplit.vecErrSplitCalib.push_back(sErrSplitCalib);
		}

		m_vecErrResSplit.push_back(stErrResSplit);
	}
}
s_Status CCheck::Init(const s_AlgInitParam& sAlgInitParam, s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType)
{
	m_sAlgInitParam = sAlgInitParam;

	//  [8/8/2023 zhaoliang]????????????????????
	m_cLanguage.InitLanguage("AtmConfig\\AtmPublicLib\\AtmFabricsDetect\\Translate.ini",1);

	//  [1/23/2022 zhaoliang]?ÔøΩÔøΩ??????????ÔøΩÔøΩ
	if (sAlgInitParam.nCheckMode == 4)
	{
		m_bStationHole = TRUE;
	}
	else
	{
		m_bStationHole = FALSE;
	}

	m_bSmallWidthProduct = FALSE;
	m_bFirst = TRUE;


	char cValue[100];
	string sDisPlayControlParamPath = m_sAlgInitParam.cAlgModePath;
	sDisPlayControlParamPath = sDisPlayControlParamPath.replace(sDisPlayControlParamPath.find("AtmModel\\") + 9,
		sDisPlayControlParamPath.size() - (sDisPlayControlParamPath.find("AtmModel\\") + 9), "DisPlayControlParam.ini");
	m_sDisPlayPath = sDisPlayControlParamPath.c_str();
	GetPrivateProfileString("???????", "???????", "??", cValue, 100, sDisPlayControlParamPath.c_str());
	WritePrivateProfileString("???????", "???????", cValue, sDisPlayControlParamPath.c_str());
	CString   sClientName = cValue;

	CString sWorkStationID, sOut;
	sWorkStationID.Format("??ÔøΩÔøΩ%d", m_nCurWorkStationID);
	GetPrivateProfileString(sWorkStationID, "????", "-1", cValue, 100, sDisPlayControlParamPath.c_str());
	m_nLeft = atoi(cValue);
	GetPrivateProfileString(sWorkStationID, "????", "-1", cValue, 100, sDisPlayControlParamPath.c_str());
	m_nRight = atoi(cValue);

	//  [7/12/2023 zhaoliang]????????????????
	GetPrivateProfileString("???????", "?????????ÔøΩÔøΩ??", "208", cValue, 100, sDisPlayControlParamPath.c_str());
	m_nZoomWidth = atoi(cValue);
	WritePrivateProfileString("???????", "?????????ÔøΩÔøΩ??", cValue, m_sDisPlayPath);
	GetPrivateProfileString("???????", "??????????ÔøΩÔøΩ??", "170", cValue, 100, sDisPlayControlParamPath.c_str());
	m_nZoomHeight = atoi(cValue);
	WritePrivateProfileString("???????", "??????????ÔøΩÔøΩ??", cValue, m_sDisPlayPath);
	GetPrivateProfileString("???????", "??????????ÔøΩÔøΩ??", "208", cValue, 100, sDisPlayControlParamPath.c_str());
	m_nCropSizeByCls = atoi(cValue);
	WritePrivateProfileString("???????", "??????????ÔøΩÔøΩ??", cValue, m_sDisPlayPath);

	//  [8/5/2023 zhaoliang]
	GetPrivateProfileString("???????", "?????????????", "4", cValue, 100, sDisPlayControlParamPath.c_str());
	m_CfgData.nHolePixelThresh = atoi(cValue);
	WritePrivateProfileString("???????", "?????????????", cValue, m_sDisPlayPath);


	//  [5/18/2017 zhaoliang]?????????????
	CString  strProductPath, strModelPath;
	strModelPath = m_sAlgInitParam.cAlgModePath;
	//strModelPath = strModelPath + "\\";
	int npos = strModelPath.ReverseFind('\\');
	//strProductPath = strModelPath.Mid(0, npos - 1);
	//npos = strProductPath.ReverseFind('\\');
	//strProductPath = strProductPath.Mid(0, npos + 1);
	strProductPath.Format("%sProductType.ini", strModelPath.Mid(0, npos + 1));
	m_strProductPath = strProductPath;
	m_nProductType = GetPrivateProfileInt("???????", "?????????", -1, strProductPath);//????????
	if (m_nProductType == -1)
	{
		m_nProductType = 2;
		WritePrivateProfileString("???????", "?????????", "2", strProductPath);
	}
	if (sClientName == "???????" || sClientName == "???????"|| sClientName == "???????"||sClientName == "?????"||sClientName == "???????")
	{
		m_nProductType = 2;
	}
	m_sClientName = sClientName;
	//??????????ÔøΩÔøΩ??
	CString str;
	str.Format("%s", m_sAlgInitParam.cAlglogPath);
	if (str.GetAt(str.GetLength() - 1) == '\\')
	{
		m_strLogPath.Format("%sAtmFabricsDetect\\", m_sAlgInitParam.cAlglogPath);
	}
	else
	{
		m_strLogPath.Format("%s\\AtmFabricsDetect\\", m_sAlgInitParam.cAlglogPath);
	}

	m_FileOperate.CreateMultiLevelPath(m_strLogPath);
	m_FileOperate.InitFile(m_strLogPath);
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "???:?????");

	CString  csFile;
	csFile.Format("%s\\CamAndTask\\AlgTask\\AtmFabricsDetect\\AtmFabricsDetectPara.ini", m_sAlgInitParam.cAlgModePath);
	GetPrivateProfileString("??????", "??????", "2", cValue, 100, csFile);
	m_nClassfiyMethod = int(atof(cValue));
	if (m_nProductType == 2 && m_nClassfiyMethod == 2)
	{
		ReadErrorType();
	}
	else
	{
		ReadErrType();
	}

	InitAlgParam(psCheckParams, nAlgTypID, nAppType);
	m_psCheckParams = psCheckParams;


	//  [11/10/2022 zhaoliang]??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩ????
	ReadErrTypeSplitRes();

	//  [11/2/2023 zhaoliang]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??ÔøΩÔøΩ?????
	ReadErrSizeAdjByPixAreaParam();

	//  [3/28/2023 zhaoliang] ????????ÔøΩÔøΩ???
	m_strCamSetFile.Format("%s\\CameraParamSet.ini", m_sAlgInitParam.cAlgModePath);
	ReadCameraParam(m_strCamSetFile);

	m_nAlgType = nAlgTypID;
	m_nAppType = nAppType;

	SetSystem("parallelize_operators", "true");
	SetSystem("thread_num", "default");
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "???:????????");
	list<s_StationImageInfo>::iterator itStationImageInfo;
	itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();

	//  [6/21/2023 zhaoliang]????????????2?????????
	if (m_pImageBuffer==NULL)
	{
		int nCamNum = m_sAlgInitParam.lstImageInfo.size();
		m_pImageBuffer = new BYTE[itStationImageInfo->nWidth*itStationImageInfo->nHeight * 8 * nCamNum + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 10000];
	}
	if (m_sAlgInitParam.lstImageInfo.begin()->nChannels == 1)
		return m_sStatus;
	if (m_pImageBufferR == NULL)
	{
		int nCamNum = m_sAlgInitParam.lstImageInfo.size();
		m_pImageBufferR = new BYTE[itStationImageInfo->nWidth * itStationImageInfo->nHeight * 8 * nCamNum + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 10000];
	}
	if (m_pImageBufferG == NULL)
	{
		int nCamNum = m_sAlgInitParam.lstImageInfo.size();
		m_pImageBufferG = new BYTE[itStationImageInfo->nWidth * itStationImageInfo->nHeight * 8 * nCamNum + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 10000];
	}
	if (m_pImageBufferB == NULL)
	{
		int nCamNum = m_sAlgInitParam.lstImageInfo.size();
		m_pImageBufferB = new BYTE[itStationImageInfo->nWidth * itStationImageInfo->nHeight * 8 * nCamNum + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 10000];
	}
	return m_sStatus;
}

//????????
//******************************************************************************//
//????:????????
//????:
//	strTaskName    ??????????
//  lstRegion      ???????????ÔøΩÔøΩ??????????
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::LoadTask(const char *strTaskName, const s_StandParam sStandParam, const int nWorkStationID, list<s_RegionProperty> &lstRegion, const s_AutoExtParam sAutoExtParam, PRODUCTTYPE eumProductType)
{
	//????????ÔøΩÔøΩ??
	try
	{
		HalconCpp::SetHcppInterfaceStringEncodingIsUtf8(false);
		s_Status status;
		m_sStatus = status;
		m_enumProduct = eumProductType;
		m_sStandParam = sStandParam;
		m_lstRegion = &lstRegion;
		m_sAutoExtParam = sAutoExtParam;

		//  [3/29/2023 zhaoliang]????ÔøΩÔøΩ?mm??ÔøΩÔøΩ
		m_sAutoExtParam.nLErosion = sAutoExtParam.nLErosion/ m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
		m_sAutoExtParam.nRErosion = sAutoExtParam.nRErosion/m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
		//  [3/28/2023 zhaoliang]?????ÔøΩÔøΩ???
		m_nCurWorkStationID = nWorkStationID;

		if (lstRegion.size() > 0)
		{
			m_bIsAutoExt = FALSE;
		}
		else if (lstRegion.size() == 0)
		{
			m_bIsAutoExt = TRUE;
		}

		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "???:????????");
		m_strTaskName = strTaskName;
		m_strAlgName.Format("AtmFabricsDetect");
		m_strTaskPath.Format("%s\\CamAndTask\\AlgTask\\%s", m_sAlgInitParam.cAlgModePath, m_strAlgName);

		//???????
		m_FileOperate.CreateMultiLevelPath(m_strTaskPath);
		//?????????
		//Free();
		//?????????????
		CString  strFileName;
		strFileName.Format("%s\\AtmFabricsDetectPara.ini", m_strTaskPath);

		BOOL bRet = m_FileOperate.IsFileExist(strFileName);
		if (!bRet)
		{
			InitAlgParam(m_psCheckParams, m_nAlgType, m_nAppType);
		}
		else
		{
			GetAlgParam(m_psCheckParams, m_nAppType);
		}
		//?????????????????????????????????? ?????????????ÔøΩÔøΩ????????????ÔøΩÔøΩ??
		
		ReadPara(strFileName);
			

		//???Halcon_GPU????
		if (m_bIsEnableGPU)
		{
			HTuple  DeviceIDs, Index, DeviceName, DeviceVendor;
			CString strFlow;
			QueryAvailableComputeDevices(&DeviceIDs);
			for (Index = 0; Index <= (DeviceIDs.TupleLength()) - 1; Index += 1)
			{
				GetComputeDeviceInfo(DeviceIDs[Index], "name", &DeviceName);
				GetComputeDeviceInfo(DeviceIDs[Index], "vendor", &DeviceVendor);
				if (DeviceVendor == "NVIDIA Corporation")
				{
					OpenComputeDevice(HTuple(DeviceIDs[Index]), &m_DeviceHandle);
					break;
				}
			}
			if (m_DeviceHandle.TupleLength() > 0)
			{
				HTuple hFunction;
				hFunction = "gray_histo";
				TupleConcat(hFunction, "soble_amp", &hFunction);
				TupleConcat(hFunction, "mean_image", &hFunction);
				TupleConcat(hFunction, "derivate_gauss", &hFunction);

				InitComputeDevice(m_DeviceHandle, hFunction);
			}
		}
		string strAlgPath(m_sAlgInitParam.cAlgPath);
		//  [3/24/2023 zhaoliang]?????????ÔøΩÔøΩ????????????? ????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ?????ÔøΩÔøΩ?????
		if (m_bStationHole && m_nProductType == 2&&m_sClientName!="?????")
		{
			return m_sStatus;
		}
		else
		{
			if (m_CfgData.nClassfiyMethod == 1)
			{

				if (m_hCaffeDll1 == NULL)
				{
					CString CS_DLLName;
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "???????????????");
#ifdef _DEBUG
					CS_DLLName = "classification_x64D.dll";
#else
					CS_DLLName = "classification_x64.dll";
#endif // _DEBUG

					m_hCaffeDll1 = ::LoadLibrary(CS_DLLName);
					if (m_hCaffeDll1 != NULL)
					{
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "??????????????????????");
					}
					else
					{
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "??????????????????????");
					}

					typedef void(*NetInit)(string model_file, string trained_file, string mean_file, string label_file);
					NetInit NetInit_;

					NetInit_ = (NetInit)GetProcAddress(m_hCaffeDll1, MAKEINTRESOURCE(1));


					string model_file = strAlgPath + "\\AtmPublicLib\\AlgDeep\\deploy.prototxt";
					string trained_file = strAlgPath + "\\AtmPublicLib\\AlgDeep\\classfiy.caffemodel";
					string mean_file = strAlgPath + "\\AtmPublicLib\\AlgDeep\\imagenet_mean.binaryproto";
					string label_file = strAlgPath + "\\AtmPublicLib\\AlgDeep\\label.txt";

					NetInit_(model_file, trained_file, mean_file, label_file);
				}
			}
			else if (m_CfgData.nClassfiyMethod == 2)
			{
				//[7/2/2019 cby]
				CString str;
				HTuple htT1, htT2;
				CountSeconds(&htT1);


				HTuple hv_Exception;
				CString strCurrentPath;
				strCurrentPath = m_FileOperate.GetCurrentAppPath();
				string modelpath;
				if (m_nProductType == 2)
				{
					if (m_bStationHole)
					{
						modelpath = strCurrentPath + "\\classifier_BackLit.hdl";
					}
					else
					{
						modelpath = strCurrentPath + "\\classifier.hdl";
					}
				}
				else
				{
					modelpath = strAlgPath + "\\AtmPublicLib\\AlgDeep\\classifier_frabic.hdl";
				}

				m_htFileName = HTuple(modelpath.c_str());
				if (!m_bInitHalDeep)
				{
					ReadDlClassifier(m_htFileName, &m_htDLClassifierHandle);
					SetDlClassifierParam(m_htDLClassifierHandle, "batch_size", 1);
					try
					{
						if (m_DeviceHandle.TupleLength() > 0)
						{
							SetDlClassifierParam(m_htDLClassifierHandle, "runtime", "gpu");
						}
						else
						{
							SetDlClassifierParam(m_htDLClassifierHandle, "runtime", "cpu");
						}
						
						//m_htRuntime = "cpu";
					}
					catch (HException &HDevExpDefaultException)
					{
						CString str = HDevExpDefaultException.ErrorMessage().Text();
						HDevExpDefaultException.ToHTuple(&hv_Exception);
						//Keep the 'cpu' runtime if switching to 'gpu' failed.
						//m_htRuntime = "cpu";
					}
					////This initializes the runtime environment immediately.
					//HTuple hvRunTime;
					//GetDlClassifierParam(m_htDLClassifierHandle,"runtime",&hvRunTime);
					//CString str=hvRunTime.S();
					if (m_nAppType == 1)
					{
						try
						{
							SetDlClassifierParam(m_htDLClassifierHandle, "runtime_init", "immediately");
						}
						catch (HException& e)
						{
							std::string strE = e.ErrorMessage();
							std::string strP = e.ProcName();
							strE = "AutoExtractRegion():" + strP + strE;
							m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
						}
					}
					m_bInitHalDeep = TRUE;
				}
				CountSeconds(&htT2);
				double dTime = htT2[0].D() - htT1[0].D();
				str.Format("time:%fms", dTime * 1000);
				if (m_nProductType == 2 && m_nClassfiyMethod == 2)
				{
					// ????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????
					CString   strLeiBiePath;
					if (m_bStationHole)
					{
						strLeiBiePath.Format("%sSysConfig\\ErrTypeMatchHole.txt", strCurrentPath);
					}
					else
					{
						strLeiBiePath.Format("%sSysConfig\\ErrTypeMatch.txt", strCurrentPath);
					}
						
					m_bIsLabelFileExist = m_FileOperate.IsFileExist(strLeiBiePath);
					BOOL bHasMatch = FALSE;
					if (m_bIsLabelFileExist)
					{
						HTuple hv_Classes;
						string sLabel;
						char c_Temp[128];
						int nIndex;
						GetDlClassifierParam(m_htDLClassifierHandle, "classes", &hv_Classes);
						for (int j = 0; j < hv_Classes.TupleLength(); j++)
						{
							sLabel = hv_Classes[j].S();
							GetPrivateProfileString(sLabel.c_str(), "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", "-1", c_Temp, 128, strLeiBiePath);
							nIndex = atoi(c_Temp);
							GetPrivateProfileString(sLabel.c_str(), "???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??", "1", c_Temp, 128, strLeiBiePath);
							BOOL bErrReturn = atoi(c_Temp);
							bHasMatch = FALSE;
							for (int k = 0; k < m_vecErrorType.size(); k++)
							{
								if (m_vecErrorType.at(k).nErrorType == nIndex)
								{
									pair<string, BOOL> PairTemp;
									PairTemp.first = sLabel;
									PairTemp.second = bErrReturn;
									m_vecErrorType.at(k).vecLeiBie.push_back(PairTemp);
									bHasMatch = TRUE;
									break;
								}
							}
							if (!bHasMatch)
							{
								AfxMessageBox("ErrTypeMatch.txt??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????SysErrType.ini???????????????????");
							}
						}
					}
					else
					{
						int nReturnValue = 0;
						nReturnValue = MessageBox(NULL, "ErrTypeMatch.txt??????,???????", "????", MB_YESNO | MB_ICONQUESTION);
						if (nReturnValue == IDYES)
						{
							HTuple hv_Classes;
							string sLabel;
							int nIndex = LB_ET_WHITE;
							GetDlClassifierParam(m_htDLClassifierHandle, "classes", &hv_Classes);
							for (int j = 0; j < hv_Classes.TupleLength(); j++)
							{
								sLabel = hv_Classes[j].S();
								for (int k = 0; k < m_vecErrorType.size(); k++)
								{
									if (m_vecErrorType.at(k).nErrorType == nIndex)
									{
										pair<string, BOOL> PairTemp;
										PairTemp.first = sLabel;
										PairTemp.second = 1;
										m_vecErrorType.at(k).vecLeiBie.push_back(PairTemp);
										break;
									}
								}
							}
						}
						else
						{
							m_sStatus.nErrorType = 1;
							return m_sStatus;
						}
					}
				}
			}
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "????????????????????");
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", "???:??????????");
		}
		m_bFirstCheck = TRUE;
		return m_sStatus;
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strP = e.ProcName();
		std::string strE = e.ErrorMessage();
		strE = "LoadTask():" +strP +"-" +strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}
	catch (...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "LoadTask()??");
		return m_sStatus;
	}

}

//?????
//******************************************************************************//
//????:?????
//????:NULL
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::Free()
{
	//AfxMessageBox("1");
	if (FlowLog.m_pthreadWriteLog == nullptr)
	{
		FlowLog.m_bReturn = FALSE;
	}
	else
	{
		FlowLog.m_bReturn = TRUE;
		DWORD  dwExitCode = 0;
		do
		{
			dwExitCode = 0;
			GetExitCodeThread(FlowLog.m_pthreadWriteLog, &dwExitCode);
		} while (STILL_ACTIVE == dwExitCode);
		FlowLog.m_pthreadWriteLog = nullptr;
		//FlowLog.Free();
	}
	//AfxMessageBox("2");
	if (m_nAppType == 1)
	{
		if (m_hCaffeDll1)
		{
			FreeLibrary(m_hCaffeDll1);
			m_hCaffeDll1 = NULL;
		}
		m_hCaffeDll1 = NULL;
		m_bInitCaffeDll = FALSE;
	}
	if (m_nAppType == 1)
	{
		//ClearDlClassifier(m_htDLClassifierHandle);
		//ClearDlClassifierResult(m_htDLClassifierResultHandle);
		//m_bInitHalDeep=FALSE;
	}
	//AfxMessageBox("3");
	m_MutiLocalThreshCheckAllLight.Free();
	//AfxMessageBox("4");
	m_MutiLocalThreshCheckAllDark.Free();
	//FlowLog.Free();
	Sleep(100);
	return m_sStatus;
}

//?????ÔøΩÔøΩ???
//******************************************************************************//
//????:?????ÔøΩÔøΩ???
//????:
//  s_MiddleResult ?ÔøΩÔøΩ???????
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::SetMiddleResult(const s_MiddleResult &sMiddleResult)
{
	//m_sMiddleResult.vsLocGroupResult = sMiddleResult.vsLocGroupResult;
	m_sMiddleResult = sMiddleResult;
	return m_sStatus;
}
//???????????????????????
void CCheck::MeasureExtractRegion(int  nMeasureNum, HObject hoImg, HTuple hvRangeWid, HTuple hvAmplitudeThreshold, HTuple hvROIWid, HTuple hvMeasureSmooth, HObject *hoRegion)
{
	HTuple   hvRow1Measure, hvRow2Measure;
	HTuple  hvColumn1Measure, hvColumn2Measure;
	HTuple  hvAmplitude1Measure, hvAmplitude2Measure;
	HTuple  hvWidthMeasure, hvDistanceMeasure;
	HTuple  hvHeight, hvWidth;
	GetImageSize(hoImg, &hvWidth, &hvHeight);
	GenEmptyRegion(hoRegion);
	//WriteObject(hoImg,"E:\\hoImg.hobj");
	if (nMeasureNum == 1)
		//for(int i=0;i<nMeasureNum;i++)
	{
		if (!m_bMsrHandle || m_nComMsrHandle != m_nComMark)
		{
			HTuple hvRowStart, hvRowEnd;
			HTuple hvColStart, hvColEnd;
			HTuple  hvTmpRow, hvTmpCol;
			HTuple  hvTmpPhi, hvTmpDr, hvTmpDc;
			HTuple  hvTmpLen1, hvTmpLen2;
			
			hvRowStart = hvHeight / 2;
			hvColStart = hvRangeWid;
			hvRowEnd = hvHeight / 2;
			hvColEnd = hvWidth - hvRangeWid;
			hvTmpRow = 0.5*(hvRowStart + hvRowEnd);
			hvTmpCol = 0.5*(hvColStart + hvColEnd);
			hvTmpDr = hvRowStart - hvRowEnd;
			hvTmpDc = hvColEnd - hvColStart;
			hvTmpPhi = hvTmpDr.TupleAtan2(hvTmpDc);
			double phi = hvTmpPhi[0].D();
			hvTmpLen1 = 0.5*(((hvTmpDr*hvTmpDr) + (hvTmpDc*hvTmpDc)).TupleSqrt());

			hvTmpLen2 = hvROIWid;
			GenMeasureRectangle2(hvTmpRow, hvTmpCol, hvTmpPhi, hvTmpLen1,
				hvTmpLen2, hvWidth, hvHeight, "nearest_neighbor", &m_htMsrHandleMeasure);
			m_bMsrHandle = TRUE;
			if (m_CfgData.bIsComPressCheck)
			{
				m_nComMsrHandle = 0;
			}
			else
			{
				m_nComMsrHandle = 1;
			}
		}
		MeasurePairs(hoImg, m_htMsrHandleMeasure, m_sAutoExtParam.fMeasureSmooth, m_sAutoExtParam.nGradientValue, "all",
			"all", &hvRow1Measure, &hvColumn1Measure, &hvAmplitude1Measure,
			&hvRow2Measure, &hvColumn2Measure, &hvAmplitude2Measure,
			&hvWidthMeasure, &hvDistanceMeasure);

		if (hvColumn1Measure.TupleLength() > 0)
		{
			HTuple hvWidth,hvMax,hvMaxIndex;
			//  [3/13/2023 zhaoliang]?????????????????????
			TupleSub(hvColumn2Measure, hvColumn1Measure, &hvWidth);
			TupleMax(hvWidth, &hvMax);
			TupleFind(hvWidth, hvMax, &hvMaxIndex);

			int col1 = hvColumn1Measure[hvMaxIndex].D();
			int col2 = hvColumn2Measure[hvMaxIndex].D();
			GenRectangle1(hoRegion, 0, col1, hvHeight - 1, col2);
		}
		
	}
}
void select_tuple_smaller(HTuple hv_Tuple, HTuple hv_Value, HTuple *hv_Indices)
{
	if (hv_Tuple.TupleLength() == 0)
		return;
	TupleFind((hv_Tuple - hv_Value).TupleSgn(), -1, &(*hv_Indices));
	if (0 != (HTuple((*hv_Indices)[0]) == -1))
	{
		(*hv_Indices) = HTuple();
	}
}
void select_tuple_larger(HTuple hv_Tuple, HTuple hv_Value, HTuple *hv_Indices)
{
	TupleFind((hv_Tuple - hv_Value).TupleSgn(), 1, &(*hv_Indices));
	if (0 != (HTuple((*hv_Indices)[0]) == -1))
	{
		(*hv_Indices) = HTuple();
	}
}
void TupleFindBetween(HTuple hvInPut, HTuple hvMin, HTuple hvMax, HTuple &hvOutPut)
{
	HTuple hv_Indices1, hv_Indices2, hvInter;
	select_tuple_smaller(hvInPut, hvMax, &hv_Indices1);
	select_tuple_larger(hvInPut, hvMin, &hv_Indices2);
	TupleIntersection(hv_Indices1, hv_Indices2, &hvInter);
	TupleSelect(hvInPut, hvInter, &hvOutPut);
}
BOOL bFindCoatFromCheckRegion(int nFoilGrayMin, int nFoilGrayMax, HTuple &hvLastEdge, int nFrontCoastDiffer, HTuple hv_VertProjection, HTuple hvAllEdge)
{
	HTuple hvCheckRange, hv_Wid, hv_Length, hvSortIdex, hv_Selected, hv_hMean, hvLeftCheckRegion, hvRightCheckRegion, hv_Indices1, hv_Indices2;
	//TupleFindBetween(hvAllEdge, sSpiltEdge.dLeft - 5, sSpiltEdge.dRight + 5, hvCheckRange);
	hvLastEdge = HTuple();
	hvCheckRange = hvAllEdge;
	if (hvCheckRange.TupleLength() < 2)
		return TRUE;
	hv_Length = hvCheckRange.TupleLength();
	hv_Wid = (hvCheckRange.TupleSelectRange(1, hv_Length - 1)) - (hvCheckRange.TupleSelectRange(0, hv_Length - 2));
	TupleSortIndex(hv_Wid, &hvSortIdex);
	int   nLeftTemp, nRightTemp;
	for (int i = hvSortIdex.TupleLength() - 1; i >= 0; i--)
	{
		nLeftTemp = hvCheckRange[hvSortIdex[i].I()].D();
		nRightTemp = hvCheckRange[hvSortIdex[i].I() + 1].D();
		TupleSelectRange(hv_VertProjection, nLeftTemp, nRightTemp, &hv_Selected);
		TupleMean(hv_Selected, &hv_hMean);
		if (nFoilGrayMin <= hv_hMean[0].D() && hv_hMean[0].D() <= nFoilGrayMax)
		{
			break;
		}
	}
	if (nFrontCoastDiffer != 0)
	{
		TupleFindBetween(hvCheckRange, 0, nLeftTemp + 5, hvLeftCheckRegion);
		TupleFindBetween(hvCheckRange, nRightTemp - 5, 99999999, hvRightCheckRegion);
		for (int i = 0; i < hvLeftCheckRegion.TupleLength() - 1; i++)
		{
			HTuple hvMeanTemp;
			HTuple  hvTempLeft, hvTempRight;
			TupleInt(hvLeftCheckRegion[i], &hvTempLeft);
			TupleInt(hvLeftCheckRegion[i + 1], &hvTempRight);
			TupleSelectRange(hv_VertProjection, hvTempLeft, hvTempRight, &hv_Selected);
			TupleMean(hv_Selected, &hvMeanTemp);
			if (abs(hvMeanTemp[0].D() - hv_hMean[0].D()) < nFrontCoastDiffer &&
				hvMeanTemp[0].D() >= nFoilGrayMin && hvMeanTemp[0].D() <= nFoilGrayMax)
			{
				nLeftTemp = hvLeftCheckRegion[i].D();
				break;
			}
		}
		for (int i = hvRightCheckRegion.TupleLength() - 1; i > 0; i--)
		{
			HTuple hvMeanTemp;
			HTuple  hvTempLeft, hvTempRight;
			TupleInt(hvRightCheckRegion[i - 1], &hvTempLeft);
			TupleInt(hvRightCheckRegion[i], &hvTempRight);
			TupleSelectRange(hv_VertProjection, hvTempLeft, hvTempRight, &hv_Selected);
			TupleMean(hv_Selected, &hvMeanTemp);
			if (abs(hvMeanTemp[0].D() - hv_hMean[0].D()) < nFrontCoastDiffer&&
				hvMeanTemp[0].D() >= nFoilGrayMin && hvMeanTemp[0].D() <= nFoilGrayMax)
			{
				nRightTemp = hvRightCheckRegion[i].D();
				break;
			}
		}
	}
	hvLastEdge.Append(nLeftTemp);
	hvLastEdge.Append(nRightTemp);
	return TRUE;
}

void CCheck::AutoExtractRegion_GetProductRegion(HObject &hoMaxArea, int nImageWid, int nImageHei)
{
	HObject hoRegionAll, hoDifference, hvLeftRegion, hvRightRegion;
	HTuple hvLeft, hvRight, hvLeftIndex, hvRightIndex, hvTop, hvLeftEdge, hvBottom, hvRightEdge;
	GenRectangle1(&hoRegionAll, 0, 0, nImageHei - 1, nImageWid);
	Difference(hoRegionAll, hoMaxArea, &hoDifference);
	ClosingCircle(hoDifference, &hoDifference, 31);
	Connection(hoDifference, &hoDifference);
	RegionFeatures(hoDifference, "column1", &hvLeft);
	RegionFeatures(hoDifference, "column2", &hvRight);
	TupleSortIndex(hvLeft, &hvLeftIndex);
	TupleSortIndex(hvRight, &hvRightIndex);
	SelectObj(hoDifference, &hvLeftRegion, hvLeftIndex[0].I() + 1);
	SelectObj(hoDifference, &hvRightRegion, hvRightIndex[hvRightIndex.TupleLength() - 1].I() + 1);
	SmallestRectangle1(hvLeftRegion, &hvTop, &hvLeftEdge, &hvBottom, &hvRightEdge);
	GenRectangle1(&hvLeftRegion, 0, hvLeftEdge, nImageHei, hvRightEdge);
	SmallestRectangle1(hvRightRegion, &hvTop, &hvLeftEdge, &hvBottom, &hvRightEdge);
	GenRectangle1(&hvRightRegion, 0, hvLeftEdge, nImageHei, hvRightEdge);
	Difference(hoRegionAll, hvLeftRegion, &hoRegionAll);
	Difference(hoRegionAll, hvRightRegion, &hoRegionAll);
	Connection(hoRegionAll, &hoRegionAll);
	SelectShapeStd(hoRegionAll, &hoMaxArea, "max_area", 70);
}

//?????????????
/**********************************************************************************/
// ???0??????????????????????????
// ???1??????????????????
// ???2??????????????????
s_Status CCheck::AutoExtractRegion(const s_AutoExtParam sAutoExtParam, HObject hoImg, HObject &hoRegion, BOOL bAlg)
{
	//m_sDisPlayPath = "";
	s_Status sTatus;
	try
	{
		HObject hoRegion1;
		HTuple htW, htH;
		int nWidthPixel = 0;
		HObject hoRegionConcat;
		GenEmptyObj(&hoRegionConcat);
		double dRegZoom = 10;
		HObject hoOriImage;
		hoOriImage = hoImg;
		if (!bAlg && m_CfgData.bIsComPressCheck)
		{
			ZoomImageFactor(hoImg, &hoImg, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "constant");
			hoOriImage = hoImg;
		}
		
		ZoomImageFactor(hoImg, &hoImg, 1, 1/ dRegZoom, "bilinear");
		GetImageSize(hoImg, &htW, &htH);

		if (m_CfgData.bIsComPressCheck)
		{
			nWidthPixel = sAutoExtParam.nProductWidth / m_sAlgInitParam.lstImageInfo.begin()->dResolutionH*m_CfgData.dComPressRatio / dRegZoom;
			m_nComMark = 0;
		}
		else
		{
			nWidthPixel = sAutoExtParam.nProductWidth / m_sAlgInitParam.lstImageInfo.begin()->dResolutionH / dRegZoom;
			m_nComMark = 1;
		}
		if (sAutoExtParam.nMethod == 0 || sAutoExtParam.nMethod == 3)
		{
			//hoRegion1=hoImg;
			//WriteObject(hoRegion1,"D://hoRegion1.hobj");

			HObject hoRegionThresh, hoConnectedRegions, hoSelectedRegions, hoRegionTrans, hoRegionBorder, hoRegionErosion, hoRegionDilation, hoSortedRegions, hoObjectSelected;
			HObject hoImageReduced, hoImagePart, hoRectangleT, hoRectangleB, hoRegionIntersectionT, hoRegionIntersectionB, hoRegionTransT, hoRegionTransB, hoRegionUnion;
			HTuple htAbsoluteHisto, htRelativeHistol, htMinThresh, htMaxThresh, htNumber, htRow1, htColumn1, htRow2, htColumn2;
			if (sAutoExtParam.nMethod == 0)
			{
				if (m_DeviceHandle.TupleLength() > 0)
				{
					ActivateComputeDevice(m_DeviceHandle);
					GrayHisto(hoImg, hoImg, &htAbsoluteHisto, &htRelativeHistol);
					DeactivateComputeDevice(m_DeviceHandle);
				}
				else
				{
					GrayHisto(hoImg, hoImg, &htAbsoluteHisto, &htRelativeHistol);
				}
				HistoToThresh(htAbsoluteHisto, sAutoExtParam.dSmoothCoef, &htMinThresh, &htMaxThresh);
				Threshold(hoImg, &hoRegionThresh, htMinThresh, htMaxThresh);
				OpeningCircle(hoRegionThresh, &hoRegionThresh, 5);
			}
			else if (sAutoExtParam.nMethod == 3)
			{
				FastThreshold(hoImg, &hoRegionThresh, sAutoExtParam.nDarkThre, sAutoExtParam.nLightThre, 20);
				FillUp(hoRegionThresh, &hoRegionThresh);
				OpeningCircle(hoRegionThresh, &hoRegionThresh, sAutoExtParam.fOpenCoef);
				ClosingCircle(hoRegionThresh, &hoRegionThresh, sAutoExtParam.fOpenCoef);
			}
			//WriteObject(hoImg,"D://hoImg.hobj");			
			Connection(hoRegionThresh, &hoConnectedRegions);
			
			//????????????????
			//SelectShape(hoConnectedRegions,&hoSelectedRegions,"column","and",htW/2-1500,htW/2+1500);
			SelectShapeStd(hoConnectedRegions, &hoSelectedRegions, "max_area", 70);
			//  [3/22/2024 zl]?????????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ÷µ?????????
			//WriteObject(hoImg, "D://hoImg.hobj");
			if(!m_bStationHole)
			{
				HTuple hvMean, hvDeviation;
				Intensity(hoSelectedRegions, hoImg, &hvMean, &hvDeviation);
				SelectGray(hoConnectedRegions, hoImg, &hoSelectedRegions, "mean", "and", hvMean - 30, hvMean + 30);
				Union1(hoSelectedRegions, &hoSelectedRegions);
				OpeningRectangle1(hoSelectedRegions, &hoSelectedRegions, 100, 1);
				FillUp(hoSelectedRegions, &hoSelectedRegions);
				ShapeTrans(hoSelectedRegions, &hoSelectedRegions, "rectangle1");
			}
			AutoExtractRegion_GetProductRegion(hoSelectedRegions, htW[0].D(), htH[0].D());
			ShapeTrans(hoSelectedRegions, &hoRegion, "rectangle1");
			//			SmallestRectangle1( hoRegion , &htRow1 , &htColumn1 , &htRow2 , &htColumn2 );
			HTuple htRegNum;
			CountObj(hoRegion, &htRegNum);
			int a = 0;
			a = htRegNum[0].D();
			if (htRegNum > 1)
			{
				ConcatObj(hoRegionConcat, hoRegion, &hoRegionConcat);
				SmallestRectangle1(hoRegionConcat, &htRow1, &htColumn1, &htRow2, &htColumn2);
			}
			else
			{
				SmallestRectangle1(hoRegion, &htRow1, &htColumn1, &htRow2, &htColumn2);
			}
			m_hValidRegion = hoRegion;
			if (m_nProductType == 1 && (htRegNum == 0 ||(nWidthPixel!=0&&(htColumn2 - htColumn1<nWidthPixel*0.7 || htColumn2 - htColumn1>nWidthPixel*1.3 || htRow2 - htRow1<htH*0.7 || htRow2 - htRow1>htH*1.3))))
			{
				ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
				sTatus.nErrorType = 1;
				std::string strE;
				strE = "?????????????";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
				return sTatus;
			}

		}
		else if (sAutoExtParam.nMethod == 1)
		{
			//WriteImage(hoImg,"bmp",0,"D://hoImg.bmp");
			//ReadImage(&hoImg,"D://Frame3-Width(8333).bmp");
			HTuple htHorProjection, htVertProjection, htFunction, htSmoothedFunction, htDerivativeF, htDerivativeS, hv_ZeroCrossings;
			HTuple hv_Y, hv_Indices1, hv_Indices2, hv_PositionOfSalientLine, hv_Length, htIndicesL, htIndicesR, hv_Wid, htMax, htMin, htAbs, htSub;
			GetImageSize(hoImg, &htW, &htH);
			//WriteTuple(htW,"D://htW.tup");
			HObject hoDomain;
			GetDomain(hoImg, &hoDomain);
			HTuple hvLeft, hvRight;
			RegionFeatures(hoDomain, "column2", &hvRight);
			//WriteObject(hoDomain,"D://hoDomain.hobj");
			GrayProjections(hoDomain, hoImg, "simple", &htHorProjection, &htVertProjection);
			//WriteTuple(htVertProjection,"D://htVertProjection.tup");
			CreateFunct1dArray(htVertProjection, &htFunction);
			//WriteTuple(htFunction,"D://htFunction.tup");
			SmoothFunct1dGauss(htFunction, m_sAutoExtParam.dSmoothCoef, &htSmoothedFunction);
			//WriteTuple(htSmoothedFunction,"D://htSmoothedFunction.tup");
			DerivateFunct1d(htSmoothedFunction, "first", &htDerivativeF);
			//WriteTuple(htDerivativeF,"D://htDerivativeF.tup");
			DerivateFunct1d(htSmoothedFunction, "second", &htDerivativeS);
			//WriteTuple(htDerivativeS,"D://htDerivativeS.tup");
			ZeroCrossingsFunct1d(htDerivativeS, &hv_ZeroCrossings);
			//WriteTuple(hv_ZeroCrossings,"D://hv_ZeroCrossings.tup");
			//???????????????????????????????????ÔøΩÔøΩ
			GetYValueFunct1d(htDerivativeF, hv_ZeroCrossings, "constant", &hv_Y);
			//WriteTuple(hv_Y,"D://hv_Y.tup");
			TupleFind((hv_Y - sAutoExtParam.dEdgeGradient).TupleSgn(), 1, &hv_Indices1);
			if (0 != (HTuple(hv_Indices1[0]) == -1))
			{
				hv_Indices1 = HTuple();
			}
			TupleFind((hv_Y - (-sAutoExtParam.dEdgeGradient)).TupleSgn(), -1, &hv_Indices2);
			if (0 != (HTuple(hv_Indices2[0]) == -1))
			{
				hv_Indices2 = HTuple();
			}
			//WriteTuple(hv_Indices1,"D://hv_Indices1.tup");
			//WriteTuple(hv_Indices2,"D://hv_Indices2.tup");
			TupleSelect(hv_ZeroCrossings, hv_Indices1.TupleConcat(hv_Indices2), &hv_PositionOfSalientLine);
			/*HTuple hv_Newtuple;
			HObject  hoLeft, hoRight, hoTemp;
			TupleGenConst(hv_PositionOfSalientLine.TupleLength(), 100, &hv_Newtuple);
			GenRegionPoints(&hoTemp, hv_Newtuple, hv_PositionOfSalientLine);*/
			//WriteTuple(hv_PositionOfSalientLine,"D://hv_PositionOfSalientLine.tup");
			
			if (hv_PositionOfSalientLine.TupleLength() < 2)
			{
				ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
				sTatus.nErrorType = 1;
				std::string strE;
				strE = "?????????????";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
				return sTatus;
			}
			TupleSort(hv_PositionOfSalientLine, &hv_PositionOfSalientLine);
			if (m_CfgData.nFrontType == 1)
			{
				HTuple  hvLastEdge;
				bFindCoatFromCheckRegion(m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, hvLastEdge, m_CfgData.nFrontProductDiffer, htVertProjection, hv_PositionOfSalientLine);
				GenRectangle1(&hoRegion, 0, hvLastEdge[0], htH - 1, hvLastEdge[1]);
				m_hValidRegion = hoRegion;

			}
			else
			{
				TupleLength(hv_PositionOfSalientLine, &hv_Length);
				hv_Wid = (hv_PositionOfSalientLine.TupleSelectRange(1, hv_Length - 1)) - (hv_PositionOfSalientLine.TupleSelectRange(0, hv_Length - 2));
				if (sAutoExtParam.nProductWidth == 0)//ÔøΩÔøΩ???ÔøΩÔøΩ?????? ???????????????????
				{
					TupleMax(hv_Wid, &htMax);
					TupleFind(hv_Wid, htMax, &htIndicesL);
				}
				else //?????????????????????????????
				{
					TupleSub(hv_Wid, nWidthPixel, &htSub);
					TupleAbs(htSub, &htAbs);
					TupleMin(htAbs, &htMin);
					TupleFind(htAbs, htMin, &htIndicesL);
					if (htMin > 500 && m_nProductType == 2)
					{
						htIndicesL = 0;
					}
				}
				if (htMin > 500 && m_nProductType == 2)
				{
					htIndicesR = hv_PositionOfSalientLine.Length() - 1;
				}
				else
				{
					htIndicesR = htIndicesL + 1;
				}

				GenRectangle1(&hoRegion, 0, hv_PositionOfSalientLine[htIndicesL], htH - 1, hv_PositionOfSalientLine[htIndicesR]);
				//  [2/27/2019 zhaoliang] ?????????
				m_hValidRegion = hoRegion;
				if (/*m_CfgData.bUseProductWidthStand*/m_nProductType == 1 && (hv_PositionOfSalientLine[htIndicesR] - hv_PositionOfSalientLine[htIndicesL] > nWidthPixel*1.3 || hv_PositionOfSalientLine[htIndicesR] - hv_PositionOfSalientLine[htIndicesL] < nWidthPixel*0.7))
				{
					ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
					sTatus.nErrorType = 1;
					std::string strE;
					strE = "?????????????";
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
					return sTatus;
				}
			}
		}
		else if (sAutoExtParam.nMethod == 2)
		{
			//??????	
			HTuple  hvRangeWid;
			hvRangeWid = 100;
			int nMeasureNum = 1;
			HTuple htMRow1, htMRow2, htMCol1, htMCol2;
			MeasureExtractRegion(nMeasureNum, hoImg, hvRangeWid, sAutoExtParam.nGradientValue, sAutoExtParam.nROIWidth, sAutoExtParam.fMeasureSmooth, &hoRegion);
			SmallestRectangle1(hoRegion, &htMRow1, &htMCol1, &htMRow2, &htMCol2);
			if (/*m_CfgData.bUseProductWidthStand*/m_nProductType == 1 && (htMCol2 - htMCol1<nWidthPixel*0.7 || htMCol2 - htMCol1>nWidthPixel*1.3))
			{
				ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
				sTatus.nErrorType = 1;
				std::string strE;
				strE = "??????????????????";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
				return sTatus;
			}
		}
		//ZhangD 5/27/2023
		HTuple hvTop, hvLeft, hvBottom, hvRight;
		ZoomRegion(hoRegion, &hoRegion, 1, dRegZoom);
		Intersection(hoRegion, hoOriImage, &hoRegion);
		SmallestRectangle1(hoRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
		if (m_CfgData.bIsComPressCheck)
		{
			m_nLeft = hvLeft[0].D() + MAX(m_sAutoExtParam.nLErosion, 0) * m_CfgData.dComPressRatio;
			m_nRight = hvRight[0].D() - MIN(m_sAutoExtParam.nRErosion, 0) *m_CfgData.dComPressRatio;
		}
		else
		{
			m_nLeft = hvLeft[0].D() + MAX(m_sAutoExtParam.nLErosion,0);
			m_nRight = hvRight[0].D() - MIN(m_sAutoExtParam.nRErosion,0);
		}
		if (m_nAppType != 1)
		{
			CString sWorkStationID, sOut;
			sWorkStationID.Format("??ÔøΩÔøΩ%d", m_nCurWorkStationID); 
			sOut.Format("%d", int(m_nLeft));
			WritePrivateProfileString(sWorkStationID, "????", sOut, m_sDisPlayPath);
			sOut.Format("%d", int(m_nRight));
			WritePrivateProfileString(sWorkStationID, "????", sOut, m_sDisPlayPath);
		}
		
		if (!bAlg && m_CfgData.bIsComPressCheck)
		{
			ZoomRegion(hoRegion, &hoRegion, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
		}

		ZoomRegion(hoRegion, &hoRegion, 1, dRegZoom);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "AutoExtractRegion():" + strP+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return sTatus;
	}
	catch (...)
	{
		std::string strE;
		strE = "AutoExtractRegion()??";
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return sTatus;
	}
	return sTatus;
}
//???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????
void CCheck::GetErrType(string s_LeiBie, LITHIUM_ERROR_TYPE &ErrType)
{
	ErrType = (LITHIUM_ERROR_TYPE)0;
	string::size_type st_position;
	st_position = s_LeiBie.find("????");
	if (st_position != s_LeiBie.npos)
	{
		ErrType = LB_ET_NORMAL;
		return;
	}
	for (int i = 0; i < m_vecErrorType.size(); i++)
	{
		for (int j = 0; j < m_vecErrorType.at(i).vecLeiBie.size(); j++)
		{
			if (s_LeiBie == m_vecErrorType.at(i).vecLeiBie.at(j).first)
			{
				if (m_vecErrorType.at(i).vecLeiBie.at(j).second == TRUE)
					ErrType = (LITHIUM_ERROR_TYPE)m_vecErrorType.at(i).nErrorType;
				else
					ErrType = LB_ET_NORMAL;
				break;
			}
		}
	}
}
//?????????
s_Status CCheck::GrayCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult)
{
	if (!sAlgRegion.sTagCfgData.bIsCheckWhite && !sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		return m_sStatus;
	}
	HObject hoThreshReg, hoMeanHigh, hoDynThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
	HTuple htMean, htDev, htNum;
	HTuple htStructFactor;
	GenEmptyObj(&hoThreshReg);
	GenEmptyObj(&hoDarkErrReg);
	GenEmptyObj(&hoLightErrReg);

	Intensity(hoImage, hoImage, &htMean, &htDev);

	BOOL bIsDynBlack, bIsDynWhite;
	bIsDynBlack = bIsDynWhite = FALSE;
	if (sAlgRegion.sTagCfgData.dDynBlack < 255 && sAlgRegion.sTagCfgData.dDynBlack>0)
	{
		bIsDynBlack = TRUE;
	}
	if (sAlgRegion.sTagCfgData.dDynWhite < 255 && sAlgRegion.sTagCfgData.dDynWhite>0)
	{
		bIsDynWhite = TRUE;
	}
	if (bIsDynWhite || bIsDynBlack)
	{
		MeanImage(hoImage, &hoMeanHigh, 31, 31);
	}

	if (sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - sAlgRegion.sTagCfgData.dToleranceBlack*htDev[0].D(), 0));

		if (bIsDynBlack)
		{
			LocalThreshold(hoImage, &hoThreshReg, "adapted_std_deviation", "dark", "mask_size", 31);
			//DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,sAlgRegion.sTagCfgData.dDynBlack,"dark");
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}

		//???????ÔøΩÔøΩ???????
		//OpeningCircle(hoDynThreshReg,&hoDynThreshReg,1.5);
		if (sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution * sAlgRegion.sTagCfgData.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution);
		}

		Connection(hoClosingReg, &hoConnReg);
		ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
		Union1(hoTransReg, &hoTransReg);
		Connection(hoTransReg, &hoConnReg);
		Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
		if (m_nProductType == 1)
		{
			if (sAlgRegion.sTagCfgData.bIsComPressCheck)
			{
				SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", sAlgRegion.sTagCfgData.dMinBlackArea / (m_dResolutionH*m_dResolutionV)*
					sAlgRegion.sTagCfgData.dComPressRatio*sAlgRegion.sTagCfgData.dComPressRatio, 99999999);
			}
			else
			{
				SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", sAlgRegion.sTagCfgData.dMinBlackArea / (m_dResolutionH*m_dResolutionV), 99999999);
			}
		}
		else
		{
			hoDarkErrReg = hoIntersectionReg;
		}

		CountObj(hoDarkErrReg, &htNum);

		HTuple htSelMean, htSelDev, htImageW, htImageH;
		HObject hoClassifyImage, hoCropReg;
		GenEmptyObj(&hoClassifyImage);
		GenEmptyObj(&hoCropReg);

		float dProb;
		GetImageSize(hoImage, &htImageW, &htImageH);
		int nRealNum = htNum[0].L();
		HObject hoAllErrRegObj;
		GenEmptyObj(&hoAllErrRegObj);
		LITHIUM_ERROR_TYPE enumErrType;
		for (int i = 0; i < htNum; i++)
		{
			SelectObj(hoDarkErrReg, &hoDarkSelReg, i + 1);
			//??????????????ÔøΩÔøΩ??????
			Intensity(hoDarkSelReg, hoImage, &htSelMean, &htSelDev);

			if (m_CfgData.nClassfiyMethod == 0 || nRealNum > m_nMaxClassifyNum) //???????????
			{
				//  [5/17/2019 zhaoliang]?ÔøΩÔøΩ????????
				RegionFeatures(hoDarkSelReg, "struct_factor", &htStructFactor);
				if (htStructFactor > sAlgRegion.sTagCfgData.dLineLength)
				{
					if (!m_CfgData.bIsUnFold)
					{
						GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_FOLD, hoDarkSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
					}
				}
				else
				{
					GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_BLACK, hoDarkSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
				}
			}
			else
			{
				// [5/20/2019 zhaoliang]???????????? ?????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????????? ???????????
				if (1)
				{
					//????????????????????????
					HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
					RegionFeatures(hoDarkSelReg, "width", &htW);
					RegionFeatures(hoDarkSelReg, "height", &htH);
					SmallestRectangle1(hoDarkSelReg, &htRow1, &htCol1, &htRow2, &htCol2);
					int nEnLargeX, nEnLargeY;
					nEnLargeX = nEnLargeY = 0;
					if (htW >= m_nZoomWidth && htH < m_nZoomHeight)
					{
						nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
						GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), htCol1, MIN(htRow2 + nEnLargeY, htImageH), htCol2);
					}
					else if (htW < m_nZoomWidth&&htH >= m_nZoomHeight)
					{
						nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
						GenRectangle1(&hoCropReg, htRow1, MAX(htCol1 - nEnLargeX, 0), htRow2, MIN(htCol2 + nEnLargeX, htImageW));
					}
					else if (htW < m_nZoomWidth&&htH < m_nZoomHeight)
					{
						nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
						nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
						GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), MAX(htCol1 - nEnLargeX, 0),
							MIN(htRow2 + nEnLargeY, htImageH), MIN(htCol2 + nEnLargeX, htImageW));
					}
					else
					{
						ShapeTrans(hoDarkSelReg, &hoCropReg, "rectangle1");
					}
					ReduceDomain(hoImage, hoCropReg, &hoClassifyImage);
					CropDomain(hoClassifyImage, &hoClassifyImage);
					HTuple hvCropSize;
					hvCropSize=m_nCropSizeByCls;
					ZoomImageSize(hoClassifyImage,&hoClassifyImage,hvCropSize,hvCropSize,"constant");

					string strClass;
					if (m_CfgData.nClassfiyMethod == 1)
					{
						DLClassifyErrType(hoClassifyImage, strClass, dProb);
						ConvertDLToReal(strClass, enumErrType);
					}
					else if (m_CfgData.nClassfiyMethod == 2)
					{
						PreProcessData(hoClassifyImage, &m_hoProcessedImg, m_htDLClassifierHandle);

						ApplyDlClassifier(m_hoProcessedImg, m_htDLClassifierHandle, &m_htDLClassifierResultHandle);
						GetDlClassifierResult(m_htDLClassifierResultHandle, "all", "predicted_classes", &m_htPredictedClass);
						if (m_nProductType == 1)
						{
							ConvertDLToReal(m_htPredictedClass.S().Text(), enumErrType);
						}
						else
						{
							if (m_bIsLabelFileExist && m_vecErrorType.size() != 0)
							{
								string s_LeiBie = "";
								
								s_LeiBie = m_htPredictedClass.S();
								GetErrType(s_LeiBie, enumErrType);
								if (enumErrType == -1)
								{
									m_FileOperate.WriteAlgExceptionLog("?????", "?????", "?????", m_strLogPath);
								}
							}
						}
					}

					if (sAlgRegion.sTagCfgData.bIsUnFold)
					{
						if (enumErrType != LB_ET_FOLD)
						{
							GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, enumErrType, hoDarkSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
						}
					}
					else
					{
						GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, enumErrType, hoDarkSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
					}
				}
			}
		}
	}

	if (sAlgRegion.sTagCfgData.bIsCheckWhite)
	{
		//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
		Threshold(hoImage, &hoThreshReg, MIN(htMean[0].D() + sAlgRegion.sTagCfgData.dToleranceWhite*htDev[0].D(), 255), 255);

		if (bIsDynWhite)
		{
			LocalThreshold(hoImage, &hoThreshReg, "adapted_std_deviation", "dark", "mask_size", 31);
			//DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,sAlgRegion.sTagCfgData.dDynWhite,"light");
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}
		//???????ÔøΩÔøΩ???????
		OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
		if (sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution * sAlgRegion.sTagCfgData.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution);
		}

		Connection(hoClosingReg, &hoConnReg);
		ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
		Union1(hoTransReg, &hoTransReg);
		Connection(hoTransReg, &hoConnReg);
		Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
		if (sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", sAlgRegion.sTagCfgData.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)
				*sAlgRegion.sTagCfgData.dComPressRatio*sAlgRegion.sTagCfgData.dComPressRatio, 99999999);
		}
		else
		{
			SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", sAlgRegion.sTagCfgData.dMinWhiteArea / (m_dResolutionH*m_dResolutionV), 99999999);
		}

		CountObj(hoLightErrReg, &htNum);
		for (int i = 0; i < htNum; i++)
		{
			SelectObj(hoLightErrReg, &hoLightSelReg, i + 1);
			//  [5/17/2019 zhaoliang]?ÔøΩÔøΩ????????
			RegionFeatures(hoLightSelReg, "struct_factor", &htStructFactor);
			if (htStructFactor > sAlgRegion.sTagCfgData.dLineLength)
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_FOLD, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
			else
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_WHITE, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}

		}
	}

	GenEmptyObj(&m_hoErrUnion);
	Union2(hoDarkErrReg, hoLightErrReg, &m_hoErrUnion);

	return m_sStatus;
}
s_Status CCheck::DerivateCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult)
{
	HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
	HObject hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
	HTuple	htNum, htMean, htDev;

	HObject hoRegionLight, hoRegionDark;
	HTuple htMeanOri, htDevOri, htArea, htRow, htCol;
	Intensity(hoImage, hoImage, &htMeanOri, &htDevOri);
	DerivateGauss(hoImage, &hoDerivGauss, 3, "gradient");
	//ConvertImageType (hoDerivGauss, &hoDerivGauss, "byte");
	//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
	Intensity(hoDerivGauss, hoDerivGauss, &htMean, &htDev);
	Threshold(hoDerivGauss, &hoRegionLight, htMean + sAlgRegion.sTagCfgData.dToleranceWhite*htDev, 255);
	if (sAlgRegion.sTagCfgData.bIsComPressCheck)
	{
		ClosingCircle(hoRegionLight, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution * sAlgRegion.sTagCfgData.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionLight, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution);
	}
	Connection(hoClosingReg, &hoConnReg);
	ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	Union1(hoTransReg, &hoTransReg);
	Connection(hoTransReg, &hoConnReg);
	Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
	SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", 20, 99999999);
	FillUp(hoLightErrReg, &hoLightErrReg);
	CountObj(hoLightErrReg, &htNum);
	for (int i = 0; i < htNum; i++)
	{
		SelectObj(hoLightErrReg, &hoLightSelReg, i + 1);

		Intensity(hoLightSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoLightSelReg, &htArea, &htRow, &htCol);

		if (htMean > htMeanOri + htDevOri)
		{
			if (m_nProductType == 1)
			{
				if (htArea >= sAlgRegion.sTagCfgData.dMinWhiteArea / (m_dResolutionH*m_dResolutionV))
				{
					GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_WHITE, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
				}
			}
			else
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_WHITE, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}
		else
		{
			if (m_nProductType == 1)
			{
				if (htArea >= sAlgRegion.sTagCfgData.dMinBlackArea / (m_dResolutionH*m_dResolutionV))
				{
					GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_BLACK, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
				}
			}
			else
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_BLACK, hoLightSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}

	}
	m_hoErrUnion = hoLightErrReg;
	return m_sStatus;
}
s_Status CCheck::FFTCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult)
{
	HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
	HObject hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
	HObject ho_CropImage, ho_ImageFFT, ho_Filter, ho_ImageConvol, ho_ImageFilter, ho_Rectangle1, ho_ImageReduced1, ho_ImageMin, ho_ImageMax;
	HObject hoGaussFilter1, hoGaussFilter2, ho_RegionWhite, ho_RegionBlack, hoRegionError, hoErrReg, hoSelReg;
	HTuple htFilterWid, htFilterHei, htMeanOri, htDevOri, hv_Mean, hv_Deviation, htArea, htRow, htCol;
	HTuple hv_Row1, hv_Col1, hv_Row2, hv_Col2;
	HTuple	htNum, htMean, htDev;
	GenEmptyObj(&ho_RegionWhite);
	GenEmptyObj(&ho_RegionBlack);

	CropDomain(hoImage, &ho_CropImage);
	Intensity(ho_CropImage, ho_CropImage, &htMeanOri, &htDevOri);

	GetImageSize(ho_CropImage, &htFilterWid, &htFilterHei);


	RftGeneric(ho_CropImage, &ho_ImageFFT, "to_freq", "none", "complex", htFilterWid);
	ConvolFft(ho_ImageFFT, sAlgRegion.hoFilter, &ho_ImageConvol);
	RftGeneric(ho_ImageConvol, &ho_ImageFilter, "from_freq", "n", "real", htFilterWid);

	GenRectangle1(&ho_Rectangle1, 1 * SIGMA1, 3 * SIGMA1, htFilterWid - 1 * SIGMA1,
		htFilterWid - 3 * SIGMA1);

	ReduceDomain(ho_ImageFilter, ho_Rectangle1, &ho_ImageReduced1);
	Intensity(ho_ImageReduced1, ho_ImageReduced1, &hv_Mean, &hv_Deviation);
	//GrayErosionRect(ho_ImageReduced1, &ho_ImageMin, 3, 3);
	//GrayDilationRect(ho_ImageReduced1, &ho_ImageMax, 3, 3);

	if (sAlgRegion.sTagCfgData.bIsCheckWhite)
	{
		Threshold(ho_ImageReduced1, &ho_RegionWhite, -99999, hv_Mean - (sAlgRegion.sTagCfgData.dToleranceWhite*hv_Deviation));
	}
	if (sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		Threshold(ho_ImageReduced1, &ho_RegionBlack, hv_Mean + (sAlgRegion.sTagCfgData.dToleranceBlack*hv_Deviation), 999999);
	}



	Union2(ho_RegionWhite, ho_RegionBlack, &hoRegionError);

	HObject hoMirReg;
	HTuple hv_ImgWidth, hv_ImgHeight;
	if (m_nAppType == 1)
	{
		GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
		MirrorRegion(sAlgRegion.sRegionProperty.hRegion, &hoMirReg, "row", hv_ImgHeight);
	}
	else
	{
		hoMirReg = sAlgRegion.sRegionProperty.hRegion;
	}
	//??∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????
	SmallestRectangle1(hoMirReg, &hv_Row1, &hv_Col1, &hv_Row2, &hv_Col2);
	MoveRegion(hoRegionError, &hoRegionError, hv_Row1, hv_Col1);
	if (sAlgRegion.sTagCfgData.bIsComPressCheck)
	{
		ClosingCircle(hoRegionError, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution * sAlgRegion.sTagCfgData.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionError, &hoClosingReg, sAlgRegion.sTagCfgData.dMergeDis / m_dResolution);
	}

	Connection(hoClosingReg, &hoConnReg);
	ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	Union1(hoTransReg, &hoTransReg);
	Connection(hoTransReg, &hoConnReg);
	Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
	SelectShape(hoIntersectionReg, &hoErrReg, "area", "and", 20, 99999999);
	CountObj(hoErrReg, &htNum);
	for (int i = 0; i < htNum; i++)
	{
		SelectObj(hoErrReg, &hoSelReg, i + 1);

		Intensity(hoSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoSelReg, &htArea, &htRow, &htCol);

		if (htMean > htMeanOri + htDevOri)
		{
			if (htArea >= sAlgRegion.sTagCfgData.dMinWhiteArea / (m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_WHITE, hoSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}
		else
		{
			if (htArea >= sAlgRegion.sTagCfgData.dMinBlackArea / (m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex, LB_ET_BLACK, hoSelReg, sCheckResult, sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}

	}
	m_hoErrUnion = hoErrReg;
	return m_sStatus;
}
//  [5/20/2019 zhaoliang]???????????????????????
BOOL CCheck::ConvertDLToReal(string strClass, LITHIUM_ERROR_TYPE &enumErrType)
{
	char cClass[256];
	sprintf_s(cClass, "%s", strClass);
	int nDLIndex = atoi(cClass);

	switch (nDLIndex)
	{
	case 1:
	{
		enumErrType = LB_ET_BLACK;
		break;
	}
	case 2:
	{
		enumErrType = LB_ET_WHITE;
		break;
	}
	case 3:
	{
		enumErrType = LB_ET_FOLD;
		break;
	}
	case 4:
	{
		enumErrType = LB_ET_HOLE;
		break;
	}
	case 5:
	{
		enumErrType = LB_ET_LINE;
		break;
	}
	case 7:
	{
		enumErrType = LB_ET_GLUEBLOCK;
		break;
	}
	case 8:
	{
		enumErrType = LB_ET_DUST;
		break;
	}
	default:
	{
		enumErrType = LB_ET_FOREIGN;
		break;
	}
	}
	return FALSE;
}
BOOL CCheck::CheckLocalThreshold(HObject hoImage, BOOL bLight, double dTolerance, HObject &hoOutPut)
{
	GenEmptyObj(&hoOutPut);
	HObject hoRegion;
	HTuple hvCount;
	GetDomain(hoImage, &hoRegion);
	ClosingRectangle1(hoRegion, &hoRegion, 51, 1);
	Connection(hoRegion, &hoRegion);
	SelectShape(hoRegion, &hoRegion, HTuple("area"), "and", HTuple(1000), HTuple(9999999999));
	CountObj(hoRegion, &hvCount);
	CString cstr;
	if (bLight)
		cstr = "light";
	else
		cstr = "dark";
	for (int i = 0; i < hvCount; i++)
	{
		HObject hoRegionPart, hoImagePart, hoTemp;
		HTuple hvTop, hvLeft, hvBottom, hvRight;
		SelectObj(hoRegion, &hoRegionPart, i + 1);
		SmallestRectangle1(hoRegionPart, &hvTop, &hvLeft, &hvBottom, &hvRight);
		ReduceDomain(hoImage, hoRegionPart, &hoImagePart);
		CropDomain(hoImagePart, &hoImagePart);
		HObject hoRegionMove;
		//????????halcon?????bug???????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
		GetDomain(hoImagePart, &hoRegionMove);
		try
		{
			LocalThreshold(hoImagePart, &hoTemp, "adapted_std_deviation", HTuple(cstr.GetBuffer()),
				HTuple("mask_size").Append("scale"), HTuple(51).Append(dTolerance));
			Intersection(hoTemp, hoRegionMove, &hoTemp);
		}
		catch (HException& e)
		{
			std::string strE = e.ErrorMessage();
			std::string strP = e.ProcName();
			strE = "AutoExtractRegion():" + strP + strE;
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
			continue;
		}
		catch (...)
		{
			continue;
		}
		MoveRegion(hoTemp, &hoTemp, hvTop, hvLeft);
		Union2(hoTemp, hoOutPut, &hoOutPut);
	}
	Union1(hoOutPut, &hoOutPut);
	return TRUE;
}
BOOL  CCheck::CheckErr(HObject hoImage, HObject hoMeanHigh, BOOL bCheck, BOOL bLight, HObject &hoThreshReg, int nGrayMin, int nGrayMax, double dTolerance)
{
	try
	{
		HObject   hoDynThreshReg;
		GenEmptyObj(&hoDynThreshReg);
		Threshold(hoImage, &hoThreshReg, nGrayMin, nGrayMax);
		if (bCheck)
		{
			try
			{
				if (bLight)
				{
					LocalThreshold(hoImage, &hoDynThreshReg, "adapted_std_deviation", "light",
						HTuple("mask_size").Append("scale"), HTuple(51).Append(dTolerance));
				}
				else
				{
					LocalThreshold(hoImage, &hoDynThreshReg, "adapted_std_deviation", "dark",
						HTuple("mask_size").Append("scale"), HTuple(51).Append(dTolerance));
				}
			}
			catch (HException& e)
			{
				std::string strE = e.ErrorMessage();
				std::string strP = e.ProcName();
				strE = "CheckErr():" + strP + strE;
				CFileOperate FileOperate;
				FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
			}
		
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "AutoExtractRegion():" + strP + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "CheckErr()-??");
	}
	return TRUE;
}

BOOL MyThreshold(HObject hoImage, HObject hoCheckRegion, HObject* hoOutPut, int nLow, int nHigh)
{
	GenEmptyObj(hoOutPut);
	HObject hoConnection, hoReduce, hoTemp;
	HTuple hvCount, hvTop, hvLeft, hvBottom, hvRight;
	Connection(hoCheckRegion, &hoConnection);
	CountObj(hoConnection, &hvCount);
	for (int i = 0; i < hvCount; i++)
	{
		HObject hoSel, hoRectangle;
		HTuple hvCount1;
		SelectObj(hoConnection, &hoSel, i + 1);
		SmallestRectangle1(hoSel, &hvTop, &hvLeft, &hvBottom, &hvRight);
		GenRectangle1(&hoRectangle, hvTop, hvLeft, hvBottom, hvRight);
		ReduceDomain(hoImage, hoRectangle, &hoReduce);
		CropDomain(hoReduce, &hoReduce);
		Threshold(hoReduce, &hoTemp, nLow, nHigh);
		CountObj(hoTemp, &hvCount1);
		if (hvCount1 > 0)
		{
			MoveRegion(hoTemp, &hoTemp, hvTop, hvLeft);
			ConcatObj(*hoOutPut, hoTemp, hoOutPut);
		}
		GenEmptyObj(&hoReduce);
	}
	Union1(*hoOutPut, hoOutPut);
	return TRUE;
}

BOOL  CCheck::CheckLightThresholdDefect(HObject ho_Image, HTuple hvMean, HTuple hvDev, double dToleranceWhite, HObject &hoLightErr)
{
	//  [4/4/2024 zl]???????? ????try catch
	CString strErr;
	try
	{
		strErr.Format("hvMean=%.2f dToleranceWhite=%.2f", hvMean[0].D(), dToleranceWhite);
		Threshold(ho_Image, &hoLightErr, MIN(hvMean[0].D() + dToleranceWhite, 250), 255);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckDarkThresholdDefect():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str() + strErr);
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckDarkThresholdDefect()- ??" + strErr);
	}
	
	return TRUE;
}
BOOL  CCheck::CheckLightLocalThresholdDefect(HObject ho_Image, double dDynWhite, BOOL bUseMaskSize, HObject &hoDynThreshReg)
{
	try
	{
		if (bUseMaskSize)
		{
			LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "light",
				HTuple("mask_size").Append("scale"), HTuple(51).Append(dDynWhite));
		}
		else
		{
			LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "light",
				HTuple("scale"), dDynWhite);
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckLightLocalThresholdDefect():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckLightLocalThresholdDefect()-??");
	}
	return TRUE;
}
void* MultiCheckLightThresholdDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &hvMean = hcppthread->GetInputCtrlParamTuple(1);
		const HTuple &hvDev = hcppthread->GetInputCtrlParamTuple(2);
		const HTuple &dToleranceWhite = hcppthread->GetInputCtrlParamTuple(3);
		HObject hoLightErr;
		CCheck::CheckLightThresholdDefect(ho_Image, hvMean, hvDev, dToleranceWhite, hoLightErr);
		hcppthread->StoreOutputIconicParamObject(0, hoLightErr);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}
void* MultiCheckLightLocalThresholdDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &dDynWhite = hcppthread->GetInputCtrlParamTuple(1);
		const HTuple &hvUseMaskSize = hcppthread->GetInputCtrlParamTuple(2);
		HObject hoDynThreshReg;
		CCheck::CheckLightLocalThresholdDefect(ho_Image, dDynWhite, hvUseMaskSize, hoDynThreshReg);
		hcppthread->StoreOutputIconicParamObject(0, hoDynThreshReg);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}
BOOL  CCheck::SecondThresholdCheck(HObject  hoImage, HObject hoCheckRegion, BOOL bLight, HObject& hoErrRegion)
{
	GenEmptyObj(&hoErrRegion);
	HTuple   hvMean, hvDev;
	Intensity(hoCheckRegion, hoImage, &hvMean, &hvDev);
	HObject   hoReducedImage;
	GenEmptyObj(&hoReducedImage);
	ReduceDomain(hoImage, hoCheckRegion, &hoReducedImage);
	if (bLight)
	{
		Threshold(hoReducedImage, &hoErrRegion, MIN(hvMean[0].D() - 0.5* hvDev[0].D(), 250), 255);
	}
	else
	{
		Threshold(hoReducedImage, &hoErrRegion, 0, MAX(5, hvMean[0].D() + 0.5* hvDev[0].D()));
	}
	return   TRUE;
}

//  [3/17/2023 zhaoliang]?????????????
BOOL  CCheck::CheckLightDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
	HObject hoBlockRegion,
	HTuple hvRow1, HTuple hvCol1, HTuple hvMean, HTuple hvDev, HTuple hvLeftMean, HTuple hvRightMean, double dToleranceWhite, double dDynWhite,
	double dMergeDis, BOOL bUseMaskSize, BOOL bSecondThreshold, HTuple hvSplitNum, s_ImageProc sImageProc, HObject& hoLightErr)
{
	HObject hoDynThreshReg, ho_RegionErosion,hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoLeftErr, hoRightErr, hoEdgeErr, hoMeanHigh, hoOpenRegion;
	GenEmptyObj(&hoLightErr);
	GenEmptyObj(&hoDynThreshReg);
	GenEmptyObj(&hoClosingReg);
	GenEmptyObj(&hoConnReg);
	GenEmptyObj(&hoTransReg);
	GenEmptyObj(&hoIntersectionReg);
	GenEmptyObj(&hoLeftErr);
	GenEmptyObj(&hoRightErr);
	GenEmptyObj(&hoEdgeErr);
	GenEmptyObj(&hoMeanHigh);
	GenEmptyObj(&hoOpenRegion);
	GenEmptyObj(&ho_RegionErosion);
	
	HObject hoTempRegion;
	//-20221121
	CFileOperate FileOperate;
	CString    m_strWorkPath, m_strConfigFilePath,m_strStcLogPath;//??????ÔøΩÔøΩ??
	m_strWorkPath = FileOperate.GetCurrentAppPath();					// ????ÔøΩÔøΩ??
	m_strWorkPath.Delete(m_strWorkPath.GetLength()-1, 1);	// ???????ÔøΩÔøΩ?????????'\'	
	m_strConfigFilePath.Format("%s\\SysConfig\\SysConfig.ini",m_strWorkPath);
	GetPrivateProfileString("ÔøΩÔøΩ??????", "?????????ÔøΩÔøΩ??","", m_strStcLogPath.GetBuffer(256),256,m_strConfigFilePath);
		m_strStcLogPath.ReleaseBuffer();

	try
	{
		GenEmptyObj(&hoTempRegion);
		GetDomain(ho_Image, &hoTempRegion);
		HTuple   hvTop, hvBottom, hvLeft, hvRight;
		SmallestRectangle1(hoTempRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
		int  nSplitRegionWid;
		nSplitRegionWid = (int)((hvRight - hvLeft) / hvSplitNum[0].I());
		//  [11/8/2022 zhaoliang]????????????????????????ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ?????
		if (sImageProc.bEnContrast)
		{
			Emphasize(ho_Image, &ho_Image, sImageProc.nEnMaskSize, sImageProc.nEnMaskSize, sImageProc.dEnFactor);
			if (sImageProc.bStrongCorner)
			{
				CornerResponse(ho_Image, &ho_Image, 1, 0.0001);
			}
		}
		//HDevThread* hcppthread_handle;
		//HDevThreadContext   hcppthread_context; // <-signals begin of procedure
		//HTuple hvTread;
		//HTuple hvThreadAll = HTuple();
		//map<int, HObject>   map_hoRegion;
		//map<int, HObject>   map_hoImage;
		for (int i = 0; i < hvSplitNum[0].I(); i++)
		{
			HObject hoTempCheckRegion, hoTempLight, hoCheckImage;
			GenEmptyObj(&hoTempCheckRegion);
			GenEmptyObj(&hoTempLight);
			GenEmptyObj(&hoCheckImage);
			if (i != hvSplitNum[0].I() - 1)
			{
				GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * nSplitRegionWid, hvBottom, hvLeft + (i + 1)*nSplitRegionWid);
			}
			else
			{
				GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * nSplitRegionWid, hvBottom, hvRight);
			}
			Intensity(hoTempCheckRegion, ho_Image, &hvMean, &hvDev);
			ReduceDomain(ho_Image, hoTempCheckRegion, &hoCheckImage);
			if (dToleranceWhite != 0)
			{
				if (sImageProc.bEnContrast)
				{
					dToleranceWhite *= sImageProc.dEnFactor;
				}
				CheckLightThresholdDefect(hoCheckImage, hvMean, hvDev, dToleranceWhite, hoTempLight);
				Union2(hoLightErr, hoTempLight, &hoLightErr);

				if (sImageProc.bEnContrast)
				{
					MeanImage(hoCheckImage, &ho_MeanImage, 41, 41);
					DynThreshold(ho_Image, ho_MeanImage, &hoTempLight, dToleranceWhite, "light");

				}
				Union2(hoLightErr, hoTempLight, &hoLightErr);
			}
			if (dDynWhite != 0)
			{
				if (sImageProc.bEnContrast)
				{
					dDynWhite *= sImageProc.dEnFactor;
				}
				//hcppthread_handle = new HDevThread(hcppthread_context,
				//	(void*)(MultiCheckLocalLightDefect), 2, 1);
				//hcppthread_handle->SetInputIconicParamObject(0, map_hoImage[i]);
				//hcppthread_handle->SetInputCtrlParamTuple(1, (HTuple)dDynWhite);
				//hcppthread_handle->BindOutputIconicParamObject(0, 0, &map_hoRegion[i]);
				//hcppthread_handle->ParStart(&hvTread);
				//hvThreadAll.Append(hvTread);
				
				//CheckLightLocalThresholdDefect(hoCheckImage, dDynWhite, bUseMaskSize, hoDynThreshReg);
				//Union2(hoLightErr, hoDynThreshReg, &hoLightErr);

				//  [11/10/2022 zhaoliang]??????????
				//ErosionRectangle1(hoTempCheckRegion, &ho_RegionErosion, 51, 1);
				//Intersection(hoLightErr, ho_RegionErosion, &hoLightErr);
			}
		}

		HObject   hoTempInter;
		GenEmptyObj(&hoTempInter);
		Intersection(hoLightErr, hoBlockRegion, &hoTempInter);
		Difference(hoLightErr, hoTempInter, &hoLightErr);

		ClosingCircle(hoLightErr, &hoClosingReg, dMergeDis);
		Connection(hoClosingReg, &hoClosingReg);
		Intersection(hoClosingReg, hoLightErr, &hoLightErr);
		SelectShape(hoLightErr, &hoLightErr, "area", "and", 1, 999999999);
	}
	catch (HException& e)
	{
		std::string strP = e.ProcName();
		std::string strE = e.ErrorMessage();
		strE = "LoadTask():" +strP +"-" +strE;
		FileOperate.WriteAlgExceptionLog(m_strStcLogPath, "?????", "?????", strE.c_str());

		//????????????????
		GenEmptyObj(&hoLightErr);

		return TRUE;
	}
	catch (...)
	{
		FileOperate.WriteAlgExceptionLog(m_strStcLogPath, "?????", "?????", "LoadTask()??");

		//????????????????
		GenEmptyObj(&hoLightErr);
		return TRUE;
	}

	return TRUE;
}
//  [3/17/2023 zhaoliang]???????? ????????
BOOL  CCheck::CheckLightDefect(HObject ho_Image, HObject hoRegion, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, HObject hoBlockRegion,
	HTuple hvRow1, HTuple hvCol1, HTuple hvMean, HTuple hvDev, HTuple hvLeftMean, HTuple hvRightMean, double dToleranceWhite,
	double dDynWhite, double dMergeDis, BOOL bUseMaskSize, BOOL bSecondThreshold, HTuple hvSplitNum, HTuple hvImageProc,
	HObject& hoLightErr)
{
	try
	{
		s_ImageProc sImageProc;
		ConvertDict2ImageProParam(hvImageProc, sImageProc);
		int nRet = CheckLightDefect(ho_Image, hoRegion, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion, hvRow1, hvCol1, hvMean, hvDev,
			hvLeftMean, hvRightMean, dToleranceWhite, dDynWhite, dMergeDis, bUseMaskSize, bSecondThreshold, hvSplitNum, sImageProc, hoLightErr);
		return nRet;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckLightDefect(M):" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckLightDefect(M):??");
	}
}
//  [4/16/2023 zhaoliang]
BOOL CCheck::CheckLowCotrastLine(HObject hoImage, HObject &hoErrReg, HTuple hvLowCotrastLineParam)
{
	try
	{
		s_LowCotrastLineParam sLowCotrastLineParam;
		ConvertDict2LowCotrastLineParam(hvLowCotrastLineParam, sLowCotrastLineParam);
		int nRet = CheckLowCotrastLine(hoImage, hoErrReg, sLowCotrastLineParam);
		return nRet;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckLowCotrastLine(M):" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckLowCotrastLine(M):??");
	}
}
//  [4/16/2023 zhaoliang]????????????
void* MultiCheckStrgChroma(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &hvLowCotrastLineParam = hcppthread->GetInputCtrlParamTuple(1);

		HObject hoRegDark, hoRegLight;
		GenEmptyObj(&hoRegDark);
		GenEmptyObj(&hoRegLight);

		CCheck::CheckStrgChromatism(ho_Image, hoRegDark, hoRegLight, hvLowCotrastLineParam);
		hcppthread->StoreOutputIconicParamObject(0, hoRegDark);
		hcppthread->StoreOutputIconicParamObject(1, hoRegLight);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}

//  [4/16/2023 zhaoliang]?????????????
void* MultiCheckLowCotrastLine(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &hvLowCotrastLineParam = hcppthread->GetInputCtrlParamTuple(1);

		HObject hoRegErr;
		GenEmptyObj(&hoRegErr);

		CCheck::CheckLowCotrastLine(ho_Image, hoRegErr, hvLowCotrastLineParam);
		hcppthread->StoreOutputIconicParamObject(0, hoRegErr);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}

void* MultiCheckLightDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HObject &ho_MeanImage = hcppthread->GetInputIconicParamObject(1);
		const HObject &hoLeftEdgeReducedImage = hcppthread->GetInputIconicParamObject(2);
		const HObject &hoRightEdgeReducedImage = hcppthread->GetInputIconicParamObject(3);
		const HObject &ho_BlockRegion = hcppthread->GetInputIconicParamObject(4);
		const HTuple &hvRow1 = hcppthread->GetInputCtrlParamTuple(5);
		const HTuple &hvCol1 = hcppthread->GetInputCtrlParamTuple(6);
		const HTuple &hvMean = hcppthread->GetInputCtrlParamTuple(7);
		const HTuple &hvDev = hcppthread->GetInputCtrlParamTuple(8);
		const HTuple &hvleftMean = hcppthread->GetInputCtrlParamTuple(9);
		const HTuple &hvRightMean = hcppthread->GetInputCtrlParamTuple(10);
		const HTuple &hvToleranceWhite = hcppthread->GetInputCtrlParamTuple(11);
		const HTuple &hvDynWhite = hcppthread->GetInputCtrlParamTuple(12);
		const HTuple &dMergeDis = hcppthread->GetInputCtrlParamTuple(13);
		const HTuple &hvUseMaskSize = hcppthread->GetInputCtrlParamTuple(14);
		const HTuple &hvSecondThreshold = hcppthread->GetInputCtrlParamTuple(15);
		const HTuple &hvSplitNum = hcppthread->GetInputCtrlParamTuple(16);
		//  [3/17/2023 zhaoliang]????????????
		const HTuple &hvImageProc = hcppthread->GetInputCtrlParamTuple(17);
		
		HObject hoLightErr;
	
		CCheck::CheckLightDefect(ho_Image, ho_MeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
			ho_BlockRegion, hvRow1, hvCol1, hvMean, hvDev, hvleftMean, hvRightMean, hvToleranceWhite, hvDynWhite,
			dMergeDis, hvUseMaskSize, hvSecondThreshold, hvSplitNum, hvImageProc, hoLightErr);
		hcppthread->StoreOutputIconicParamObject(0, hoLightErr);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}
BOOL  CCheck::CheckDarkThresholdDefect(HObject ho_Image, HTuple hvMean, HTuple hvDev, double dToleranceDark, HObject &hoDarkErr)
{
	//  [4/4/2024 zl]???????? ????try catch
	CString strErr;
	try
	{
		strErr.Format("hvMean=%.2f dToleranceDark=%.2f", hvMean[0].D(), dToleranceDark);
		if (hvMean[0].D() - dToleranceDark < 0)
		{
			GenEmptyObj(&hoDarkErr);
		}
		else
		{
			Threshold(ho_Image, &hoDarkErr, 0, MAX(hvMean[0].D() - dToleranceDark, 0));
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckDarkThresholdDefect():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str()+ strErr);
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckDarkThresholdDefect()- ??"+ strErr);
	}
	return TRUE;
}
BOOL  CCheck::CheckDarkLocalThresholdDefect(HObject ho_Image, double dDynDark, BOOL bUseMaskSize, HObject &hoDynThreshReg)
{
	try
	{
		if (bUseMaskSize)
		{
			LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "dark",
				HTuple("mask_size").Append("scale"), HTuple(51).Append(dDynDark));
		}
		else
		{
			LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "dark",
				HTuple("scale"), dDynDark);
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckDarkLocalThresholdDefect():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckDarkLocalThresholdDefect()- ??");
	}
	return TRUE;
}
void* MultiCheckDarkThresholdDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &hvMean = hcppthread->GetInputCtrlParamTuple(1);
		const HTuple &hvDev = hcppthread->GetInputCtrlParamTuple(2);
		const HTuple &dToleranceWhite = hcppthread->GetInputCtrlParamTuple(3);
		HObject hoLightErr;
		CCheck::CheckDarkThresholdDefect(ho_Image, hvMean, hvDev, dToleranceWhite, hoLightErr);
		hcppthread->StoreOutputIconicParamObject(0, hoLightErr);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}
void* MultiCheckDarkLocalThresholdDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HTuple &dDynDark = hcppthread->GetInputCtrlParamTuple(1);
		const HTuple &hvUseMaskSize = hcppthread->GetInputCtrlParamTuple(2);
		HObject hoDynThreshReg;
		CCheck::CheckDarkLocalThresholdDefect(ho_Image, dDynDark, hvUseMaskSize, hoDynThreshReg);
		hcppthread->StoreOutputIconicParamObject(0, hoDynThreshReg);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}

void CheckStiffFilament_FrontLight(HObject hoCheckImage, s_StiffFilamentParam sStiffFilamentParam, HObject& ho_Stiff_Filament)
{
	HObject ho_MeanImage, ho_Src;
	//[2/21/2023 ZhangD]
	//GaussFilter(hoCheckImage, ho_MeanImage, 5);
	GaussFilter(hoCheckImage, &ho_MeanImage, sStiffFilamentParam.nMinMeanRange);
	hoCheckImage = ho_MeanImage;
	MeanImage(hoCheckImage, &ho_MeanImage, 51, 51);
	DynThreshold(hoCheckImage, ho_MeanImage, &ho_Src, sStiffFilamentParam.nTresh, "dark");
	//OpeningRectangle1(ho_Stiff_Filament, &ho_Stiff_Filament, 1.5, 1.5);
	HObject hoOpenH, hoOpenV;
	OpeningRectangle1(ho_Src, &hoOpenH, 1, 3);
	OpeningRectangle1(ho_Src, &hoOpenV, 3, 1);
	Union2(hoOpenH, hoOpenV, &ho_Stiff_Filament);
	Connection(ho_Stiff_Filament, &ho_Stiff_Filament);
	SelectShape(ho_Stiff_Filament, &ho_Stiff_Filament, HTuple("width").Append("height"), "or", HTuple(5).
		Append(5), HTuple(9999999).Append(9999999));
	DilationCircle(ho_Stiff_Filament, &ho_Stiff_Filament, 1);
	HObject hoUnion1;
	Union1(ho_Stiff_Filament, &hoUnion1);
	ClosingCircle(hoUnion1, &hoUnion1, 7);
	Connection(hoUnion1, &ho_Stiff_Filament);
	SelectShape(ho_Stiff_Filament, &ho_Stiff_Filament, HTuple("width").Append("height"), "or", HTuple(20).
		Append(20), HTuple(9999999).Append(9999999));
	Union1(ho_Stiff_Filament, &ho_Stiff_Filament);
	ClosingCircle(ho_Stiff_Filament, &ho_Stiff_Filament, 1.5);
	Connection(ho_Stiff_Filament, &ho_Stiff_Filament);
	HTuple hvTop, hvLeft, hvBottom, hvRight;
	HObject hoRect;
	SmallestRectangle1(ho_Stiff_Filament, &hvTop, &hvLeft, &hvBottom, &hvRight);
	GenRectangle1(&hoRect, hvTop - 10, hvLeft - 10, hvBottom + 10, hvRight + 10);
	Union1(hoRect, &hoRect);
	Intersection(ho_Src, hoRect, &ho_Stiff_Filament);
	ClosingCircle(ho_Stiff_Filament, &ho_Stiff_Filament, sStiffFilamentParam.nMergeDis);
}

void CheckStiffFilament_BackLight(HObject hoCheckImage, s_StiffFilamentParam sStiffFilamentParam, HObject& ho_Stiff_Filament)
{
	GenEmptyObj(&ho_Stiff_Filament);
	HObject ImageEmphasize, hoSrc;
	MeanImage(hoCheckImage, &ImageEmphasize, sStiffFilamentParam.nMinMeanRange, sStiffFilamentParam.nMinMeanRange);
	Emphasize(ImageEmphasize, &ImageEmphasize, 15, 15, 3);
	Threshold(ImageEmphasize, &hoSrc, 0, sStiffFilamentParam.nThrehBackLight);
	OpeningRectangle1(hoSrc, &ho_Stiff_Filament, 1.5, 1.5);
	Connection(ho_Stiff_Filament, &ho_Stiff_Filament);
	SelectShape(ho_Stiff_Filament, &ho_Stiff_Filament, HTuple("width"), "and", HTuple(5), HTuple(9999999));
	HObject hoUnion1;
	Union1(ho_Stiff_Filament, &hoUnion1);
	ClosingCircle(hoUnion1, &hoUnion1, sStiffFilamentParam.nMergeDis);
	Connection(hoUnion1, &ho_Stiff_Filament);
	SelectShape(ho_Stiff_Filament, &ho_Stiff_Filament, HTuple("width").Append("height"), "or", HTuple(20).
		Append(20), HTuple(9999999).Append(9999999));
	Union1(ho_Stiff_Filament, &ho_Stiff_Filament);
	ClosingCircle(ho_Stiff_Filament, &ho_Stiff_Filament, 1.5);
	Connection(ho_Stiff_Filament, &ho_Stiff_Filament);
	HTuple hvTop, hvLeft, hvBottom, hvRight;
	HObject hoRect;
	SmallestRectangle1(ho_Stiff_Filament, &hvTop, &hvLeft, &hvBottom, &hvRight);
	GenRectangle1(&hoRect, hvTop - 10, hvLeft - 10, hvBottom + 10, hvRight + 10);
	Union1(hoRect, &hoRect);
	Intersection(hoSrc, hoRect, &ho_Stiff_Filament);
	ClosingCircle(ho_Stiff_Filament, &ho_Stiff_Filament, sStiffFilamentParam.nMergeDis);
}

BOOL  CheckStiffFilament(HObject ho_Image, HObject hoExtRegion, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
	HObject hoBlockRegion, HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, BOOL bUseMaskSize,
	BOOL  bSecondThreshold, HTuple hvSplitNum, HObject& hoDarkErr, CString sClientName, s_StiffFilamentParam sStiffFilamentParam)
{
	HObject hoCheckImage, ho_Stiff_Filament;
	GenEmptyObj(&hoCheckImage);
	GenEmptyObj(&ho_Stiff_Filament);
	try
	{
		ReduceDomain(ho_Image, hoExtRegion, &hoCheckImage);
		if (sStiffFilamentParam.bBackLight)
		{
			CheckStiffFilament_BackLight(hoCheckImage, sStiffFilamentParam, ho_Stiff_Filament);
		}
		else
		{
			CheckStiffFilament_FrontLight(hoCheckImage, sStiffFilamentParam, ho_Stiff_Filament);
		}
		SelectShape(ho_Stiff_Filament, &hoDarkErr, "area", "and", 1, 999999999);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckStiffFilament():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		GenEmptyObj(&hoDarkErr);
		return FALSE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckStiffFilament()- ??");
		GenEmptyObj(&hoDarkErr);
		return FALSE;
	}
	return TRUE;
}
BOOL CCheck::CheckLowCotrastLine(HObject hoImage, HObject &hoErrReg, s_LowCotrastLineParam sLowCotrastLineParam)
{
	HObject hoCheckImage, ho_LowCotrastLine;
	GenEmptyObj(&hoCheckImage);
	GenEmptyObj(&ho_LowCotrastLine);
	GenEmptyObj(&hoErrReg);
	HTuple hvTimeSt,hvTimeEnd;
	HTuple hvTime;
	CString strTime;
	CFileOperate FileOperate;
	FileOperate.InitFile(GetLocLogPath());
	try
	{
		HObject  ho_ImageEmphasize,ho_ImageCorner, ho_ImageMean, ho_Image, ho_Region;
		HObject  hoDomian,hoDomianValid,ho_RegionClosing, ho_ConnectedRegions, ho_SelectedRegions;
		HObject  ho_SelectedRegions1, ho_RegionDilation, ho_RegionUnion;
		HObject  ho_ConnectedRegions1, ho_RegionUnion1, ho_RegionIntersection;
		HObject  ho_RegionTrans;

		// Local control variables
		HTuple  hv_Width, hv_Height, hv_WindowHandle;
		CountSeconds(&hvTimeSt);
		GetDomain(hoImage, &hoDomian);
		GetImageSize(hoImage, &hv_Width, &hv_Height);
		ErosionRectangle1(hoDomian, &hoDomianValid, sLowCotrastLineParam.nEnMaskSize * 2, 1);
		//ImageCorrForNonuniformity(hoImage);
		double dZoomX = 0.25;
		if (sLowCotrastLineParam.nMedianMaskSize > 0)
		{
			//MedianImage(hoImage, &hoImage, "circle", sLowCotrastLineParam.nMedianMaskSize, "mirrored");
			GaussFilter(hoImage, &hoImage, sLowCotrastLineParam.nMedianMaskSize);
		}
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("MedianImage-time=%.2fms", hvTime[0].D()*1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);
	

		CountSeconds(&hvTimeSt);
		Emphasize(hoImage, &ho_ImageEmphasize, sLowCotrastLineParam.nEnMaskSize, sLowCotrastLineParam.nEnMaskSize, sLowCotrastLineParam.dEnFactor);
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("Emphasize-time=%.2fms", hvTime[0].D() * 1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);

		ZoomImageFactor(ho_ImageEmphasize, &ho_ImageEmphasize, dZoomX, dZoomX, "constant");

		CountSeconds(&hvTimeSt);
		CornerResponse(ho_ImageEmphasize, &ho_ImageCorner, 20, 0.00001);
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("CornerResponse-time=%.2fms", hvTime[0].D() * 1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);

		CountSeconds(&hvTimeSt);
		//MeanImage(ho_ImageCorner, &ho_ImageMean, sLowCotrastLineParam.nMeanMaskSize, sLowCotrastLineParam.nMeanMaskSize);
		GrayOpeningRect(ho_ImageCorner, &ho_ImageMean, sLowCotrastLineParam.nMeanMaskSize, 1);
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("MeanImage-time=%.2fms", hvTime[0].D() * 1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);

		CountSeconds(&hvTimeSt);
		Emphasize(ho_ImageMean, &ho_Image, 13, 13, 2);
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("Emphasize2-time=%.2fms", hvTime[0].D() * 1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);

		CountSeconds(&hvTimeSt);
		Threshold(ho_Image, &ho_Region, sLowCotrastLineParam.nTresh, 255);
		ClosingRectangle1(ho_Region, &ho_RegionClosing, 5, 200*dZoomX);
		Connection(ho_RegionClosing, &ho_ConnectedRegions);
		SelectShape(ho_ConnectedRegions, &ho_SelectedRegions, "rb", "and", sLowCotrastLineParam.dQHXRbThresh*dZoomX, 99999);
		SelectShape(ho_SelectedRegions, &ho_SelectedRegions1, "struct_factor", "and", sLowCotrastLineParam.dQHXStructFactorThresh,
			10000);
		//?????????ÔøΩÔøΩ????
		DilationRectangle1(ho_SelectedRegions1, &ho_RegionDilation, sLowCotrastLineParam.nHXMergeDis, hv_Height);
		Union1(ho_RegionDilation, &ho_RegionUnion);
		//  [4/16/2023 zhaoliang]??????????ÔøΩÔøΩ????????
		ZoomRegion(hoDomianValid, &hoDomianValid, dZoomX, dZoomX);
		Intersection(ho_RegionUnion, hoDomianValid, &ho_RegionUnion);
		Connection(ho_RegionUnion, &ho_ConnectedRegions1);
		//???????ÔøΩÔøΩ??????
		Union1(ho_SelectedRegions1, &ho_RegionUnion1);
		Intersection(ho_ConnectedRegions1, ho_RegionUnion1, &ho_LowCotrastLine);
		ZoomRegion(ho_LowCotrastLine, &ho_LowCotrastLine, 1 / dZoomX, 1 / dZoomX);
		//ShapeTrans(ho_RegionIntersection, &ho_LowCotrastLine, "convex");
		
		CountSeconds(&hvTimeEnd);
		hvTime = hvTimeEnd - hvTimeSt;
		strTime.Format("Blob-time=%.2fms", hvTime[0].D() * 1000);
		FileOperate.WriteAlgOperateLog(GetLocLogPath(), "???????", "?????", strTime);

		hoErrReg = ho_LowCotrastLine;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckLowCotrastLine():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		GenEmptyObj(&hoErrReg);
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckLowCotrastLine()- ??");
		GenEmptyObj(&hoErrReg);
		return TRUE;
	}
	return FALSE;
}
//  [11/5/2023 zhaoliang]?????????? ????????—πÔøΩÔøΩÔøΩÔøΩÔø??????ÔøΩÔøΩ?4???????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????
BOOL CCheck::CheckStrgChromatism(HObject hoImage, HObject &hoErrDark, HObject &hoErrLight, s_StrgChromatismParam sStrgChromatismParam)
{ 
	try
	{
		HTuple hvMean, hvDev;
		double dScaleDark, dScaleLight;
		GenEmptyObj(&hoErrDark);
		GenEmptyObj(&hoErrLight);
		Intensity(hoImage, hoImage, &hvMean, &hvDev);
		//  [11/19/2023 zhaoliang]??????????
		HObject  ho_ImageZoomed, ho_Region;
		HObject  ho_ImageEmphasize, ho_ImageMin;
		HObject  ho_Region1, ho_RegionDil, ho_ConnectedRegions;
		HObject  ho_RegionIntersection, ho_RegionZoom;

		if (sStrgChromatismParam.dWeightDark > 0)
		{
			dScaleDark = hvMean[0].D() / hvDev[0].D()*sStrgChromatismParam.dWeightDark;
			Threshold(hoImage, &hoErrDark, 0, hvMean - hvDev*dScaleDark);
			Connection(hoErrDark, &hoErrDark);
			SelectShape(hoErrDark, &hoErrDark, "area", "and", 0, sStrgChromatismParam.dAreaDark);
		}
		if (sStrgChromatismParam.dWeightLight > 0)
		{
			dScaleLight = (255-hvMean[0].D()) / hvDev[0].D()*sStrgChromatismParam.dWeightLight;
			Threshold(hoImage, &hoErrLight, hvMean+ hvDev*dScaleLight,255);
			Connection(hoErrLight, &hoErrLight);
			SelectShape(hoErrLight, &hoErrLight, "area", "and", 0, sStrgChromatismParam.dAreaLight);
		}

		//????????
		HTuple  hv_Mean, hv_Deviation, hv_dsacle;
		if (sStrgChromatismParam.dJHWeightLight > 0 || sStrgChromatismParam.dJHWeightDark > 0)
		{
			int nZoom = sStrgChromatismParam.nJHZoom;
			int nMergeDis = sStrgChromatismParam.nJHMergeDis;

			BOOL bIsLocal = TRUE;
			//WriteObject(hoImage, "D://hoImage.hobj");
			ZoomImageFactor(hoImage, &ho_ImageZoomed, 1.0 / nZoom, 1.0 / nZoom,
				"constant");
			//  [3/22/2024 zlzyf]???????????
			HObject hoDomain,hoTans, hoDif;
			GetDomain(ho_ImageZoomed, &hoDomain);
			ShapeTrans(hoDomain, &hoTans, "rectangle1");
			Difference(hoTans, hoDomain, &hoDif);
			DilationRectangle1(hoDif, &hoDif, 3, 3);

			if (!bIsLocal)
			{
				Emphasize(ho_ImageZoomed, &ho_ImageEmphasize, 101, 101, sStrgChromatismParam.dJHEmpScale);
				MedianImage(ho_ImageEmphasize, &ho_ImageMin, "circle", 1, "mirrored");
				Intensity(ho_ImageMin, ho_ImageMin, &hv_Mean, &hv_Deviation);
			}
			if (sStrgChromatismParam.dJHWeightDark > 0)
			{
				GenEmptyObj(&ho_Region1);
				GenEmptyObj(&ho_RegionZoom);
			
				if (bIsLocal)
				{
					LocalThreshold(ho_ImageZoomed, &ho_Region1, "adapted_std_deviation", "dark", "scale", sStrgChromatismParam.dJHWeightDark);
				}
				else
				{
					hv_dsacle = (hv_Mean / hv_Deviation) * sStrgChromatismParam.dJHWeightDark;
					Threshold(ho_ImageMin, &ho_Region1, 0, hv_Mean - (hv_Deviation * hv_dsacle));
				}
				Difference(ho_Region1, hoDif, &ho_Region1);
				DilationRectangle1(ho_Region1, &ho_RegionDil, nMergeDis, nMergeDis);
				Connection(ho_RegionDil, &ho_ConnectedRegions);
				SelectShape(ho_ConnectedRegions, &ho_ConnectedRegions, "area", "and", sStrgChromatismParam.dJHAreaDark/nZoom,9999999);
				Intersection(ho_ConnectedRegions, ho_Region1, &ho_RegionIntersection);
				ZoomRegion(ho_RegionIntersection, &ho_RegionZoom, nZoom, nZoom);
				ConcatObj(hoErrDark, ho_RegionZoom,&hoErrDark);
			}
			if (sStrgChromatismParam.dJHWeightLight > 0)
			{
				GenEmptyObj(&ho_Region1);
				GenEmptyObj(&ho_RegionZoom);
				if (bIsLocal)
				{
					LocalThreshold(ho_ImageZoomed, &ho_Region1, "adapted_std_deviation", "light", "scale", sStrgChromatismParam.dJHWeightLight);
				}
				else
				{
					hv_dsacle = (hv_Mean / hv_Deviation) * sStrgChromatismParam.dJHWeightLight;
					Threshold(ho_ImageMin, &ho_Region1, MIN((hv_Mean + (hv_Deviation * hv_dsacle)), 255), 255);
				}
				Difference(ho_Region1, hoDif, &ho_Region1);
				DilationRectangle1(ho_Region1, &ho_RegionDil, nMergeDis, nMergeDis);
				Connection(ho_RegionDil, &ho_ConnectedRegions);
				SelectShape(ho_ConnectedRegions, &ho_ConnectedRegions, "area", "and", sStrgChromatismParam.dJHAreaLight / nZoom, 9999999);
				Intersection(ho_ConnectedRegions, ho_Region1, &ho_RegionIntersection);
				ZoomRegion(ho_RegionIntersection, &ho_RegionZoom, nZoom, nZoom);
				ConcatObj(hoErrLight, ho_RegionZoom, &hoErrLight);
			}
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckStrgChromatism():" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		GenEmptyObj(&hoErrDark);
		GenEmptyObj(&hoErrLight);
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckStrgChromatism()- ??");
		GenEmptyObj(&hoErrDark);
		GenEmptyObj(&hoErrLight);
		return TRUE;
	}
	return FALSE;
}
BOOL CCheck::CheckStrgChromatism(HObject hoImage, HObject &hoErrDark, HObject &hoErrLight, HTuple hvStrgChromatismParam)
{
	try
	{
		s_StrgChromatismParam sStrgChromatismParam;
		ConvertDict2StrgChromatism(hvStrgChromatismParam, sStrgChromatismParam);
		int nRet = CheckStrgChromatism(hoImage, hoErrDark, hoErrLight, sStrgChromatismParam);
		return nRet;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckStrgChromatism(M):" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckStrgChromatism(M):??");
	}
}
BOOL  CCheck::CheckDarkDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
	HObject hoBlockRegion, HTuple hvMean, HTuple hvDev,
	HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, BOOL bUseMaskSize,
	BOOL  bSecondThreshold, HTuple hvSplitNum, CString sClientName, s_StiffFilamentParam sStiffFilamentParam, s_ImageProc sImageProc,HObject& hoDarkErr)
{

	HObject   hoDynThreshReg;
	HObject   hoClosingReg;
	HObject   hoConnReg;
	HObject   hoTransReg, hoIntersectionReg, hoLeftErr, hoRightErr, hoEdgeErr, hoMeanHigh, hoOpenRegion, ho_Stiff_Filament;
	GenEmptyObj(&hoTransReg);
	GenEmptyObj(&hoClosingReg);
	GenEmptyObj(&hoDarkErr);
	GenEmptyObj(&hoDynThreshReg);
	GenEmptyObj(&hoConnReg);
	GenEmptyObj(&hoIntersectionReg);
	GenEmptyObj(&hoLeftErr);
	GenEmptyObj(&hoRightErr);
	GenEmptyObj(&hoEdgeErr);
	GenEmptyObj(&hoMeanHigh);
	GenEmptyObj(&hoOpenRegion);
	GenEmptyObj(&ho_Stiff_Filament); //[2/21 /2023 ZhangD]???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????

	CFileOperate FileOperate;
	CString    m_strWorkPath, m_strConfigFilePath,m_strStcLogPath;//??????ÔøΩÔøΩ??
	m_strWorkPath = FileOperate.GetCurrentAppPath();					// ????ÔøΩÔøΩ??
	m_strWorkPath.Delete(m_strWorkPath.GetLength()-1, 1);	// ???????ÔøΩÔøΩ?????????'\'	
	m_strConfigFilePath.Format("%s\\SysConfig\\SysConfig.ini",m_strWorkPath);
	GetPrivateProfileString("ÔøΩÔøΩ??????", "?????????ÔøΩÔøΩ??","", m_strStcLogPath.GetBuffer(256),256,m_strConfigFilePath);
		m_strStcLogPath.ReleaseBuffer();

	try
	{
		if (sImageProc.bEnContrast)
		{
			Emphasize(ho_Image, &ho_Image, sImageProc.nEnMaskSize, sImageProc.nEnMaskSize, sImageProc.dEnFactor);
		}

		HObject hoTempRegion;
		GenEmptyObj(&hoTempRegion);
		GetDomain(ho_Image, &hoTempRegion);
		HTuple   hvTop, hvBottom, hvLeft, hvRight;
		SmallestRectangle1(hoTempRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
		int  nSplitRegionWid;
		nSplitRegionWid = (int)((hvRight - hvLeft) / hvSplitNum[0].I());
		for (int i = 0; i < hvSplitNum[0].I(); i++)
		{
			HObject hoTempCheckRegion, hoCheckImage, hoTempDark;
			GenEmptyObj(&hoTempCheckRegion);
			GenEmptyObj(&hoCheckImage);
			GenEmptyObj(&hoTempDark);
			if (i != hvSplitNum[0].I() - 1)
			{
				GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * nSplitRegionWid, hvBottom, hvLeft + (i + 1)*nSplitRegionWid);
			}
			else
			{
				GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * nSplitRegionWid, hvBottom, hvRight);
			}
			Intensity(hoTempCheckRegion, ho_Image, &hvMean, &hvDev);
			ReduceDomain(ho_Image, hoTempCheckRegion, &hoCheckImage);

			if (dToleranceDark != 0)
			{
				if (sImageProc.bEnContrast)
				{
					dToleranceDark *= sImageProc.dEnFactor;
				}
				CheckDarkThresholdDefect(hoCheckImage, hvMean, hvDev, dToleranceDark, hoTempDark);
				Union2(hoDarkErr, hoTempDark, &hoDarkErr);

				if (sImageProc.bEnContrast)
				{
					MeanImage(hoCheckImage, &ho_MeanImage, 41, 41);
					DynThreshold(hoCheckImage, ho_MeanImage, &hoTempDark, dToleranceDark, "dark");
				}
				Union2(hoDarkErr, hoTempDark, &hoDarkErr);
			}
			if (dDynDark != 0)
			{
				if (sImageProc.bEnContrast)
				{
					dDynDark *= sImageProc.dEnFactor;
				}
				//CheckDarkLocalThresholdDefect(hoCheckImage, dDynDark, bUseMaskSize, hoDynThreshReg);
				//Union2(hoDarkErr, hoDynThreshReg, &hoDarkErr);
			}
		}
		HObject   hoTempInter;
		GenEmptyObj(&hoTempInter);
		Intersection(hoDarkErr, hoBlockRegion, &hoTempInter);
		Difference(hoDarkErr, hoTempInter, &hoDarkErr);
		ClosingCircle(hoDarkErr, &hoClosingReg, dMergeDis);
		OpeningCircle(hoClosingReg, &hoDarkErr, 1.5);
		Connection(hoClosingReg, &hoClosingReg);
		Intersection(hoClosingReg, hoDarkErr, &hoDarkErr);

		SelectShape(hoDarkErr, &hoDarkErr, "area", "and", 1, 999999999);
	}
	catch (HException& e)
	{
		std::string strP = e.ProcName();
		std::string strE = e.ErrorMessage();
		strE = "CheckDarkDefect():" +strP +"-" +strE;
		FileOperate.WriteAlgExceptionLog(m_strStcLogPath, "?????", "?????", strE.c_str());

		//????????????????
		GenEmptyObj(&hoDarkErr);

		return TRUE;
	}
	catch (...)
	{
		FileOperate.WriteAlgExceptionLog(m_strStcLogPath, "?????", "?????", "CheckDarkDefect()??");

		//????????????????
		GenEmptyObj(&hoDarkErr);
		return TRUE;
	}

	return FALSE;
}
//  [3/17/2023 zhaoliang]????halcon???????????halcon????? ??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
BOOL  CCheck::CheckDarkDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
	HObject hoBlockRegion, HTuple hvMean, HTuple hvDev,
	HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, BOOL bUseMaskSize,
	BOOL  bSecondThreshold, HTuple hvSplitNum, HTuple hvClientName, HTuple hvStiffFilamentParam, HTuple hvImageProc, HObject& hoDarkErr)
{
	try
	{
		s_StiffFilamentParam sStiffFilamentParam;
		s_ImageProc sImageProc;
		CString strClientName;
		ConvertDict2StiffFilamentParam(hvStiffFilamentParam, sStiffFilamentParam);
		ConvertDict2ImageProParam(hvImageProc, sImageProc);
		strClientName.Format("%s", hvClientName[0].S().Text());
		int nRet = CheckDarkDefect(ho_Image, ho_MeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion, hvMean, hvDev, hvLeftMean, hvRightMean,dToleranceDark, dDynDark, dMergeDis, bUseMaskSize, bSecondThreshold, hvSplitNum,
			strClientName, sStiffFilamentParam, sImageProc, hoDarkErr);
		return nRet;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "CheckDarkDefect(M):" + strP + strE;
		CFileOperate FileOperate;
		FileOperate.InitFile(GetLocLogPath());
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		GenEmptyObj(&hoDarkErr);
		return TRUE;
	}
	catch (...)
	{
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", "CheckDarkDefect(M)- ??");
		GenEmptyObj(&hoDarkErr);
		return TRUE;
	}
}

void* MultiCheckLocalLightDefect(void* hcthread)
{
	HDevThread* hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject& hoImage = hcppthread->GetInputIconicParamObject(0);
		const HTuple& hvDynLight = hcppthread->GetInputCtrlParamTuple(1);
		HObject hoDynThreshReg;
		LocalThreshold(hoImage, &hoDynThreshReg, "adapted_std_deviation", "light",
			HTuple("mask_size").Append("scale"), HTuple(51).Append(hvDynLight[0].D()));
		hcppthread->StoreOutputIconicParamObject(0, hoDynThreshReg);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}


void* MultiCheckDarkDefect(void *hcthread)
{
	HDevThread*  hcppthread = (HDevThread*)hcthread;
	try
	{
		const HObject &ho_Image = hcppthread->GetInputIconicParamObject(0);
		const HObject &ho_MeanImage = hcppthread->GetInputIconicParamObject(1);
		const HObject &hoLeftEdgeReducedImage = hcppthread->GetInputIconicParamObject(2);
		const HObject &hoRightEdgeReducedImage = hcppthread->GetInputIconicParamObject(3);
		const HObject &ho_BlockRegion = hcppthread->GetInputIconicParamObject(4);
		const HTuple &hvMean = hcppthread->GetInputCtrlParamTuple(5);
		const HTuple &hvDev = hcppthread->GetInputCtrlParamTuple(6);
		const HTuple &hvLeftMean = hcppthread->GetInputCtrlParamTuple(7);
		const HTuple &hvRightMean = hcppthread->GetInputCtrlParamTuple(8);
		const HTuple &hvToleranceDark = hcppthread->GetInputCtrlParamTuple(9);
		const HTuple &hvDynDark = hcppthread->GetInputCtrlParamTuple(10);
		const HTuple &hvMergeDis = hcppthread->GetInputCtrlParamTuple(11);
		const HTuple &hvUseMaskSize = hcppthread->GetInputCtrlParamTuple(12);
		const HTuple &hvSecondThreshold = hcppthread->GetInputCtrlParamTuple(13);
		const HTuple &hvSplitNum = hcppthread->GetInputCtrlParamTuple(14);
		const HTuple &hvClientName = hcppthread->GetInputCtrlParamTuple(15);
		const HTuple &hvStiffFilamentParam = hcppthread->GetInputCtrlParamTuple(16);
		const HTuple &hvImageProc = hcppthread->GetInputCtrlParamTuple(17);

		HObject hoDarkErr;
	
		CCheck::CheckDarkDefect(ho_Image, ho_MeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, ho_BlockRegion,
			hvMean, hvDev, hvLeftMean, hvRightMean, hvToleranceDark, hvDynDark, hvMergeDis, hvUseMaskSize, hvSecondThreshold,
			hvSplitNum, hvClientName, hvStiffFilamentParam, hvImageProc, hoDarkErr);
		hcppthread->StoreOutputIconicParamObject(0, hoDarkErr);
		hcppthread->Exit();
		delete hcppthread;
	}
	catch (HException& exc)
	{
		bool is_direct_call = hcppthread->IsDirectCall();
		hcppthread->Exit();
		delete hcppthread;
		if (is_direct_call)
			throw exc;
	}
	return NULL;
}
void   CCheck::GenCheckImage(HObject hoImage, int nFoilGrayMin, int nFoilGrayMax, HObject hoReducedImage, int nSplitNum, vector<s_CheckImage>& vecsCheckImage)
{
	HObject hoTempRegion;
	GenEmptyObj(&hoTempRegion);
	GetDomain(hoReducedImage, &hoTempRegion);
	HTuple   hvTop, hvBottom, hvLeft, hvRight;
	SmallestRectangle1(hoTempRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
	double  dSplitRegionWid;
	dSplitRegionWid = (hvRight - hvLeft) / nSplitNum;
	for (int i = 0; i < nSplitNum; i++)
	{
		s_CheckImage sCheckImage;
		HObject hoTempCheckRegion, hoTempReducedImage;
		GenEmptyObj(&hoTempCheckRegion);
		GenEmptyObj(&hoTempReducedImage);
		if (i != nSplitNum - 1)
		{
			GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * dSplitRegionWid, hvBottom, hvLeft + (i + 1)*dSplitRegionWid);
		}
		else
		{
			GenRectangle1(&hoTempCheckRegion, hvTop, hvLeft + i * dSplitRegionWid, hvBottom, hvRight);
		}
		HTuple hvMean, hvDev;
		Intensity(hoTempCheckRegion, hoImage, &hvMean, &hvDev);
		if (nFoilGrayMin <= hvMean[0].D() && hvMean[0].D() <= nFoilGrayMax)
		{
			sCheckImage.dGrayMean = hvMean[0].D();
			sCheckImage.dDev = hvDev[0].D();
			ReduceDomain(hoImage, hoTempCheckRegion, &hoTempReducedImage);
			sCheckImage.hoCheckImage = hoTempReducedImage;
			vecsCheckImage.push_back(sCheckImage);
		}
	}
}

BOOL CCheck::CountTime(HTuple& hv_TimeStart, HTuple& hv_TimeCount, CString str, BOOL bCheckDate)
{
	if (hv_TimeStart.TupleLength() == 0)
		hv_TimeCount = 0;
	else
	{
		CountSeconds(&hv_TimeCount);
		hv_TimeCount -= hv_TimeStart;
	}
	CountSeconds(&hv_TimeStart);
	CString strTime, strWorkStationID;
	strWorkStationID.Format("??ÔøΩÔøΩ:%d", m_nCurWorkStationID);
	strTime.Format("???????%.2fms", hv_TimeCount[0].D() * 1000);
	CString sTemp;
	sTemp.Format("??ÔøΩÔøΩ%d", m_nCurWorkStationID);
	sTemp = sTemp + "???????????";
	FlowLog.WirteLog(m_strLogPath, sTemp, "???????", strWorkStationID + str + strTime, bCheckDate);
	return TRUE;
}

// ??????????+???????? ??????????????????ÔøΩÔøΩ????/?????
// ???1??Image          ????????? (????????const??????????????)
// ???2??MaxWidthRegion ????????ROI????????? (const???????)
// ???3??SegNum         ?????????????????10??????10?????
// ???????HTuple        ?????ÔøΩÔøΩ?????????????????????????
HTuple CCheck::GetCoatingRate(const HObject& Image, const HObject& MaxWidthRegion, const HTuple& SegNum, s_CheckResult& sCheckResult)
{
	// ???????ÔøΩÔøΩ???????????ÔøΩ ¶ÔøΩ???/?????????
	HTuple  AllRate, Mean, Deviation, Index, Area, Row, Column, RegionSegArea, TRate, Width, Height;
	HObject ImageReduced, Partitioned, ObjectSelected, ImageReduced1, Region;

	// ?????????????Ôø??????????????0
	TupleGenConst(SegNum, 0, &AllRate);
	// ?ÔøΩÔøΩ?ROI???????ÔøΩÔøΩ???
	ReduceDomain(Image, MaxWidthRegion, &ImageReduced);
	// ?????????????????????????
	RegionFeatures(MaxWidthRegion, "width", &Width);
	RegionFeatures(MaxWidthRegion, "height", &Height);
	// ???ÔøΩÔøΩ???ROI????
	PartitionRectangle(MaxWidthRegion, &Partitioned, Width / (SegNum+0.0), Height);
	// ??????????????????????
	Intensity(Partitioned, ImageReduced, &Mean, &Deviation);


	s_sErrorInfo sErrorInfo;

	// ??????????ÔøΩÔøΩ?ÔøΩÔøΩ??????????????+????????
	for (Index = 0; Index <= SegNum - 1; Index += 1)
	{
		// ??ÔøΩÔøΩ??????????????????
		SelectObj(Partitioned, &ObjectSelected, Index + 1);
		// ?ÔøΩÔøΩ????????????????????
		ReduceDomain(ImageReduced, ObjectSelected, &ImageReduced1);
		// ??????????????????????????
		Threshold(ImageReduced1, &Region, 0, Mean[Index] - 1.5 * Deviation[Index]);

		// ????????????????
		AreaCenter(Region, &Area, &Row, &Column);
		RegionFeatures(ObjectSelected, "area", &RegionSegArea);
		TRate = (Area + 0.0) / RegionSegArea; // +0.0 ??????????????????????

		// ?????????????????????????????
		TupleConcat(AllRate, TRate, &AllRate);

		//  [1/20/2026 iforw]????????99???????
		s_sErrorInfo sErrorInfo;
		sErrorInfo.bytErrorType = LB_ET_TRATE;
		HTuple lRow1, lCol1, lRow2, lCol2;
		sprintf(sErrorInfo.cErrorDescription, "?????=%.2f", TRate[0].D());
		sErrorInfo.dArea = TRate[0].D();
		SmallestRectangle1(ObjectSelected, &lRow1, &lCol1, &lRow2, &lCol2);

		if (lRow1.TupleLength() > 0&& TRate<m_sCoatingRateParam.dMinRate)
		{
			SetRect(&sErrorInfo.RectErrorReg, lCol1[0].D(), lRow1[0].D(), lCol2[0].D(), lRow2[0].D());
			sCheckResult.lstErrorInfo.push_back(sErrorInfo);
			sCheckResult.nErrorCount++;
		}

	}
	// ???????ÔøΩÔøΩ????????????????
	return AllRate;
}

//  [4/1/2026 iforw]??????ÔøΩÔøΩ???????
s_Status CCheck::GetCutEdgeRegion(const HObject& ho_Image, const HObject& ho_CheckRegion, HObject &hoCutEdge)
{
	try
	{
		// Local iconic variables
		HObject   ho_ImageZoom, ho_ImageMean;
		HObject  ho_RegionDynThresh, ho_RegionOpening, ho_RegionDilation;

		// Local control variables
		HTuple  hv_Width, hv_Height;

		GetImageSize(ho_Image, &hv_Width, &hv_Height);


		ZoomImageSize(ho_Image, &ho_ImageZoom, hv_Width, m_sCutEdgeParam.nZoomHeight, "constant");
		MeanImage(ho_ImageZoom, &ho_ImageMean, m_sCutEdgeParam.nMeanMaskWidth, m_sCutEdgeParam.nMeanMaskHeight);
		
		if (m_sCutEdgeParam.nCheckType == 0)
		{
			DynThreshold(ho_ImageZoom, ho_ImageMean, &ho_RegionDynThresh, m_sCutEdgeParam.nLightThresh, "light");
		}
		else
		{
			DynThreshold(ho_ImageZoom, ho_ImageMean, &ho_RegionDynThresh, m_sCutEdgeParam.nDarkThresh, "dark");
		}

		/*WriteObject(ho_RegionDynThresh, "D://ho_RegionDynThresh.hobj");*/

		OpeningRectangle1(ho_RegionDynThresh, &ho_RegionOpening, m_sCutEdgeParam.nOpeningH, m_sCutEdgeParam.nOpeningV);

		DilationRectangle1(ho_RegionOpening, &hoCutEdge, m_sCutEdgeParam.nCutEdgeW, hv_Height * 2);

		Intersection(hoCutEdge,ho_CheckRegion, &hoCutEdge);

		WriteObject(ho_Image,"D://ho_Image.obj");
		WriteObject(ho_CheckRegion, "D://ho_CheckRegion.obj");
		WriteObject(hoCutEdge, "D://hoCutEdge.obj");

        return m_sStatus;
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GetCutEdgeRegion():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}		
}

//??????????
//????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????????
s_Status CCheck::GrayCheck(HObject ho_Image, HObject hoImage, vector<HObject> vecReducedImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	try
	{
		HTuple hvTimeStart, hvTimeEnd;
		CountTime(hvTimeStart, hvTimeEnd, "GrayCheck???");
		s_Status sStatus;
		m_sStatus = sStatus;
		BOOL   bUseMaskSize = TRUE;
		if (!m_CfgData.bIsCheckWhite && !m_CfgData.bIsCheckBlack && !m_sStiffFilamentParam.bCheckStiffFilament && !m_sLowCotrastLineParam.bCheckLowCotrastLine&&!m_sStrgChromatismParam.bCheckStrgChromatism)
		{
			return m_sStatus;
		}
		HObject hoDomain, hoImageLight, hoMeanLow, hoMeanHigh, hoDynThreshReg, hoThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HObject hoErrSelReg, hoMeanImage;
		HTuple htMean, htDev, htNum;
		string strClass;//????????????????
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);
		GenEmptyObj(&hoMeanImage);
		GenEmptyObj(&m_hoLowCotrastLine);

		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;
		HTuple hTimeStart1, hTimeCount1;
		CountSeconds(&hTimeStart1);
		if (m_CfgData.nCheckMode == 3)
		{
			MeanImage(ho_Image, &hoMeanImage, 5, 5);
			SubImage(ho_Image, hoMeanImage, &ho_Image, 4, 100);
			/*GaussFilter(hoImage,&hoMeanImage,5);
			ScaleImageMax(hoMeanImage,&hoMeanImage);
			Emphasize(hoMeanImage,&hoMeanImage,5,5,1.5);
			Illuminate(hoMeanImage,&hoMeanImage,20,20,0.55);
			EquHistoImage(hoMeanImage,&hoMeanImage);*/
		}
		vector<s_CheckImage>  vecsCheckImage; //?????????????
		vecsCheckImage.clear();
		map<int, HObject>   mapLightErrCheckRegion;
		map<int, HObject>   mapDarkErrCheckRegion;
		mapLightErrCheckRegion.clear();
		mapDarkErrCheckRegion.clear();
		//  [4/16/2023 zhaoliang] ??????????
		map<int, HObject>   mapQHHRegion;
		mapQHHRegion.clear();

		//  [4/16/2023 zhaoliang]??????
		map<int, HObject>   mapStrgRegionDark;
		map<int, HObject>   mapStrgRegionLight;
		mapStrgRegionDark.clear();
		mapStrgRegionLight.clear();

		if (m_CfgData.bMultiThread)
		{
			for (int i = 0; i < vecReducedImage.size(); i++)
			{
				GenCheckImage(ho_Image, m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, vecReducedImage[i], 1, vecsCheckImage);
			}
		}
		else
		{
			for (int i = 0; i < vecReducedImage.size(); i++)
			{
				GenCheckImage(ho_Image, m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, vecReducedImage[i], 1, vecsCheckImage);
			}
		}

		if (vecsCheckImage.size() == 0)
		{
			return m_sStatus;
		}
		BOOL bIsDynBlack, bIsDynWhite;
		bIsDynBlack = bIsDynWhite = FALSE;
		if (Cfgdata.dDynBlack < 255 && Cfgdata.dDynBlack>0)
		{
			bIsDynBlack = TRUE;
		}
		if (Cfgdata.dDynWhite < 255 && Cfgdata.dDynWhite>0)
		{
			bIsDynWhite = TRUE;
		}
		if (bIsDynWhite || bIsDynBlack)
		{
			if (m_nProductType == 1)
			{
				MeanImage(hoImage, &hoMeanHigh, 41, 41);
			}
		}
		HTuple htStructFactor;
		HObject   hoLeftRegion, hoRightRegion, hoCheckRegion, hoBlockRegion;
		GenEmptyObj(&hoLeftRegion);
		GenEmptyObj(&hoRightRegion);
		GenEmptyObj(&hoCheckRegion);
		GenEmptyObj(&hoBlockRegion);
		HObject  hoLightErrRegion, hoDarkErrRegion,hoAllErrRegion;
		GenEmptyObj(&hoLightErrRegion);
		GenEmptyObj(&hoDarkErrRegion);
		GenEmptyObj(&hoAllErrRegion);
		HObject  hoTempErr;
		GenEmptyObj(&hoTempErr);

		double  dMergeDis;
		if (Cfgdata.bIsComPressCheck)
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio;
		}
		else
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution;
		}
		if (dMergeDis < 1.5)
		{
			dMergeDis = 1.5;
		}
		HObject  hoErrRegion;
		GenEmptyObj(&hoErrRegion);
		HObject   hoLeftLightErr, hoRightLightErr, hoLeftDarkErr, hoRightDarkErr;
		GenEmptyObj(&hoLeftLightErr);
		GenEmptyObj(&hoRightLightErr);
		GenEmptyObj(&hoLeftDarkErr);
		GenEmptyObj(&hoRightDarkErr);

		GenEmptyObj(&m_hoDarkErr);
		GenEmptyObj(&m_hoLightErr);
		
		HDevThread*         hcppthread_handle;
		HDevThreadContext   hcppthread_context; // <-signals begin of procedure
		HTuple hvTread;
		HTuple hvThreadAll = HTuple();
		if (m_sStiffFilamentParam.bCheckStiffFilament)
		{
			HObject hoTempDarkErr, hoCheckRegion;
			GenEmptyObj(&hoTempDarkErr);
			if (m_CfgData.bIsComPressCheck)
				ZoomRegion(m_hoAutoExtReg, &hoCheckRegion, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
			else
				hoCheckRegion = m_hoAutoExtReg;
			CheckStiffFilament(m_hWorkStationImage, hoCheckRegion, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion,
				hvLeftEdgeMean, hvRightEdgeMean, Cfgdata.dToleranceBlack, Cfgdata.dDynBlack, dMergeDis,
				bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, hoTempDarkErr, m_sClientName, m_sStiffFilamentParam);
			if (m_CfgData.bIsComPressCheck)
				ZoomRegion(hoTempDarkErr, &hoTempDarkErr, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio);
			Union2(hoLeftDarkErr, hoTempDarkErr, &hoLeftDarkErr);
		}

		//  [4/15/2023 zhaoliang]?????????????
		if (m_sLowCotrastLineParam.bCheckLowCotrastLine)
		{
			HObject hoTempDarkErr, hoCheckRegion,hoChekImage;
			GenEmptyObj(&hoTempDarkErr);
			if (m_CfgData.bIsComPressCheck)
				ZoomRegion(m_hoAutoExtReg, &hoCheckRegion, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
			else
				hoCheckRegion = m_hoAutoExtReg;
			
			if (m_CfgData.bMultiThread)
			{
				HTuple hvLowCotrastLineParam, htW, htH;
				HObject hoImage, hoReduceImage,hoSegReg,hoSelReg;
				ConvertLowCotrastLineParam2Dict(m_sLowCotrastLineParam, hvLowCotrastLineParam);

				//  [4/16/2023 zhaoliang]??—πÔøΩÔøΩÔøΩÔøΩÔø????????????????????? ????—πÔøΩÔøΩÔøΩÔøΩÔø?????????????
				if (m_CfgData.bIsComPressCheck&&m_CfgData.dComPressRatio < 1)
				{
					RegionFeatures(hoCheckRegion, "width", &htW);
					RegionFeatures(hoCheckRegion, "height", &htH);
					PartitionRectangle(hoCheckRegion, &hoSegReg, htW / m_sLowCotrastLineParam.nThreadNum, htH);
					hoImage = m_hWorkStationImage;
					for (int i = 0; i <m_sLowCotrastLineParam.nThreadNum; i++)
					{
						SelectObj(hoSegReg, &hoSelReg, i + 1);
						ReduceDomain(hoImage, hoSelReg, &hoReduceImage);
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckLowCotrastLine), 2, 1);
						hcppthread_handle->SetInputIconicParamObject(0, hoReduceImage);
						hcppthread_handle->SetInputCtrlParamTuple(1, hvLowCotrastLineParam);


						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapQHHRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}
				else
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckLowCotrastLine), 2, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputCtrlParamTuple(1, hvLowCotrastLineParam);


						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapQHHRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}
				
				HDevThread::ParJoin(hvThreadAll);
				//  [4/16/2023 zhaoliang]
				for (int i = 0; i < mapQHHRegion.size(); i++)
				{
					ConcatObj(m_hoLowCotrastLine, mapQHHRegion[i], &m_hoLowCotrastLine);
				}

			}
			else
			{
				if (m_CfgData.bIsComPressCheck&&m_CfgData.dComPressRatio < 1)
				{
					ReduceDomain(m_hWorkStationImage, hoCheckRegion, &hoChekImage);
					CheckLowCotrastLine(hoChekImage, hoTempDarkErr, m_sLowCotrastLineParam);
					ConcatObj(m_hoLowCotrastLine, hoTempDarkErr, &m_hoLowCotrastLine);
				}
				else
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						CheckLowCotrastLine(vecsCheckImage[i].hoCheckImage, hoTempDarkErr, m_sLowCotrastLineParam);
						ConcatObj(m_hoLowCotrastLine, hoTempDarkErr, &m_hoLowCotrastLine);
					}
				}
			}
		}

		//  [3/15/2023 zhaoliang]???????????ÔøΩÔøΩ??
		if (m_sImageProc.bCorNonUniform)
		{
			for (int i = 0; i < vecsCheckImage.size(); i++)
			{
				ImageCorrForNonuniformity(vecsCheckImage[i].hoCheckImage, 2);
			}
		}

		//  [1/19/2026 iforw] ??????????
		if (m_sCoatingRateParam.bCheckTRate)
		{
			if (m_CfgData.bIsComPressCheck)
				ZoomRegion(m_hoAutoExtReg, &hoCheckRegion, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
			else
				hoCheckRegion = m_hoAutoExtReg;
			HTuple HvAllRate=GetCoatingRate(m_hWorkStationImage, hoCheckRegion, m_sCoatingRateParam.nTFnum, sCheckResult);
		}

		//  [4/1/2026 iforw]??ÔøΩÔøΩ??ÔøΩÔøΩ?????
		HObject hoCutEdgeRegion;
		GenEmptyObj(&hoCutEdgeRegion);
		if (m_sCutEdgeParam.bRemoveCutEdge)
		{
			GetCutEdgeRegion(hoImage, hoImage, hoCutEdgeRegion);
		}
		
		if (m_CfgData.bIsCheckBlack)
		{
			if (m_nProductType == 1)
			{
				Intensity(m_hoAutoExtReg, hoImage, &htMean, &htDev);
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynBlack, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &m_hoDarkErr);
				}
			}
			else
			{
				if (!m_CfgData.bMultiThread)
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						HObject hoTempDarkErr;
						GenEmptyObj(&hoTempDarkErr);

						CCheck::CheckDarkDefect(vecsCheckImage[i].hoCheckImage, hoMeanHigh, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion,
							vecsCheckImage[i].dGrayMean, vecsCheckImage[i].dDev, hvLeftEdgeMean, hvRightEdgeMean, Cfgdata.dToleranceBlack, Cfgdata.dDynBlack, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sClientName, m_sStiffFilamentParam, m_sImageProc,hoTempDarkErr);
						Union2(hoLeftDarkErr, hoTempDarkErr, &hoLeftDarkErr);

					}
				}
				else
				{
					s_ImageProc sImageProc;
					s_StiffFilamentParam sStiffFilamentParam;
					CString strClientName;
					sImageProc = m_sImageProc;
					sStiffFilamentParam = m_sStiffFilamentParam;
					strClientName = m_sClientName;
					HTuple hvClientName, hvStiffFilamentParam, hvImageProc;
					ConvertStiffFilamentParam2Dict(sStiffFilamentParam, hvStiffFilamentParam);
					ConvertImageProParam2Dict(sImageProc, hvImageProc);
					hvClientName = HTuple(strClientName);
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckDarkDefect), 18, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputIconicParamObject(1, hoMeanHigh);
						hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
						hcppthread_handle->SetInputCtrlParamTuple(5, vecsCheckImage[i].dGrayMean);
						hcppthread_handle->SetInputCtrlParamTuple(6, vecsCheckImage[i].dDev);
						hcppthread_handle->SetInputCtrlParamTuple(7, hvLeftEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(8, hvRightEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(9, Cfgdata.dToleranceBlack);
						hcppthread_handle->SetInputCtrlParamTuple(10, Cfgdata.dDynBlack);
						hcppthread_handle->SetInputCtrlParamTuple(11, dMergeDis);
						hcppthread_handle->SetInputCtrlParamTuple(12, bUseMaskSize);
						hcppthread_handle->SetInputCtrlParamTuple(13, Cfgdata.bSecondThreshold);
						hcppthread_handle->SetInputCtrlParamTuple(14, Cfgdata.nSingleThreadNum);
						hcppthread_handle->SetInputCtrlParamTuple(15, hvClientName);
						hcppthread_handle->SetInputCtrlParamTuple(16, hvStiffFilamentParam);
						hcppthread_handle->SetInputCtrlParamTuple(17, hvImageProc);

						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapDarkErrCheckRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}
			}
		}
		if (m_CfgData.bIsCheckWhite)
		{
			if (m_nProductType == 1)
			{
				Intensity(m_hoAutoExtReg, hoImage, &htMean, &htDev);
				Threshold(hoImage, &hoThreshReg, MIN(htMean[0].D() + Cfgdata.dToleranceWhite*htDev[0].D(), 255),255);
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "light");
					Union2(hoThreshReg, hoDynThreshReg, &m_hoLightErr);
				}
			}
			else
			{
				HTuple   hTimeStart;
				if (!m_CfgData.bMultiThread)
				{
					CountSeconds(&hTimeStart);
					CString strImage;
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						HObject hoTempLightErr;
						GenEmptyObj(&hoTempLightErr);
						CCheck::CheckLightDefect(vecsCheckImage[i].hoCheckImage, hoMeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
							hoBlockRegion, hvRow1, hvCol1, vecsCheckImage[i].dGrayMean, vecsCheckImage[i].dDev, hvLeftEdgeMean, hvRightEdgeMean,
							Cfgdata.dToleranceWhite, Cfgdata.dDynWhite, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sImageProc,hoTempLightErr);
						Union2(hoLeftLightErr, hoTempLightErr, &hoLeftLightErr);
						/*strImage.Format("D://vecsCheckImage[%d].hobj", i);
						WriteObject(vecsCheckImage[i].hoCheckImage, HTuple(strImage));
						strImage.Format("D://hoLeftLightErr[%d].hobj", i);
						WriteObject(hoLeftLightErr, HTuple(strImage));*/
					}
				}
				else
				{
					HTuple hvImageProc;
					ConvertImageProParam2Dict(m_sImageProc, hvImageProc);
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckLightDefect), 18, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
						hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
						hcppthread_handle->SetInputCtrlParamTuple(5, hvRow1);
						hcppthread_handle->SetInputCtrlParamTuple(6, hvCol1);
						hcppthread_handle->SetInputCtrlParamTuple(7, vecsCheckImage[i].dGrayMean);
						hcppthread_handle->SetInputCtrlParamTuple(8, vecsCheckImage[i].dDev);
						hcppthread_handle->SetInputCtrlParamTuple(9, hvLeftEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(10, hvRightEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(11, Cfgdata.dToleranceWhite);
						hcppthread_handle->SetInputCtrlParamTuple(12, Cfgdata.dDynWhite);
						hcppthread_handle->SetInputCtrlParamTuple(13, dMergeDis);
						hcppthread_handle->SetInputCtrlParamTuple(14, bUseMaskSize);
						hcppthread_handle->SetInputCtrlParamTuple(15, Cfgdata.bSecondThreshold);
						hcppthread_handle->SetInputCtrlParamTuple(16, Cfgdata.nSingleThreadNum);
						hcppthread_handle->SetInputCtrlParamTuple(17, hvImageProc);

						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapLightErrCheckRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}

			}
		}
		//ZhangD 27/5/2023
		HObject hoLight, hoDark;
		GenEmptyObj(&hoLight);
		GenEmptyObj(&hoDark);
		if(m_CfgData.bMultiThread)
		{
			MutiLocalCheckEnd(hoLight, hoDark);
			CountTime(hvTimeStart, hvTimeEnd, "?????????????");
		}
		Union2(m_hoLightErr, hoLight, &m_hoLightErr);
		Union2(m_hoDarkErr, hoDark, &m_hoDarkErr);
	
		CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????????");

		if (m_CfgData.bMultiThread)
		{
			HDevThread::ParJoin(hvThreadAll);
			for (int i = 0; i < mapLightErrCheckRegion.size(); i++)
			{
				Union2(m_hoLightErr, mapLightErrCheckRegion[i], &m_hoLightErr);
			}
			for (int i = 0; i < mapDarkErrCheckRegion.size(); i++)
			{
				Union2(m_hoDarkErr, mapDarkErrCheckRegion[i], &m_hoDarkErr);
			}
		}
		else
		{
			if (m_nProductType == 2)
			{
				Union2(m_hoLightErr, hoLeftLightErr, &m_hoLightErr);
				Union2(m_hoDarkErr, hoLeftDarkErr, &m_hoDarkErr);
			}
			
		}
		Union2(m_hoLightErr, m_hoDarkErr, &hoAllErrRegion);
		Union1(hoAllErrRegion, &hoAllErrRegion);
		//  [4/16/2023 zhaoliang]????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ???????????
		Difference(hoAllErrRegion, m_hoLowCotrastLine, &hoAllErrRegion);
		//  [4/1/2026 iforw] ??????ÔøΩÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
		WriteObject(hoAllErrRegion, "D://hoAllErrRegion1.hobj");
		Difference(hoAllErrRegion, hoCutEdgeRegion, &hoAllErrRegion);
		WriteObject(hoCutEdgeRegion, "D:/hoCutEdgeRegion.hobj");
		WriteObject(hoAllErrRegion, "D://hoAllErrRegion.hobj");
		
		HObject  hoClosingRegion;
		GenEmptyObj(&hoClosingRegion);
		if (1/*m_sClientName != "???????"*/)
			ClosingCircle(hoAllErrRegion, &hoClosingRegion, dMergeDis);
		else
			hoClosingRegion = hoAllErrRegion;
		
		//  [5/5/2023 zl]????ÔøΩÔøΩ?????????? ????ÔøΩÔøΩ???????????
		//HObject hoBigErr;
		Connection(hoClosingRegion, &hoClosingRegion);
		//SelectShape(hoClosingRegion, &hoBigErr, HTuple("width").Append("height"), "or", HTuple(20).Append(20), HTuple(9999999999).Append(9999999));
		if (m_sClientName != "???????"&& !m_bStationHole && m_sClientName != "???????"&&m_sClientName != "?????")
			OpeningRectangle1(hoClosingRegion, &hoClosingRegion, 1, 1.5);
		if (m_sClientName == "???????")
		{
			if (!m_bStationHole)
			{
				OpeningRectangle1(hoClosingRegion, &hoClosingRegion, 1, 1.5);
			}
			Union2(hoClosingRegion, hoLight, &hoClosingRegion);
			Union2(hoClosingRegion, hoDark, &hoClosingRegion);
			Union1(hoClosingRegion, &hoClosingRegion);
			//Connection(hoClosingRegion, &hoClosingRegion);
		}
		
		Connection(hoClosingRegion, &hoClosingRegion);
		Intersection(hoClosingRegion, hoAllErrRegion, &hoAllErrRegion);
		SelectShape(hoAllErrRegion, &hoAllErrRegion, "area", "and", 1, 9999999999);

		CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????????");
		//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
		//WriteObject(hoAllErrRegion, "D://hoAllErrRegion.hobj");

		GenEmptyObj(&m_hoFinalErr);
		//  [4/16/2023 zhaoliang]????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
		HTuple hvNumLine;
		CountObj(m_hoLowCotrastLine, &hvNumLine);
		for (int j = 0; j < hvNumLine; j++)
		{
			SelectObj(m_hoLowCotrastLine, &hoErrSelReg, j + 1);
			GetErrResult(0, LB_ET_FOLD, hoErrSelReg, sCheckResult, 0,TRUE);
		}
		//  [11/13/2022 zhaoliang]
		if (m_CfgData.bIsComPressCheck)
		{
			ZoomRegion(m_hoLightErr, &m_hoLightErr, int(1 / m_CfgData.dComPressRatio), int(1 / m_CfgData.dComPressRatio));
			ZoomRegion(m_hoDarkErr, &m_hoDarkErr, int(1 / m_CfgData.dComPressRatio), int(1 / m_CfgData.dComPressRatio));
		}

		//  [11/5/2023 zhaoliang]????????????????
		if (m_sStrgChromatismParam.bCheckStrgChromatism)
		{
			HObject hoDiff, hoStrgRegDark, hoStrgRegLight, hoReduceImg, hoDilaD, hoDilaL;
			GenEmptyObj(&hoDiff);
			GenEmptyObj(&hoStrgRegDark);
			GenEmptyObj(&hoStrgRegLight);
			GenEmptyObj(&hoDilaD);
			GenEmptyObj(&hoDilaL);
			if (m_CfgData.bIsComPressCheck)
				ZoomRegion(m_hoAutoExtReg, &hoCheckRegion, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
			else
				hoCheckRegion = m_hoAutoExtReg;
			DilationCircle(m_hoDarkErr, &hoDilaD, 5.5);
			DilationCircle(m_hoLightErr, &hoDilaL, 5.5);
			Difference(hoCheckRegion, hoDilaD, &hoDiff);
			Difference(hoDiff, hoDilaL, &hoDiff);
			HTuple hvIsSubSet=0;
			HObject hoImg;
			/*for (int i = 0; i < vecsCheckImage.size(); i++)
			{
				if (m_CfgData.bIsComPressCheck)
				{
					ZoomImageFactor(vecsCheckImage[i].hoCheckImage, &hoImg, 1/m_CfgData.dComPressRatio, 1/m_CfgData.dComPressRatio, "constant");
				}
				TestSubsetRegion(hoDiff, hoImg, &hvIsSubSet);
				if (hvIsSubSet==1)
				{
					ReduceDomain(hoImg, hoDiff, &hoReduceImg);
					break;
				}
				
			}*/
			if (hvIsSubSet == 0)
			{
				ReduceDomain(m_hWorkStationImage, hoDiff, &hoReduceImg);
			}
			
			if (m_sStrgChromatismParam.nThreadNum>1)
			{
				HTuple hvStrgChromatismParam, htW, htH;
				HObject hoImage, hoReduceImage, hoSegReg, hoSelReg;
				ConvertStrgChromatismaram2Dict(m_sStrgChromatismParam, hvStrgChromatismParam);

				RegionFeatures(hoDiff, "width", &htW);
				RegionFeatures(hoDiff, "height", &htH);
				PartitionRectangle(hoCheckRegion, &hoSegReg, htW / m_sLowCotrastLineParam.nThreadNum, htH);
				hoImage = m_hWorkStationImage;
				for (int i = 0; i < m_sLowCotrastLineParam.nThreadNum; i++)
				{
					SelectObj(hoSegReg, &hoSelReg, i + 1);
					ReduceDomain(hoImage, hoSelReg, &hoReduceImage);
					hcppthread_handle = new HDevThread(hcppthread_context,
						(void*)(MultiCheckStrgChroma), 2, 2);
					hcppthread_handle->SetInputIconicParamObject(0, hoReduceImage);
					hcppthread_handle->SetInputCtrlParamTuple(1, hvStrgChromatismParam);


					hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapStrgRegionDark[i]);
					hcppthread_handle->BindOutputIconicParamObject(1, 0, &mapStrgRegionLight[i]);
					hcppthread_handle->ParStart(&hvTread);
					hvThreadAll.Append(hvTread);
				}

				HDevThread::ParJoin(hvThreadAll);
				for (int i = 0; i < mapStrgRegionDark.size(); i++)
				{
					Union2(hoStrgRegDark, mapStrgRegionDark[i], &hoStrgRegDark);
				}
				Connection(hoStrgRegDark, &hoStrgRegDark);
				for (int i = 0; i < mapStrgRegionLight.size(); i++)
				{
					Union2(hoStrgRegLight, mapStrgRegionLight[i], &hoStrgRegLight);
				}
				Connection(hoStrgRegLight, &hoStrgRegLight);
			}
			else
			{
				CheckStrgChromatism(hoReduceImg, hoStrgRegDark, hoStrgRegLight,m_sStrgChromatismParam);
				
			}
			if (0)
			{
				if (m_CfgData.bIsComPressCheck)
				{
					ZoomRegion(hoStrgRegDark, &hoStrgRegDark, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio);
					ZoomRegion(hoStrgRegLight, &hoStrgRegLight, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio);
				}
				ConcatObj(hoAllErrRegion, hoStrgRegDark, &hoAllErrRegion);
				ConcatObj(hoAllErrRegion, hoStrgRegLight, &hoAllErrRegion);
			}
			
			HTuple hvNumStrgReg;
			HTuple   hvArea, hvRow, hvCol, hvSortIndex;
			//  [11/5/2023 zhaoliang]??????ÔøΩÔøΩ????
			CountObj(hoStrgRegDark, &hvNumStrgReg);
			AreaCenter(hoStrgRegDark, &hvArea, &hvRow, &hvCol);
			TupleSortIndex(hvArea, &hvSortIndex);
			TupleInverse(hvSortIndex, &hvSortIndex);
			for (int j = 0; j < MIN(hvNumStrgReg, m_sStrgChromatismParam.nMaxNumDark); j++)
			{
				SelectObj(hoStrgRegDark, &hoErrSelReg, hvSortIndex[j].I() + 1);
				//GetErrResult(0, LB_ET_BLACK, hoErrSelReg, sCheckResult, 0, TRUE);
				ErrorClass(m_hWorkStationImage, hoImage, hoErrSelReg, 0, 100, 1, sCheckResult);
			}
			//  [11/6/2023 zhaoliang]
			CountObj(hoStrgRegLight, &hvNumStrgReg);
			AreaCenter(hoStrgRegLight, &hvArea, &hvRow, &hvCol);
			TupleSortIndex(hvArea, &hvSortIndex);
			TupleInverse(hvSortIndex, &hvSortIndex);
			for (int j = 0; j < MIN(hvNumStrgReg, m_sStrgChromatismParam.nMaxNumLight); j++)
			{
				SelectObj(hoStrgRegLight, &hoErrSelReg, hvSortIndex[j].I() + 1);
				//GetErrResult(0, LB_ET_WHITE, hoErrSelReg, sCheckResult, 0, TRUE);
				ErrorClass(m_hWorkStationImage, hoImage, hoErrSelReg, 0, 100, 1, sCheckResult);
			}
		}

		HTuple  hvNum;
		CountObj(hoAllErrRegion, &hvNum);
		m_hvErrNum = hvNum;
		if (AlGDEBUG)
		{
			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;
			CString strTime;
			strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}
	
		if (hvNum > 0)
		{
			CountSeconds(&hTimeStart1);
			GenEmptyObj(&m_hoProcessedImg);

			int nErrorNum = MIN(hvNum[0].I(), Cfgdata.nMaxErrNum);
			CString str;
			str.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????(????%d)???",nErrorNum);
			CountTime(hvTimeStart, hvTimeEnd, str);
			//  [11/2/2022 zhaoliang]
			if (Cfgdata.nMaxErrNum == 100)//????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????????????????
			{
				Cfgdata.nMaxErrNum = hvNum[0].I();
			}

			int nErrorSortType = 1;//1????????????? 2???????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ??????????
		
			if (nErrorSortType == 1)
			{
				HTuple   hvArea, hvRow, hvCol, hvSortIndex;
				AreaCenter(hoAllErrRegion, &hvArea, &hvRow, &hvCol);
				TupleSortIndex(hvArea, &hvSortIndex);
				TupleInverse(hvSortIndex, &hvSortIndex);
				LITHIUM_ERROR_TYPE enumErrType;
				//  [1/6/2024 zhaoliang]??????????????????????
				if(m_CfgData.nMergeRegionDev==0&&m_CfgData.nClassfiyMethod==2&&(!(m_bStationHole && m_nProductType == 2&& m_sClientName != "?????")))
				{
					str.Format("????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
					if (m_CfgData.bIsComPressCheck)
					{
						ZoomRegion(hoAllErrRegion, &hoAllErrRegion, int(1 / m_CfgData.dComPressRatio), int(1 / m_CfgData.dComPressRatio));
					}
					str.Format("??????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);

					str.Format("??????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
					GenAllClassifyImage(hoAllErrRegion,hvSortIndex,nErrorNum);
					str.Format("???????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);


					str.Format("???????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
					vector<LITHIUM_ERROR_TYPE> vecErrorClass;
					GetAllClassify(vecErrorClass);
					str.Format("????????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);

					
					for(int i=0;i<vecErrorClass.size();i++)
					{
						str.Format("     ????%d????????????", i + 1);
						CountTime(hvTimeStart, hvTimeEnd, str);
						GetErrResult(i,vecErrorClass[i],hoAllErrRegion.SelectObj(hvSortIndex[i].I() + 1),sCheckResult, m_CfgData.bIsComPressCheck);
						str.Format("     ????%d?????????????", i + 1);
						CountTime(hvTimeStart, hvTimeEnd, str);
					}
				}
				else
				{
					for (int i = 0; i < nErrorNum; i++)
					{
						if (i == 9)
						{
							int mm = 0;
						}
						HTuple htW, htH, htRow1, htCol1, htRow2, htCol2,hvIsSubSet,hv_Mean;
						SelectObj(hoAllErrRegion, &hoErrSelReg, hvSortIndex[i].I() + 1);

						//  [6/21/2023 zhaoliang]?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
						if (m_CfgData.nClassfiyMethod == 0)
						{
							for (int ii = 0; ii < m_vecsOriImage.size(); ii++)
							{
								TestSubsetRegion(hoErrSelReg, m_vecsOriImage[ii].hoCheckImage, &hvIsSubSet);
								if (hvIsSubSet == 1)
								{
									hv_Mean = m_vecsOriImage[ii].dGrayMean;
									break;
								}
							}
						}
						else
						{
							hv_Mean = 0;
						}
						str.Format("     ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??%d?????",i+1);
						CountTime(hvTimeStart, hvTimeEnd, str);
						ErrorClass(m_hWorkStationImage, hoImage, hoErrSelReg, hv_Mean, 1, 1, sCheckResult);
						CountTime(hvTimeStart, hvTimeEnd, str);
						str.Format("     ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??%d???????",i+1);
					}
				}
			}
			else if (nErrorSortType == 2)
			{
				HObject  ho_Image, ho_Object, ho_SelectedRegions;
				HObject  ho_RegionDilation, ho_RegionDifference, ho_CheckReg;
				HObject  ho_ObjectSelected, hoAllErrSelReg;
				// Local control variables
				HTuple  hv_MeanDiff, hv_Deviation, hv_Mean, hv_Deviation1, hv_DiffSub, hv_DiffSubIndex;
				HTuple  hv_Abs, hv_Indices,hv_Indices1, hv_Inverted, hv_Number, hv_Index;

				DilationCircle(hoLightErrRegion, &ho_RegionDilation, 3.5);
				Difference(ho_RegionDilation, hoLightErrRegion, &ho_RegionDifference);
				Intensity(ho_RegionDifference, hoImage, &hv_MeanDiff, &hv_Deviation);
				Intensity(hoLightErrRegion, hoImage, &hv_Mean, &hv_Deviation1);
				TupleAbs(hv_Mean - hv_MeanDiff, &hv_Abs);
				TupleSortIndex(hv_Abs, &hv_Indices1);
				TupleInverse(hv_Indices1, &hv_Inverted);
			
				GenEmptyObj(&hoAllErrSelReg);
				//  [11/8/2022 zhaoliang]????????ÔøΩÔøΩ??????
				TupleSub(hv_Abs, 5, &hv_DiffSub);
				TupleSgn(hv_DiffSub, &hv_DiffSubIndex);
				TupleFind(hv_DiffSubIndex, 1, &hv_Indices);

				if (0 != (int(hv_Indices != -1)))
				{
					SelectObj(hoAllErrRegion, &hoAllErrSelReg, hv_Indices + 1);
				}
				CountObj(hoAllErrSelReg, &hvNum);

				HTuple   hvArea, hvRow, hvCol, hvSortIndex;
				AreaCenter(hoAllErrSelReg, &hvArea, &hvRow, &hvCol);
				TupleSortIndex(hvArea, &hvSortIndex);

				for (hv_Index = 0; hv_Index < MIN(hvNum[0].I(), Cfgdata.nMaxErrNum); hv_Index += 1)
				{
					SelectObj(hoAllErrSelReg, &hoErrSelReg, HTuple(hvSortIndex[hv_Index]) + 1);
					ErrorClass(m_hWorkStationImage, hoImage, hoErrSelReg, 0, 1, 1, sCheckResult);
				}
			}
			str.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????(????%d)????",nErrorNum);
			CountTime(hvTimeStart, hvTimeEnd, str);
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
//  [1/6/2024 zhaoliang]???????????????????
BOOL CCheck::GenAllClassifyImage(HObject hoAllErrRegion,HTuple hvSortIndex,HTuple hvNum)
{
	try
	{
		CString str;
		HTuple hvTimeStart,hvTimeEnd,htImageH,htImageW;
		HTuple hvRow1, hvRow2, hvCol1, hvCol2;//hoImage???????????
		HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;//ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????????
		HObject hoErrorRegion,hoClassifyImage,hoCropReg,hoMoveRegion;
		GenEmptyObj(&m_hoAllClassImage);
		GetImageSize(m_hWorkStationImage, &htImageW, &htImageH);
		GenEmptyObj(&m_hoProcessedImg);

		for (int i = 0; i < hvNum; i++)
		{
			SelectObj(hoAllErrRegion, &hoErrorRegion, hvSortIndex[i].I() + 1);

			str.Format("       ????????????");
			CountTime(hvTimeStart, hvTimeEnd, str);

			
			RegionFeatures(hoErrorRegion, "width", &htW);
			RegionFeatures(hoErrorRegion, "height", &htH);
			SmallestRectangle1(hoErrorRegion, &htRow1, &htCol1, &htRow2, &htCol2);

			int nEnLargeX, nEnLargeY;
			nEnLargeX = nEnLargeY = 0;
			if (htW >= m_nZoomWidth && htH < m_nZoomHeight)
			{
				nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
				GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), htCol1, MIN(htRow2 + nEnLargeY, htImageH), htCol2);
			}
			else if (htW < m_nZoomWidth&&htH >= m_nZoomHeight)
			{
				nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
				GenRectangle1(&hoCropReg, htRow1, MAX(htCol1 - nEnLargeX, 0), htRow2, MIN(htCol2 + nEnLargeX, htImageW));
			}
			else if (htW < m_nZoomWidth&&htH < m_nZoomHeight)
			{
				nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
				nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
				GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), MAX(htCol1 - nEnLargeX, 0),
					MIN(htRow2 + nEnLargeY, htImageH), MIN(htCol2 + nEnLargeX, htImageW));
			}
			else
			{
				ShapeTrans(hoErrorRegion, &hoCropReg, "rectangle1");
			}
			str.Format("       ??????????????");
			CountTime(hvTimeStart, hvTimeEnd, str);

			str.Format("       ?????????????");
			CountTime(hvTimeStart, hvTimeEnd, str);
			ReduceDomain(m_hWorkStationImage, hoCropReg, &hoClassifyImage);
			CropDomain(hoClassifyImage, &hoClassifyImage);
			str.Format("       ???????????????");
			CountTime(hvTimeStart, hvTimeEnd, str);


			//  [11/29/2023 zhaoliang]????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
			HObject hoMoveRegion;
			SmallestRectangle1(hoCropReg, &htRow1, &htCol1, &htRow2, &htCol2);
			MoveRegion(hoErrorRegion, &hoMoveRegion, -htRow1, -htCol1);

			//  [11/29/2023 zhaoliang]??????????????? ???????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????
			if (m_sImageProc.bBackPro)
			{
				str.Format("       ????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????");
				CountTime(hvTimeStart, hvTimeEnd, str);
				GenMainErrImage(hoClassifyImage, hoMoveRegion, hoClassifyImage, m_sImageProc.nBackProtype);
				str.Format("       ????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????");
				CountTime(hvTimeStart, hvTimeEnd, str);
			}

			str.Format("       ?????????");
			CountTime(hvTimeStart, hvTimeEnd, str);
			PreProcessData(hoClassifyImage, &m_hoProcessedImg, m_htDLClassifierHandle);
			str.Format("       ???????????");
			CountTime(hvTimeStart, hvTimeEnd, str);

			//WriteObject(m_hoProcessedImg,"D://m_hoProcessedImg.hobj");
			ConcatObj(m_hoAllClassImage,m_hoProcessedImg,&m_hoAllClassImage);
		}
	}
	catch(HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GenAllClassifyImage():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return TRUE;
	}
	return FALSE;
}
//  [1/6/2024 zhaoliang]??????ÔøΩÔøΩ??????????
BOOL CCheck::GetAllClassify(vector<LITHIUM_ERROR_TYPE> &vecErrorClass)
{
	try
	{
		CString str;
		HTuple hvTimeStart,hvTimeEnd;
		str.Format("       ApplyDlClassifier???");
		CountTime(hvTimeStart, hvTimeEnd, str);
		ApplyDlClassifier(m_hoAllClassImage, m_htDLClassifierHandle, &m_htAllDLClassifierResultHandle);
		str.Format("       ApplyDlClassifier????");
		CountTime(hvTimeStart, hvTimeEnd, str);

		str.Format("       ????????????");
		CountTime(hvTimeStart, hvTimeEnd, str);
		GetDlClassifierResult(m_htAllDLClassifierResultHandle, "all", "predicted_classes", &m_htPredictedClass);
		str.Format("       ?????????????");
		CountTime(hvTimeStart, hvTimeEnd, str);

		HTuple hvNum;
		TupleLength(m_htPredictedClass,&hvNum);

		
		for(int i=0;i<hvNum[0].L();i++)
		{
			LITHIUM_ERROR_TYPE enumErrType;
			str.Format("       ?????????%d???",i+1);
			CountTime(hvTimeStart, hvTimeEnd, str);
			
			if (m_nProductType == 1)
			{
				ConvertDLToReal(m_htPredictedClass.S().Text(), enumErrType);
			}
			else
			{
				if (m_bIsLabelFileExist && m_vecErrorType.size() != 0)
				{
					string s_LeiBie = "";
					s_LeiBie = m_htPredictedClass.S();
					GetErrType(s_LeiBie, enumErrType);

					if (enumErrType == LB_ET_NORMAL)
					{
						return  0;
					}
					if (enumErrType == -1)
					{
						m_FileOperate.WriteAlgExceptionLog("?????", "?????", "?????", m_strLogPath);
					}
				}
			}
			str.Format("       ?????????%d????",i+1);
			CountTime(hvTimeStart, hvTimeEnd, str);
			vecErrorClass.push_back(enumErrType);
		}
	}
	catch(HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GetAllClassify():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return TRUE;
	}
	return FALSE;
}
//????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????????
s_Status CCheck::GrayCheck(HObject ho_Image, HObject hoImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	try
	{
		s_Status sStatus;
		m_sStatus = sStatus;
		BOOL   bUseMaskSize = TRUE;
		if (!m_CfgData.bIsCheckWhite && !m_CfgData.bIsCheckBlack)
		{
			return m_sStatus;
		}
		HObject hoDomain, hoImageLight, hoMeanLow, hoMeanHigh, hoDynThreshReg, hoThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HObject hoErrSelReg, hoMeanImage;
		HTuple htMean, htDev, htNum;
		string strClass;//????????????????
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);
		GenEmptyObj(&hoMeanImage);
		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;
		HTuple hTimeStart1, hTimeCount1;
		CountSeconds(&hTimeStart1);
		if (m_CfgData.nCheckMode == 3)
		{
			MeanImage(hoImage, &hoMeanImage, 40, 40);
			SubImage(hoImage, hoMeanImage, &hoImage, 4, 100);
		}
		vector<s_CheckImage>  vecsCheckImage; //?????????????
		vecsCheckImage.clear();
		map<int, HObject>   mapLightErrCheckRegion;
		map<int, HObject>   mapDarkErrCheckRegion;
		mapLightErrCheckRegion.clear();
		mapDarkErrCheckRegion.clear();

		if (m_CfgData.bMultiThread)
		{
			if (!m_bLeftRegionIsEmpty)
			{
				GenCheckImage(ho_Image, m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, hoLeftEdgeReducedImage, 1, vecsCheckImage);
			}
			if (!m_bRightRegionIsEmpty)
			{
				GenCheckImage(ho_Image, m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, hoRightEdgeReducedImage, 1, vecsCheckImage);
			}
		}
		else
		{
			if (!m_bLeftRegionIsEmpty)
			{
				Intensity(hoLeftEdgeReducedImage, hoLeftEdgeReducedImage, &hvLeftEdgeMean, &hvLeftEdgeDev);
			}
			if (!m_bRightRegionIsEmpty)
			{
				Intensity(hoRightEdgeReducedImage, hoRightEdgeReducedImage, &hvRightEdgeMean, &hvRightEdgeDev);
			}
		}

		BOOL bIsDynBlack, bIsDynWhite;
		bIsDynBlack = bIsDynWhite = FALSE;
		if (Cfgdata.dDynBlack < 255 && Cfgdata.dDynBlack>0)
		{
			bIsDynBlack = TRUE;
		}
		if (Cfgdata.dDynWhite < 255 && Cfgdata.dDynWhite>0)
		{
			bIsDynWhite = TRUE;
		}
		if (bIsDynWhite || bIsDynBlack)
		{
			//MeanImage(hoImage, &hoMeanHigh, 41, 41);
		}
		HTuple /*htCol1,htCol2,htRow1,htRow2,htLength,*/htStructFactor;
		HObject   hoLeftRegion, hoRightRegion, hoCheckRegion, hoBlockRegion;
		GenEmptyObj(&hoLeftRegion);
		GenEmptyObj(&hoRightRegion);
		GenEmptyObj(&hoCheckRegion);
		GenEmptyObj(&hoBlockRegion);
		HObject  hoLightErrRegion, hoDarkErrRegion;
		GenEmptyObj(&hoLightErrRegion);
		GenEmptyObj(&hoDarkErrRegion);
		HObject  hoTempErr;
		GenEmptyObj(&hoTempErr);
		if (Cfgdata.nMergeRegionDev != 0 && !m_bLeftRegionIsEmpty && !m_bRightRegionIsEmpty)
		{
			HTuple  hvTop, hvLeft, hvBottom, hvRight;
			GetDomain(hoImage, &hoCheckRegion);
			SmallestRectangle1(hoCheckRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
			GenRectangle1(&hoBlockRegion, hvTop, m_nImageWidthPixel - 5, hvBottom, m_nImageWidthPixel + 5);
			HTuple   hvBlockMean, hvBlockDev;
			Intensity(hoBlockRegion, hoImage, &hvBlockMean, &hvBlockDev);
			if (hvBlockDev[0].D() < Cfgdata.nMergeRegionDev)
			{
				GenEmptyObj(&hoBlockRegion);
			}
			else
			{
				bUseMaskSize = FALSE;
			}
		}
		double  dMergeDis;
		if (Cfgdata.bIsComPressCheck)
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio;
		}
		else
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution;
		}
		if (dMergeDis < 1.5)
		{
			dMergeDis = 1.5;
		}
		HObject  hoErrRegion;
		GenEmptyObj(&hoErrRegion);
		HObject   hoLeftLightErr, hoRightLightErr, hoLeftDarkErr, hoRightDarkErr;
		GenEmptyObj(&hoLeftLightErr);
		GenEmptyObj(&hoRightLightErr);
		GenEmptyObj(&hoLeftDarkErr);
		GenEmptyObj(&hoRightDarkErr);
		HDevThread*         hcppthread_handle;
		HDevThreadContext   hcppthread_context; // <-signals begin of procedure
		HTuple hvTread;
		HTuple hvThreadAll = HTuple();
		if (m_CfgData.bIsCheckBlack)
		{
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynBlack, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				if (!m_CfgData.bMultiThread)
				{
					if (!m_bLeftRegionIsEmpty)
					{
						CCheck::CheckDarkDefect(hoLeftEdgeReducedImage, hoMeanHigh, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion,
							hvLeftEdgeMean, htDev, hvLeftEdgeMean, hvRightEdgeMean, Cfgdata.dToleranceBlack, Cfgdata.dDynBlack, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sClientName, m_sStiffFilamentParam,m_sImageProc,hoLeftDarkErr);
					}
					if (!m_bRightRegionIsEmpty)
					{
						CCheck::CheckDarkDefect(hoRightEdgeReducedImage, hoMeanHigh, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion,
							hvRightEdgeMean, htDev, hvLeftEdgeMean, hvRightEdgeMean, Cfgdata.dToleranceBlack, Cfgdata.dDynBlack, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sClientName, m_sStiffFilamentParam, m_sImageProc,hoRightDarkErr);
					}
				}
				else
				{
					s_ImageProc sImageProc;
					s_StiffFilamentParam sStiffFilamentParam;
					CString strClientName;
					sImageProc = m_sImageProc;
					sStiffFilamentParam = m_sStiffFilamentParam;
					strClientName = m_sClientName;
					HTuple hvClientName, hvStiffFilamentParam, hvImageProc;
					ConvertStiffFilamentParam2Dict(sStiffFilamentParam, hvStiffFilamentParam);
					ConvertImageProParam2Dict(sImageProc, hvImageProc);
					hvClientName = HTuple(strClientName);
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckDarkDefect), 18, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputIconicParamObject(1, hoMeanHigh);
						hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
						hcppthread_handle->SetInputCtrlParamTuple(5, vecsCheckImage[i].dGrayMean);
						hcppthread_handle->SetInputCtrlParamTuple(6, vecsCheckImage[i].dDev);
						hcppthread_handle->SetInputCtrlParamTuple(7, hvLeftEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(8, hvRightEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(9, Cfgdata.dToleranceBlack);
						hcppthread_handle->SetInputCtrlParamTuple(10, Cfgdata.dDynBlack);
						hcppthread_handle->SetInputCtrlParamTuple(11, dMergeDis);
						hcppthread_handle->SetInputCtrlParamTuple(12, bUseMaskSize);
						hcppthread_handle->SetInputCtrlParamTuple(13, Cfgdata.bSecondThreshold);
						hcppthread_handle->SetInputCtrlParamTuple(14, Cfgdata.nSingleThreadNum);
						hcppthread_handle->SetInputCtrlParamTuple(15, hvClientName);
						hcppthread_handle->SetInputCtrlParamTuple(16, hvStiffFilamentParam);
						hcppthread_handle->SetInputCtrlParamTuple(17, hvImageProc);

						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapDarkErrCheckRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}
			}
		}
		if (m_CfgData.bIsCheckWhite)
		{
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() + Cfgdata.dToleranceWhite*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				HTuple   hTimeStart;
				if (!m_CfgData.bMultiThread)
				{
					CountSeconds(&hTimeStart);
					//Threshold(hoLeftEdgeReducedImage, &hoLeftLightErr, hvLeftEdgeMean+ Cfgdata.dToleranceWhite,255);
					if (!m_bLeftRegionIsEmpty)
					{
						CCheck::CheckLightDefect(hoLeftEdgeReducedImage, hoMeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
							hoBlockRegion, hvRow1, hvCol1, hvLeftEdgeMean, htDev, hvLeftEdgeMean, hvRightEdgeMean,
							Cfgdata.dToleranceWhite, Cfgdata.dDynWhite, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum,m_sImageProc,hoLeftLightErr);
						if (AlGDEBUG)
						{
							CountSeconds(&hTimeCount1);
							hTimeCount1 -= hTimeStart;
							CString strTime;
							strTime.Format("??????????%.2fms", hTimeCount1[0].D() * 1000);
							m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
						}
					}
					CountSeconds(&hTimeStart);
					if (!m_bRightRegionIsEmpty)
					{
						CCheck::CheckLightDefect(hoRightEdgeReducedImage, hoMeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
							hoBlockRegion, hvRow1, hvCol1, hvRightEdgeMean, htDev, hvLeftEdgeMean, hvRightEdgeMean,
							Cfgdata.dToleranceWhite, Cfgdata.dDynWhite, dMergeDis,
							bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sImageProc, hoRightLightErr);
						if (AlGDEBUG)
						{
							CountSeconds(&hTimeCount1);
							hTimeCount1 -= hTimeStart;
							CString strTime;
							strTime.Format("??????????%.2fms", hTimeCount1[0].D() * 1000);
							m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
						}
					}	
				}
				else
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckLightDefect), 17, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
						hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
						hcppthread_handle->SetInputCtrlParamTuple(5, hvRow1);
						hcppthread_handle->SetInputCtrlParamTuple(6, hvCol1);
						hcppthread_handle->SetInputCtrlParamTuple(7, vecsCheckImage[i].dGrayMean);
						hcppthread_handle->SetInputCtrlParamTuple(8, vecsCheckImage[i].dDev);
						hcppthread_handle->SetInputCtrlParamTuple(9, hvLeftEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(10, hvRightEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(11, Cfgdata.dToleranceWhite);
						hcppthread_handle->SetInputCtrlParamTuple(12, Cfgdata.dDynWhite);
						hcppthread_handle->SetInputCtrlParamTuple(13, dMergeDis);
						hcppthread_handle->SetInputCtrlParamTuple(14, bUseMaskSize);
						hcppthread_handle->SetInputCtrlParamTuple(15, Cfgdata.bSecondThreshold);
						hcppthread_handle->SetInputCtrlParamTuple(16, Cfgdata.nSingleThreadNum);

						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapDarkErrCheckRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}

			}
		}
		if (m_CfgData.bMultiThread)
		{
			HDevThread::ParJoin(hvThreadAll);
			for (int i = 0; i < mapLightErrCheckRegion.size(); i++)
			{
				Union2(hoLightErrRegion, mapLightErrCheckRegion[i], &hoLightErrRegion);
			}
			for (int i = 0; i < mapDarkErrCheckRegion.size(); i++)
			{
				Union2(hoLightErrRegion, mapDarkErrCheckRegion[i], &hoLightErrRegion);
			}
		}
		else
		{
			Union2(hoLightErrRegion, hoLeftLightErr, &hoLightErrRegion);
			Union2(hoLightErrRegion, hoRightLightErr, &hoLightErrRegion);


			Union2(hoLightErrRegion, hoLeftDarkErr, &hoLightErrRegion);
			Union2(hoLightErrRegion, hoRightDarkErr, &hoLightErrRegion);

			Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
			Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
			Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);

			Union1(hoLightErrRegion, &hoLightErrRegion);
			Union1(hoDarkErrRegion, &hoDarkErrRegion);
			Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
		}
		Union1(hoLightErrRegion, &hoLightErrRegion);
		HObject  hoClosingRegion;
		GenEmptyObj(&hoClosingRegion);
		ClosingCircle(hoLightErrRegion, &hoClosingRegion, dMergeDis);
		Connection(hoClosingRegion, &hoClosingRegion);
		Intersection(hoClosingRegion, hoLightErrRegion, &hoLightErrRegion);
		SelectShape(hoLightErrRegion, &hoLightErrRegion, "area", "and", 1, 9999999999);
		HTuple  hvNum;
		CountObj(hoLightErrRegion, &hvNum);
		if (AlGDEBUG)
		{
			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;
			CString strTime;
			strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}
		if (hvNum > 0)
		{
			CountSeconds(&hTimeStart1);
			GenEmptyObj(&m_hoProcessedImg);

			HTuple   hvArea, hvRow, hvCol, hvSortIndex;
			AreaCenter(hoLightErrRegion, &hvArea, &hvRow, &hvCol);
			TupleSortIndex(hvArea, &hvSortIndex);
			TupleInverse(hvSortIndex, &hvSortIndex);
			//ZoomRegion(hErrRegion1, &hErrRegion1, m_GeneralData.nZoomWidFactor, m_GeneralData.nZoomHeiFactor);
			for (int i = 0; i < MIN(hvNum[0].I(), Cfgdata.nMaxErrNum); i++)
			{
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
				SelectObj(hoLightErrRegion, &hoErrSelReg, i + 1);
				ErrorClass(m_hWorkStationImage, hoImage, hoErrSelReg, 0, 1, 1, sCheckResult);
			}
			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;
			if (AlGDEBUG)
			{
				CString strTime;
				strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????%.2fms", hTimeCount1[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strP = e.ProcName();
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" +strP +"-" +strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
//??????????????
s_Status CCheck::SingleGrayCheck(HObject hoSrcImage, HObject hoImage, HObject hoReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	try
	{
		s_Status sStatus;
		m_sStatus = sStatus;
		BOOL   bUseMaskSize = TRUE;
		if (!m_CfgData.bIsCheckWhite && !m_CfgData.bIsCheckBlack)
		{
			return m_sStatus;
		}
		HObject hoDomain, hoImageLight, hoMeanLow, hoMeanHigh, hoDynThreshReg, hoThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HObject hoErrSelReg, hoMeanImage;
		HTuple htMean, htDev, htNum, hvMean, hvDev;
		string strClass;//????????????????
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);
		GenEmptyObj(&hoMeanImage);
		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;
		HTuple hTimeStart1, hTimeCount1;
		CountSeconds(&hTimeStart1);
		if (m_CfgData.nCheckMode == 3)
		{
			MeanImage(hoImage, &hoMeanImage, 40, 40);
			SubImage(hoImage, hoMeanImage, &hoImage, 4, 100);
		}
		vector<s_CheckImage>  vecsCheckImage; //?????????????
		vecsCheckImage.clear();
		map<int, HObject>   mapLightErrCheckRegion;
		map<int, HObject>   mapDarkErrCheckRegion;
		mapLightErrCheckRegion.clear();
		mapDarkErrCheckRegion.clear();
		if (m_CfgData.bMultiThread)
		{
			GenCheckImage(hoImage, m_CfgData.nFoilGrayMin, m_CfgData.nFoilGrayMax, hoReducedImage, m_CfgData.nSingleThreadNum, vecsCheckImage);
		}
		else
		{
			Intensity(hoReducedImage, hoReducedImage, &hvMean, &hvDev);
		}
		BOOL bIsDynBlack, bIsDynWhite;
		bIsDynBlack = bIsDynWhite = FALSE;
		if (Cfgdata.dDynBlack < 255 && Cfgdata.dDynBlack>0)
		{
			bIsDynBlack = TRUE;
		}
		if (Cfgdata.dDynWhite < 255 && Cfgdata.dDynWhite>0)
		{
			bIsDynWhite = TRUE;
		}
		if (bIsDynWhite || bIsDynBlack)
		{
			//MeanImage(hoImage, &hoMeanHigh, 41, 41);
		}
		HTuple /*htCol1,htCol2,htRow1,htRow2,htLength,*/htStructFactor;
		HObject   hoLeftRegion, hoRightRegion, hoCheckRegion, hoBlockRegion;
		GenEmptyObj(&hoLeftRegion);
		GenEmptyObj(&hoRightRegion);
		GenEmptyObj(&hoCheckRegion);
		GenEmptyObj(&hoBlockRegion);
		HObject  hoLightErrRegion, hoDarkErrRegion;
		GenEmptyObj(&hoLightErrRegion);
		GenEmptyObj(&hoDarkErrRegion);
		HObject  hoTempErr;
		GenEmptyObj(&hoTempErr);
		double  dMergeDis;
		if (Cfgdata.bIsComPressCheck)
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio;
		}
		else
		{
			dMergeDis = Cfgdata.dMergeDis / m_dResolution;
		}
		if (dMergeDis < 1.5)
		{
			dMergeDis = 1.5;
		}
		HObject  hoDarkErr;
		GenEmptyObj(&hoDarkErr);
		HObject   hoLeftLightErr, hoRightLightErr, hoLeftDarkErr, hoRightDarkErr;
		GenEmptyObj(&hoLeftLightErr);
		GenEmptyObj(&hoRightLightErr);
		GenEmptyObj(&hoLeftDarkErr);
		GenEmptyObj(&hoRightDarkErr);
		HObject  hoLeftEdgeReducedImage, hoRightEdgeReducedImage;
		GenEmptyObj(&hoLeftEdgeReducedImage);
		GenEmptyObj(&hoRightEdgeReducedImage);
		HDevThread*         hcppthread_handle;
		HDevThreadContext   hcppthread_context; // <-signals begin of procedure
		HTuple hvTread;
		HTuple hvThreadAll = HTuple();
		if (m_CfgData.bIsCheckBlack)
		{
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynBlack, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				if (!m_CfgData.bMultiThread)
				{
					CCheck::CheckDarkDefect(hoReducedImage, hoMeanHigh, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, hoBlockRegion,
						hvMean, hvDev, hvLeftEdgeMean, hvRightEdgeMean, Cfgdata.dToleranceBlack, Cfgdata.dDynBlack, dMergeDis,
						bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum, m_sClientName, m_sStiffFilamentParam,m_sImageProc,hoDarkErrRegion);
				}
				else
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{

						s_ImageProc sImageProc;
						s_StiffFilamentParam sStiffFilamentParam;
						CString strClientName;
						sImageProc = m_sImageProc;
						sStiffFilamentParam = m_sStiffFilamentParam;
						strClientName = m_sClientName;
						HTuple hvClientName, hvStiffFilamentParam, hvImageProc;
						ConvertStiffFilamentParam2Dict(sStiffFilamentParam, hvStiffFilamentParam);
						ConvertImageProParam2Dict(sImageProc, hvImageProc);
						hvClientName = HTuple(strClientName);
						for (int i = 0; i < vecsCheckImage.size(); i++)
						{
							hcppthread_handle = new HDevThread(hcppthread_context,
								(void*)(MultiCheckDarkDefect), 18, 1);
							hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
							hcppthread_handle->SetInputIconicParamObject(1, hoMeanHigh);
							hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
							hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
							hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
							hcppthread_handle->SetInputCtrlParamTuple(5, vecsCheckImage[i].dGrayMean);
							hcppthread_handle->SetInputCtrlParamTuple(6, vecsCheckImage[i].dDev);
							hcppthread_handle->SetInputCtrlParamTuple(7, hvLeftEdgeMean);
							hcppthread_handle->SetInputCtrlParamTuple(8, hvRightEdgeMean);
							hcppthread_handle->SetInputCtrlParamTuple(9, Cfgdata.dToleranceBlack);
							hcppthread_handle->SetInputCtrlParamTuple(10, Cfgdata.dDynBlack);
							hcppthread_handle->SetInputCtrlParamTuple(11, dMergeDis);
							hcppthread_handle->SetInputCtrlParamTuple(12, bUseMaskSize);
							hcppthread_handle->SetInputCtrlParamTuple(13, Cfgdata.bSecondThreshold);
							hcppthread_handle->SetInputCtrlParamTuple(14, Cfgdata.nSingleThreadNum);
							hcppthread_handle->SetInputCtrlParamTuple(15, hvClientName);
							hcppthread_handle->SetInputCtrlParamTuple(16, hvStiffFilamentParam);
							hcppthread_handle->SetInputCtrlParamTuple(17, hvImageProc);

							hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapDarkErrCheckRegion[i]);
							hcppthread_handle->ParStart(&hvTread);
							hvThreadAll.Append(hvTread);
						}
					}
				}
			}
		}
		if (m_CfgData.bIsCheckWhite)
		{
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() + Cfgdata.dToleranceWhite*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				HTuple   hTimeStart;
				if (!m_CfgData.bMultiThread)
				{
					CountSeconds(&hTimeStart);
					CCheck::CheckLightDefect(hoReducedImage, hoMeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
						hoBlockRegion, hvRow1, hvCol1, hvMean, hvDev, hvLeftEdgeMean, hvRightEdgeMean,
						Cfgdata.dToleranceWhite, Cfgdata.dDynWhite, dMergeDis,
						bUseMaskSize, Cfgdata.bSecondThreshold, Cfgdata.nSingleThreadNum,m_sImageProc, hoLightErrRegion);
					if (AlGDEBUG)
					{
						CountSeconds(&hTimeCount1);
						hTimeCount1 -= hTimeStart;
						CString strTime;
						strTime.Format("??????????%.2fms", hTimeCount1[0].D() * 1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
					}
					CountSeconds(&hTimeStart);
				}
				else
				{
					for (int i = 0; i < vecsCheckImage.size(); i++)
					{
						hcppthread_handle = new HDevThread(hcppthread_context,
							(void*)(MultiCheckLightDefect), 17, 1);
						hcppthread_handle->SetInputIconicParamObject(0, vecsCheckImage[i].hoCheckImage);
						hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
						hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
						hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
						hcppthread_handle->SetInputCtrlParamTuple(5, hvRow1);
						hcppthread_handle->SetInputCtrlParamTuple(6, hvCol1);
						hcppthread_handle->SetInputCtrlParamTuple(7, vecsCheckImage[i].dGrayMean);
						hcppthread_handle->SetInputCtrlParamTuple(8, vecsCheckImage[i].dDev);
						hcppthread_handle->SetInputCtrlParamTuple(9, hvLeftEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(10, hvRightEdgeMean);
						hcppthread_handle->SetInputCtrlParamTuple(11, Cfgdata.dToleranceWhite);
						hcppthread_handle->SetInputCtrlParamTuple(12, Cfgdata.dDynWhite);
						hcppthread_handle->SetInputCtrlParamTuple(13, dMergeDis);
						hcppthread_handle->SetInputCtrlParamTuple(14, bUseMaskSize);
						hcppthread_handle->SetInputCtrlParamTuple(15, Cfgdata.bSecondThreshold);
						hcppthread_handle->SetInputCtrlParamTuple(16, Cfgdata.nSingleThreadNum);

						hcppthread_handle->BindOutputIconicParamObject(0, 0, &mapLightErrCheckRegion[i]);
						hcppthread_handle->ParStart(&hvTread);
						hvThreadAll.Append(hvTread);
					}
				}
			}
		}
		if (m_CfgData.bMultiThread)
		{
			HDevThread::ParJoin(hvThreadAll);
			for (int i = 0; i < mapLightErrCheckRegion.size(); i++)
			{
				Union2(hoLightErrRegion, mapLightErrCheckRegion[i], &hoLightErrRegion);
			}
			for (int i = 0; i < mapDarkErrCheckRegion.size(); i++)
			{
				Union2(hoLightErrRegion, mapDarkErrCheckRegion[i], &hoLightErrRegion);
			}
		}
		else
		{
			Union1(hoLightErrRegion, &hoLightErrRegion);
			Union1(hoDarkErrRegion, &hoDarkErrRegion);
			Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
		}
		Union1(hoLightErrRegion, &hoLightErrRegion);
		HObject  hoClosingRegion;
		GenEmptyObj(&hoClosingRegion);
		ClosingCircle(hoLightErrRegion, &hoClosingRegion, dMergeDis);
		Connection(hoClosingRegion, &hoClosingRegion);
		Intersection(hoClosingRegion, hoLightErrRegion, &hoLightErrRegion);
		SelectShape(hoLightErrRegion, &hoLightErrRegion, "area", "and", 1, 9999999999);
		HTuple  hvNum;
		CountObj(hoLightErrRegion, &hvNum);
		if (AlGDEBUG)
		{
			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;
			CString strTime;
			strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}
		if (hvNum > 0)
		{
			CountSeconds(&hTimeStart1);
			GenEmptyObj(&m_hoProcessedImg);

			HTuple   hvArea, hvRow, hvCol, hvSortIndex;
			AreaCenter(hoLightErrRegion, &hvArea, &hvRow, &hvCol);
			TupleSortIndex(hvArea, &hvSortIndex);
			TupleInverse(hvSortIndex, &hvSortIndex);
			for (int i = 0; i < MIN(hvNum[0].I(), Cfgdata.nMaxErrNum); i++)
			{
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
				SelectObj(hoLightErrRegion, &hoErrSelReg, i + 1);
				ErrorClass(hoSrcImage, hoImage, hoErrSelReg, 0, 1, 1, sCheckResult);
			}
			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;
			if (AlGDEBUG)
			{
				CString strTime;
				strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????%.2fms", hTimeCount1[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
//????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????????????????
//s_Status CCheck::GrayCheck(HObject ho_Image, HObject hoImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
//{
//	try
//	{
//		s_Status sStatus;
//		m_sStatus = sStatus;
//		BOOL   bUseMaskSize = TRUE;
//		if (!m_CfgData.bIsCheckWhite && !m_CfgData.bIsCheckBlack)
//		{
//			return m_sStatus;
//		}
//		HObject hoDomain, hoImageLight, hoMeanLow, hoMeanHigh, hoDynThreshReg, hoThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
//		HObject hoErrSelReg, hoMeanImage;
//		HTuple htMean, htDev, htNum;
//		string strClass;//????????????????
//		GenEmptyObj(&hoThreshReg);
//		GenEmptyObj(&hoDarkErrReg);
//		GenEmptyObj(&hoLightErrReg);
//		GenEmptyObj(&hoMeanImage);
//		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
//			hvLeftDev, hvRightDev;
//		HTuple hTimeStart1, hTimeCount1;
//		CountSeconds(&hTimeStart1);
//		if (m_CfgData.nCheckMode == 3)
//		{
//			MeanImage(hoImage, &hoMeanImage, 40, 40);
//			SubImage(hoImage, hoMeanImage, &hoImage, 4, 100);
//		}
//		Intensity(hoImage, hoImage, &htMean, &htDev);
//		/*Intensity(hoLeftEdgeReducedImage, hoLeftEdgeReducedImage, &hvLeftEdgeMean, &hvLeftEdgeDev);
//		Intensity(hoRightEdgeReducedImage, hoRightEdgeReducedImage, &hvRightEdgeMean, &hvRightEdgeDev);*/
//		BOOL bIsDynBlack, bIsDynWhite;
//		bIsDynBlack = bIsDynWhite = FALSE;
//		if (Cfgdata.dDynBlack < 255 && Cfgdata.dDynBlack>0)
//		{
//			bIsDynBlack = TRUE;
//		}
//		if (Cfgdata.dDynWhite < 255 && Cfgdata.dDynWhite>0)
//		{
//			bIsDynWhite = TRUE;
//		}
//		if (bIsDynWhite || bIsDynBlack)
//		{
//			//MeanImage(hoImage, &hoMeanHigh, 41, 41);
//		}
//
//
//		HTuple /*htCol1,htCol2,htRow1,htRow2,htLength,*/htStructFactor;
//		HObject   hoLeftRegion, hoRightRegion, hoCheckRegion, hoBlockRegion;
//		GenEmptyObj(&hoLeftRegion);
//		GenEmptyObj(&hoRightRegion);
//		GenEmptyObj(&hoCheckRegion);
//		GenEmptyObj(&hoBlockRegion);
//		/*HTuple  hvTop, hvLeft, hvBottom, hvRight;
//		GetDomain(hoImage, &hoCheckRegion);
//		SmallestRectangle1(hoCheckRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
//		GenRectangle1(&hoLeftRegion, hvTop, hvLeft, hvBottom, hvLeft + Cfgdata.nEdgePixel);
//		GenRectangle1(&hoRightRegion, hvTop, hvRight - Cfgdata.nEdgePixel, hvBottom, hvRight);
//		Union2(hoBlockRegion, hoLeftRegion, &hoBlockRegion);
//		Union2(hoBlockRegion, hoRightRegion, &hoBlockRegion);
//		Union1(hoBlockRegion, &hoBlockRegion);*/
//		HObject  hoLightErrRegion, hoDarkErrRegion;
//		GenEmptyObj(&hoLightErrRegion);
//		GenEmptyObj(&hoDarkErrRegion);
//		HObject  hoTempErr;
//		GenEmptyObj(&hoTempErr);
//		if (Cfgdata.nMergeRegionDev != 0)
//		{
//			HTuple  hvTop, hvLeft, hvBottom, hvRight;
//			GetDomain(hoImage, &hoCheckRegion);
//			SmallestRectangle1(hoCheckRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
//			GenRectangle1(&hoBlockRegion, hvTop, m_nImageWidthPixel - 5, hvBottom, m_nImageWidthPixel + 5);
//			HTuple   hvBlockMean, hvBlockDev;
//			Intensity(hoBlockRegion, hoImage, &hvBlockMean, &hvBlockDev);
//			if (hvBlockDev[0].D() < Cfgdata.nMergeRegionDev)
//			{
//				GenEmptyObj(&hoBlockRegion);
//			}
//			else
//			{
//				bUseMaskSize = FALSE;
//			}
//		}
//		double  dMergeDis;
//		if (Cfgdata.bIsComPressCheck)
//		{
//			dMergeDis = Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio;
//		}
//		else
//		{
//			dMergeDis = Cfgdata.dMergeDis / m_dResolution;
//		}
//		if (dMergeDis < 1.5)
//		{
//			dMergeDis = 1.5;
//		}
//		HDevThread*         hcppthread_handle;
//		HDevThreadContext   hcppthread_context; // <-signals begin of procedure
//		HTuple hvTread;
//		HTuple hvThreadAll = HTuple();
//		if (m_CfgData.bIsCheckBlack)
//		{
//			if (m_nProductType == 1)
//			{
//				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack*htDev[0].D(), 0));
//				if (bIsDynBlack)
//				{
//					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynBlack, "dark");
//					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
//				}
//			}
//			else
//			{
//
//				hcppthread_handle = new HDevThread(hcppthread_context,
//					(void*)(MultiCheckDarkDefect), 13, 1);
//				hcppthread_handle->SetInputIconicParamObject(0, hoImage);
//				hcppthread_handle->SetInputIconicParamObject(1, hoMeanHigh);
//				hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
//				hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
//				hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
//				hcppthread_handle->SetInputCtrlParamTuple(5, htMean);
//				hcppthread_handle->SetInputCtrlParamTuple(6, htDev);
//				hcppthread_handle->SetInputCtrlParamTuple(7, hvLeftEdgeMean);
//				hcppthread_handle->SetInputCtrlParamTuple(8, hvRightEdgeMean);
//				hcppthread_handle->SetInputCtrlParamTuple(9, Cfgdata.dToleranceBlack);
//				hcppthread_handle->SetInputCtrlParamTuple(10, Cfgdata.dDynBlack);
//				hcppthread_handle->SetInputCtrlParamTuple(11, dMergeDis);
//				hcppthread_handle->SetInputCtrlParamTuple(12, bUseMaskSize);
//
//				hcppthread_handle->BindOutputIconicParamObject(0, 0, &hoDarkErrRegion);
//				hcppthread_handle->ParStart(&hvTread);
//				hvThreadAll.Append(hvTread);
//				/*CheckErr(hoImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dToleranceBlack);
//				Union2(hoThreshReg, hoTempErr, &hoThreshReg);*/
//				/*Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack,0));
//				if (bIsDynBlack)
//				{
//				CheckLocalThreshold(hoImage, FALSE, Cfgdata.dDynBlack, hoDynThreshReg);
//				Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
//
//				/*CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
//				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
//				CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvRightEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
//				Union2(hoThreshReg, hoTempErr, &hoThreshReg);*/
//			}
//			//???????ÔøΩÔøΩ???????
//	/*		OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
//			if (Cfgdata.bIsComPressCheck)
//			{
//				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
//			}
//			else
//			{
//				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
//			}
//			Connection(hoClosingReg, &hoConnReg);
//			ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
//			Union1(hoTransReg, &hoTransReg);
//			Connection(hoTransReg, &hoConnReg);
//			Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
//			if (m_nProductType == 1)
//			{
//				if (Cfgdata.bIsComPressCheck)
//				{
//					SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio, 99999999);
//				}
//				else
//				{
//					SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV), 99999999);
//				}
//			}
//			else
//			{
//				hoDarkErrReg = hoIntersectionReg;
//				Connection(hoDarkErrReg, &hoDarkErrReg);
//			}
//			Difference(hoDarkErrReg, hoBlockRegion, &hoDarkErrReg);
//			CountObj(hoDarkErrReg, &htNum);
//
//			int nRealNum = htNum[0].L();
//			for (int i = 0; i < htNum; i++)
//			{
//				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
//				SelectObj(hoDarkErrReg, &hoErrSelReg, i + 1);
//				ErrorClass(hoImage, hoErrSelReg, 255, 1, nRealNum, sCheckResult);
//			}*/
//		}
//		if (m_CfgData.bIsCheckWhite)
//		{
//
//			/*	HObject  hoLeftRightErrRegion;
//				GenEmptyObj(&hoLeftRightErrRegion);*/
//			if (m_nProductType == 1)
//			{
//				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() + Cfgdata.dToleranceWhite*htDev[0].D(), 0));
//				if (bIsDynBlack)
//				{
//					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
//					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
//				}
//			}
//			else
//			{
//
//
//				hcppthread_handle = new HDevThread(hcppthread_context,
//					(void*)(MultiCheckLightDefect), 15, 1);
//				hcppthread_handle->SetInputIconicParamObject(0, hoImage);
//				hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
//				hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
//				hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
//				hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
//				hcppthread_handle->SetInputCtrlParamTuple(5, hvRow1);
//				hcppthread_handle->SetInputCtrlParamTuple(6, hvCol1);
//				hcppthread_handle->SetInputCtrlParamTuple(7, htMean);
//				hcppthread_handle->SetInputCtrlParamTuple(8, htDev);
//				hcppthread_handle->SetInputCtrlParamTuple(9, hvLeftEdgeMean);
//				hcppthread_handle->SetInputCtrlParamTuple(10, hvRightEdgeMean);
//				hcppthread_handle->SetInputCtrlParamTuple(11, Cfgdata.dToleranceWhite);
//				hcppthread_handle->SetInputCtrlParamTuple(12, Cfgdata.dDynWhite);
//				hcppthread_handle->SetInputCtrlParamTuple(13, dMergeDis);
//				hcppthread_handle->SetInputCtrlParamTuple(14, bUseMaskSize);
//
//				hcppthread_handle->BindOutputIconicParamObject(0, 0, &hoLightErrRegion);
//				hcppthread_handle->ParStart(&hvTread);
//				hvThreadAll.Append(hvTread);
//
//
//				/*	HObject  hoTempErrRegion;
//					GenEmptyObj(&hoTempErrRegion);*/
//					//Threshold(hoImageLight, &hoThreshReg, MIN(htMean[0].D() + Cfgdata.dToleranceWhite, 250), 255);
//					///*DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
//					//Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);*/
//					////WriteObject( hoImage ,"E:\\hoImage.hobj");
//					//if (bIsDynWhite)
//					//{
//					//	CheckLocalThreshold(hoImageLight, TRUE, Cfgdata.dDynWhite, hoDynThreshReg);
//					//	Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
//					//}
//					/*CheckErr(hoLeftEdgeReducedImage, hoMeanHigh,bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvLeftEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
//						255, Cfgdata.dDynWhite);
//					Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
//					CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvRightEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
//						255, Cfgdata.dDynWhite);*/
//						//Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
//			}
//			//???????ÔøΩÔøΩ???????
//
//			//if (m_nProductType == 1)
//			//{
//			//	OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
//			//}
//			//if (Cfgdata.bIsComPressCheck)
//			//{
//			//	ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
//			//}
//			//else
//			//{
//			//	ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
//			//}
//
//			//Connection(hoClosingReg, &hoConnReg);
//			//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
//			//Union1(hoTransReg, &hoTransReg);
//			//Connection(hoTransReg, &hoConnReg);
//			//Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
//
//			////WriteObject(hoIntersectionReg,"E:\\4.hobj");
//			//if (m_nProductType == 1)
//			//{
//			//	if (Cfgdata.bIsComPressCheck)
//			//	{
//			//		SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio, 99999999);
//			//	}
//			//	else
//			//	{
//			//		SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV), 99999999);
//
//			//	}
//			//}
//			//else
//			//{
//			//	hoLightErrReg = hoIntersectionReg;
//			//	Connection(hoLightErrReg, &hoLightErrReg);
//			//}
//			//MoveRegion(hoLightErrReg, &hoLightErrReg, hvRow1, hvCol1);
//
//			//GenEmptyObj(&m_hoErrUnion);
//			//Union2(hoDarkErrReg, hoLightErrReg, &m_hoErrUnion);
//			//Connection(m_hoErrUnion, &m_hoErrUnion);
//
//			//OpeningCircle(m_hoErrUnion, &hoThreshReg, 1.5);
//			//if (Cfgdata.bIsComPressCheck)
//			//{
//			//	ClosingCircle(m_hoErrUnion, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
//			//}
//			//else
//			//{			//	ClosingCircle(m_hoErrUnion, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
//			//}
//			//Connection(hoClosingReg, &hoConnReg);
//			//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
//			//Union1(hoTransReg, &hoTransReg);
//			//Connection(hoTransReg, &hoConnReg);
//			//Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
//
//
//			//CountObj(m_hoErrUnion, &htNum);
//
//			//int nRealNum = htNum[0].L();
//			//HTuple hvArea, hvRow, hvCol;
//			//AreaCenter(m_hoErrUnion, &hvArea, &hvRow, &hvCol);
//			//TupleSort(hvArea, &hvArea);
//		//	Difference(hoLightErrReg, hoBlockRegion, &hoLightErrReg);
//			/*Union2(hoLightErrReg,hoLeftRightErrRegion,&hoLightErrReg);*/
//
//
//		}
//
//		HDevThread::ParJoin(hvThreadAll);
//
//		Union1(hoLightErrRegion, &hoLightErrRegion);
//		Union1(hoDarkErrRegion, &hoDarkErrRegion);
//		Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
//		Union1(hoLightErrRegion, &hoLightErrRegion);
//		HObject  hoClosingRegion;
//		GenEmptyObj(&hoClosingRegion);
//		ClosingCircle(hoLightErrRegion, &hoClosingRegion, dMergeDis);
//		Connection(hoClosingRegion, &hoClosingRegion);
//		Intersection(hoClosingRegion, hoLightErrRegion, &hoLightErrRegion);
//		SelectShape(hoLightErrRegion, &hoLightErrRegion, "area", "and", 1, 9999999999);
//		HTuple  hvNum;
//		CountObj(hoLightErrRegion, &hvNum);
//		if (AlGDEBUG)
//		{
//			CountSeconds(&hTimeCount1);
//			hTimeCount1 -= hTimeStart1;
//			CString strTime;
//			strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????%.2fms", hTimeCount1[0].D() * 1000);
//			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
//		}
//		CountSeconds(&hTimeStart1);
//		GenEmptyObj(&m_hoProcessedImg);
//		for (int i = 0; i < hvNum; i++)
//		{
//			HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
//			SelectObj(hoLightErrRegion, &hoErrSelReg, i + 1);
//			//????????????????????????
//			//HTuple hvRow1, hvRow2, hvCol1, hvCol2;//hoImage???????????
//			//HTuple htImageH, htImageW;
//			//HObject  hoErrorRegion, hoCropReg, hoClassifyImage;
//			//hoErrorRegion = hoErrSelReg;
//			//RegionFeatures(hoErrorRegion, "width", &htW);
//			//RegionFeatures(hoErrorRegion, "height", &htH);
//			//SmallestRectangle1(hoErrorRegion, &htRow1, &htCol1, &htRow2, &htCol2);
//			//GetImageSize(hoImage, &htImageW, &htImageH);
//			//// 			if (nCheckType == 1)
//			//// 			{
//			//// 
//			//// 				SmallestRectangle1(hoImage, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
//			//// 				MoveRegion(hoErrorRegion, &hoErrorRegion, hvRow1, hvCol1);
//			//// 			}
//			//int nEnLargeX, nEnLargeY;
//			//nEnLargeX = nEnLargeY = 0;
//			//if (htW >= m_nZoomWidth && htH < m_nZoomHeight)
//			//{
//			//	nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
//			//	GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), htCol1, MIN(htRow2 + nEnLargeY, htImageH), htCol2);
//			//}
//			//else if (htW < m_nZoomWidth&&htH >= m_nZoomHeight)
//			//{
//			//	nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
//			//	GenRectangle1(&hoCropReg, htRow1, MAX(htCol1 - nEnLargeX, 0), htRow2, MIN(htCol2 + nEnLargeX, htImageW));
//			//}
//			//else if (htW < m_nZoomWidth&&htH < m_nZoomHeight)
//			//{
//			//	nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
//			//	nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
//			//	GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), MAX(htCol1 - nEnLargeX, 0),
//			//		MIN(htRow2 + nEnLargeY, htImageH), MIN(htCol2 + nEnLargeX, htImageW));
//			//}
//			//else
//			//{
//			//	ShapeTrans(hoErrorRegion, &hoCropReg, "rectangle1");
//			//}
//			//ReduceDomain(hoImage, hoCropReg, &hoClassifyImage);
//			//CropDomain(hoClassifyImage, &hoClassifyImage);
//			//HObject   hoTemp;
//			//GenEmptyObj(&hoTemp);
//			//PreProcessData(hoClassifyImage, &hoTemp, m_htDLClassifierHandle);
//			//ConcatObj(m_hoProcessedImg, hoTemp, &m_hoProcessedImg);
//			ErrorClass(hoImage, hoErrSelReg, 0, 1, 1, sCheckResult);
//		}
//		//if (hvNum > 0)
//		//{
//		//	ApplyDlClassifier(m_hoProcessedImg, m_htDLClassifierHandle, &m_htDLClassifierResultHandle);
//		//	GetDlClassifierResult(m_htDLClassifierResultHandle, "all", "predicted_classes", &m_htPredictedClass);
//		//	for (int i = 0; i < m_htPredictedClass.TupleLength(); i++)
//		//	{
//		//		string   s_LeiBie;
//		//		LITHIUM_ERROR_TYPE   enumErrType;
//		//		SelectObj(hoLightErrRegion, &hoErrSelReg, i + 1);
//		//		s_LeiBie = m_htPredictedClass[0].S();
//		//		GetErrType(s_LeiBie, enumErrType);
//		//		GetErrResult(0, enumErrType, hoErrSelReg, sCheckResult, Cfgdata.bIsComPressCheck);
//		//	}
//		//}
//		CountSeconds(&hTimeCount1);
//		hTimeCount1 -= hTimeStart1;
//
//		if (AlGDEBUG)
//		{
//			CString strTime;
//			strTime.Format("ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????%.2fms", hTimeCount1[0].D() * 1000);
//			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
//		}
//	}
//	catch (HException& e)
//	{
//		m_sStatus.nErrorType = 1;
//		std::string strE = e.ErrorMessage();
//		strE = "GrayCheck():" + strE;
//		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
//		return m_sStatus;
//	}
//	return m_sStatus;
//}
//????????????
s_Status CCheck::GrayCheck(HObject hoImage, HObject hoLeftReducedImage, HObject hoRightReducedImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	try
	{
		s_Status sStatus;
		m_sStatus = sStatus;
		if (!m_CfgData.bIsCheckWhite && !m_CfgData.bIsCheckBlack)
		{
			return m_sStatus;
		}
		HObject hoDomain, hoImageLight, hoMeanLow, hoMeanHigh, hoDynThreshReg, hoThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HObject hoErrSelReg;
		HTuple htMean, htDev, htNum;
		string strClass;//????????????????
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);

		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;

		/*Intensity(hoImage, hoImage, &htMean, &htDev);*/
		Intensity(hoLeftReducedImage, hoLeftReducedImage, &hvLeftMean, &hvLeftDev);
		Intensity(hoRightReducedImage, hoRightReducedImage, &hvRightMean, &hvRightDev);
		/*Intensity(hoLeftEdgeReducedImage, hoLeftEdgeReducedImage, &hvLeftEdgeMean, &hvLeftEdgeDev);
		Intensity(hoRightEdgeReducedImage, hoRightEdgeReducedImage, &hvRightEdgeMean, &hvRightEdgeDev);*/
		BOOL bIsDynBlack, bIsDynWhite;
		bIsDynBlack = bIsDynWhite = FALSE;
		if (Cfgdata.dDynBlack < 255 && Cfgdata.dDynBlack>0)
		{
			bIsDynBlack = TRUE;
		}
		if (Cfgdata.dDynWhite < 255 && Cfgdata.dDynWhite>0)
		{
			bIsDynWhite = TRUE;
		}
		if (bIsDynWhite || bIsDynBlack)
		{
			//MeanImage(hoImage, &hoMeanHigh, 41, 41);

			//MeanImage( hoImage , &hoMeanLow , 80 , 1 );
			//MeanImage( hoImage , &hoMeanHigh , 1 , 80 );
		}

		HTuple /*htCol1,htCol2,htRow1,htRow2,htLength,*/htStructFactor;
		HObject   hoLeftRegion, hoRightRegion, hoCheckRegion, hoBlockRegion;
		GenEmptyObj(&hoLeftRegion);
		GenEmptyObj(&hoRightRegion);
		GenEmptyObj(&hoCheckRegion);
		GenEmptyObj(&hoBlockRegion);
		/*HTuple  hvTop, hvLeft, hvBottom, hvRight;
		GetDomain(hoImage, &hoCheckRegion);
		SmallestRectangle1(hoCheckRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
		GenRectangle1(&hoLeftRegion, hvTop, hvLeft, hvBottom, hvLeft + Cfgdata.nEdgePixel);
		GenRectangle1(&hoRightRegion, hvTop, hvRight - Cfgdata.nEdgePixel, hvBottom, hvRight);
		Union2(hoBlockRegion, hoLeftRegion, &hoBlockRegion);
		Union2(hoBlockRegion, hoRightRegion, &hoBlockRegion);
		Union1(hoBlockRegion, &hoBlockRegion);*/
		//HObject hoRegionW,hoObjectSelected,hoImageReduced,hoThreshRegB,hoThreshRegW;
		HObject  hoTempErr;
		GenEmptyObj(&hoTempErr);
		if (m_CfgData.bIsCheckBlack)
		{
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynBlack, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				CheckErr(hoLeftReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
				/*Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack,0));
				if (bIsDynBlack)
				{
					CheckLocalThreshold(hoImage, FALSE, Cfgdata.dDynBlack, hoDynThreshReg);
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}*/
				CheckErr(hoRightReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvRightMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
				/*Threshold(hoLeftEdgeReducedImage, &hoThreshReg, 0, MAX(hvLeftMean[0].D() - Cfgdata.dToleranceBlack, 0));
				if (bIsDynBlack)
				{
					CheckLocalThreshold(hoLeftEdgeReducedImage, FALSE, Cfgdata.dDynBlack, hoDynThreshReg);
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}*/
				/*Threshold(hoRightEdgeReducedImage, &hoThreshReg, 0, MAX(hvRightMean[0].D() - Cfgdata.dToleranceBlack, 0));
				if (bIsDynBlack)
				{
					CheckLocalThreshold(hoRightEdgeReducedImage, FALSE, Cfgdata.dDynBlack, hoDynThreshReg);
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}*/
				/*	CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
					Union2(hoThreshReg, hoTempErr, &hoThreshReg);
					CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvRightEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
					Union2(hoThreshReg, hoTempErr, &hoThreshReg);*/
			}
			//???????ÔøΩÔøΩ???????
			OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
			if (Cfgdata.bIsComPressCheck)
			{
				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio);
			}
			else
			{
				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
			}
			Connection(hoClosingReg, &hoConnReg);
			ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
			Union1(hoTransReg, &hoTransReg);
			Connection(hoTransReg, &hoConnReg);
			Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
			if (m_nProductType == 1)
			{
				if (Cfgdata.bIsComPressCheck)
				{
					SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio, 99999999);
				}
				else
				{
					SelectShape(hoIntersectionReg, &hoDarkErrReg, "area", "and", Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV), 99999999);
				}
			}
			else
			{
				hoDarkErrReg = hoIntersectionReg;
				Connection(hoDarkErrReg, &hoDarkErrReg);
			}
			//Difference(hoDarkErrReg, hoBlockRegion, &hoDarkErrReg);
			CountObj(hoDarkErrReg, &htNum);

			int nRealNum = htNum[0].L();
			for (int i = 0; i < htNum; i++)
			{
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
				SelectObj(hoDarkErrReg, &hoErrSelReg, i + 1);
				ErrorClass(hoImage, hoImage, hoErrSelReg, 255, 1, nRealNum, sCheckResult);
			}
		}
		if (m_CfgData.bIsCheckWhite)
		{
			/*SmallestRectangle1(hoImage, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
			CropDomain(hoImage, &hoImageLight);*/
			HObject  hoLeftRightErrRegion;
			GenEmptyObj(&hoLeftRightErrRegion);
			if (m_nProductType == 1)
			{
				Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() + Cfgdata.dToleranceWhite*htDev[0].D(), 0));
				if (bIsDynBlack)
				{
					DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
					Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				}
			}
			else
			{
				HObject  hoTempErrRegion;
				GenEmptyObj(&hoTempErrRegion);
				GenEmptyObj(&hoThreshReg);
				CheckErr(hoLeftReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvLeftMean[0].D() + Cfgdata.dToleranceWhite, 250),
					255, Cfgdata.dDynWhite);
				Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				CheckErr(hoRightReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvRightMean[0].D() + Cfgdata.dToleranceWhite, 250),
					255, Cfgdata.dDynWhite);
				Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				//CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvLeftEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
				//	255, Cfgdata.dDynWhite);
				//Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				//CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvRightEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
				//	255, Cfgdata.dDynWhite);
				//Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				////HObject  hoTempErrRegion;
				//GenEmptyObj(&hoTempErrRegion);
				//Threshold(hoImageLight, &hoThreshReg, MIN(htMean[0].D() + Cfgdata.dToleranceWhite, 250), 255);
				////WriteObject( hoImage ,"E:\\hoImage.hobj");
				//if (bIsDynWhite)
				//{
				//	CheckLocalThreshold(hoImageLight, TRUE, Cfgdata.dDynWhite, hoDynThreshReg);				
				//	Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
				//}
				//Threshold(hoLeftReducedImage, &hoTempErrRegion, MIN(hvLeftMean[0].D() + Cfgdata.dToleranceWhite, 250), 255);
				//Union2(hoLeftRightErrRegion, hoTempErrRegion, &hoLeftRightErrRegion);
				////WriteObject( hoImage ,"E:\\hoImage.hobj");
				//if (bIsDynWhite)
				//{
				//	CheckLocalThreshold(hoLeftReducedImage, TRUE, Cfgdata.dDynWhite, hoTempErrRegion);
				//	Union2(hoLeftRightErrRegion, hoTempErrRegion, &hoLeftRightErrRegion);
				//}
				//Threshold(hoRightReducedImage, &hoTempErrRegion, MIN(hvRightMean[0].D() + Cfgdata.dToleranceWhite, 250), 255);
				//Union2(hoLeftRightErrRegion, hoTempErrRegion, &hoLeftRightErrRegion);
				////WriteObject( hoImage ,"E:\\hoImage.hobj");
				//if (bIsDynWhite)
				//{
				//	CheckLocalThreshold(hoRightReducedImage, TRUE, Cfgdata.dDynWhite, hoTempErrRegion);
				//	Union2(hoLeftRightErrRegion, hoTempErrRegion, &hoLeftRightErrRegion);
				//}
			}
			//????????ÔøΩÔøΩ?ÔøΩÔøΩ??
//			HObject hoNoCheckRegion;
// 			if ( Cfgdata.bIsComPressCheck )
// 			{
// 				GenRectangle1( &hoNoCheckRegion , 0 , ( ( hvCol2 - hvCol1 ) / 2 - 100 )*Cfgdata.dComPressRatio , ( ( hvRow2 - hvRow1 ) - 1 )*Cfgdata.dComPressRatio ,
// 					( ( hvCol2 - hvCol1 ) / 2 + 100 )*Cfgdata.dComPressRatio );
// 			}
// 			else
// 			{
// 				GenRectangle1( &hoNoCheckRegion , 0 , ( hvCol2 - hvCol1 ) / 2 - 50 , ( hvRow2 - hvRow1 ) - 1 , ( hvCol2 - hvCol1 ) / 2 + 50 );
// 			}

//			Difference( hoThreshReg , hoNoCheckRegion , &hoThreshReg );
			//???????ÔøΩÔøΩ???????

			if (m_nProductType == 1)
			{
				OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
			}
			if (Cfgdata.bIsComPressCheck)
			{
				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio);
			}
			else
			{
				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
			}

			Connection(hoClosingReg, &hoConnReg);
			ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
			Union1(hoTransReg, &hoTransReg);
			Connection(hoTransReg, &hoConnReg);
			Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);

			//WriteObject(hoIntersectionReg,"E:\\4.hobj");
			if (m_nProductType == 1)
			{
				if (Cfgdata.bIsComPressCheck)
				{
					SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio, 99999999);
				}
				else
				{
					SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV), 99999999);

				}
			}
			else
			{
				hoLightErrReg = hoIntersectionReg;
				Connection(hoLightErrReg, &hoLightErrReg);
			}
			//MoveRegion(hoLightErrReg, &hoLightErrReg, hvRow1, hvCol1);

			//GenEmptyObj(&m_hoErrUnion);
			//Union2(hoDarkErrReg, hoLightErrReg, &m_hoErrUnion);
			//Connection(m_hoErrUnion, &m_hoErrUnion);

			//OpeningCircle(m_hoErrUnion, &hoThreshReg, 1.5);
			//if (Cfgdata.bIsComPressCheck)
			//{
			//	ClosingCircle(m_hoErrUnion, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
			//}
			//else
			//{
			//	ClosingCircle(m_hoErrUnion, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
			//}
			//Connection(hoClosingReg, &hoConnReg);
			//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
			//Union1(hoTransReg, &hoTransReg);
			//Connection(hoTransReg, &hoConnReg);
			//Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);


			//CountObj(m_hoErrUnion, &htNum);

			//int nRealNum = htNum[0].L();
			//HTuple hvArea, hvRow, hvCol;
			//AreaCenter(m_hoErrUnion, &hvArea, &hvRow, &hvCol);
			//TupleSort(hvArea, &hvArea);
		/*	Difference(hoLightErrReg, hoBlockRegion, &hoLightErrReg);
			Union2(hoLightErrReg,hoLeftRightErrRegion,&hoLightErrReg);
			Union1(hoLightErrReg, &hoLightErrReg);*/
			Connection(hoLightErrReg, &hoLightErrReg);
			CountObj(hoLightErrReg, &htNum);
			int nRealNum = htNum[0].L();
			for (int i = 0; i < htNum; i++)
			{
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
				SelectObj(hoLightErrReg, &hoErrSelReg, i + 1);
				ErrorClass(hoImage, hoImage, hoErrSelReg, 0, 1, nRealNum, sCheckResult);
			}
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
//????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??ÔøΩÔøΩ?
BOOL   ReduceErrImage(HObject ho_MergeImg, HObject ho_SelectZoom, HObject& ho_ErrImg)
{
	try
	{
		GenEmptyObj(&ho_ErrImg);
		int n_CropSize_X = 208, n_CropSize_Y = 173;
		int n_Extent = 50;
		int n_ErrImgSize = 200;
		HObject ho_ImgTemp, ho_ErrImgRect;
		HTuple ht_CenterCol, ht_CenterRow, ht_ImgWid, ht_ImgHei;
		HTuple ht_row1, ht_col1, ht_row2, ht_col2;
		HTuple  hRow, hCol, hCircle;
		HTuple lMinGray, lMaxGray, lRange;
		SmallestRectangle1(ho_SelectZoom, &ht_row1, &ht_col1, &ht_row2, &ht_col2);
		if (((ht_col2.I() - ht_col1.I()) < n_CropSize_X) && ((ht_row2.I() - ht_row1.I()) < n_CropSize_Y))
		{
			ht_CenterCol = (ht_col1 + ht_col2) / 2;
			ht_CenterRow = (ht_row1 + ht_row2) / 2;
			GetImageSize(ho_MergeImg, &ht_ImgWid, &ht_ImgHei);
			if (ht_CenterCol < n_CropSize_X / 2)
				ht_CenterCol = n_CropSize_X / 2;
			if (ht_CenterCol > ht_ImgWid - n_CropSize_X / 2)
				ht_CenterCol = ht_ImgWid - n_CropSize_X / 2;
			if (ht_CenterRow < n_CropSize_Y / 2)
				ht_CenterRow = n_CropSize_Y / 2;
			if (ht_CenterRow > ht_ImgHei - n_CropSize_Y / 2)
				ht_CenterRow = ht_ImgHei - n_CropSize_Y / 2;
			GenRectangle1(&ho_ErrImgRect, ht_CenterRow.I() - n_CropSize_Y / 2,
				ht_CenterCol.I() - n_CropSize_X / 2,
				ht_CenterRow.I() + n_CropSize_Y / 2, ht_CenterCol.I() + n_CropSize_X / 2);
			HTuple ht_ErrCol1, ht_ErrCol2, ht_ErrRow1, ht_ErrRow2;
			ReduceDomain(ho_MergeImg, ho_ErrImgRect, &ho_ErrImg);
			CropDomain(ho_ErrImg, &ho_ErrImg);
			/*WriteImage(ho_ErrImg, "bmp", 0, "e:\\d1.bmp");*/
			ZoomImageSize(ho_ErrImg, &ho_ErrImg, n_ErrImgSize, n_ErrImgSize, "constant");
		}
		else
		{
			GetImageSize(ho_MergeImg, &ht_ImgWid, &ht_ImgHei);
			if ((ht_col2.I() - ht_col1.I()) < n_CropSize_X)
			{
				ht_CenterCol = (ht_col1 + ht_col2) / 2;
				if (ht_CenterCol < n_CropSize_X / 2)
					ht_CenterCol = n_CropSize_X / 2;
				if (ht_CenterCol > ht_ImgWid - n_CropSize_X / 2)
					ht_CenterCol = ht_ImgWid - n_CropSize_X / 2;
				ht_col1 = ht_CenterCol - n_CropSize_X / 2;
				ht_col2 = ht_CenterCol + n_CropSize_X / 2;
			}
			if ((ht_row2.I() - ht_row1.I()) < n_CropSize_Y)
			{
				ht_CenterRow = (ht_row1 + ht_row2) / 2;
				if (ht_CenterRow < n_CropSize_Y / 2)
					ht_CenterRow = n_CropSize_Y / 2;
				if (ht_CenterRow > ht_ImgHei - n_CropSize_Y / 2)
					ht_CenterRow = ht_ImgHei - n_CropSize_Y / 2;
				ht_row1 = ht_CenterRow - n_CropSize_Y / 2;
				ht_row2 = ht_CenterRow + n_CropSize_Y / 2;
			}
			GenRectangle1(&ho_ErrImgRect, MAX(0, ht_row1[0].I() - n_Extent), MAX(ht_col1[0].I() - n_Extent, 0),
				MIN(ht_row2[0].I() + n_Extent, ht_ImgHei), MIN(ht_col2[0].I() + n_Extent, ht_ImgWid));
			ReduceDomain(ho_MergeImg, ho_ErrImgRect, &ho_ErrImg);
			CropDomain(ho_ErrImg, &ho_ErrImg);
			ZoomImageSize(ho_ErrImg, &ho_ErrImg, n_ErrImgSize, n_ErrImgSize, "constant");
		}

	}
	catch (const std::exception&)
	{
		return FALSE;
	}
	return  TRUE;
}
int CCheck::ErrorClass(HObject hoSrcImage, HObject hoImage, HObject hoErrorRegion, HTuple htMeanIni, int nCheckType, int nRealNum, s_CheckResult &sCheckResult)
{
	try
	{
		//s_CheckResult sCheckResult;
		HTuple htStructFactor;
		HTuple  htImageW, htImageH;
		HObject hoClassifyImage, hoCropReg;
		string strClass;
		LITHIUM_ERROR_TYPE enumErrType;
		GenEmptyObj(&hoClassifyImage);
		GenEmptyObj(&hoCropReg);
		float dProb;
		CString str;
		HTuple hvTimeStart,hvTimeEnd;

		if (m_CfgData.bIsComPressCheck&& nCheckType!=100)
		{
			ZoomRegion(hoErrorRegion, &hoErrorRegion, int(1 / m_CfgData.dComPressRatio), int(1 / m_CfgData.dComPressRatio));
		}
		if (m_CfgData.nClassfiyMethod == 0) //???????????
		{
			//  [5/17/2019 zhaoliang]?ÔøΩÔøΩ????????
			RegionFeatures(hoErrorRegion, "struct_factor", &htStructFactor);
			if (htStructFactor > m_CfgData.dLineLength)
			{
				if (!m_CfgData.bIsUnFold)
				{
					GetErrResult(0, LB_ET_FOLD, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
				}
			}
			else
			{

				if (nCheckType == 1)
				{
					HTuple htMean, htDeviation;
					Intensity(hoErrorRegion, hoImage, &htMean, &htDeviation);
					if (htMean < htMeanIni)
					{
						GetErrResult(0, LB_ET_BLACK, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
					}
					else
					{
						//  [1/23/2022 zhaoliang]????ÔøΩÔøΩ????????????
						if (m_bStationHole)
						{
							GetErrResult(0, LB_ET_HOLE, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
						}
						else
						{
							GetErrResult(0, LB_ET_WHITE, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
						}

					}
				}
				else if (nCheckType == 3)
				{
					GetErrResult(0, LB_ET_LINE, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
				}

			}
		}
		else
		{
			GetImageSize(hoSrcImage, &htImageW, &htImageH);
			//  [3/24/2023 zhaoliang]?????????????? ??????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ?????ÔøΩÔøΩ????????????
			if (m_bStationHole && m_nProductType == 2&& m_sClientName != "?????")
			{
				enumErrType = LB_ET_HOLE;
			}
			else
			{
				str.Format("       ????????????");
				CountTime(hvTimeStart, hvTimeEnd, str);

				//????????????????????????
				HTuple hvRow1, hvRow2, hvCol1, hvCol2;//hoImage???????????
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;//ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????????
				RegionFeatures(hoErrorRegion, "width", &htW);
				RegionFeatures(hoErrorRegion, "height", &htH);
				SmallestRectangle1(hoErrorRegion, &htRow1, &htCol1, &htRow2, &htCol2);
				
				int nEnLargeX, nEnLargeY;
				nEnLargeX = nEnLargeY = 0;
				if (htW >= m_nZoomWidth && htH < m_nZoomHeight)
				{
					nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
					GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), htCol1, MIN(htRow2 + nEnLargeY, htImageH), htCol2);
				}
				else if (htW < m_nZoomWidth&&htH >= m_nZoomHeight)
				{
					nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
					GenRectangle1(&hoCropReg, htRow1, MAX(htCol1 - nEnLargeX, 0), htRow2, MIN(htCol2 + nEnLargeX, htImageW));
				}
				else if (htW < m_nZoomWidth&&htH < m_nZoomHeight)
				{
					nEnLargeY = (m_nZoomHeight - htH[0].D()) / 2;
					nEnLargeX = (m_nZoomWidth - htW[0].D()) / 2;
					GenRectangle1(&hoCropReg, MAX(htRow1 - nEnLargeY, 0), MAX(htCol1 - nEnLargeX, 0),
						MIN(htRow2 + nEnLargeY, htImageH), MIN(htCol2 + nEnLargeX, htImageW));
				}
				else
				{
					ShapeTrans(hoErrorRegion, &hoCropReg, "rectangle1");
				}

				str.Format("       ??????????????");
				CountTime(hvTimeStart, hvTimeEnd, str);

				str.Format("       ?????????????");
				CountTime(hvTimeStart, hvTimeEnd, str);

				ReduceDomain(hoSrcImage, hoCropReg, &hoClassifyImage);
				CropDomain(hoClassifyImage, &hoClassifyImage);

				str.Format("       ???????????????");
				CountTime(hvTimeStart, hvTimeEnd, str);


				//  [11/29/2023 zhaoliang]????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
				HObject hoMoveRegion;
				SmallestRectangle1(hoCropReg, &htRow1, &htCol1, &htRow2, &htCol2);
				MoveRegion(hoErrorRegion, &hoMoveRegion, -htRow1, -htCol1);

				//  [11/29/2023 zhaoliang]??????????????? ???????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????
				if (m_sImageProc.bBackPro)
				{
					str.Format("       ????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????");
					CountTime(hvTimeStart, hvTimeEnd, str);

					GenMainErrImage(hoClassifyImage, hoMoveRegion, hoClassifyImage, m_sImageProc.nBackProtype);

					str.Format("       ????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
				}
				
				if (m_CfgData.nClassfiyMethod == 1)
				{
					DLClassifyErrType(hoClassifyImage, strClass, dProb);
					ConvertDLToReal(strClass, enumErrType);
				}
				else if (m_CfgData.nClassfiyMethod == 2)
				{
					str.Format("       ?????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
					PreProcessData(hoClassifyImage, &m_hoProcessedImg, m_htDLClassifierHandle);
					str.Format("       ???????????");
					CountTime(hvTimeStart, hvTimeEnd, str);

					str.Format("       ApplyDlClassifier???");
					CountTime(hvTimeStart, hvTimeEnd, str);
					ApplyDlClassifier(m_hoProcessedImg, m_htDLClassifierHandle, &m_htDLClassifierResultHandle);
					str.Format("       ApplyDlClassifier????");
					CountTime(hvTimeStart, hvTimeEnd, str);

					str.Format("       ????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
					GetDlClassifierResult(m_htDLClassifierResultHandle, "all", "predicted_classes", &m_htPredictedClass);
					if (m_nProductType == 1)
					{
						ConvertDLToReal(m_htPredictedClass.S().Text(), enumErrType);
					}
					else
					{
						if (m_bIsLabelFileExist && m_vecErrorType.size() != 0)
						{
							string s_LeiBie = "";
							s_LeiBie = m_htPredictedClass.S();
							GetErrType(s_LeiBie, enumErrType);

							if (enumErrType == LB_ET_NORMAL)
							{
								return  0;
							}
							if (enumErrType == -1)
							{
								m_FileOperate.WriteAlgExceptionLog("?????", "?????", "?????", m_strLogPath);
							}
						}
					}
					str.Format("       ?????????????");
					CountTime(hvTimeStart, hvTimeEnd, str);
				}
			}

			str.Format("       GetErrResult???");
			CountTime(hvTimeStart, hvTimeEnd, str);
			//  [1/23/2022 zhaoliang]????ÔøΩÔøΩ????????????
			if (m_bStationHole)
			{
				if (m_sClientName != "?????")
				{
					if (enumErrType == LB_ET_WHITE)
					{
						enumErrType = LB_ET_HOLE;
					}
				}
			}

			if (m_CfgData.bIsUnFold)
			{
				if (enumErrType != LB_ET_FOLD)
				{
					GetErrResult(0, enumErrType, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
				}
			}
			else
			{
				GetErrResult(0, enumErrType, hoErrorRegion, sCheckResult, m_CfgData.bIsComPressCheck);
			}

			str.Format("       GetErrResult????");
			CountTime(hvTimeStart, hvTimeEnd, str);

			str.Format("       GetErrResult????");
			CountTime(hvTimeStart, hvTimeEnd, str);
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ErrorClass():" + strP + "-" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		//return 0;
	}
	return 0;
}


s_Status CCheck::DerivateCheck(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
	HObject hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
	HTuple	htNum, htMean, htDev;

	HObject hoRegionLight, hoRegionDark;
	HTuple htMeanOri, htDevOri, htArea, htRow, htCol;
	Intensity(hoImage, hoImage, &htMeanOri, &htDevOri);
	DerivateGauss(hoImage, &hoDerivGauss, 3, "gradient");
	//ConvertImageType (hoDerivGauss, &hoDerivGauss, "byte");
	//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
	Intensity(hoDerivGauss, hoDerivGauss, &htMean, &htDev);
	Threshold(hoDerivGauss, &hoRegionLight, htMean + Cfgdata.dToleranceWhite*htDev, 255);
	if (Cfgdata.bIsComPressCheck)
	{
		ClosingCircle(hoRegionLight, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionLight, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
	}

	Connection(hoClosingReg, &hoConnReg);
	ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	Union1(hoTransReg, &hoTransReg);
	Connection(hoTransReg, &hoConnReg);
	Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
	SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", 20, 99999999);
	FillUp(hoLightErrReg, &hoLightErrReg);
	CountObj(hoLightErrReg, &htNum);
	for (int i = 0; i < htNum; i++)
	{
		SelectObj(hoLightErrReg, &hoLightSelReg, i + 1);

		Intensity(hoLightSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoLightSelReg, &htArea, &htRow, &htCol);

		if (htMean > htMeanOri + htDevOri)
		{
			if (htArea >= Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio)
			{
				GetErrResult(0, LB_ET_WHITE, hoLightSelReg, sCheckResult, Cfgdata.bIsComPressCheck);
			}
		}
		else
		{
			if (htArea >= Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(0, LB_ET_BLACK, hoLightSelReg, sCheckResult, Cfgdata.bIsComPressCheck);
			}
		}

	}

	m_hoErrUnion = hoLightErrReg;
	return m_sStatus;
}
s_Status CCheck::FFTCheck(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
	HObject hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
	HObject ho_CropImage, ho_ImageFFT, ho_Filter, ho_ImageConvol, ho_ImageFilter, ho_Rectangle1, ho_ImageReduced1, ho_ImageMin, ho_ImageMax;
	HObject hoGaussFilter1, hoGaussFilter2, ho_RegionWhite, ho_RegionBlack, hoRegionError, hoErrReg, hoSelReg;
	HTuple htFilterWid, htFilterHei, htMeanOri, htDevOri, hv_Mean, hv_Deviation, htArea, htRow, htCol;
	HTuple hv_Row1, hv_Col1, hv_Row2, hv_Col2;
	HTuple	htNum, htMean, htDev;

	GenEmptyObj(&ho_RegionWhite);
	GenEmptyObj(&ho_RegionBlack);

	CropDomain(hoImage, &ho_CropImage);
	Intensity(ho_CropImage, ho_CropImage, &htMeanOri, &htDevOri);

	GetImageSize(ho_CropImage, &htFilterWid, &htFilterHei);

	GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft", htFilterWid,
		htFilterHei);
	GenGaussFilter(&hoGaussFilter2, SIGMA2, SIGMA2, 0.0, "none", "rft", htFilterWid,
		htFilterHei);
	SubImage(hoGaussFilter1, hoGaussFilter2, &ho_Filter, 1, 0);

	RftGeneric(ho_CropImage, &ho_ImageFFT, "to_freq", "none", "complex", htFilterWid);
	ConvolFft(ho_ImageFFT, ho_Filter, &ho_ImageConvol);
	RftGeneric(ho_ImageConvol, &ho_ImageFilter, "from_freq", "n", "real", htFilterWid);

	GenRectangle1(&ho_Rectangle1, 1 * SIGMA1, 3 * SIGMA1, htFilterWid - 1 * SIGMA1,
		htFilterWid - 3 * SIGMA1);


	ReduceDomain(ho_ImageFilter, ho_Rectangle1, &ho_ImageReduced1);
	Intensity(ho_ImageReduced1, ho_ImageReduced1, &hv_Mean, &hv_Deviation);

	if (Cfgdata.bIsCheckWhite)
	{
		Threshold(ho_ImageReduced1, &ho_RegionWhite, -99999, hv_Mean - (Cfgdata.dToleranceWhite*hv_Deviation));
	}

	if (Cfgdata.bIsCheckBlack)
	{
		Threshold(ho_ImageReduced1, &ho_RegionBlack, hv_Mean + (Cfgdata.dToleranceBlack*hv_Deviation), 999999);
	}


	Union2(ho_RegionWhite, ho_RegionBlack, &hoRegionError);

	HObject hoMirReg;
	HTuple hv_ImgWidth, hv_ImgHeight;

	//??∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????
	SmallestRectangle1(m_hoAutoExtReg, &hv_Row1, &hv_Col1, &hv_Row2, &hv_Col2);
	MoveRegion(hoRegionError, &hoRegionError, hv_Row1, hv_Col1);
	if (Cfgdata.bIsComPressCheck)
	{
		ClosingCircle(hoRegionError, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
	}
	else
	{
		ClosingCircle(hoRegionError, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution * Cfgdata.dComPressRatio);
	}
	Connection(hoClosingReg, &hoConnReg);
	ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	Union1(hoTransReg, &hoTransReg);
	Connection(hoTransReg, &hoConnReg);
	Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);
	SelectShape(hoIntersectionReg, &hoErrReg, "area", "and", 20, 99999999);
	CountObj(hoErrReg, &htNum);
	for (int i = 0; i < htNum; i++)
	{
		SelectObj(hoErrReg, &hoSelReg, i + 1);

		Intensity(hoSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoSelReg, &htArea, &htRow, &htCol);

		if (htMean > htMeanOri + htDevOri)
		{
			if (htArea >= Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio)
			{
				GetErrResult(0, LB_ET_WHITE, hoSelReg, sCheckResult, Cfgdata.bIsComPressCheck);
			}
		}
		else
		{
			if (htArea >= Cfgdata.dMinBlackArea / (m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(0, LB_ET_BLACK, hoSelReg, sCheckResult, Cfgdata.bIsComPressCheck);
			}
		}

	}
	m_hoErrUnion = hoErrReg;
	return m_sStatus;
}
cv::Mat CCheck::HObject2Mat(HObject &Hobj)
{
	HTuple htCh;
	HString cType;
	cv::Mat Image;
	ConvertImageType(Hobj, &Hobj, "byte");
	CountChannels(Hobj, &htCh);
	Hlong wid = 0;
	Hlong hgt = 0;
	if (htCh[0].I() == 1)
	{
		HImage hImg(Hobj);
		void *ptr = hImg.GetImagePointer1(&cType, &wid, &hgt);//GetImagePointer1(Hobj, &ptr, &cType, &wid, &hgt);
		int W = wid;
		int H = hgt;
		Image.create(H, W, CV_8UC1);
		unsigned char *pdata = static_cast<unsigned char *>(ptr);
		memcpy(Image.data, pdata, W*H);
	}
	else if (htCh[0].I() == 3)
	{
		void *Rptr;
		void *Gptr;
		void *Bptr;
		HImage hImg(Hobj);
		hImg.GetImagePointer3(&Rptr, &Gptr, &Bptr, &cType, &wid, &hgt);
		int W = wid;
		int H = hgt;
		Image.create(H, W, CV_8UC3);
		vector<cv::Mat> VecM(3);
		VecM[0].create(H, W, CV_8UC1);
		VecM[1].create(H, W, CV_8UC1);
		VecM[2].create(H, W, CV_8UC1);
		unsigned char *R = (unsigned char *)Rptr;
		unsigned char *G = (unsigned char *)Gptr;
		unsigned char *B = (unsigned char *)Bptr;
		memcpy(VecM[2].data, R, W*H);
		memcpy(VecM[1].data, G, W*H);
		memcpy(VecM[0].data, B, W*H);
		cv::merge(VecM, Image);
	}
	return Image;
}
HObject CCheck::Mat2HObject(cv::Mat &image)
{
	HObject Hobj = HObject();
	int hgt = image.rows;
	int wid = image.cols;
	int i;
	//	CV_8UC3
	if (image.type() == CV_8UC3)
	{
		vector<Mat> imgchannel;
		split(image, imgchannel);
		Mat imgB = imgchannel[0];
		Mat imgG = imgchannel[1];
		Mat imgR = imgchannel[2];
		uchar* dataR = new uchar[hgt*wid];
		uchar* dataG = new uchar[hgt*wid];
		uchar* dataB = new uchar[hgt*wid];
		for (i = 0; i < hgt; i++)
		{
			memcpy(dataR + wid * i, imgR.data + imgR.step*i, wid);
			memcpy(dataG + wid * i, imgG.data + imgG.step*i, wid);
			memcpy(dataB + wid * i, imgB.data + imgB.step*i, wid);
		}
		GenImage3(&Hobj, "byte", wid, hgt, (Hlong)dataR, (Hlong)dataG, (Hlong)dataB);
		delete[]dataR;
		delete[]dataG;
		delete[]dataB;
		dataR = NULL;
		dataG = NULL;
		dataB = NULL;
	}
	//	CV_8UCU1
	else if (image.type() == CV_8UC1)
	{
		uchar* data = new uchar[hgt*wid];
		for (i = 0; i < hgt; i++)
			memcpy(data + wid * i, image.data + image.step*i, wid);
		GenImage1(&Hobj, "byte", wid, hgt, (Hlong)data);
		delete[] data;
		data = NULL;
	}
	return Hobj;
}

cv::Mat CCheck::HImageToIplImage(HObject &Hobj)
{
	//get_grayval(Image : : Row, Column : Grayval)

	cv::Mat pImage;
	HTuple htChannels;
	HTuple     width, height;
	width = height = 0;
	//????????  
	ConvertImageType(Hobj, &Hobj, "byte");
	CountChannels(Hobj, &htChannels);
	HTuple cType;
	HTuple grayVal;

	if (htChannels.I() == 1)
	{
		GetImageSize(Hobj, &width, &height);

		pImage = cv::Mat(height, width, CV_8UC1);
		pImage = cv::Mat::zeros(height, width, CV_8UC1);

		for (int i = 0; i < height.I(); ++i)
		{
			for (int j = 0; j < width.I(); ++j)
			{
				GetGrayval(Hobj, i, j, &grayVal);
				pImage.at<uchar>(i, j) = (uchar)grayVal.I();
			}

		}

	}
	else if (htChannels.I() == 3)
	{
		GetImageSize(Hobj, &width, &height);
		pImage = cv::Mat(height, width, CV_8UC3);
		for (int row = 0; row < height.I(); row++)
		{
			for (int col = 0; col < width.I(); col++)
			{
				GetGrayval(Hobj, row, col, &grayVal);

				pImage.at<uchar>(row, col * 3) = (uchar)grayVal[2].I();
				pImage.at<uchar>(row, col * 3 + 1) = (uchar)grayVal[1].I();
				pImage.at<uchar>(row, col * 3 + 2) = (uchar)grayVal[0].I();

			}
		}

	}

	return pImage;
}
//?ÔøΩÔøΩ?????????????ÔøΩÔøΩ?ÔøΩÔøΩ??
BOOL   CCheck::JudgeRegionInCam(HObject hoImage, HObject  hoReduceImage, HTuple  hvMergeRegionDev, HTuple hvTop, HTuple  hvLeft, HTuple hvBottom, HTuple hvRight,
	vector<s_ImagePixelRange> vecnImageWidthPixel, vector<HObject>& vecReducedImge)
{
	HTuple hvTimeStart, hvTimeEnd;
	CountTime(hvTimeStart, hvTimeEnd, "JudgeRegionInCam1");
	vecReducedImge.clear();
	HObject   hoCamRegion;
	GenEmptyObj(&hoCamRegion);
	HObject   hoBlockRegion;
	GenEmptyObj(&hoBlockRegion);
	if (vecnImageWidthPixel.size() == 1)
	{
		vecReducedImge.push_back(hoReduceImage);
		return TRUE;
	}
	//  [4/12/2023 zhaoliang]????ÔøΩÔøΩ—πÔøΩÔøΩÔøΩÔøΩÔø??????????????
	m_vecsOriImage.clear();
	s_CheckImage sCheckImage;
	HTuple hvMean, hvDev;
	for (int i = 0; i < vecnImageWidthPixel.size(); i++)
	{
		CountTime(hvTimeStart, hvTimeEnd, "JudgeRegionInCam2");
		HObject hoTempCamRegion, hoInter, hoTempReducedImage, hoBlockRegion, hoBlockInter;
		GenEmptyObj(&hoTempCamRegion);
		GenEmptyObj(&hoInter);
		GenEmptyObj(&hoTempReducedImage);
		GenEmptyObj(&hoBlockInter);
		GenEmptyObj(&hoBlockRegion);
		GenRectangle1(&hoTempCamRegion, hvTop, vecnImageWidthPixel[i].nMin, hvBottom, vecnImageWidthPixel[i].nMax);
		Intersection(hoReduceImage, hoTempCamRegion, &hoInter);

		sCheckImage.hoCheckImage = hoInter;
		if (m_CfgData.bIsComPressCheck)
		{
			//ZoomRegion(hoInter, &sCheckImage.hoCheckImage, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
			Intensity(sCheckImage.hoCheckImage, hoImage, &hvMean, &hvDev);
			ZoomRegion(hoInter, &sCheckImage.hoCheckImage, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
		}
		else
		{
			//sCheckImage.hoCheckImage = hoInter;
			Intensity(sCheckImage.hoCheckImage, m_hWorkStationImage, &hvMean, &hvDev);
		}
		//Intensity(sCheckImage.hoCheckImage, m_hWorkStationImage, &hvMean, &hvDev);
		sCheckImage.dGrayMean = hvMean[0].D();
		sCheckImage.dDev = hvDev[0].D();
		m_vecsOriImage.push_back(sCheckImage);

		CountTime(hvTimeStart, hvTimeEnd, "JudgeRegionInCam3");

		if (hvMergeRegionDev != 0)
		{
			HObject hoTempBlockRegion;
			GenEmptyObj(&hoTempBlockRegion);
			if (i == 0)
			{
				GenRectangle1(&hoTempBlockRegion, hvTop, vecnImageWidthPixel[i].nMax - 10, hvBottom, vecnImageWidthPixel[i].nMax + 10);
			}
			else
			{
				GenRectangle1(&hoTempBlockRegion, hvTop, vecnImageWidthPixel[i - 1].nMax - 10, hvBottom, vecnImageWidthPixel[i - 1].nMax + 10);
			}
			HTuple   hvBlockMean, hvBlockDev;
			Intensity(hoTempBlockRegion, hoImage, &hvBlockMean, &hvBlockDev);
			if (hvBlockDev >= hvMergeRegionDev)
			{
				Union2(hoBlockRegion, hoTempBlockRegion, &hoBlockRegion);
			}
			Intersection(hoInter, hoBlockRegion, &hoBlockInter);
			Difference(hoInter, hoBlockRegion, &hoInter);
		}
		CountTime(hvTimeStart, hvTimeEnd, "JudgeRegionInCam4");
		HTuple  hvArea, hvRow, hvCol;
		AreaCenter(hoInter, &hvArea, &hvRow, &hvCol);
		if (hvArea[0].D() > 0)
		{
			ReduceDomain(hoImage, hoInter, &hoTempReducedImage);
			vecReducedImge.push_back(hoTempReducedImage);
		}
		CountTime(hvTimeStart, hvTimeEnd, "JudgeRegionInCam5");
	}
	return    TRUE;
}
void CCheck::ErosionRegion(HObject hoReg, HObject &hoErsionReg)
{
	HTuple hvRow1, hvCol1, hvRow2, hvCol2;
	if (m_CfgData.bIsComPressCheck)
	{
		SmallestRectangle1(hoReg, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
		GenRectangle1(&hoErsionReg, hvRow1, hvCol1 + (int(m_sAutoExtParam.nLErosion*m_CfgData.dComPressRatio) / 2 * 2 + 1),
			hvRow2, hvCol2 - (int(m_sAutoExtParam.nRErosion*m_CfgData.dComPressRatio) / 2 * 2 + 1));
	}
	else
	{
		HTuple hvRow1, hvCol1, hvRow2, hvCol2;
		SmallestRectangle1(hoReg, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
		GenRectangle1(&hoErsionReg, hvRow1, hvCol1 + m_sAutoExtParam.nLErosion, hvRow2, hvCol2 - m_sAutoExtParam.nRErosion);
	}
}

void CCheck::CheckImageOverLapRegionGay(HObject hoImageZoom, vector<int> vc_OverLap, s_AlgCheckOutputParam* sAlgCheckOutputResult)
{
	try
	{
		HTuple hvImageWid, hvImageHei, hvMeanLeft, hvDevLeft, hvMeanRight, hvDevRight;
		GetImageSize(hoImageZoom, &hvImageWid, &hvImageHei);
		for (int i = 0; i < vc_OverLap.size(); i++)
		{
			HObject hoTmpRegLeft, hoTmpRegRight;
			GenRectangle1(&hoTmpRegLeft, 0, MAX(0, vc_OverLap[i] - 15), hvImageHei, MIN(vc_OverLap[i], hvImageWid[0].D()));
			GenRectangle1(&hoTmpRegRight, 0, MAX(0, vc_OverLap[i]), hvImageHei, MIN(vc_OverLap[i] + 15, hvImageWid[0].D()));
			//ZoomRegion(hoTmpRegLeft, &hoTmpRegLeft, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio);
			//ZoomRegion(hoTmpRegRight, &hoTmpRegRight, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio);
			Intensity(hoTmpRegLeft, hoImageZoom, &hvMeanLeft, &hvDevLeft);
			Intensity(hoTmpRegRight, hoImageZoom, &hvMeanRight, &hvDevRight);
			sAlgCheckOutputResult->sCheckResult.vecSplitPos.push_back(hvMeanLeft[0].D());
			sAlgCheckOutputResult->sCheckResult.vecSplitPos.push_back(hvMeanRight[0].D());
		}
		vector<int> vc_OverLapAll;
		vc_OverLapAll.push_back(0);
		for (int i = 0; i < vc_OverLap.size(); i++)
			vc_OverLapAll.push_back(vc_OverLap.at(i));
		vc_OverLapAll.push_back(hvImageWid[0].I());
		for (int i = 0; i < vc_OverLapAll.size() - 1; i++)
		{
			HObject hoImageAll;
			GenRectangle1(&hoImageAll, 0, vc_OverLapAll.at(i), hvImageHei / 10, vc_OverLapAll.at(i + 1));
			HTuple hvMin, hvMax, hvRange;
			MinMaxGray(hoImageAll, hoImageZoom, 0, &hvMin, &hvMax, &hvRange);
			Intensity(hoImageAll, hoImageZoom, &hvMeanRight, &hvDevRight);
			s_ResultData sResultData;
			sResultData.dValue = hvMax[0].D();
			sResultData.dValuePixel = hvMin[0].D();
			sResultData.nMapIndex = hvMeanRight[0].D();
			sAlgCheckOutputResult->sCheckResult.sMeasureInfo.vecZBMeasureInfo.push_back(sResultData);
		}
	}
	catch (...)
	{
		sAlgCheckOutputResult->sCheckResult.vecSplitPos.clear();
		return;
	}
}

//ZhangD 5/27/2023
void CCheck::MutiLocalCheckStart(HObject hoImage/*list<s_HalconImageInfo> lstHalconImage*/, s_AlgInitParam sAlgInitParam, int nZoomFactor)
{
	HTuple hvTimeStart,hvTimeEnd;
	vector<HObject> vc_Image;
	vector<int> vc_nOverLap;
	vc_Image.push_back(hoImage);
	if (m_nLeft == -1 || m_nRight == -1)
		return;
	CountTime(hvTimeStart, hvTimeEnd, "--???????2");
	if (m_CfgData.bIsCheckWhite && m_CfgData.dDynWhite != 0)
		m_MutiLocalThreshCheckAllLight.CheckStart(vc_Image, m_vcnMergeLinePos, m_CfgData.nMergeRegionDev, TRUE, m_nLeft, m_nRight, m_CfgData.dDynWhite, TRUE, nZoomFactor);
	CountTime(hvTimeStart, hvTimeEnd, "--???????3");
	if (m_CfgData.bIsCheckBlack && m_CfgData.dDynBlack != 0)
		m_MutiLocalThreshCheckAllDark.CheckStart(vc_Image, m_vcnMergeLinePos, m_CfgData.nMergeRegionDev,TRUE, m_nLeft, m_nRight, m_CfgData.dDynBlack, FALSE, nZoomFactor);
	CountTime(hvTimeStart, hvTimeEnd, "--???????4");
}

void CCheck::MutiLocalCheckEnd(HObject &hoLightOut, HObject &hoDarkOut)
{
	GenEmptyObj(&hoLightOut);
	GenEmptyObj(&hoDarkOut);
	if (m_CfgData.bIsCheckWhite && m_CfgData.dDynWhite != 0)
		hoLightOut = m_MutiLocalThreshCheckAllLight.CheckEnd();
	if (m_CfgData.bIsCheckBlack && m_CfgData.dDynBlack != 0)
		hoDarkOut = m_MutiLocalThreshCheckAllDark.CheckEnd();
	if (m_nAppType != 1)
	{
		//int nHeight = m_sAlgInitParam.lstImageInfo.begin()->nHeight * m_sAutoExtParam.dRatio;
		//MirrorRegion(hoLightOut, &hoLightOut, "row", HTuple(nHeight));
		//MirrorRegion(hoDarkOut, &hoDarkOut, "row", HTuple(nHeight));
	}
	return;
}

s_Status CCheck::MeargeCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	//ZhangD 5/27/2023
	HTuple hvTimeAllStart, hvTimeAllEnd;
	CountTime(hvTimeAllStart, hvTimeAllEnd, "-------------------????-------------------", TRUE);
	CString str = m_strTaskPath;
	CString strTime;
	HTuple hTimeStart1, hTimeCount1, hTimeStart0, hTimeCount0;
	CountSeconds(&hTimeStart1);
	CountSeconds(&hTimeStart0);
	m_dCurImageCol = 0;
	m_nFrameIndex++;

	vector<s_CamCheckResult> vecsCamCheckResult;
	list<s_HalconImageInfo>::iterator itsHalconImage;
	list<s_StationImageInfo>::iterator itsStatImage;
	list<s_AlgImageInfo>::const_iterator itAlgImageInfo;
	list<s_OverLapRange>::iterator itOverLap;
	itsHalconImage = lstHalconImage.begin();
	itsStatImage = m_sAlgInitParam.lstImageInfo.begin();
	itAlgImageInfo = sAlgCheckInputParam.lstsAlgImageInfo.begin();

	if (m_nAppType == 1)
	{
		char cValue[1000];
		GetPrivateProfileString("???????????", "????????", "100", cValue, 100, "D:\\TmkMvSys64_LD\\SysConfig\\SysConfig.ini");
		m_strCurNumber = cValue;
		GetPrivateProfileString("???????????", "???????", "-1000", cValue, 100, m_strProductPath);
		m_strPreNumber = cValue;
		if (m_strCurNumber.Compare(m_strPreNumber) != 0)
		{
			m_strPreNumber = m_strCurNumber;
			WritePrivateProfileString("???????????", "???????", m_strPreNumber, m_strProductPath);
			m_bFirst = TRUE;
		}
	}
	for (; itsHalconImage != lstHalconImage.end(); itsHalconImage++, itsStatImage++, itAlgImageInfo++)
	{
		m_dResolutionH = itsStatImage->dResolutionH;
		m_dResolutionV = itsStatImage->dResolutionV;
		m_dResolution = sqrt(m_dResolutionH*m_dResolutionV);
		//?ÔøΩÔøΩ?????????????????
		if (itAlgImageInfo->nBits == 24)
		{
			if (itAlgImageInfo->pImageR == NULL
				|| itAlgImageInfo->pImageG == NULL
				|| itAlgImageInfo->pImageB == NULL)
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
				return m_sStatus;
			}
		}
		else if (itAlgImageInfo->nBits == 8)
		{

			if (itAlgImageInfo->pImageData == NULL)
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
				return m_sStatus;
			}
		}
		else
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "???????????ÔøΩÔøΩ??????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
			return m_sStatus;
		}
		break;
	}

	HTuple hvTimeStart, hvTimeEnd;
	//????????
	if (lstHalconImage.size() > 0)
	{
		//  [11/1/2017 zhaoliang]????????
		HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
		HObject hoReduceImage, hoExtRegion, hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HTuple	htW, htH, htNum, htMean, htDev;

		CountTime(hvTimeStart, hvTimeEnd, "∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????");
		CountSeconds(&hTimeStart1);
		m_pImageDataSys = sAlgCheckOutputResult->sAlgImageInfo.pImageData;
		if (m_nAppType == 1)
		{
			MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &m_hWorkStationImage);
		}
		else
		{
			MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &m_hWorkStationImage);
		}
		if (m_nAppType == 4)
		{
			MirrorImage(m_hWorkStationImage, &m_hWorkStationImage, "row");
		}
		CountTime(hvTimeStart, hvTimeEnd, "∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????");
	
		CountSeconds(&hTimeCount1);
		hTimeCount1 -= hTimeStart1;
		GetImageSize(m_hWorkStationImage, &htW, &htH);
		HObject hoZoomImage;
		GenEmptyObj(&hoZoomImage);
		GenEmptyObj(&hoExtRegion);
	
		if (m_sAutoExtParam.bIsAutoExt)
		{
			CountTime(hvTimeStart, hvTimeEnd, "?????????");
			s_CheckResult    sCheckResult;
			CountSeconds(&hTimeStart1);
			//HObject hoImageShort;
			if (m_CfgData.bIsComPressCheck)
			{
				ZoomImageFactor(m_hWorkStationImage, &hoZoomImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "constant");
			}
			else
			{
				hoZoomImage = m_hWorkStationImage;
			}
			//ZoomImageFactor(hoZoomImage, &hoImageShort, 1, 1.0 / 8, "nearest_neighbor");
			if (sAlgCheckInputParam.OperateFlag == OF_DoNothing)
			{
				CheckImageOverLapRegionGay(hoZoomImage, m_vcnMergeLinePos, sAlgCheckOutputResult);
				return m_sStatus;
			}
			CountTime(hvTimeStart, hvTimeEnd, "??????????");
			
			
			if (m_bFirstCheck == TRUE)
			{
				m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion, TRUE);
				m_bFirstCheck = FALSE;
			}
			//  [1/6/2024 zhaoliang]?ÔøΩÔøΩ???????????
			if(m_CfgData.bMultiThread)
			{
				MutiLocalCheckStart(hoZoomImage, m_sAlgInitParam, 1.0 / m_sAutoExtParam.dRatio);
				CountTime(hvTimeStart, hvTimeEnd, "???????????", TRUE);
			}
			
			CountTime(hvTimeStart, hvTimeEnd, "????????");
			m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion, TRUE);
			//ZoomRegion(hoExtRegion, &hoExtRegion, 1, 8);
			CountTime(hvTimeStart, hvTimeEnd, "?????????");
			
			if (m_sStatus.nErrorType != 0)
			{
				m_rcCheckReg.top = 0;
				m_rcCheckReg.bottom = 0;
				m_rcCheckReg.left = 0;
				m_rcCheckReg.right = 0;

				//  [2/28/2019 zhaoliang]?????? ??????????
				if (0)
				{
					CString str;
					int nWidthPixel;
					if (m_CfgData.bIsComPressCheck)
					{
						nWidthPixel = m_sAutoExtParam.nProductWidth / m_sAlgInitParam.lstImageInfo.begin()->dResolutionH * 10 * m_CfgData.dComPressRatio;
					}
					else
					{
						nWidthPixel = m_sAutoExtParam.nProductWidth / m_sAlgInitParam.lstImageInfo.begin()->dResolutionH * 10;
					}

					list<s_HalconImageInfo>::iterator itsHalconImageInfo;
					itsHalconImageInfo = lstHalconImage.begin();
					for (; itsHalconImageInfo != lstHalconImage.end(); itsHalconImageInfo++)
					{
						str.Format("D://Frame%d-Width(%d)-%d.bmp", m_nFrameIndex, nWidthPixel, itsHalconImageInfo->nImageInCameraID);
						WriteImage(itsHalconImageInfo->ho_Image, "bmp", 0, HTuple(str));
					}
					str.Format("D://Frame%d-Width(%d).bmp", m_nFrameIndex, nWidthPixel);
					WriteImage(hoZoomImage, "bmp", 0, HTuple(str));
					str.Format("D://Frame%d-Width(%d)-Ext.hobj", m_nFrameIndex, nWidthPixel);
					WriteObject(hoExtRegion, HTuple(str));

				}
				HTuple htRegNum;
				HObject hoTmp;
				CountObj(hoExtRegion, &htRegNum);
				if (htRegNum == 0)
				{
					ErosionRegion(m_hWorkStationImage, hoTmp);
					if (m_nProductType == 2 && m_nClassfiyMethod == 2)
					{
						GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
					}
					else
					{
						GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
					}

					//  [6/8/2017 zhaoliang] ?????????????? ???????????
					sCheckResult.lstErrorInfo.sort(Comp);

					// ???????????????	
					if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
					{
						sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
						sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
					}
					return m_sStatus;
				}
				else
				{

					if (m_CfgData.bIsComPressCheck)
					{
						ZoomRegion(hoExtRegion, &hoTmp, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
						//WriteObject(hoTmp,"D://hoTmp.hobj");
						GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
					}
					else
					{
						GetErrResult(0, LB_ET_WIDTH, hoExtRegion, sCheckResult);
					}
				}
			}
			else
			{
				//  [2/14/2019 zhaoliang]???????????????
				HTuple htRow1, htRow2, htCol1, htCol2;
				SmallestRectangle1(hoExtRegion, &htRow1, &htCol1, &htRow2, &htCol2);
				if (m_CfgData.bIsComPressCheck)
				{
					m_rcCheckReg.left = htCol1[0].L() / m_CfgData.dComPressRatio;
					m_rcCheckReg.right = htCol2[0].L() / m_CfgData.dComPressRatio;
					m_rcCheckReg.top = htRow1[0].L() / m_CfgData.dComPressRatio;
					m_rcCheckReg.bottom = htRow2[0].L() / m_CfgData.dComPressRatio;
				}
				else
				{
					m_rcCheckReg.top = htRow1[0].L();
					m_rcCheckReg.bottom = htRow2[0].L();
					m_rcCheckReg.left = htCol1[0].L();
					m_rcCheckReg.right = htCol2[0].L();
				}
			}
			//  [4/20/2023 zl]?????ÔøΩÔøΩ?????????????
			ErosionRegion(hoExtRegion,m_hoAutoExtReg);

			CountTime(hvTimeStart, hvTimeEnd, "?????ÔøΩÔøΩ????", FALSE);
			
			//  [5/29/2023 zhaoliang]?????????????????????? ???????????
			if (m_sClientName == "???????")
			{
				double dTemp = (m_rcCheckReg.right - m_rcCheckReg.left)* m_dResolutionH;
				if ((m_rcCheckReg.right - m_rcCheckReg.left)* m_dResolutionH < 1000 && m_bFirst)
				{
					m_bSmallWidthProduct = TRUE;
					m_CfgData.dToleranceWhite = m_CfgData.dToleranceWhite + 15;
					m_CfgData.dToleranceBlack = m_CfgData.dToleranceBlack + 15;
					if (m_bStationHole)
					{
						m_CfgData.dToleranceWhite = m_CfgData.dToleranceWhite + 20;
					}
					m_bFirst = FALSE;
				}
				if (1000 <= (m_rcCheckReg.right - m_rcCheckReg.left)* m_dResolutionH && m_bFirst)
				{
					m_bSmallWidthProduct = FALSE;
					m_bFirst = FALSE;
				}
			}
			else
			{
				m_bSmallWidthProduct = FALSE;
				m_bFirst = FALSE;
			}
			
			
			ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
			CountTime(hvTimeStart, hvTimeEnd, "???????", FALSE);

			//WriteObject(hoReduceImage, "D://hoReduceImage.hobj");

			//  [7/2/2023 zhaoliang]???????????????????????2???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
			if (m_eOperateFlag != OF_Train)
			{
				if (m_CfgData.nCheckMode == 0 || m_CfgData.nCheckMode == 3)
				{
					CountSeconds(&hTimeStart1);
					m_bLeftRegionIsEmpty = FALSE;
					m_bRightRegionIsEmpty = FALSE;
					HTuple   hvTop, hvBottom, hvLeft, hvRight;
					HObject  hoLeftCheckRegion, hoReducedImage, hoRightCheckRegion, hoLeftEdgeReducedImage, hoRightEdgeReducedImage;
					GenEmptyObj(&hoLeftCheckRegion);
					GenEmptyObj(&hoRightCheckRegion);
					GenEmptyObj(&hoReducedImage);
					vector<HObject>   vecReducedImge;
					vecReducedImge.clear();

					SmallestRectangle1(m_hoAutoExtReg, &hvTop, &hvLeft, &hvBottom, &hvRight);
					JudgeRegionInCam(hoZoomImage, hoReduceImage, m_CfgData.nMergeRegionDev, hvTop, hvLeft, hvBottom, hvRight,
						m_vecnImageWidthPixel, vecReducedImge);
	
					//  [11/15/2022 zhaoliang]?????????????ÔøΩÔøΩ? ??????????????????????????????????
					m_vecReducedImge = vecReducedImge;
					CountTime(hvTimeStart, hvTimeEnd, "???????", FALSE);
					GrayCheck(hoZoomImage, hoReduceImage, vecReducedImge,
						hoLeftEdgeReducedImage, hoRightEdgeReducedImage, m_CfgData, sCheckResult);
					CountTime(hvTimeStart, hvTimeEnd, "?????????", FALSE);
					CountSeconds(&hTimeCount1);
					hTimeCount1 -= hTimeStart1;
				}
				else if (m_CfgData.nCheckMode == 1)
				{
					DerivateCheck(hoReduceImage, m_CfgData, sCheckResult);
				}
				else if (m_CfgData.nCheckMode == 2)
				{
					FFTCheck(hoReduceImage, m_CfgData, sCheckResult);
				}
				if (m_nProductType == 1)
				{
					if (m_CfgData.bIsCheckSilk)
					{
						CountSeconds(&hTimeStart1);
						CheckSilk(hoReduceImage, m_CfgData, sCheckResult);
						//  [11/23/2017 zhaoliang] ?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??					
						CountSeconds(&hTimeCount1);
						hTimeCount1 -= hTimeStart1;
						if (AlGDEBUG)
						{
							strTime.Format("??????????%.2fms", hTimeCount1[0].D() * 1000);
							m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
						}
						CountTime(hvTimeStart, hvTimeEnd, "?????????", FALSE);
					}
				}
				
				//  [6/8/2017 zhaoliang] ??????????????
				sCheckResult.lstErrorInfo.sort(Comp);

				//???????????????
				sCheckResult.dWidth = m_rcCheckReg.right - m_rcCheckReg.left;

				if (sCheckResult.lstErrorInfo.size() > m_CfgData.nMaxErrNum)
				{
					sCheckResult.lstErrorInfo.resize(m_CfgData.nMaxErrNum);
					sCheckResult.nErrorCount = m_CfgData.nMaxErrNum;
				}

				// ???????????????	
				if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
				{
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
				}
				else
				{
					list<s_sErrorInfo>::iterator it1 = sAlgCheckOutputResult->sCheckResult.lstErrorInfo.begin();
					++it1;
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo.splice(it1, sCheckResult.lstErrorInfo);
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sAlgCheckOutputResult->sCheckResult.lstErrorInfo.size();
				}
			}
		}
		else
		{
			CountTime(hvTimeStart, hvTimeEnd, "???????", FALSE);
			//  [11/1/2017 zhaoliang]????????ÔøΩÔøΩ??
			std::list<s_AlgRegion>::iterator itAlgReg;
			itAlgReg = m_lstAlgRegion.begin();
			for (; itAlgReg != m_lstAlgRegion.end(); itAlgReg++)
			{
				s_CheckResult    sCheckResult;

				HObject hoMirReg;
				HTuple hv_ImgWidth, hv_ImgHeight;
				GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
				/*if(m_nAppType==1)
				{
				MirrorRegion(itAlgReg->sRegionProperty.hRegion,&hoMirReg,"row",hv_ImgHeight);
				}
				else*/
				{
					hoMirReg = itAlgReg->sRegionProperty.hRegion;
				}

				HTuple htRow1, htRow2, htCol1, htCol2;
				SmallestRectangle1(hoMirReg, &htRow1, &htCol1, &htRow2, &htCol2);
				m_rcCheckReg.top = htRow1[0].L();
				m_rcCheckReg.bottom = htRow2[0].L();
				m_rcCheckReg.left = htCol1[0].L();
				m_rcCheckReg.right = htCol2[0].L();

				//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
				//WriteObject(hoMirReg,"D://hoMirReg.hobj");

				ReduceDomain(m_hWorkStationImage, hoMirReg, &hoReduceImage);

				if (itAlgReg->sTagCfgData.bIsComPressCheck)
				{
					ZoomImageFactor(hoReduceImage, &hoReduceImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");

				}

				HObject hoErrUnion;
				//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
				if (itAlgReg->sTagCfgData.nCheckMode == 0)
				{
					if (m_DeviceHandle.TupleLength() > 0)
					{
						ActivateComputeDevice(m_DeviceHandle);
						MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
						DeactivateComputeDevice(m_DeviceHandle);
					}
					else
					{
						MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
					}
					GrayCheck(hoMeanLow, *itAlgReg, sCheckResult);

				}
				else if (itAlgReg->sTagCfgData.nCheckMode == 1)//??????
				{
					DerivateCheck(hoReduceImage, *itAlgReg, sCheckResult);

				}
				else if (itAlgReg->sTagCfgData.nCheckMode == 2) //?????
				{
					FFTCheck(hoReduceImage, *itAlgReg, sCheckResult);
				};

				if (itAlgReg->sTagCfgData.bIsCheckSilk)
				{
					//  [11/23/2017 zhaoliang] ?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
					//???????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
					HObject hoLine, hoSelectedXLD, hoObjectSeL, hoLineErr;
					HTuple hvLineNum, hvRow, hv_Col;
					HObject HoDomain, hoErosion, hoAmp, hoRegionHysteresis, hoConnectedRegions, hoSelectedRegions;
					if (itAlgReg->sTagCfgData.nCheckMode != 0)
					{
						if (m_DeviceHandle.TupleLength() > 0)
						{
							ActivateComputeDevice(m_DeviceHandle);
							MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
							DeactivateComputeDevice(m_DeviceHandle);
						}
						else
						{
							MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
						}

					}

					if (m_DeviceHandle.TupleLength() > 0)
					{
						ActivateComputeDevice(m_DeviceHandle);
						SobelAmp(hoMeanLow, &hoAmp, "sum_abs", 3);
						DeactivateComputeDevice(m_DeviceHandle);
					}
					else
					{
						SobelAmp(hoMeanLow, &hoAmp, "sum_abs", 3);
					}
					HysteresisThreshold(hoAmp, &hoRegionHysteresis, itAlgReg->sTagCfgData.nLineThreshLow, itAlgReg->sTagCfgData.nLineThreshHigh, 10);
					ClosingCircle(hoRegionHysteresis, &hoRegionHysteresis, 1.5);
					//???ÔøΩÔøΩ?????ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ??ÔøΩÔøΩ??
					DilationRectangle1(m_hoErrUnion, &m_hoErrUnion, 3, 3);
					Difference(hoRegionHysteresis, m_hoErrUnion, &hoRegionHysteresis);
					//???????????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ???ÔøΩÔøΩ????????
					HObject hoNoCheckRegion;
					if (itAlgReg->sTagCfgData.bIsComPressCheck)
					{
						GenRectangle1(&hoNoCheckRegion, 0, (htW / 2 - 50)*itAlgReg->sTagCfgData.dComPressRatio, (htH - 1)*itAlgReg->sTagCfgData.dComPressRatio,
							(htW / 2 + 50)*itAlgReg->sTagCfgData.dComPressRatio);
					}
					else
					{
						GenRectangle1(&hoNoCheckRegion, 0, htW / 2 - 50, htH - 1, htW / 2 + 50);
					}

					Difference(hoRegionHysteresis, hoNoCheckRegion, &hoRegionHysteresis);
					GetDomain(hoReduceImage, &HoDomain);
					ErosionRectangle1(HoDomain, &hoErosion, 11, 11);
					Intersection(hoRegionHysteresis, hoErosion, &hoRegionHysteresis);
					Connection(hoRegionHysteresis, &hoConnectedRegions);
					if (itAlgReg->sTagCfgData.bIsComPressCheck)
					{
						SelectShape(hoConnectedRegions, &hoSelectedRegions, "ra", "and", itAlgReg->sTagCfgData.dLineLength / m_dResolution * itAlgReg->sTagCfgData.dComPressRatio, 99999);
					}
					else
					{
						SelectShape(hoConnectedRegions, &hoSelectedRegions, "ra", "and", itAlgReg->sTagCfgData.dLineLength / m_dResolution, 99999);
					}
					CountObj(hoSelectedRegions, &hvLineNum);
					for (int i = 0; i < hvLineNum; i++)
					{
						SelectObj(hoSelectedRegions, &hoObjectSeL, i + 1);
						GetErrResult(itAlgReg->sRegionProperty.nROIIndex, LB_ET_LINE, hoObjectSeL, sCheckResult, itAlgReg->sTagCfgData.bIsComPressCheck);
					}
				}


				//  [6/8/2017 zhaoliang] ?????????????? ???????????
				sCheckResult.lstErrorInfo.sort(Comp);

				if (sCheckResult.lstErrorInfo.size() > itAlgReg->sTagCfgData.nMaxErrNum)
				{
					sCheckResult.lstErrorInfo.resize(itAlgReg->sTagCfgData.nMaxErrNum);
					sCheckResult.nErrorCount = itAlgReg->sTagCfgData.nMaxErrNum;
				}

				// ???????????????	
				if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
				{
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
				}
				else
				{
					list<s_sErrorInfo>::iterator it1 = sAlgCheckOutputResult->sCheckResult.lstErrorInfo.begin();
					++it1;
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo.splice(it1, sCheckResult.lstErrorInfo);
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sAlgCheckOutputResult->sCheckResult.lstErrorInfo.size();
				}
			}
			CountTime(hvTimeStart, hvTimeEnd, "?????????", FALSE);
		}
			

		CountTime(hvTimeStart, hvTimeEnd, "??????????", FALSE);
		//??????????????????
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.sort(Comp);
		CountTime(hvTimeStart, hvTimeEnd, "????????????", FALSE);
		//  [1/11/2024 zhaoliang]
		if (m_sImageProc.bIsSendImage2Sys)
		{
			if (lstHalconImage.size() > 1)
			{
				//????????????
				HTuple htChannelNum;

				CountChannels(m_hWorkStationImage, &htChannelNum);
				//????ÔøΩÔøΩ
				if (m_bStationHole)
				{

				}
				//  [3/13/2023 zhaoliang]?????????????
				if (m_EnhancdeDispay || m_sImageProc.bSendHDRImage)
				{
					CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????", FALSE);
					if (m_sImageProc.nHDRProType == 0)//ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????
					{
						if (sAlgCheckOutputResult->sCheckResult.lstErrorInfo.size() > 0)
						{
							HObject hoReduceLight, hoReduceDark, hoCheckRegion;
							Intersection(m_hoLightErr, m_hoFinalErr, &m_hoLightErr);
							Intersection(m_hoDarkErr, m_hoFinalErr, &m_hoDarkErr);
							DilationCircle(m_hoLightErr, &m_hoLightErr, 2.5);
							DilationCircle(m_hoDarkErr, &m_hoDarkErr, 2.5);
							ReduceDomain(m_hWorkStationImage, m_hoLightErr, &hoReduceLight);
							ScaleImage(hoReduceLight, &hoReduceLight, m_sImageProc.dErrEnFactor, 0);
							ReduceDomain(m_hWorkStationImage, m_hoDarkErr, &hoReduceDark);
							ScaleImage(hoReduceDark, &hoReduceDark, 1 / m_sImageProc.dErrEnFactor, 0);
							OverpaintGray(m_hWorkStationImage, hoReduceLight);
							OverpaintGray(m_hWorkStationImage, hoReduceDark);
						}
					}
					else if (m_sImageProc.nHDRProType == 1)//?????????
					{
						MeanImage(m_hWorkStationImage, &m_hWorkStationImage, 3, 3);
						Emphasize(m_hWorkStationImage, &m_hWorkStationImage, m_sImageProc.nEnMaskSize, m_sImageProc.nEnMaskSize, m_sImageProc.dEnFactor);
					}
					else if (m_sImageProc.nHDRProType == 2)//?????ÔøΩÔøΩ???????
					{
						ImageCorrForNonuniformity(m_hWorkStationImage);
					}
					CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????", FALSE);
				}

				if (htChannelNum == 1 && m_pImageBufferR == NULL && m_pImageBufferG == NULL && m_pImageBufferB == NULL)
				{
					CString str;
					str.Format("???∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ??????????");
					CountTime(hvTimeStart, hvTimeEnd, str, FALSE);

					sAlgCheckOutputResult->sAlgImageInfo.nFlag = 0;
					sAlgCheckOutputResult->sAlgImageInfo.nBits = 8;

					HTuple type;
					HTuple himgPointer;
					HTuple himgw, himgh;

					GetImagePointer1(m_hWorkStationImage, &himgPointer, &type,
						&himgw, &himgh);

					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx = himgw[0].L();
					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy = himgh[0].L();

					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData, (BYTE*)himgPointer[0].L(),
						sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);

					str.Format("???∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ???W=%d,H=%d????????", himgw[0].L(), himgh[0].L());
					CountTime(hvTimeStart, hvTimeEnd, str, FALSE);
				}
				else if (m_pImageBufferR != NULL && m_pImageBufferG != NULL && m_pImageBufferB != NULL && m_nAppType == 1)
				{
					CountTime(hvTimeStart, hvTimeEnd, "???????????", FALSE);
					sAlgCheckOutputResult->sAlgImageInfo.nFlag = 1;
					sAlgCheckOutputResult->sAlgImageInfo.nBits = 24;

					HTuple hvImageWid, hvImageHei;
					GetImageSize(m_hWorkStationImage, &hvImageWid, &hvImageHei);

					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx = hvImageWid[0].L();
					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy = hvImageHei[0].L();

					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData,
						m_pImageBufferR,
						sizeof(BYTE)* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + sizeof(BYTE) * sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx * sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
						m_pImageBufferG,
						sizeof(BYTE)* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + 2 * sizeof(BYTE) * sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx * sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
						m_pImageBufferB,
						sizeof(BYTE)* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx* sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
					CountTime(hvTimeStart, hvTimeEnd, "????????????", FALSE);
				}
			}
			else if (lstHalconImage.size() == 1)//  [6/10/2023 zhaoliang]????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????????????????
			{
				sAlgCheckOutputResult->sAlgImageInfo = *(sAlgCheckInputParam.lstsAlgImageInfo.begin());
			}
		}
	}

	CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??ÔøΩÔøΩ????", FALSE);
	if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
	{
		s_sErrorInfo sErrorInfo;
		sErrorInfo.nErrIDInSplit = 1;
		sErrorInfo.bytErrorType = 0;
		sErrorInfo.nResvered[0] = m_rcCheckReg.left;
		sErrorInfo.nResvered[1] = m_rcCheckReg.right;

		if (m_vecnImageWidthPixel.size() != 1)
		{
			vector<s_ProductEdge>  vecsProductEdge;
			GetProductEdgePosInSingleCam(m_rcCheckReg.left, m_rcCheckReg.right, vecsProductEdge);
			for (int i = 0; i < vecsProductEdge.size(); i++)
			{
				sErrorInfo.nResvered[2 * i + 2] = vecsProductEdge[i].nLeft;
				/*strTime.Format("??%d????????????%d", sErrorInfo.nResvered[2 * i + 2]);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);*/
				sErrorInfo.nResvered[2 * i + 3] = vecsProductEdge[i].nRight;
				/*strTime.Format("??%d????????????%d", sErrorInfo.nResvered[2 * i + 3]);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);*/
			}
		}
		else
		{
			sErrorInfo.nResvered[2] = m_rcCheckReg.left;
			sErrorInfo.nResvered[3] = m_rcCheckReg.right;
		}
		CountTime(hvTimeStart, hvTimeEnd, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??ÔøΩÔøΩ?y???", FALSE);

		sprintf_s(sErrorInfo.cErrorDescription, "????");
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.push_back(sErrorInfo);

	}
	CountTime(hvTimeAllStart, hvTimeAllEnd, "-------------------??????-------------------");
	CountSeconds(&hTimeCount0);
	//CountSeconds(&hTimeCount1);
	hTimeCount0 -= hTimeStart0;
	if (AlGDEBUG)
	{
		strTime.Format("????????%.2fms", hTimeCount0[0].D() * 1000);
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
	}

	return m_sStatus;
}
//?????????????
s_Status   CCheck::SingleCheckTask(s_CamCheckResult  sCamCheckResult, list<s_HalconImageInfo>::iterator  itsHalconImage, list<s_AlgImageInfo>::const_iterator itAlgImageInfo,
	list<s_StationImageInfo>::iterator  itsStatImage, list<s_OverLapRange>::iterator  itOverLap,
	vector<s_CamCheckResult>& vecsCamCheckResult, vector<CRect>& vecAutoExtRegionInfo)
{
	s_CheckResult    sCheckResult;
	sCamCheckResult.nCamID = itsStatImage->nImageInCamID;
	sCamCheckResult.nImageWidth = itsStatImage->nWidth;
	sCamCheckResult.dResolutionH = itsStatImage->dResolutionH;
	sCamCheckResult.dRangeH = itOverLap->dOverLapRange;
	HTuple  hTimeStart, hTimeCount;
	CString strTime;
	//?ÔøΩÔøΩ?????????????????
	if (itAlgImageInfo->nBits == 24)
	{
		if (itAlgImageInfo->pImageR == NULL
			|| itAlgImageInfo->pImageG == NULL
			|| itAlgImageInfo->pImageB == NULL)
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
			return m_sStatus;
		}
	}
	else if (itAlgImageInfo->nBits == 8)
	{
		if (itAlgImageInfo->pImageData == NULL)
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
			return m_sStatus;
		}
	}
	else
	{
		m_sStatus.nErrorType = 1;
		sprintf_s(m_sStatus.chErrorContext, "%s", "???????????ÔøΩÔøΩ??????");
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
		return m_sStatus;
	}
	HObject hoZoomImage, hoExtRegion, hoImage;
	GenEmptyObj(&hoZoomImage);
	GenEmptyObj(&hoExtRegion);
	GenEmptyObj(&hoImage);
	HObject   hoReduceImage;
	GenEmptyObj(&hoReduceImage);

	hoImage = itsHalconImage->ho_Image;

	if (m_sAutoExtParam.bIsAutoExt)
	{
		CountSeconds(&hTimeStart);
		if (m_CfgData.bIsComPressCheck)
		{
			ZoomImageFactor(hoImage, &hoZoomImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");
		}
		else
		{
			hoZoomImage = hoImage;
		}
		HObject hoCropReg;
		m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion, TRUE);
		CountSeconds(&hTimeCount);
		hTimeCount -= hTimeStart;
		if (AlGDEBUG)
		{
			strTime.Format("AutoExtractRegion???????%.2fms", hTimeCount[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}
		if (m_sStatus.nErrorType != 0)
		{
			m_rcCheckReg.top = 0;
			m_rcCheckReg.bottom = 0;
			m_rcCheckReg.left = 0;
			m_rcCheckReg.right = 0;
			HTuple htRegNum;
			HObject hoTmp;
			CountObj(hoExtRegion, &htRegNum);
			if (htRegNum == 0)
			{
				ErosionRegion(m_hWorkStationImage,hoTmp);
				if (m_nProductType == 2 && m_nClassfiyMethod == 2)
				{
					GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
				}
				else
				{
					GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
				}

				//  [6/8/2017 zhaoliang] ?????????????? ???????????
				sCheckResult.lstErrorInfo.sort(Comp);
				return m_sStatus;
			}
			else
			{
				if (m_CfgData.bIsComPressCheck)
				{
					ZoomRegion(hoExtRegion, &hoTmp, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
					//WriteObject(hoTmp,"D://hoTmp.hobj");
					GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
				}
				else
				{
					GetErrResult(0, LB_ET_FOREIGN, hoExtRegion, sCheckResult);
				}
			}
		}
		else
		{
			//  [2/14/2019 zhaoliang]???????????????
			HTuple htRow1, htRow2, htCol1, htCol2;
			SmallestRectangle1(hoExtRegion, &htRow1, &htCol1, &htRow2, &htCol2);
			CRect   rcExtRegion;
			if (m_CfgData.bIsComPressCheck)
			{
				rcExtRegion.left = htCol1[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.right = htCol2[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.top = htRow1[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.bottom = htRow2[0].L() / m_CfgData.dComPressRatio;
			}
			else
			{
				rcExtRegion.top = htRow1[0].L();
				rcExtRegion.bottom = htRow2[0].L();
				rcExtRegion.left = htCol1[0].L();
				rcExtRegion.right = htCol2[0].L();
			}
			vecAutoExtRegionInfo.push_back(rcExtRegion);
		}

		ErosionRegion(hoExtRegion, m_hoAutoExtReg);

		ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
		if (m_CfgData.nCheckMode == 0)
		{
			CountSeconds(&hTimeStart);
			HObject hoTempRegion;
			GenEmptyObj(&hoTempRegion);

			SingleGrayCheck(hoImage, hoZoomImage, hoReduceImage, m_CfgData, sCheckResult);
			CountSeconds(&hTimeCount);
			hTimeCount -= hTimeStart;

			if (AlGDEBUG)
			{
				strTime.Format("SingleGrayCheck???????%.2fms", hTimeCount[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}

		}
		else if (m_CfgData.nCheckMode == 1)
		{
			DerivateCheck(hoReduceImage, m_CfgData, sCheckResult);
		}
		else if (m_CfgData.nCheckMode == 2)
		{
			FFTCheck(hoReduceImage, m_CfgData, sCheckResult);
		}
		if (m_CfgData.bIsCheckSilk && m_nProductType == 1)
		{
			CountSeconds(&hTimeStart);
			CheckSilk(hoReduceImage, m_CfgData, sCheckResult);
			CountSeconds(&hTimeCount);
			hTimeCount -= hTimeStart;
			if (AlGDEBUG)
			{
				strTime.Format("??????????%.2fms", hTimeCount[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}
		}
		//?????????vector??
		sCamCheckResult.sCheckResult = sCheckResult;
		//m_sCamCheckResult = sCamCheckResult;
		vecsCamCheckResult.push_back(sCamCheckResult);
	}
	else
	{//3
	 //  [11/1/2017 zhaoliang]????????ÔøΩÔøΩ??
		HObject hoReduceImage, hoMeanLow;
		GenEmptyObj(&hoReduceImage);
		GenEmptyObj(&hoMeanLow);
		std::list<s_AlgRegion>::iterator itAlgReg;
		itAlgReg = m_lstAlgRegion.begin();
		for (; itAlgReg != m_lstAlgRegion.end(); itAlgReg++)
		{//2
			s_CheckResult    sCheckResult;

			HObject hoMirReg;
			HTuple hv_ImgWidth, hv_ImgHeight;
			GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
			hoMirReg = itAlgReg->sRegionProperty.hRegion;
			HTuple htRow1, htRow2, htCol1, htCol2;
			SmallestRectangle1(hoMirReg, &htRow1, &htCol1, &htRow2, &htCol2);
			m_rcCheckReg.top = htRow1[0].L();
			m_rcCheckReg.bottom = htRow2[0].L();
			m_rcCheckReg.left = htCol1[0].L();
			m_rcCheckReg.right = htCol2[0].L();

			//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
			//WriteObject(hoMirReg,"D://hoMirReg.hobj");

			ReduceDomain(m_hWorkStationImage, hoMirReg, &hoReduceImage);

			if (itAlgReg->sTagCfgData.bIsComPressCheck)
			{
				ZoomImageFactor(hoReduceImage, &hoReduceImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");

			}

			HObject hoErrUnion;
			//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
			if (itAlgReg->sTagCfgData.nCheckMode == 0)
			{
				if (m_DeviceHandle.TupleLength() > 0)
				{
					ActivateComputeDevice(m_DeviceHandle);
					MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
					DeactivateComputeDevice(m_DeviceHandle);
				}
				else
				{
					MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
				}
				GrayCheck(hoMeanLow, *itAlgReg, sCheckResult);

			}
			else if (itAlgReg->sTagCfgData.nCheckMode == 1)//??????
			{
				DerivateCheck(hoReduceImage, *itAlgReg, sCheckResult);

			}
			else if (itAlgReg->sTagCfgData.nCheckMode == 2) //?????
			{
				FFTCheck(hoReduceImage, *itAlgReg, sCheckResult);
			}

			if (itAlgReg->sTagCfgData.bIsCheckSilk)
			{
				SilkCheck(hoReduceImage, *itAlgReg, sCheckResult);
			}

		}
	}
	return  m_sStatus;
}
//?????????????
s_Status   CCheck::SingleCheckTask()
{
	s_CamCheckResult sCamCheckResult = m_sCamCheckResult;
	list<s_HalconImageInfo>::iterator   itsHalconImage = m_itsHalconImage;
	list<s_AlgImageInfo>::const_iterator itAlgImageInfo = m_itAlgImageInfo;
	list<s_StationImageInfo>::iterator  itsStatImage = m_itsStatImage;
	list<s_OverLapRange>::iterator itOverLap = m_itOverLap;
	//vector<s_CamCheckResult> vecsCamCheckResult = m_vecsCamCheckResult;
	//CRect  cRectAutoExtRegionInfo = m_cRectAutoExtRegionInfo;
	s_CheckResult    sCheckResult;
	sCamCheckResult.nCamID = itsStatImage->nImageInCamID;
	sCamCheckResult.nImageWidth = itsStatImage->nWidth;
	sCamCheckResult.dResolutionH = itsStatImage->dResolutionH;
	sCamCheckResult.dRangeH = itOverLap->dOverLapRange;
	HTuple  hTimeStart, hTimeCount;
	CString strTime;
	//?ÔøΩÔøΩ?????????????????
	if (itAlgImageInfo->nBits == 24)
	{
		if (itAlgImageInfo->pImageR == NULL
			|| itAlgImageInfo->pImageG == NULL
			|| itAlgImageInfo->pImageB == NULL)
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
			return m_sStatus;
		}
	}
	else if (itAlgImageInfo->nBits == 8)
	{
		if (itAlgImageInfo->pImageData == NULL)
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "??????????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
			return m_sStatus;
		}
	}
	else
	{
		m_sStatus.nErrorType = 1;
		sprintf_s(m_sStatus.chErrorContext, "%s", "???????????ÔøΩÔøΩ??????");
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", m_sStatus.chErrorContext);
		return m_sStatus;
	}
	HObject hoZoomImage, hoExtRegion, hoImage;
	GenEmptyObj(&hoZoomImage);
	GenEmptyObj(&hoExtRegion);
	GenEmptyObj(&hoImage);
	HObject   hoReduceImage;
	GenEmptyObj(&hoReduceImage);

	hoImage = itsHalconImage->ho_Image;
	m_hWorkStationImage = itsHalconImage->ho_Image;
	if (m_nAppType == 4)
	{
		MirrorImage(hoImage, &hoImage, "row");
	}
	if (m_sAutoExtParam.bIsAutoExt)
	{
		CountSeconds(&hTimeStart);
		if (m_CfgData.bIsComPressCheck)
		{
			ZoomImageFactor(hoImage, &hoZoomImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");
		}
		else
		{
			hoZoomImage = hoImage;
		}
		HObject hoCropReg;
		CountSeconds(&hTimeStart);
		m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion, TRUE);
		CountSeconds(&hTimeCount);
		hTimeCount -= hTimeStart;
		if (AlGDEBUG)
		{
			strTime.Format("?????-AutoExtractRegion???????%.2fms", hTimeCount[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}
		if (m_sStatus.nErrorType != 0)
		{
			m_rcCheckReg.top = 0;
			m_rcCheckReg.bottom = 0;
			m_rcCheckReg.left = 0;
			m_rcCheckReg.right = 0;
			HTuple htRegNum;
			HObject hoTmp;
			CountObj(hoExtRegion, &htRegNum);
			if (htRegNum == 0)
			{
				ErosionRegion(m_hWorkStationImage, hoTmp);
				if (m_nProductType == 2 && m_nClassfiyMethod == 2)
				{
					GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
				}
				else
				{
					GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
				}

				//  [6/8/2017 zhaoliang] ?????????????? ???????????
				sCheckResult.lstErrorInfo.sort(Comp);

				//// ???????????????	
				//if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
				//{
				//	sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
				//	sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
				//}
				return m_sStatus;
			}
			else
			{
				if (m_CfgData.bIsComPressCheck)
				{
					ZoomRegion(hoExtRegion, &hoTmp, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
					//WriteObject(hoTmp,"D://hoTmp.hobj");
					GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
				}
				else
				{
					GetErrResult(0, LB_ET_FOREIGN, hoExtRegion, sCheckResult);
				}
			}
		}
		else
		{
			//  [2/14/2019 zhaoliang]???????????????
			HTuple htRow1, htRow2, htCol1, htCol2;
			SmallestRectangle1(hoExtRegion, &htRow1, &htCol1, &htRow2, &htCol2);
			CRect   rcExtRegion;
			if (m_CfgData.bIsComPressCheck)
			{
				rcExtRegion.left = htCol1[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.right = htCol2[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.top = htRow1[0].L() / m_CfgData.dComPressRatio;
				rcExtRegion.bottom = htRow2[0].L() / m_CfgData.dComPressRatio;
			}
			else
			{
				rcExtRegion.top = htRow1[0].L();
				rcExtRegion.bottom = htRow2[0].L();
				rcExtRegion.left = htCol1[0].L();
				rcExtRegion.right = htCol2[0].L();
			}
			m_cRectAutoExtRegionInfo = rcExtRegion;
		}
		ErosionRegion(hoExtRegion, m_hoAutoExtReg);

		ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
		if (m_CfgData.nCheckMode == 0)
		{
			CountSeconds(&hTimeStart);
			HObject hoTempRegion;
			GenEmptyObj(&hoTempRegion);

			SingleGrayCheck(hoImage, hoZoomImage, hoReduceImage, m_CfgData, sCheckResult);
			CountSeconds(&hTimeCount);
			hTimeCount -= hTimeStart;

			if (AlGDEBUG)
			{
				strTime.Format("?????-SingleGrayCheck???????%.2fms", hTimeCount[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}

		}
		else if (m_CfgData.nCheckMode == 1)
		{
			DerivateCheck(hoReduceImage, m_CfgData, sCheckResult);
		}
		else if (m_CfgData.nCheckMode == 2)
		{
			FFTCheck(hoReduceImage, m_CfgData, sCheckResult);
		}
		if (m_CfgData.bIsCheckSilk && m_nProductType == 1)
		{
			CountSeconds(&hTimeStart);
			CheckSilk(hoReduceImage, m_CfgData, sCheckResult);
			CountSeconds(&hTimeCount);
			hTimeCount -= hTimeStart;
			if (AlGDEBUG)
			{
				strTime.Format("??????????%.2fms", hTimeCount[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
			}
		}
		//?????????vector??
		sCamCheckResult.sCheckResult = sCheckResult;
		m_sCamCheckResult = sCamCheckResult;
		//vecsCamCheckResult.push_back(sCamCheckResult);
	}
	else
	{//3
	 //  [11/1/2017 zhaoliang]????????ÔøΩÔøΩ??
		HObject hoReduceImage, hoMeanLow;
		GenEmptyObj(&hoReduceImage);
		GenEmptyObj(&hoMeanLow);
		std::list<s_AlgRegion>::iterator itAlgReg;
		itAlgReg = m_lstAlgRegion.begin();
		for (; itAlgReg != m_lstAlgRegion.end(); itAlgReg++)
		{//2
			s_CheckResult    sCheckResult;

			HObject hoMirReg;
			HTuple hv_ImgWidth, hv_ImgHeight;
			GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
			hoMirReg = itAlgReg->sRegionProperty.hRegion;
			HTuple htRow1, htRow2, htCol1, htCol2;
			SmallestRectangle1(hoMirReg, &htRow1, &htCol1, &htRow2, &htCol2);
			m_rcCheckReg.top = htRow1[0].L();
			m_rcCheckReg.bottom = htRow2[0].L();
			m_rcCheckReg.left = htCol1[0].L();
			m_rcCheckReg.right = htCol2[0].L();

			//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
			//WriteObject(hoMirReg,"D://hoMirReg.hobj");

			ReduceDomain(m_hWorkStationImage, hoMirReg, &hoReduceImage);

			if (itAlgReg->sTagCfgData.bIsComPressCheck)
			{
				ZoomImageFactor(hoReduceImage, &hoReduceImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");

			}

			HObject hoErrUnion;
			//?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
			if (itAlgReg->sTagCfgData.nCheckMode == 0)
			{
				if (m_DeviceHandle.TupleLength() > 0)
				{
					ActivateComputeDevice(m_DeviceHandle);
					MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
					DeactivateComputeDevice(m_DeviceHandle);
				}
				else
				{
					MeanImage(hoReduceImage, &hoMeanLow, 3, 3);
				}
				GrayCheck(hoMeanLow, *itAlgReg, sCheckResult);

			}
			else if (itAlgReg->sTagCfgData.nCheckMode == 1)//??????
			{
				DerivateCheck(hoReduceImage, *itAlgReg, sCheckResult);

			}
			else if (itAlgReg->sTagCfgData.nCheckMode == 2) //?????
			{
				FFTCheck(hoReduceImage, *itAlgReg, sCheckResult);
			}

			if (itAlgReg->sTagCfgData.bIsCheckSilk)
			{
				SilkCheck(hoReduceImage, *itAlgReg, sCheckResult);
			}

		}//2

	}	//3
	return  m_sStatus;
}
UINT  SingleCheckThread(LPVOID lpParam)
{
	CCheck* pCheck = (CCheck*)lpParam;
	pCheck->SingleCheckTask();
	return 0;
}
//??????????ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ???????ÔøΩÔøΩ?ÔøΩÔøΩ??
BOOL  CCheck::GetProductEdgePosInSingleCam(int nLeft, int nRight, vector<s_ProductEdge> &  vecsProductEdge)
{
	vecsProductEdge.clear();
	for (int i = 0; i < m_vecnImageWidthPixel.size(); i++)
	{
		s_ImagePixelRange   sImagePixelRange;
		sImagePixelRange = m_vecnImageWidthPixel[i];
		if (0/*m_bSmallWidthProduct*/)
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = 1;
			sProductEdge.nRight = 1;
			vecsProductEdge.push_back(sProductEdge);
			continue;
		}
		if (sImagePixelRange.nSrcMin <= nLeft && nLeft <= sImagePixelRange.nSrcMax &&
			sImagePixelRange.nSrcMin <= nRight && nRight <= sImagePixelRange.nSrcMax)
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = nLeft - sImagePixelRange.nSrcMin + sImagePixelRange.nImageRangePixel;
			sProductEdge.nRight = nRight - sImagePixelRange.nSrcMin + sImagePixelRange.nImageRangePixel;
			vecsProductEdge.push_back(sProductEdge);
		}
		else   if (sImagePixelRange.nSrcMin <= nLeft && nLeft <= sImagePixelRange.nSrcMax)
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = nLeft - sImagePixelRange.nSrcMin + sImagePixelRange.nImageRangePixel;
			sProductEdge.nRight = sImagePixelRange.nImageWidth;
			vecsProductEdge.push_back(sProductEdge);
		}
		else    if (sImagePixelRange.nSrcMin <= nRight && nRight <= sImagePixelRange.nSrcMax)
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = 1;
			sProductEdge.nRight = nRight - sImagePixelRange.nSrcMin + sImagePixelRange.nImageRangePixel;
			vecsProductEdge.push_back(sProductEdge);
		}
		else   if (sImagePixelRange.nSrcMax <= nRight && nLeft <= sImagePixelRange.nSrcMin)
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = 1;
			sProductEdge.nRight = sImagePixelRange.nImageWidth;
			vecsProductEdge.push_back(sProductEdge);
		}
		else   if (!(sImagePixelRange.nSrcMin <= nLeft && nLeft <= sImagePixelRange.nSrcMax) &&
			!(sImagePixelRange.nSrcMin <= nRight && nRight <= sImagePixelRange.nSrcMax))
		{
			s_ProductEdge  sProductEdge;
			sProductEdge.nLeft = 1;
			sProductEdge.nRight = 1;
			vecsProductEdge.push_back(sProductEdge);
		}
	}
	return TRUE;
}

s_Status CCheck::SingleCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	CString str = m_strTaskPath;
	CString strTime;
	HTuple hTimeStart, hTimeCount, hTimeStart0, hTimeCount0;
	CountSeconds(&hTimeStart);
	CountSeconds(&hTimeStart0);

	m_dCurImageCol = 0;
	m_nFrameIndex++;
	//?ÔøΩÔøΩ????????????????
	CRect   rcExtRegion;
	vector<CRect> vecAutoExtRegionInfo;
	vector<s_CamCheckResult> vecsCamCheckResult;
	s_CamCheckResult  sCamCheckResult;
	list<s_HalconImageInfo>::iterator itsHalconImage;
	list<s_StationImageInfo>::iterator itsStatImage;
	list<s_AlgImageInfo>::const_iterator itAlgImageInfo;
	list<s_OverLapRange>::iterator itOverLap;
	itsHalconImage = lstHalconImage.begin();
	itsStatImage = m_sAlgInitParam.lstImageInfo.begin();
	itAlgImageInfo = sAlgCheckInputParam.lstsAlgImageInfo.begin();
	itOverLap = m_sAlgInitParam.lstOverLapRange.begin();
	//HObject   hWorkStationImage;
	if (lstHalconImage.size() > 0)
	{
		HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
		HObject hoReduceImage, hoExtRegion, hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HTuple	htW, htH, htNum, htMean, htDev;
		//MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &hWorkStationImage);
		for (int nCamNum = 0; nCamNum < lstHalconImage.size(), itsHalconImage != lstHalconImage.end(); nCamNum++, itsHalconImage++, itsStatImage++, itAlgImageInfo++, itOverLap++)
			//for (int nCamNum = 0; itsHalconImage != lstHalconImage.end(); itsHalconImage++, itsStatImage++, itAlgImageInfo++, itOverLap++)
		{
			/*s_CheckResult    ;
			sCamCheckResult.nCamID = itsStatImage->nImageInCamID;
			sCamCheckResult.nImageWidth = itsStatImage->nWidth;
			sCamCheckResult.dResolutionH = itsStatImage->dResolutionH;
			sCamCheckResult.dRangeH sCheckResult= itOverLap->dOverLapRange;*/
			s_CamCheckResult  sCamCheckResult;
			if (nCamNum == 0)
			{
				m_dResolutionH = itsStatImage->dResolutionH;
				m_dResolutionV = itsStatImage->dResolutionV;
				m_dResolution = sqrt(m_dResolutionH*m_dResolutionV);
			}
			if (nCamNum != lstHalconImage.size() - 1)
			{
				if (m_CfgData.bMultiThread)
				{
					m_sCamCheckResult = sCamCheckResult;
					m_itsHalconImage = itsHalconImage;
					m_itAlgImageInfo = itAlgImageInfo;
					m_itsStatImage = itsStatImage;
					m_itOverLap = itOverLap;
					m_vecsCamCheckResult = vecsCamCheckResult;
					m_pthread = AfxBeginThread(SingleCheckThread, (LPVOID)this);
				}
				else
				{
					SingleCheckTask(sCamCheckResult, itsHalconImage, itAlgImageInfo, itsStatImage, itOverLap,
						vecsCamCheckResult, vecAutoExtRegionInfo);
				}
			}
			//m_lstHalconImage = lstHalconImage;
			else
			{
				SingleCheckTask(sCamCheckResult, itsHalconImage, itAlgImageInfo, itsStatImage, itOverLap,
					vecsCamCheckResult, vecAutoExtRegionInfo);
				CountSeconds(&hTimeCount);
				hTimeCount -= hTimeStart;
				if (AlGDEBUG)
				{
					strTime.Format("SingleCheckTask???????%.2fms", hTimeCount[0].D() * 1000);
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
				}

			}

		}
		if (m_pthread)
		{
			DWORD  dwExitCode = 0;
			do
			{
				dwExitCode = 0;
				GetExitCodeThread(m_pthread->m_hThread, &dwExitCode);
			} while (STILL_ACTIVE == dwExitCode);
			m_pthread = NULL;
		}
		if (m_cRectAutoExtRegionInfo.Width() != 0 || m_cRectAutoExtRegionInfo.Height() != 0)
		{
			vecAutoExtRegionInfo.insert(vecAutoExtRegionInfo.begin(), m_cRectAutoExtRegionInfo);
		}
		if (m_sCamCheckResult.nImageWidth != 0)
		{
			vecsCamCheckResult.insert(vecsCamCheckResult.begin(), m_sCamCheckResult);
		}
		//vecsCamCheckResult.insert(0, m_sCamCheckResult);
		//vecsCamCheckResult.push_back(m_sCamCheckResult);
		for (int i = 0; i < vecsCamCheckResult.size(); i++)
		{
			if (vecsCamCheckResult[i].sCheckResult.lstErrorInfo.size() > m_CfgData.nMaxErrNum)
			{
				vecsCamCheckResult[i].sCheckResult.lstErrorInfo.sort(Comp);
				vecsCamCheckResult[i].sCheckResult.lstErrorInfo.resize(m_CfgData.nMaxErrNum);
				vecsCamCheckResult[i].sCheckResult.nErrorCount = m_CfgData.nMaxErrNum;
			}
		}
		//  [9/4/2017 zhaoliang]????????????? ?????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????
		//  ?????????????ÔøΩÔøΩ?????????????
		CountSeconds(&hTimeStart);
		if (vecsCamCheckResult.size() > 1)
		{
			MergeErrorResult(vecsCamCheckResult, vecAutoExtRegionInfo, sAlgCheckOutputResult->sCheckResult);
		}
		else
		{
			sAlgCheckOutputResult->sCheckResult = vecsCamCheckResult[0].sCheckResult;
		}
		CountSeconds(&hTimeCount);
		hTimeCount -= hTimeStart;
		if (AlGDEBUG)
		{
			strTime.Format("MergeErrorResult???????%.2fms", hTimeCount[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
		}

	}

	// if (lstHalconImage.size() > 1)
	// {
	// 	//????????????
	// 	HTuple htChannelNum;
	// 	CountChannels(hWorkStationImage, &htChannelNum);
	// 
	// 	if (htChannelNum == 1)
	// 	{
	// 		sAlgCheckOutputResult->sAlgImageInfo.nFlag = 0;
	// 		sAlgCheckOutputResult->sAlgImageInfo.nBits = 8;
	// 
	// 		HTuple type;
	// 		HTuple himgPointer;
	// 		HTuple himgw, himgh;
	// 
	// 		GetImagePointer1(hWorkStationImage, &himgPointer, &type,
	// 			&himgw, &himgh);
	// 
	// 		sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx = himgw[0].L();
	// 		sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy = himgh[0].L();
	// 
	// 		memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData, (BYTE*)himgPointer[0].L(),
	// 			sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
	// 	}
	// 	else if (htChannelNum == 3)
	// 	{
	// 		sAlgCheckOutputResult->sAlgImageInfo.nFlag = 1;
	// 		sAlgCheckOutputResult->sAlgImageInfo.nBits = 24;
	// 
	// 		HTuple type;
	// 		HTuple himgPointerR, himgPointerG, himgPointerB;
	// 		HTuple himgw, himgh;
	// 		GetImagePointer3(hWorkStationImage, &himgPointerR, &himgPointerG, &himgPointerG, &type,
	// 			&himgw, &himgh);
	// 
	// 		sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx = himgw[0].L();
	// 		sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy = himgh[0].L();
	// 
	// 		memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData, (BYTE*)himgPointerR[0].L(),
	// 			sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
	// 		memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
	// 			(BYTE*)himgPointerG[0].L(),
	// 			sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
	// 		memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + 2 * sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
	// 			(BYTE*)himgPointerB[0].L(),
	// 			sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
	// 	}
	// }
	if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
	{
		s_sErrorInfo sErrorInfo;
		sErrorInfo.nErrIDInSplit = 1;
		sErrorInfo.bytErrorType = 0;
		sErrorInfo.nResvered[0] = m_rcCheckReg.left;
		sErrorInfo.nResvered[1] = m_rcCheckReg.right;
		if (m_vecnImageWidthPixel.size() != 1)
		{
			vector<s_ProductEdge>  vecsProductEdge;
			GetProductEdgePosInSingleCam(m_rcCheckReg.left, m_rcCheckReg.right, vecsProductEdge);
			for (int i = 0; i < vecsProductEdge.size(); i++)
			{
				sErrorInfo.nResvered[2 * i + 2] = vecsProductEdge[i].nLeft;
				/*strTime.Format("??%d????????????%d", sErrorInfo.nResvered[2 * i + 2]);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);*/
				sErrorInfo.nResvered[2 * i + 3] = vecsProductEdge[i].nRight;
				/*strTime.Format("??%d????????????%d", sErrorInfo.nResvered[2 * i + 3]);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);*/
			}
		}
		else
		{
			sErrorInfo.nResvered[2] = m_rcCheckReg.left;
			sErrorInfo.nResvered[3] = m_rcCheckReg.right;
		}

		sprintf_s(sErrorInfo.cErrorDescription, "????");
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.push_back(sErrorInfo);
	}
	CountSeconds(&hTimeCount0);
	hTimeCount0 -= hTimeStart0;
	if (AlGDEBUG)
	{
		strTime.Format("????????%.2fms", hTimeCount0[0].D() * 1000);
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "???????", "???????", strTime);
	}
	return m_sStatus;
}
//?????????
//******************************************************************************//
//????:?????????
//????:
//	sAlgCheckInputParam      ??????????????
//	sAlgCheckOutputResult    ????????????????????
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage,
	s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	try
	{
		//  [3/13/2023 zhaoliang]????????????????????
		m_EnhancdeDispay = sAlgCheckInputParam.bNewVolume;
		//  [7/2/2023 zhaoliang]?????????????
		m_eOperateFlag = sAlgCheckInputParam.OperateFlag;

		if (m_sAutoExtParam.bIsMeargeCheck)
		{
			MeargeCheck(sAlgCheckInputParam, lstHalconImage, sAlgCheckOutputResult);
		}
		else
		{
			SingleCheck(sAlgCheckInputParam, lstHalconImage, sAlgCheckOutputResult);
		}
		return  m_sStatus;
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "Check():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;

		itsHalconImageInfo = lstHalconImage.begin();
		for (; itsHalconImageInfo != lstHalconImage.end(); itsHalconImageInfo++)
		{
			CString str;
			str.Format("D://%d.bmp", itsHalconImageInfo->nImageInCameraID);
			//WriteImage(itsHalconImageInfo->ho_Image, "bmp", 0, HTuple(str));
		}
		return m_sStatus;
	}
	catch (...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "Check()??");
		return m_sStatus;
	}
	return m_sStatus;
}
s_Status CCheck::SilkCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult)
{
	return m_sStatus;
}
s_Status CCheck::CheckSilk(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
{
	s_Status sTatus;
	try
	{
		HObject hoLine, hoSelectedXLD, hoObjectSeL, hoLineErr;
		HTuple  hvRow1, hvCol1, hvRow2, hvCol2;
		HObject HoDomain, HoCropImage, hoErosion, hoAmp, hoRegionHysteresis, hoConnectedRegions, hoSelectedRegions;
		HObject hoMeanLow;
		HTuple  htLineNum, htW, htH;
		//  [8/6/2020 zhaoliang]

		//GetDomain(hoImage, &HoDomain );
		CropDomain(hoImage, &HoCropImage);
		//WriteObject( HoCropImage , "E:\\HoCropImage.hobj" );
		SmallestRectangle1(hoImage, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
		double dZoomX, dZoomY;
		if (m_CfgData.bIsComPressCheck)
		{
			dZoomX = dZoomY = 0.25 / m_CfgData.dComPressRatio;
		}
		else
		{
			dZoomX = dZoomY = 0.25;
		}
		if (m_DeviceHandle.TupleLength() > 0)
		{
			ActivateComputeDevice(m_DeviceHandle);
			//MeanImage(hoReduceImage,&hoMeanLow,3,3);							
			ZoomImageFactor(HoCropImage, &hoMeanLow, dZoomX, dZoomY, "constant");
			DeactivateComputeDevice(m_DeviceHandle);
		}
		else
		{
			//MeanImage(hoReduceImage,&hoMeanLow,3,3);
			//ZoomImageFactor( HoCropImage , &hoMeanLow , dZoomX , dZoomY , "constant" );
			InvertImage(HoCropImage, &hoMeanLow);
			MultImage(hoMeanLow, hoMeanLow, &hoMeanLow, 0.03, 1);
		}

		if (m_DeviceHandle.TupleLength() > 0)
		{
			ActivateComputeDevice(m_DeviceHandle);
			SobelAmp(hoMeanLow, &hoAmp, "sum_abs", 7);
			DeactivateComputeDevice(m_DeviceHandle);
		}
		else
		{
			SobelAmp(hoMeanLow, &hoAmp, "sum_abs", 7);
		}
		HysteresisThreshold(hoAmp, &hoRegionHysteresis, MIN(m_CfgData.nLineThreshLow, m_CfgData.nLineThreshHigh), m_CfgData.nLineThreshHigh, 20);
		DilationRectangle1(m_hoErrUnion, &m_hoErrUnion, 3, 3);
		Difference(hoRegionHysteresis, m_hoErrUnion, &hoRegionHysteresis);
		Connection(hoRegionHysteresis, &hoConnectedRegions);
		if (m_CfgData.bIsComPressCheck)
		{
			SelectShape(hoConnectedRegions, &hoSelectedRegions, "ra", "and", m_CfgData.dLineLength / m_dResolution * m_CfgData.dComPressRatio, 99999);
		}
		else
		{
			SelectShape(hoConnectedRegions, &hoSelectedRegions, "ra", "and", m_CfgData.dLineLength / m_dResolution, 99999);
		}
		ZoomRegion(hoSelectedRegions, &hoSelectedRegions, 4, 4);
		HTuple a, b, c, d;
		SmallestRectangle1(hoSelectedRegions, &a, &b, &c, &d);
		MoveRegion(hoSelectedRegions, &hoSelectedRegions, hvRow1, hvCol1);
		HTuple aa, bb, cc, dd;
		SmallestRectangle1(hoSelectedRegions, &aa, &bb, &cc, &dd);
		CountObj(hoSelectedRegions, &htLineNum);
		int nRealNum = htLineNum[0].L();
		for (int i = 0; i < htLineNum; i++)
		{
			SelectObj(hoSelectedRegions, &hoObjectSeL, i + 1);
			ZoomRegion(hoObjectSeL, &hoObjectSeL, 4, 4);
			MoveRegion(hoObjectSeL, &hoObjectSeL, hvRow1, hvCol1);
			ErrorClass(hoImage, hoImage, hoObjectSeL, 0, 3, nRealNum, sCheckResult);
		}

	}
	catch (HException& e)
	{
		sTatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "CheckSilk():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return sTatus;
	}
	return m_sStatus;
}
BOOL CCheck::ByteToHal(s_AlgImageInfo sAlgImageInfo, HObject &hoImage)
{
	char strErr[512];
	// ?ÔøΩÔøΩ?????????????????
	if (sAlgImageInfo.nBits == 24)
	{
		if (sAlgImageInfo.pImageR
			&&sAlgImageInfo.pImageG
			&&sAlgImageInfo.pImageB)
		{
			HObject hImageR, hImageG, hImageB;
			GenImage1Extern(&hImageR, "byte", WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy, (Hlong)sAlgImageInfo.pImageR, NULL);
			GenImage1Extern(&hImageG, "byte", WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy, (Hlong)sAlgImageInfo.pImageG, NULL);
			GenImage1Extern(&hImageB, "byte", WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy, (Hlong)sAlgImageInfo.pImageB, NULL);
			Compose3(hImageR, hImageG, hImageB, &hoImage);
		}
		else
		{
			sprintf_s(strErr, "%s", "??????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "CDefectCheck()??", strErr);
			return TRUE;
		}
	}
	else if (sAlgImageInfo.nBits == 8)
	{
		if (sAlgImageInfo.pImageData)
		{
			GenImage1Extern(&hoImage, "byte", WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy,
				(Hlong)sAlgImageInfo.pImageData, NULL);
		}
		else
		{
			sprintf_s(strErr, "%s", "??????????");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "CDefectCheck()??", strErr);
			return TRUE;
		}
	}
	else
	{
		sprintf_s(strErr, "%s", "???ÔøΩÔøΩ??????");
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "CDefectRegCheck()??", strErr);
		return TRUE;
	}
}
//  [3/15/2023 zhaoliang]????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????????? ?????????//ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????? 1 ????????? 2:?????????? 3???????????
BOOL CCheck::GenMainErrImage(HObject hoImage, HObject hoErr, HObject &hoProcImage, int nProcType)
{
	try
	{
		GenEmptyObj(&hoProcImage);
		HObject ho_ImageReducedErr, ho_ImageReducedBack, ho_ImageReduced2, ho_ImageMean,ho_Domain,hoDila, ho_RegionDifference, ho_RegionDifference1;
		HObject ho_ImagePart, ho_ObjectSelected,ho_ImageZoom, ho_Partitioned,hoMaskImage, hoRegionIntersection;
		HTuple  hv_Mean, hv_Deviation, hv_Indices, hv_Width, hv_Height, hv_IsInside, hv_Index, hv_Number;
		HTuple hv_Area, hv_Row, hv_Column;
		GetImageSize(hoImage, &hv_Width, &hv_Height);
		DilationRectangle1(hoErr, &hoDila, 21, 21);
		ReduceDomain(hoImage, hoDila, &ho_ImageReducedErr);
		RegionToBin(hoDila, &hoMaskImage, 255, 0, hv_Width, hv_Height);
		if (nProcType == 0)
		{
			//????????????
			Difference(hoImage, hoDila, &ho_RegionDifference1);
			ReduceDomain(hoImage, ho_RegionDifference1, &ho_ImageReducedBack);
			
			PartitionRectangle(ho_RegionDifference1, &ho_Partitioned, hv_Width / 3, hv_Height / 3);
			Intensity(ho_Partitioned, ho_ImageReducedBack, &hv_Mean, &hv_Deviation);
			TupleSortIndex(hv_Deviation, &hv_Indices);
			CountObj(ho_Partitioned, &hv_Number);
			//**???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?????
			AreaCenter(hoDila, &hv_Area, &hv_Row, &hv_Column);
			for (int i = 0;i<hv_Number; i++)
			{
				SelectObj(ho_Partitioned, &ho_ObjectSelected, HTuple(hv_Indices[i]) + 1);
				ShapeTrans(ho_ObjectSelected, &ho_ObjectSelected, "rectangle1");
				Intersection(hoDila, ho_ObjectSelected, &hoRegionIntersection);
				AreaCenter(hoRegionIntersection, &hv_Area, &hv_Row, &hv_Column);
				if (hv_Area == 0)
				{
					break;
				}
			}
			ReduceDomain(ho_ImageReducedBack, ho_ObjectSelected, &ho_ImageReduced2);
			CropDomain(ho_ImageReduced2, &ho_ImagePart);
			ZoomImageSize(ho_ImagePart, &ho_ImageZoom, hv_Width, hv_Height, "constant");
			
			BOOL bIsPossMerge=TRUE;
			if (!bIsPossMerge)
			{
				OverpaintGray(ho_ImageZoom, ho_ImageReducedErr);
				hoProcImage = ho_ImageZoom;
			}
			else
			{
				//  [11/29/2023 zhaoliang]???OPENCV?????????????????
				HObject hoImageClr, hoImageBackClr;
				Compose3(hoImage, hoImage, hoImage, &hoImageClr);
				Compose3(ho_ImageZoom, ho_ImageZoom, ho_ImageZoom, &hoImageBackClr);
				Mat imgL = HObject2Mat(hoImageClr);//imread("D://imgL.bmp");
				//imwrite("D://imgL.bmp", imgL);
				
				Mat imgR = HObject2Mat(hoImageBackClr);//imread("D://imgR.bmp");
				 //imwrite("D://imgR.bmp", imgR);
				int imgH = imgR.rows;
				int imgW = imgR.cols;
				Mat mask = Mat::zeros(imgL.size(), CV_8UC1);
				mask(Rect(0, 0, imgL.cols, imgL.rows)).setTo(255); 
				//imwrite("D://mask.bmp", mask);
				mask = HObject2Mat(hoMaskImage);//imread("D://Mask.bmp");
				
				Point center(imgW*0.5, imgH*0.5);
				Mat blendImg;
				seamlessClone(imgL, imgR, mask, center, blendImg, NORMAL_CLONE);
				//imwrite("D://blendImg.bmp", blendImg);

				hoProcImage = Mat2HObject(blendImg);
				AccessChannel(hoProcImage, &hoProcImage, 1);
			}
		}
		else if (nProcType == 1) 
		{
			MeanImage(hoImage, &ho_ImageMean, 31, 31);
			OverpaintGray(ho_ImageMean, ho_ImageReducedErr);
			hoProcImage = ho_ImageMean;
		}
		else if (nProcType == 2)
		{
			Difference(hoDila, hoErr, &ho_RegionDifference);
			Difference(hoImage, hoDila, &ho_RegionDifference1);
			Intensity(ho_RegionDifference, hoImage,&hv_Mean, &hv_Deviation);
			PaintRegion(ho_RegionDifference1, hoImage,&hoProcImage, hv_Mean, "fill");
		}
		
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "GenMainErrImage():" + strP + strE;

		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		std::string strE;
		strE = "GenMainErrImage()??";
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
}
//  [3/15/2023 zhaoliang]???????????ÔøΩÔøΩ??????
BOOL CCheck::ImageCorrForNonuniformity(HObject &hoImage, int nProcType)
{
	try
	{
		HTuple hv_TimeStart,hv_TimeEnd, hv_Time;
		CountSeconds(&hv_TimeStart);
		// Local iconic variables
		HObject  ho_Domian,ho_ImageReduced, hoImagePart,hoImageZoom,hoObjectsConcat,ho_ImageTemp,ho_ImageProc, ho_Rectangle, hoTiledImage;
		HObject  ho_ImageScaled;

		// Local control variables
		HTuple  hv_Row1, hv_Col1, hv_Row2, hv_Col2, hvConcatDef, hvConcatCol, hvConcatZero;
		HTuple  hv_UsedThreshold, hv_HorProjection, hv_VertProjection;
		HTuple  hv_Median, hv_Length, hv_Quot, hv_Width, hv_Height;
		HTuple  hv_Index, hv_Mean, hv_Deviation, hv_Meanold, hv_Deviationold;


		ho_ImageProc = hoImage;
		
		GetImageSize(hoImage, &hv_Width, &hv_Height);
		GetDomain(hoImage, &ho_Domian);
		SmallestRectangle1(ho_Domian, &hv_Row1, &hv_Col1, &hv_Row2, &hv_Col2);
		ReduceDomain(hoImage, ho_Domian, &ho_ImageReduced);
		CropDomain(ho_ImageReduced, &hoImagePart);
		ZoomImageFactor(hoImagePart, &hoImageZoom, 1, 0.05,"constant");

		CountSeconds(&hv_TimeEnd);
		hv_Time = hv_TimeEnd - hv_TimeStart;

		GrayProjections(hoImageZoom, hoImageZoom, "simple", &hv_HorProjection, &hv_VertProjection);
		TupleMedian(hv_VertProjection, &hv_Median);
		TupleLength(hv_VertProjection, &hv_Length);
		TupleDiv(hv_VertProjection, hv_Median, &hv_Quot);

		CountSeconds(&hv_TimeEnd);
		hv_Time = hv_TimeEnd - hv_TimeStart;
		
		if (nProcType == 1)
		{
			HTuple end_val13 = hv_Length;
			HTuple step_val13 = 1;
			for (hv_Index = 1; hv_Index.Continue(end_val13, step_val13); hv_Index += step_val13)
			{
				ho_ImageProc = hoImagePart;
				GenRectangle1(&ho_Rectangle, 0, hv_Index, hv_Height - 1, hv_Index);
				ReduceDomain(ho_ImageProc, ho_Rectangle, &ho_ImageReduced);
				ScaleImage(ho_ImageReduced, &ho_ImageScaled, 1 / HTuple(hv_Quot[hv_Index - 1]), 0);
				OverpaintGray(ho_ImageProc, ho_ImageScaled);
			}
		}
		else if (nProcType == 2)
		{
			cv::Mat img = HObject2Mat(hoImagePart);//HImageToIplImage
			//  [3/15/2023 zhaoliang]???opencv????
			unsigned char *pdataProc;
			
			for (int i = 0; i < img.cols; i++)
			{
				double dScale = 1.0 / hv_Quot[i].D();
				for (int j = 0; j < img.rows; j++)
				{
					pdataProc = img.data + j*img.cols+i;
					*pdataProc = (*pdataProc)*dScale;
				}
			}
			ho_ImageProc = Mat2HObject(img);
			//  [4/16/2023 zhaoliang]???opencv???
			img.release();
		}

		
		CountSeconds(&hv_TimeEnd);
		hv_Time = hv_TimeEnd - hv_TimeStart;

		//  [3/15/2023 zhaoliang]?ÔøΩÔøΩ?ÔøΩÔøΩ????ÔøΩÔøΩ??
		Intensity(ho_ImageProc, ho_ImageProc, &hv_Mean, &hv_Deviation);
		Intensity(hoImagePart, hoImagePart, &hv_Meanold, &hv_Deviationold);


		//WriteObject(ho_ImageProc, "D://ho_ImageProc.hobj");
		//WriteObject(hoImagePart, "D://hoImagePart.hobj");

		//  [3/15/2023 zhaoliang]∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ???????????????
		ConcatObj(hoImage, ho_ImageProc, &hoObjectsConcat);
		TupleConcat(-1, -1, &hvConcatDef);
		TupleConcat(0, 0, &hvConcatZero);
		TupleConcat(0, hv_Col1, &hvConcatCol);
		TileImagesOffset(hoObjectsConcat, &hoTiledImage, hvConcatZero, hvConcatCol, hvConcatDef, hvConcatDef, hvConcatDef, hvConcatDef, hv_Width, hv_Height);
		hoImage = hoTiledImage;
		//WriteObject(hoTiledImage, "D://hoTiledImage.hobj");
		CountSeconds(&hv_TimeEnd);
		hv_Time = hv_TimeEnd - hv_TimeStart;
		
		CString strCmr;
		strCmr.Format("????????=%f ????=%f ????????=%f ????=%f ???????=%f ???=%fms", hv_Meanold[0].D(), hv_Deviationold[0].D(), hv_Mean[0].D(),
			hv_Deviation[0].D(),hv_Deviation[0].D()- hv_Deviationold[0].D(), hv_Time[0].D() *1000);
		

		return FALSE;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "ImageCorrForNonuniformity():" + strP + strE;
		
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;  
	}
	catch (...)
	{
		std::string strE;
		strE = "ImageCorrForNonuniformity()??";
		CFileOperate FileOperate;
		FileOperate.WriteAlgExceptionLog(GetLocLogPath(), "?????", "?????", strE.c_str());
		return TRUE;
	}
}
BOOL CCheck::MergeWorkStationImage(list<s_HalconImageInfo> lstHalconImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage)
{
	//?????????ÔøΩÔøΩ??∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?
	HObject ho_ConCatImg;
	GenEmptyObj(&ho_ConCatImg);
	GenEmptyObj(hoMergeImage);

	HTuple hv_offsetCol = 0;
	HTuple hv_offsetColConcat;

	HTuple hv_OverLap = 0;
	HTuple hv_OverLapConcat;

	HTuple hv_MergeImageWidth, hv_MergeImageHeight;

	if (lstHalconImageInfo.size() > 0)
	{
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;
		itsHalconImageInfo = lstHalconImageInfo.begin();

		list<s_OverLapRange>::iterator itsOverLapRange;

		list<s_StationImageInfo>::iterator itStationImageInfo;
		itStationImageInfo = sAlgInitParam.lstImageInfo.begin();

		for (; itsHalconImageInfo != lstHalconImageInfo.end(); itsHalconImageInfo++, itStationImageInfo++)
		{
			//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????ÔøΩÔøΩ????
			if (itsHalconImageInfo->nImageChannels == 1)
			{
				ConcatObj(ho_ConCatImg, itsHalconImageInfo->ho_Image, &ho_ConCatImg);
			}
			else if (itsHalconImageInfo->nImageChannels == 3)
			{
				HObject ho_ColorImage;
				Compose3(itsHalconImageInfo->ho_ImageR, itsHalconImageInfo->ho_ImageG, itsHalconImageInfo->ho_ImageB,
					&ho_ColorImage);
				ConcatObj(ho_ConCatImg, ho_ColorImage, &ho_ConCatImg);
			}

			if (itsHalconImageInfo->nImageInCameraID > 0)
			{
				//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????????
				for (itsOverLapRange = sAlgInitParam.lstOverLapRange.begin(); itsOverLapRange != sAlgInitParam.lstOverLapRange.end(); itsOverLapRange++)
				{
					if (itsOverLapRange->nCameraID[0] == itsHalconImageInfo->nImageInCameraID || itsOverLapRange->nCameraID[1] == itsHalconImageInfo->nImageInCameraID)
					{
						int   nOverlap;
						nOverlap = itsOverLapRange->dOverLapRange / itStationImageInfo->dResolutionH;
						//hv_OverLap = itsOverLapRange->nOverLapPixel;
						hv_OverLap = WIDTHBYTES(nOverlap * 8);
						hv_offsetCol = hv_offsetCol + (int)itStationImageInfo->nWidth - hv_OverLap;
						break;
					}
				}
			}
			else
			{
				hv_MergeImageHeight = (int)itStationImageInfo->nHeight;
				hv_MergeImageWidth = (int)itStationImageInfo->nWidth;
			}
			TupleConcat(hv_OverLapConcat, hv_OverLap, &hv_OverLapConcat);
			TupleConcat(hv_offsetColConcat, hv_offsetCol, &hv_offsetColConcat);
		}
	}
	hv_MergeImageWidth += hv_offsetCol;
	int nImageNum;
	nImageNum = lstHalconImageInfo.size();
	if (nImageNum > 1)
	{
		TileImagesOffset(ho_ConCatImg, hoMergeImage,
			HTuple(nImageNum, 0), hv_offsetColConcat,
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			hv_MergeImageWidth, hv_MergeImageHeight);
	}
	else
	{
		*hoMergeImage = ho_ConCatImg;
	}
	MirrorImage(*hoMergeImage, hoMergeImage, "row");
	return TRUE;
}
BOOL CCheck::MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage)
{
	try
	{
		//  [6/27/2023 zhaoliang]
		m_vcnMergeLinePos.clear();

		BYTE* pImageBufferTemp = NULL;
		BYTE* pImageBufferTempR = NULL;
		BYTE* pImageBufferTempG = NULL;
		BYTE* pImageBufferTempB = NULL;
		int imgH = 0;
		long imgW = 0;
		int imgWTemp = 0;
		int imgWTemp2 = 0;
		int nChannels = 0;

		BYTE* pByte = m_pImageBuffer;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????

		list<s_AlgImageInfo>::iterator itsAlgImageInfo;
		list<s_OverLapRange>::iterator itsOverLapRange;
		list<s_StationImageInfo>::iterator itStationImageInfo;
		list<s_StationImageInfo>::iterator itStationImageInfoTemp;
		int nImageWid = 0, nImageHei = 0, nImageWidTemp = 0;
		for (itsAlgImageInfo = lstsAlgImageInfo.begin(), itsOverLapRange = sAlgInitParam.lstOverLapRange.begin(); itsAlgImageInfo != lstsAlgImageInfo.end(); itsAlgImageInfo++)
		{
			if (itsAlgImageInfo->nImageInCamID > 0)
			{
				itStationImageInfo = sAlgInitParam.lstImageInfo.begin();
				advance(itStationImageInfo, itsAlgImageInfo->nImageInCamID - 1);
				int nOverlap = itsOverLapRange->dOverLapRange / itStationImageInfo->dResolutionH;
				nOverlap = nOverlap / 4 * 4;
				nImageWidTemp = itsAlgImageInfo->sizeImage.cx - nOverlap;
				itsOverLapRange++;
			}
			else
			{
				nImageWidTemp = itsAlgImageInfo->sizeImage.cx;
			}
			nImageWid += nImageWidTemp;
		}
		nImageHei = (int)(lstsAlgImageInfo.begin()->sizeImage.cy);
		BYTE* pByteR;
		BYTE* pByteG;
		BYTE* pByteB;
		if (m_pImageDataSys == NULL || m_nAppType != 1)
		{
			pByteR = m_pImageBufferR;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
			pByteG = m_pImageBufferG;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
			pByteB = m_pImageBufferB;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
		}
		else
		{
			pByteR = m_pImageDataSys;
			pByteG = m_pImageDataSys + sizeof(BYTE) * nImageWid * nImageHei;
			pByteB = m_pImageDataSys + 2 * sizeof(BYTE) * nImageWid * nImageHei;
		}

		itStationImageInfo = sAlgInitParam.lstImageInfo.begin();


		imgH = itStationImageInfo->nHeight;
		nChannels = itStationImageInfo->nChannels;
		if (m_CfgData.bIsComPressCheck)
		{
			m_nImageWidthPixel = (int)itStationImageInfo->nWidth * m_CfgData.dComPressRatio;
		}
		else
		{
			m_nImageWidthPixel = itStationImageInfo->nWidth;
		}
		//#pragma omp parallel for
		for (int i = 0; i < imgH; i++)
		{
			itsOverLapRange = sAlgInitParam.lstOverLapRange.begin();

			for (itsAlgImageInfo = lstsAlgImageInfo.begin(); itsAlgImageInfo != lstsAlgImageInfo.end(); itsAlgImageInfo++)
			{
				imgWTemp = itsAlgImageInfo->sizeImage.cx;
				if (itsAlgImageInfo->nBits == 8)
					pImageBufferTemp = itsAlgImageInfo->pImageData;
				else
				{
					pImageBufferTempR = itsAlgImageInfo->pImageR;
					pImageBufferTempG = itsAlgImageInfo->pImageG;
					pImageBufferTempB = itsAlgImageInfo->pImageB;
				}

				if ((pImageBufferTemp == NULL && itsAlgImageInfo->nBits == 8) || ((pImageBufferTempR == NULL || pImageBufferTempG == NULL || pImageBufferTempB == NULL)
					 && itsAlgImageInfo->nBits != 8))
				{
					continue;
				}
				imgWTemp2 = imgWTemp;
				
				if (itsAlgImageInfo->nImageInCamID > 0)
				{	
					//  [7/11/2023 zhaoliang]???∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????????????????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????? ???????????
					itStationImageInfo = sAlgInitParam.lstImageInfo.begin();
					advance(itStationImageInfo, itsAlgImageInfo->nImageInCamID-1);
					int nOverlap = itsOverLapRange->dOverLapRange / itStationImageInfo->dResolutionH;
					nOverlap = nOverlap / 4 * 4;
					m_nOverlap = nOverlap;
					if (itsAlgImageInfo->nBits == 8)
						pImageBufferTemp += nOverlap;
					else
					{
						pImageBufferTempR += nOverlap;
						pImageBufferTempG += nOverlap;
						pImageBufferTempB += nOverlap;
					}
					imgWTemp2 -= nOverlap;
					itsOverLapRange++;
				}
				if (itsAlgImageInfo->nBits == 8)
				{
					memcpy(pByte, pImageBufferTemp + i * imgWTemp, imgWTemp2);
					pByte += imgWTemp2;
				}
				else
				{
					memcpy(pByteR, pImageBufferTempR + i * imgWTemp, imgWTemp2);
					pByteR += imgWTemp2;
					memcpy(pByteG, pImageBufferTempG + i * imgWTemp, imgWTemp2);
					pByteG += imgWTemp2;
					memcpy(pByteB, pImageBufferTempB + i * imgWTemp, imgWTemp2);
					pByteB += imgWTemp2;
				}
				if (i == 0)
				{
					imgW += imgWTemp2;
				}
			}
		}
		if (lstsAlgImageInfo.begin()->nBits == 8)
			GenImage1Extern(hoMergeImage, "byte", imgW, imgH, (Hlong)m_pImageBuffer, NULL);
		else
		{
			if (m_pImageDataSys == NULL || m_nAppType != 1)
			{
				pByteR = m_pImageBufferR;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
				pByteG = m_pImageBufferG;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
				pByteB = m_pImageBufferB;//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????-??
			}
			else
			{
				pByteR = m_pImageDataSys;
				pByteG = m_pImageDataSys + sizeof(BYTE) * nImageWid * nImageHei;
				pByteB = m_pImageDataSys + 2 * sizeof(BYTE) * nImageWid * nImageHei;
			}
			if (m_sImageProc.nRGBtype == 0)
				GenImage1Extern(hoMergeImage, "byte", imgW, imgH, (Hlong)pByteR, NULL);
			else if (m_sImageProc.nRGBtype == 1)
				GenImage1Extern(hoMergeImage, "byte", imgW, imgH, (Hlong)pByteG, NULL);
			else if (m_sImageProc.nRGBtype == 2)
				GenImage1Extern(hoMergeImage, "byte", imgW, imgH, (Hlong)pByteB, NULL);
			else if (m_sImageProc.nRGBtype == 3)//??????
			{
				HObject hoMergeImageR,hoMergeImageG,hoMergeImageB;
				GenImage1Extern(&hoMergeImageR, "byte", imgW, imgH, (Hlong)pByteR, NULL);
				GenImage1Extern(&hoMergeImageG, "byte", imgW, imgH, (Hlong)pByteG, NULL);
				GenImage1Extern(&hoMergeImageB, "byte", imgW, imgH, (Hlong)pByteB, NULL);
				Compose3(hoMergeImageR,hoMergeImageG,hoMergeImageB,hoMergeImage);
			}
		}

		
		itsOverLapRange = sAlgInitParam.lstOverLapRange.begin();
		int nOverlap = 0;
		int   nImageWidthPixel = 0;
		int   nSrcImageWidthPixel = 0;
		m_vecnImageWidthPixel.clear();
		itsAlgImageInfo = lstsAlgImageInfo.begin();
		int nImageCount = 0;
		for (itStationImageInfo = sAlgInitParam.lstImageInfo.begin(); itStationImageInfo != sAlgInitParam.lstImageInfo.end(); itStationImageInfo++, itsAlgImageInfo++, itsOverLapRange++, nImageCount++)
		{
			s_ImagePixelRange  sImagePixelRange;
			if (itsAlgImageInfo->nImageInCamID > 0)
			{
				if (itsAlgImageInfo->nImageInCamID == 1)
				{
					itsOverLapRange = sAlgInitParam.lstOverLapRange.begin();
				}
				//  [7/11/2023 zhaoliang]???∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????????????????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????? ???????????
				itStationImageInfoTemp = sAlgInitParam.lstImageInfo.begin();
				advance(itStationImageInfoTemp, itsAlgImageInfo->nImageInCamID - 1);
				nOverlap = itsOverLapRange->dOverLapRange / itStationImageInfoTemp->dResolutionH;
				nOverlap = nOverlap / 4 * 4;
				sImagePixelRange.nMin = 0;
				if (m_CfgData.bIsComPressCheck)
				{
					sImagePixelRange.nMin = nImageWidthPixel;
					sImagePixelRange.nMax = nImageWidthPixel + (itStationImageInfo->nWidth - nOverlap) * m_CfgData.dComPressRatio;
				}
				else
				{
					sImagePixelRange.nMin = nImageWidthPixel;
					sImagePixelRange.nMax = nImageWidthPixel + itStationImageInfo->nWidth - nOverlap;
				}
				sImagePixelRange.nSrcMin = nSrcImageWidthPixel;
				sImagePixelRange.nSrcMax = nSrcImageWidthPixel + itStationImageInfo->nWidth - nOverlap;
			}
			else
			{
				sImagePixelRange.nMin = 0;
				sImagePixelRange.nSrcMin = 0;
				if (m_CfgData.bIsComPressCheck)
				{
					sImagePixelRange.nMax = (int)(nImageWidthPixel + itStationImageInfo->nWidth - nOverlap) * m_CfgData.dComPressRatio;
				}
				else
				{
					sImagePixelRange.nMax = nImageWidthPixel + itStationImageInfo->nWidth - nOverlap;
				}
				sImagePixelRange.nSrcMax = nSrcImageWidthPixel + itStationImageInfo->nWidth - nOverlap;
			}
			nImageWidthPixel = sImagePixelRange.nMax;
			nSrcImageWidthPixel = sImagePixelRange.nSrcMax;
			sImagePixelRange.nImageRangePixel = nOverlap;
			sImagePixelRange.nImageWidth = itStationImageInfo->nWidth;
			//  [6/27/2023 zhaoliang]???—πÔøΩÔøΩÔøΩÔøΩÔø??????∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ????????
			if (nImageCount != sAlgInitParam.lstImageInfo.size() - 1)
				m_vcnMergeLinePos.push_back(nImageWidthPixel);
			m_vecnImageWidthPixel.push_back(sImagePixelRange);
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "AutoExtractRegion():" + strP + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return TRUE;
	}
	catch (...)
	{
		return TRUE;
	}
	return FALSE;
}
s_Status CCheck::MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage)
{
	s_Status sTatus;
	//?????????ÔøΩÔøΩ??∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?
	HObject ho_ConCatImg;
	GenEmptyObj(&ho_ConCatImg);
	GenEmptyObj(hoMergeImage);

	HTuple hv_offsetCol = 0;
	HTuple hv_offsetColConcat;

	HTuple hv_OverLap = 0;
	HTuple hv_OverLapConcat;

	HTuple hv_MergeImageWidth, hv_MergeImageHeight;

	if (lstHalconImageInfo.size() > 0)
	{
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;
		itsHalconImageInfo = lstHalconImageInfo.begin();

		list<s_OverLapRange>::iterator itsOverLapRange;

		list<s_StationImageInfo>::iterator itStationImageInfo;
		itStationImageInfo = sAlgInitParam.lstImageInfo.begin();

		for (; itsHalconImageInfo != lstHalconImageInfo.end(); itsHalconImageInfo++, itStationImageInfo++)
		{

			//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????ÔøΩÔøΩ????
			if (itsHalconImageInfo->nImageChannels == 1)
			{
				ConcatObj(ho_ConCatImg, itsHalconImageInfo->ho_Image, &ho_ConCatImg);
			}
			else if (itsHalconImageInfo->nImageChannels == 3)
			{
				HObject ho_ColorImage;
				Compose3(itsHalconImageInfo->ho_ImageR, itsHalconImageInfo->ho_ImageG, itsHalconImageInfo->ho_ImageB,
					&ho_ColorImage);
				ConcatObj(ho_ConCatImg, ho_ColorImage, &ho_ConCatImg);
			}

			if (itsHalconImageInfo->nImageInCameraID > 0)
			{
				//∆¥ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ∆´ÔøΩÔøΩ?????????????
				for (itsOverLapRange = sAlgInitParam.lstOverLapRange.begin(); itsOverLapRange != sAlgInitParam.lstOverLapRange.end(); itsOverLapRange++)
				{
					if (itsOverLapRange->nCameraID[0] == itsHalconImageInfo->nImageInCameraID ||
						itsOverLapRange->nCameraID[1] == itsHalconImageInfo->nImageInCameraID)
					{
						hv_OverLap = itsOverLapRange->dOverLapRange / itStationImageInfo->dResolutionH;
						hv_offsetCol = hv_offsetCol + (int)itStationImageInfo->nWidth - hv_OverLap;

						break;
					}
				}
			}
			else
			{
				hv_MergeImageHeight = (int)itStationImageInfo->nHeight;
				hv_MergeImageWidth = (int)itStationImageInfo->nWidth;
			}
			TupleConcat(hv_OverLapConcat, hv_OverLap, &hv_OverLapConcat);
			TupleConcat(hv_offsetColConcat, hv_offsetCol, &hv_offsetColConcat);
		}

		hv_MergeImageWidth += hv_offsetCol;
		int nImageNum;
		nImageNum = lstHalconImageInfo.size();
		TileImagesOffset(ho_ConCatImg, hoMergeImage,
			HTuple(nImageNum, 0), hv_offsetColConcat,
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			((int)hv_MergeImageWidth[0].D() + 3) / 4 * 4, hv_MergeImageHeight);
		if (m_nAppType == 4)
		{
			MirrorImage(*hoMergeImage, hoMergeImage, "row");
		}
	}

	return sTatus;
}
BOOL  CCheck::MergeErrorResult(vector<s_CamCheckResult> vecsCamCheckResult, vector <CRect>vecAutoExtRegionInfo, s_CheckResult &sCheckResult)
{
	double dOverLapL, dOverLapR; int nOverlap;
	for (int i = 0; i < vecsCamCheckResult.size() - 1; i += 2)
	{
		//????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? 
		if (vecsCamCheckResult[i].nCamID == 0) //??????0??1????????????
		{
			dOverLapL = vecsCamCheckResult[i].nImageWidth - vecsCamCheckResult[i].dRangeH / vecsCamCheckResult[i].dResolutionH;
			dOverLapR = vecsCamCheckResult[i].nImageWidth;
			nOverlap = vecsCamCheckResult[i].dRangeH / vecsCamCheckResult[i].dResolutionH;
			nOverlap = nOverlap / 4 * 4;
		}
		else
		{
			dOverLapL += vecsCamCheckResult[i].nImageWidth - vecsCamCheckResult[i].dRangeH / vecsCamCheckResult[i].dResolutionH;
			dOverLapR = dOverLapL + vecsCamCheckResult[i].dRangeH / vecsCamCheckResult[i].dResolutionH;
		}

		//?????????
		for (int m = 0; m < vecAutoExtRegionInfo.size() - 1; m++)
		{
			m_rcCheckReg.left = vecAutoExtRegionInfo[m].left;
			m_rcCheckReg.right = vecAutoExtRegionInfo[m + 1].right - vecAutoExtRegionInfo[m + 1].left + vecAutoExtRegionInfo[m].right - nOverlap;
		}

		HObject ho_MergeReg, ho_OverLapReg, ho_SelReg;
		GenEmptyObj(&ho_MergeReg);
		HTuple  hv_Num, hv_ClassifyTuple;
		BOOL bIsMerge = FALSE;
		list<s_sErrorInfo>::iterator itSErrorInfoL;
		list<s_sErrorInfo>::iterator itSErrorInfoR;
		//vector<list<s_sErrorInfo>::iterator > *itSErrorInfo;
		//itSErrorInfo = new vector<list<s_sErrorInfo>::iterator >[vecsCamCheckResult.size()];


		for (int k = i; k < MIN(i + 2, vecsCamCheckResult.size()); k = k + 2)
		{

			//itSErrorInfo= vecsCamCheckResult[k].sCheckResult.lstErrorInfo.begin();
			itSErrorInfoL = vecsCamCheckResult[k].sCheckResult.lstErrorInfo.begin();
			itSErrorInfoR = vecsCamCheckResult[k + 1].sCheckResult.lstErrorInfo.begin();
			for (; itSErrorInfoL != vecsCamCheckResult[k].sCheckResult.lstErrorInfo.end(); itSErrorInfoL++)
			{
				if (itSErrorInfoL->RectErrorReg.left >= dOverLapL && itSErrorInfoL->RectErrorReg.right <= dOverLapR)
				{
					GenRectangle1(&ho_OverLapReg, itSErrorInfoL->RectErrorReg.top, itSErrorInfoL->RectErrorReg.left,
						itSErrorInfoL->RectErrorReg.bottom, itSErrorInfoL->RectErrorReg.right);
					Union2(ho_MergeReg, ho_OverLapReg, &ho_MergeReg);
					bIsMerge = TRUE;
				}
				else
				{
					sCheckResult.nErrorCount++;
					sCheckResult.lstErrorInfo.push_back(*itSErrorInfoL);
				}
			}
			for (; itSErrorInfoR != vecsCamCheckResult[k + 1].sCheckResult.lstErrorInfo.end(); itSErrorInfoR++)
			{
				if (itSErrorInfoR->RectErrorReg.right + dOverLapL <= dOverLapR)
				{
					GenRectangle1(&ho_OverLapReg, itSErrorInfoR->RectErrorReg.top, dOverLapL + itSErrorInfoR->RectErrorReg.left,
						itSErrorInfoR->RectErrorReg.bottom, dOverLapL + itSErrorInfoR->RectErrorReg.right);
					Union2(ho_MergeReg, ho_OverLapReg, &ho_MergeReg);
					bIsMerge = TRUE;
				}
				else
				{
					sCheckResult.nErrorCount++;
					itSErrorInfoR->RectErrorReg.left = dOverLapL + itSErrorInfoR->RectErrorReg.left;
					itSErrorInfoR->RectErrorReg.right = dOverLapL + itSErrorInfoR->RectErrorReg.right;
					sCheckResult.lstErrorInfo.push_back(*itSErrorInfoR);
				}

			}
		}

		if (bIsMerge)
		{
			Connection(ho_MergeReg, &ho_MergeReg);
			CountObj(ho_MergeReg, &hv_Num);
			int nRealNum = hv_Num[0].D();
			for (int j = 0; j < hv_Num[0].L(); j++)
			{
				SelectObj(ho_MergeReg, &ho_SelReg, j + 1);
				hv_ClassifyTuple = HTuple();
				m_htZoomX = 1;
				m_htZoomY = 1;
				m_dCurImageCol = 0;
				//ClassifyErrType( m_hWorkStationImage , ho_MergeReg , ho_MergeReg , &ho_SelReg ,
				//				 &hv_ClassifyTuple , m_CfgData.nCheckMode );
				//GetErrResult( 0 , hv_ClassifyTuple[ j ].I( ) , ho_SelReg , sCheckResult );
				ErrorClass(m_hWorkStationImage, m_hWorkStationImage, ho_MergeReg, 0, 0, nRealNum, sCheckResult);
				//???????????????

				sCheckResult.nErrorCount++;
			}
		}
	}
	return TRUE;
}
void CCheck::PreProcessData(HObject ho_Image, HObject *ho_ImagePreprocessed, HTuple hv_DLClassifierHandle)
{
	HObject  ho_Region, ho_Rectangle, ho_ImageReduced;

	HTuple  hv_Row11, hv_Column11, hv_Row2, hv_Column2;
	HTuple  hv_PreprocessingGenParamName, hv_PreprocessingGenParamValue;

	GetDomain(ho_Image, &ho_Region);
	SmallestRectangle1(ho_Region, &hv_Row11, &hv_Column11, &hv_Row2, &hv_Column2);
	GenRectangle1(&ho_Rectangle, hv_Row11, hv_Column11, hv_Row2, hv_Column2);
	ReduceDomain(ho_Image, ho_Rectangle, &ho_ImageReduced);

	hv_PreprocessingGenParamName = "domain_handling";
	hv_PreprocessingGenParamValue = "crop_domain";
	Preprocess_dl_Classifier_images(ho_ImageReduced, &(*ho_ImagePreprocessed), hv_PreprocessingGenParamName,
		hv_PreprocessingGenParamValue, hv_DLClassifierHandle);
}
void CCheck::Preprocess_dl_Classifier_images(HObject ho_Images, HObject *ho_ImagesPreprocessed,
	HTuple hv_GenParamName, HTuple hv_GenParamValue, HTuple hv_DLClassifierHandle)
{

	HObject  ho_ObjectSelected, ho_ThreeChannelImage;
	HObject  ho_SingleChannelImage;

	HTuple  hv_ContrastNormalization, hv_DomainHandling;
	HTuple  hv_GenParamIndex, hv_ImageWidth, hv_ImageHeight;
	HTuple  hv_ImageRangeMin, hv_ImageRangeMax, hv_ImageNumChannels;
	HTuple  hv_ImageWidthInput, hv_ImageHeightInput, hv_EqualWidth;
	HTuple  hv_EqualHeight, hv_Type, hv_NumMatches, hv_NumImages;
	HTuple  hv_EqualByte, hv_RescaleRange, hv_ImageIndex, hv_NumChannels;

	hv_ContrastNormalization = "false";
	hv_DomainHandling = "full_domain";
	{
		HTuple end_val10 = (hv_GenParamName.TupleLength()) - 1;
		HTuple step_val10 = 1;
		for (hv_GenParamIndex = 0; hv_GenParamIndex.Continue(end_val10, step_val10); hv_GenParamIndex += step_val10)
		{
			if (0 != (HTuple(hv_GenParamName[hv_GenParamIndex]) == HTuple("contrast_normalization")))
			{
				hv_ContrastNormalization = HTuple(hv_GenParamValue[hv_GenParamIndex]);
			}
			else if (0 != (HTuple(hv_GenParamName[hv_GenParamIndex]) == HTuple("domain_handling")))
			{
				hv_DomainHandling = HTuple(hv_GenParamValue[hv_GenParamIndex]);
			}
			else
			{
				throw HException(("Unknown generic parameter: '" + HTuple(hv_GenParamName[hv_GenParamIndex])) + "'");
			}
		}
	}
	GetDlClassifierParam(hv_DLClassifierHandle, "image_width", &hv_ImageWidth);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_height", &hv_ImageHeight);

	GetDlClassifierParam(hv_DLClassifierHandle, "image_range_min", &hv_ImageRangeMin);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_range_max", &hv_ImageRangeMax);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_num_channels", &hv_ImageNumChannels);


	if (0 != (hv_DomainHandling == HTuple("full_domain")))
	{
		FullDomain(ho_Images, &ho_Images);
	}
	else if (0 != (hv_DomainHandling == HTuple("crop_domain")))
	{
		CropDomain(ho_Images, &ho_Images);
	}
	else
	{
		throw HException("Unsupported parameter value for 'domain_handling'");
	}

	GetImageSize(ho_Images, &hv_ImageWidthInput, &hv_ImageHeightInput);
	hv_EqualWidth = hv_ImageWidth.TupleEqualElem(hv_ImageWidthInput);
	hv_EqualHeight = hv_ImageHeight.TupleEqualElem(hv_ImageHeightInput);
	if (0 != (HTuple((hv_EqualWidth.TupleMin()) == 0).TupleOr((hv_EqualHeight.TupleMin()) == 0)))
	{
		ZoomImageSize(ho_Images, &ho_Images, hv_ImageWidth, hv_ImageHeight, "constant");
	}
	if (0 != (hv_ContrastNormalization == HTuple("true")))
	{
		ScaleImageMax(ho_Images, &ho_Images);
	}
	else if (0 != (hv_ContrastNormalization != HTuple("false")))
	{
		throw HException("Unsupported parameter value for 'contrast_normalization'");
	}
	GetImageType(ho_Images, &hv_Type);
	TupleRegexpTest(hv_Type, "byte|real", &hv_NumMatches);
	CountObj(ho_Images, &hv_NumImages);
	if (0 != (hv_NumMatches != hv_NumImages))
	{
		throw HException("Please provide only images of type 'byte' or 'real'.");
	}
	hv_EqualByte = hv_Type.TupleEqualElem("byte");
	if (0 != ((hv_EqualByte.TupleMax()) == 1))
	{
		if (0 != ((hv_EqualByte.TupleMin()) == 0))
		{
			throw HException("Passing mixed type images is not supported.");
		}
		ConvertImageType(ho_Images, &ho_Images, "real");
		hv_RescaleRange = (hv_ImageRangeMax - hv_ImageRangeMin) / 255.0;
		ScaleImage(ho_Images, &ho_Images, hv_RescaleRange, hv_ImageRangeMin);
	}
	else
	{
		//For real images it is assumed that the range is already correct
	}

	CountObj(ho_Images, &hv_NumImages);
	{
		HTuple end_val85 = hv_NumImages;
		HTuple step_val85 = 1;
		for (hv_ImageIndex = 1; hv_ImageIndex.Continue(end_val85, step_val85); hv_ImageIndex += step_val85)
		{
			SelectObj(ho_Images, &ho_ObjectSelected, hv_ImageIndex);
			CountChannels(ho_ObjectSelected, &hv_NumChannels);
			if (0 != (hv_NumChannels != hv_ImageNumChannels))
			{
				//
				if (0 != (HTuple(hv_NumChannels == 1).TupleAnd(hv_ImageNumChannels == 3)))
				{
					Compose3(ho_ObjectSelected, ho_ObjectSelected, ho_ObjectSelected, &ho_ThreeChannelImage
					);
					ReplaceObj(ho_Images, ho_ThreeChannelImage, &ho_Images, hv_ImageIndex);
				}
				else if (0 != (HTuple(hv_NumChannels == 3).TupleAnd(hv_ImageNumChannels == 1)))
				{
					Rgb1ToGray(ho_ObjectSelected, &ho_SingleChannelImage);
					ReplaceObj(ho_Images, ho_SingleChannelImage, &ho_Images, hv_ImageIndex);
				}
				else
				{
					throw HException("Number of channels not supported. Please provide a grayscale or an RGB image.");
				}
			}
		}
	}
	(*ho_ImagesPreprocessed) = ho_Images;
}
BOOL CCheck::DLClassifyErrType(HObject &Hobj, string &strClass, float &dProb)
{
	try
	{
		CString str;
		HTuple htT1, htT2;
		CountSeconds(&htT1);
		cv::Mat img = HObject2Mat(Hobj);//HImageToIplImage

		CountSeconds(&htT2);
		double dTime = htT2[0].D() - htT1[0].D();
		str.Format("time:%fms", dTime * 1000);
		typedef std::vector<Prediction>(*UseNet)(cv::Mat& img, int N);
		UseNet UseNet_;
		if (m_hCaffeDll1 == NULL)
		{
			return TRUE;
		}

		UseNet_ = (UseNet)GetProcAddress(m_hCaffeDll1, MAKEINTRESOURCE(2));

		vector<Prediction> result = UseNet_(img, 4);

		strClass = result[0].first;
		dProb = result[0].second;
		return TRUE;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "ClassifyErrType():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "ClassifyErrType()??");
		return FALSE;
	}
}
BOOL CCheck::ClassifyErrType(HObject ho_Image, HObject ho_WhiteErrReg, HObject ho_BlackErrReg, HObject *ho_ClassifyErrReg,
	HTuple *hv_ClassifyTuple, int nCheckMode)
{
	try
	{
		return TRUE;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "ClassifyErrType():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strE.c_str());
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "ClassifyErrType()??");
		return FALSE;
	}
}
void CCheck::ReadErrType()
{
	//  [1/21/2022 zhaoliang]??????????
	m_strErrConfigPath.Format("%s\\SysConfig\\SysErrType.ini", m_FileOperate.GetCurrentAppPath());
	m_vecErrType.clear();
	CString strKey, strValue;
	int nAlgCount = GetPrivateProfileInt("??????", "??????", 0, m_strErrConfigPath);
	for (int i = 0; i < nAlgCount; i++)
	{
		strKey.Format("??%d", i);
		int nAlgID = GetPrivateProfileInt(strKey, "???", 0, m_strErrConfigPath);
		int nErr = GetPrivateProfileInt(strKey, "??????????", 0, m_strErrConfigPath);
		for (int j = 0; j < nErr; j++)
		{
			s_ErrType sErrType;
			sErrType.nAlgID = nAlgID;
			strKey.Format("??%d????%d", i, j);
			sErrType.nErrID = GetPrivateProfileInt(strKey, "???", 0, m_strErrConfigPath);
			
			
			{
				GetPrivateProfileString(strKey, "????", "", strValue.GetBuffer(256), 256, m_strErrConfigPath);
			}
			if(m_cLanguage.m_nLanguage==1)
			{
				GetPrivateProfileString(strKey, "???????", "", strValue.GetBuffer(256), 256, m_strErrConfigPath);
			}
			sprintf_s(sErrType.cErrName, strValue.GetBuffer(strValue.GetLength()));
			m_vecErrType.push_back(sErrType);
		}
	}
}
void CCheck::ReadErrorType()
{
	CString strErrorTypeFile, strCurrentPath;
	strCurrentPath = m_FileOperate.GetCurrentAppPath();

	strErrorTypeFile.Format("%s\\SysConfig\\SysErrType.ini", strCurrentPath);
	CString strName;
	char cValue[1000];
	GetPrivateProfileString("??0", "??????????", "14", cValue, 100, strErrorTypeFile);
	int nTypeNum = atoi(cValue);

	m_vecErrorType.clear();
	s_ErrorType sErrorType;
	

	for (int i = 0; i < nTypeNum; i++)
	{
		CString strLanguage[MAXLANGUAGENUM];

		strName.Format("??0????%d", i);
		GetPrivateProfileString(strName, "???", "1", cValue, 100, strErrorTypeFile);
		sErrorType.nErrorType = atoi(cValue);
		
		
		GetPrivateProfileString(strName, "????", "", cValue, 100, strErrorTypeFile);
		sErrorType.strErrorType.Format("%s", cValue);

		if(m_cLanguage.m_nLanguage>0)
		{
			CString strKey;
			for(int j=1;j<m_cLanguage.m_nLanguageNum;j++)
			{
				strKey.Format("????%d????",j);
				GetPrivateProfileString(strName,strKey,sErrorType.strErrorType.GetBuffer(),cValue,100,strErrorTypeFile);
				strLanguage[j-1].Format("%s",cValue);
				WritePrivateProfileString(strName,strKey, cValue, strErrorTypeFile);
			}
			for(int k=0;k<m_cLanguage.m_nLanguageNum-1;k++)
			{
				sErrorType.strLanguage[k]=strLanguage[k];
			}
		}
		

		//  [3/19/2023 zhaoliang]//????????ÔøΩÔøΩ??ÔøΩÔøΩ???
		GetPrivateProfileString(strName, "????????ÔøΩÔøΩ", "0", cValue, 100, strErrorTypeFile);
		sErrorType.bIsJudgeDX = atoi(cValue);


		GetPrivateProfileString(strName, "???????", "0", cValue, 100, strErrorTypeFile);
		sErrorType.nJudgeType = atoi(cValue);

		if (sErrorType.nErrorType == 14)
		{
			//AfxMessageBox(cValue);
		}

		GetPrivateProfileString(strName, "??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", " ", cValue, 100, strErrorTypeFile);
		sErrorType.strLargeErrName.Format("%s", cValue);

		GetPrivateProfileString(strName, "ÔøΩÔøΩÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", " ", cValue, 100, strErrorTypeFile);
		sErrorType.strSmallErrName.Format("%s", cValue);

		GetPrivateProfileString(strName, "ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????", " ", cValue, 100, strErrorTypeFile);
		sErrorType.strErrName.Format("%s", cValue);

		sErrorType.vecLeiBie.clear();
		m_vecErrorType.push_back(sErrorType);
	}
}
//  [8/8/2023 zhaoliang]???????????????ÔøΩÔøΩ?????????
CString CCheck::GetChineseErrDes(CString str)
{
	try
	{
		if(m_cLanguage.m_nLanguage>0)
		{
			for(int i=0;i<m_vecErrorType.size();i++)
			{
				if(m_vecErrorType[i].strLanguage[m_cLanguage.m_nLanguage-1]==str)
				{
					return m_vecErrorType[i].strErrorType;
				}
			}
		}
	}
	catch(...)
	{
		return str;
	}
	return str;
}
CString CCheck::GetErrDescrption(int nAlgID, int nErrID)
{
	CString strDescrption;
	for (int i = 0; i < m_vecErrType.size(); i++)
	{
		if (m_vecErrType[i].nAlgID == nAlgID)
		{
			if (m_vecErrType[i].nErrID == nErrID)
			{
				strDescrption.Format("%s", m_vecErrType[i].cErrName);
				break;
			}
		}
	}
	return strDescrption;
}
void CCheck::set_error_description(int nErrorType, char* cErrorDescription)
{
	for (int i = 0; i < m_vecErrorType.size(); i++)
	{
		if (nErrorType == m_vecErrorType.at(i).nErrorType)
		{
			sprintf(cErrorDescription, m_vecErrorType[i].strErrorType);
			break;
		}
	}
}
//  [3/18/2023 zhaoliang]
void CCheck::set_error_description(int nErrorType, char* cErrorDescription, BOOL bIsBigErr)
{
	for (int i = 0; i < m_vecErrorType.size(); i++)
	{
		if (nErrorType == m_vecErrorType.at(i).nErrorType)
		{
			if (m_vecErrorType.at(i).bIsJudgeDX)
			{
				if (bIsBigErr)
				{
					sprintf(cErrorDescription, "??%s", m_vecErrorType[i].strErrorType);
				}
				else
				{
					sprintf(cErrorDescription, "ÔøΩÔøΩ%s", m_vecErrorType[i].strErrorType);
				}
			}
			else
			{
				sprintf(cErrorDescription,m_vecErrorType[i].strErrorType);
			}
			break;
		}
	}
}
//  [3/19/2023 zhaoliang]????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????????????
void	CCheck::Set_ErrName_DefectShow(int nErrorType, char* cErrorDescription, BOOL bIsBigErr)
{
	for (int i = 0; i < m_vecErrorType.size(); i++)
	{
		if (nErrorType == m_vecErrorType.at(i).nErrorType)
		{
			if (m_vecErrorType.at(i).bIsJudgeDX)
			{
				if (bIsBigErr)
				{
					sprintf(cErrorDescription, m_vecErrorType[i].strLargeErrName);
				}
				else
				{
					sprintf(cErrorDescription, m_vecErrorType[i].strSmallErrName);
				}
			}
			else
			{
				sprintf(cErrorDescription, m_vecErrorType[i].strErrName);
			}
			break;
		}
	}
}
//  [3/18/2023 zhaoliang]ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????ÔøΩÔøΩ??? ?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩ??ÔøΩÔøΩ???
BOOL CCheck::ErrCompareRange(int ErrType, double dErrAreaValue,BOOL &bIsBigError)
{
	if (dErrAreaValue > m_CfgData.m_vecErrRangeSet[ErrType].dMax)
	{
		bIsBigError = TRUE;
		return TRUE;
	}
	else if (dErrAreaValue > m_CfgData.m_vecErrRangeSet[ErrType].dMin)
	{
		bIsBigError = FALSE;
		return TRUE;
	}

	return FALSE;
}
BOOL CCheck::ErrCompareMinArea(int ErrType, double dErrAreaValue)
{
	

	double dMinErrArea;
	switch (ErrType)
	{
	case LB_ET_BLACK:
		dMinErrArea = double(m_CfgData.dMinErrBlackArea);
		break;
	case LB_ET_WHITE:
		dMinErrArea = double(m_CfgData.dMinErrWhiteArea);
		break;
	case LB_ET_FOLD:
		dMinErrArea = double(m_CfgData.dMinErrFoldArea);
		break;
	case LB_ET_HOLE:
		dMinErrArea = double(m_CfgData.dMinErrHoleArea);
		break;
	case LB_ET_LINE:
		dMinErrArea = double(m_CfgData.dMinErrLineArea);
		break;
	case LB_ET_FOREIGN:
		dMinErrArea = double(m_CfgData.dMinErrForeignArea);
		break;
	case LB_ET_GLUEBLOCK:
		dMinErrArea = double(m_CfgData.dMinErrGlueBlockArea);
		break;
	case LB_ET_DUST:
		dMinErrArea = double(m_CfgData.dMinErrDushArea);
		break;
	case LB_ET_POTEHOLE:
		dMinErrArea = double(m_CfgData.dMinErrPotHoleArea);
		break;
	case LB_ET_CHROMATICSPOT:
		dMinErrArea = double(m_CfgData.dMinErrChromaticsPotArea);
		break;
	case LB_ET_BLUEDOT:
		dMinErrArea = double(m_CfgData.dMinErrBlueDotArea);
		break;
	case LB_ET_BUMPDOT:
		dMinErrArea = double(m_CfgData.dMinErrBumpDotArea);
		break;
	case LB_ET_STREAK:
		dMinErrArea = double(m_CfgData.dMinErrStreakArea);
		break;
	case LB_ET_LACERATIONS:
		dMinErrArea = double(m_CfgData.dMinErrLacerationsArea);
		break;
	case LB_ET_BLACKLINE:
		dMinErrArea = double(m_CfgData.dMinBlackLineArea);
		break;
	default:
		dMinErrArea = int(0.01);
		break;
	}

	if (ErrType == LB_ET_FOLD)
	{
		CString str;
		str.Format("???=.4f ???????%.2f", dErrAreaValue, dMinErrArea);
		//AfxMessageBox(str);
	}

	if (dErrAreaValue > dMinErrArea)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
BOOL CCheck::ErrCompareMinRa(int ErrType, double dErrRaValue)
{
	double dMinErrRa;
	switch (ErrType)
	{
	case LB_ET_BLACK:
		dMinErrRa = double(m_CfgData.dMinErrBlackArea);
		break;
	case LB_ET_WHITE:
		dMinErrRa = double(m_CfgData.dMinErrWhiteArea);
		break;
	case LB_ET_FOLD:
		dMinErrRa = double(m_CfgData.dMinErrFoldArea);
		break;
	case LB_ET_HOLE:
	{
		dMinErrRa = double(m_CfgData.dMinErrHoleArea);
		/*CString str;
		str.Format("nErrType=%d dMinErrRa=%.4f ra=%.4f", ErrType, dMinErrRa,dErrRaValue);
		AfxMessageBox(str);*/
	}
		break;
	case LB_ET_LINE:
		dMinErrRa = double(m_CfgData.dMinErrLineArea);
		break;
	case LB_ET_FOREIGN:
		dMinErrRa = double(m_CfgData.dMinErrForeignArea);
		break;
	case LB_ET_GLUEBLOCK:
		dMinErrRa = double(m_CfgData.dMinErrGlueBlockArea);
		break;
	case LB_ET_DUST:
		dMinErrRa = double(m_CfgData.dMinErrDushArea);
		break;
	case LB_ET_POTEHOLE:
		dMinErrRa = double(m_CfgData.dMinErrPotHoleArea);
		break;
	case LB_ET_CHROMATICSPOT:
		dMinErrRa = double(m_CfgData.dMinErrChromaticsPotArea);
		break;
	case LB_ET_BLUEDOT:
		dMinErrRa = double(m_CfgData.dMinErrBlueDotArea);
		break;
	case LB_ET_BUMPDOT:
		dMinErrRa = double(m_CfgData.dMinErrBumpDotArea);
		break;
	case LB_ET_STREAK:
		dMinErrRa = double(m_CfgData.dMinErrStreakArea);
		break;
	case LB_ET_LACERATIONS:
		dMinErrRa = double(m_CfgData.dMinErrLacerationsArea);
		break;
	case LB_ET_BLACKLINE:
		dMinErrRa = double(m_CfgData.dMinBlackLineArea);
		break;
	default:
		dMinErrRa = int(0.01);
		break;
	}

	if (ErrType == LB_ET_FOLD)
	{
		CString str;
		str.Format("???=.4f ???????%.2f", dErrRaValue, dMinErrRa);
		//AfxMessageBox(str);
	}

	if (dErrRaValue > dMinErrRa)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
BOOL CCheck::GetErrResult(int nRegID, int nErrType, HObject ho_ErrReg, s_CheckResult &sCheckResult, BOOL bIsZoomCheck, BOOL bIsLowCotrastLine)
{
	int nErrorID = 0;
	CString strTmp="???";
	try
	{
		s_sErrorInfo sErrInfo;
		//  [3/18/2023 zhaoliang]?ÔøΩÔøΩ???????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
		BOOL bIsBigErr = FALSE;

		HTuple lRow1, lCol1, lRow2, lCol2, hArea, hSum;
		sErrInfo.nROIIndex = nRegID;
		sErrInfo.nAlgType = 8;
		sErrInfo.nInnerTypeID = LB_AT_ALL;
		sErrInfo.bytErrorType = nErrType;
		SetRect(&sErrInfo.RectErrorReg, 1, 1, 1, 1);
		nErrorID=1;

		//?????????????ÔøΩÔøΩ??
		sErrInfo.nResvered[0] = m_rcCheckReg.left;
		sErrInfo.nResvered[1] = m_rcCheckReg.right;
		int nAreaIndex = 9;
		if (m_vecnImageWidthPixel.size() != 1&& m_vecnImageWidthPixel.size()>0)
		{
			vector<s_ProductEdge>  vecsProductEdge;
			GetProductEdgePosInSingleCam(m_rcCheckReg.left, m_rcCheckReg.right, vecsProductEdge);
			for (int i = 0; i < vecsProductEdge.size(); i++)
			{
				sErrInfo.nResvered[2 * i + 2] = vecsProductEdge[i].nLeft;
				sErrInfo.nResvered[2 * i + 3] = vecsProductEdge[i].nRight;
			}
		}
		else
		{
			sErrInfo.nResvered[2] = m_rcCheckReg.left;
			sErrInfo.nResvered[3] = m_rcCheckReg.right;
		}


		nErrorID = 2;
		//  [6/29/2017 zhaoliang] ???????????????
		HObject ho_InterSection, hoSelObj,hoCenter, hoReduceImage,ho_InterSectionDark,ho_InterSectionLight, ho_InterSectionCam,hoSelZoomObj;
		HTuple  htNum, htArea, htRow, htCol, hv_Ra, hv_Rb, hv_Phi, htIndexSplit;
		HTuple  htAreaD, htRowD, htColD, htAreaL, htRowL, htColL,hvMean,hvDev, hvMeanCenter, hvDevCenter,hvThresh;
		HTuple  htlRow1D, htlCol1D, htRow2D, htlCol2D, htlRow1L, htlCol1L, htRow2lL, htlCol2L;
		HTuple  ho_InterAreaCam, ho_InterRowCam, ho_InterColCam;
		GenEmptyRegion(&ho_InterSectionDark);
		GenEmptyRegion(&ho_InterSectionLight);
		CountObj(ho_ErrReg, &htNum);

		nErrorID = 3;
		BOOL bIsLight=FALSE;
		double dResH, dResV;
		dResH = dResV = 1;
		for (int i = 0; i < htNum[0].L(); i++)
		{
			SelectObj(ho_ErrReg, &hoSelObj, i + 1);

			//  [11/5/2023 zhaoliang]??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ???? ?????????????????????
			HTuple hvIsSubSet = 0;
			int nErrInCamID = 0;
			if (m_vecsOriImage.size() > 0)
			{
				for (int ii = 0; ii < m_vecsOriImage.size(); ii++)
				{
					TestSubsetRegion(hoSelObj, m_vecsOriImage[i].hoCheckImage, &hvIsSubSet);
					if (hvIsSubSet == 1)
					{
						list<s_StationImageInfo>::iterator itStationImageInfo;
						itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();
						advance(itStationImageInfo, ii);
						m_dResolutionH = itStationImageInfo->dResolutionH;
						m_dResolutionV = itStationImageInfo->dResolutionV;
						m_dResolution = sqrt(m_dResolutionH*m_dResolutionV);
						nErrInCamID = ii;
						break;
					}
				}
			}
			else
			{

			}

			//  [11/13/2022 zhaoliang] //?ÔøΩÔøΩ?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ???????????ÔøΩÔøΩ??????
			HTuple hvMeanErr, hvDevErr;
			Intersection(hoSelObj, m_hoDarkErr, &ho_InterSectionDark);
			Intersection(hoSelObj, m_hoLightErr, &ho_InterSectionLight);
			Intensity(hoSelObj, m_hWorkStationImage, &hvMeanErr, &hvDevErr);
			double dGrayMean = 0;
			if (m_vecsOriImage.size() > 0)
			{
				dGrayMean = m_vecsOriImage[nErrInCamID].dGrayMean;
			}
			else
			{
				HTuple hvMeanImg, hvDevImg;
				Intensity(m_vecReducedImge[0], m_vecReducedImge[0], &hvMeanImg, &hvDevImg);
				dGrayMean = hvMeanImg[0].D();
			}
			if (hvMeanErr<dGrayMean)
			{
				bIsLight = FALSE;
			}
			else
			{
				bIsLight = TRUE;
			}
			
			//  [4/16/2023 zhaoliang]
			if (!bIsLowCotrastLine)//???????????????
			{
				if (m_CfgData.bSecondThreshold)//m_sClientName == "???????"
				{
					//  [4/12/2023 zhaoliang]?????—πÔøΩÔøΩÔøΩÔøΩÔø?????????????? ?????????????????
					if (m_CfgData.bIsComPressCheck)
					{
						if (m_CfgData.dComPressRatio < 1)
						{
							DilationRectangle1(hoSelObj, &hoSelObj, 3 / m_CfgData.dComPressRatio, 3 / m_CfgData.dComPressRatio);
						}
					}

					ReduceDomain(m_hWorkStationImage, hoSelObj, &hoReduceImage);


					nErrorID = 4;

					//  [11/13/2022 zhaoliang] //?ÔøΩÔøΩ?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ?????????????????????? ??????????????ÔøΩÔøΩ??????????
					Intersection(hoSelObj, m_hoDarkErr, &ho_InterSectionDark);
					Intersection(hoSelObj, m_hoLightErr, &ho_InterSectionLight);

					nErrorID = 5;

					AreaCenter(ho_InterSectionDark, &htAreaD, &htRowD, &htColD);
					AreaCenter(ho_InterSectionLight, &htAreaL, &htRowL, &htColL);


					nErrorID = 6;
					//  [10/15/2023 zhaoliang]???????t?????????????
					if(LB_ET_BUMPDOT==nErrType)
					{
						HObject hoThreshLReg,hoThreshDReg,hoRegionUnion;
						LocalThreshold(hoReduceImage, &hoThreshDReg, "adapted_std_deviation", "dark", "scale", m_CfgData.dDynBlack*0.95);
						LocalThreshold(hoReduceImage, &hoThreshLReg, "adapted_std_deviation", "light", "scale", m_CfgData.dDynWhite*1.1);
						Union2 (hoThreshDReg, hoThreshLReg, &hoRegionUnion);
						ClosingCircle (hoRegionUnion, &hoRegionUnion, 3.5);
						Connection (hoRegionUnion, &hoRegionUnion);
						SelectShapeStd(hoRegionUnion, &hoSelObj, "max_area", 70);
					}
					else
					{
						//  [11/16/2022 zhaoliang]?????ÔøΩÔøΩ?????ÔøΩÔøΩ???
						if ((htAreaD == 0 || htAreaD.TupleLength() == 0) && htAreaL > 0)
						{
							//hoSelObj = ho_InterSectionLight;
							//  [9/26/2023 zhaoliang]???—πÔøΩÔøΩÔøΩÔøΩÔø?????????????
							BinaryThreshold(hoReduceImage, &hoSelObj, "max_separability", "light", &hvThresh);
							//WriteImage(hoReduceImage, "bmp", 0, HTuple("D://hoReduceImageL.bmp"));
							//WriteObject(hoSelObj,"D://hoReduceImageL.hobj");
							if (m_CfgData.nClassfiyMethod == 0 && nErrType != LB_ET_FOLD)
							{
								sErrInfo.bytErrorType = LB_ET_WHITE;
								nErrType = sErrInfo.bytErrorType;
							}
						}
						else if (htAreaD > 0 && (htAreaL == 0 || htAreaL.TupleLength() == 0))
						{
							//hoSelObj = ho_InterSectionDark;
							//  [9/26/2023 zhaoliang]???—πÔøΩÔøΩÔøΩÔøΩÔø?????????????
							BinaryThreshold(hoReduceImage, &hoSelObj, "max_separability", "dark", &hvThresh);
							//WriteImage(hoReduceImage, "bmp", 0, HTuple("D://hoReduceImageD.bmp"));
							//WriteObject(hoSelObj,"D://hoReduceImageD.hobj");
							//  [11/15/2022 zhaoliang]?????????????
							if (m_CfgData.nClassfiyMethod == 0 && nErrType != LB_ET_FOLD)
							{
								sErrInfo.bytErrorType = LB_ET_BLACK;
								nErrType = sErrInfo.bytErrorType;
							}
						}
						else
						{
							nErrorID = 7;
							SmallestRectangle1(ho_InterSectionDark, &htlRow1D, &htlCol1D, &htRow2D, &htlCol2D);
							SmallestRectangle1(ho_InterSectionLight, &htlRow1L, &htlCol1L, &htRow2lL, &htlCol2L);
							//  [11/16/2022 zhaoliang]?????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?? ?ÔøΩÔøΩ????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
							if (htlRow1D >= htlRow1L&&htlCol1D >= htlCol1L&&htRow2D <= htRow2lL&&htlCol2D <= htlCol2L && m_sClientName != "???????")
							{
								hoSelObj = ho_InterSectionDark;

								//WriteObject(hoSelObj,"D://hoReduceImageATD1.hobj");
							}
							else
							{

								AreaCenter(hoSelObj, &htArea, &htRow, &htCol);
								GenCircle(&hoCenter, htRow, htCol, 2);

								nErrorID = 8;

								//  [11/14/2022 zhaoliang]?ÔøΩÔøΩ?????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??
								Intensity(hoSelObj, m_hWorkStationImage, &hvMean, &hvDev);
								Intensity(hoCenter, m_hWorkStationImage, &hvMeanCenter, &hvDevCenter);

								nErrorID = 9;

								if (hvMeanCenter <= hvMean/* && m_sClientName != "???????"*/)
								{
									if (hvDev <= 10)
									{
										hoSelObj = ho_InterSectionDark;
										nErrorID = 101;
									}
									else
									{
										//  [4/12/2023 zhaoliang]????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????????? ??y?????????????
										HTuple hvIsSubSet = 0;
										for (int ii = 0; ii < m_vecsOriImage.size(); ii++)
										{
											TestSubsetRegion(hoSelObj, m_vecsOriImage[i].hoCheckImage, &hvIsSubSet);
											if (hvIsSubSet == 1)
											{
												Threshold(hoReduceImage, &hoSelObj, 0, MAX(m_vecsOriImage[ii].dGrayMean - m_CfgData.dToleranceBlack, 0));
												//WriteObject(hoSelObj,"D://hoReduceImageATD2.hobj");
												break;
											}
										}
										if (hvIsSubSet == 0)
										{
											BinaryThreshold(hoReduceImage, &hoSelObj, "max_separability", "dark", &hvThresh);
											//WriteObject(hoSelObj,"D://hoReduceImageATD3.hobj");
										}


										nErrorID = 102;
									}
									//  [11/15/2022 zhaoliang]?????????????
									if (m_CfgData.nClassfiyMethod == 0 && nErrType != LB_ET_FOLD)
									{
										sErrInfo.bytErrorType = LB_ET_BLACK;
										nErrType = sErrInfo.bytErrorType;
									}
								}
								else
								{
									if (hvDev <= 10)
									{
										hoSelObj = ho_InterSectionLight;
										nErrorID = 111;
									}
									else
									{
										BinaryThreshold(hoReduceImage, &hoSelObj, "max_separability", "light", &hvThresh);
										//WriteObject(hoSelObj,"D://hoReduceImageATL.hobj");
										nErrorID = 112;
									}

									if (m_CfgData.nClassfiyMethod == 0 && nErrType != LB_ET_FOLD)
									{
										sErrInfo.bytErrorType = LB_ET_WHITE;
										nErrType = sErrInfo.bytErrorType;
									}
								}
							}
						}
					}
				}
			}
			

			AreaCenter(hoSelObj, &htArea, &htRow, &htCol);
			Intensity(hoSelObj, m_hWorkStationImage, &hvMean, &hvDev);
			//  [11/2/2023 zhaoliang]???????????????????????????????
			sErrInfo.vcCheckResultCode.clear();
			sErrInfo.vcCheckResultCode.push_back((int)hvMean[0].D());

			nErrorID = 12;
			int num = htArea.TupleLength();
			if (htArea == 0||num==0)
			{
				if (num == 0)
				{
					CString strError;
					strError.Format("GetErrResult-AreaCenter-???????=%d", num);
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strError);
				}
				continue;
			}

			SmallestRectangle1(hoSelObj, &lRow1, &lCol1, &lRow2, &lCol2);

			nErrorID = 13;

			num = lRow1.TupleLength();
			
			strTmp.Format("??ÔøΩW??=%d ", num);
			if (lRow1.TupleLength() > 0)
			{
				SetRect(&sErrInfo.RectErrorReg, lCol1[0].D(), lRow1[0].D(), lCol2[0].D(), lRow2[0].D());
			}
			else
			{
				CString strError;
				strError.Format("GetErrResult-SetRect-??ÔøΩW??%d", lRow1.TupleLength());
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strError);
				SetRect(&sErrInfo.RectErrorReg, 1, 1, 1, 1);
				WriteObject(hoSelObj, "D://hoSelObj.hobj");
			}

			nErrorID = 14;

			//????????????
			EllipticAxis(hoSelObj, &hv_Ra, &hv_Rb, &hv_Phi);

			nErrorID = 15;

			sErrInfo.nErrIDInSplit = 1;

			nErrorID = 16;

			double dRes, dResH, dResV;

			dRes = m_dResolution;
			dResH = m_dResolutionH;
			dResV = m_dResolutionV;

			nErrorID = 17;

			//  [4/12/2023 zhaoliang]???????????????
			sErrInfo.nResvered[nAreaIndex] = htArea[0].D();

			if (m_CfgData.dErrAreaRes != 0)
			{
				sErrInfo.dArea = htArea[0].D() * m_CfgData.dErrAreaRes;
				dRes = sqrt(m_CfgData.dErrAreaRes);
				dResH = dResV = dRes;

				nErrorID = 18;
			}
			else
			{
				double   dLastRes = 0;
				double   dLastResH = 0;
				double   dLastResV = 0;
				//  [11/10/2022 zhaoliang] ???ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???ÔøΩÔøΩ????????????  
				double  dErrCenter = htCol[0].D();

				//  [11/15/2022 zhaoliang]?ÔøΩÔøΩ?ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????
				int m = 0;
				if (m_CfgData.nCalibMethod == 0) //?????ÔøΩÔøΩ?
				{
					HObject hoCamImage;
					list<s_StationImageInfo>::iterator itStationImageInfo;
					itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();
					for (m = 0; m < m_vecReducedImge.size(); m++, itStationImageInfo++)
					{
						hoCamImage = m_vecReducedImge[m];
						
						Intersection(hoSelObj, hoCamImage, &ho_InterSectionCam);
						AreaCenter(ho_InterSectionCam, &ho_InterAreaCam, &ho_InterRowCam, &ho_InterColCam);
						if (ho_InterAreaCam > 0)
						{
							dResH = itStationImageInfo->dResolutionH;
							dResV = itStationImageInfo->dResolutionV;
							dRes = dResH*dResV;
							break;
						}
					}
				}
				else if (m_CfgData.nCalibMethod == 1) //ÔøΩÔøΩ?ÔøΩÔøΩ?ÔøΩÔøΩ?
				{
					dResH = m_dResolutionH;
					dResV = m_dResolutionV;
					dRes = dResH*dResV;
				}
				else if (m_CfgData.nCalibMethod == 2)//??????????? ????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ?????????
				{
					dResH = m_dResolutionH;
					dResV = m_dResolutionV;
					dRes = dResH*dResV;

					double dErrL = lCol1[0].D();
					double dErrR = lCol1[0].D();
					HObject hoRegInterSetion,hoSel;
					HTuple  htAreaCalib, htRowCalib, htColCalib,hvNum;
					Intersection(m_HoMeterObjectSplit, hoSelObj, &hoRegInterSetion);
					CountObj(hoRegInterSetion, &hvNum);
					AreaCenter(hoRegInterSetion, &htAreaCalib, &htRowCalib, &htColCalib);
					for (int i = 0; i < hvNum; i++)
					{
						//??ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ??????????????ÔøΩÔøΩ?????? ???????????
						sErrInfo.dArea += htAreaCalib[i].D()*m_vecMeterResSplit[i].dPosRes*dResV;
					}
				}
				
				nErrorID = 19;
				if (m_CfgData.nCalibMethod != 2)
				{
					for (int i = 0; i < m_vecErrResSplit.size(); i++)
					{
						if (m_vecErrResSplit[i].nErrorType == nErrType)
						{
							for (int j = 0; j < m_vecErrResSplit[i].vecErrSplitCalib.size(); j++)
							{
								if (m_CfgData.nCalibMethod == 0)
								{
									if (j == 0)
									{
										if (htArea[0].D() <= m_vecErrResSplit[i].vecErrSplitCalib[j].nMax)
										{
											dLastRes = m_vecErrResSplit[i].vecErrSplitCalib[j].dRes;
											//  [11/15/2022 zhaoliang]??????????????????
											dResH = sqrt(dLastRes / dRes)*dResH;
											dResV = sqrt(dLastRes / dRes)*dResV;
											break;
										}
									}
									else
									{
										if (m_vecErrResSplit[i].vecErrSplitCalib[j].nMin < htArea[0].D() && htArea[0].D() <= m_vecErrResSplit[i].vecErrSplitCalib[j].nMax)
										{
											dLastRes = m_vecErrResSplit[i].vecErrSplitCalib[j].dRes;
											//  [11/15/2022 zhaoliang]??????????????????
											dResH = sqrt(dLastRes / dRes)*dResH;
											dResV = sqrt(dLastRes / dRes)*dResV;
											break;
										}
									}
								}
								else if (m_CfgData.nCalibMethod == 1)
								{
									if (j == 0)
									{
										if (dErrCenter <= m_vecErrResSplit[i].vecErrSplitCalib[j].nMaxPos)
										{
											dLastRes = m_vecErrResSplit[i].vecErrSplitCalib[j].dPosRes;
											//  [11/15/2022 zhaoliang]??????????????????
											dResH = sqrt(dLastRes / dRes)*dResH;
											dResV = sqrt(dLastRes / dRes)*dResV;
											break;
										}
									}
									else
									{
										if (m_vecErrResSplit[i].vecErrSplitCalib[j].nMinPos < dErrCenter && dErrCenter <= m_vecErrResSplit[i].vecErrSplitCalib[j].nMaxPos)
										{
											dLastRes = m_vecErrResSplit[i].vecErrSplitCalib[j].dPosRes;
											dResH = sqrt(dLastRes / dRes)*dResH;
											dResV = sqrt(dLastRes / dRes)*dResV;
											break;
										}
									}
								}
							}
						}
					}
					nErrorID = 20;

					if (dLastRes == 0)
					{
						dLastRes = m_dResolutionH * m_dResolutionV;
					}

					nErrorID = 21;

					if (m_CfgData.nCalibMethod == 0)
					{
						//  [11/15/2022 zhaoliang]?????????????????????????????*??????? ???????????????0??????
						if (m != 0)
						{
							sErrInfo.dArea = htArea[0].D() * dRes*(dLastRes / (m_dResolutionH*m_dResolutionV));
						}
						else
						{
							sErrInfo.dArea = htArea[0].D()*dLastRes;
						}
					}
					else if (m_CfgData.nCalibMethod == 1)
					{
						sErrInfo.dArea = htArea[0].D()*dLastRes;
					}
				}
				

				nErrorID = 22;
			}
			if (m_CfgData.dErrWidRes != 0 && m_CfgData.dErrHeiRes != 0)
			{
				sErrInfo.dRa = 2 * hv_Ra[0].D()*m_CfgData.dErrWidRes;
				sErrInfo.dRb = 2 * hv_Rb[0].D()*m_CfgData.dErrHeiRes;
				nErrorID = 23;
			}
			else
			{
				//??ÔøΩÔøΩ????????????????
				CalSizeByPythagorean(hoSelObj, hv_Ra, hv_Rb, dResH, dResV);
				sErrInfo.dRa = hv_Ra[0].D();
				sErrInfo.dRb = hv_Rb[0].D();

				/*sErrInfo.dRa = 2 * hv_Ra[0].D()*dResH;
				sErrInfo.dRb = 2 * hv_Rb[0].D()*dResV;*/
				nErrorID = 24;
			}
			if (sErrInfo.dRa == 0)
			{
				HTuple   hvRegionWidth, hvRegionHei;
				RegionFeatures(hoSelObj, "width", &hvRegionWidth);
				RegionFeatures(hoSelObj, "height", &hvRegionHei);
				if (hvRegionWidth > hvRegionHei)
				{
					sErrInfo.dRa = hvRegionWidth[0].D()*dResH;
				}
				else
				{
					sErrInfo.dRa = hvRegionHei[0].D()*dResV;
				}
				nErrorID = 25;
			}
			if (sErrInfo.dRb == 0)
			{
				HTuple   hvRegionWidth, hvRegionHei;
				RegionFeatures(hoSelObj, "width", &hvRegionWidth);
				RegionFeatures(hoSelObj, "height", &hvRegionHei);
				if (hvRegionWidth < hvRegionHei)
				{
					sErrInfo.dRb = hvRegionWidth[0].D()*dResH;
				}
				else
				{
					sErrInfo.dRb = hvRegionHei[0].D()*dResV;
				}

				nErrorID = 26;
			}

			//  [11/2/2023 zhaoliang]????ÔøΩÔøΩ?????ÔøΩÔøΩ??
			AdjErrSizeByPixel(sErrInfo);

			//  [11/5/2023 zhaoliang]??????ÔøΩÔøΩ???ÔøΩÔøΩ????????????ÔøΩÔøΩ?????
			if (nErrType != LB_ET_HOLE)
			{
				//  [11/5/2023 zhaoliang]??ÔøΩÔøΩ????????????????ÔøΩÔøΩ?????
				if (htArea<50)
				{
					AdjErrSizebyPieceWise(m_hWorkStationImage, hoSelObj, dResH, dResV, bIsLight, sErrInfo);
				}
			}

			//  [3/18/2023 zhaoliang]???????????????Ra>Rb
			if (sErrInfo.dRb > sErrInfo.dRa)
			{
				double dTmep = sErrInfo.dRa;
				sErrInfo.dRa = sErrInfo.dRb;
				sErrInfo.dRb = dTmep;
			}
			int nJudgeType = 0;
			if (m_nProductType == 2 && m_nClassfiyMethod == 2)
			{
				if(m_sClientName=="?????")
				{
					if (!ErrCompareRange(nErrType, sErrInfo.dRa, bIsBigErr))
					{
						nErrorID = 27;
						continue;
					}
				}
				else
				{
					//-zhaoliang 20240301 ????????????????????????????
					CString str;
					for (int i = 0; i < m_vecErrorType.size(); i++)
					{
						if (m_vecErrorType[i].nErrorType == nErrType)
						{
							nJudgeType = m_vecErrorType[i].nJudgeType;
							/*str.Format("nJudgeType=%d", nJudgeType);
							AfxMessageBox(str);*/
							break;
						}
					}

					if (nErrType != LB_ET_HOLE)
					{
						//  [11/27/2023 zhaoliang]?ÔøΩÔøΩ?????????????????
						if (nJudgeType == 1 || nJudgeType == 0)
						{
							if (!ErrCompareMinArea(nErrType, sErrInfo.dArea))
							{
								nErrorID = 27;
								continue;
							}
						}
						else if (nJudgeType == 2)
						{
							/*str.Format("nJudgeType=%d nErrType=%d ra=%.4f", nJudgeType, nErrType, sErrInfo.dRa);
							AfxMessageBox(str);*/
							if (!ErrCompareMinRa(nErrType, sErrInfo.dRa))
							{
								nErrorID = 27;
								continue;
							}
						}
					}
				}
			}
			else
			{
				if (nErrType == LB_ET_BLACK)
				{
					if (sErrInfo.dArea < m_CfgData.dMinErrBlackArea)
					{
						nErrorID = 28;
						continue;
					}
				}
				else if (nErrType == LB_ET_LINE)
				{
					if (sErrInfo.dArea < m_CfgData.dMinErrLineArea)
					{
						nErrorID = 29;
						continue;
					}
				}
				else if (nErrType == LB_ET_FOLD)
				{
					if (sErrInfo.dArea < m_CfgData.dMinErrFoldArea)
					{
						nErrorID = 30;
						continue;
					}
				}
				else if (nErrType == LB_ET_WHITE)
				{
					if (sErrInfo.dArea < m_CfgData.dMinErrWhiteArea)
					{
						nErrorID = 31;
						continue;
					}
				}
			}

			if (sErrInfo.dArea > 0)
			{
				if (m_nProductType == 2 && m_nClassfiyMethod == 2)
				{
					if (nErrType == LB_ET_WIDTH)
					{
						if (m_nAppType != 1)
						{
							double dWidth = (sErrInfo.RectErrorReg.right - sErrInfo.RectErrorReg.left)*m_dResolutionH;
							sprintf(sErrInfo.cErrorDescription, "??????(%0.0fmm)", dWidth);
						}
						else
						{
							sprintf(sErrInfo.cErrorDescription, "??????");
						}
						nErrorID = 32;
					}
					else if (nErrType == LB_ET_FOREIGN)
					{
						sprintf(sErrInfo.cErrorDescription, "????????????");
					}
					else
					{
						set_error_description(nErrType, sErrInfo.cErrorDescription,bIsBigErr);
					}
					nErrorID = 33;
					//  [4/13/2023 zhaoliang] ?????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????????
					if (m_nAppType!=1)
					{
						s_ErrRoi sErrRoi;
						HTuple hRows, hColsBegin, hColsEnd;
						GetRegionRuns(hoSelObj,&hRows,&hColsBegin,&hColsEnd);
						for (int k = 0; k < hRows.TupleLength(); k++)
						{
							sErrRoi.dRow = hRows[k].D();
							sErrRoi.dColStart = hColsBegin[k].D();
							sErrRoi.dColEnd = hColsEnd[k].D();
							sErrInfo.vecErrRoi.push_back(sErrRoi);
						}
					}
				}
				else
				{
					if (nErrType == LB_ET_WIDTH)
					{
						if (m_nAppType != 1)
						{
							double dWidth = (sErrInfo.RectErrorReg.right - sErrInfo.RectErrorReg.left)*m_dResolutionH;
							sprintf(sErrInfo.cErrorDescription, "??????(%0.0fmm)", dWidth);
							nErrorID = 34;
						}
						else
						{
							sprintf(sErrInfo.cErrorDescription, "??????");
							nErrorID = 35;
						}

					}
					else if (nErrType == LB_ET_FOREIGN)
					{
						sprintf(sErrInfo.cErrorDescription, "????");
						nErrorID = 36;
					}
					else
					{
						
						if (m_CfgData.nClassfiyMethod == 0)
						{
							if (LB_ET_BLACK)
							{
								sprintf(sErrInfo.cErrorDescription, "?ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ?");
							}
							else if (LB_ET_WHITE)
							{
								sprintf(sErrInfo.cErrorDescription, "???");
							}
							else if (LB_ET_FOLD)
							{
								sprintf(sErrInfo.cErrorDescription, "????");
							}
							else if (LB_ET_LINE)
							{
								sprintf(sErrInfo.cErrorDescription, "???");
							}
						}
						else if (m_CfgData.nClassfiyMethod == 2)
						{
							sprintf(sErrInfo.cErrorDescription, "%s", GetErrDescrption(8, nErrType));
						}
						nErrorID = 37;
					}
				}

				//  [3/18/2023 zhaoliang]????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ???????
				Union2(m_hoFinalErr, hoSelObj, &m_hoFinalErr);

				//  [3/18/2023 zhaoliang]?ÔøΩÔøΩ???????????
				if (nErrType == LB_ET_HOLE)
				{
					if (m_sClientName == "?????")
					{
						if (ErrCompareRange(LB_ET_POTEHOLE, sErrInfo.dRa,bIsBigErr))
						{
							sErrInfo.bytErrorType = LB_ET_POTEHOLE;
							set_error_description(sErrInfo.bytErrorType, sErrInfo.cErrorDescription);
						}
						else if (ErrCompareMinRa(nErrType, sErrInfo.dRa))
						{
							//  [4/4/2023 zhaoliang]??????????????????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????
							if (ErrCompareMinRa(LB_ET_POTEHOLE, sErrInfo.dRa) && m_vecErrorType.size()>LB_ET_POTEHOLE)
							{
								sErrInfo.bytErrorType = LB_ET_POTEHOLE;
								set_error_description(sErrInfo.bytErrorType, sErrInfo.cErrorDescription);
							}
						}
					}
					else
					{
						//  [8/5/2023 zhaoliang]????ÔøΩÔøΩ????? ???????????????ÔøΩÔøΩ? ÔøΩÔøΩ????????????? ???ÔøΩÔøΩÔøΩÀ∫⁄µÔøΩ????? ?????????????
						/*if (hv_Ra[0].D() > m_CfgData.nHolePixelThresh)
						{
							sErrInfo.bytErrorType = LB_ET_WHITE;
							set_error_description(sErrInfo.bytErrorType, sErrInfo.cErrorDescription);
						}*/
						//else //???ÔøΩÔøΩ????? ÔøΩÔøΩ??????? ????????????????ÔøΩÔøΩ4??
						{
							if (dRes == m_dResolution || (dResH == m_dResolutionH&&dResV == m_dResolutionV))
							{
								sErrInfo.dRa /= 4;
								sErrInfo.dRb /= 4;
								sErrInfo.dArea /= 16;
							}
						}
						if (nJudgeType == 2)
						{
							//AfxMessageBox("111");
							/*CString str;
							str.Format("nJudgeType=%d nErrType=%d ra=%.4f", nJudgeType, nErrType, sErrInfo.dRa);
							AfxMessageBox(str);*/
							if (!ErrCompareMinRa(nErrType, sErrInfo.dRa))
							{
								nErrorID = 27;
								continue;
							}

						}
						else if (nJudgeType == 1 || nJudgeType == 0)
						{
							//  [4/4/2023 zhaoliang]??????????????????????????????ÔøΩÔøΩÔøΩÔøΩ»±ÔøΩÔøΩ????????????
							if (ErrCompareMinArea(nErrType, sErrInfo.dArea))
							{
								if (ErrCompareMinArea(LB_ET_POTEHOLE, sErrInfo.dArea) && m_vecErrorType.size() > LB_ET_POTEHOLE)
								{
									sErrInfo.bytErrorType = LB_ET_POTEHOLE;
									set_error_description(sErrInfo.bytErrorType, sErrInfo.cErrorDescription);
								}
							}
							else
							{
								continue;
							}
						}
						
					}
				}
				//  [3/27/2023 zhaoliang]??????????????
				if (m_CfgData.nClassfiyMethod == 0)
				{
					if (LB_ET_BLACK)
					{
						sprintf(sErrInfo.cResvered, "HD");
					}
					else if (LB_ET_WHITE)
					{
						sprintf(sErrInfo.cResvered, "BD");
					}
					else if (LB_ET_FOLD)
					{
						sprintf(sErrInfo.cResvered, "ZZ");
					}
					else if (LB_ET_LINE)
					{
						sprintf(sErrInfo.cResvered, "SW");
					}
				}
				else if (m_CfgData.nClassfiyMethod == 2)
				{
					//  [3/19/2023 zhaoliang]???????????????????????
					Set_ErrName_DefectShow(sErrInfo.bytErrorType, sErrInfo.cResvered, bIsBigErr);
				}
				
				
				
				sCheckResult.lstErrorInfo.push_back(sErrInfo);
				nErrorID = 38;
				sCheckResult.nErrorCount++;
				nErrorID = 39;
			}
		}
		return TRUE;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		std::string strP = e.ProcName();
		strE = "Check-GetErrResult():" + strP + "-" + strE;
		CString strError;
		strError.Format("%s-???????=%d-????%s", strE.c_str(),nErrorID, strTmp);
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", strError);
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "?????", "?????", "GetErrResult()??");
		return FALSE;
	}

}
//??ÔøΩÔøΩ??????????????
//******************************************************************************//
//????:??ÔøΩÔøΩ??????????????
//????:
//	sAlgCheckInputParam    ??????????????
//	sMiddleResult          ??????????ÔøΩÔøΩ?????????
//  sAlgCheckOutputResult  ????????????????????
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage,
	s_MiddleResult *sMiddleResult, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	return m_sStatus;
}

//?????????????
//******************************************************************************//
//????:?????????????
//????:NULL
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::UpdateParam(list<s_RegionProperty> &lstRegion)
{
	if (lstRegion.size() == 0)
	{
		m_bIsAutoExt = TRUE;
	}
	else
	{
		m_bIsAutoExt = FALSE;
	}
	std::list<s_RegionProperty>::iterator itReg;
	m_lstRegion = &lstRegion;
	itReg = m_lstRegion->begin();
	//?????????????

	s_AlgRegion sAlgRegion;
	m_lstAlgRegion.clear();

	itReg = m_lstRegion->begin();
	for (; itReg != m_lstRegion->end(); itReg++)
	{
		sAlgRegion.sRegionProperty = *itReg;
		CopyRegParam(sAlgRegion);

		//???????????????????
		if (sAlgRegion.sTagCfgData.nCheckMode == 2)
		{
			HObject hoGaussFilter1, hoGaussFilter2;
			HTuple htRow1, htCol1, htRow2, htCol2, htFilterWid, htFilterHei;
			SmallestRectangle1(sAlgRegion.sRegionProperty.hRegion, &htRow1, &htCol1, &htRow2, &htCol2);
			htFilterWid = htCol2 - htCol1 + 1;
			htFilterHei = htRow2 - htRow1 + 1;

			CString strFftData;

			strFftData.Format("%s\\FftData.dat", m_strTaskPath);
			if (m_FileOperate.IsFileExist(strFftData))
			{
				ReadFftOptimizationData(HTuple(strFftData));
			}

			GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft", htFilterWid,
				htFilterHei);
			GenGaussFilter(&hoGaussFilter2, SIGMA2, SIGMA2, 0.0, "none", "rft", htFilterWid,
				htFilterHei);
			SubImage(hoGaussFilter1, hoGaussFilter2, &sAlgRegion.hoFilter, 1, 0);


		}
		m_lstAlgRegion.push_back(sAlgRegion);
	}

	return m_sStatus;
}

//?????????
//******************************************************************************//
//????:?????????
//????:NULL
//????:
//	???????????
//******************************************************************************//
s_Status CCheck::SaveCheckModel()
{

	return m_sStatus;
}

/////////////////////////////////////////////////////////////////////////////
// ??????????????????
/////////////////////////////////////////////////////////////////////////////

// ??????????????????????????
//******************************************************************************//
CSetPROP::CSetPROP()
{

}
CSetPROP::~CSetPROP()
{

}

//???????ÔøΩÔøΩ????
//******************************************************************************//
//????:???????ÔøΩÔøΩ????
//????:
//	strTaskName      ??????????
//	sAlgInitParam    ???????ÔøΩÔøΩ??
//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::Init(const char *strTaskName, const s_AlgInitParam &sAlgInitParam)
{
	m_pChecker = (CCheck*)((CDHAtmFabricsDetect*)pChecker)->m_pAtmFabricsDetect;
	m_sAlgInitParam = sAlgInitParam;
	m_strTaskName = strTaskName;
	m_pChecker->m_strTaskName = strTaskName;
	m_strAlgName.Format("AtmFabricsDetect");

	return m_sStatus;
}
//???????????-?????????????????????????
s_Status CSetPROP::GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
	s_ALGCheckParam &sCheckParams)
{

	return m_sStatus;
}
//???????
s_Status CSetPROP::CreateModel(const HObject hImgSrc, const HObject hValidRegion,
	const s_ALGCheckParam sCheckParams,
	list<s_RegionProperty>&lstRegion)
{
	return m_sStatus;
}
//??????????????
//******************************************************************************//
//????:??????????????
//????:
//	sAlgImageInfo     ??????????   
//	sRegionProperty   ????????????
//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::SetAlgParamDlg(const list<s_AlgImageInfo>& lstsAlgImageInfo, \
	const s_RegionProperty & sRegion, BOOL bAllowModify)
{

	HTuple htRow1, htCol1, htRow2, htCol2, htFilterWid, htFilterHei;
	SmallestRectangle1(sRegion.hRegion, &htRow1, &htCol1, &htRow2, &htCol2);
	htFilterWid = (htCol2 - htCol1 + 1);
	htFilterHei = (htRow2 - htRow1 + 1);

	/*CString strTaskPath,strFftData;
	strTaskPath.Format("%s\\CamAndTask\\AlgTask",m_sAlgInitParam.cAlgModePath,m_strTaskName);
	OptimizeRftSpeed (htFilterWid, htFilterHei, "standard");
	strFftData.Format("%s\\%s\\FftData.dat",strTaskPath,m_strAlgName);
	WriteFftOptimizationData(HTuple(strFftData));*/

	return m_sStatus;
}

//????????
//******************************************************************************//
//????:????????
//????:
//	sAlgImageInfo        ??????????   
//	sDstRegionProperty   ????????????????
//  sSrcRegionProperty   ?????????????
//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo,
	s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion)
{
	//[??ÔøΩÔøΩ??]
	return m_sStatus;
}

//????????ÔøΩÔøΩ
//******************************************************************************//
//????:????????ÔøΩÔøΩ
//?????????????ÔøΩÔøΩ?????ÔøΩÔøΩ?????????????????????????
//????:
//	sAlgImageInfo        ??????????   
//	sSrcRegionProperty   ????????????
//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo,
	const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion)
{
	//?????????,????????????????????????????
	int nSrcRegionID = sSrcRegion.nROIIndex;
	int nDstRegionID = sNewRegion.nROIIndex;

	SHFILEOPSTRUCT   fs;
	CString strTmp;
	char strSrc[DH_MAX_PATH] = { 0 };
	char strDst[DH_MAX_PATH] = { 0 };
	ZeroMemory(strSrc, MAX_PATH);
	ZeroMemory(strDst, MAX_PATH);
	ZeroMemory(&fs, sizeof(SHFILEOPSTRUCT));

	strTmp.Format("%s\\%s\\AlgTask\\%s\\%d", m_sAlgInitParam.cAlgModePath, m_strTaskName, m_strAlgName, nSrcRegionID);
	memcpy(strSrc, strTmp, strTmp.GetLength());
	strTmp.Empty();
	strTmp.Format("%s\\%s\\AlgTask\\%s\\%d", m_sAlgInitParam.cAlgModePath, m_strTaskName, m_strAlgName, nDstRegionID);
	memcpy(strDst, strTmp, strTmp.GetLength());

	fs.hwnd = NULL;
	fs.wFunc = FO_COPY;
	fs.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_MULTIDESTFILES; //FOF_ALLOWUNDO  
	fs.lpszProgressTitle = "copyfile";
	fs.pFrom = strSrc;
	fs.pTo = strDst;

	m_FileOperate.CreateMultiLevelPath(strDst);
	SHFileOperation(&fs);

	return m_sStatus;
}

//???????
//******************************************************************************//
//????:???????
//????:
//	lstnRegionID     ????????ID????   

//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::AlgDeleteRegion(const list<s_RegionProperty>& lstRegion)
{
	std::list<s_RegionProperty>::const_iterator itRegion;
	if (lstRegion.size() <= 0)
	{
		return m_sStatus;
	}
	for (itRegion = lstRegion.begin(); itRegion != lstRegion.end(); itRegion++)
	{
		//???????????????????????????????? 
		SHFILEOPSTRUCT   fs;
		char strDelete[DH_MAX_PATH] = { 0 };
		CString strTmp;
		ZeroMemory(&fs, sizeof(SHFILEOPSTRUCT));
		fs.hwnd = NULL;
		fs.wFunc = FO_DELETE;
		fs.pTo = NULL;
		fs.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;//FOF_ALLOWUNDO
		fs.lpszProgressTitle = "delefile";
		strTmp.Format("%s\\%s\\AlgTask\\%s\\%d", m_sAlgInitParam.cAlgModePath, m_strTaskName, m_strAlgName, itRegion->nROIIndex);
		int nLength = strTmp.GetLength();
		strcpy_s(strDelete, strTmp);
		fs.pFrom = strDelete;
		SHFileOperation(&fs);
	}
	return m_sStatus;
}

//????????????
//******************************************************************************//
//????:????????????
//????:
//	lstInnerAlgType     ??????????????????????????
//????:
//	???????????
//******************************************************************************//
s_Status CSetPROP::GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType)
{
	lstInnerAlgType.clear();
	s_InnerAlgType sInnerAlgType;

	//????????????
	sInnerAlgType.nInnerTypeID = LB_AT_ALL;
	sInnerAlgType.bPopUpDlg = FALSE;
	sInnerAlgType.bSupportLearn = FALSE;
	//???ÔøΩÔøΩ????????????????????????????⁄Ö
	sprintf_s(sInnerAlgType.cTypeName, "???????");
	lstInnerAlgType.push_back(sInnerAlgType);

	////????????????
	//sInnerAlgType.nInnerTypeID  = LB_AT_MODEL;
	//sInnerAlgType.bPopUpDlg     = FALSE;
	//sInnerAlgType.bSupportLearn = FALSE;
	////???ÔøΩÔøΩ????????????????????????????⁄Ö
	//sprintf_s(sInnerAlgType.cTypeName, "?????"); 
	//lstInnerAlgType.push_back(sInnerAlgType);

	return m_sStatus;
}

