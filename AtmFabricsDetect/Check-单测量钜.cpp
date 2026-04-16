
#include "stdafx.h"
#include "AtmFabricsDetect.h"
#include "Check.h"
#include <string>

using std::string;
using std::vector;
HINSTANCE            m_hCaffeDll1=NULL;
//__declspec(dllimport) void NetInit(string model_file,
//								   string trained_file,
//								   string mean_file,
//								   string label_file);
typedef std::pair<string, float> Prediction;
__declspec(dllimport) std::vector<Prediction>UseNet(cv::Mat& img, int N);

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// ¼ì²âËã·¨¿âÊµÏÖÀàÊµÏÖ
/////////////////////////////////////////////////////////////////////////////

//±¨´í½á¹û°´ÕÕ´íÎóÀàÐÍÅÅÐò
BOOL Comp(s_sErrorInfo first, s_sErrorInfo second)
{
	//  [6/21/2017 zhaoliang] ÏÈ°´´íÎóÀàÐÍÅÅÐò Í¬Ò»´íÎóÀàÐÍ°´Ãæ»ýÅÅÐò
	if(first.bytErrorType > second.bytErrorType) //ÓÉÐ¡µ½´óÅÅÐò 
	{
		return FALSE;
	}
	else if(first.bytErrorType == second.bytErrorType&&first.dArea <= second.dArea)
	{
		return FALSE;
	}

	// [6/21/2017 zhaoliang] ÏÈ°´Ãæ»ýÅÅÐò Í¬Ò»Ãæ»ý°´´íÎóÀàÐÍÅÅÐò
	//if(first.dArea < second.dArea) //ÓÉ´óµ½Ð¡ÅÅÐò 
	//{
	//	return FALSE;
	//}
	//else if(first.dArea == second.dArea&&first.bytErrorType <= second.bytErrorType)
	//{
	//	return FALSE;
	//}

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
	memset(&m_sStatus,0,sizeof(s_Status));

	m_DeviceHandle = HTuple();
	m_nAlgType = -1;
	m_nProductType = -1;
	m_nAppType=0;
	m_dCurImageCol=0;
	GenEmptyObj(&m_hWorkStationImage);
	GenEmptyRegion(&m_hValidRegion);
	GenEmptyRegion(&m_hoAutoExtReg);
	m_bIsAutoExt=FALSE;
	m_dResolution=1;
	m_dResolutionH=1;
	m_dResolutionV=1;
	SetRect(m_rcCheckReg,0,0,0,0);
	m_nFrameIndex=0;
	m_nZoomWidth=227;
	m_nZoomHeight=227;
	m_nMaxClassifyNum=0;
	m_bIsEnableGPU=0;
	//m_bIsUnFold=FALSE;
	/*m_hCaffeDll1=NULL;*/
	m_bInitCaffeDll=FALSE;
	m_bInitHalDeep=FALSE;
	m_htMsrHandleMeasure=-1;
	m_bMsrHandle=FALSE;
	m_nComMsrHandle=-1;
	m_nComMark=-1;
}
CCheck::~CCheck()
{
	memset(&m_sStatus,0,sizeof(s_Status));

	m_DeviceHandle = HTuple();
	m_nAlgType = -1;
	m_nProductType = -1;
	m_nAppType=0;
	m_dCurImageCol=0;
	GenEmptyObj(&m_hWorkStationImage);
	GenEmptyRegion(&m_hValidRegion);
	GenEmptyRegion(&m_hoAutoExtReg);
	m_bIsAutoExt=FALSE;
	m_dResolution=1;
	m_dResolutionH=1;
	m_dResolutionV=1;
	//	hv_MsrHandle_Measure_01_0=-1;
	SetRect(m_rcCheckReg,0,0,0,0);
	m_nFrameIndex=0;
	if (m_pImageBuffer!=NULL)
	{
		delete []m_pImageBuffer;
		m_pImageBuffer=NULL;
	}
}
BOOL CCheck::InitAlgParam(s_ALGCheckParam* psCheckParams,int nAlgTypID,int nAppType)
{
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;

	//³õÊ¼»¯²ÎÊý
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = nAlgTypID;
	m_nAlgType = nAlgTypID;

	sTypeParam.nInnerTypeID = LB_AT_ALL;
	sprintf_s(sTypeParam.cInnerTypeName,"ÎÞÄ£°æ¼ì²â");
	sTypeParam.lstInnerTypeParam.clear();

	//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
	if(nAppType==1)
	{
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sInnerTypeParam.dCurValue=30;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  =1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sInnerTypeParam.dCurValue = 255;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 7*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.bIsHighParam=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 15*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.bIsHighParam=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1000*PARAMRATIO;
		sInnerTypeParam.dCurValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1;
		sInnerTypeParam.dMinValue = 0.1;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sInnerTypeParam.dCurValue =30;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  =1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sInnerTypeParam.dCurValue = 255;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 7*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.bIsHighParam=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.dCurValue = 15*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.bIsHighParam=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.dCurValue = 0;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sInnerTypeParam.dCurValue = 1;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.dCurValue = 5*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 20;
		sInnerTypeParam.dCurValue = 2;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam=sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[2].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"ÆµÓò¼ì²â");
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam=sInnerTypeParamClassfiy;
		sprintf_s(sInnerTypeParam.cParamName,"·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.nEnumIndex = 0;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"HalÉî¶ÈÑ§Ï°");
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 0*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

	//Ìí¼ÓÈ±ÏÝÉèÖÃÒ³Ãæ
	sTypeParam.nInnerTypeID = LB_AT_ERRSET;
	sprintf_s(sTypeParam.cInnerTypeName,"È±ÏÝÉèÖÃ");
	sTypeParam.lstInnerTypeParam.clear();

	//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
	sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	sInnerTypeParam.dCurValue = 1*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	sInnerTypeParam.dCurValue = 1*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sprintf_s(sInnerTypeParam.cParamName,"ñÞÖåÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	sInnerTypeParam.dCurValue = 1*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

	CopyParam(psCheckParams);
	return TRUE;
}
void  CCheck::CopyRegParam(s_AlgRegion &sAlgRegion)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;

	lstInnerParam=sAlgRegion.sRegionProperty.sTypeCheckParam[0].lstInnerTypeParam.begin();
	int i=0;
	if (sAlgRegion.sRegionProperty.sTypeCheckParam[0].nInnerTypeID==LB_AT_ALL)
	{
		for(;lstInnerParam!=sAlgRegion.sRegionProperty.sTypeCheckParam[0].lstInnerTypeParam.end();lstInnerParam++,i++)
		{
			if(m_nAppType==1)
			{
				switch (i)
				{
				case 0:
					sAlgRegion.sTagCfgData.bIsCheckBlack= (int)lstInnerParam->dCurValue;
					break;
				case 1:
					sAlgRegion.sTagCfgData.dMinBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 2:
					sAlgRegion.sTagCfgData.dToleranceBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 3:
					sAlgRegion.sTagCfgData.dDynBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 4:
					sAlgRegion.sTagCfgData.bIsCheckWhite= (int)lstInnerParam->dCurValue;
					break;
				case 5:
					sAlgRegion.sTagCfgData.dMinWhiteArea = 
						lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 6:
					sAlgRegion.sTagCfgData.dToleranceWhite = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 7:
					sAlgRegion.sTagCfgData.dDynWhite = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 8:
					sAlgRegion.sTagCfgData.bIsCheckSilk= (int)lstInnerParam->dCurValue;
					break;
				case 9:
					sAlgRegion.sTagCfgData.nLineThreshLow = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 10:
					sAlgRegion.sTagCfgData.nLineThreshHigh = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 11:
					sAlgRegion.sTagCfgData.dLineLength = 
						(lstInnerParam->dCurValue/PARAMRATIO);
					break;
				case 12:
					sAlgRegion.sTagCfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
					break;
				case 13:
					sAlgRegion.sTagCfgData.dComPressRatio = lstInnerParam->dCurValue/PARAMRATIO;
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
					sAlgRegion.sTagCfgData.bIsCheckBlack= (int)lstInnerParam->dCurValue;
					break;
				case 1:
					sAlgRegion.sTagCfgData.dMinBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 2:
					sAlgRegion.sTagCfgData.dToleranceBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 3:
					sAlgRegion.sTagCfgData.dDynBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 4:
					sAlgRegion.sTagCfgData.bIsCheckWhite= (int)lstInnerParam->dCurValue;
					break;
				case 5:
					sAlgRegion.sTagCfgData.dMinWhiteArea = 
						lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 6:
					sAlgRegion.sTagCfgData.dToleranceWhite = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 7:
					sAlgRegion.sTagCfgData.dDynWhite = int((lstInnerParam->dCurValue/PARAMRATIO));
					break;
				case 8:
					sAlgRegion.sTagCfgData.bIsCheckSilk= (int)lstInnerParam->dCurValue;
					break;
				case 9:
					sAlgRegion.sTagCfgData.nLineThreshLow = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
				case 10:
					sAlgRegion.sTagCfgData.nLineThreshHigh = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
				case 11:
					sAlgRegion.sTagCfgData.dLineLength = 
						(lstInnerParam->dCurValue/PARAMRATIO);

				case 12:
					sAlgRegion.sTagCfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
					break;
				case 13:
					sAlgRegion.sTagCfgData.dComPressRatio = lstInnerParam->dCurValue/PARAMRATIO;
					break;

				case 14:
					sAlgRegion.sTagCfgData.dMergeDis = 
						(lstInnerParam->dCurValue/PARAMRATIO);
					break;
				case 15:
					sAlgRegion.sTagCfgData.nMaxErrNum = 
						int((lstInnerParam->dCurValue/PARAMRATIO));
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
					sAlgRegion.sTagCfgData.bIsUnFold=(int)lstInnerParam->dCurValue;
					break;
				default:
					break;
				}
			}
		}
	}
	lstInnerParam=sAlgRegion.sRegionProperty.sTypeCheckParam[1].lstInnerTypeParam.begin();
	i=0;
	if (sAlgRegion.sRegionProperty.sTypeCheckParam[1].nInnerTypeID==LB_AT_ERRSET)
	{
		int i=0;
		for(;lstInnerParam!=sAlgRegion.sRegionProperty.sTypeCheckParam[1].lstInnerTypeParam.end();lstInnerParam++,i++)
		{
			switch (i)
			{
			case 0:
				m_CfgData.dMinErrBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
				break;
			case 1:
				m_CfgData.dMinErrLineArea= lstInnerParam->dCurValue/PARAMRATIO;
				break;
			case 2:
				m_CfgData.dMinErrFoldArea= lstInnerParam->dCurValue/PARAMRATIO;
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
	for (;lstTypeParam!=psCheckParams->lstTypeCheckParam.end();lstTypeParam++)
	{
		if (lstTypeParam->nInnerTypeID==LB_AT_ALL)
		{
			lstInnerParam=lstTypeParam->lstInnerTypeParam.begin();
			int i=0;
			for(;lstInnerParam!=lstTypeParam->lstInnerTypeParam.end();lstInnerParam++,i++)
			{

				if(m_nAppType==1)
				{
					switch (i)
					{
					case 0:
						m_CfgData.bIsCheckBlack=(int)lstInnerParam->dCurValue;
						break;
					case 1:
						m_CfgData.dMinBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 2:
						m_CfgData.dToleranceBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 3:
						m_CfgData.dDynBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 4:
						m_CfgData.bIsCheckWhite=(int)lstInnerParam->dCurValue;
						break;
					case 5:
						m_CfgData.dMinWhiteArea = 
							lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 6:
						m_CfgData.dToleranceWhite = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
					case 7:
						m_CfgData.dDynWhite = int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 8:
						m_CfgData.bIsCheckSilk=(int)lstInnerParam->dCurValue;
						break;
					case 9:
						m_CfgData.nLineThreshLow = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 10:
						m_CfgData.nLineThreshHigh = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 11:
						m_CfgData.dLineLength = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 12:
						m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
						break;
					case 13:
						m_CfgData.dComPressRatio = lstInnerParam->dCurValue/PARAMRATIO;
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
						m_CfgData.bIsCheckBlack=(int)lstInnerParam->dCurValue;
						break;
					case 1:
						m_CfgData.dMinBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 2:
						m_CfgData.dToleranceBlack = lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 3:
						m_CfgData.dDynBlack = int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 4:
						m_CfgData.bIsCheckWhite=(int)lstInnerParam->dCurValue;
						break;
					case 5:
						m_CfgData.dMinWhiteArea = 
							lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 6:
						m_CfgData.dToleranceWhite = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 7:
						m_CfgData.dDynWhite = int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 8:
						m_CfgData.bIsCheckSilk=(int)lstInnerParam->dCurValue;
						break;
					case 9:
						m_CfgData.nLineThreshLow = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 10:
						m_CfgData.nLineThreshHigh = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 11:
						m_CfgData.dLineLength = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 12:
						m_CfgData.bIsComPressCheck = (int)lstInnerParam->dCurValue;
						break;
					case 13:
						m_CfgData.dComPressRatio = lstInnerParam->dCurValue/PARAMRATIO;
						break;
					case 14:
						m_CfgData.dMergeDis = 
							(lstInnerParam->dCurValue/PARAMRATIO);
						break;
					case 15:
						m_CfgData.nMaxErrNum = 
							int((lstInnerParam->dCurValue/PARAMRATIO));
						break;
					case 16:
						m_CfgData.nCheckMode = 
							int(lstInnerParam->nEnumIndex);
						break;
					case 17:
						m_CfgData.nClassfiyMethod = 
							int(lstInnerParam->nEnumIndex);
						break;
					case 18:
						m_CfgData.bIsUnFold=(int)lstInnerParam->dCurValue;
						break;
					default:
						break;
					}
				}
			}
		}
		else if (lstTypeParam->nInnerTypeID==LB_AT_ERRSET)
		{
			lstInnerParam=lstTypeParam->lstInnerTypeParam.begin();
			int i=0;
			for(;lstInnerParam!=lstTypeParam->lstInnerTypeParam.end();lstInnerParam++,i++)
			{
				switch (i)
				{
				case 0:
					m_CfgData.dMinErrBlackArea= lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 1:
					m_CfgData.dMinErrLineArea= lstInnerParam->dCurValue/PARAMRATIO;
					break;
				case 2:
					m_CfgData.dMinErrFoldArea= lstInnerParam->dCurValue/PARAMRATIO;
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
	strFileName.Format("%s\\AtmFabricsDetectPara.ini",m_strTaskPath);
	char cValue[100];
	s_TypeCheckParam sTypeParam;
	s_InnerTypeParam sInnerTypeParam;
	psCheckParams->lst_vec_clear();
	psCheckParams->nAlgorithmTypeID = m_nAlgType;



	sTypeParam.nInnerTypeID = LB_AT_ALL;
	sprintf_s(sTypeParam.cInnerTypeName,"ÎÞÄ£°æ¼ì²â");
	sTypeParam.lstInnerTypeParam.clear();

	if(nAppType==1)
	{
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âºÚµã", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  =0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÃæ»ý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°×µã", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãÃæ»ý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  =1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âË¿Îï", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bIsHighParam=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bIsHighParam=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"ÏñÔª");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï³¤¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	}
	else
	{
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âºÚµã", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  =0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÃæ»ý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²â°×µã", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãÃæ»ý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "°×µãËÉ½ô¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âË¿Îï", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bIsHighParam=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cRelationParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bIsHighParam=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿Îï³¤¶È", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25;
		sInnerTypeParam.dMinValue = 0.25;
		sInnerTypeParam.dMaxValue = 1;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cRelationParamName,"");
		sprintf_s(sInnerTypeParam.cParamUnit,"¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 20;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "×î´ó±¨´íÊý", "1", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam=sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[2].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"ÆµÓò¼ì²â");
		GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÄ£Ê½", "0", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam=sInnerTypeParamClassfiy;
		sprintf_s(sInnerTypeParam.cParamName,"·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"HalÉî¶ÈÑ§Ï°");

		GetPrivateProfileString("¼ì²â²ÎÊý", "·ÖÀà·½·¨", "0", cValue, 100, strFileName);
		sInnerTypeParam.nEnumIndex = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ÊÇ·ñÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFileName);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 0*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);
	}
	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

	//Ìí¼ÓÈ±ÏÝÉèÖÃÒ³Ãæ
	sTypeParam.nInnerTypeID = LB_AT_ERRSET;
	sprintf_s(sTypeParam.cInnerTypeName,"È±ÏÝÉèÖÃ");
	sTypeParam.lstInnerTypeParam.clear();

	//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
	sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	sprintf_s(sInnerTypeParam.cParamName,"ñÞÖåÈ±ÏÝÃæ»ý");
	sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
	sInnerTypeParam.nTypeFlag = 1;
	sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
	sInnerTypeParam.dMinValue = 0*PARAMRATIO;
	sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
	GetPrivateProfileString("¼ì²â²ÎÊý", "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFileName);
	sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
	sInnerTypeParam.bHaveTightNess=TRUE;
	sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

	psCheckParams->lstTypeCheckParam.push_back(sTypeParam);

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
	if(nAppType!=4)		//4Îª¶Ô»°¿ò¼ì²â²âÊÔ ²»ÐèÒªÁ¢¼´±£´æ²ÎÊý
	{
		CString  strFileName;
		CFileOperate fileop;
		fileop.CreateMultiLevelPath(m_strTaskPath);
		strFileName.Format("%s\\AtmFabricsDetectPara.ini",m_strTaskPath);
		//Ð´×Ô¶¯ÌáÈ¡ÇøÓòµÄ²ÎÊý
		WritePara(strFileName,sCheckParams,nAppType);

		//Ð´ÇøÓò²ÎÊý
		CString strFile,strTemp;
		strTemp.Format("%d",m_lstRegion->size());
		WritePrivateProfileString("ÇøÓò²ÎÊý","ÇøÓò¸öÊý", strTemp, strFileName);
		list<s_RegionProperty>::iterator itSReg;
		itSReg=m_lstRegion->begin();
		for(;itSReg!=m_lstRegion->end();itSReg++)
		{
			WritePara(strFileName,*itSReg,nAppType);
		}
	}
	return m_sStatus;
}

//ÉèÖÃ±ê×¼²ÎÊý
s_Status CCheck::SetStandParam(const s_StandParam sStandParam,int nAppType)
{
	m_sStandParam=sStandParam;
	return m_sStatus;
}

s_Status CCheck::ReadPara(CString strFile)
{
	m_lstAlgRegion.clear();
	s_AlgRegion sAlgRegion;
	//¶Á×Ô¶¯ÌáÈ¡µÄÇøÓò²ÎÊý
	char cValue[100];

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

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFile);
	m_CfgData.bIsComPressCheck = atoi(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFile);
	m_CfgData.dComPressRatio = atof(cValue);


	GetPrivateProfileString("¼ì²â²ÎÊý", "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFile);
	m_CfgData.dMergeDis = atof(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "×î´ó±¨´íÊý", "1", cValue, 100, strFile);
	m_CfgData.nMaxErrNum = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "¼ì²âÄ£Ê½", "0", cValue, 100, strFile);
	m_CfgData.nCheckMode = int(atof(cValue));

	GetPrivateProfileString("¼ì²â²ÎÊý", "·ÖÀà·½·¨", "0", cValue, 100, strFile);
	m_CfgData.nClassfiyMethod = int(atof(cValue));

	CString strWrite;
	m_nMaxClassifyNum = GetPrivateProfileInt("¼ì²â²ÎÊý", "Éî¶ÈÑ§Ï°×î´ó·ÖÀàÊý", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_nMaxClassifyNum==-1)
	{
		m_nMaxClassifyNum=3;
		strWrite.Format("%d",m_nMaxClassifyNum);
		WritePrivateProfileString("¼ì²â²ÎÊý", "Éî¶ÈÑ§Ï°×î´ó·ÖÀàÊý", strWrite, strFile); 
	}

	m_bIsEnableGPU = GetPrivateProfileInt("¼ì²â²ÎÊý", "ÊÇ·ñÆôÓÃGPU", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_bIsEnableGPU==-1)
	{
		m_bIsEnableGPU=0;
		strWrite.Format("%d",m_bIsEnableGPU);
		WritePrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆôÓÃGPU", strWrite, strFile); 
	}
	GetPrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFile);
	m_CfgData.bIsUnFold = int(atof(cValue));

	//bIsUnFold = GetPrivateProfileInt("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", -1, strFile);//ÏµÍ³Ä¬ÈÏÖ§³Ö
	if (m_CfgData.bIsUnFold==-1)
	{
		m_CfgData.bIsUnFold=0;
		strWrite.Format("%d",m_CfgData.bIsUnFold);
		WritePrivateProfileString("¼ì²â²ÎÊý", "ÊÇ·ñÆÁ±ÎñÞÖå", strWrite, strFile); 
	}


	GetPrivateProfileString("¼ì²â²ÎÊý", "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFile);
	m_CfgData.dMinErrBlackArea = atof(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFile);
	m_CfgData.dMinErrLineArea = atof(cValue);

	GetPrivateProfileString("¼ì²â²ÎÊý", "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFile);
	m_CfgData.dMinErrFoldArea = atof(cValue);


	//¶ÁÊÖ¶¯ÇøÓò²ÎÊý
	CString strTitle,strTemp;
	list<s_RegionProperty>::iterator itSReg;
	for(itSReg=m_lstRegion->begin();itSReg!=m_lstRegion->end();itSReg++)
	{

		s_TypeCheckParam sTypeParam;
		s_InnerTypeParam sInnerTypeParam;

		char cValue[100];

		strTitle.Format("ÇøÓò%d²ÎÊý",itSReg->nROIIndex);

		sTypeParam.nInnerTypeID = LB_AT_ALL;
		sprintf_s(sTypeParam.cInnerTypeName,"ÎÞÄ£°æ¼ì²â");
		sTypeParam.lstInnerTypeParam.clear();

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âºÚµã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "¼ì²âºÚµã", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckBlack = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "ºÚµãÃæ»ý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinBlackArea = atof(cValue);
		sInnerTypeParam.dCurValue=atof(cValue);

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "ºÚµãËÉ½ô¶È", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceBlack = int(atof(cValue));
		sInnerTypeParam.dCurValue= int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿ºÚËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "¾Ö²¿ºÚËÉ½ô", "30", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynBlack = atof(cValue);
		sInnerTypeParam.dCurValue= int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²â°×µã");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "¼ì²â°×µã", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckWhite = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "°×µãÃæ»ý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMinWhiteArea = atof(cValue);
		sInnerTypeParam.dCurValue= atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"°×µãËÉ½ô¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "°×µãËÉ½ô¶È", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dToleranceWhite = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¾Ö²¿°×ËÉ½ô");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "¾Ö²¿°×ËÉ½ô", "255", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dDynWhite = atof(cValue);
		sInnerTypeParam.dCurValue= int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âË¿Îï");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "¼ì²âË¿Îï", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsCheckSilk = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïµÍÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "Ë¿ÎïµÍÁÙ½çÖµ", "7", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshLow = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï¸ßÁÙ½çÖµ");
		sprintf_s(sInnerTypeParam.cParamUnit,"»Ò½×");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 1*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 255*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "Ë¿Îï¸ßÁÙ½çÖµ", "15", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.nLineThreshHigh = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿Îï³¤¶È");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "Ë¿Îï³¤¶È", "5", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sAlgRegion.sTagCfgData.dLineLength = atof(cValue)*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ¼ì²â");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "Ñ¹Ëõ¼ì²â", "0", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atoi(cValue);
		sAlgRegion.sTagCfgData.bIsComPressCheck = atoi(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ñ¹Ëõ±ÈÂÊ");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.25*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.25*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		GetPrivateProfileString(strTitle, "Ñ¹Ëõ±ÈÂÊ", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dComPressRatio = atof(cValue);
		sInnerTypeParam.dCurValue= atof(cValue);
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"È±ÏÝºÏ²¢¾àÀë");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.2*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0.2*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 50*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "È±ÏÝºÏ²¢¾àÀë", "5", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.dMergeDis =atof(cValue);
		sInnerTypeParam.dCurValue =  atof(cValue);

		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"×î´ó±¨´íÊý");
		sprintf_s(sInnerTypeParam.cParamUnit,"¸ö");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 1;
		sInnerTypeParam.dMinValue = 1;
		sInnerTypeParam.dMaxValue = 10;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "×î´ó±¨´íÊý", "1", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nMaxErrNum = int(atof(cValue));
		sInnerTypeParam.dCurValue = int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamTmp;
		sInnerTypeParam=sInnerTypeParamTmp;
		sprintf_s(sInnerTypeParam.cParamName,"¼ì²âÄ£Ê½");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"»Ò¶È¼ì²â");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"±ßÔµ¼ì²â");
		sInnerTypeParam.sEnum[1].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"ÆµÓò¼ì²â");
		GetPrivateProfileString(strTitle, "¼ì²âÄ£Ê½", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nCheckMode = int(atof(cValue));
		sInnerTypeParam.nEnumIndex=int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		s_InnerTypeParam sInnerTypeParamClassfiy;
		sInnerTypeParam=sInnerTypeParamClassfiy;
		sprintf_s(sInnerTypeParam.cParamName,"·ÖÀà·½·¨");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 2;
		sInnerTypeParam.sEnum[0].nindex=0;
		sprintf_s(sInnerTypeParam.sEnum[0].cName,"´«Í³·½·¨");
		sInnerTypeParam.sEnum[1].nindex=1;
		sprintf_s(sInnerTypeParam.sEnum[1].cName,"CafÉî¶ÈÑ§Ï°");
		sInnerTypeParam.sEnum[2].nindex=2;
		sprintf_s(sInnerTypeParam.sEnum[2].cName,"HalÉî¶ÈÑ§Ï°");
		GetPrivateProfileString(strTitle, "·ÖÀà·½·¨", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.nClassfiyMethod = int(atof(cValue));
		sInnerTypeParam.nEnumIndex=int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		sprintf_s(sInnerTypeParam.cParamName,"ÊÇ·ñÆÁ±ÎñÞÖå");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 4;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=FALSE;
		GetPrivateProfileString(strTitle, "ÊÇ·ñÆÁ±ÎñÞÖå", "0", cValue, 100, strFile);
		sAlgRegion.sTagCfgData.bIsUnFold = int(atof(cValue));
		sInnerTypeParam.nEnumIndex=int(atof(cValue));
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ó¦ÓÃ");
		sprintf_s(sInnerTypeParam.cParamUnit,"");
		sInnerTypeParam.nTypeFlag = 0;
		sInnerTypeParam.dMinStep  = 1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 1*PARAMRATIO;
		sInnerTypeParam.dCurValue = 0*PARAMRATIO;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);


		itSReg->sTypeCheckParam[0]=sTypeParam;
		//Ôö¼ÓÈ±ÏÝÉèÖÃ²ÎÊý
		sTypeParam.nInnerTypeID = LB_AT_ERRSET;
		sprintf_s(sTypeParam.cInnerTypeName,"È±ÏÝÉèÖÃ");
		sTypeParam.lstInnerTypeParam.clear();

		//  [5/25/2017 zhaoliang]·þÎñÆ÷Ö»´«Ê¹ÓÃÆµ´Î¸ß¡¢¶Ô¼ì²âÐ§¹ûÓ°ÏìÃ÷ÏÔµÄ²ÎÊý
		sprintf_s(sInnerTypeParam.cParamName,"ºÚµãÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		GetPrivateProfileString(strTitle, "ºÚµãÈ±ÏÝÃæ»ý", "0.5", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"Ë¿ÎïÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		GetPrivateProfileString(strTitle, "Ë¿ÎïÈ±ÏÝÃæ»ý", "0.3", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		sprintf_s(sInnerTypeParam.cParamName,"ñÞÖåÈ±ÏÝÃæ»ý");
		sprintf_s(sInnerTypeParam.cParamUnit,"mm*mm");
		sInnerTypeParam.nTypeFlag = 1;
		sInnerTypeParam.dMinStep  = 0.1*PARAMRATIO;
		sInnerTypeParam.dMinValue = 0*PARAMRATIO;
		sInnerTypeParam.dMaxValue = 100*PARAMRATIO;
		GetPrivateProfileString(strTitle, "ñÞÖåÈ±ÏÝÃæ»ý", "1", cValue, 100, strFile);
		sInnerTypeParam.dCurValue = atof(cValue)*PARAMRATIO;
		sInnerTypeParam.bHaveTightNess=TRUE;
		sTypeParam.lstInnerTypeParam.push_back(sInnerTypeParam);

		itSReg->sTypeCheckParam[1]=sTypeParam;

		sAlgRegion.sRegionProperty=*itSReg;

		HObject hoGaussFilter1,hoGaussFilter2;
		HTuple htRow1,htCol1,htRow2,htCol2,htFilterWid,htFilterHei;
		SmallestRectangle1(itSReg->hRegion,&htRow1,&htCol1,&htRow2,&htCol2);
		htFilterWid=htCol2-htCol1+1;
		htFilterHei=htRow2-htRow1+1;

		CString strFftData;

		strFftData.Format("%s\\FftData.dat",m_strTaskPath);
		//if(m_FileOperate.IsFileExist(strFftData))
		{
			//ReadFftOptimizationData(HTuple(strFftData));
			GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft",htFilterWid, 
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
s_Status CCheck::WritePara(CString strFile,const s_ALGCheckParam sAlgCheckParam, int nAppType)
{
	//±éÀú¼ì²â²ÎÊýÁ´±í Ð´²ÎÊý
	std::list<s_TypeCheckParam>::const_iterator lstTypeParam;
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	CString strTemp;

	lstTypeParam=sAlgCheckParam.lstTypeCheckParam.begin();
	for(;lstTypeParam!=sAlgCheckParam.lstTypeCheckParam.end();lstTypeParam++)
	{
		//Ð¡Ëã·¨ÎªÈ±ÏÝ¼ì²â
		if(lstTypeParam->nInnerTypeID==LB_AT_ALL)
		{
			lstInnerParam=lstTypeParam->lstInnerTypeParam.begin();
			for(;lstInnerParam!=lstTypeParam->lstInnerTypeParam.end();lstInnerParam++)
			{
				if(lstInnerParam->nTypeFlag==1)
				{
					strTemp.Format("%.2f",lstInnerParam->dCurValue);

				}
				else if(lstInnerParam->nTypeFlag==0||lstInnerParam->nTypeFlag==4)
				{
					strTemp.Format("%d",(int)lstInnerParam->dCurValue);
				}
				else if(lstInnerParam->nTypeFlag==2)
				{
					strTemp.Format("%d",lstInnerParam->nEnumIndex);
				}
				WritePrivateProfileString("¼ì²â²ÎÊý",lstInnerParam->cParamName, strTemp, strFile);
			}	
		}
		if(lstTypeParam->nInnerTypeID==LB_AT_ERRSET)
		{
			lstInnerParam=lstTypeParam->lstInnerTypeParam.begin();
			for(;lstInnerParam!=lstTypeParam->lstInnerTypeParam.end();lstInnerParam++)
			{
				if(lstInnerParam->nTypeFlag==1)
				{
					strTemp.Format("%.2f",lstInnerParam->dCurValue);

				}
				else if(lstInnerParam->nTypeFlag==0||lstInnerParam->nTypeFlag==4)
				{
					strTemp.Format("%d",(int)lstInnerParam->dCurValue);
				}
				else if(lstInnerParam->nTypeFlag==2)
				{
					strTemp.Format("%d",lstInnerParam->nEnumIndex);
				}
				WritePrivateProfileString("¼ì²â²ÎÊý",lstInnerParam->cParamName, strTemp, strFile);
			}	
		}
		// ÆäËû×ÓËã·¨²ÎÊý´æ´¢ [5/16/2017 BYY]
	}
	return m_sStatus;
}

s_Status CCheck::WritePara(CString strFile,const s_RegionProperty sRegionProperty,int nAppType)
{
	std::list<s_InnerTypeParam>::const_iterator lstInnerParam;
	CString strTitle,strTemp;

	for(int i=0;i<2;i++)
	{
		lstInnerParam=sRegionProperty.sTypeCheckParam[i].lstInnerTypeParam.begin();
		for(;lstInnerParam!=sRegionProperty.sTypeCheckParam[i].lstInnerTypeParam.end();lstInnerParam++)
		{
			if(lstInnerParam->nTypeFlag==1)
			{
				strTemp.Format("%.2f",lstInnerParam->dCurValue);
			}
			else if(lstInnerParam->nTypeFlag==0||lstInnerParam->nTypeFlag==4)
			{
				strTemp.Format("%d",(int)lstInnerParam->dCurValue);
			}
			else if(lstInnerParam->nTypeFlag==2)
			{
				strTemp.Format("%d",lstInnerParam->nEnumIndex);
			}
			strTitle.Format("ÇøÓò%d²ÎÊý",sRegionProperty.nROIIndex);
			WritePrivateProfileString(strTitle,lstInnerParam->cParamName, strTemp, strFile);
		}
	}
	return m_sStatus;
}
s_Status CCheck::Init(const s_AlgInitParam& sAlgInitParam,s_ALGCheckParam* psCheckParams,int nAlgTypID,int nAppType)
{
	m_sAlgInitParam=sAlgInitParam;
	//´´½¨ÈÕÖ¾¼ÇÂ¼Â·¾¶
	CString str;
	str.Format("%s",m_sAlgInitParam.cAlglogPath);
	if(str.GetAt(str.GetLength()-1)=='\\')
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

	InitAlgParam(psCheckParams,nAlgTypID,nAppType);
	m_psCheckParams=psCheckParams;

	m_nAlgType=nAlgTypID;
	m_nAppType=nAppType;

	SetSystem("parallelize_operators", "true");
	m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:³õÊ¼»¯³É¹¦");
	list<s_StationImageInfo>::iterator itStationImageInfo;
	itStationImageInfo=m_sAlgInitParam.lstImageInfo.begin();
	//list<s_AlgImageInfo>::iterator itsAlgImageInfo;
	//itsAlgImageInfo=m_sAlgInitParam.lstImageInfo.begin();
	m_pImageBuffer=new BYTE[itStationImageInfo->nWidth*itStationImageInfo->nHeight*8*2+ sizeof(BITMAPINFOHEADER) + 256*sizeof(RGBQUAD)+10000];
	// 	if (itsAlgImageInfo->nFlag==1)
	// 	{
	// 	 m_pImageBuffer=new BYTE[itsAlgImageInfo->sizeImage.cx*itsAlgImageInfo->sizeImage.cy*3*itsAlgImageInfo->nBits*m_sAlgInitParam.lstImageInfo.size()+ sizeof(BITMAPINFOHEADER) + 256*sizeof(RGBQUAD)+10000];
	// 
	// 	}
	// 	else if (itsAlgImageInfo->nFlag==0)
	// 	{
	// 	m_pImageBuffer=new BYTE[itStationImageInfo->nWidth*itStationImageInfo->nHeight*itsAlgImageInfo->nBits*m_sAlgInitParam.lstImageInfo.size()+ sizeof(BITMAPINFOHEADER) + 256*sizeof(RGBQUAD)+10000];

	//	}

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
s_Status CCheck::LoadTask(const char *strTaskName,const s_StandParam sStandParam,list<s_RegionProperty> &lstRegion, const s_AutoExtParam sAutoExtParam,PRODUCTTYPE eumProductType)
{	
	//Éú³ÉÈÎÎñÂ·¾¶
	try
	{
		SetHcppInterfaceStringEncodingIsUtf8(false);
		s_Status status;
		m_sStatus=status;
		m_enumProduct=eumProductType;
		m_sStandParam=sStandParam;
		m_lstRegion=&lstRegion;
		m_sAutoExtParam=sAutoExtParam;

		if(lstRegion.size()>0)
		{
			m_bIsAutoExt=FALSE;
		}
		else if(lstRegion.size()==0)
		{
			m_bIsAutoExt=TRUE;
		}

		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:¼ÓÔØÈÎÎñ");
		m_strTaskName = strTaskName; 
		m_strAlgName.Format("AtmFabricsDetect");
		m_strTaskPath.Format("%s\\CamAndTask\\AlgTask\\%s",m_sAlgInitParam.cAlgModePath,m_strAlgName);

		//¶ÁÈ¡²ÎÊý
		m_FileOperate.CreateMultiLevelPath(m_strTaskPath);
		//Çå¿Õ¼ì²âÁ´±í
		Free();
		//¶ÁÈ¡½¨Ä£ÊôÐÔ²ÎÊý
		CString  strFileName;
		strFileName.Format("%s\\AtmFabricsDetectPara.ini",m_strTaskPath);

		BOOL bRet=m_FileOperate.IsFileExist(strFileName);
		if(!bRet)
		{
			InitAlgParam(m_psCheckParams,m_nAlgType,m_nAppType);
		}
		else
		{
			GetAlgParam(m_psCheckParams,m_nAppType);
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
			for (Index=0; Index<=(DeviceIDs.TupleLength())-1; Index+=1)
			{
				GetComputeDeviceInfo (DeviceIDs[Index], "name", &DeviceName);
				GetComputeDeviceInfo (DeviceIDs[Index], "vendor", &DeviceVendor);
				if (DeviceVendor =="NVIDIA Corporation")
				{
					OpenComputeDevice(HTuple(DeviceIDs[Index]), &m_DeviceHandle);
					break;
				}
			}
			if (m_DeviceHandle.TupleLength()>0)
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
		if(m_CfgData.nClassfiyMethod==1)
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


				string model_file=strAlgPath+"\\AtmPublicLib\\AlgDeep\\deploy.prototxt";
				string trained_file = strAlgPath+"\\AtmPublicLib\\AlgDeep\\classfiy.caffemodel";
				string mean_file = strAlgPath+"\\AtmPublicLib\\AlgDeep\\imagenet_mean.binaryproto";
				string label_file =strAlgPath+ "\\AtmPublicLib\\AlgDeep\\label.txt";

				NetInit_(model_file, trained_file, mean_file, label_file);
			}		
		}
		else if (m_CfgData.nClassfiyMethod==2)
		{
			//[7/2/2019 cby]
			CString str ;
			HTuple htT1,htT2;
			CountSeconds(&htT1);

			HTuple hv_Exception;
			string modelpath=strAlgPath+"\\AtmPublicLib\\AlgDeep\\classifier_frabic.hdl";
			m_htFileName=HTuple(modelpath.c_str());
			if(!m_bInitHalDeep)
			{
				ReadDlClassifier(m_htFileName,&m_htDLClassifierHandle);
				SetDlClassifierParam(m_htDLClassifierHandle,"batch_size",1);
				try
				{
					SetDlClassifierParam(m_htDLClassifierHandle, "runtime", "cpu");
					//m_htRuntime = "cpu";
				}
				catch (HException &HDevExpDefaultException)
				{
					CString str=HDevExpDefaultException.ErrorMessage().Text();
					HDevExpDefaultException.ToHTuple(&hv_Exception);
					//Keep the 'cpu' runtime if switching to 'gpu' failed.
					//m_htRuntime = "cpu";
				}
				////This initializes the runtime environment immediately.
				//HTuple hvRunTime;
				//GetDlClassifierParam(m_htDLClassifierHandle,"runtime",&hvRunTime);
				//CString str=hvRunTime.S();
				if(m_nAppType==1)
				{
					SetDlClassifierParam(m_htDLClassifierHandle, "runtime_init", "immediately");
				}
				m_bInitHalDeep=TRUE;
			}
			CountSeconds(&htT2);
			double dTime=htT2[0].D()-htT1[0].D();
			str.Format("time:%fms",dTime*1000);

		}
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "³õÊ¼»¯£ºÉî¶ÈÑ§Ï°³õÊ¼»¯³É¹¦");
		m_bInitCaffeDll = TRUE;
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", "¼ì²â:¼ÓÔØÈÎÎñ³É¹¦");

		return m_sStatus;
	}
	catch(HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "LoadTask():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return m_sStatus;
	}
	catch(...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà","LoadTask()Òì³£");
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
	if(m_nAppType==1)
	{
		if(m_hCaffeDll1)
		{
			FreeLibrary(m_hCaffeDll1);
			m_hCaffeDll1=NULL;
		}
		m_hCaffeDll1=NULL;
		m_bInitCaffeDll=FALSE;
	}
	if(m_nAppType==1)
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
void CCheck::MeasureExtractRegion(int  nMeasureNum,HObject hoImg,HTuple hvRangeWid,HTuple hvAmplitudeThreshold,HTuple hvROIWid,HTuple hvMeasureSmooth,HObject *hoRegion)
{
	HTuple   hvRow1Measure,hvRow2Measure;
	HTuple  hvColumn1Measure, hvColumn2Measure;
	HTuple  hvAmplitude1Measure, hvAmplitude2Measure;
	HTuple  hvWidthMeasure, hvDistanceMeasure;		
	HTuple  hvHeight,hvWidth;
	GetImageSize(hoImg,&hvWidth,&hvHeight);
	WriteObject(hoImg,"E:\\hoImg.hobj");
	if (nMeasureNum==1)
	{
	     if (!m_bMsrHandle||m_nComMsrHandle!=m_nComMark)
	        {
			HTuple hvRowStart,hvRowEnd;
			HTuple hvColStart,hvColEnd;
			HTuple  hvTmpRow, hvTmpCol;
			HTuple  hvTmpPhi,hvTmpDr,hvTmpDc;
			HTuple  hvTmpLen1,hvTmpLen2;
			hvRowStart=hvHeight/2;
			hvColStart=hvRangeWid;
			hvRowEnd=hvHeight/2;
			hvColEnd=hvWidth-hvRangeWid;
			hvTmpRow=0.5*(hvRowStart+hvRowEnd);
			hvTmpCol=0.5*(hvColStart+hvColEnd);
			hvTmpDr=hvRowStart-hvRowEnd;
			hvTmpDc=hvColEnd-hvColStart;
			hvTmpPhi=hvTmpDr.TupleAtan2(hvTmpDc);
			double phi=hvTmpPhi[0].D();
			hvTmpLen1=0.5*(((hvTmpDr*hvTmpDr)+(hvTmpDc*hvTmpDc)).TupleSqrt());
			hvTmpLen2=hvROIWid;
			GenMeasureRectangle2(hvTmpRow, hvTmpCol, hvTmpPhi, hvTmpLen1, 
				hvTmpLen2, hvWidth, hvHeight, "nearest_neighbor", &m_htMsrHandleMeasure);	
			m_bMsrHandle=TRUE;
			if (m_CfgData.bIsComPressCheck)
			{
				m_nComMsrHandle=0;
			}
			else
			{
				m_nComMsrHandle=1;
			}
		}
	MeasurePairs(hoImg, m_htMsrHandleMeasure, m_sAutoExtParam.fMeasureSmooth, m_sAutoExtParam.nGradientValue, "all", 
		"all", &hvRow1Measure, &hvColumn1Measure, &hvAmplitude1Measure, 
		&hvRow2Measure, &hvColumn2Measure, &hvAmplitude2Measure, 
		&hvWidthMeasure, &hvDistanceMeasure);
	int col1=hvColumn1Measure[0].D();
	int col2=hvColumn2Measure[0].D();
	GenRectangle1(hoRegion,0,hvColumn1Measure,hvHeight-1,hvColumn2Measure);	
	}
}
//×Ô¶¯ÌáÈ¡¼ì²âÇøÓò
/**********************************************************************************/
// ·½Ê½0£ºÖ±·½Í¼²éÕÒÌáÈ¡ãÐÖµ²éÕÒ¼ì²âÇøÓò
// ·½Ê½1£º±ßÔµÌáÈ¡²éÕÒ¼ì²âÇøÓò
// ·½Ê½2£º²âÁ¿îÒÌáÈ¡¼ì²âÇøÓò
s_Status CCheck::AutoExtractRegion(const s_AutoExtParam sAutoExtParam,HObject hoImg,HObject &hoRegion)
{
	try
	{
		HObject hoRegion1;
		HTuple htW,htH;
		int nWidthPixel=0;
		HObject hoRegionConcat;
		GenEmptyObj(&hoRegionConcat);
		//WriteImage(hoImg,"bmp",0,"D://hoImg.bmp");
		GetImageSize(hoImg,&htW,&htH);
		if(m_CfgData.bIsComPressCheck)
		{
			nWidthPixel=sAutoExtParam.nProductWidth*10/m_sAlgInitParam.lstImageInfo.begin()->dResolutionH*m_CfgData.dComPressRatio;
			m_nComMark=0;
		}
		else
		{
			nWidthPixel=sAutoExtParam.nProductWidth*10/m_sAlgInitParam.lstImageInfo.begin()->dResolutionH;
			m_nComMark=1;
		}
		if(sAutoExtParam.nMethod==0||sAutoExtParam.nMethod==3) 
		{
			//hoRegion1=hoImg;
			//WriteObject(hoRegion1,"D://hoRegion1.hobj");

			HObject hoRegionThresh,hoConnectedRegions,hoSelectedRegions,hoRegionTrans,hoRegionBorder,hoRegionErosion,hoRegionDilation,hoSortedRegions,hoObjectSelected;
			HObject hoImageReduced,hoImagePart,hoRectangleT,hoRectangleB,hoRegionIntersectionT,hoRegionIntersectionB,hoRegionTransT,hoRegionTransB,hoRegionUnion;
			HTuple htAbsoluteHisto,htRelativeHistol,htMinThresh,htMaxThresh,htNumber, htRow1, htColumn1, htRow2, htColumn2;
			if(sAutoExtParam.nMethod==0)
			{
				if (m_DeviceHandle.TupleLength()>0)
				{
					ActivateComputeDevice(m_DeviceHandle);
					GrayHisto (hoImg, hoImg, &htAbsoluteHisto, &htRelativeHistol);
					DeactivateComputeDevice(m_DeviceHandle);
				}
				else
				{
					GrayHisto (hoImg, hoImg, &htAbsoluteHisto, &htRelativeHistol);
				}
				HistoToThresh (htAbsoluteHisto, m_sAutoExtParam.dSmoothCoef, &htMinThresh, &htMaxThresh);
				Threshold (hoImg, &hoRegionThresh, htMinThresh, htMaxThresh);
				OpeningCircle(hoRegionThresh,&hoRegionThresh,5);
			}
			else if (sAutoExtParam.nMethod==3)
			{
				FastThreshold(hoImg, &hoRegionThresh, m_sAutoExtParam.nDarkThre, m_sAutoExtParam.nLightThre, 20);
				OpeningCircle(hoRegionThresh,&hoRegionThresh,m_sAutoExtParam.fOpenCoef);
			}			
			//WriteObject(hoImg,"D://hoImg.hobj");			
			Connection (hoRegionThresh, &hoConnectedRegions);
			//Ñ¡ÔñÖÐÐÄ¸½½üµÄÇøÓò
			//SelectShape(hoConnectedRegions,&hoSelectedRegions,"column","and",htW/2-1500,htW/2+1500);
			SelectShapeStd (hoConnectedRegions,&hoSelectedRegions, "max_area", 70);
			FillUp (hoSelectedRegions, &hoSelectedRegions);

			ShapeTrans(hoSelectedRegions,&hoRegion,"rectangle1");
			HTuple htRegNum;
			CountObj(hoRegion,&htRegNum);
			int a=0;
			a=htRegNum[0].D();
			if (htRegNum>1)
			{
				ConcatObj(hoRegionConcat,hoRegion,&hoRegionConcat);
				// 			SmallestRectangle1(hoRegion,&htRow1, &htColumn1, &htRow2, &htColumn2);
				// 			HObject hoRegion2;
				// 			ReduceDomain(hoImg,hoRegion,&hoRegion2);
				// 			CropDomain(hoRegion2,&hoRegion2);
				//WriteObject(hoRegionConcat,"D://hoRegionConcat.hobj");
			}
			else
			{
			//WriteObject(hoRegion,"D://hoRegion.hobj");
			}
			m_hValidRegion=hoRegion;
			if(htRegNum==0||htColumn2-htColumn1<nWidthPixel*0.7||htColumn2-htColumn1>nWidthPixel*1.3||htRow2-htRow1<htH*0.7||htRow2-htRow1>htH*1.3)
			{
				std::string strE ;
				strE = "»Ò¶ÈÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
				return sTatus;
			}

		}
		else if(sAutoExtParam.nMethod==1) 
		{
			//WriteImage(hoImg,"bmp",0,"D://hoImg.bmp");
			//ReadImage(&hoImg,"D://Frame3-Width(8333).bmp");
			HTuple htHorProjection, htVertProjection,htFunction,htSmoothedFunction,htDerivativeF,htDerivativeS,hv_ZeroCrossings;
			HTuple hv_Y,hv_Indices1,hv_Indices2,hv_PositionOfSalientLine,hv_Length,htIndicesL,htIndicesR,hv_Wid,htMax,htMin,htAbs,htSub;
			GetImageSize(hoImg,&htW,&htH);
			//WriteTuple(htW,"D://htW.tup");
			HObject hoDomain;
			GetDomain(hoImg,&hoDomain);
			//WriteObject(hoDomain,"D://hoDomain.hobj");
			GrayProjections (hoDomain, hoImg, "simple",& htHorProjection, &htVertProjection);
			//WriteTuple(htVertProjection,"D://htVertProjection.tup");
			CreateFunct1dArray (htVertProjection, &htFunction);
			//WriteTuple(htFunction,"D://htFunction.tup");
			SmoothFunct1dGauss (htFunction, m_sAutoExtParam.dSmoothCoef, &htSmoothedFunction);
			//WriteTuple(htSmoothedFunction,"D://htSmoothedFunction.tup");
			DerivateFunct1d (htSmoothedFunction, "first", &htDerivativeF);
			//WriteTuple(htDerivativeF,"D://htDerivativeF.tup");
			DerivateFunct1d (htSmoothedFunction, "second", &htDerivativeS);
			//WriteTuple(htDerivativeS,"D://htDerivativeS.tup");
			ZeroCrossingsFunct1d(htDerivativeS, &hv_ZeroCrossings);
			//WriteTuple(hv_ZeroCrossings,"D://hv_ZeroCrossings.tup");
			//¶þ½Öµ¹ÊýµÄÁã½»²æµã¼´ÎªÍ¼ÏñºáÏòÌÝ¶ÈµÄ¾Ö²¿×î´óºÍ¾Ö²¿×îÐ¡
			GetYValueFunct1d(htDerivativeF, hv_ZeroCrossings, "constant", &hv_Y);
			//WriteTuple(hv_Y,"D://hv_Y.tup");
			TupleFind((hv_Y-m_sAutoExtParam.dEdgeGradient).TupleSgn(), 1, &hv_Indices1);
			if (0 != (HTuple(hv_Indices1[0])==-1))
			{
				hv_Indices1 = HTuple();
			}
			TupleFind((hv_Y-(-m_sAutoExtParam.dEdgeGradient)).TupleSgn(), -1, &hv_Indices2);
			if (0 != (HTuple(hv_Indices2[0])==-1))
			{
				hv_Indices2 = HTuple();
			}
			//WriteTuple(hv_Indices1,"D://hv_Indices1.tup");
			//WriteTuple(hv_Indices2,"D://hv_Indices2.tup");
			TupleSelect(hv_ZeroCrossings, hv_Indices1.TupleConcat(hv_Indices2), &hv_PositionOfSalientLine);
			//WriteTuple(hv_PositionOfSalientLine,"D://hv_PositionOfSalientLine.tup");
			if (hv_PositionOfSalientLine.TupleLength()<2)
			{
				std::string strE ;
				strE = "±ßÔµÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
				return sTatus;
			}
			TupleSort(hv_PositionOfSalientLine, &hv_PositionOfSalientLine);
			TupleLength(hv_PositionOfSalientLine, &hv_Length);
			hv_Wid = (hv_PositionOfSalientLine.TupleSelectRange(1,hv_Length-1))-(hv_PositionOfSalientLine.TupleSelectRange(0,hv_Length-2));
			if(m_sAutoExtParam.nProductWidth==0)//Î´ÉèÖÃ²úÆ·¿í¶È ÕÒ×î´ó¿í¶ÈµÄ×÷Îª¼ì²âÇøÓò
			{
				TupleMax(hv_Wid,&htMax);
				TupleFind(hv_Wid,htMax,&htIndicesL);
			}
			else //Í¨¹ý±ßÔµ²éÕÒÓëÉèÖÃ¿í¶È×î½Ó½üµÄÇøÓò
			{
				TupleSub(hv_Wid,nWidthPixel,&htSub);
				TupleAbs(htSub,&htAbs);
				TupleMin(htAbs,&htMin);
				TupleFind(htAbs,htMin,&htIndicesL);
			}
			htIndicesR=htIndicesL+1;
			GenRectangle1(&hoRegion,0,hv_PositionOfSalientLine[htIndicesL],htH-1,hv_PositionOfSalientLine[htIndicesR]);
			//  [2/27/2019 zhaoliang] ÇøÓòÌáÈ¡Òì³£
			m_hValidRegion=hoRegion;
			if(hv_PositionOfSalientLine[htIndicesR]-hv_PositionOfSalientLine[htIndicesL]>nWidthPixel*1.3||hv_PositionOfSalientLine[htIndicesR]-hv_PositionOfSalientLine[htIndicesL]<nWidthPixel*0.7)
			{
				std::string strE ;
				strE = "±ßÔµÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
				return sTatus;
			}
		}
		else if (sAutoExtParam.nMethod==2)
		{
			//²âÁ¿¾Ø	
			HTuple  hvRangeWid;
			hvRangeWid=100;
			int nMeasureNum=1;
			HTuple htMRow1,htMRow2,htMCol1,htMCol2;
			MeasureExtractRegion(nMeasureNum,hoImg,hvRangeWid,sAutoExtParam.nGradientValue,sAutoExtParam.nROIWidth,sAutoExtParam.fMeasureSmooth,&hoRegion);
			SmallestRectangle1(hoRegion,&htMRow1,&htMCol1,&htMRow2,&htMCol2);
			if(htMCol2-htMCol1<nWidthPixel*0.7||htMCol2-htMCol1>nWidthPixel*1.3)
			{
				std::string strE ;
				strE = "²âÁ¿îÒ·½Ê½ÌáÈ¡ÇøÓòÊ§°Ü";
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
				return sTatus;
			}
		}

	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "AutoExtractRegion():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return sTatus;
	}
	catch(...)
	{
		std::string strE ;
		strE = "AutoExtractRegion()Òì³£";
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return sTatus;
	}
	return sTatus;
}
//¹Ì¶¨ÇøÓò¼ì²â
s_Status CCheck::GrayCheck(HObject hoImage,s_AlgRegion sAlgRegion,s_CheckResult &sCheckResult)
{
	if(!sAlgRegion.sTagCfgData.bIsCheckWhite&&!sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		return m_sStatus;
	}
	HObject hoThreshReg,hoMeanHigh,hoDynThreshReg,hoClosingReg,hoConnReg,hoTransReg,hoIntersectionReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HTuple htMean,htDev,htNum;
	HTuple htStructFactor;
	GenEmptyObj(&hoThreshReg);
	GenEmptyObj(&hoDarkErrReg);
	GenEmptyObj(&hoLightErrReg);

	Intensity(hoImage,hoImage,&htMean,&htDev);

	BOOL bIsDynBlack,bIsDynWhite;
	bIsDynBlack=bIsDynWhite=FALSE;
	if(sAlgRegion.sTagCfgData.dDynBlack<255&&sAlgRegion.sTagCfgData.dDynBlack>0)
	{
		bIsDynBlack=TRUE;
	}
	if(sAlgRegion.sTagCfgData.dDynWhite<255&&sAlgRegion.sTagCfgData.dDynWhite>0)
	{
		bIsDynWhite=TRUE;
	}
	if(bIsDynWhite||bIsDynBlack)
	{
		MeanImage(hoImage,&hoMeanHigh,31,31);
	}

	if(sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		Threshold(hoImage,&hoThreshReg,0,MAX(htMean[0].D()-sAlgRegion.sTagCfgData.dToleranceBlack*htDev[0].D(),0));

		if(bIsDynBlack)
		{
			LocalThreshold (hoImage, &hoThreshReg, "adapted_std_deviation", "dark", "mask_size", 31);
			//DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,sAlgRegion.sTagCfgData.dDynBlack,"dark");
			Union2(hoThreshReg,hoDynThreshReg,&hoThreshReg);
		}

		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
		//OpeningCircle(hoDynThreshReg,&hoDynThreshReg,1.5);
		if(sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution*sAlgRegion.sTagCfgData.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution);
		}

		Connection(hoClosingReg,&hoConnReg);
		ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
		Union1(hoTransReg,&hoTransReg);
		Connection(hoTransReg,&hoConnReg);
		Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
		if(sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			SelectShape(hoIntersectionReg,&hoDarkErrReg,"area","and",sAlgRegion.sTagCfgData.dMinBlackArea/(m_dResolutionH*m_dResolutionV)*
				sAlgRegion.sTagCfgData.dComPressRatio*sAlgRegion.sTagCfgData.dComPressRatio,99999999);
		}
		else
		{
			SelectShape(hoIntersectionReg,&hoDarkErrReg,"area","and",sAlgRegion.sTagCfgData.dMinBlackArea/(m_dResolutionH*m_dResolutionV),99999999);
		}

		//  [1/12/2020 zhaoliang] Ôö¼ÓÉî¶È·ÖÀà
		CountObj(hoDarkErrReg,&htNum);

		HTuple htSelMean,htSelDev,htImageW,htImageH;
		HObject hoClassifyImage,hoCropReg;
		GenEmptyObj(&hoClassifyImage);
		GenEmptyObj(&hoCropReg);

		float dProb;
		GetImageSize(hoImage,&htImageW,&htImageH);
		int nRealNum=htNum[0].L();
		HObject hoAllErrRegObj;
		GenEmptyObj (&hoAllErrRegObj);
		LITHIUM_ERROR_TYPE enumErrType;
		for(int i=0;i<htNum;i++)
		{
			SelectObj(hoDarkErrReg,&hoDarkSelReg,i+1);
			//¹ýÂË°×°ß¾Ö²¿ãÐÖµµ¼ÖÂµÄÎÛµãÎó±¨
			Intensity(hoDarkSelReg,hoImage,&htSelMean,&htSelDev);

			if(m_CfgData.nClassfiyMethod==0||nRealNum>m_nMaxClassifyNum) //´«Í³·½·¨·ÖÀà
			{
				//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
				RegionFeatures(hoDarkSelReg,"struct_factor",&htStructFactor);
				if(htStructFactor>sAlgRegion.sTagCfgData.dLineLength)
				{
					if(!m_CfgData.bIsUnFold)
					{
						GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_FOLD,hoDarkSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
					}
				}
				else
				{
					GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_BLACK,hoDarkSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
				}
			}
			else
			{
				// [5/20/2019 zhaoliang]Éî¶ÈÑ§Ï°»ñÈ¡·ÖÀà Éî¶ÈÑ§Ï°¶ÔÓÚÈ±ÏÝºÜ¶àµÄÇé¿ö»áÊ±¼äºÜ³¤ ´¦ÀíÕâÖÖÇé¿ö
				if(1)
				{
					//¶Ô·ÖÀàµÄÇøÓò½øÐÐËõ·Åµ½¹Ì¶¨³ß´ç
					HTuple htW,htH,htRow1,htCol1,htRow2,htCol2;
					RegionFeatures(hoDarkSelReg,"width",&htW);
					RegionFeatures(hoDarkSelReg,"height",&htH);
					SmallestRectangle1(hoDarkSelReg,&htRow1,&htCol1,&htRow2,&htCol2);
					int nEnLargeX,nEnLargeY;
					nEnLargeX=nEnLargeY=0;
					if(htW>=m_nZoomWidth&&htH<m_nZoomHeight) 
					{
						nEnLargeY=(m_nZoomHeight-htH[0].D())/2;
						GenRectangle1(&hoCropReg,MAX(htRow1-nEnLargeY,0),htCol1,MIN(htRow2+nEnLargeY,htImageH),htCol2);
					}
					else if(htW<m_nZoomWidth&&htH>=m_nZoomHeight)
					{
						nEnLargeX=(m_nZoomWidth-htW[0].D())/2;
						GenRectangle1(&hoCropReg,htRow1,MAX(htCol1-nEnLargeX,0),htRow2,MIN(htCol2+nEnLargeX,htImageW));
					}
					else if(htW<m_nZoomWidth&&htH<m_nZoomHeight)
					{
						nEnLargeY=(m_nZoomHeight-htH[0].D())/2;
						nEnLargeX=(m_nZoomWidth-htW[0].D())/2;
						GenRectangle1(&hoCropReg,MAX(htRow1-nEnLargeY,0),MAX(htCol1-nEnLargeX,0),
							MIN(htRow2+nEnLargeY,htImageH),MIN(htCol2+nEnLargeX,htImageW));
					}
					else
					{
						ShapeTrans(hoDarkSelReg,&hoCropReg,"rectangle1");
					}
					ReduceDomain(hoImage,hoCropReg,&hoClassifyImage);
					CropDomain(hoClassifyImage,&hoClassifyImage);


					string strClass;
					if(m_CfgData.nClassfiyMethod==1)
					{
						DLClassifyErrType(hoClassifyImage,strClass,dProb);
						ConvertDLToReal(strClass,enumErrType);
					}
					else if (m_CfgData.nClassfiyMethod==2)
					{
						PreProcessData(hoClassifyImage,&m_hoProcessedImg,m_htDLClassifierHandle);

						ApplyDlClassifier(m_hoProcessedImg,m_htDLClassifierHandle,&m_htDLClassifierResultHandle);
						GetDlClassifierResult(m_htDLClassifierResultHandle,"all","predicted_classes", &m_htPredictedClass);
						ConvertDLToReal(m_htPredictedClass.S().Text(),enumErrType);
					}

					if(sAlgRegion.sTagCfgData.bIsUnFold)
					{
						if(enumErrType!=LB_ET_FOLD)
						{
							GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,enumErrType,hoDarkSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
						}
					}
					else
					{
						GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,enumErrType,hoDarkSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
					}
				}
			}
		}
	}

	if(sAlgRegion.sTagCfgData.bIsCheckWhite)
	{
		//¼ì²âÁÁÈ±ÏÝ
		Threshold(hoImage,&hoThreshReg,MIN(htMean[0].D()+sAlgRegion.sTagCfgData.dToleranceWhite*htDev[0].D(),255),255);

		if(bIsDynWhite)
		{
			LocalThreshold (hoImage, &hoThreshReg, "adapted_std_deviation", "dark", "mask_size", 31);
			//DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,sAlgRegion.sTagCfgData.dDynWhite,"light");
			Union2(hoThreshReg,hoDynThreshReg,&hoThreshReg);
		}
		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
		OpeningCircle(hoThreshReg,&hoThreshReg,1.5);
		if(sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution*sAlgRegion.sTagCfgData.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution);
		}

		Connection(hoClosingReg,&hoConnReg);
		ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
		Union1(hoTransReg,&hoTransReg);
		Connection(hoTransReg,&hoConnReg);
		Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
		if(sAlgRegion.sTagCfgData.bIsComPressCheck)
		{
			SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",sAlgRegion.sTagCfgData.dMinWhiteArea/(m_dResolutionH*m_dResolutionV)
				*sAlgRegion.sTagCfgData.dComPressRatio*sAlgRegion.sTagCfgData.dComPressRatio,99999999);
		}
		else
		{
			SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",sAlgRegion.sTagCfgData.dMinWhiteArea/(m_dResolutionH*m_dResolutionV),99999999);
		}

		CountObj(hoLightErrReg,&htNum);
		for(int i=0;i<htNum;i++)
		{
			SelectObj(hoLightErrReg,&hoLightSelReg,i+1);
			//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
			RegionFeatures(hoLightSelReg,"struct_factor",&htStructFactor);
			if(htStructFactor>sAlgRegion.sTagCfgData.dLineLength)
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_FOLD,hoLightSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
			else
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_WHITE,hoLightSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}

		}
	}

	GenEmptyObj(&m_hoErrUnion);
	Union2(hoDarkErrReg,hoLightErrReg,&m_hoErrUnion);

	return m_sStatus;
}
s_Status CCheck::DerivateCheck(HObject hoImage,s_AlgRegion sAlgRegion,s_CheckResult &sCheckResult)
{
	HObject hoMeanLow,hoMeanHigh,hoDerivGauss, hoTransReg,hoIntersectionReg;
	HObject hoDynThreshReg,hoClosingReg,hoConnReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HTuple	htNum,htMean,htDev;

	HObject hoRegionLight,hoRegionDark;
	HTuple htMeanOri,htDevOri,htArea,htRow,htCol;
	Intensity (hoImage, hoImage, &htMeanOri, &htDevOri);
	DerivateGauss (hoImage, &hoDerivGauss, 3, "gradient");
	//ConvertImageType (hoDerivGauss, &hoDerivGauss, "byte");
	//¼ì²éÁÁÈ±ÏÝ
	Intensity (hoDerivGauss, hoDerivGauss, &htMean, &htDev);
	Threshold (hoDerivGauss, &hoRegionLight, htMean+sAlgRegion.sTagCfgData.dToleranceWhite*htDev,255);
	if(sAlgRegion.sTagCfgData.bIsComPressCheck)
	{
		ClosingCircle(hoRegionLight,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution*sAlgRegion.sTagCfgData.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionLight,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution);
	}
	Connection(hoClosingReg,&hoConnReg);
	ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
	Union1(hoTransReg,&hoTransReg);
	Connection(hoTransReg,&hoConnReg);
	Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
	SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",20,99999999);
	FillUp(hoLightErrReg,&hoLightErrReg);
	CountObj(hoLightErrReg,&htNum);
	for(int i=0;i<htNum;i++)
	{
		SelectObj(hoLightErrReg,&hoLightSelReg,i+1);

		Intensity (hoLightSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoLightSelReg,&htArea,&htRow,&htCol);

		if(htMean>htMeanOri+htDevOri)
		{
			if(htArea>=sAlgRegion.sTagCfgData.dMinWhiteArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_WHITE,hoLightSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}
		else
		{
			if(htArea>=sAlgRegion.sTagCfgData.dMinBlackArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_BLACK,hoLightSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}

	}
	m_hoErrUnion=hoLightErrReg;
	return m_sStatus;
}
s_Status CCheck::FFTCheck(HObject hoImage,s_AlgRegion sAlgRegion,s_CheckResult &sCheckResult)
{
	HObject hoMeanLow,hoMeanHigh,hoDerivGauss, hoTransReg,hoIntersectionReg;
	HObject hoDynThreshReg,hoClosingReg,hoConnReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HObject ho_CropImage,ho_ImageFFT,ho_Filter,ho_ImageConvol,ho_ImageFilter,ho_Rectangle1,ho_ImageReduced1,ho_ImageMin,ho_ImageMax;
	HObject hoGaussFilter1,hoGaussFilter2,ho_RegionWhite,ho_RegionBlack,hoRegionError,hoErrReg,hoSelReg;
	HTuple htFilterWid,htFilterHei,htMeanOri, htDevOri,hv_Mean,hv_Deviation,htArea,htRow,htCol;
	HTuple hv_Row1,hv_Col1,hv_Row2,hv_Col2;
	HTuple	htNum,htMean,htDev;
	GenEmptyObj(&ho_RegionWhite);
	GenEmptyObj(&ho_RegionBlack);

	CropDomain(hoImage,&ho_CropImage);
	Intensity (ho_CropImage, ho_CropImage, &htMeanOri, &htDevOri);

	GetImageSize(ho_CropImage,&htFilterWid,&htFilterHei);


	RftGeneric(ho_CropImage, &ho_ImageFFT, "to_freq", "none", "complex", htFilterWid);
	ConvolFft(ho_ImageFFT, sAlgRegion.hoFilter, &ho_ImageConvol);
	RftGeneric(ho_ImageConvol, &ho_ImageFilter, "from_freq", "n", "real", htFilterWid);

	GenRectangle1(&ho_Rectangle1, 1*SIGMA1, 3*SIGMA1,htFilterWid-1*SIGMA1, 
		htFilterWid-3*SIGMA1);

	ReduceDomain(ho_ImageFilter,ho_Rectangle1,&ho_ImageReduced1);
	Intensity(ho_ImageReduced1,ho_ImageReduced1,&hv_Mean,&hv_Deviation);
	//GrayErosionRect(ho_ImageReduced1, &ho_ImageMin, 3, 3);
	//GrayDilationRect(ho_ImageReduced1, &ho_ImageMax, 3, 3);

	if(sAlgRegion.sTagCfgData.bIsCheckWhite)
	{
		Threshold(ho_ImageReduced1, &ho_RegionWhite, -99999, hv_Mean-(sAlgRegion.sTagCfgData.dToleranceWhite*hv_Deviation));
	}
	if(sAlgRegion.sTagCfgData.bIsCheckBlack)
	{
		Threshold(ho_ImageReduced1, &ho_RegionBlack,hv_Mean+(sAlgRegion.sTagCfgData.dToleranceBlack*hv_Deviation),999999);
	}



	Union2(ho_RegionWhite,ho_RegionBlack,&hoRegionError);

	HObject hoMirReg;
	HTuple hv_ImgWidth,hv_ImgHeight;
	if(m_nAppType==1)
	{
		GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
		MirrorRegion(sAlgRegion.sRegionProperty.hRegion,&hoMirReg,"row",hv_ImgHeight);
	}
	else
	{
		hoMirReg=sAlgRegion.sRegionProperty.hRegion;
	}
	//Æ½ÒÆ´íÎóÇøÓòµ½´óÍ¼
	SmallestRectangle1(hoMirReg,&hv_Row1,&hv_Col1,&hv_Row2,&hv_Col2);
	MoveRegion(hoRegionError,&hoRegionError,hv_Row1,hv_Col1);
	if(sAlgRegion.sTagCfgData.bIsComPressCheck)
	{
		ClosingCircle(hoRegionError,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution*sAlgRegion.sTagCfgData.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionError,&hoClosingReg,sAlgRegion.sTagCfgData.dMergeDis/m_dResolution);
	}

	Connection(hoClosingReg,&hoConnReg);
	ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
	Union1(hoTransReg,&hoTransReg);
	Connection(hoTransReg,&hoConnReg);
	Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
	SelectShape(hoIntersectionReg,&hoErrReg,"area","and",20,99999999);
	CountObj(hoErrReg,&htNum);
	for(int i=0;i<htNum;i++)
	{
		SelectObj(hoErrReg,&hoSelReg,i+1);

		Intensity (hoSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoSelReg,&htArea,&htRow,&htCol);

		if(htMean>htMeanOri+htDevOri)
		{
			if(htArea>=sAlgRegion.sTagCfgData.dMinWhiteArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_WHITE,hoSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}
		else
		{
			if(htArea>=sAlgRegion.sTagCfgData.dMinBlackArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(sAlgRegion.sRegionProperty.nROIIndex,LB_ET_BLACK,hoSelReg,sCheckResult,sAlgRegion.sTagCfgData.bIsComPressCheck);
			}
		}

	} 
	m_hoErrUnion=hoErrReg;
	return m_sStatus;
}
//  [5/20/2019 zhaoliang]×ª»»´íÎóÀàÐÍ¸úÉî¶ÈÑ§Ï°½á¹û¶ÔÓ¦
BOOL CCheck::ConvertDLToReal(string strClass,LITHIUM_ERROR_TYPE &enumErrType)
{
	char cClass[256];
	sprintf_s(cClass,"%s",strClass);
	int nDLIndex=atoi(cClass);

	switch (nDLIndex)
	{
	case 0:
		{
			enumErrType=LB_ET_BLACK;
			break;
		}
	case 3:
		{
			enumErrType=LB_ET_FOLD;
			break;
		}
	case 5:
		{
			enumErrType=LB_ET_LINE;
			break;
		}
		/*case 3:
		{
		enumErrType=LB_ET_WHITE;
		break;
		}*/
	default:
		{
			enumErrType=LB_ET_FOREIGN;
			break;
		}
	}
	return FALSE;
}
//×Ô¶¯ÌáÈ¡ÇøÓò¼ì²â
s_Status CCheck::GrayCheck(HObject hoImage,CFGDATA Cfgdata,s_CheckResult &sCheckResult)
{
	if(!m_CfgData.bIsCheckWhite&&!m_CfgData.bIsCheckBlack)
	{
		return m_sStatus;
	}
	HObject hoDomain,hoMeanLow,hoMeanHigh,hoDynThreshReg,hoThreshReg,hoClosingReg,hoConnReg,hoTransReg,hoIntersectionReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HTuple htMean,htDev,htNum;
	string strClass;//Éî¶ÈÑ§Ï°·ÖÀàµÃµ½µÄÀà±ð
	GenEmptyObj(&hoDarkErrReg);
	GenEmptyObj(&hoLightErrReg);

	Intensity(hoImage,hoImage,&htMean,&htDev);
	BOOL bIsDynBlack,bIsDynWhite;
	bIsDynBlack=bIsDynWhite=FALSE;
	if(Cfgdata.dDynBlack<255&&Cfgdata.dDynBlack>0)
	{
		bIsDynBlack=TRUE;
	}
	if(Cfgdata.dDynWhite<255&&Cfgdata.dDynWhite>0)
	{
		bIsDynWhite=TRUE;
	}
	if(bIsDynWhite||bIsDynBlack)
	{
		MeanImage(hoImage,&hoMeanHigh,41,41);
	}

	////½«ÇøÓòºáÏò·Ö¶Î,±ÜÃâ»Ò¶È·Ö²¼²»¾ùÔÈµ¼ÖÂµÄÎó±¨
	//int nRegionNum=7;
	HTuple htCol1,htCol2,htRow1,htRow2,htLength,htStructFactor;
	HObject hoPartitioned,hoRegionB,hoRegionW,hoObjectSelected,hoImageReduced,hoThreshRegB,hoThreshRegW;
	//GenEmptyObj(&hoThreshRegB);
	//GenEmptyObj(&hoThreshRegW);

	//GetDomain(hoImage,&hoDomain);
	//SmallestRectangle1(hoDomain,&htRow1,&htCol1,&htRow2,&htCol2);
	//PartitionRectangle (hoDomain, &hoPartitioned, (htCol2-htCol1)/20, (htRow2-htRow1)/20);
	//Intensity (hoPartitioned, hoImage, &htMean,&htDev);
	////WriteTuple(htMean,"D://htMean.tup");
	//TupleLength (htMean, &htLength);
	//
	//for(int Index = 1;Index<= htLength; Index++)
	//{
	//	SelectObj (hoPartitioned, &hoObjectSelected, Index);
	//	ReduceDomain (hoImage, hoObjectSelected, &hoImageReduced);
	//	Threshold (hoImageReduced, &hoRegionB, 0,MAX(htMean[Index-1].D()-Cfgdata.dToleranceBlack*htDev[0].D(),0));
	//	Threshold (hoImageReduced, &hoRegionW, MIN(htMean[Index-1].D()+Cfgdata.dToleranceWhite*htDev[0].D(),255),255);
	//	OpeningCircle (hoRegionW, &hoRegionW, 2.5);
	//	Union2 (hoThreshRegB, hoRegionB, &hoThreshRegB);
	//	Union2 (hoThreshRegW, hoRegionW, &hoThreshRegW);
	//}
	//WriteObject(hoThreshRegB,"D://hoThreshRegB.hobj");
	//¼ì²â°µÈ±ÏÝ
	//DynThreshold(hoMeanLow,hoMeanHigh,&hoDynThreshReg,itAlgReg->sTagCfgData.dToleranceBlack,"dark");
	//HObject hoLocReg,hoZoomImage;
	//ZoomImageFactor(hoImage,&hoZoomImage,0.25,0.25,"constant");
	if(m_CfgData.bIsCheckBlack)
	{
		//WriteObject(hoImage,"D://hoImage1.hobj");
		Threshold(hoImage,&hoThreshReg,0,MAX(htMean[0].D()-Cfgdata.dToleranceBlack*htDev[0].D(),0));
		//WriteObject(hoThreshReg,"D://hoThreshReg.hobj");
		//hoThreshReg=hoThreshRegB;
		//Union2(hoThreshReg,hoThreshRegB,&hoThreshReg);

		if(bIsDynBlack)
		{
			//LocalThreshold (hoZoomImage, &hoLocReg, "adapted_std_deviation", "dark", "scale", 0.1);
			//ZoomRegion(hoLocReg,&hoLocReg,4,4);
			DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,Cfgdata.dDynBlack,"dark");
			//WriteObject(hoDynThreshReg,"D://hoDynThreshReg.hobj");
			Union2(hoThreshReg,hoDynThreshReg,&hoThreshReg);
			//Union2(hoThreshReg,hoLocReg,&hoThreshReg);
		}

		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
		//OpeningCircle(hoDynThreshReg,&hoDynThreshReg,0.5);
		if(Cfgdata.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution*Cfgdata.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution);
		}

		Connection(hoClosingReg,&hoConnReg);
		ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
		Union1(hoTransReg,&hoTransReg);
		Connection(hoTransReg,&hoConnReg);
		Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
		if(Cfgdata.bIsComPressCheck)
		{
			SelectShape(hoIntersectionReg,&hoDarkErrReg,"area","and",Cfgdata.dMinBlackArea/(m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio,99999999);
		}
		else
		{
			SelectShape(hoIntersectionReg,&hoDarkErrReg,"area","and",Cfgdata.dMinBlackArea/(m_dResolutionH*m_dResolutionV),99999999);
		}

		CountObj(hoDarkErrReg,&htNum);

		HTuple htSelMean,htSelDev,htImageW,htImageH;
		HObject hoClassifyImage,hoCropReg;
		GenEmptyObj(&hoClassifyImage);
		GenEmptyObj(&hoCropReg);

		float dProb;
		GetImageSize(hoImage,&htImageW,&htImageH);
		int nRealNum=htNum[0].L();
		HObject hoAllErrRegObj;
		GenEmptyObj (&hoAllErrRegObj);
		LITHIUM_ERROR_TYPE enumErrType;
		for(int i=0;i<htNum;i++)//
		{
			SelectObj(hoDarkErrReg,&hoDarkSelReg,i+1);
			//¹ýÂË°×°ß¾Ö²¿ãÐÖµµ¼ÖÂµÄÎÛµãÎó±¨
			Intensity(hoDarkSelReg,hoImage,&htSelMean,&htSelDev);
			/*if(htSelMean>htMean-htDev)
			{
			nRealNum--;
			continue;
			}*/
			if(m_CfgData.nClassfiyMethod==0||nRealNum>m_nMaxClassifyNum) //´«Í³·½·¨·ÖÀà
			{
				//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
				RegionFeatures(hoDarkSelReg,"struct_factor",&htStructFactor);
				if(htStructFactor>Cfgdata.dLineLength)
				{
					if(!m_CfgData.bIsUnFold)
					{
						GetErrResult(0,LB_ET_FOLD,hoDarkSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
					}
				}
				else
				{
					GetErrResult(0,LB_ET_BLACK,hoDarkSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
				}
			}
			else
			{
				// [5/20/2019 zhaoliang]Éî¶ÈÑ§Ï°»ñÈ¡·ÖÀà Éî¶ÈÑ§Ï°¶ÔÓÚÈ±ÏÝºÜ¶àµÄÇé¿ö»áÊ±¼äºÜ³¤ ´¦ÀíÕâÖÖÇé¿ö
				if(1)
				{
					//¶Ô·ÖÀàµÄÇøÓò½øÐÐËõ·Åµ½¹Ì¶¨³ß´ç
					HTuple htW,htH,htRow1,htCol1,htRow2,htCol2;
					RegionFeatures(hoDarkSelReg,"width",&htW);
					RegionFeatures(hoDarkSelReg,"height",&htH);
					SmallestRectangle1(hoDarkSelReg,&htRow1,&htCol1,&htRow2,&htCol2);
					int nEnLargeX,nEnLargeY;
					nEnLargeX=nEnLargeY=0;
					if(htW>=m_nZoomWidth&&htH<m_nZoomHeight) 
					{
						nEnLargeY=(m_nZoomHeight-htH[0].D())/2;
						GenRectangle1(&hoCropReg,MAX(htRow1-nEnLargeY,0),htCol1,MIN(htRow2+nEnLargeY,htImageH),htCol2);
					}
					else if(htW<m_nZoomWidth&&htH>=m_nZoomHeight)
					{
						nEnLargeX=(m_nZoomWidth-htW[0].D())/2;
						GenRectangle1(&hoCropReg,htRow1,MAX(htCol1-nEnLargeX,0),htRow2,MIN(htCol2+nEnLargeX,htImageW));
					}
					else if(htW<m_nZoomWidth&&htH<m_nZoomHeight)
					{
						nEnLargeY=(m_nZoomHeight-htH[0].D())/2;
						nEnLargeX=(m_nZoomWidth-htW[0].D())/2;
						GenRectangle1(&hoCropReg,MAX(htRow1-nEnLargeY,0),MAX(htCol1-nEnLargeX,0),
							MIN(htRow2+nEnLargeY,htImageH),MIN(htCol2+nEnLargeX,htImageW));
					}
					else
					{
						ShapeTrans(hoDarkSelReg,&hoCropReg,"rectangle1");
					}
					ReduceDomain(hoImage,hoCropReg,&hoClassifyImage);
					CropDomain(hoClassifyImage,&hoClassifyImage);



					if(m_CfgData.nClassfiyMethod==1)
					{
						DLClassifyErrType(hoClassifyImage,strClass,dProb);
						ConvertDLToReal(strClass,enumErrType);
					}
					else if (m_CfgData.nClassfiyMethod==2)
					{
						PreProcessData(hoClassifyImage,&m_hoProcessedImg,m_htDLClassifierHandle);

						ApplyDlClassifier(m_hoProcessedImg,m_htDLClassifierHandle,&m_htDLClassifierResultHandle);
						GetDlClassifierResult(m_htDLClassifierResultHandle,"all","predicted_classes", &m_htPredictedClass);
						ConvertDLToReal(m_htPredictedClass.S().Text(),enumErrType);
						//ConcatObj(hoAllErrRegObj,hoClassifyImage,&hoAllErrRegObj);
					}

					if(m_CfgData.bIsUnFold)
					{
						if(enumErrType!=LB_ET_FOLD)
						{
							GetErrResult(0,enumErrType,hoDarkSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
						}
					}
					else
					{
						GetErrResult(0,enumErrType,hoDarkSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
					}
				}
			}
		}
	}
	if(m_CfgData.bIsCheckWhite)
	{
		//¼ì²âÁÁÈ±ÏÝ
		//WriteObject(hoImage,"D://hoImage.hobj");
		//GrayOpeningRect(hoImage,&hoImage,17,17);
		Threshold(hoImage,&hoThreshReg,MIN(htMean[0].D()+Cfgdata.dToleranceWhite*htDev[0].D(),255),255);
		//hoThreshReg=hoThreshRegW;
		//Union2(hoThreshReg,hoThreshRegW,&hoThreshReg);
		if(bIsDynWhite)
		{
			//LocalThreshold (hoZoomImage, &hoLocReg, "adapted_std_deviation", "light", "scale", 0.1);
			//ZoomRegion(hoLocReg,&hoLocReg,4,4);
			DynThreshold(hoImage,hoMeanHigh,&hoDynThreshReg,Cfgdata.dDynWhite,"light");
			Union2(hoThreshReg,hoDynThreshReg,&hoThreshReg);
			//Union2(hoThreshReg,hoLocReg,&hoThreshReg);
		}
		//È¥³ý°ë¾¶ºÜÐ¡µÄ¹ÂÁ¢µã
		OpeningCircle(hoThreshReg,&hoThreshReg,5.5);
		if(Cfgdata.bIsComPressCheck)
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution*Cfgdata.dComPressRatio);
		}
		else
		{
			ClosingCircle(hoThreshReg,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution);
		}

		Connection(hoClosingReg,&hoConnReg);
		ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
		Union1(hoTransReg,&hoTransReg);
		Connection(hoTransReg,&hoConnReg);
		Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
		if(Cfgdata.bIsComPressCheck)
		{
			SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",Cfgdata.dMinWhiteArea/(m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio,99999999);
		}
		else
		{
			SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",Cfgdata.dMinWhiteArea/(m_dResolutionH*m_dResolutionV),99999999);
		}
		CountObj(hoLightErrReg,&htNum);
		for(int i=0;i<htNum;i++)
		{
			SelectObj(hoLightErrReg,&hoLightSelReg,i+1);
			//  [5/17/2019 zhaoliang]ÅÐ¶ÏÊÇ·ñÎªÕÛºÛ
			RegionFeatures(hoLightSelReg,"struct_factor",&htStructFactor);
			if(htStructFactor>Cfgdata.dLineLength)
			{
				GetErrResult(0,LB_ET_FOLD,hoLightSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}
			else
			{
				GetErrResult(0,LB_ET_WHITE,hoLightSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}

		}
	}
	GenEmptyObj(&m_hoErrUnion);
	Union2(hoDarkErrReg,hoLightErrReg,&m_hoErrUnion);

	return m_sStatus;
}
s_Status CCheck::DerivateCheck(HObject hoImage,CFGDATA Cfgdata,s_CheckResult &sCheckResult)
{
	HObject hoMeanLow,hoMeanHigh,hoDerivGauss, hoTransReg,hoIntersectionReg;
	HObject hoDynThreshReg,hoClosingReg,hoConnReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HTuple	htNum,htMean,htDev;

	HObject hoRegionLight,hoRegionDark;
	HTuple htMeanOri,htDevOri,htArea,htRow,htCol;
	Intensity (hoImage, hoImage, &htMeanOri, &htDevOri);
	DerivateGauss (hoImage, &hoDerivGauss, 3, "gradient");
	//ConvertImageType (hoDerivGauss, &hoDerivGauss, "byte");
	//¼ì²éÁÁÈ±ÏÝ
	Intensity (hoDerivGauss, hoDerivGauss, &htMean, &htDev);
	Threshold (hoDerivGauss, &hoRegionLight, htMean+Cfgdata.dToleranceWhite*htDev,255);
	if(Cfgdata.bIsComPressCheck)
	{
		ClosingCircle(hoRegionLight,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution*Cfgdata.dComPressRatio);
	}
	else
	{
		ClosingCircle(hoRegionLight,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution);
	}

	Connection(hoClosingReg,&hoConnReg);
	ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
	Union1(hoTransReg,&hoTransReg);
	Connection(hoTransReg,&hoConnReg);
	Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
	SelectShape(hoIntersectionReg,&hoLightErrReg,"area","and",20,99999999);
	FillUp(hoLightErrReg,&hoLightErrReg);
	CountObj(hoLightErrReg,&htNum);
	for(int i=0;i<htNum;i++)
	{
		SelectObj(hoLightErrReg,&hoLightSelReg,i+1);

		Intensity (hoLightSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoLightSelReg,&htArea,&htRow,&htCol);

		if(htMean>htMeanOri+htDevOri)
		{
			if(htArea>=Cfgdata.dMinWhiteArea/(m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio)
			{
				GetErrResult(0,LB_ET_WHITE,hoLightSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}
		}
		else
		{
			if(htArea>=Cfgdata.dMinBlackArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(0,LB_ET_BLACK,hoLightSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}
		}

	}
	m_hoErrUnion=hoLightErrReg;
	return m_sStatus;
}
s_Status CCheck::FFTCheck(HObject hoImage,CFGDATA Cfgdata,s_CheckResult &sCheckResult)
{
	HObject hoMeanLow,hoMeanHigh,hoDerivGauss, hoTransReg,hoIntersectionReg;
	HObject hoDynThreshReg,hoClosingReg,hoConnReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
	HObject ho_CropImage,ho_ImageFFT,ho_Filter,ho_ImageConvol,ho_ImageFilter,ho_Rectangle1,ho_ImageReduced1,ho_ImageMin,ho_ImageMax;
	HObject hoGaussFilter1,hoGaussFilter2,ho_RegionWhite,ho_RegionBlack,hoRegionError,hoErrReg,hoSelReg;
	HTuple htFilterWid,htFilterHei,htMeanOri, htDevOri,hv_Mean,hv_Deviation,htArea,htRow,htCol;
	HTuple hv_Row1,hv_Col1,hv_Row2,hv_Col2;
	HTuple	htNum,htMean,htDev;

	GenEmptyObj(&ho_RegionWhite);
	GenEmptyObj(&ho_RegionBlack);

	CropDomain(hoImage,&ho_CropImage);
	Intensity (ho_CropImage, ho_CropImage, &htMeanOri, &htDevOri);

	GetImageSize(ho_CropImage,&htFilterWid,&htFilterHei);

	GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft",htFilterWid, 
		htFilterHei);
	GenGaussFilter(&hoGaussFilter2, SIGMA2, SIGMA2, 0.0, "none", "rft", htFilterWid, 
		htFilterHei);
	SubImage(hoGaussFilter1, hoGaussFilter2, &ho_Filter, 1, 0);

	RftGeneric(ho_CropImage, &ho_ImageFFT, "to_freq", "none", "complex", htFilterWid);
	ConvolFft(ho_ImageFFT, ho_Filter, &ho_ImageConvol);
	RftGeneric(ho_ImageConvol, &ho_ImageFilter, "from_freq", "n", "real", htFilterWid);

	GenRectangle1(&ho_Rectangle1, 1*SIGMA1, 3*SIGMA1,htFilterWid-1*SIGMA1, 
		htFilterWid-3*SIGMA1);


	ReduceDomain(ho_ImageFilter,ho_Rectangle1,&ho_ImageReduced1);
	Intensity(ho_ImageReduced1,ho_ImageReduced1,&hv_Mean,&hv_Deviation);

	if(Cfgdata.bIsCheckWhite)
	{
		Threshold(ho_ImageReduced1, &ho_RegionWhite, -99999, hv_Mean-(Cfgdata.dToleranceWhite*hv_Deviation));
	}

	if(Cfgdata.bIsCheckBlack)
	{
		Threshold(ho_ImageReduced1, &ho_RegionBlack,hv_Mean+(Cfgdata.dToleranceBlack*hv_Deviation),999999);
	}


	Union2(ho_RegionWhite,ho_RegionBlack,&hoRegionError);

	HObject hoMirReg;
	HTuple hv_ImgWidth,hv_ImgHeight;

	//Æ½ÒÆ´íÎóÇøÓòµ½´óÍ¼
	SmallestRectangle1(m_hoAutoExtReg,&hv_Row1,&hv_Col1,&hv_Row2,&hv_Col2);
	MoveRegion(hoRegionError,&hoRegionError,hv_Row1,hv_Col1);
	if(Cfgdata.bIsComPressCheck)
	{
		ClosingCircle(hoRegionError,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution);
	}
	else
	{
		ClosingCircle(hoRegionError,&hoClosingReg,Cfgdata.dMergeDis/m_dResolution*Cfgdata.dComPressRatio);
	}
	Connection(hoClosingReg,&hoConnReg);
	ShapeTrans(hoConnReg,&hoTransReg,"rectangle1");
	Union1(hoTransReg,&hoTransReg);
	Connection(hoTransReg,&hoConnReg);
	Intersection(hoConnReg,hoClosingReg,&hoIntersectionReg);
	SelectShape(hoIntersectionReg,&hoErrReg,"area","and",20,99999999);
	CountObj(hoErrReg,&htNum);
	for(int i=0;i<htNum;i++)
	{
		SelectObj(hoErrReg,&hoSelReg,i+1);

		Intensity (hoSelReg, hoImage, &htMean, &htDev);
		AreaCenter(hoSelReg,&htArea,&htRow,&htCol);

		if(htMean>htMeanOri+htDevOri)
		{
			if(htArea>=Cfgdata.dMinWhiteArea/(m_dResolutionH*m_dResolutionV)*Cfgdata.dComPressRatio*Cfgdata.dComPressRatio)
			{
				GetErrResult(0,LB_ET_WHITE,hoSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}
		}
		else
		{
			if(htArea>=Cfgdata.dMinBlackArea/(m_dResolutionH*m_dResolutionV))
			{
				GetErrResult(0,LB_ET_BLACK,hoSelReg,sCheckResult,Cfgdata.bIsComPressCheck);
			}
		}

	} 
	m_hoErrUnion=hoErrReg;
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
	HObject Hobj=HObject();
	int hgt=image.rows;
	int wid=image.cols;
	int i;
	//	CV_8UC3
	if(image.type() == CV_8UC3)
	{
		vector<Mat> imgchannel;
		split(image,imgchannel);
		Mat imgB=imgchannel[0];
		Mat imgG=imgchannel[1];
		Mat imgR=imgchannel[2];
		uchar* dataR=new uchar[hgt*wid];
		uchar* dataG=new uchar[hgt*wid];
		uchar* dataB=new uchar[hgt*wid];
		for(i=0;i<hgt;i++)
		{
			memcpy(dataR+wid*i,imgR.data+imgR.step*i,wid);
			memcpy(dataG+wid*i,imgG.data+imgG.step*i,wid);
			memcpy(dataB+wid*i,imgB.data+imgB.step*i,wid);
		}
		GenImage3(&Hobj,"byte",wid,hgt,(Hlong)dataR,(Hlong)dataG,(Hlong)dataB);
		delete []dataR;
		delete []dataG;
		delete []dataB;
		dataR=NULL;
		dataG=NULL;
		dataB=NULL;
	}
	//	CV_8UCU1
	else if(image.type() == CV_8UC1)
	{
		uchar* data=new uchar[hgt*wid];
		for(i=0;i<hgt;i++)
			memcpy(data+wid*i,image.data+image.step*i,wid);
		GenImage1(&Hobj,"byte",wid,hgt,(Hlong)data);
		delete[] data;
		data=NULL;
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
		CString str=m_strTaskPath;
		CString strTime;
		HTuple hTimeStart1, hTimeCount1;
		CountSeconds(&hTimeStart1);

		m_dCurImageCol=0;
		m_nFrameIndex++;

		vector<s_CamCheckResult> vecsCamCheckResult;

		list<s_HalconImageInfo>::iterator itsHalconImage;
		list<s_StationImageInfo>::iterator itsStatImage;
		list<s_AlgImageInfo>::const_iterator itAlgImageInfo;
		list<s_OverLapRange>::iterator itOverLap;
		itsHalconImage=lstHalconImage.begin();
		itsStatImage=m_sAlgInitParam.lstImageInfo.begin();
		itAlgImageInfo=sAlgCheckInputParam.lstsAlgImageInfo.begin();
		for(;itsHalconImage!=lstHalconImage.end();itsHalconImage++,itsStatImage++,itAlgImageInfo++)
		{
			m_dResolutionH=itsStatImage->dResolutionH;
			m_dResolutionV=itsStatImage->dResolutionV;
			m_dResolution=sqrt(m_dResolutionH*m_dResolutionV);

			//ÅÐ¶ÏÍ¼ÏñÊý¾ÝÊÇ·ñ·ûºÏÒªÇó
			if (itAlgImageInfo->nBits==24)
			{
				if (itAlgImageInfo->pImageR==NULL
					||itAlgImageInfo->pImageG==NULL
					||itAlgImageInfo->pImageB==NULL)
				{
					m_sStatus.nErrorType = 1;
					sprintf_s(m_sStatus.chErrorContext,"%s","Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",m_sStatus.chErrorContext);
					return m_sStatus;
				}
			}
			else if (itAlgImageInfo->nBits==8)
			{

				if (itAlgImageInfo->pImageData==NULL)
				{
					m_sStatus.nErrorType = 1;
					sprintf_s(m_sStatus.chErrorContext,"%s","Í¼ÏñÊäÈëÊý¾ÝÎª¿Õ");
					m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",m_sStatus.chErrorContext);
					return m_sStatus;
				}
			}
			else
			{
				m_sStatus.nErrorType = 1;
				sprintf_s(m_sStatus.chErrorContext,"%s","Í¼ÏñÊäÈëÊý¾ÝÎ»Êý²»¶Ô");
				m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",m_sStatus.chErrorContext);
				return m_sStatus;
			}
			break;
		}

		//ÈÚºÏ´óÍ¼Í¼Ïñ
		if(lstHalconImage.size()>0)
		{
			//  [11/1/2017 zhaoliang]ÔÚ´óÍ¼ÉÏ¼ì²â
			HObject hoMeanLow,hoMeanHigh,hoDerivGauss, hoTransReg,hoIntersectionReg;
			HObject hoReduceImage,hoExtRegion,hoDynThreshReg,hoClosingReg,hoConnReg,hoDarkErrReg,hoDarkSelReg,hoLightErrReg,hoLightSelReg;
			HTuple	htW,htH,htNum,htMean,htDev;

			CountSeconds(&hTimeStart1);
			//halconº¯ÊýµÄÈÚºÏ·½·¨ºÍÖ¸Õë·½Ê½µÄÈÚºÏ·½·¨
			//MergeWorkStationImageHal(lstHalconImage,m_sAlgInitParam,&m_hWorkStationImage);
			MergeWorkStationImagePointer(sAlgCheckInputParam.lstsAlgImageInfo,m_sAlgInitParam,&m_hWorkStationImage);
			//±£´æÈÚºÏºóµÄ´óÍ¼Ïñ
// 			CString bigimagepath;
// 			bigimagepath.Format("E://3//%d.bmp", hTimeStart1[0].D());
// 			WriteImage(m_hWorkStationImage,"bmp",0,HTuple(bigimagepath));

			CountSeconds(&hTimeCount1);
			hTimeCount1-=hTimeStart1;	
			GetImageSize(m_hWorkStationImage,&htW,&htH);

			HObject hoZoomImage;
			GenEmptyObj(&hoZoomImage);
			if(AlGDEBUG)
			{
				strTime.Format("MergeWorkStationImage¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
				m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
			}

			GenEmptyObj(&hoExtRegion);
			if(m_sAutoExtParam.bIsAutoExt)
			{
				s_CheckResult    sCheckResult;

				CountSeconds(&hTimeStart1);

				if(m_CfgData.bIsComPressCheck)
				{
					ZoomImageFactor(m_hWorkStationImage,&hoZoomImage,m_CfgData.dComPressRatio,m_CfgData.dComPressRatio,"nearest_neighbor");

				}
				else
				{
					hoZoomImage=m_hWorkStationImage;
				}

				//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
				HObject hoCropReg,hoWriteimg;
				sTatus=AutoExtractRegion(m_sAutoExtParam,hoZoomImage,hoExtRegion);
// 				ReduceDomain(hoZoomImage,hoExtRegion,&hoCropReg);
// 				CropDomain(hoCropReg,&hoCropReg);
// 				CString bigimagepath,bigimagepath1;
// 				bigimagepath.Format("E://3//%d.bmp", hTimeStart1[0].D());
// 				bigimagepath1.Format("E://4//%d.bmp", hTimeStart1[0].D()); 				
// 
// 				WriteImage(hoZoomImage,"bmp",0,HTuple(bigimagepath));
// 				WriteImage(hoCropReg,"bmp",0,HTuple(bigimagepath1));

				CountSeconds(&hTimeCount1);
				hTimeCount1-=hTimeStart1;
				if(AlGDEBUG)
				{
					strTime.Format("AutoExtractRegion¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
					m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
				}

				if(sTatus.nErrorType!=0)
				{
					m_rcCheckReg.top=0;
					m_rcCheckReg.bottom=0;
					m_rcCheckReg.left=0;
					m_rcCheckReg.right=0;

					//  [2/28/2019 zhaoliang]µ÷ÊÔÓÃ ±£´æ´íÎóÍ¼Ïñ
					if(0)
					{
						CString str;
						int nWidthPixel;
						if(m_CfgData.bIsComPressCheck)
						{
							nWidthPixel=m_sAutoExtParam.nProductWidth/m_sAlgInitParam.lstImageInfo.begin()->dResolutionH*10*m_CfgData.dComPressRatio;
						}
						else
						{
							nWidthPixel=m_sAutoExtParam.nProductWidth/m_sAlgInitParam.lstImageInfo.begin()->dResolutionH*10;
						}

						list<s_HalconImageInfo>::iterator itsHalconImageInfo;
						itsHalconImageInfo=lstHalconImage.begin();
						for(;itsHalconImageInfo!=lstHalconImage.end();itsHalconImageInfo++)
						{
							str.Format("D://Frame%d-Width(%d)-%d.bmp",m_nFrameIndex,nWidthPixel,itsHalconImageInfo->nImageInCameraID);
							WriteImage(itsHalconImageInfo->ho_Image,"bmp",0,HTuple(str));
						}
						str.Format("D://Frame%d-Width(%d).bmp",m_nFrameIndex,nWidthPixel);
						WriteImage(hoZoomImage,"bmp",0,HTuple(str));
						str.Format("D://Frame%d-Width(%d)-Ext.hobj",m_nFrameIndex,nWidthPixel);
						WriteObject(hoExtRegion,HTuple(str));

					}
					HTuple htRegNum;
					HObject hoTmp;
					CountObj(hoExtRegion,&htRegNum);
					if(htRegNum==0)
					{

						ErosionRectangle1(m_hWorkStationImage,&hoTmp,m_sAutoExtParam.nErosionX,1);
						GetErrResult(0,LB_ET_FOREIGN,hoTmp,sCheckResult);
						//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
						sCheckResult.lstErrorInfo.sort(Comp);

						// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
						if (sAlgCheckOutputResult->sCheckResult.nErrorCount==0)
						{
							sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
							sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
						}
						return m_sStatus;
					}
					else
					{

						if(m_CfgData.bIsComPressCheck)
						{
							ZoomRegion(hoExtRegion,&hoTmp,1/m_CfgData.dComPressRatio,1/m_CfgData.dComPressRatio);
							//WriteObject(hoTmp,"D://hoTmp.hobj");
							GetErrResult(0,LB_ET_FOREIGN,hoTmp,sCheckResult);
						}
						else
						{
							GetErrResult(0,LB_ET_FOREIGN,hoExtRegion,sCheckResult);
						}
					}
				}
				else
				{
					//  [2/14/2019 zhaoliang]»ñÈ¡¼ì²âÇøÓòµÄ×ø±ê
					HTuple htRow1,htRow2,htCol1,htCol2;
					SmallestRectangle1(hoExtRegion,&htRow1,&htCol1,&htRow2,&htCol2);
					if(m_CfgData.bIsComPressCheck)
					{
						m_rcCheckReg.left=htCol1[0].L()/m_CfgData.dComPressRatio;
						m_rcCheckReg.right=htCol2[0].L()/m_CfgData.dComPressRatio;
						m_rcCheckReg.top=htRow1[0].L()/m_CfgData.dComPressRatio;
						m_rcCheckReg.bottom=htRow2[0].L()/m_CfgData.dComPressRatio;
					}
					else
					{
						m_rcCheckReg.top=htRow1[0].L();
						m_rcCheckReg.bottom=htRow2[0].L();
						m_rcCheckReg.left=htCol1[0].L();
						m_rcCheckReg.right=htCol2[0].L();
					}
				}
				//¼ì²âÇøÓòÄÚËõ·¶Î§
				if(m_CfgData.bIsComPressCheck)
				{
					ErosionRectangle1(hoExtRegion,&m_hoAutoExtReg,int(m_sAutoExtParam.nErosionX*m_CfgData.dComPressRatio)/2*2+1,1);
				}
				else
				{
					ErosionRectangle1(hoExtRegion,&m_hoAutoExtReg,m_sAutoExtParam.nErosionX,1);
				}

				ReduceDomain(hoZoomImage,m_hoAutoExtReg,&hoReduceImage);
				GenEmptyObj(&m_hoErrUnion);


				if(m_CfgData.nCheckMode==0)
				{
					CountSeconds(&hTimeStart1);
					if (m_DeviceHandle.TupleLength()>0)
					{
						ActivateComputeDevice(m_DeviceHandle);
						MeanImage(hoReduceImage,&hoMeanLow,3,3);
						DeactivateComputeDevice(m_DeviceHandle);
					}
					else
					{
						MeanImage(hoReduceImage,&hoMeanLow,3,3);
					}
					GrayCheck(hoReduceImage,m_CfgData,sCheckResult);
					CountSeconds(&hTimeCount1);
					hTimeCount1-=hTimeStart1;

					if(AlGDEBUG)
					{
						strTime.Format("GrayCheck¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
					}

				}
				else if(m_CfgData.nCheckMode==1)
				{
					DerivateCheck(hoReduceImage,m_CfgData,sCheckResult);
				}
				else if(m_CfgData.nCheckMode==2)
				{
					FFTCheck(hoReduceImage,m_CfgData,sCheckResult);
				}


				if(m_CfgData.bIsCheckSilk)
				{
					CountSeconds(&hTimeStart1);
					//  [11/23/2017 zhaoliang] ¼ì²éË¿×´È±ÏÝ
					HObject hoLine,hoSelectedXLD,hoObjectSeL,hoLineErr;
					HTuple hvLineNum,hvRow,hv_Col,hvRow1,hv_Col1,hvRow2,hv_Col2;
					HObject HoDomain,HoCropImage,hoErosion,hoAmp,hoRegionHysteresis,hoConnectedRegions,hoSelectedRegions;
					//  [8/6/2020 zhaoliang]
					GetDomain(hoReduceImage,&HoDomain);
					CropDomain(hoReduceImage,&HoCropImage);
					SmallestRectangle1(HoDomain,&hvRow1,&hv_Col1,&hvRow2,&hv_Col2);
					double dZoomX,dZoomY;
					if(m_CfgData.bIsComPressCheck)
					{
						dZoomX=dZoomY=0.25/m_CfgData.dComPressRatio;
					}
					else
					{
						dZoomX=dZoomY=0.25;
					}
					//if(m_CfgData.nCheckMode!=0)
					{
						if (m_DeviceHandle.TupleLength()>0)
						{
							ActivateComputeDevice(m_DeviceHandle);
							//MeanImage(hoReduceImage,&hoMeanLow,3,3);
							
							ZoomImageFactor(HoCropImage,&hoMeanLow,0.25,0.25,"constant");
							DeactivateComputeDevice(m_DeviceHandle);
						}
						else
						{
							//MeanImage(hoReduceImage,&hoMeanLow,3,3);
							ZoomImageFactor(HoCropImage,&hoMeanLow,0.25,0.25,"constant");
						}
					}

					if (m_DeviceHandle.TupleLength()>0)
					{
						ActivateComputeDevice(m_DeviceHandle);
						SobelAmp (hoMeanLow, &hoAmp, "sum_abs", 11);
						DeactivateComputeDevice(m_DeviceHandle);
					}
					else
					{
						SobelAmp (hoMeanLow, &hoAmp, "sum_abs", 11);
					}
					HysteresisThreshold (hoAmp, &hoRegionHysteresis, MIN(m_CfgData.nLineThreshLow,m_CfgData.nLineThreshHigh), m_CfgData.nLineThreshHigh, 10);
					ClosingCircle (hoRegionHysteresis, &hoRegionHysteresis, 1.5);
					DilationRectangle1(m_hoErrUnion,&m_hoErrUnion,3,3);
					Difference(hoRegionHysteresis,m_hoErrUnion,&hoRegionHysteresis);
					//ÆÁ±ÎÁ½¸öÏà»úÆ´½ÓÖÐ¼ä²¿·ÖµÄÇøÓò
					HObject hoNoCheckRegion;
					GenRectangle1(&hoNoCheckRegion,0,htW/2-50,htH-1,htW/2+50);
					Difference(hoRegionHysteresis,hoNoCheckRegion,&hoRegionHysteresis);
					GetDomain(hoReduceImage,&HoDomain);
					ErosionRectangle1(HoDomain,&hoErosion,11,11);
					Intersection(hoRegionHysteresis,hoErosion,&hoRegionHysteresis);
					Connection (hoRegionHysteresis, &hoConnectedRegions);
					if(m_CfgData.bIsComPressCheck)
					{
						SelectShape (hoConnectedRegions, &hoSelectedRegions, "ra", "and", m_CfgData.dLineLength/m_dResolution*m_CfgData.dComPressRatio, 99999);
					}
					else
					{
						SelectShape (hoConnectedRegions, &hoSelectedRegions, "ra", "and", m_CfgData.dLineLength/m_dResolution, 99999);
					}
					CountObj(hoSelectedRegions,&hvLineNum);
					for(int i=0;i<hvLineNum;i++)
					{
						SelectObj(hoSelectedRegions,&hoObjectSeL,i+1);
						ZoomRegion(hoObjectSeL,&hoObjectSeL,4,4);
						MoveRegion(hoObjectSeL,&hoObjectSeL,hvRow1,hv_Col1);
						GetErrResult(0,LB_ET_LINE,hoObjectSeL,sCheckResult,m_CfgData.bIsComPressCheck);
					}

					CountSeconds(&hTimeCount1);
					hTimeCount1-=hTimeStart1;	
					if(AlGDEBUG)
					{
						strTime.Format("·¢Ë¿¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
						m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
					}
				}

				//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
				sCheckResult.lstErrorInfo.sort(Comp);

				//·µ»Ø²ÄÁÏµÄÏñËØ¿í¶È
				HTuple hvRow1,hvCol1,hvRow2,hvCol2;
				SmallestRectangle1(hoExtRegion,&hvRow1,&hvCol1,&hvRow2,&hvCol2);
				sCheckResult.dWidth=hvCol2[0].D()-hvCol1[0].D();

				if(sCheckResult.lstErrorInfo.size()>m_CfgData.nMaxErrNum)
				{
					sCheckResult.lstErrorInfo.resize(m_CfgData.nMaxErrNum);
					sCheckResult.nErrorCount=m_CfgData.nMaxErrNum;
				}

				// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
				if (sAlgCheckOutputResult->sCheckResult.nErrorCount==0)
				{
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
				}
				else
				{
					list<s_sErrorInfo>::iterator it1 = sAlgCheckOutputResult->sCheckResult.lstErrorInfo.begin();
					++it1;
					sAlgCheckOutputResult->sCheckResult.lstErrorInfo.splice(it1,sCheckResult.lstErrorInfo);
					sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sAlgCheckOutputResult->sCheckResult.lstErrorInfo.size();
				}
			}
			else
			{
				//  [11/1/2017 zhaoliang]°´ÇøÓò½øÐÐ¼ì²â
				std::list<s_AlgRegion>::iterator itAlgReg;
				itAlgReg=m_lstAlgRegion.begin();
				for(;itAlgReg!=m_lstAlgRegion.end();itAlgReg++)
				{
					s_CheckResult    sCheckResult;

					HObject hoMirReg;
					HTuple hv_ImgWidth,hv_ImgHeight;
					GetImageSize(m_hWorkStationImage, &hv_ImgWidth, &hv_ImgHeight);
					/*if(m_nAppType==1)
					{
					MirrorRegion(itAlgReg->sRegionProperty.hRegion,&hoMirReg,"row",hv_ImgHeight);
					}
					else*/
					{
						hoMirReg=itAlgReg->sRegionProperty.hRegion;
					}

					HTuple htRow1,htRow2,htCol1,htCol2;
					SmallestRectangle1(hoMirReg,&htRow1,&htCol1,&htRow2,&htCol2);
					m_rcCheckReg.top=htRow1[0].L();
					m_rcCheckReg.bottom=htRow2[0].L();
					m_rcCheckReg.left=htCol1[0].L();
					m_rcCheckReg.right=htCol2[0].L();

					//WriteObject(m_hWorkStationImage,"D://m_hWorkStationImage.hobj");
					//WriteObject(hoMirReg,"D://hoMirReg.hobj");

					ReduceDomain(m_hWorkStationImage,hoMirReg,&hoReduceImage);

					if(itAlgReg->sTagCfgData.bIsComPressCheck)
					{
						ZoomImageFactor(hoReduceImage,&hoReduceImage,m_CfgData.dComPressRatio,m_CfgData.dComPressRatio,"nearest_neighbor");

					}

					HObject hoErrUnion;
					//»Ò¶È¼ì²âÈ±ÏÝ
					if(itAlgReg->sTagCfgData.nCheckMode==0)
					{
						if (m_DeviceHandle.TupleLength()>0)
						{
							ActivateComputeDevice(m_DeviceHandle);
							MeanImage(hoReduceImage,&hoMeanLow,3,3);
							DeactivateComputeDevice(m_DeviceHandle);
						}
						else
						{
							MeanImage(hoReduceImage,&hoMeanLow,3,3);
						}
						GrayCheck(hoMeanLow,*itAlgReg,sCheckResult);

					}
					else if(itAlgReg->sTagCfgData.nCheckMode==1)//±ßÔµ¼ì²â
					{
						DerivateCheck(hoReduceImage,*itAlgReg,sCheckResult);

					}
					else if(itAlgReg->sTagCfgData.nCheckMode==2) //ÆµÓò¼ì²â
					{
						FFTCheck(hoReduceImage,*itAlgReg,sCheckResult);
					};

					if(itAlgReg->sTagCfgData.bIsCheckSilk)
					{
						//  [11/23/2017 zhaoliang] ¼ì²éË¿×´È±ÏÝ
						//¼ì²âÍ··¢Ë¿È±ÏÝ
						HObject hoLine,hoSelectedXLD,hoObjectSeL,hoLineErr;
						HTuple hvLineNum,hvRow,hv_Col;
						HObject HoDomain,hoErosion,hoAmp,hoRegionHysteresis,hoConnectedRegions,hoSelectedRegions;
						if(itAlgReg->sTagCfgData.nCheckMode!=0)
						{
							if (m_DeviceHandle.TupleLength()>0)
							{
								ActivateComputeDevice(m_DeviceHandle);
								MeanImage(hoReduceImage,&hoMeanLow,3,3);
								DeactivateComputeDevice(m_DeviceHandle);
							}
							else
							{
								MeanImage(hoReduceImage,&hoMeanLow,3,3);
							}

						}

						if (m_DeviceHandle.TupleLength()>0)
						{
							ActivateComputeDevice(m_DeviceHandle);
							SobelAmp (hoMeanLow, &hoAmp, "sum_abs", 3);
							DeactivateComputeDevice(m_DeviceHandle);
						}
						else
						{
							SobelAmp (hoMeanLow, &hoAmp, "sum_abs", 3);
						}
						HysteresisThreshold (hoAmp, &hoRegionHysteresis, itAlgReg->sTagCfgData.nLineThreshLow, itAlgReg->sTagCfgData.nLineThreshHigh, 10);
						ClosingCircle (hoRegionHysteresis, &hoRegionHysteresis, 1.5);
						//ÆÁ±Î±¨³öµÄºÚµãµãÎ»ÖÃ
						DilationRectangle1(m_hoErrUnion,&m_hoErrUnion,3,3);
						Difference(hoRegionHysteresis,m_hoErrUnion,&hoRegionHysteresis);
						//ÆÁ±ÎÁ½¸öÏà»úÆ´½ÓÖÐ¼ä²¿·ÖµÄÇøÓò
						HObject hoNoCheckRegion;
						if(itAlgReg->sTagCfgData.bIsComPressCheck)
						{
							GenRectangle1(&hoNoCheckRegion,0,(htW/2-50)*itAlgReg->sTagCfgData.dComPressRatio,(htH-1)*itAlgReg->sTagCfgData.dComPressRatio,
								(htW/2+50)*itAlgReg->sTagCfgData.dComPressRatio);
						}
						else
						{
							GenRectangle1(&hoNoCheckRegion,0,htW/2-50,htH-1,htW/2+50);
						}

						Difference(hoRegionHysteresis,hoNoCheckRegion,&hoRegionHysteresis);
						GetDomain(hoReduceImage,&HoDomain);
						ErosionRectangle1(HoDomain,&hoErosion,11,11);
						Intersection(hoRegionHysteresis,hoErosion,&hoRegionHysteresis);
						Connection (hoRegionHysteresis, &hoConnectedRegions);
						if(itAlgReg->sTagCfgData.bIsComPressCheck)
						{
							SelectShape (hoConnectedRegions, &hoSelectedRegions, "ra", "and", itAlgReg->sTagCfgData.dLineLength/m_dResolution*itAlgReg->sTagCfgData.dComPressRatio, 99999);
						}
						else
						{
							SelectShape (hoConnectedRegions, &hoSelectedRegions, "ra", "and", itAlgReg->sTagCfgData.dLineLength/m_dResolution, 99999);
						}
						CountObj(hoSelectedRegions,&hvLineNum);
						for(int i=0;i<hvLineNum;i++)
						{
							SelectObj(hoSelectedRegions,&hoObjectSeL,i+1);
							GetErrResult(itAlgReg->sRegionProperty.nROIIndex,LB_ET_LINE,hoObjectSeL,sCheckResult,itAlgReg->sTagCfgData.bIsComPressCheck);
						}
					}


					//  [6/8/2017 zhaoliang] ¶Ô¼ì²â½á¹û½øÐÐÅÅÐò °´ÕÕ±¨´íÀàÐÍ
					sCheckResult.lstErrorInfo.sort(Comp);

					if(sCheckResult.lstErrorInfo.size()>itAlgReg->sTagCfgData.nMaxErrNum)
					{
						sCheckResult.lstErrorInfo.resize(itAlgReg->sTagCfgData.nMaxErrNum);
						sCheckResult.nErrorCount=itAlgReg->sTagCfgData.nMaxErrNum;
					}

					// ÈÚºÏÃ¿¸öÇøÓòµÄ¼ì²â½á¹û	
					if (sAlgCheckOutputResult->sCheckResult.nErrorCount==0)
					{
						sAlgCheckOutputResult->sCheckResult.lstErrorInfo = sCheckResult.lstErrorInfo;
						sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sCheckResult.lstErrorInfo.size();
					}
					else
					{
						list<s_sErrorInfo>::iterator it1 = sAlgCheckOutputResult->sCheckResult.lstErrorInfo.begin();
						++it1;
						sAlgCheckOutputResult->sCheckResult.lstErrorInfo.splice(it1,sCheckResult.lstErrorInfo);
						sAlgCheckOutputResult->sCheckResult.nErrorCount = (UINT)sAlgCheckOutputResult->sCheckResult.lstErrorInfo.size();
					}
				}
			}

			//¶Ô¼ì²â½á¹û½øÐÐÖØÐÂÅÅÐò
			sAlgCheckOutputResult->sCheckResult.lstErrorInfo.sort(Comp);

			if(lstHalconImage.size()>1)
			{
				//´«³ö¼ì²â½á¹û´óÍ¼
				HTuple htChannelNum;
				CountChannels(m_hWorkStationImage,&htChannelNum);

				if(htChannelNum==1)
				{
					sAlgCheckOutputResult->sAlgImageInfo.nFlag=0;
					sAlgCheckOutputResult->sAlgImageInfo.nBits=8;

					HTuple type;
					HTuple himgPointer;
					HTuple himgw,himgh;

					GetImagePointer1(m_hWorkStationImage,&himgPointer,&type,
						&himgw,&himgh);

					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx=himgw[0].L();
					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy=himgh[0].L();

					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData,(BYTE*)himgPointer[0].L(),
						sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
				}
				else if(htChannelNum==3)
				{
					sAlgCheckOutputResult->sAlgImageInfo.nFlag=1;
					sAlgCheckOutputResult->sAlgImageInfo.nBits=24;

					HTuple type;
					HTuple himgPointerR,himgPointerG,himgPointerB;
					HTuple himgw,himgh;
					GetImagePointer3(m_hWorkStationImage,&himgPointerR,&himgPointerG,&himgPointerG,&type,
						&himgw,&himgh);

					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx=himgw[0].L();
					sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy=himgh[0].L();

					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData,(BYTE*)himgPointerR[0].L(),
						sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData+sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
						(BYTE*)himgPointerG[0].L(),
						sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
					memcpy(sAlgCheckOutputResult->sAlgImageInfo.pImageData+2*sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy,
						(BYTE*)himgPointerB[0].L(),
						sizeof(BYTE)*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cx*sAlgCheckOutputResult->sAlgImageInfo.sizeImage.cy);
				}
			}
		}

		//  [9/4/2017 zhaoliang]¶Ô¼ì²â½á¹û½øÐÐÈÚºÏ ºÏ²¢¹«¹²µÄÈ±ÏÝ²¿·Ö
		//MergeErrorResult(vecsCamCheckResult,sAlgCheckOutputResult->sCheckResult);

		if(sAlgCheckOutputResult->sCheckResult.nErrorCount==0)
		{
			s_sErrorInfo sErrorInfo;
			sErrorInfo.nErrIDInSplit=1;
			sErrorInfo.bytErrorType=0;
			sErrorInfo.nResvered[0]=m_rcCheckReg.left;
			sErrorInfo.nResvered[1]=m_rcCheckReg.right;
			sprintf_s(sErrorInfo.cErrorDescription,"Õý³£");
			sAlgCheckOutputResult->sCheckResult.lstErrorInfo.push_back(sErrorInfo);
		}
		CountSeconds(&hTimeCount1);
		hTimeCount1-=hTimeStart1;
		/*if(AlGDEBUG)
		{
		strTime.Format("¼ì²âÊ±¼äÎª%.2fms", hTimeCount1[0].D()*1000);
		m_FileOperate.WriteAlgOperateLog(m_strLogPath, "²Ù×÷ÈÕÖ¾", "²Ù×÷ÈÕÖ¾", strTime);
		}*/

	}
	catch(HException& e)
	{
		m_sStatus.nErrorType = 1;
		std::string strE = e.ErrorMessage();
		strE = "Check():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;

		itsHalconImageInfo=lstHalconImage.begin();
		for(;itsHalconImageInfo!=lstHalconImage.end();itsHalconImageInfo++)
		{
			CString str;
			str.Format("D://%d.bmp",itsHalconImageInfo->nImageInCameraID);
			WriteObject(itsHalconImageInfo->ho_Image,HTuple(str));
		}
		return m_sStatus;
	}
	catch(...)
	{
		m_sStatus.nErrorType = 2;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà","Check()Òì³£");
		return m_sStatus;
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
			GenImage1Extern(&hImageR, "byte",WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy,(Hlong)sAlgImageInfo.pImageR, NULL);
			GenImage1Extern(&hImageG, "byte",WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy,(Hlong)sAlgImageInfo.pImageG, NULL);
			GenImage1Extern(&hImageB, "byte",WIDTHBYTES(sAlgImageInfo.sizeImage.cx * 8),
				sAlgImageInfo.sizeImage.cy,(Hlong)sAlgImageInfo.pImageB, NULL);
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
BOOL CCheck::MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)
{
	try
	{
		BYTE * pImageBufferTemp = NULL;
		int imgH= 0;
		long imgW= 0;
		int imgWTemp = 0;
		int imgWTemp2 = 0;
		int nChannels=0;

		BYTE* pByte =m_pImageBuffer;//Æ´½ÓÍ¼ÏñÄÚ´æ

		list<s_StationImageInfo>::iterator itStationImageInfo;
		itStationImageInfo= sAlgInitParam.lstImageInfo.begin();

		list<s_AlgImageInfo>::iterator itsAlgImageInfo;

		list<s_OverLapRange>::iterator itsOverLapRange;

		imgH = itStationImageInfo->nHeight;
		nChannels=itStationImageInfo->nChannels;

		for (int i=0;i<imgH;i++)
		{
			itsOverLapRange = sAlgInitParam.lstOverLapRange.begin();

			for(itsAlgImageInfo=lstsAlgImageInfo.begin();itsAlgImageInfo!=lstsAlgImageInfo.end();itsAlgImageInfo++)
			{			
				imgWTemp=itsAlgImageInfo->sizeImage.cx;
				pImageBufferTemp =itsAlgImageInfo->pImageData;
				if(pImageBufferTemp==NULL)
				{
					continue;
				}
				imgWTemp2 = imgWTemp;
				//GenImage1Extern(hoMergeImage, "byte", itsAlgImageInfo->sizeImage.cx,itsAlgImageInfo->sizeImage.cy,(Hlong)itsAlgImageInfo->pImageData, NULL);
				//WriteImage(*hoMergeImage,"bmp",0,"D://adminmerage1.bmp");
				if(itsAlgImageInfo->nImageInCamID > 0)
				{			
					int nOverlap=itsOverLapRange->dOverLapRange/itStationImageInfo->dResolutionH;	
					nOverlap = nOverlap/4*4;
					pImageBufferTemp+=nOverlap;
					imgWTemp2-=nOverlap;
					itsOverLapRange++;
				}		
				memcpy(pByte,pImageBufferTemp+i*imgWTemp,imgWTemp2);
				pByte+=imgWTemp2;	
				if(i==0)
				{
					imgW += imgWTemp2;
				}
			}
		}	
		GenImage1Extern(hoMergeImage, "byte", imgW,imgH,(Hlong)m_pImageBuffer, NULL);
		//HObject img;
		//CopyObj(hoMergeImage,img,1,1);
		//WriteObject(*hoMergeImage,"D://hom.hobj");
		//WriteImage(*hoMergeImage,"bmp",0,"D://adminmerage1.bmp");
		if(m_nAppType==4)
		{
			MirrorImage(*hoMergeImage,hoMergeImage,"row");
		}
	}
	catch(...)
	{
		return TRUE;
	}
	
	
	return FALSE;
}
s_Status CCheck::MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)
{
	//¸ù¾ÝÖØµþ·¶Î§¼òµ¥Æ´Í¼
	HObject ho_ConCatImg;
	GenEmptyObj(&ho_ConCatImg);
	GenEmptyObj(hoMergeImage);

	HTuple hv_offsetCol=0;
	HTuple hv_offsetColConcat;

	HTuple hv_OverLap=0;
	HTuple hv_OverLapConcat;

	HTuple hv_MergeImageWidth,hv_MergeImageHeight;

	if(lstHalconImageInfo.size()>0)
	{
		list<s_HalconImageInfo>::iterator itsHalconImageInfo;
		itsHalconImageInfo=lstHalconImageInfo.begin();

		list<s_OverLapRange>::iterator itsOverLapRange;

		list<s_StationImageInfo>::iterator itStationImageInfo;
		itStationImageInfo=sAlgInitParam.lstImageInfo.begin();

		for(;itsHalconImageInfo!=lstHalconImageInfo.end();itsHalconImageInfo++,itStationImageInfo++)
		{

			//Æ´½ÓËùÓÐµÄÍ¼Ïñ
			if(itsHalconImageInfo->nImageChannels==1)
			{
				ConcatObj(ho_ConCatImg,itsHalconImageInfo->ho_Image,&ho_ConCatImg);
			}
			else if(itsHalconImageInfo->nImageChannels==3)
			{
				HObject ho_ColorImage;
				Compose3(itsHalconImageInfo->ho_ImageR,itsHalconImageInfo->ho_ImageG,itsHalconImageInfo->ho_ImageB,
					&ho_ColorImage);
				ConcatObj(ho_ConCatImg,ho_ColorImage,&ho_ConCatImg);
			}

			if(itsHalconImageInfo->nImageInCameraID>0)
			{
				//Æ´½ÓÍ¼ÏñµÄÆ«ÒÆ×ø±ê
				for(itsOverLapRange=sAlgInitParam.lstOverLapRange.begin();itsOverLapRange!=sAlgInitParam.lstOverLapRange.end();itsOverLapRange++)
				{
					if(itsOverLapRange->nCameraID[0]==itsHalconImageInfo->nImageInCameraID||
						itsOverLapRange->nCameraID[1]==itsHalconImageInfo->nImageInCameraID)
					{
						hv_OverLap=itsOverLapRange->dOverLapRange/itStationImageInfo->dResolutionH;
						hv_offsetCol=hv_offsetCol+(int)itStationImageInfo->nWidth-hv_OverLap;

						break;
					}
				}
			}
			else
			{
				hv_MergeImageHeight=(int)itStationImageInfo->nHeight;
				hv_MergeImageWidth=(int)itStationImageInfo->nWidth;
			}
			TupleConcat(hv_OverLapConcat,hv_OverLap,&hv_OverLapConcat);
			TupleConcat(hv_offsetColConcat,hv_offsetCol,&hv_offsetColConcat);
		}

		hv_MergeImageWidth+=hv_offsetCol;
		int nImageNum;
		nImageNum=lstHalconImageInfo.size();
		TileImagesOffset(ho_ConCatImg, hoMergeImage, 
			HTuple(nImageNum, 0), hv_offsetColConcat,
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			HTuple(nImageNum, -1), HTuple(nImageNum, -1),
			((int)hv_MergeImageWidth[0].D()+3)/4*4, hv_MergeImageHeight);
		if(m_nAppType==4)
		{
			MirrorImage(*hoMergeImage,hoMergeImage,"row");
		}
	}

	return sTatus;
}
BOOL  CCheck::MergeErrorResult(vector<s_CamCheckResult> vecsCamCheckResult,s_CheckResult &sCheckResult)
{
	double dOverLapL,dOverLapR;
	for(int i=0;i<vecsCamCheckResult.size()-1;i+=2)
	{
		//ÕÒµ½Ïà»ú¼äµÄÖØµþÈ±ÏÝ 
		if(vecsCamCheckResult[i].nCamID==0) //»ñµÃÏà»ú0£¬1ÖØµþÇøÓòµÄ×ø±ê
		{
			dOverLapL=vecsCamCheckResult[i].nImageWidth-vecsCamCheckResult[i].dRangeH/vecsCamCheckResult[i].dResolutionH;
			dOverLapR=vecsCamCheckResult[i].nImageWidth;
		}
		else
		{
			dOverLapL+=vecsCamCheckResult[i].nImageWidth-vecsCamCheckResult[i].dRangeH/vecsCamCheckResult[i].dResolutionH;
			dOverLapR=dOverLapL+vecsCamCheckResult[i].dRangeH/vecsCamCheckResult[i].dResolutionH;
		}
		HObject ho_MergeReg,ho_OverLapReg,ho_SelReg;
		GenEmptyObj(&ho_MergeReg);
		HTuple  hv_Num,hv_ClassifyTuple;
		BOOL bIsMerge=FALSE;
		list<s_sErrorInfo>::iterator itSErrorInfo;
		for(int k=i;k<MIN(i+2,vecsCamCheckResult.size());k++)
		{
			itSErrorInfo=vecsCamCheckResult[k].sCheckResult.lstErrorInfo.begin();
			for(;itSErrorInfo!=vecsCamCheckResult[k].sCheckResult.lstErrorInfo.end();itSErrorInfo++)
			{
				if(itSErrorInfo->RectErrorReg.left>=dOverLapL&&itSErrorInfo->RectErrorReg.right<=dOverLapR)
				{
					GenRectangle1(&ho_OverLapReg,itSErrorInfo->RectErrorReg.top,itSErrorInfo->RectErrorReg.left,
						itSErrorInfo->RectErrorReg.bottom,itSErrorInfo->RectErrorReg.right);
					Union2(ho_MergeReg,ho_OverLapReg,&ho_MergeReg);
					bIsMerge=TRUE;
				}
				else
				{
					sCheckResult.nErrorCount++;
					sCheckResult.lstErrorInfo.push_back(*itSErrorInfo);
				}
			}
		}

		if(bIsMerge)
		{
			Connection(ho_MergeReg,&ho_MergeReg);
			CountObj(ho_MergeReg,&hv_Num);
			for(int j=0;j<hv_Num[0].L();j++)
			{
				SelectObj(ho_MergeReg,&ho_SelReg,j+1);
				hv_ClassifyTuple=HTuple();
				m_htZoomX=1;
				m_htZoomY=1;
				m_dCurImageCol=0;
				//*È±ÏÝ·ÖÀà 1-»®ºÛ 2-Â©½ðÊô 3-ÁÁ°ß 4-ºÚ°ßho_SelReg 5-ÆøÅÝ
				ClassifyErrType(m_hWorkStationImage, ho_MergeReg, ho_MergeReg, &ho_SelReg, 
					&hv_ClassifyTuple,m_CfgData.nCheckMode);
				GetErrResult(0,hv_ClassifyTuple[j].I(), ho_SelReg,sCheckResult);
				sCheckResult.nErrorCount++;
			}
		}
	}
	return TRUE;
}
void CCheck::PreProcessData(HObject ho_Image,HObject *ho_ImagePreprocessed,HTuple hv_DLClassifierHandle)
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
void CCheck::Preprocess_dl_Classifier_images (HObject ho_Images, HObject *ho_ImagesPreprocessed, 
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
		HTuple end_val10 = (hv_GenParamName.TupleLength())-1;
		HTuple step_val10 = 1;
		for (hv_GenParamIndex=0; hv_GenParamIndex.Continue(end_val10, step_val10); hv_GenParamIndex += step_val10)
		{
			if (0 != (HTuple(hv_GenParamName[hv_GenParamIndex])==HTuple("contrast_normalization")))
			{
				hv_ContrastNormalization = HTuple(hv_GenParamValue[hv_GenParamIndex]);
			}
			else if (0 != (HTuple(hv_GenParamName[hv_GenParamIndex])==HTuple("domain_handling")))
			{
				hv_DomainHandling = HTuple(hv_GenParamValue[hv_GenParamIndex]);
			}
			else
			{
				throw HException(("Unknown generic parameter: '"+HTuple(hv_GenParamName[hv_GenParamIndex]))+"'");
			}
		}
	}
	GetDlClassifierParam(hv_DLClassifierHandle, "image_width", &hv_ImageWidth);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_height", &hv_ImageHeight);

	GetDlClassifierParam(hv_DLClassifierHandle, "image_range_min", &hv_ImageRangeMin);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_range_max", &hv_ImageRangeMax);
	GetDlClassifierParam(hv_DLClassifierHandle, "image_num_channels", &hv_ImageNumChannels);


	if (0 != (hv_DomainHandling==HTuple("full_domain")))
	{
		FullDomain(ho_Images, &ho_Images);
	}
	else if (0 != (hv_DomainHandling==HTuple("crop_domain")))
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
	if (0 != (HTuple((hv_EqualWidth.TupleMin())==0).TupleOr((hv_EqualHeight.TupleMin())==0)))
	{
		ZoomImageSize(ho_Images, &ho_Images, hv_ImageWidth, hv_ImageHeight, "constant");
	}
	if (0 != (hv_ContrastNormalization==HTuple("true")))
	{
		ScaleImageMax(ho_Images, &ho_Images);
	}
	else if (0 != (hv_ContrastNormalization!=HTuple("false")))
	{
		throw HException("Unsupported parameter value for 'contrast_normalization'");
	}
	GetImageType(ho_Images, &hv_Type);
	TupleRegexpTest(hv_Type, "byte|real", &hv_NumMatches);
	CountObj(ho_Images, &hv_NumImages);
	if (0 != (hv_NumMatches!=hv_NumImages))
	{
		throw HException("Please provide only images of type 'byte' or 'real'.");
	}
	hv_EqualByte = hv_Type.TupleEqualElem("byte");
	if (0 != ((hv_EqualByte.TupleMax())==1))
	{
		if (0 != ((hv_EqualByte.TupleMin())==0))
		{
			throw HException("Passing mixed type images is not supported.");
		}
		ConvertImageType(ho_Images, &ho_Images, "real");
		hv_RescaleRange = (hv_ImageRangeMax-hv_ImageRangeMin)/255.0;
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
		for (hv_ImageIndex=1; hv_ImageIndex.Continue(end_val85, step_val85); hv_ImageIndex += step_val85)
		{
			SelectObj(ho_Images, &ho_ObjectSelected, hv_ImageIndex);
			CountChannels(ho_ObjectSelected, &hv_NumChannels);
			if (0 != (hv_NumChannels!=hv_ImageNumChannels))
			{
				//
				if (0 != (HTuple(hv_NumChannels==1).TupleAnd(hv_ImageNumChannels==3)))
				{			
					Compose3(ho_ObjectSelected, ho_ObjectSelected, ho_ObjectSelected, &ho_ThreeChannelImage
						);
					ReplaceObj(ho_Images, ho_ThreeChannelImage, &ho_Images, hv_ImageIndex);
				}
				else if (0 != (HTuple(hv_NumChannels==3).TupleAnd(hv_ImageNumChannels==1)))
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
BOOL CCheck::DLClassifyErrType(HObject &Hobj,string &strClass,float &dProb)
{
	try
	{
		CString str ;
		HTuple htT1,htT2;
		CountSeconds(&htT1);
		cv::Mat img = HObject2Mat(Hobj);//HImageToIplImage

		CountSeconds(&htT2);
		double dTime=htT2[0].D()-htT1[0].D();
		str.Format("time:%fms",dTime*1000);
		typedef std::vector<Prediction>(*UseNet)(cv::Mat& img, int N);
		UseNet UseNet_;
		if (m_hCaffeDll1 == NULL)
		{
			return TRUE;
		}

		UseNet_ = (UseNet)GetProcAddress(m_hCaffeDll1, MAKEINTRESOURCE(2));

		vector<Prediction> result = UseNet_(img, 4);


		strClass=result[0].first;
		dProb=result[0].second;
		return TRUE;
	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "ClassifyErrType():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return FALSE;
	}
	catch(...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà","ClassifyErrType()Òì³£");
		return FALSE;
	}
}
BOOL CCheck::ClassifyErrType(HObject ho_Image, HObject ho_WhiteErrReg, HObject ho_BlackErrReg, HObject *ho_ClassifyErrReg, 
							 HTuple *hv_ClassifyTuple,int nCheckMode)
{
	try
	{
		return TRUE;
	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "ClassifyErrType():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return FALSE;
	}
	catch(...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà","ClassifyErrType()Òì³£");
		return FALSE;
	}
}
void CCheck::set_error_description(int nErrorType, char* cErrorDescription)
{
	switch (nErrorType)
	{
	case LB_ET_BLACK:
		{
			sprintf(cErrorDescription, "ºÚµã");
			break;
		}
	case LB_ET_WHITE:
		{
			sprintf(cErrorDescription, "°×µã");
			break;
		}
	case LB_ET_FOLD:
		{
			sprintf(cErrorDescription, "ñÞÖå");
			break;
		}
	case LB_ET_HOLE:
		{
			sprintf(cErrorDescription, "ÆÆ¶´");
			break;
		}
	case LB_ET_LINE:
		{
			sprintf(cErrorDescription, "Ë¿Îï");
			break;
		}
	case LB_ET_FOREIGN:
		{
			sprintf(cErrorDescription, "ÒìÎï");
			break;
		}
	default:
		{
			sprintf(cErrorDescription, "ÆäËü");
			break;
		}
	}
}
BOOL CCheck::GetErrResult(int nRegID,int nErrType, HObject ho_ErrReg, s_CheckResult &sCheckResult,BOOL bIsZoomCheck)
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
		set_error_description(nErrType, sErrInfo.cErrorDescription);

		CString strErrorDescription;
		strErrorDescription.Format("%s",sErrInfo.cErrorDescription);

		if(bIsZoomCheck)
		{
			ZoomRegion(ho_ErrReg,&ho_ErrReg,1/m_CfgData.dComPressRatio,1/m_CfgData.dComPressRatio);
		}

		//´«³ö²¼Æ¥µÄ×óÓÒÎ»ÖÃ
		sErrInfo.nResvered[0]=m_rcCheckReg.left;
		sErrInfo.nResvered[1]=m_rcCheckReg.right;
		//´«³öµ±Ç°È±ÏÝµÄ±ê×¼Öµ ×öÍ³¼Æ·ÖÎöÓÃ
		sErrInfo.nResvered[2]=m_CfgData.dMinErrBlackArea*10;

		//  [6/29/2017 zhaoliang] ²ð·Öµ½Ã¿¸ö·ÖÇÐÇøÓò
		HObject ho_InterSection,hoSelObj;
		HTuple  htNum,htArea,htRow,htCol,hv_Ra,hv_Rb,hv_Phi,htIndexSplit;

		CountObj(ho_ErrReg,&htNum);
		for(int i=0;i<htNum[0].L();i++)
		{
			SelectObj(ho_ErrReg,&hoSelObj,i+1);
			AreaCenter(hoSelObj,&htArea,&htRow,&htCol);

			if(htArea==0)
			{
				continue;
			}

			SmallestRectangle1(hoSelObj, &lRow1, &lCol1, &lRow2, &lCol2);
			SetRect(&sErrInfo.RectErrorReg, lCol1[0].D(), lRow1, lCol2[0].D(), lRow2);

			//´íÎóµÄ³¤ÖáºÍ¶ÌÖá³¤
			EllipticAxis(hoSelObj,&hv_Ra,&hv_Rb,&hv_Phi);
			//SmallestRectangle2(hoSelObj,&lRow1, &lCol1,&hv_Phi,&hv_Ra,&hv_Rb);

			sErrInfo.nErrIDInSplit=1;

			double dRes=sqrt(m_dResolutionH*m_dResolutionV);
			sErrInfo.dRa=2*hv_Ra[0].D()*dRes;
			sErrInfo.dRb=2*hv_Rb[0].D()*dRes;
			//´íÎóÃæ»ý
			/*if(nErrType==LB_ET_LINE)
			{
			sErrInfo.dArea = sErrInfo.dRa;
			}
			else*/
			{
				TupleSum(htArea, &hSum);
				sErrInfo.dArea = hSum[0].D()*m_dResolutionH*m_dResolutionV;

				if(nErrType==LB_ET_BLACK)
				{
					if(sErrInfo.dArea<m_CfgData.dMinErrBlackArea)
					{
						continue;
					}
				}
				else if(nErrType==LB_ET_LINE)
				{
					if(sErrInfo.dArea<m_CfgData.dMinErrLineArea)
					{
						continue;
					}
				}
				else if(nErrType==LB_ET_FOLD)
				{
					if(sErrInfo.dArea<m_CfgData.dMinErrFoldArea)
					{
						continue;
					}
				}
			}

			if(sErrInfo.dArea>0)
			{
				sCheckResult.lstErrorInfo.push_back(sErrInfo);
				sCheckResult.nErrorCount++;
			}
		}
		return TRUE;
	}
	catch(HException& e)
	{
		std::string strE = e.ErrorMessage();
		strE = "GetErrResult():"+strE;
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà",strE.c_str());
		return FALSE;
	}
	catch(...)
	{
		m_FileOperate.WriteAlgExceptionLog(m_strLogPath, "Òì³£ÈÕÖ¾", "¼ì²âÀà","GetErrResult()Òì³£");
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
s_Status CCheck::Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,
					   s_MiddleResult *sMiddleResult,s_AlgCheckOutputParam *sAlgCheckOutputResult)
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
	if(lstRegion.size()==0)
	{
		m_bIsAutoExt=TRUE;
	}
	else
	{
		m_bIsAutoExt=FALSE;
	}
	std::list<s_RegionProperty>::iterator itReg;
	m_lstRegion=&lstRegion;
	itReg=m_lstRegion->begin();
	//¸üÐÂÇøÓò¼ì²â²ÎÊý

	s_AlgRegion sAlgRegion;
	m_lstAlgRegion.clear();

	itReg=m_lstRegion->begin();
	for(;itReg!=m_lstRegion->end();itReg++)
	{
		sAlgRegion.sRegionProperty=*itReg;
		CopyRegParam(sAlgRegion);

		//Éú³É¶ÔÓ¦ÇøÓòµÄÆµÓòÂË²¨Æ÷
		if(sAlgRegion.sTagCfgData.nCheckMode==2)
		{
			HObject hoGaussFilter1,hoGaussFilter2;
			HTuple htRow1,htCol1,htRow2,htCol2,htFilterWid,htFilterHei;
			SmallestRectangle1(sAlgRegion.sRegionProperty.hRegion,&htRow1,&htCol1,&htRow2,&htCol2);
			htFilterWid=htCol2-htCol1+1;
			htFilterHei=htRow2-htRow1+1;

			CString strFftData;

			strFftData.Format("%s\\FftData.dat",m_strTaskPath);
			if(m_FileOperate.IsFileExist(strFftData))
			{
				ReadFftOptimizationData(HTuple(strFftData));
			}

			GenGaussFilter(&hoGaussFilter1, SIGMA1, SIGMA1, 0.0, "none", "rft",htFilterWid, 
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
	m_strTaskName   = strTaskName;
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

	HTuple htRow1,htCol1,htRow2,htCol2,htFilterWid,htFilterHei;
	SmallestRectangle1(sRegion.hRegion,&htRow1,&htCol1,&htRow2,&htCol2);
	htFilterWid=(htCol2-htCol1+1);
	htFilterHei=(htRow2-htRow1+1);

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
								 s_RegionProperty& sNewRegion,const s_RegionProperty& sSrcRegion)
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
	char strSrc[DH_MAX_PATH] = {0};
	char strDst[DH_MAX_PATH] = {0};
	ZeroMemory(strSrc, MAX_PATH);
	ZeroMemory(strDst, MAX_PATH);
	ZeroMemory(&fs,sizeof(SHFILEOPSTRUCT));   

	strTmp.Format("%s\\%s\\AlgTask\\%s\\%d",m_sAlgInitParam.cAlgModePath,m_strTaskName,m_strAlgName,nSrcRegionID);
	memcpy(strSrc, strTmp, strTmp.GetLength());
	strTmp.Empty();
	strTmp.Format("%s\\%s\\AlgTask\\%s\\%d",m_sAlgInitParam.cAlgModePath,m_strTaskName,m_strAlgName,nDstRegionID);		
	memcpy(strDst, strTmp, strTmp.GetLength());

	fs.hwnd   =   NULL;   
	fs.wFunc  =   FO_COPY;   
	fs.fFlags =   FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_MULTIDESTFILES ; //FOF_ALLOWUNDO  
	fs.lpszProgressTitle = "copyfile";   
	fs.pFrom  =  strSrc;
	fs.pTo    =  strDst;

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
	if (lstRegion.size()<=0)
	{
		return m_sStatus;
	}
	for (itRegion=lstRegion.begin();itRegion!=lstRegion.end();itRegion++)
	{
		//É¾³ýÇøÓòÊ±£¬½«É¾³ý¶ÔÓ¦µÄÇøÓòÐÅÏ¢ÎÄ¼þ¼Ð 
		SHFILEOPSTRUCT   fs;   
		char strDelete[DH_MAX_PATH]={0};
		CString strTmp;
		ZeroMemory(&fs,sizeof(SHFILEOPSTRUCT));   
		fs.hwnd   = NULL;   
		fs.wFunc  = FO_DELETE;   
		fs.pTo    = NULL;   
		fs.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI;//FOF_ALLOWUNDO
		fs.lpszProgressTitle = "delefile";   
		strTmp.Format("%s\\%s\\AlgTask\\%s\\%d",m_sAlgInitParam.cAlgModePath,m_strTaskName,m_strAlgName,itRegion->nROIIndex);
		int nLength=strTmp.GetLength();
		strcpy(strDelete,strTmp);
		fs.pFrom  =  strDelete;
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
	sInnerAlgType.nInnerTypeID  = LB_AT_ALL;
	sInnerAlgType.bPopUpDlg     = FALSE;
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
