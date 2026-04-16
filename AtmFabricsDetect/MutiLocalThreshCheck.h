#pragma once
#include "HalconCpp.h"
#include <Afxmt.h>
#include <vector>
using namespace HalconCpp;
using namespace std;

typedef struct s_LocalDefectParam
{
	HObject hoImage;
	HObject hoMergeLine;
	HTuple hvDynThre;
	HObject hoOut;
	BOOL bCheck;
	BOOL bReturn;
	BOOL bCreat;
	CCriticalSection gProcessLock;
	s_LocalDefectParam()
	{
		Reset();
	}
	s_LocalDefectParam(const s_LocalDefectParam& DP)
	{
		*this = DP;
	}
	void Reset()
	{
		GenEmptyObj(&hoImage);
		GenEmptyObj(&hoMergeLine);
		GenEmptyObj(&hoOut);
		hvDynThre = HTuple();
		bCheck = FALSE;
		gProcessLock.Unlock();
		bReturn = FALSE;
		bCreat = FALSE;
	}
	s_LocalDefectParam& operator=(const s_LocalDefectParam& DP)
	{
		hoImage = DP.hoImage;
		hoMergeLine = DP.hoMergeLine;
		hoOut = DP.hoOut;
		hvDynThre = DP.hvDynThre;
		bCheck = DP.bCheck;
		bReturn = DP.bReturn;
		bCreat = DP.bCreat;
		return(*this);
	}
}s_LocalDefectParam;

class CMutiLocalThreshCheck
{
public:
	CMutiLocalThreshCheck(void);
	~CMutiLocalThreshCheck(void);
	s_LocalDefectParam m_sLocalDefectParam1, m_sLocalDefectParam2, m_sLocalDefectParam3, m_sLocalDefectParam4;
	CWinThread* m_pthread1;
	CWinThread* m_pthread2;
	CWinThread* m_pthread3;
	CWinThread* m_pthread4;
	void  CMutiLocalThreshCheck::CheckLocalDefect();
	BOOL  CMutiLocalThreshCheck::LoclCheck(s_LocalDefectParam* sLocalDefectParam); 
	HObject CMutiLocalThreshCheck::GetOutRegion();
	BOOL CMutiLocalThreshCheck::bCHeckEnd();
	BOOL m_bCheckLight;
	int m_nDeviation;
	HObject* pImage;
	void CMutiLocalThreshCheck::Free();
	HObject ImageSrc;
	HObject hoCheckRegion;
	//  [6/27/2023 zhaoliang]����ƴ��������
	HObject hoMergeLine;
	double dDynThre;
	void  CMutiLocalThreshCheck::Start();
	//int nZoomFactor;
};

class CMutiLocalThreshCheckAll
{
public:
	CMutiLocalThreshCheckAll(void);
	~CMutiLocalThreshCheckAll(void);
	CMutiLocalThreshCheck* pMutiLocalThreshCheck[8];
	HObject* m_phoImage[8];
	HObject m_ZoomImage[8];
	void CMutiLocalThreshCheckAll::CheckStart(vector<HObject> vc_Image, vector<int> vc_OverLap, int nMergeRegionDev,BOOL bLeftOverLap, int nLeft, int nRight, double dDynThre, BOOL bCheckLight, int nZoomFactor);
	HObject CMutiLocalThreshCheckAll::CheckEnd();
	void Free();
	int m_nZoomFactor;
};

