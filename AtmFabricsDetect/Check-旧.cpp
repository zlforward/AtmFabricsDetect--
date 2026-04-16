
#include "stdafx.h"
#include "AtmFabricsDetect.h"
#include "Check.h"
#include <string>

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
#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// ¼ì²âËã·¨¿âÊµÏÖÀàÊµÏÖ
/////////////////////////////////////////////////////////////////////////////

//±¨´í½á¹û°´ÕÕ´íÎóÀàÐÍÅÅÐò
BOOL Comp(s_sErrorInfo first, s_sErrorInfo second)
{
	//  [6/21/2017 zhaoliang] ÏÈ°´´íÎóÀàÐÍÅÅÐò Í¬Ò»´íÎóÀàÐÍ°´Ãæ»ýÅÅÐò
	//if ( first.bytErrorType > second.bytErrorType ) //ÓÉÐ¡µ½´óÅÅÐò 
	//{
	//	return FALSE;
	//}
	//else if ( first.bytErrorType == second.bytErrorType&&first.dArea <= second.dArea )
	//{
	//	return FALSE;
	//}

	// [6/21/2017 zhaoliang] ÏÈ°´Ãæ»ýÅÅÐò Í¬Ò»Ãæ»ý°´´íÎóÀàÐÍÅÅÐò
	if (first.dArea < second.dArea) //ÓÉ´óµ½Ð¡ÅÅÐò 
	{
		return FALSE;
	}
	else if (first.dArea == second.dArea&&first.bytErrorType <= second.bytErrorType)
	{
		return FALSE;
	}

	//ÏÈ°´·ÖÇÐ±àºÅÅÅÐò ÔÙ°´Ãæ»ýÅÅÐò
	//if(first.nErrIDInSplit > second.nErrIDInSplit) //ÓÉ´óµ½Ð¡ÅÅÐò 
	//{
	//	return FALSE;
	//}
	//else if(first.nErrIDInSplit == second.nErrIDInSplit&&first.dArea <= second.dArea)
	//{
	//	return FALSE;
	//}
	return TRUE;
}
// ¼ì²âËã·¨¿âÊµÏÖÀà¹¹Ôìº¯ÊýºÍÎö¹¹º¯Êý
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
	m_nZoomWidth = 227;
	m_nZoomHeight = 227;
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
}
BOOL CCheck::InitAlgParam(s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType)
{
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;

	//³õÊ¼»¯²ÎÊý
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = nAlgTypID;
	m_nAlgType = nAlgTypID;

	sTypeParam.nInnerTypeID = LB_AT_ALL;
	sprintf_s(sTypeParam.cInnerTypeName, "ÎÞÄ£°æ¼ì²â");
	sTypeParam.lstInnerTypeParam.clear();

	//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
	if (nAppType == 1)
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°µÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÁÁÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âºÚµã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿ºÚËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 30;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°×µã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿°×ËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 255;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âË¿Îï");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 7 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 15 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï³¤¶È");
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

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1;
		sInnerTypeParam.dMinValue = 0.1;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°µÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÁÁÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 0.25;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âºÚµã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿ºÚËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 30;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°×µã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿°×ËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sInnerTypeParam.dCurValue = 255;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âË¿Îï");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 7 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 15 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sInnerTypeParam.bIsHighParam = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï³¤¶È");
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
		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "±ßÔµÆÁ±ÎÏñËØ");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 5 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.dCurValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "ÆµÓò¼ì²â");
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sInnerTypeParam = sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName, "·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "HalÉî¶ÈÑ§Ï°");
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		if (m_nProductType == 2)
		{
			/*sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "Ê¹ÓÃ¿í¶È±ê×¼Öµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 2;
			sInnerTypeParam.nEnumIndex = 0;
			sInnerTypeParam.sEnum[0].nindex = 0;
			sprintf_s(sInnerTypeParam.sEnum[0].cName, "·ñ");
			sInnerTypeParam.sEnum[1].nindex = 1;
			sprintf_s(sInnerTypeParam.sEnum[1].cName, "ÊÇ");
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);*/

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "Ç°¾°ÌáÈ¡·½Ê½");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 2;
			sInnerTypeParam.nEnumIndex = 0;
			sInnerTypeParam.sEnum[0].nindex = 0;
			sprintf_s(sInnerTypeParam.sEnum[0].cName, "·½Ê½Ò»");
			sInnerTypeParam.sEnum[1].nindex = 1;
			sprintf_s(sInnerTypeParam.sEnum[1].cName, "·½Ê½¶þ");
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "ÌáÈ¡¶þ»Ò¶È²î");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "²­²Ä»Ò¶ÈµÍ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "²­²Ä»Ò¶È¸ß");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		sprintf_s(sInnerTypeParam.cParamName, "ÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	if (m_nProductType == 2 && m_nClassfiyMethod == 2)
	{
		//Ìí¼ÓÈ±ÏÝËÉ½ô¶È½çÃæ
		sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
		sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝËÉ½ô¶È");
		sTypeParam.lstInnerTypeParam.clear();
		if (m_vecErrorType.size() > 0)
		{
			char cValue[100];
			for (int i = 0; i < m_vecErrorType.size(); i++)
			{
				sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
				sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
				sInnerTypeParam.nTypeFlag = 1;
				sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
				sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
				sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
				sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
				/*sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
				sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
				sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
				sInnerTypeParam.dCurValue = 0.5 * PARAMRATIO;*/
				sInnerTypeParam.bHaveTightNess = TRUE;
				//  [1/7/2020 zhaoliang]¼ÇÂ¼È±ÏÝÀàÐÍ
				sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
				sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
			}
		}

		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	else
	{
		//Ìí¼ÓÈ±ÏÝÉèÖÃÒ³Ãæ
		sTypeParam.nInnerTypeID = LB_AT_ERRSET;
		sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝÉèÖÃ");
		sTypeParam.lstInnerTypeParam.clear();

		//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
		sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "ñÞÖåÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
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
		if (lstTypeParam->nInnerTypeID == LB_AT_ALL)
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
							/*	case 1:
									m_CfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
									break;*/
						case 1:
							m_CfgData.dToleranceBlack = int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 2:
							m_CfgData.dDynBlack = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 3:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
							/*case 5:
								m_CfgData.dMinWhiteArea =
									lstInnerParam->dCurValue / PARAMRATIO;
								break;*/
						case 4:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
						case 5:
							m_CfgData.dDynWhite = lstInnerParam->dCurValue / PARAMRATIO;
							break;
							/*case 8:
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
								break;*/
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
							/*case 1:
								m_CfgData.dMinBlackArea = lstInnerParam->dCurValue / PARAMRATIO;
								break;*/
						case 1:
							m_CfgData.dToleranceBlack = int(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 2:
							m_CfgData.dDynBlack = lstInnerParam->dCurValue / PARAMRATIO;
							break;
						case 3:
							m_CfgData.bIsCheckWhite = (int)lstInnerParam->dCurValue;
							break;
							/*case 5:
								m_CfgData.dMinWhiteArea =
									lstInnerParam->dCurValue / PARAMRATIO;
								break;*/
						case 4:
							m_CfgData.dToleranceWhite =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 5:
							m_CfgData.dDynWhite = lstInnerParam->dCurValue / PARAMRATIO;
							break;
							/*case 8:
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
								break;*/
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
							m_CfgData.nEdgePixel =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 10:
							m_CfgData.nMaxErrNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 11:
							m_CfgData.nCheckMode =
								int(lstInnerParam->nEnumIndex);
							break;
						case 12:
							m_CfgData.nClassfiyMethod =
								int(lstInnerParam->nEnumIndex);
							break;
							/*case 13:
								m_CfgData.bUseProductWidthStand = int(lstInnerParam->nEnumIndex);
								break;*/
						case 13:
							m_CfgData.nFrontType = int(lstInnerParam->nEnumIndex);
							break;
						case 14:
							m_CfgData.nFrontProductDiffer = (int)lstInnerParam->dCurValue;
							break;
						case 15:
							m_CfgData.nFoilGrayMin = (int)lstInnerParam->dCurValue;
							break;
						case 16:
							m_CfgData.nFoilGrayMax = (int)lstInnerParam->dCurValue;
							break;
						case 17:
							m_CfgData.bIsUnFold = (int)lstInnerParam->dCurValue;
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
							m_CfgData.nEdgePixel =
								(lstInnerParam->dCurValue / PARAMRATIO);
							break;
						case 16:
							m_CfgData.nMaxErrNum =
								int((lstInnerParam->dCurValue / PARAMRATIO));
							break;
						case 17:
							m_CfgData.nCheckMode =
								int(lstInnerParam->nEnumIndex);
							break;
						case 18:
							m_CfgData.nClassfiyMethod =
								int(lstInnerParam->nEnumIndex);
							break;
							/*case 19:
								m_CfgData.bUseProductWidthStand = int(lstInnerParam->nEnumIndex);
								break;*/
						case 19:
							m_CfgData.nFrontType = int(lstInnerParam->nEnumIndex);
							break;
						case 20:
							m_CfgData.nFrontProductDiffer = (int)lstInnerParam->dCurValue;
							break;
						case 21:
							m_CfgData.nFoilGrayMin = (int)lstInnerParam->dCurValue;
							break;
						case 22:
							m_CfgData.nFoilGrayMax = (int)lstInnerParam->dCurValue;
							break;
						case 23:
							m_CfgData.bIsUnFold = (int)lstInnerParam->dCurValue;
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
					m_CfgData.dMinErrLineArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				case 2:
					m_CfgData.dMinErrFoldArea = lstInnerParam->dCurValue / PARAMRATIO;
					break;
				}
			}
		}
		else if (lstTypeParam->nInnerTypeID == LB_AT_DEFECT_AREA)
		{
			lstInnerParam = lstTypeParam->lstInnerTypeParam.begin();
			int i = 0;
			for (; lstInnerParam != lstTypeParam->lstInnerTypeParam.end(); lstInnerParam++, i++)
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
//»ñÈ¡¼ì²â²ÎÊý
s_Status CCheck::GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType)
{
	//»ñµÃ½¨Ä£µÄÊôÐÔ²ÎÊý
	CString  strFileName;
	strFileName.Format("%s\\AtmFabricsDetectPara.ini", m_strTaskPath);
	char cValue[100];
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = m_nAlgType;
	//string sDisPlayControlParamPath = strFileName;
	//sDisPlayControlParamPath = sDisPlayControlParamPath.replace(sDisPlayControlParamPath.find("AtmModel\\") + 9,
	//	sDisPlayControlParamPath.size() - (sDisPlayControlParamPath.find("AtmModel\\") + 9), "DisPlayControlParam.ini");
	//GetPrivateProfileString("ÏÖ³¡Ãû³Æ", "ÏÖ³¡Ãû³Æ", "ÎÞ", cValue, 100, sDisPlayControlParamPath.c_str());
	//m_sClientName = cValue;


	sTypeParam.nInnerTypeID = LB_AT_ALL;
	sprintf_s(sTypeParam.cInnerTypeName, "ÎÞÄ£°æ¼ì²â");
	sTypeParam.lstInnerTypeParam.clear();

	if (nAppType == 1)
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°µÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°µÈ±ÏÝ", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			sprintf_s(sInnerTypeParam.cParamName, "µÍãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "µÍãÐÖµ", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "µÍËÉ½ô¶È", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÁÁÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÁÁÈ±ÏÝ", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			sprintf_s(sInnerTypeParam.cParamName, "¸ßãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01* PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¸ßËÉ½ô¶È", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âºÚµã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âºÚµã", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÃæ»ý", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿ºÚËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°×µã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°×µã", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãÃæ»ý", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿°×ËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âË¿Îï");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âË¿Îï", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï³¤¶È");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "ÏñÔª");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï³¤¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ¼ì²â");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		if (m_nProductType == 2)
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°µÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°µÈ±ÏÝ", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "µÍãÐÖµ", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "µÍËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "µÍËÉ½ô¶È", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÁÁÈ±ÏÝ");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÁÁÈ±ÏÝ", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			sprintf_s(sInnerTypeParam.cParamName, "¸ßãÐÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¸ßãÐÖµ", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¸ßËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.01 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 5 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¸ßËÉ½ô¶È", "0.25", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}
		else
		{
			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âºÚµã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âºÚµã", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÃæ»ý", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿ºÚËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°×µã");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°×µã", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãÃæ»ý", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "°×µãËÉ½ô¶È");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿°×ËÉ½ô");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "¼ì²âË¿Îï");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 4;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âË¿Îï", "1", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.bIsHighParam = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï³¤¶È");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
			sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï³¤¶È", "5", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "±ßÔµÆÁ±ÎÏñËØ");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "pixel");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "±ßÔµÆÁ±ÎÏñËØ", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cRelationParamName, "");
		sprintf_s(sInnerTypeParam.cParamUnit, "¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "×î´ó±¨´íÊý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "ÆµÓò¼ì²â");
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÄ£Ê½", "0", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam = sInnerTypeParamClassfiy;
		sprintf_s(sInnerTypeParam.cParamName, "·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "HalÉî¶ÈÑ§Ï°");
		GetPrivateProfileString("¼ì²â²ÎÊý", "·ÖÀà·½·¨", "2", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		if (m_nProductType == 2)
		{
			/*		sInnerTypeParam = sInnerTypeParamTmp;
					sprintf_s(sInnerTypeParam.cParamName, "Ê¹ÓÃ¿í¶È±ê×¼Öµ");
					sprintf_s(sInnerTypeParam.cParamUnit, "");
					sInnerTypeParam.nTypeFlag = 2;
					sInnerTypeParam.sEnum[0].nindex = 0;
					sprintf_s(sInnerTypeParam.sEnum[0].cName, "·ñ");
					sInnerTypeParam.sEnum[1].nindex = 1;
					sprintf_s(sInnerTypeParam.sEnum[1].cName, "ÊÇ");
					GetPrivateProfileString("¼ì²â²ÎÊý", "Ê¹ÓÃ¿í¶È±ê×¼Öµ", "1", cValue, 100, strFileName);
					sInnerTypeParam.nEnumIndex = atoi(cValue);
					sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);*/

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "Ç°¾°ÌáÈ¡·½Ê½");
			sprintf_s(sInnerTypeParam.cParamUnit, "");
			sInnerTypeParam.nTypeFlag = 2;
			sInnerTypeParam.nEnumIndex = 0;
			sInnerTypeParam.sEnum[0].nindex = 0;
			sprintf_s(sInnerTypeParam.sEnum[0].cName, "·½Ê½Ò»");
			sInnerTypeParam.sEnum[1].nindex = 1;
			sprintf_s(sInnerTypeParam.sEnum[1].cName, "·½Ê½¶þ");
			GetPrivateProfileString("¼ì²â²ÎÊý", "Ç°¾°ÌáÈ¡·½Ê½", "0", cValue, 100, strFileName);
			sInnerTypeParam.nEnumIndex = atoi(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "ÌáÈ¡¶þ»Ò¶È²î");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 30 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "ÌáÈ¡¶þ»Ò¶È²î", "30", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "²­²Ä»Ò¶ÈµÍ");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "²­²Ä»Ò¶ÈµÍ", "0", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sInnerTypeParam = sInnerTypeParamTmp;
			sprintf_s(sInnerTypeParam.cParamName, "²­²Ä»Ò¶È¸ß");
			sprintf_s(sInnerTypeParam.cRelationParamName, "");
			sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
			sInnerTypeParam.dCurValue = 255 * PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = FALSE;
			GetPrivateProfileString("¼ì²â²ÎÊý", "²­²Ä»Ò¶È¸ß", "255", cValue, 100, strFileName);
			sInnerTypeParam.dCurValue = atof(cValue);
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
		}

		sprintf_s(sInnerTypeParam.cParamName, "ÊÇ·ñÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

	if (m_nProductType == 2 && m_nClassfiyMethod == 2)
	{
		//Ìí¼ÓÈ±ÏÝËÉ½ô¶È½çÃæ
		sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
		sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝËÉ½ô¶È");
		sTypeParam.lstInnerTypeParam.clear();
		if (m_vecErrorType.size() > 0)
		{
			for (int i = 0; i < m_vecErrorType.size(); i++)
			{
				sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
				sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
				sInnerTypeParam.nTypeFlag = 1;
				sInnerTypeParam.dMinStep = 0.01 * PARAMRATIO;
				sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
				sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
				sInnerTypeParam.dCurValue = 0.05 * PARAMRATIO;
				GetPrivateProfileString("¼ì²â²ÎÊý", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFileName);
				sInnerTypeParam.dCurValue = atof(cValue);
				//  [1/7/2020 zhaoliang]¼ÇÂ¼È±ÏÝÀàÐÍ
				sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
				sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
			}
		}


		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	else
	{
		//Ìí¼ÓÈ±ÏÝÉèÖÃÒ³Ãæ
		sTypeParam.nInnerTypeID = LB_AT_ERRSET;
		sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝÉèÖÃ");
		sTypeParam.lstInnerTypeParam.clear();

		//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
		sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "ñÞÖåÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		psCheckParams->lstTypeCheckParam.push_back(sTypeParam);
	}
	CopyParam(psCheckParams);
	return m_sStatus;
}

//»ñÈ¡±ê×¼²ÎÊý
s_Status CCheck::GetStandParam(s_StandParam  * psCheckParams, int nAppType)
{
	return m_sStatus;
}


//ÉèÖÃ¼ì²â²ÎÊý
s_Status CCheck::SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType)
{

	CopyParam(&sCheckParams);
	if (nAppType != 4)		//4Îª¶Ô»°¿ò¼ì²â²âÊÔ ²»ÐèÒªÁ¢¼´±£´æ²ÎÊý
	{
		CString  strFileName;
		CFileOperate fileop;
		fileop.CreateMultiLevelPath(m_strTaskPath);
		strFileName.Format("%s\\AtmFabricsDetectPara.ini", m_strTaskPath);
		//Ð´×Ô¶¯ÌáÈ¡ÇøÓòµÄ²ÎÊý
		WritePara(strFileName, sCheckParams, nAppType);

		//Ð´ÇøÓò²ÎÊý
		CString strFile, strTemp;
		strTemp.Format("%d", m_lstRegion->size());
		WritePrivateProfileString("ÇøÓò²ÎÊý", "ÇøÓò¸öÊý", strTemp, strFileName);
		list<s_RegionProperty>::iterator itSReg;
		itSReg = m_lstRegion->begin();
		for (; itSReg != m_lstRegion->end(); itSReg++)
		{
			WritePara(strFileName, *itSReg, nAppType);
		}
	}
	return m_sStatus;
}

//ÉèÖÃ±ê×¼²ÎÊý
s_Status CCheck::SetStandParam(const s_StandParam sStandParam, int nAppType)
{
	m_sStandParam = sStandParam;
	return m_sStatus;
}

s_Status CCheck::ReadPara(CString strFile)
{
	m_lstAlgRegion.clear();
	s_AlgRegion sAlgRegion;
	//¶Á×Ô¶¯ÌáÈ¡µÄÇøÓò²ÎÊý
	char cValue[100];




	if (m_nProductType == 1)
	{
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âºÚµã", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckBlack = atoi(cValue);


		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÃæ»ý", "1.0", cValue, 100, strFile);
		m_CfgData.dMinBlackArea = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFile);
		m_CfgData.dToleranceBlack = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFile);
		m_CfgData.dDynBlack = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°×µã", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckWhite = atoi(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãÃæ»ý", "1.0", cValue, 100, strFile);
		m_CfgData.dMinWhiteArea = atof(cValue);


		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "5", cValue, 100, strFile);
		m_CfgData.dToleranceWhite = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFile);
		m_CfgData.dDynWhite = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âË¿Îï", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckSilk = atoi(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFile);
		m_CfgData.nLineThreshLow = int(atof(cValue));


		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFile);
		m_CfgData.nLineThreshHigh = int(atof(cValue));

		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï³¤¶È", "5", cValue, 100, strFile);
		m_CfgData.dLineLength = atof(cValue);
	}
	else
	{
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°µÈ±ÏÝ", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckBlack = atoi(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "µÍãÐÖµ", "30", cValue, 100, strFile);
		m_CfgData.dToleranceBlack = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "µÍËÉ½ô¶È", "0.25", cValue, 100, strFile);
		m_CfgData.dDynBlack = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÁÁÈ±ÏÝ", "1.0", cValue, 100, strFile);
		m_CfgData.bIsCheckWhite = atoi(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¸ßãÐÖµ", "30", cValue, 100, strFile);
		m_CfgData.dToleranceWhite = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "¸ßËÉ½ô¶È", "0.25", cValue, 100, strFile);
		m_CfgData.dDynWhite = atof(cValue);
	}

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFile);
	m_CfgData.bIsComPressCheck = atoi(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFile);
	m_CfgData.dComPressRatio = atof(cValue);


	GetPrivateProfileString("¼ì²â²ÎÊý", "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFile);
	m_CfgData.dMergeDis = atof(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "±ßÔµÆÁ±ÎÏñËØ", "5", cValue, 100, strFile);
	m_CfgData.nEdgePixel = atoi(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "×î´ó±¨´íÊý", "1", cValue, 100, strFile);
	m_CfgData.nMaxErrNum = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÄ£Ê½", "0", cValue, 100, strFile);
	m_CfgData.nCheckMode = int(atof(cValue));


	GetPrivateProfileString("¼ì²â²ÎÊý", "·ÖÀà·½·¨ ", "2", cValue, 100, strFile);
	m_CfgData.nClassfiyMethod = int(atof(cValue));

	/*GetPrivateProfileString("¼ì²â²ÎÊý", "Ê¹ÓÃ¿í¶È±ê×¼Öµ ", "1", cValue, 100, strFile);
	m_CfgData.bUseProductWidthStand = int(atof(cValue));*/

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ç°¾°ÌáÈ¡·½Ê½", "0", cValue, 100, strFile);
	m_CfgData.nFrontType = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "ÌáÈ¡¶þ»Ò¶È²î", "30", cValue, 100, strFile);
	m_CfgData.nFrontProductDiffer = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "²­²Ä»Ò¶ÈµÍ", "0", cValue, 100, strFile);
	m_CfgData.nFoilGrayMin = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "²­²Ä»Ò¶È¸ß", "255", cValue, 100, strFile);
	m_CfgData.nFoilGrayMax = int(atof(cValue));


	CString strWrite;
	m_nMaxClassifyNum = GetPrivateProfileInt("¼ì²â²ÎÊý", "Éî¶ÈÑ§Ï°×î´ó·ÖÀàÊý", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_nMaxClassifyNum == -1)
	{
		m_nMaxClassifyNum = 3;
		strWrite.Format("%d", m_nMaxClassifyNum);
		WritePrivateProfileString("¼ì²â²ÎÊý", "Éî¶ÈÑ§Ï°×î´ó·ÖÀàÊý", strWrite, strFile);
	}

	m_bIsEnableGPU = GetPrivateProfileInt("¼ì²â²ÎÊý", "ÊÇ·ñÆôÓÃGPU", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_bIsEnableGPU == -1)
	{
		m_bIsEnableGPU = 0;
		strWrite.Format("%d", m_bIsEnableGPU);
		WritePrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆôÓÃGPU", strWrite, strFile);
	}
	GetPrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFile);
	m_CfgData.bIsUnFold = int(atof(cValue));

	//bIsUnFold = GetPrivateProfileInt("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_CfgData.bIsUnFold == -1)
	{
		m_CfgData.bIsUnFold = 0;
		strWrite.Format("%d", m_CfgData.bIsUnFold);
		WritePrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", strWrite, strFile);
	}
	if (m_nProductType == 1)
	{
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFile);
		m_CfgData.dMinErrBlackArea = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFile);
		m_CfgData.dMinErrLineArea = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFile);
		m_CfgData.dMinErrFoldArea = atof(cValue);
	}
	else
	{
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµã", "0.5", cValue, 100, strFile);
		m_CfgData.dMinErrBlackArea = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï", "0.3", cValue, 100, strFile);
		m_CfgData.dMinErrLineArea = atof(cValue);

		GetPrivateProfileString("¼ì²â²ÎÊý", "ñÞÖå", "1", cValue, 100, strFile);
		m_CfgData.dMinErrFoldArea = atof(cValue);
	}


	//¶ÁÊÖ¶¯ÇøÓò²ÎÊý
	CString strTitle, strTemp;
	list<s_RegionProperty>::iterator itSReg;
	for (itSReg = m_lstRegion->begin(); itSReg != m_lstRegion->end(); itSReg++)
	{

		s_TypeCheckParam sTypeParam;
		s_InnerTypeParam sInnerTypeParam;

		char cValue[100];

		strTitle.Format("ÇøÓò%d²ÎÊý", itSReg->nROIIndex);

		sTypeParam.nInnerTypeID = LB_AT_ALL;
		sprintf_s(sTypeParam.cInnerTypeName, "ÎÞÄ£°æ¼ì²â");
		sTypeParam.lstInnerTypeParam.clear();

		sprintf_s(sInnerTypeParam.cParamName, "¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "¼ì²âºÚµã", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckBlack = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "ºÚµãÃæ»ý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinBlackArea = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceBlack = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynBlack = atof(cValue);
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "¼ì²â°×µã", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckWhite = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "°×µãÃæ»ý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinWhiteArea = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "°×µãËÉ½ô¶È", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceWhite = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynWhite = atof(cValue);
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "¼ì²âË¿Îï", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckSilk = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshLow = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit, "»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 1 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshHigh = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "Ë¿Îï³¤¶È", "5", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.dLineLength = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsComPressCheck = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.25*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = TRUE;
		GetPrivateProfileString(strTitle, "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dComPressRatio = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cParamUnit, "mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMergeDis = atof(cValue);
		sInnerTypeParam.dCurValue = atof(cValue);

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cParamUnit, "¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 100;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "×î´ó±¨´íÊý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nMaxErrNum = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam = sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName, "¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[1].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "ÆµÓò¼ì²â");
		GetPrivateProfileString(strTitle, "¼ì²âÄ£Ê½", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nCheckMode = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam = sInnerTypeParamClassfiy;
		sprintf_s(sInnerTypeParam.cParamName, "·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex = 0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName, "´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex = 1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName, "CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex = 2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName, "HalÉî¶ÈÑ§Ï°");
		GetPrivateProfileString(strTitle, "·ÖÀà·½·¨", "2", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nClassfiyMethod = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName, "ÊÇ·ñÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.bHaveTightNess = FALSE;
		GetPrivateProfileString(strTitle, "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.bIsUnFold = int(atof(cValue));
		sInnerTypeParam.nEnumIndex = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName, "Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit, "");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep = 1 * PARAMRATIO;
		sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1 * PARAMRATIO;
		sInnerTypeParam.dCurValue = 0 * PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		itSReg->sTypeCheckParam[0] = sTypeParam;
		if (m_nProductType == 2 && m_nClassfiyMethod == 2)
		{
			//Ìí¼ÓÈ±ÏÝËÉ½ô¶È½çÃæ
			sTypeParam.nInnerTypeID = LB_AT_DEFECT_AREA;
			sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝËÉ½ô¶È");
			sTypeParam.lstInnerTypeParam.clear();
			if (m_vecErrorType.size() > 0)
			{
				for (int i = 0; i < m_vecErrorType.size(); i++)
				{
					sprintf_s(sInnerTypeParam.cParamName, m_vecErrorType[i].strErrorType);
					sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
					sInnerTypeParam.nTypeFlag = 1;
					sInnerTypeParam.dMinStep = 0.01* PARAMRATIO;
					sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
					sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
					sInnerTypeParam.dCurValue = 0.05* PARAMRATIO;
					GetPrivateProfileString("¼ì²â²ÎÊý", sInnerTypeParam.cParamName, "0.5", cValue, 100, strFile);
					sInnerTypeParam.dCurValue = atof(cValue);
					//  [1/7/2020 zhaoliang]¼ÇÂ¼È±ÏÝÀàÐÍ
					sInnerTypeParam.nMeasureNum = m_vecErrorType[i].nErrorType;
					sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
				}
			}

		}
		else
		{
			//Ôö¼ÓÈ±ÏÝÉèÖÃ²ÎÊý
			sTypeParam.nInnerTypeID = LB_AT_ERRSET;
			sprintf_s(sTypeParam.cInnerTypeName, "È±ÏÝÉèÖÃ");
			sTypeParam.lstInnerTypeParam.clear();

			//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
			sprintf_s(sInnerTypeParam.cParamName, "ºÚµãÈ±ÏÝÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "Ë¿ÎïÈ±ÏÝÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFile);
			sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
			sInnerTypeParam.bHaveTightNess = TRUE;
			sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

			sprintf_s(sInnerTypeParam.cParamName, "ñÞÖåÈ±ÏÝÃæ»ý");
			sprintf_s(sInnerTypeParam.cParamUnit, "mm*mm");
			sInnerTypeParam.nTypeFlag = 1;
			sInnerTypeParam.dMinStep = 0.1*PARAMRATIO;
			sInnerTypeParam.dMinValue = 0 * PARAMRATIO;
			sInnerTypeParam.dMaxValue = 100 * PARAMRATIO;
			GetPrivateProfileString(strTitle, "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFile);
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
		/*else
		{
		if(sAlgRegion.sTagCfgData.nCheckMode==2)
		{
		m_sStatus.nErrorType = 1;
		std::string strE = strFftData;
		strE = "LoadTask():"+strE+"ÎÄ¼þ²»´æÔÚ";
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return m_sStatus;
		}
		}*/


		m_lstAlgRegion.push_back(sAlgRegion);
	}
	return m_sStatus;
}
s_Status CCheck::WritePara(CString strFile, const s_ALGCheckParam sAlgCheckParam, int nAppType)
{
	//±éÀú¼ì²â²ÎÊýÁ´±í Ð´²ÎÊý
	std::list<s_TypeCheckParam>::const_iterator lstTypeParam;
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	CString strTemp;

	lstTypeParam = sAlgCheckParam.lstTypeCheckParam.begin();
	for (; lstTypeParam != sAlgCheckParam.lstTypeCheckParam.end(); lstTypeParam++)
	{
		//Ð¡Ëã·¨ÎªÈ±ÏÝ¼ì²â
		if (lstTypeParam->nInnerTypeID == LB_AT_ALL)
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
				WritePrivateProfileString("¼ì²â²ÎÊý", lstInnerParam->cParamName, strTemp, strFile);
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
				WritePrivateProfileString("¼ì²â²ÎÊý", lstInnerParam->cParamName, strTemp, strFile);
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
				WritePrivateProfileString("¼ì²â²ÎÊý", lstInnerParam->cParamName, strTemp, strFile);
			}

		}
		// ÆäËû×ÓËã·¨²ÎÊý´æ´¢ [5/16/2017 BYY]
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
			strTitle.Format("ÇøÓò%d²ÎÊý", sRegionProperty.nROIIndex);
			WritePrivateProfileString(strTitle, lstInnerParam->cParamName, strTemp, strFile);
		}
	}
	return m_sStatus;
}
s_Status CCheck::Init(const s_AlgInitParam& sAlgInitParam, s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType)
{
	m_sAlgInitParam = sAlgInitParam;
	//  [1/23/2022 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕë¿×¼ì²â¹¤Î»
	if (sAlgInitParam.nCheckMode == 4)
	{
		m_bStationHole = TRUE;
	}
	else
	{
		m_bStationHole = FALSE;
	}
	char cValue[100];
	string sDisPlayControlParamPath = m_sAlgInitParam.cAlgModePath;
	sDisPlayControlParamPath = sDisPlayControlParamPath.replace(sDisPlayControlParamPath.find("AtmModel\\") + 9,
		sDisPlayControlParamPath.size() - (sDisPlayControlParamPath.find("AtmModel\\") + 9), "DisPlayControlParam.ini");
	GetPrivateProfileString("ÏÖ³¡Ãû³Æ", "ÏÖ³¡Ãû³Æ", "ÎÞ", cValue, 100, sDisPlayControlParamPath.c_str());
	CString   sClientName = cValue;
	//  [5/18/2017 zhaoliang]»ñÈ¡²úÆ·ÀàÐÍ²ÎÊý
	CString  strProductPath, strModelPath;
	strModelPath = m_sAlgInitParam.cAlgModePath;
	strModelPath = strModelPath + "\\";
	int npos = strModelPath.ReverseFind('\\');
	strProductPath = strModelPath.Mid(0, npos - 1);
	npos = strProductPath.ReverseFind('\\');
	strProductPath = strProductPath.Mid(0, npos + 1);
	strProductPath.Format("%sProductType.ini", strProductPath);
	m_nProductType = GetPrivateProfileInt("²úÆ·ÀàÐÍ", "²úÆ·ÀàÐÍ±àºÅ", -1, strProductPath);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_nProductType == -1)
	{
		m_nProductType = 2;
		WritePrivateProfileString("²úÆ·ÀàÐÍ", "²úÆ·ÀàÐÍ±àºÅ", "2", strProductPath);
	}
	if (sClientName == "Ãú·áµç×Ó")
	{
		m_nProductType = 2;
	}
	//´´½¨ÈÕÖ¾¼ÇÂ¼Â·¾¶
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
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:³õÊ¼»¯");
	/*string sDisPlayControlParamPath = m_sAlgInitParam.cAlgModePath;
	sDisPlayControlParamPath = sDisPlayControlParamPath.replace(sDisPlayControlParamPath.find("AtmModel\\") + 9,
		sDisPlayControlParamPath.size() - (sDisPlayControlParamPath.find("AtmModel\\") + 9), "DisPlayControlParam.ini");
	GetPrivateProfileString("ÏÖ³¡Ãû³Æ", "ÏÖ³¡Ãû³Æ", "ÎÞ", cValue, 100, sDisPlayControlParamPath.c_str());
	m_sClientName = cValue;*/
	CString  csFile;
	csFile.Format("%s\\CamAndTask\\AlgTask\\AtmFabricsDetect\\AtmFabricsDetectPara.ini", m_sAlgInitParam.cAlgModePath);
	GetPrivateProfileString("¼ì²â²ÎÊý", "·ÖÀà·½·¨", "2", cValue, 100, csFile);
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

	m_nAlgType = nAlgTypID;
	m_nAppType = nAppType;

	SetSystem("parallelize_operators", "true");
	SetSystem("thread_num", "default");
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:³õÊ¼»¯³É¹¦");
	list<s_StationImageInfo>::iterator itStationImageInfo;
	itStationImageInfo = m_sAlgInitParam.lstImageInfo.begin();
	//list<s_AlgImageInfo>::iterator itsAlgImageInfo;
	//itsAlgImageInfo=m_sAlgInitParam.lstImageInfo.begin();
	m_pImageBuffer = new BYTE[itStationImageInfo->nWidth*itStationImageInfo->nHeight * 8 * 2 + sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD) + 10000];
	// 	if (itsAlgImageInfo->nFlag==1)
	// 	{
	// 	 m_pImageBuffer=new BYTE[itsAlgImageInfo->sizeImage.cx*itsAlgImageInfo->sizeImage.cy*3*itsAlgImageInfo->nBits*m_sAlgInitParam.lstImageInfo.size()+ sizeof(BITMAPINFOHEADER) + 256*sizeof(RGBQUAD)+10000];
	// 
	// 	}
	// 	else if (itsAlgImageInfo->nFlag==0)
	// 	{
	// 	m_pImageBuffer=new BYTE[itStationImageInfo->nWidth*itStationImageInfo->nHeight*itsAlgImageInfo->nBits*m_sAlgInitParam.lstImageInfo.size()+ sizeof(BITMAPINFOHEADER) + 256*sizeof(RGBQUAD)+10000];

	//	}
	//  [1/23/2022 zhaoliang]¶ÁÈ¡´íÎ»ÀàÐÍÅäÖÃÎÄ¼þ

	return m_sStatus;
}

//¼ÓÔØÈÎÎñ
//******************************************************************************//
//º¯Êý:¼ÓÔØÈÎÎñ
//²ÎÊý:
//	strTaskName    ÊäÈë£¬ÈÎÎñÃû
//  lstRegion      ÊäÈë£¬ÈÎÎñËùÓÐ¼ì²âÇøÓòÁ´±í
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::LoadTask(const char *strTaskName, const s_StandParam sStandParam, list<s_RegionProperty> &lstRegion, const s_AutoExtParam sAutoExtParam, PRODUCTTYPE eumProductType)
{
	//Éú³ÉÈÎÎñÂ·¾¶
	try
	{
		SetHcppInterfaceStringEncodingIsUtf8(false);
		s_Status status;
		m_sStatus = status;
		m_enumProduct = eumProductType;
		m_sStandParam = sStandParam;
		m_lstRegion = &lstRegion;
		m_sAutoExtParam = sAutoExtParam;

		if (lstRegion.size() > 0)
		{
			m_bIsAutoExt = FALSE;
		}
		else if (lstRegion.size() == 0)
		{
			m_bIsAutoExt = TRUE;
		}

		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:¼ÓÔØÈÎÎñ");
		m_strTaskName = strTaskName;
		m_strAlgName.Format("AtmFabricsDetect");
		m_strTaskPath.Format("%s\\CamAndTask\\AlgTask\\%s", m_sAlgInitParam.cAlgModePath, m_strAlgName);

		//¶ÁÈ¡²ÎÊý
		m_FileOperate.CreateMultiLevelPath(m_strTaskPath);
		//Çå¿Õ¼ì²âÁ´±í
		Free();
		//¶ÁÈ¡½¨Ä£ÊôÐÔ²ÎÊý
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
		//ÓÉÓÚ·þÎñÆ÷½çÃæÉÏÖ»ÊÇÉÙÁ¿¿ìËÙµ÷ÕûµÄ²ÎÊý ¼ÓÔØÊ±ÐèÒª¶ÔËùÓÐ²ÎÊý´ÓÓ²ÅÌÉÏ½øÐÐ¶ÁÈ¡
		//if(m_nAppType!=2)
		{
			//if(bRet)
			{
				ReadPara(strFileName);
			}
			/*else
			{
			m_sStatus.nErrorType = 1;
			std::string strE;
			strE = "LoadTask():"+strFileName+"ÎÄ¼þ²»´æÔÚ";
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
			}*/
		}

		//Ê¹ÓÃHalcon_GPUº¯Êý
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
		if (m_CfgData.nClassfiyMethod == 1)
		{

			if (m_hCaffeDll1 == NULL)
			{
				CString CS_DLLName;
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "³õÊ¼»¯£ºÊ¹ÓÃÉî¶ÈÑ§Ï°");
#ifdef _DEBUG
				CS_DLLName = "classification_x64D.dll";
#else
				CS_DLLName = "classification_x64.dll";
#endif // _DEBUG

				m_hCaffeDll1 = ::LoadLibrary(CS_DLLName);
				if (m_hCaffeDll1 != NULL)
				{
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "³õÊ¼»¯£ºÉî¶ÈÑ§Ï°¶¯Ì¬¿â¶ÁÈ¡³É¹¦");
				}
				else
				{
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "³õÊ¼»¯£ºÉî¶ÈÑ§Ï°¶¯Ì¬¿â¶ÁÈ¡Ê§°Ü");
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
					SetDlClassifierParam(m_htDLClassifierHandle, "runtime", "cpu");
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
					SetDlClassifierParam(m_htDLClassifierHandle, "runtime_init", "immediately");
				}
				m_bInitHalDeep = TRUE;
			}
			CountSeconds(&htT2);
			double dTime = htT2[0].D() - htT1[0].D();
			str.Format("time:%fms", dTime * 1000);
			if (m_nProductType == 2 && m_nClassfiyMethod == 2)
			{
				// »ñµÃµ±Ç°±êÇ©Àà±ð¼°¶ÔÓ¦µÄÈ±ÏÝÐòºÅ [2/29/2020 baiyangyang]
				CString   strLeiBiePath;
				strLeiBiePath.Format("%sSysConfig\\ErrTypeMatch.txt", strCurrentPath);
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
						GetPrivateProfileString(sLabel.c_str(), "È±ÏÝÐòºÅ", "-1", c_Temp, 128, strLeiBiePath);
						nIndex = atoi(c_Temp);
						GetPrivateProfileString(sLabel.c_str(), "ÊÇ·ñ±¨È±ÏÝ", "1", c_Temp, 128, strLeiBiePath);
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
							AfxMessageBox("ErrTypeMatch.txtÀïÈ±ÏÝÐòºÅºÍSysErrType.iniÀïµÄ±àºÅ²»Æ¥Åä£¬ÇëÖØÐÂÅäÖÃ");
						}
					}
				}
				else
				{
					int nReturnValue = 0;
					nReturnValue = MessageBox(NULL, "ErrTypeMatch.txt²»´æÔÚ,ÊÇ·ñ¼ÌÐø?", "¾¯¸æ", MB_YESNO | MB_ICONQUESTION);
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
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "³õÊ¼»¯£ºÉî¶ÈÑ§Ï°³õÊ¼»¯³É¹¦");
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:¼ÓÔØÈÎÎñ³É¹¦");
		return m_sStatus;
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "LoadTask():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return m_sStatus;
	}
	catch (...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", "LoadTask()Òì³£");
		return m_sStatus;
	}

}

//ÊÍ·Å¿Õ¼ä
//******************************************************************************//
//º¯Êý:ÊÍ·Å¿Õ¼ä
//²ÎÊý:NULL
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::Free()
{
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
	return m_sStatus;
}

//ÉèÖÃÖÐ¼ä½á¹û
//******************************************************************************//
//º¯Êý:ÉèÖÃÖÐ¼ä½á¹û
//²ÎÊý:
//  s_MiddleResult ÖÐ¼ä½á¹û½á¹¹Ìå
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::SetMiddleResult(const s_MiddleResult &sMiddleResult)
{
	//m_sMiddleResult.vsLocGroupResult = sMiddleResult.vsLocGroupResult;
	m_sMiddleResult = sMiddleResult;
	return m_sStatus;
}
//×Ô¶¯ÌáÈ¡¼ì²âÇøÓò¡ª¡ª²âÁ¿îÒ·½Ê½
void CCheck::MeasureExtractRegion(int  nMeasureNum, HObject hoImg, HTuple hvRangeWid, HTuple hvAmplitudeThreshold, HTuple hvROIWid, HTuple hvMeasureSmooth, HObject *hoRegion)
{
	HTuple   hvRow1Measure, hvRow2Measure;
	HTuple  hvColumn1Measure, hvColumn2Measure;
	HTuple  hvAmplitude1Measure, hvAmplitude2Measure;
	HTuple  hvWidthMeasure, hvDistanceMeasure;
	HTuple  hvHeight, hvWidth;
	GetImageSize(hoImg, &hvWidth, &hvHeight);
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
			//	if (nMeasureNum==1)
			//	{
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
			//	}
	// 			else
	// 			{
	// 				hvRowStart[0]=hvHeight/(i+1);
	// 				hvColStart=hvRangeWid;
	// 				hvRowEnd=hvHeight/2;
	// 				hvColEnd=hvWidth-hvRangeWid;
	// 				hvTmpRow=0.5*(hvRowStart+hvRowEnd);
	// 				hvTmpCol=0.5*(hvColStart+hvColEnd);
	// 				hvTmpDr=hvRowStart-hvRowEnd;
	// 				hvTmpDc=hvColEnd-hvColStart;
	// 				hvTmpPhi=hvTmpDr.TupleAtan2(hvTmpDc);
	// 				double phi=hvTmpPhi[0].D();
	// 				hvTmpLen1=0.5*(((hvTmpDr*hvTmpDr)+(hvTmpDc*hvTmpDc)).TupleSqrt());
	// 			}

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
		int col1 = hvColumn1Measure[0].D();
		int col2 = hvColumn2Measure[0].D();
		GenRectangle1(hoRegion, 0, hvColumn1Measure, hvHeight - 1, hvColumn2Measure);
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
	int nLeftTemp = hvCheckRange[hvSortIdex[hvSortIdex.TupleLength() - 1].D()].D();
	int nRightTemp = hvCheckRange[hvSortIdex[hvSortIdex.TupleLength() - 1].D() + 1].D();
	TupleSelectRange(hv_VertProjection, nLeftTemp, nRightTemp, &hv_Selected);
	TupleMean(hv_Selected, &hv_hMean);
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
	hvLastEdge.Append(nLeftTemp);
	hvLastEdge.Append(nRightTemp);
	return TRUE;
}
//×Ô¶¯ÌáÈ¡¼ì²âÇøÓò
/**********************************************************************************/
// ·½Ê½0£ºÖ±·½Í¼²éÕÒÌáÈ¡ãÐÖµ²éÕÒ¼ì²âÇøÓò
// ·½Ê½1£º±ßÔµÌáÈ¡²éÕÒ¼ì²âÇøÓò
// ·½Ê½2£º²âÁ¿îÒÌáÈ¡¼ì²âÇøÓò
s_Status CCheck::AutoExtractRegion(const s_AutoExtParam sAutoExtParam, HObject hoImg, HObject &hoRegion)
{
	s_Status sTatus;
	try
	{
		HObject hoRegion1;
		HTuple htW, htH;
		int nWidthPixel = 0;
		HObject hoRegionConcat;
		GenEmptyObj(&hoRegionConcat);
		double dRegZoom = 4;
		//WriteImage(hoImg,"bmp",0,"D://hoImg.bmp");
		if (m_nProductType == 2)
		{
			if (m_CfgData.bIsComPressCheck)
			{
				dRegZoom = 4;
			}
		}
		else
		{
			dRegZoom = 8;
		}
		ZoomImageFactor(hoImg, &hoImg, 1 / dRegZoom, 1 / dRegZoom, "nearest_neighbor");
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
				OpeningCircle(hoRegionThresh, &hoRegionThresh, sAutoExtParam.fOpenCoef);
				ClosingCircle(hoRegionThresh, &hoRegionThresh, sAutoExtParam.fOpenCoef);
			}
			//WriteObject(hoImg,"D://hoImg.hobj");			
			Connection(hoRegionThresh, &hoConnectedRegions);
			//Ñ¡ÔñÖÐÐÄ¸½½üµÄÇøÓò
			//SelectShape(hoConnectedRegions,&hoSelectedRegions,"column","and",htW/2-1500,htW/2+1500);
			SelectShapeStd(hoConnectedRegions, &hoSelectedRegions, "max_area", 70);
			FillUp(hoSelectedRegions, &hoSelectedRegions);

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
				// 				HObject hoRegion2;
				// 				ReduceDomain(hoImg,hoRegion,&hoRegion2);
				// 				CropDomain(hoRegion2,&hoRegion2);
				// 				WriteObject(hoRegionConcat,"D://hoRegionConcat.hobj");
			}
			else
			{
				SmallestRectangle1(hoRegion, &htRow1, &htColumn1, &htRow2, &htColumn2);
				//WriteObject(hoRegion,"D://hoRegion.hobj");
			}
			m_hValidRegion = hoRegion;
			if (/*m_CfgData.bUseProductWidthStand*/ m_nProductType == 1 && (htRegNum == 0 || htColumn2 - htColumn1<nWidthPixel*0.7 || htColumn2 - htColumn1>nWidthPixel*1.3 || htRow2 - htRow1<htH*0.7 || htRow2 - htRow1>htH*1.3))
			{
				ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
				sTatus.nErrorType = 1;
				std::string strE;
				strE = "»Ò¶ÈÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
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
			RegionFeatures(hoDomain,"column2",&hvRight);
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
			//¶þ½Öµ¹ÊýµÄÁã½»²æµã¼´ÎªÍ¼ÏñºáÏòÌÝ¶ÈµÄ¾Ö²¿×î´óºÍ¾Ö²¿×îÐ¡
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
			if (m_bStationHole)
			{
				hv_PositionOfSalientLine.Append(0).Append(hvRight);
			}
			if (hv_PositionOfSalientLine.TupleLength() < 2)
			{
				ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
				sTatus.nErrorType = 1;
				std::string strE;
				strE = "±ßÔµÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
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
				if (sAutoExtParam.nProductWidth == 0)//Î´ÉèÖÃ²úÆ·¿í¶È ÕÒ×î´ó¿í¶ÈµÄ×÷Îª¼ì²âÇøÓò
				{
					TupleMax(hv_Wid, &htMax);
					TupleFind(hv_Wid, htMax, &htIndicesL);
				}
				else //Í¨¹ý±ßÔµ²éÕÒÓëÉèÖÃ¿í¶È×î½Ó½üµÄÇøÓò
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
				//  [2/27/2019 zhaoliang] ÇøÓòÌáÈ¡Òì³£
				m_hValidRegion = hoRegion;
				if (/*m_CfgData.bUseProductWidthStand*/m_nProductType == 1 && (hv_PositionOfSalientLine[htIndicesR] - hv_PositionOfSalientLine[htIndicesL] > nWidthPixel*1.3 || hv_PositionOfSalientLine[htIndicesR] - hv_PositionOfSalientLine[htIndicesL] < nWidthPixel*0.7))
				{
					ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
					sTatus.nErrorType = 1;
					std::string strE;
					strE = "±ßÔµÌáÈ¡ÇøÓòÊ§°Ü";
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
					return sTatus;
				}
			}
		}
		else if (sAutoExtParam.nMethod == 2)
		{
			//²âÁ¿¾Ø	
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
				strE = "²âÁ¿îÒ·½Ê½ÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
				return sTatus;
			}
		}
		ZoomRegion(hoRegion, &hoRegion, dRegZoom, dRegZoom);
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "AutoExtractRegion():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return sTatus;
	}
	catch (...)
	{
		std::string strE;
		strE = "AutoExtractRegion()Òì³£";
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return sTatus;
	}
	return sTatus;
}
//»ñÈ¡È±ÏÝÀà±ðº¯Êý
void CCheck::GetErrType(string s_LeiBie, LITHIUM_ERROR_TYPE &ErrType)
{
	ErrType = (LITHIUM_ERROR_TYPE)0;
	string::size_type st_position;
	st_position = s_LeiBie.find("Õý³£");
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
//¹Ì¶¨ÇøÓò¼ì²â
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

		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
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
			//¹ýÂË°×°ß¾Ö²¿ãÐÖµµ¼ÖÂµÄÎÛµãÎó±¨
			Intensity(hoDarkSelReg, hoImage, &htSelMean, &htSelDev);

			if (m_CfgData.nClassfiyMethod == 0 || nRealNum > m_nMaxClassifyNum) //´«Í³·½·¨·ÖÀà
			{
				//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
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
				// [5/20/2019 zhaoliang]Éî¶ÈÑ§Ï°»ñÈ¡·ÖÀà Éî¶ÈÑ§Ï°¶ÔÓÚÈ±ÏÝºÜ¶àµÄÇé¿ö»áÊ±¼äºÜ³¤ ´¦ÀíÕâÖÖÇé¿ö
				if (1)
				{
					//¶Ô·ÖÀàµÄÇøÓò½øÐÐËõ·Åµ½¹Ì¶¨³ß´ç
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
								//¸ù¾Ý»Ò¶È·¶Î§½øÐÐÅÐ
								/*if (hvArea > 0)
								{
									bLightErr = TRUE;
								}*/
								s_LeiBie = m_htPredictedClass.S();
								GetErrType(s_LeiBie, enumErrType);
								if (enumErrType == -1)
								{
									m_FileOperate.WriteAlgExceptionLog("Òì³£ÈÕÖ¾", "Òì³£ÈÕÖ¾", "ÎÞ¸Ã±êÇ©", m_strLogPath);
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
		//¼ì²âÁÁÈ±ÏÝ
		Threshold(hoImage, &hoThreshReg, MIN(htMean[0].D() + sAlgRegion.sTagCfgData.dToleranceWhite*htDev[0].D(), 255), 255);

		if (bIsDynWhite)
		{
			LocalThreshold(hoImage, &hoThreshReg, "adapted_std_deviation", "dark", "mask_size", 31);
			//DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,sAlgRegion.sTagCfgData.dDynWhite,"light");
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}
		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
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
			//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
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
	//¼ì²éÁÁÈ±ÏÝ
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
	//Æ½ÒÆ´íÎóÇøÓòµ½´óÍ¼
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
//  [5/20/2019 zhaoliang]×ª»»´íÎóÀàÐÍ¸úÉî¶ÈÑ§Ï°½á¹û¶ÔÓ¦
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
BOOL CheckLocalThreshold(HObject hoImage, BOOL bLight, double dTolerance, HObject &hoOutPut)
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
		//»³ÒÉ´Ë´¦ÓÐhalconµÄÄÚ²¿bug£¬»áÎó±¨Í¼Ïñ¿ÕÇøÓòµÄÈ±ÏÝ
		GetDomain(hoImagePart, &hoRegionMove);
		try
		{
			LocalThreshold(hoImagePart, &hoTemp, "adapted_std_deviation", HTuple(cstr.GetBuffer()),
				HTuple("mask_size").Append("scale"), HTuple(51).Append(dTolerance));
			Intersection(hoTemp, hoRegionMove, &hoTemp);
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
BOOL  CheckErr(HObject hoImage, HObject hoMeanHigh, BOOL bCheck, BOOL bLight, HObject &hoThreshReg, int nGrayMin, int nGrayMax, double dTolerance)
{
	HObject   hoDynThreshReg;
	GenEmptyObj(&hoDynThreshReg);
	Threshold(hoImage, &hoThreshReg, nGrayMin, nGrayMax);
	if (bCheck)
	{
		CheckLocalThreshold(hoImage, bLight, dTolerance, hoDynThreshReg);
		Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		/*if (bLight)
		{
			DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, dTolerance, "light");
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}
		else
		{
			DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, dTolerance, "dark");
			Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
		}	*/
	}
	return TRUE;
}

BOOL  CCheck::CheckLightDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, HObject ho_BlockRegion,
	HTuple hvRow1, HTuple hvCol1, HTuple hvMean, HTuple hvDev, HTuple hvLeftMean, HTuple hvRightMean, double dToleranceWhite, double dDynWhite, double dMergeDis, HObject& hoLightErr)
{
	HObject hoDynThreshReg, hoClosingReg, hoConnReg, hoTransReg, hoIntersectionReg, hoLeftErr, hoRightErr, hoEdgeErr, hoMeanHigh, hoOpenRegion;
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
	HTuple  hvRow2, hvCol2;
	SmallestRectangle1(ho_Image, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
	CropDomain(ho_Image, &ho_Image);
	Threshold(ho_Image, &hoLightErr, MIN(hvMean[0].D() + dToleranceWhite + 0.5*hvDev[0].D(), 250), 255);
	/*CheckLocalThreshold(ho_Image, TRUE, dDynWhite, hoDynThreshReg);*/
	LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "light",
		HTuple("mask_size").Append("scale"), HTuple(51).Append(dDynWhite));
	/*MeanImage(ho_Image, &hoMeanHigh, 41, 41);
	DynThreshold(ho_Image, hoMeanHigh, &hoDynThreshReg, dToleranceWhite, "light");*/
	//DynThreshold(ho_Image, ho_MeanImage, &hoDynThreshReg, 30, "light");
	Union2(hoLightErr, hoDynThreshReg, &hoLightErr);
	MoveRegion(hoLightErr, &hoLightErr, hvRow1, hvCol1);

	/*Difference(hoLightErr,ho_BlockRegion,&hoLightErr);*/
	/*Intersection(hoLightErr, hoRegion, &hoLightErr);*/
	/*Threshold(hoLeftEdgeReducedImage, &hoLeftErr,  MIN(hvLeftMean[0].D() + dToleranceWhite, 250), 255);
	Union2(hoEdgeErr, hoLeftErr, &hoEdgeErr);
	CheckLocalThreshold(hoLeftEdgeReducedImage, TRUE, dToleranceWhite, hoLeftErr);
	Union2(hoEdgeErr, hoLeftErr, &hoEdgeErr);

	Threshold(hoRightEdgeReducedImage, &hoRightErr, MIN(hvRightMean[0].D() + dToleranceWhite, 250), 255);
	Union2(hoEdgeErr, hoRightErr, &hoEdgeErr);
	CheckLocalThreshold(hoRightEdgeReducedImage, TRUE, dToleranceWhite, hoRightErr);
	Union2(hoEdgeErr, hoRightErr, &hoEdgeErr);*/
	if (dMergeDis <= 1.5)
	{
		dMergeDis = 1.5;
	}
	ClosingCircle(hoLightErr, &hoClosingReg, dMergeDis);
	Connection(hoClosingReg, &hoClosingReg);
	Intersection(hoClosingReg, hoLightErr, &hoIntersectionReg);
	OpeningCircle(hoIntersectionReg, &hoOpenRegion, 1.5);
	Intersection(hoOpenRegion, hoLightErr, &hoIntersectionReg);
	//Connection(hoIntersectionReg, &hoConnReg);
	//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	//Union1(hoTransReg, &hoTransReg);
	//Connection(hoTransReg, &hoConnReg);
	SelectShape(hoIntersectionReg, &hoLightErr, "area", "and", 1, 999999999);
	/*Union2(hoLightErr, hoEdgeErr, &hoLightErr);*/
	return TRUE;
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
		HObject hoLightErr;
		CCheck::CheckLightDefect(ho_Image, ho_MeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage,
			ho_BlockRegion, hvRow1, hvCol1, hvMean, hvDev, hvleftMean, hvRightMean, hvToleranceWhite, hvDynWhite, dMergeDis, hoLightErr);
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
BOOL  CCheck::CheckDarkDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, HObject hoBlockRegion, HTuple htMean, HTuple hvDev,
	HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, HObject& hoDarkErr)
{
	HObject   hoDynThreshReg;
	HObject   hoClosingReg;
	HObject   hoConnReg;
	HObject   hoTransReg, hoIntersectionReg, hoLeftErr, hoRightErr, hoEdgeErr, hoMeanHigh, hoOpenRegion;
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
	Threshold(ho_Image, &hoDarkErr, 0, MAX(htMean[0].D() - dToleranceDark - 0.5*hvDev[0].D(), 0));
	LocalThreshold(ho_Image, &hoDynThreshReg, "adapted_std_deviation", "dark",
		HTuple("mask_size").Append("scale"), HTuple(51).Append(dDynDark));
	/*MeanImage(ho_Image, &hoMeanHigh, 41, 41);
	DynThreshold(ho_Image, hoMeanHigh, &hoDynThreshReg, dToleranceDark, "dark");*/
	/*CheckLocalThreshold(ho_Image, FALSE, dDynDark, hoDynThreshReg);*/
	//DynThreshold(ho_Image, ho_MeanImage, &hoDynThreshReg,30, "dark");
	Union2(hoDarkErr, hoDynThreshReg, &hoDarkErr);
	Difference(hoDarkErr, hoBlockRegion, &hoDarkErr);
	/*Intersection(hoDarkErr, hoRegion,&hoDarkErr);*/
	/*Threshold(hoLeftEdgeReducedImage, &hoLeftErr, 0, MAX(hvLeftMean[0].D() - dToleranceDark, 0));
	Union2(hoEdgeErr, hoLeftErr, &hoEdgeErr);
	CheckLocalThreshold(hoLeftEdgeReducedImage, FALSE, dToleranceDark, hoLeftErr);
	Union2(hoEdgeErr, hoLeftErr, &hoEdgeErr);

	Threshold(hoRightEdgeReducedImage, &hoRightErr, 0, MAX(hvRightMean[0].D() - dToleranceDark, 0));
	Union2(hoEdgeErr, hoRightErr, &hoEdgeErr);
	CheckLocalThreshold(hoRightEdgeReducedImage, FALSE, dToleranceDark, hoRightErr);
	Union2(hoEdgeErr, hoRightErr, &hoEdgeErr);*/
	if (dMergeDis <= 1.5)
	{
		dMergeDis = 1.5;
	}
	ClosingCircle(hoDarkErr, &hoClosingReg, dMergeDis);
	Connection(hoClosingReg,&hoClosingReg);
	Intersection(hoClosingReg, hoDarkErr, &hoIntersectionReg);
	OpeningCircle(hoIntersectionReg, &hoOpenRegion, 1.5);
	Intersection(hoOpenRegion, hoDarkErr, &hoDarkErr);
	//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
	//Union1(hoTransReg, &hoTransReg);
	//Connection(hoTransReg, &hoConnReg);
	//Intersection(hoClosingReg, hoDarkErr, &hoIntersectionReg);
	//hoDarkErr = hoIntersectionReg;
	SelectShape(hoDarkErr, &hoDarkErr, "area", "and", 1, 999999999);
	/*Union2(hoDarkErr, hoEdgeErr, &hoDarkErr);*/
	return TRUE;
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
		HObject hoDarkErr;
		CCheck::CheckDarkDefect(ho_Image, ho_MeanImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, ho_BlockRegion,
			hvMean, hvDev, hvLeftMean, hvRightMean, hvToleranceDark, hvDynDark, hvMergeDis, hoDarkErr);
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
s_Status CCheck::GrayCheck(HObject ho_Image, HObject hoImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult)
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
		HObject hoErrSelReg, hoMeanImage;
		HTuple htMean, htDev, htNum;
		string strClass;//Éî¶ÈÑ§Ï°·ÖÀàµÃµ½µÄÀà±ð
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);
		GenEmptyObj(&hoMeanImage);
		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;
		HTuple hTimeStart1, hTimeCount1;
		CountSeconds(&hTimeStart1);
	/*	MeanImage(hoImage, &hoMeanImage, 40, 40);
		SubImage(hoImage, hoMeanImage, &hoImage, 4, 100);*/
		Intensity(hoImage, hoImage, &htMean, &htDev);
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
			/*MeanImage(hoImage, &hoMeanHigh, 41, 41);*/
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

				hcppthread_handle = new HDevThread(hcppthread_context,
					(void*)(MultiCheckDarkDefect), 12, 1);
				hcppthread_handle->SetInputIconicParamObject(0, hoImage);
				hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
				hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
				hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
				hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
				hcppthread_handle->SetInputCtrlParamTuple(5, htMean);
				hcppthread_handle->SetInputCtrlParamTuple(6, htDev);
				hcppthread_handle->SetInputCtrlParamTuple(7, hvLeftEdgeMean);
				hcppthread_handle->SetInputCtrlParamTuple(8, hvRightEdgeMean);
				hcppthread_handle->SetInputCtrlParamTuple(9, Cfgdata.dToleranceBlack);
				hcppthread_handle->SetInputCtrlParamTuple(10, Cfgdata.dDynBlack);
				hcppthread_handle->SetInputCtrlParamTuple(11, dMergeDis);

				hcppthread_handle->BindOutputIconicParamObject(0, 0, &hoDarkErrRegion);
				hcppthread_handle->ParStart(&hvTread);
				hvThreadAll.Append(hvTread);
				/*CheckErr(hoImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dToleranceBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);*/
				/*Threshold(hoImage, &hoThreshReg, 0, MAX(htMean[0].D() - Cfgdata.dToleranceBlack,0));
				if (bIsDynBlack)
				{
				CheckLocalThreshold(hoImage, FALSE, Cfgdata.dDynBlack, hoDynThreshReg);
				Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);

				/*CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
				CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvRightEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);*/
			}
			//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
	/*		OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
			if (Cfgdata.bIsComPressCheck)
			{
				ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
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
			Difference(hoDarkErrReg, hoBlockRegion, &hoDarkErrReg);
			CountObj(hoDarkErrReg, &htNum);

			int nRealNum = htNum[0].L();
			for (int i = 0; i < htNum; i++)
			{
				HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
				SelectObj(hoDarkErrReg, &hoErrSelReg, i + 1);
				ErrorClass(hoImage, hoErrSelReg, 255, 1, nRealNum, sCheckResult);
			}*/
		}
		if (m_CfgData.bIsCheckWhite)
		{

			/*	HObject  hoLeftRightErrRegion;
				GenEmptyObj(&hoLeftRightErrRegion);*/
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


				hcppthread_handle = new HDevThread(hcppthread_context,
					(void*)(MultiCheckLightDefect), 14, 1);
				hcppthread_handle->SetInputIconicParamObject(0, hoImage);
				hcppthread_handle->SetInputIconicParamObject(1, hoMeanImage);
				hcppthread_handle->SetInputIconicParamObject(2, hoLeftEdgeReducedImage);
				hcppthread_handle->SetInputIconicParamObject(3, hoRightEdgeReducedImage);
				hcppthread_handle->SetInputIconicParamObject(4, hoBlockRegion);
				hcppthread_handle->SetInputCtrlParamTuple(5, hvRow1);
				hcppthread_handle->SetInputCtrlParamTuple(6, hvCol1);
				hcppthread_handle->SetInputCtrlParamTuple(7, htMean);
				hcppthread_handle->SetInputCtrlParamTuple(8, htDev);
				hcppthread_handle->SetInputCtrlParamTuple(9, hvLeftEdgeMean);
				hcppthread_handle->SetInputCtrlParamTuple(10, hvRightEdgeMean);
				hcppthread_handle->SetInputCtrlParamTuple(11, Cfgdata.dToleranceWhite);
				hcppthread_handle->SetInputCtrlParamTuple(12, Cfgdata.dDynWhite);
				hcppthread_handle->SetInputCtrlParamTuple(13, dMergeDis);

				hcppthread_handle->BindOutputIconicParamObject(0, 0, &hoLightErrRegion);
				hcppthread_handle->ParStart(&hvTread);
				hvThreadAll.Append(hvTread);


				/*	HObject  hoTempErrRegion;
					GenEmptyObj(&hoTempErrRegion);*/
					//Threshold(hoImageLight, &hoThreshReg, MIN(htMean[0].D() + Cfgdata.dToleranceWhite, 250), 255);
					///*DynThreshold(hoImage, hoMeanHigh, &hoDynThreshReg, Cfgdata.dDynWhite, "dark");
					//Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);*/
					////WriteObject( hoImage ,"E:\\hoImage.hobj");
					//if (bIsDynWhite)
					//{
					//	CheckLocalThreshold(hoImageLight, TRUE, Cfgdata.dDynWhite, hoDynThreshReg);
					//	Union2(hoThreshReg, hoDynThreshReg, &hoThreshReg);
					//}
					/*CheckErr(hoLeftEdgeReducedImage, hoMeanHigh,bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvLeftEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
						255, Cfgdata.dDynWhite);
					Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
					CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvRightEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
						255, Cfgdata.dDynWhite);*/
						//Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
			}
			//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã

			//if (m_nProductType == 1)
			//{
			//	OpeningCircle(hoThreshReg, &hoThreshReg, 1.5);
			//}
			//if (Cfgdata.bIsComPressCheck)
			//{
			//	ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution*Cfgdata.dComPressRatio);
			//}
			//else
			//{
			//	ClosingCircle(hoThreshReg, &hoClosingReg, Cfgdata.dMergeDis / m_dResolution);
			//}

			//Connection(hoClosingReg, &hoConnReg);
			//ShapeTrans(hoConnReg, &hoTransReg, "rectangle1");
			//Union1(hoTransReg, &hoTransReg);
			//Connection(hoTransReg, &hoConnReg);
			//Intersection(hoConnReg, hoClosingReg, &hoIntersectionReg);

			////WriteObject(hoIntersectionReg,"E:\\4.hobj");
			//if (m_nProductType == 1)
			//{
			//	if (Cfgdata.bIsComPressCheck)
			//	{
			//		SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio, 99999999);
			//	}
			//	else
			//	{
			//		SelectShape(hoIntersectionReg, &hoLightErrReg, "area", "and", Cfgdata.dMinWhiteArea / (m_dResolutionH*m_dResolutionV), 99999999);

			//	}
			//}
			//else
			//{
			//	hoLightErrReg = hoIntersectionReg;
			//	Connection(hoLightErrReg, &hoLightErrReg);
			//}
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
		//	Difference(hoLightErrReg, hoBlockRegion, &hoLightErrReg);
			/*Union2(hoLightErrReg,hoLeftRightErrRegion,&hoLightErrReg);*/


		}
		HDevThread::ParJoin(hvThreadAll);
		HTuple  hvNum;
		Union1(hoLightErrRegion, &hoLightErrRegion);
		Union1(hoDarkErrRegion, &hoDarkErrRegion);
		HObject  hoClosingRegion;
		GenEmptyObj(&hoClosingRegion);
		Union2(hoLightErrRegion, hoDarkErrRegion, &hoLightErrRegion);
		Union1(hoLightErrRegion, &hoLightErrRegion);
		ClosingCircle(hoLightErrRegion,& hoClosingRegion,dMergeDis);
        Connection(hoClosingRegion, &hoClosingRegion);
		Intersection(hoClosingRegion, hoLightErrRegion,&hoLightErrRegion);
		CountObj(hoLightErrRegion, &hvNum);


		CountSeconds(&hTimeCount1);
		hTimeCount1 -= hTimeStart1;

		if (AlGDEBUG)
		{
			CString strTime;
			strTime.Format("È±ÏÝ¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
		}
		CountSeconds(&hTimeStart1);
		for (int i = 0; i < hvNum; i++)
		{
			HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;
			SelectObj(hoLightErrRegion, &hoErrSelReg, i + 1);
			ErrorClass(hoImage, hoErrSelReg, 0, 1, 1, sCheckResult);
		}
		CountSeconds(&hTimeCount1);
		hTimeCount1 -= hTimeStart1;

		if (AlGDEBUG)
		{
			CString strTime;
			strTime.Format("È±ÏÝ·ÖÀàÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
//×Ô¶¯ÌáÈ¡ÇøÓò¼ì²â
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
		string strClass;//Éî¶ÈÑ§Ï°·ÖÀàµÃµ½µÄÀà±ð
		GenEmptyObj(&hoThreshReg);
		GenEmptyObj(&hoDarkErrReg);
		GenEmptyObj(&hoLightErrReg);

		HTuple hvRow1, hvRow2, hvCol1, hvCol2, hvLeftEdgeMean, hvRightEdgeMean, hvLeftEdgeDev, hvRightEdgeDev, hvLeftMean, hvRightMean,
			hvLeftDev, hvRightDev;

		/*Intensity(hoImage, hoImage, &htMean, &htDev);*/
		Intensity(hoLeftReducedImage, hoLeftReducedImage, &hvLeftMean, &hvLeftDev);
		Intensity(hoRightReducedImage, hoRightReducedImage, &hvRightMean, &hvRightDev);
		Intensity(hoLeftEdgeReducedImage, hoLeftEdgeReducedImage, &hvLeftEdgeMean, &hvLeftEdgeDev);
		Intensity(hoRightEdgeReducedImage, hoRightEdgeReducedImage, &hvRightEdgeMean, &hvRightEdgeDev);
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
			MeanImage(hoImage, &hoMeanHigh, 41, 41);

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
				CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvLeftEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
				CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynBlack, FALSE, hoTempErr, 0, MAX(hvRightEdgeMean[0].D() - Cfgdata.dToleranceBlack, 0), Cfgdata.dDynBlack);
				Union2(hoThreshReg, hoTempErr, &hoThreshReg);
			}
			//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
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
				ErrorClass(hoImage, hoErrSelReg, 255, 1, nRealNum, sCheckResult);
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
				CheckErr(hoLeftEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvLeftEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
					255, Cfgdata.dDynWhite);
				Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				CheckErr(hoRightEdgeReducedImage, hoMeanHigh, bIsDynWhite, TRUE, hoTempErrRegion, MIN(hvRightEdgeMean[0].D() + Cfgdata.dToleranceWhite, 250),
					255, Cfgdata.dDynWhite);
				Union2(hoThreshReg, hoTempErrRegion, &hoThreshReg);
				//HObject  hoTempErrRegion;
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
			//ÆÁ±ÎÏà»úÖÐ¼äÎ»ÖÃ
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
			//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã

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
				ErrorClass(hoImage, hoErrSelReg, 0, 1, nRealNum, sCheckResult);
			}
		}
	}
	catch (HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "GrayCheck():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return m_sStatus;
	}
	return m_sStatus;
}
int CCheck::ErrorClass(HObject hoImage, HObject hoErrorRegion, HTuple htMeanIni, int nCheckType, int nRealNum, s_CheckResult &sCheckResult)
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
		GetImageSize(hoImage, &htImageW, &htImageH);
		if ((m_CfgData.nClassfiyMethod == 0 /*|| nRealNum > m_nMaxClassifyNum*/) && m_nProductType == 1) //´«Í³·½·¨·ÖÀà
		{
			//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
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
						//  [1/23/2022 zhaoliang]Õë¿×¹¤Î»¼ì²âµ½µÄ°×µã¶¼ÊÇÕë¿×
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
			//¶Ô·ÖÀàµÄÇøÓò½øÐÐËõ·Åµ½¹Ì¶¨³ß´ç
			HTuple hvRow1, hvRow2, hvCol1, hvCol2;//hoImageÇøÓòÍâ½Ó×ø±ê
			HTuple htW, htH, htRow1, htCol1, htRow2, htCol2;//È±ÏÝÇøÓòÍâ½Ó×ø±ê
			RegionFeatures(hoErrorRegion, "width", &htW);
			RegionFeatures(hoErrorRegion, "height", &htH);
			SmallestRectangle1(hoErrorRegion, &htRow1, &htCol1, &htRow2, &htCol2);
			// 			if (nCheckType == 1)
			// 			{
			// 
			// 				SmallestRectangle1(hoImage, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
			// 				MoveRegion(hoErrorRegion, &hoErrorRegion, hvRow1, hvCol1);
			// 			}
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
			ReduceDomain(hoImage, hoCropReg, &hoClassifyImage);
			CropDomain(hoClassifyImage, &hoClassifyImage);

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
						//¸ù¾Ý»Ò¶È·¶Î§½øÐÐÅÐ
						/*if (hvArea > 0)
						{
						bLightErr = TRUE;
						}*/
						s_LeiBie = m_htPredictedClass.S();
						GetErrType(s_LeiBie, enumErrType);
						if (enumErrType == LB_ET_NORMAL)
						{
							return  0;
						}
						if (enumErrType == -1)
						{
							m_FileOperate.WriteAlgExceptionLog("Òì³£ÈÕÖ¾", "Òì³£ÈÕÖ¾", "ÎÞ¸Ã±êÇ©", m_strLogPath);
						}
					}
				}
				//ConcatObj(hoAllErrRegObj,hoClassifyImage,&hoAllErrRegObj);
			}

			//  [1/23/2022 zhaoliang]Õë¿×¹¤Î»¼ì²âµ½µÄ°×µã¶¼ÊÇÕë¿×
			if (m_bStationHole)
			{
				if (enumErrType == LB_ET_WHITE)
				{
					enumErrType = LB_ET_HOLE;
				}
			}

			if (m_CfgData.bIsUnFold/* && m_nProductType == 1*/)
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
		}
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "ErrorClass():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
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
	//¼ì²éÁÁÈ±ÏÝ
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

	//Æ½ÒÆ´íÎóÇøÓòµ½´óÍ¼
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
	//×ª»»Í¼Ïñ¸ñÊ½  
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
s_Status CCheck::MeargeCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	CString str = m_strTaskPath;
	CString strTime;
	HTuple hTimeStart1, hTimeCount1;
	CountSeconds(&hTimeStart1);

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
	for (; itsHalconImage != lstHalconImage.end(); itsHalconImage++, itsStatImage++, itAlgImageInfo++)
	{
		m_dResolutionH = itsStatImage->dResolutionH;
		m_dResolutionV = itsStatImage->dResolutionV;
		m_dResolution = sqrt(m_dResolutionH*m_dResolutionV);
		//ÅÐ¶ÏÍ¼ÏñÊý¾ÝÊÇ·ñ·ûºÏÒªÇó
		if (itAlgImageInfo->nBits == 24)
		{
			if (itAlgImageInfo->pImageR == NULL
				|| itAlgImageInfo->pImageG == NULL
				|| itAlgImageInfo->pImageB == NULL)
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
				return m_sStatus;
			}
		}
		else if (itAlgImageInfo->nBits == 8)
		{

			if (itAlgImageInfo->pImageData == NULL)
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
				return m_sStatus;
			}
		}
		else
		{
			m_sStatus.nErrorType = 1;
			sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎ»Êý²»¶Ô");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
			return m_sStatus;
		}
		break;
	}
	//ÈÚºÏ´óÍ¼Í¼Ïñ
	if (lstHalconImage.size() > 0)
	{
		//  [11/1/2017 zhaoliang]ÔÚ´óÍ¼ÉÏ¼ì²â
		HObject hoMeanLow, hoMeanHigh, hoDerivGauss, hoTransReg, hoIntersectionReg;
		HObject hoReduceImage, hoExtRegion, hoDynThreshReg, hoClosingReg, hoConnReg, hoDarkErrReg, hoDarkSelReg, hoLightErrReg, hoLightSelReg;
		HTuple	htW, htH, htNum, htMean, htDev;

		CountSeconds(&hTimeStart1);
		//halconº¯ÊýµÄÈÚºÏ·½·¨ºÍÖ¸Õë·½Ê½µÄÈÚºÏ·½·¨
		//MergeWorkStationImageHal(lstHalconImage,m_sAlgInitParam,&m_hWorkStationImage);
		//MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &m_hWorkStationImage);
		//halconº¯ÊýµÄÈÚºÏ·½·¨ºÍÖ¸Õë·½Ê½µÄÈÚºÏ·½·¨
		//MergeWorkStationImageHal(lstHalconImage, m_sAlgInitParam, &m_hWorkStationImage);
		if (m_nAppType == 1)
		{
			MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &m_hWorkStationImage);
		}
		else
		{
			MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo, m_sAlgInitParam, &m_hWorkStationImage);
		}
		//WriteImage(m_hWorkStationImage, "bmp", 0, "D:\\1.bmp");
		//
		CountSeconds(&hTimeCount1);
		hTimeCount1 -= hTimeStart1;
		GetImageSize(m_hWorkStationImage, &htW, &htH);
		HObject hoZoomImage;
		GenEmptyObj(&hoZoomImage);
		if (AlGDEBUG)
		{
			strTime.Format("MergeWorkStationImage¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
			m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
		}

		GenEmptyObj(&hoExtRegion);
		if (m_sAutoExtParam.bIsAutoExt)
		{
			s_CheckResult    sCheckResult;
			CountSeconds(&hTimeStart1);
			if (m_CfgData.bIsComPressCheck)
			{
				ZoomImageFactor(m_hWorkStationImage, &hoZoomImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");
			}
			else
			{
				hoZoomImage = m_hWorkStationImage;
			}
			m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion);

			CountSeconds(&hTimeCount1);
			hTimeCount1 -= hTimeStart1;

			if (AlGDEBUG)
			{
				strTime.Format("AutoExtractRegion¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
			}
			if (m_sStatus.nErrorType != 0)
			{
				m_rcCheckReg.top = 0;
				m_rcCheckReg.bottom = 0;
				m_rcCheckReg.left = 0;
				m_rcCheckReg.right = 0;

				//  [2/28/2019 zhaoliang]µ÷ÊÔÓÃ ±£´æ´íÎóÍ¼Ïñ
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
					ErosionRectangle1(m_hWorkStationImage, &hoTmp, m_sAutoExtParam.nErosionX, 1);
					if (m_nProductType == 2 && m_nClassfiyMethod == 2)
					{
						GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
					}
					else
					{
						GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
					}

					//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
					sCheckResult.lstErrorInfo.sort(Comp);

					// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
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
				//  [2/14/2019 zhaoliang]»ñÈ¡¼ì²âÇøÓòµÄ×ø±ê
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
			//¼ì²âÇøÓòÄÚËõ·¶Î§
			if (m_CfgData.bIsComPressCheck)
			{
				ErosionRectangle1(hoExtRegion, &m_hoAutoExtReg, int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 + 1 /*+ m_CfgData.nEdgePixel*/, 1);
			}
			else
			{
				ErosionRectangle1(hoExtRegion, &m_hoAutoExtReg, m_sAutoExtParam.nErosionX, 1);
			}
			/*HObject  hoLeftImage, hoRightImage,hoLeftRegion,hoRightRegion,hoZoomImageRegion,hoLeftReducedImage,hoRightReducedImage;
			HTuple   hv_Top, hv_Bottom, hv_Left, hv_Right;
			GenEmptyObj(&hoLeftImage);
			GenEmptyObj(&hoRightImage);
			GenEmptyObj(&hoLeftRegion);
			GenEmptyObj(&hoRightRegion);
			GenEmptyObj(&hoZoomImageRegion);
			GenEmptyObj(&hoLeftReducedImage);
			GenEmptyObj(&hoRightReducedImage);
			GetDomain(hoZoomImage,&hoZoomImageRegion);
			SmallestRectangle1(hoZoomImageRegion,&hv_Top,&hv_Left,&hv_Bottom,&hv_Right);
			GenRectangle1(&hoLeftRegion, hv_Top, hv_Left, hv_Bottom,hv_Left + int(m_nImageWidthPixel*m_CfgData.dComPressRatio));
			Difference(hoZoomImageRegion, hoLeftRegion, &hoRightRegion);
			Intersection(hoLeftRegion, hoExtRegion, &hoLeftRegion);
			SmallestRectangle1(hoLeftRegion, &hv_Top, &hv_Left, &hv_Bottom, &hv_Right);
			GenRectangle1(&hoLeftRegion, hv_Top, hv_Left + int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 + 1 + m_CfgData.nEdgePixel, hv_Bottom, hv_Right);
			Intersection(hoRightRegion, hoExtRegion, &hoRightRegion);
			SmallestRectangle1(hoRightRegion, &hv_Top, &hv_Left, &hv_Bottom, &hv_Right);
			GenRectangle1(&hoRightRegion, hv_Top, hv_Left, hv_Bottom, hv_Right - int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 - 1 - int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio));
			ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);

			SmallestRectangle1(hoLeftRegion, &hv_Top, &hv_Left, &hv_Bottom, &hv_Right);
			GenRectangle1(&hoLeftRegion, hv_Top, hv_Left + int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 + 1 + m_CfgData.nEdgePixel, hv_Bottom, hv_Right);
			GenRectangle1(&hoRightRegion, hv_Top, hv_Right -int(m_nImageWidthPixel*m_CfgData.dComPressRatio), hv_Bottom, hv_Right);
			Difference(hoZoomImageRegion, hoRightRegion,&hoLeftRegion);
			Intersection(hoLeftRegion, hoExtRegion,&hoLeftRegion);
			SmallestRectangle1(hoLeftRegion, &hv_Top, &hv_Left, &hv_Bottom, &hv_Right);
			GenRectangle1(&hoLeftRegion, hv_Top, hv_Left+ int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 + 1+ m_CfgData.nEdgePixel, hv_Bottom, hv_Right);
			Intersection(hoRightRegion, hoExtRegion,&hoRightRegion);
			SmallestRectangle1(hoRightRegion, &hv_Top, &hv_Left, &hv_Bottom, &hv_Right);
			GenRectangle1(&hoRightRegion, hv_Top, hv_Left, hv_Bottom, hv_Right- int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 - 1- int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio));
			ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
			ReduceDomain(hoZoomImage, hoLeftRegion, &hoLeftReducedImage);
			ReduceDomain(hoZoomImage, hoRightRegion, &hoRightReducedImage);*/
			ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
			//m_nOverlap
			//	WriteImage( hoReduceImage,"bmp",0,"D:\\hoReduceImage.bmp");
			if (m_CfgData.nCheckMode == 0)
			{
				CountSeconds(&hTimeStart1);

				//HTuple   hvTop, hvBottom, hvLeft, hvRight;
				HObject  hoLeftCheckRegion, hoRightCheckRegion, hoLeftEdgeReducedImage, hoRightEdgeReducedImage;
				//GenEmptyObj(&hoLeftCheckRegion);
				//GenEmptyObj(&hoRightCheckRegion);
				//GenEmptyObj(&hoLeftEdgeReducedImage);
				//GenEmptyObj(&hoRightEdgeReducedImage);
				//SmallestRectangle1(hoExtRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
				//GenRectangle1(&hoLeftCheckRegion,hvTop,hvLeft[0].D()+ MIN(int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio), int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio))
				//,hvBottom, hvLeft[0].D()/* +*/ + MAX(int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio), int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio)));
				//GenRectangle1(&hoRightCheckRegion, hvTop, hvRight[0].D()/*- m_CfgData.nEdgePixel*/ - MAX(int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio), int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio))
				//	, hvBottom, hvRight[0].D()- MIN(int(m_CfgData.nEdgePixel*m_CfgData.dComPressRatio), int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio)));
				//ReduceDomain(hoZoomImage, hoLeftCheckRegion, &hoLeftEdgeReducedImage);
				//ReduceDomain(hoZoomImage, hoRightCheckRegion, &hoRightEdgeReducedImage);
				/*GrayCheck(hoZoomImage, hoLeftReducedImage, hoRightReducedImage,hoLeftEdgeReducedImage, hoRightEdgeReducedImage, m_CfgData, sCheckResult);*/
				GrayCheck(hoZoomImage, hoReduceImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, m_CfgData, sCheckResult);
				//	

				CountSeconds(&hTimeCount1);
				hTimeCount1 -= hTimeStart1;

				if (AlGDEBUG)
				{
					strTime.Format("GrayCheck¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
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
			if (m_nProductType == 1)
			{
				if (m_CfgData.bIsCheckSilk)
				{
					CountSeconds(&hTimeStart1);
					CheckSilk(hoReduceImage, m_CfgData, sCheckResult);
					//  [11/23/2017 zhaoliang] ¼ì²éË¿×´È±ÏÝ					
					CountSeconds(&hTimeCount1);
					hTimeCount1 -= hTimeStart1;
					if (AlGDEBUG)
					{
						strTime.Format("·¢Ë¿¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
					}
				}

			}
			//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
			sCheckResult.lstErrorInfo.sort(Comp);

			//·µ»Ø²ÄÁÏµÄÏñËØ¿í¶È
			HTuple hvRow1, hvCol1, hvRow2, hvCol2;
			SmallestRectangle1(hoExtRegion, &hvRow1, &hvCol1, &hvRow2, &hvCol2);
			sCheckResult.dWidth = hvCol2[0].D() - hvCol1[0].D();
			HTuple htRow1, htRow2, htCol1, htCol2;
			m_rcCheckReg.left = hvCol1[0].D();
			m_rcCheckReg.right = hvCol2[0].D();
			if (sCheckResult.lstErrorInfo.size() > m_CfgData.nMaxErrNum)
			{
				sCheckResult.lstErrorInfo.resize(m_CfgData.nMaxErrNum);
				sCheckResult.nErrorCount = m_CfgData.nMaxErrNum;
			}

			// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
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
		else
		{
			//  [11/1/2017 zhaoliang]°´ÇøÓò½øÐÐ¼ì²â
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
				//»Ò¶È¼ì²âÈ±ÏÝ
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
				else if (itAlgReg->sTagCfgData.nCheckMode == 1)//±ßÔµ¼ì²â
				{
					DerivateCheck(hoReduceImage, *itAlgReg, sCheckResult);

				}
				else if (itAlgReg->sTagCfgData.nCheckMode == 2) //ÆµÓò¼ì²â
				{
					FFTCheck(hoReduceImage, *itAlgReg, sCheckResult);
				};

				if (itAlgReg->sTagCfgData.bIsCheckSilk)
				{
					//  [11/23/2017 zhaoliang] ¼ì²éË¿×´È±ÏÝ
					//¼ì²âÍ··¢Ë¿È±ÏÝ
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
					//ÆÁ±Î±¨³öµÄºÚµãµãÎ»ÖÃ
					DilationRectangle1(m_hoErrUnion, &m_hoErrUnion, 3, 3);
					Difference(hoRegionHysteresis, m_hoErrUnion, &hoRegionHysteresis);
					//ÆÁ±ÎÁ½¸öÏà»úÆ´½ÓÖÐ¼ä²¿·ÖµÄÇøÓò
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


				//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
				sCheckResult.lstErrorInfo.sort(Comp);

				if (sCheckResult.lstErrorInfo.size() > itAlgReg->sTagCfgData.nMaxErrNum)
				{
					sCheckResult.lstErrorInfo.resize(itAlgReg->sTagCfgData.nMaxErrNum);
					sCheckResult.nErrorCount = itAlgReg->sTagCfgData.nMaxErrNum;
				}

				// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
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

		//¶Ô¼ì²â½á¹û½øÐÐÖØÐÂÅÅÐò
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.sort(Comp);

		if (lstHalconImage.size() > 1)
		{
			//´«³ö¼ì²â½á¹û´óÍ¼
			HTuple htChannelNum;
			CountChannels(m_hWorkStationImage, &htChannelNum);

			if (htChannelNum == 1)
			{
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
			}
			else if (htChannelNum == 3)
			{
				sAlgCheckOutputResult->sAlgImageInfo.nFlag = 1;
				sAlgCheckOutputResult->sAlgImageInfo.nBits = 24;

				HTuple type;
				HTuple himgPointerR, himgPointerG, himgPointerB;
				HTuple himgw, himgh;
				GetImagePointer3(m_hWorkStationImage, &himgPointerR, &himgPointerG, &himgPointerG, &type,
					&himgw, &himgh);

				sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx = himgw[0].L();
				sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy = himgh[0].L();

				memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData, (BYTE*)himgPointerR[0].L(),
					sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
				memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
					(BYTE*)himgPointerG[0].L(),
					sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
				memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData + 2 * sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
					(BYTE*)himgPointerB[0].L(),
					sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
			}
		}
	}

	//  [9/4/2017 zhaoliang]¶Ô¼ì²â½á¹û½øÐÐÈÚºÏ ºÏ²¢¹«¹²µÄÈ±ÏÝ²¿·Ö
	//MergeErrorResult(vecsCamCheckResult,sAlgCheckOutputResult->sCheckResult);

	if (sAlgCheckOutputResult->sCheckResult.nErrorCount == 0)
	{
		s_sErrorInfo sErrorInfo;
		sErrorInfo.nErrIDInSplit = 1;
		sErrorInfo.bytErrorType = 0;
		sErrorInfo.nResvered[0] = m_rcCheckReg.left;
		sErrorInfo.nResvered[1] = m_rcCheckReg.right;
		sprintf_s(sErrorInfo.cErrorDescription, "Õý³£");
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.push_back(sErrorInfo);
	}
	CountSeconds(&hTimeCount1);
	hTimeCount1 -= hTimeStart1;
	/*if(AlGDEBUG)
	{
	strTime.Format("¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
	}*/
	return m_sStatus;
}
s_Status CCheck::SingleCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	CString str = m_strTaskPath;
	CString strTime;
	HTuple hTimeStart1, hTimeStart0, hTimeCount1, hTimeCount0;
	CountSeconds(&hTimeStart0);

	m_dCurImageCol = 0;
	m_nFrameIndex++;
	//´æµ¥ÕÅÍ¼ÌáÈ¡µÄÇøÓò×ø±ê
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
			s_CheckResult    sCheckResult;
			sCamCheckResult.nCamID = itsStatImage->nImageInCamID;
			sCamCheckResult.nImageWidth = itsStatImage->nWidth;
			sCamCheckResult.dResolutionH = itsStatImage->dResolutionH;
			sCamCheckResult.dRangeH = itOverLap->dOverLapRange;
			if (nCamNum == 0)
			{

				m_dResolutionH = itsStatImage->dResolutionH;
				m_dResolutionV = itsStatImage->dResolutionV;
				m_dResolution = sqrt(m_dResolutionH*m_dResolutionV);
			}

			//ÅÐ¶ÏÍ¼ÏñÊý¾ÝÊÇ·ñ·ûºÏÒªÇó
			if (itAlgImageInfo->nBits == 24)
			{
				if (itAlgImageInfo->pImageR == NULL
					|| itAlgImageInfo->pImageG == NULL
					|| itAlgImageInfo->pImageB == NULL)
				{
					m_sStatus.nErrorType = 1;
					sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
					return m_sStatus;
				}
			}
			else if (itAlgImageInfo->nBits == 8)
			{
				if (itAlgImageInfo->pImageData == NULL)
				{
					m_sStatus.nErrorType = 1;
					sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
					return m_sStatus;
				}
			}
			else
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext, "%s", "Í¼ÏñÊäÈëÊý¾ÝÎ»Êý²»¶Ô");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", m_sStatus.chErrorContext);
				return m_sStatus;
			}
			HObject hoZoomImage;
			GenEmptyObj(&hoZoomImage);
			GenEmptyObj(&hoExtRegion);
			m_hWorkStationImage = itsHalconImage->ho_Image;
			if (m_nAppType == 4)
			{
				MirrorImage(m_hWorkStationImage, &m_hWorkStationImage, "row");
			}
			if (m_sAutoExtParam.bIsAutoExt)
			{
				CountSeconds(&hTimeStart1);
				if (m_CfgData.bIsComPressCheck)
				{
					ZoomImageFactor(m_hWorkStationImage, &hoZoomImage, m_CfgData.dComPressRatio, m_CfgData.dComPressRatio, "nearest_neighbor");
				}
				else
				{
					hoZoomImage = m_hWorkStationImage;
				}
				HObject hoCropReg;
				m_sStatus = AutoExtractRegion(m_sAutoExtParam, hoZoomImage, hoExtRegion);
				CountSeconds(&hTimeCount1);
				hTimeCount1 -= hTimeStart1;
				if (AlGDEBUG)
				{
					strTime.Format("AutoExtractRegion¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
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
						ErosionRectangle1(m_hWorkStationImage, &hoTmp, m_sAutoExtParam.nErosionX, 1);
						if (m_nProductType == 2 && m_nClassfiyMethod == 2)
						{
							GetErrResult(0, LB_ET_WIDTH, hoTmp, sCheckResult);
						}
						else
						{
							GetErrResult(0, LB_ET_FOREIGN, hoTmp, sCheckResult);
						}

						//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
						sCheckResult.lstErrorInfo.sort(Comp);

						// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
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
					//  [2/14/2019 zhaoliang]»ñÈ¡¼ì²âÇøÓòµÄ×ø±ê
					HTuple htRow1, htRow2, htCol1, htCol2;
					SmallestRectangle1(hoExtRegion, &htRow1, &htCol1, &htRow2, &htCol2);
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
				if (m_CfgData.bIsComPressCheck)
				{
					ErosionRectangle1(hoExtRegion, &m_hoAutoExtReg, int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio) / 2 * 2 + 1, 1);
				}
				else
				{
					ErosionRectangle1(hoExtRegion, &m_hoAutoExtReg, m_sAutoExtParam.nErosionX, 1);

				}

				ReduceDomain(hoZoomImage, m_hoAutoExtReg, &hoReduceImage);
				if (m_CfgData.nCheckMode == 0)
				{
					CountSeconds(&hTimeStart1);
					HObject hoTempRegion;
					GenEmptyObj(&hoTempRegion);
					HObject  hoLeftEdgeReducedImage, hoRightEdgeReducedImage;

					//GrayCheck(hoReduceImage,hoReduceImage,hoTempRegion, hoTempRegion, m_CfgData, sCheckResult);
					GrayCheck(hoZoomImage, hoReduceImage, hoLeftEdgeReducedImage, hoRightEdgeReducedImage, m_CfgData, sCheckResult);
					CountSeconds(&hTimeCount1);
					hTimeCount1 -= hTimeStart1;

					if (AlGDEBUG)
					{
						strTime.Format("GrayCheck¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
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
					CountSeconds(&hTimeStart1);
					CheckSilk(hoReduceImage, m_CfgData, sCheckResult);
					CountSeconds(&hTimeCount1);
					hTimeCount1 -= hTimeStart1;
					if (AlGDEBUG)
					{
						strTime.Format("·¢Ë¿¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D() * 1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
					}
				}
				//½«½á¹û´æÈëvectorÖÐ
				sCamCheckResult.sCheckResult = sCheckResult;
				vecsCamCheckResult.push_back(sCamCheckResult);
			}

			else
			{//3
			 //  [11/1/2017 zhaoliang]°´ÇøÓò½øÐÐ¼ì²â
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
					//»Ò¶È¼ì²âÈ±ÏÝ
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
					else if (itAlgReg->sTagCfgData.nCheckMode == 1)//±ßÔµ¼ì²â
					{
						DerivateCheck(hoReduceImage, *itAlgReg, sCheckResult);

					}
					else if (itAlgReg->sTagCfgData.nCheckMode == 2) //ÆµÓò¼ì²â
					{
						FFTCheck(hoReduceImage, *itAlgReg, sCheckResult);
					};

					if (itAlgReg->sTagCfgData.bIsCheckSilk)
					{
						SilkCheck(hoReduceImage, *itAlgReg, sCheckResult);
					}

				}//2

			}	//3

		}

		for (int i = 0; i < vecsCamCheckResult.size(); i++)
		{
			if (vecsCamCheckResult[i].sCheckResult.lstErrorInfo.size() > m_CfgData.nMaxErrNum)
			{
				vecsCamCheckResult[i].sCheckResult.lstErrorInfo.sort(Comp);
				vecsCamCheckResult[i].sCheckResult.lstErrorInfo.resize(m_CfgData.nMaxErrNum);
				vecsCamCheckResult[i].sCheckResult.nErrorCount = m_CfgData.nMaxErrNum;
			}
		}
		//  [9/4/2017 zhaoliang]¶Ô¼ì²â½á¹û½øÐÐÈÚºÏ ºÏ²¢¹«¹²µÄÈ±ÏÝ²¿·Ö
		//  ½«Á½ÕÅÍ¼µÄ¼ì²â½øÐÐ½á¹ûÈÚºÏºÍ×ø±ê×ª»¯
		MergeErrorResult(vecsCamCheckResult, vecAutoExtRegionInfo, sAlgCheckOutputResult->sCheckResult);
	}

	// if (lstHalconImage.size() > 1)
	// {
	// 	//´«³ö¼ì²â½á¹û´óÍ¼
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
		sprintf_s(sErrorInfo.cErrorDescription, "Õý³£");
		sAlgCheckOutputResult->sCheckResult.lstErrorInfo.push_back(sErrorInfo);
	}
	CountSeconds(&hTimeCount0);
	hTimeCount0 -= hTimeStart0;
	if (AlGDEBUG)
	{
		strTime.Format("×Ü¼ì²âÊ±¼äÎª%.2fms", hTimeCount0[0].D() * 1000);
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
	}
	return m_sStatus;
}
//¼ì²âÖ÷º¯Êý
//******************************************************************************//
//º¯Êý:¼ì²âÖ÷º¯Êý
//²ÎÊý:
//	sAlgCheckInputParam      ÊäÈë£¬¼ì²âÊäÈë½á¹¹Ìå
//	sAlgCheckOutputResult    Êä³ö£¬·µ»Ø¼ì²â½á¹ûÊä³ö½á¹¹Ìå
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage,
	s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	try
	{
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
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;

		itsHalconImageInfo = lstHalconImage.begin();
		for (; itsHalconImageInfo != lstHalconImage.end(); itsHalconImageInfo++)
		{
			CString str;
			str.Format("D://%d.bmp", itsHalconImageInfo->nImageInCameraID);
			WriteObject(itsHalconImageInfo->ho_Image, HTuple(str));
		}
		return m_sStatus;
	}
	catch (...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", "Check()Òì³£");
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
			ErrorClass(hoImage, hoObjectSeL, 0, 3, nRealNum, sCheckResult);
		}

	}
	catch (HException& e)
	{
		sTatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "CheckSilk():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return sTatus;
	}
	return m_sStatus;
}
BOOL CCheck::ByteToHal(s_AlgImageInfo sAlgImageInfo, HObject &hoImage)
{
	char strErr[512];
	// ÅÐ¶¨Í¼ÏñÊý¾ÝÊÇ·ñ·ûºÏÒªÇó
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
			sprintf_s(strErr, "%s", "Í¼ÏñÊý¾ÝÎª¿Õ");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "CDefectCheck()Àà", strErr);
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
			sprintf_s(strErr, "%s", "Í¼ÏñÊý¾ÝÎª¿Õ");
			m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "CDefectCheck()Àà", strErr);
			return TRUE;
		}
	}
	else
	{
		sprintf_s(strErr, "%s", "Í¼ÏñÎ»Êý²»¶Ô");
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "CDefectRegCheck()Àà", strErr);
		return TRUE;
	}
}
BOOL CCheck::MergeWorkStationImage(list<s_HalconImageInfo> lstHalconImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage)
{
	//¸ù¾ÝÖØµþ·¶Î§¼òµ¥Æ´Í¼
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
			//Æ´½ÓËùÓÐµÄÍ¼Ïñ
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
				//Æ´½ÓÍ¼ÏñµÄÆ«ÒÆ×ø±ê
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
		BYTE * pImageBufferTemp = NULL;
		int imgH = 0;
		long imgW = 0;
		int imgWTemp = 0;
		int imgWTemp2 = 0;
		int nChannels = 0;

		BYTE* pByte = m_pImageBuffer;//Æ´½ÓÍ¼ÏñÄÚ´æ

		list<s_StationImageInfo>::iterator itStationImageInfo;
		itStationImageInfo = sAlgInitParam.lstImageInfo.begin();

		list<s_AlgImageInfo>::iterator itsAlgImageInfo;

		list<s_OverLapRange>::iterator itsOverLapRange;

		imgH = itStationImageInfo->nHeight;
		nChannels = itStationImageInfo->nChannels;
		m_nImageWidthPixel = itStationImageInfo->nWidth;
		for (int i = 0; i < imgH; i++)
		{
			itsOverLapRange = sAlgInitParam.lstOverLapRange.begin();

			for (itsAlgImageInfo = lstsAlgImageInfo.begin(); itsAlgImageInfo != lstsAlgImageInfo.end(); itsAlgImageInfo++)
			{
				imgWTemp = itsAlgImageInfo->sizeImage.cx;
				pImageBufferTemp = itsAlgImageInfo->pImageData;
				if (pImageBufferTemp == NULL)
				{
					continue;
				}
				imgWTemp2 = imgWTemp;
				//GenImage1Extern(hoMergeImage, "byte", itsAlgImageInfo->sizeImage.cx,itsAlgImageInfo->sizeImage.cy,(Hlong)itsAlgImageInfo->pImageData, NULL);
				//WriteImage(*hoMergeImage,"bmp",0,"D://adminmerage1.bmp");
				if (itsAlgImageInfo->nImageInCamID > 0)
				{
					int nOverlap = itsOverLapRange->dOverLapRange / itStationImageInfo->dResolutionH;
					nOverlap = nOverlap / 4 * 4;
					m_nOverlap = nOverlap;
					pImageBufferTemp += nOverlap;
					imgWTemp2 -= nOverlap;
					itsOverLapRange++;
				}
				memcpy(pByte, pImageBufferTemp + i * imgWTemp, imgWTemp2);
				pByte += imgWTemp2;
				if (i == 0)
				{
					imgW += imgWTemp2;
				}
			}
		}
		GenImage1Extern(hoMergeImage, "byte", imgW, imgH, (Hlong)m_pImageBuffer, NULL);
		//HObject img;
		//CopyObj(hoMergeImage,img,1,1);
		//WriteObject(*hoMergeImage,"D://hom.hobj");
		//WriteImage(*hoMergeImage,"bmp",0,"D://adminmerage1.bmp");
		if (m_nAppType == 4)
		{
			MirrorImage(*hoMergeImage, hoMergeImage, "row");
		}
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
	//¸ù¾ÝÖØµþ·¶Î§¼òµ¥Æ´Í¼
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

			//Æ´½ÓËùÓÐµÄÍ¼Ïñ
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
				//Æ´½ÓÍ¼ÏñµÄÆ«ÒÆ×ø±ê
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
		//ÕÒµ½Ïà»ú¼äµÄÖØµþÈ±ÏÝ 
		if (vecsCamCheckResult[i].nCamID == 0) //»ñµÃÏà»ú0£¬1ÖØµþÇøÓòµÄ×ø±ê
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

		//¼ÆËã²¼Æ¥¿í¶È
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
					GenRectangle1(&ho_OverLapReg, itSErrorInfoR->RectErrorReg.top, itSErrorInfoR->RectErrorReg.left,
						itSErrorInfoR->RectErrorReg.bottom, itSErrorInfoR->RectErrorReg.right);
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
				ErrorClass(m_hWorkStationImage, ho_MergeReg, 0, 0, nRealNum, sCheckResult);
				//ÕâÀïµÄ×ø±êÒª¸ÄÒ»ÏÂ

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
	return;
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
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", "ClassifyErrType()Òì³£");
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
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", "ClassifyErrType()Òì³£");
		return FALSE;
	}
}
void CCheck::ReadErrType()
{
	//  [1/21/2022 zhaoliang]¶ÁÈ¡²ÎÊýÎÄ¼þ
	m_strErrConfigPath.Format("%s\\SysConfig\\SysErrType.ini", m_FileOperate.GetCurrentAppPath());
	m_vecErrType.clear();
	CString strKey, strValue;
	int nAlgCount = GetPrivateProfileInt("Ëã·¨ÊýÁ¿", "Ëã·¨ÊýÁ¿", 0, m_strErrConfigPath);
	for (int i = 0; i < nAlgCount; i++)
	{
		strKey.Format("Ëã·¨%d", i);
		int nAlgID = GetPrivateProfileInt(strKey, "±àºÅ", 0, m_strErrConfigPath);
		int nErr = GetPrivateProfileInt(strKey, "´íÎóÖÖÀàÊý", 0, m_strErrConfigPath);
		for (int j = 0; j < nErr; j++)
		{
			s_ErrType sErrType;
			sErrType.nAlgID = nAlgID;
			strKey.Format("Ëã·¨%d´íÎó%d", i, j);
			sErrType.nErrID = GetPrivateProfileInt(strKey, "±àºÅ", 0, m_strErrConfigPath);
			GetPrivateProfileString(strKey, "ÃèÊö", "", strValue.GetBuffer(256), 256, m_strErrConfigPath);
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
	GetPrivateProfileString("Ëã·¨0", "´íÎóÖÖÀàÊý", "14", cValue, 100, strErrorTypeFile);
	int nTypeNum = atoi(cValue);

	m_vecErrorType.clear();
	s_ErrorType sErrorType;

	for (int i = 0; i < nTypeNum; i++)
	{
		strName.Format("Ëã·¨0´íÎó%d", i);
		GetPrivateProfileString(strName, "±àºÅ", "1", cValue, 100, strErrorTypeFile);
		sErrorType.nErrorType = atoi(cValue);
		GetPrivateProfileString(strName, "ÃèÊö", "1", cValue, 100, strErrorTypeFile);
		sErrorType.strErrorType.Format("%s", cValue);
		sErrorType.vecLeiBie.clear();
		m_vecErrorType.push_back(sErrorType);
	}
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
//void CCheck::set_error_description(int nErrorType, char* cErrorDescription)
//{
//	switch (nErrorType)
//	{
//		case LB_ET_BLACK:
//		{
//			sprintf(cErrorDescription, "ºÚµã");
//			break;
//		}
//		case LB_ET_WHITE:
//		{
//			sprintf(cErrorDescription, "°×µã");
//			break;
//		}
//		case LB_ET_FOLD:
//		{
//			sprintf(cErrorDescription, "ñÞÖå");
//			break;
//		}
//		case LB_ET_HOLE:
//		{
//			sprintf(cErrorDescription, "Õë¿×");
//			break;
//		}
//		case LB_ET_LINE:
//		{
//			sprintf(cErrorDescription, "Ë¿Îï");
//			break;
//		}
//		case LB_ET_FOREIGN:
//		{
//			sprintf(cErrorDescription, "ÒìÎï");
//			break;
//		}
//		case LB_ET_GLUEBLOCK:
//		{
//			sprintf(cErrorDescription, "½º¿é");
//			break;
//		}
//		case LB_ET_POTEHOLE:
//		{
//			sprintf(cErrorDescription, "ÆÆ¶´");
//			break;
//		}
//		case LB_ET_CHROMATICSPOT:
//		{
//			sprintf(cErrorDescription, "É«²î°ß");
//			break;
//		}
//		case LB_ET_BLUEDOT:
//		{
//			sprintf(cErrorDescription, "À¶µã");
//			break;
//		}
//		case LB_ET_BUMPDOT:
//		{
//			sprintf(cErrorDescription, "°¼Í¹µã");
//			break;
//		}
//		case LB_ET_STREAK:
//		{
//			sprintf(cErrorDescription, "ÌõºÛ");
//			break;
//		}
//		case LB_ET_LACERATIONS:
//		{
//			sprintf(cErrorDescription, "»®ÉË");
//			break;
//		}
//		case LB_ET_BLACKLINE:
//		{
//			sprintf(cErrorDescription, "ºÚÏß");
//			break;
//		}
//		default:
//		{
//			sprintf(cErrorDescription, "ÆäËü");
//			break;
//		}
//	}
//}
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
	if (dErrAreaValue > dMinErrArea)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
BOOL CCheck::GetErrResult(int nRegID, int nErrType, HObject ho_ErrReg, s_CheckResult &sCheckResult, BOOL bIsZoomCheck)
{
	try
	{
		s_sErrorInfo sErrInfo;
		HTuple lRow1, lCol1, lRow2, lCol2, hArea, hSum;
		sErrInfo.nROIIndex = nRegID;
		sErrInfo.nAlgType = 8;
		sErrInfo.nInnerTypeID = LB_AT_ALL;
		sErrInfo.bytErrorType = nErrType;

		//´íÎóÀàÐÍ
		//set_error_description( nErrType , sErrInfo.cErrorDescription );



		if (bIsZoomCheck)
		{
			ZoomRegion(ho_ErrReg, &ho_ErrReg, 1 / m_CfgData.dComPressRatio, 1 / m_CfgData.dComPressRatio);
		}

		//´«³ö²¼Æ¥µÄ×óÓÒÎ»ÖÃ
		sErrInfo.nResvered[0] = m_rcCheckReg.left;
		sErrInfo.nResvered[1] = m_rcCheckReg.right;
		//´«³öµ±Ç°È±ÏÝµÄ±ê×¼Öµ ×öÍ³¼Æ·ÖÎöÓÃ
		sErrInfo.nResvered[2] = m_CfgData.dMinErrBlackArea * 10;

		//  [6/29/2017 zhaoliang] ²ð·Öµ½Ã¿¸ö·ÖÇÐÇøÓò
		HObject ho_InterSection, hoSelObj;
		HTuple  htNum, htArea, htRow, htCol, hv_Ra, hv_Rb, hv_Phi, htIndexSplit;

		CountObj(ho_ErrReg, &htNum);
		for (int i = 0; i < htNum[0].L(); i++)
		{
			SelectObj(ho_ErrReg, &hoSelObj, i + 1);
			AreaCenter(hoSelObj, &htArea, &htRow, &htCol);

			if (htArea == 0)
			{
				continue;
			}

			SmallestRectangle1(hoSelObj, &lRow1, &lCol1, &lRow2, &lCol2);

			SetRect(&sErrInfo.RectErrorReg, lCol1[0].D(), lRow1, lCol2[0].D(), lRow2);

			//´íÎóµÄ³¤ÖáºÍ¶ÌÖá³¤
			EllipticAxis(hoSelObj, &hv_Ra, &hv_Rb, &hv_Phi);
			//SmallestRectangle2(hoSelObj,&lRow1, &lCol1,&hv_Phi,&hv_Ra,&hv_Rb);

			sErrInfo.nErrIDInSplit = 1;

			double dRes = sqrt(m_dResolutionH*m_dResolutionV);

			sErrInfo.dRa = 2 * hv_Ra[0].D()*dRes;
			sErrInfo.dRb = 2 * hv_Rb[0].D()*dRes;
			//´íÎóÃæ»ý
			/*if(nErrType==LB_ET_LINE)
			{
			sErrInfo.dArea = sErrInfo.dRa;
			}
			else*/
			{
				TupleSum(htArea, &hSum);
				sErrInfo.dArea = hSum[0].D()*m_dResolutionH*m_dResolutionV;
				if (m_nProductType == 2 && m_nClassfiyMethod == 2)
				{
					if (!ErrCompareMinArea(nErrType, sErrInfo.dArea))
					{
						continue;
					}
				}
				else
				{
					if (nErrType == LB_ET_BLACK)
					{
						if (sErrInfo.dArea < m_CfgData.dMinErrBlackArea)
						{
							continue;
						}
					}
					else if (nErrType == LB_ET_LINE)
					{
						if (sErrInfo.dArea < m_CfgData.dMinErrLineArea)
						{
							continue;
						}
					}
					else if (nErrType == LB_ET_FOLD)
					{
						if (sErrInfo.dArea < m_CfgData.dMinErrFoldArea)
						{
							continue;
						}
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
							sprintf(sErrInfo.cErrorDescription, "¿í¶ÈÒì³£(%0.0fmm)", dWidth);
						}
						else
						{
							sprintf(sErrInfo.cErrorDescription, "¿í¶ÈÒì³£");
						}
					}
					else if (nErrType == LB_ET_FOREIGN)
					{
						sprintf(sErrInfo.cErrorDescription, "Ç°¾°ÌáÈ¡¿í¶ÈÒì³£");
					}
					else
					{
						set_error_description(nErrType, sErrInfo.cErrorDescription);
					}
					if (m_nAppType != 1)
					{
						s_ErrRoi sErrRoi;
						HObject hRegionTrans, hContour, hSelContour;
						HTuple hNum, hColsBegin, hRows;
						HTuple lMergeDist = m_CfgData.dMergeDis / dRes * m_CfgData.dComPressRatio;
						if (lMergeDist <= 1.5)
						{
							lMergeDist = 1.5;
						}
						ClosingCircle(hoSelObj, &hoSelObj, lMergeDist);
						GenContourRegionXld(hoSelObj, &hContour, "border");
						CountObj(hContour, &hNum);
						for (int n = 0; n < hNum[0].I(); n++)
						{
							HObject  hSelContour;
							GenEmptyObj(&hSelContour);
							SelectObj(hContour, &hSelContour, n + 1);
							SmoothContoursXld(hSelContour, &hSelContour, 3);
							GetContourXld(hSelContour, &hRows, &hColsBegin);
							if (hRows.TupleLength() < 8000)
							{
								for (int k = 0; k < hRows.TupleLength(); k++)
								{
									sErrRoi.dRow = /*m_hWorkStationHei[0].D() - 1 -*/ hRows[k].D();
									sErrRoi.dColStart = hColsBegin[k].D();
									sErrInfo.vecErrRoi.push_back(sErrRoi);
								}
							}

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
							sprintf(sErrInfo.cErrorDescription, "¿í¶ÈÒì³£(%0.0fmm)", dWidth);
						}
						else
						{
							sprintf(sErrInfo.cErrorDescription, "¿í¶ÈÒì³£");
						}

					}
					else if (nErrType == LB_ET_FOREIGN)
					{
						sprintf(sErrInfo.cErrorDescription, "ÒìÎï");
					}
					else
					{
						sprintf(sErrInfo.cErrorDescription, "%s", GetErrDescrption(8, nErrType));
					}
				}
				sCheckResult.lstErrorInfo.push_back(sErrInfo);
				sCheckResult.nErrorCount++;
			}
		}
		return TRUE;
	}
	catch (HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "GetErrResult():" + strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", strE.c_str());
		return FALSE;
	}
	catch (...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà", "GetErrResult()Òì³£");
		return FALSE;
	}

}
//¶¨Î»Ëã·¨µ÷ÓÃÖØÔØ¼ì²âº¯Êý
//******************************************************************************//
//º¯Êý:¶¨Î»Ëã·¨µ÷ÓÃÖØÔØ¼ì²âº¯Êý
//²ÎÊý:
//	sAlgCheckInputParam    ÊäÈë£¬¼ì²âÊäÈë½á¹¹Ìå
//	sMiddleResult          Êä³ö£¬·µ»Ø¶¨Î»Ëã·¨½á¹ûÁ´±í
//  sAlgCheckOutputResult  Êä³ö£¬·µ»Ø¼ì²â½á¹ûÊä³ö½á¹¹Ìå
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage,
	s_MiddleResult *sMiddleResult, s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	return m_sStatus;
}

//¸üÐÂ¼ì²â²ÎÊýº¯Êý
//******************************************************************************//
//º¯Êý:¸üÐÂ¼ì²â²ÎÊýº¯Êý
//²ÎÊý:NULL
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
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
	//¸üÐÂÇøÓò¼ì²â²ÎÊý

	s_AlgRegion sAlgRegion;
	m_lstAlgRegion.clear();

	itReg = m_lstRegion->begin();
	for (; itReg != m_lstRegion->end(); itReg++)
	{
		sAlgRegion.sRegionProperty = *itReg;
		CopyRegParam(sAlgRegion);

		//Éú³É¶ÔÓ¦ÇøÓòµÄÆµÓòÂË²¨Æ÷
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

//±£´æ¼ì²âÄ£°å
//******************************************************************************//
//º¯Êý:±£´æ¼ì²âÄ£°å
//²ÎÊý:NULL
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CCheck::SaveCheckModel()
{

	return m_sStatus;
}

/////////////////////////////////////////////////////////////////////////////
// Ëã·¨ÊôÐÔÉèÖÃÊµÏÖÀàÊµÏÖ
/////////////////////////////////////////////////////////////////////////////

// ¼ì²âËã·¨¿âÊµÏÖÀà¹¹Ôìº¯ÊýºÍÎö¹¹º¯Êý
//******************************************************************************//
CSetPROP::CSetPROP()
{

}
CSetPROP::~CSetPROP()
{

}

//ÊôÐÔÉèÖÃ³õÊ¼»¯
//******************************************************************************//
//º¯Êý:ÊôÐÔÉèÖÃ³õÊ¼»¯
//²ÎÊý:
//	strTaskName      ÊäÈë£¬ÈÎÎñÃû
//	sAlgInitParam    ÊäÈë£¬È«¾ÖÂ·¾¶
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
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
//³õÊ¼²ÎÊýÉèÖÃ-ÐÂ½¨Ä£°å»òÕßÐèÒª»Ö¸´Ä¬ÈÏ²ÎÊýµ÷ÓÃ
s_Status CSetPROP::GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
	s_ALGCheckParam &sCheckParams)
{

	return m_sStatus;
}
//´´½¨Ä£°å
s_Status CSetPROP::CreateModel(const HObject hImgSrc, const HObject hValidRegion,
	const s_ALGCheckParam sCheckParams,
	list<s_RegionProperty>&lstRegion)
{
	return m_sStatus;
}
//ÊôÐÔÉèÖÃÖ÷º¯Êý
//******************************************************************************//
//º¯Êý:ÊôÐÔÉèÖÃÖ÷º¯Êý
//²ÎÊý:
//	sAlgImageInfo     ÊäÈë£¬Í¼Ïñ½á¹¹Ìå   
//	sRegionProperty   ÊäÈë£¬ÇøÓòÊôÐÔ
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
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

//¸´ÖÆÇøÓò
//******************************************************************************//
//º¯Êý:¸´ÖÆÇøÓò
//²ÎÊý:
//	sAlgImageInfo        ÊäÈë£¬Í¼Ïñ½á¹¹Ìå   
//	sDstRegionProperty   Êä³ö£¬Ä¿µÄÇøÓòÊôÐÔ
//  sSrcRegionProperty   ÊäÈë£¬Ô´ÇøÓòÊôÐÔ
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CSetPROP::AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo,
	s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion)
{
	//[Ä¿Ç°Î´ÓÃ]
	return m_sStatus;
}

//ÐÞ¸ÄÇøÓò´óÐ¡
//******************************************************************************//
//º¯Êý:ÐÞ¸ÄÇøÓò´óÐ¡
//¹¦ÄÜ£ºÐÞ¸ÄÇøÓò´óÐ¡ºó£¬µ÷ÓÃº¯Êý£¨¿ÉÖØÐÂÉèÖÃ»òÉú³ÉÄ£°åµÈ£©
//²ÎÊý:
//	sAlgImageInfo        ÊäÈë£¬Í¼Ïñ½á¹¹Ìå   
//	sSrcRegionProperty   ÊäÈë£¬ÇøÓòÊôÐÔ
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CSetPROP::AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo,
	const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion)
{
	//ÇøÓòµ÷Õûºó,½«Ô­ÇøÓòµÄ²ÎÊý¿½±´µ½ÐÞ¸ÄºóµÄÐÂÇøÓò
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

//É¾³ýÇøÓò
//******************************************************************************//
//º¯Êý:É¾³ýÇøÓò
//²ÎÊý:
//	lstnRegionID     ÊäÈë£¬ÇøÓòIDÁ´±í   

//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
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
		//É¾³ýÇøÓòÊ±£¬½«É¾³ý¶ÔÓ¦µÄÇøÓòÐÅÏ¢ÎÄ¼þ¼Ð 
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

//µÃµ½Ëã·¨ÄÚ²¿ÀàÐÍ
//******************************************************************************//
//º¯Êý:µÃµ½Ëã·¨ÄÚ²¿ÀàÐÍ
//²ÎÊý:
//	lstInnerAlgType     Êä³ö£¬Ëã·¨ÄÚ²¿Ö§³ÖËã·¨ÀàÐÍÐÅÏ¢Á´±í
//·µ»Ø:
//	Ëã·¨Ö´ÐÐ×´Ì¬½á¹¹Ìå
//******************************************************************************//
s_Status CSetPROP::GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType)
{
	lstInnerAlgType.clear();
	s_InnerAlgType sInnerAlgType;

	//Ìí¼ÓÄÚ²¿¼ì²âËã·¨
	sInnerAlgType.nInnerTypeID = LB_AT_ALL;
	sInnerAlgType.bPopUpDlg = FALSE;
	sInnerAlgType.bSupportLearn = FALSE;
	//ÉèÖÃ¡°ÄÚ²¿Ëã·¨Ãû³Æ¡±£¬¸ù¾ÝÊµ¼ÊÇé¿ö½øÐÐÉè¶¨
	sprintf_s(sInnerAlgType.cTypeName, "ÎÞÄ£°æ¼ì²â");
	lstInnerAlgType.push_back(sInnerAlgType);

	////Ìí¼ÓÄÚ²¿¼ì²âËã·¨
	//sInnerAlgType.nInnerTypeID  = LB_AT_MODEL;
	//sInnerAlgType.bPopUpDlg     = FALSE;
	//sInnerAlgType.bSupportLearn = FALSE;
	////ÉèÖÃ¡°ÄÚ²¿Ëã·¨Ãû³Æ¡±£¬¸ù¾ÝÊµ¼ÊÇé¿ö½øÐÐÉè¶¨
	//sprintf_s(sInnerAlgType.cTypeName, "Ä£°æ¼ì²â"); 
	//lstInnerAlgType.push_back(sInnerAlgType);

	return m_sStatus;
}
