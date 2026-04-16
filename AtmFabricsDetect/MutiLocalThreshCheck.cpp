#include "stdafx.h"
#include "MutiLocalThreshCheck.h"


CMutiLocalThreshCheck::CMutiLocalThreshCheck(void)
{
	m_pthread1 = nullptr;
	m_pthread2 = nullptr;
	m_pthread3 = nullptr;
	m_pthread4 = nullptr;
	pImage = nullptr;
}


CMutiLocalThreshCheck::~CMutiLocalThreshCheck(void)
{
}

void CMutiLocalThreshCheck::Free()
{
	m_sLocalDefectParam1.gProcessLock.Lock();
	m_sLocalDefectParam1.bReturn = TRUE;
	m_sLocalDefectParam1.gProcessLock.Unlock();
	m_sLocalDefectParam2.gProcessLock.Lock();
	m_sLocalDefectParam2.bReturn = TRUE;
	m_sLocalDefectParam2.gProcessLock.Unlock();
	m_sLocalDefectParam3.gProcessLock.Lock();
	m_sLocalDefectParam3.bReturn = TRUE;
	m_sLocalDefectParam3.gProcessLock.Unlock();
	m_sLocalDefectParam4.gProcessLock.Lock();
	m_sLocalDefectParam4.bReturn = TRUE;
	m_sLocalDefectParam4.gProcessLock.Unlock();
	if (pImage != nullptr)
	{
		delete pImage;
		pImage = nullptr;
	}
	Sleep(20);
}

UINT  MutiTypeLocal(LPVOID lpParam)
{
	CMutiLocalThreshCheck* pCheck = (CMutiLocalThreshCheck*)lpParam;
	s_LocalDefectParam* sLocalDefectParam;
	if (pCheck->m_sLocalDefectParam1.bCreat == FALSE)
	{
		sLocalDefectParam = &(pCheck->m_sLocalDefectParam1);
		sLocalDefectParam->bCreat = TRUE;
	}
	else if (pCheck->m_sLocalDefectParam2.bCreat == FALSE)
	{
		sLocalDefectParam = &(pCheck->m_sLocalDefectParam2);
		sLocalDefectParam->bCreat = TRUE;
	}
	else if (pCheck->m_sLocalDefectParam3.bCreat == FALSE)
	{
		sLocalDefectParam = &(pCheck->m_sLocalDefectParam3);
		sLocalDefectParam->bCreat = TRUE;
	}
	else if (pCheck->m_sLocalDefectParam4.bCreat == FALSE)
	{
		sLocalDefectParam = &(pCheck->m_sLocalDefectParam4);
		sLocalDefectParam->bCreat = TRUE;
	}
	pCheck->LoclCheck(sLocalDefectParam);
	return 0;
}

BOOL CheckLocalThreshold(HObject hoImage, HObject hoMergeLine, BOOL bLight, double dTolerance, HObject& hoOutPut)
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
		//���ɴ˴���halcon���ڲ�bug������ͼ��������ȱ��
		//GetDomain(hoImagePart, &hoRegionMove);
		try
		{
			LocalThreshold(hoImagePart, &hoTemp, "adapted_std_deviation", HTuple(cstr.GetBuffer()),
				HTuple("mask_size").Append("scale"), HTuple(31).Append(dTolerance));
			Intersection(hoTemp, hoRegionMove, &hoTemp);
			 //  [6/27/2023 zhaoliang]����ƴ��������
			//MoveRegion(hoMergeLine, &hoMergeLine, 0, -hvLeft);
			//Difference(hoTemp, hoMergeLine, &hoTemp);
		}
		catch (HException& e)//  [10/22/2023 zhaoliang]�ڶ��߳��б��� ����halcon�쳣����
		{
			GenEmptyObj(&hoImagePart);
			GenEmptyObj(&hoTemp);
			GenEmptyObj(&hoRegionMove);
			continue;
		}
		catch (...)
		{
			GenEmptyObj(&hoImagePart);
			GenEmptyObj(&hoTemp);
			GenEmptyObj(&hoRegionMove);
			continue;
		}
		HTuple hvCount1;
		CountObj(hoTemp, &hvCount1);
		if (hvCount1 > 0)
		{
			MoveRegion(hoTemp, &hoTemp, hvTop, hvLeft);
			ConcatObj(hoOutPut, hoTemp, &hoOutPut);
			//Union2(hoTemp, hoOutPut, &hoOutPut);
		}
	}
	Union1(hoOutPut, &hoOutPut);
	return TRUE;
}

BOOL  CMutiLocalThreshCheck::LoclCheck(s_LocalDefectParam* sLocalDefectParam)
{
	BOOL bReturn = FALSE;
	while (!bReturn)
	{
		Sleep(1);
		BOOL bCheck;
		sLocalDefectParam->gProcessLock.Lock();
		bCheck = sLocalDefectParam->bCheck;
		bReturn = sLocalDefectParam->bReturn;
		sLocalDefectParam->gProcessLock.Unlock();
		if (bCheck == TRUE)
		{
			//  [6/27/2023 zhaoliang]����ƴ����ƴ��
			CheckLocalThreshold(sLocalDefectParam->hoImage, sLocalDefectParam->hoMergeLine,m_bCheckLight, (sLocalDefectParam->hvDynThre)[0].D(), sLocalDefectParam->hoOut);
			sLocalDefectParam->gProcessLock.Lock();
			sLocalDefectParam->bCheck = FALSE;
			sLocalDefectParam->gProcessLock.Unlock();
		}
	}
	return TRUE;
}

UINT  CheckLocalDefectStart(LPVOID lpParam)
{
	CMutiLocalThreshCheck* pCheck = (CMutiLocalThreshCheck*)lpParam;
	pCheck->CheckLocalDefect();
	return 0;
}

void  CMutiLocalThreshCheck::Start()
{
	CWinThread* m_pthread = AfxBeginThread(CheckLocalDefectStart, (LPVOID)this);
}

void  CMutiLocalThreshCheck::CheckLocalDefect()
{
	HObject hoImage;
	//if (pImage == nullptr)
		//pImage = new HObject;
	// CopyImage(ImageSrc, pImage);
	ReduceDomain(ImageSrc, hoCheckRegion, &hoImage);
	HTuple hvTop, hvLeft, hvBottom, hvRight;
	SmallestRectangle1(hoCheckRegion, &hvTop, &hvLeft, &hvBottom, &hvRight);
	int  nSplitRegionWid;
	nSplitRegionWid = (int)((hvRight - hvLeft) / 4);
	if (nSplitRegionWid == 0)
	{
		m_sLocalDefectParam1.Reset();
		m_sLocalDefectParam2.Reset();
		m_sLocalDefectParam3.Reset();
		m_sLocalDefectParam4.Reset();
		return;
	}
	for (int i = 0; i < 4; i++)
	{
		s_LocalDefectParam* sLocalDefectParam;
		if (i == 0)
			sLocalDefectParam = &m_sLocalDefectParam1;
		else if (i == 1)
			sLocalDefectParam = &m_sLocalDefectParam2;
		else if (i == 2)
			sLocalDefectParam = &m_sLocalDefectParam3;
		else if (i == 3)
			sLocalDefectParam = &m_sLocalDefectParam4;
		HObject hoSplitCheckRegion, hoReduce;
		GenRectangle1(&hoSplitCheckRegion, hvTop, hvLeft + i * nSplitRegionWid, hvBottom, hvLeft + (i + 1) * nSplitRegionWid);
		ReduceDomain(hoImage, hoSplitCheckRegion, &hoReduce);
		
		sLocalDefectParam->hoImage = hoReduce;
		sLocalDefectParam->hvDynThre = (HTuple)dDynThre;
		//  [6/27/2023 zhaoliang]����ƴ��������
		sLocalDefectParam->hoMergeLine = hoMergeLine;
		sLocalDefectParam->bCheck = TRUE;
		if (i == 0 && m_pthread1 == nullptr)
		{
			m_pthread1 = AfxBeginThread(MutiTypeLocal, (LPVOID)this);
		}
		if (i == 1 && m_pthread2 == nullptr)
		{
			m_pthread2 = AfxBeginThread(MutiTypeLocal, (LPVOID)this);
		}
		if (i == 2 && m_pthread3 == nullptr)
		{
			m_pthread3 = AfxBeginThread(MutiTypeLocal, (LPVOID)this);
		}
		if (i == 3 && m_pthread4 == nullptr)
		{
			m_pthread4 = AfxBeginThread(MutiTypeLocal, (LPVOID)this);
		}
	}
}

BOOL CMutiLocalThreshCheck::bCHeckEnd()
{
	BOOL bProcess = TRUE;
	m_sLocalDefectParam1.gProcessLock.Lock();
	m_sLocalDefectParam2.gProcessLock.Lock();
	m_sLocalDefectParam3.gProcessLock.Lock();
	m_sLocalDefectParam4.gProcessLock.Lock();
	bProcess = (m_sLocalDefectParam1.bCheck || m_sLocalDefectParam2.bCheck || m_sLocalDefectParam3.bCheck || m_sLocalDefectParam4.bCheck);
	m_sLocalDefectParam1.gProcessLock.Unlock();
	m_sLocalDefectParam2.gProcessLock.Unlock();
	m_sLocalDefectParam3.gProcessLock.Unlock();
	m_sLocalDefectParam4.gProcessLock.Unlock();
	return bProcess;
}

HObject CMutiLocalThreshCheck::GetOutRegion()
{
	HObject hoOut;
	GenEmptyObj(&hoOut);
	Union2(m_sLocalDefectParam1.hoOut, hoOut, &hoOut);
	Union2(m_sLocalDefectParam2.hoOut, hoOut, &hoOut);
	Union2(m_sLocalDefectParam3.hoOut, hoOut, &hoOut);
	Union2(m_sLocalDefectParam4.hoOut, hoOut, &hoOut);
	return hoOut;
}


CMutiLocalThreshCheckAll::CMutiLocalThreshCheckAll(void)
{
	for (int i = 0; i < 8; i++)
	{
		pMutiLocalThreshCheck[i] = nullptr;
		m_phoImage[i] = nullptr;
	}
}


CMutiLocalThreshCheckAll::~CMutiLocalThreshCheckAll(void)
{
}

void CMutiLocalThreshCheckAll::CheckStart(vector<HObject> vc_Image, vector<int> vc_OverLap, int nMergeRegionDev, BOOL bLeftOverLap, int nLeft, int nRight, double dDynThre, BOOL bCheckLight, int nZoomFactor)
{
	if (dDynThre <= 0)
		return;
	HTuple hvImageWid, hvImageHei,hvMean,hvDev;
	HObject hoAllCheckRegion,hoMerLineReg,hoTmpReg;
	GenEmptyObj(&hoAllCheckRegion);
	GenEmptyObj(&hoMerLineReg);
	GenEmptyObj(&hoTmpReg);
	GetImageSize((vc_Image.at(0)), &hvImageWid, &hvImageHei);
	if (nRight <= nLeft)
		return;
	GenRectangle1(&hoAllCheckRegion, 0, nLeft, hvImageHei, nRight);
	//  [6/27/2023 zhaoliang]����ƴ������ķ���ֵ ��ƴ���ߵ�ȱ�ݽ�������
	if (0/*nMergeRegionDev > 0*/)
	{
		for (int i = 0; i < vc_OverLap.size(); i++)
		{
			GenRectangle1(&hoTmpReg, 0, MAX(0, vc_OverLap[i] - 15), hvImageHei, MIN(vc_OverLap[i] + 15, hvImageWid[0].D()));
			if (vc_Image.size() == 1)
			{
				Intensity(hoTmpReg, vc_Image[0], &hvMean, &hvDev);

				if (hvDev > nMergeRegionDev)
				{
					Union2(hoMerLineReg, hoTmpReg, &hoMerLineReg);
				}
			}
		}
	}
	
	m_nZoomFactor = nZoomFactor;
	if (bLeftOverLap)
	{
		HObject hoImageRegion;
		for (int i = 0; i < vc_Image.size(); i++)
		{
			int nStartCol, nDeviation;
			if (i == 0)
			{
				nStartCol = 0;
				nDeviation = 0;
			}
			else
			{
				nStartCol = vc_OverLap.at(i - 1) / 4 * 4;
				int nOverLapCount = 0;
				for (int j = 0; j < i; j++)
				{
					nOverLapCount += vc_OverLap.at(j);
				}
				nDeviation = i * hvImageWid[0].I() - nOverLapCount;
			}
			GenRectangle1(&hoImageRegion, 0, nStartCol, hvImageHei, hvImageWid);
			MoveRegion(hoImageRegion, &hoImageRegion, 0, nDeviation);
			Intersection(hoAllCheckRegion, hoImageRegion, &hoImageRegion);
			MoveRegion(hoImageRegion, &hoImageRegion, 0, -nDeviation);
			if (pMutiLocalThreshCheck[i] == nullptr)
			{
				pMutiLocalThreshCheck[i] = new CMutiLocalThreshCheck;
			}
			
			pMutiLocalThreshCheck[i]->m_bCheckLight = bCheckLight;
			pMutiLocalThreshCheck[i]->m_nDeviation = nDeviation;
			pMutiLocalThreshCheck[i]->ImageSrc = vc_Image.at(i);
			pMutiLocalThreshCheck[i]->hoCheckRegion = hoImageRegion;
			//  [6/27/2023 zhaoliang]����ƴ��������
			pMutiLocalThreshCheck[i]->hoMergeLine = hoMerLineReg;
			pMutiLocalThreshCheck[i]->dDynThre = dDynThre;
			//pMutiLocalThreshCheck[i]->nZoomFactor = nZoomFactor;
			pMutiLocalThreshCheck[i]->Start();
		}
	}
}

HObject CMutiLocalThreshCheckAll::CheckEnd()
{
	BOOL bProcess = TRUE;
	while (bProcess)
	{
		bProcess = FALSE;
		for (int i = 0; i < 8; i++)
		{
			if (pMutiLocalThreshCheck[i] != nullptr)
			{
				bProcess = bProcess | pMutiLocalThreshCheck[i]->bCHeckEnd();
			}
		}
	}
	HObject hoOutUion;
	GenEmptyObj(&hoOutUion);
	for (int i = 0; i < 8; i++)
	{
		if (pMutiLocalThreshCheck[i] != nullptr)
		{
			HObject hoOutSingle = pMutiLocalThreshCheck[i]->GetOutRegion();
			//ZoomRegion(hoOutSingle, &hoOutSingle, m_nZoomFactor, m_nZoomFactor);
			MoveRegion(hoOutSingle, &hoOutSingle, 0, pMutiLocalThreshCheck[i]->m_nDeviation);
			Union2(hoOutSingle, hoOutUion, &hoOutUion);
		}
	}
	Union1(hoOutUion, &hoOutUion);
	return hoOutUion;
}

void CMutiLocalThreshCheckAll::Free()
{
	for (int i = 0; i < 8; i++)
	{
		if (pMutiLocalThreshCheck[i] != nullptr)
		{
			pMutiLocalThreshCheck[i]->Free();
			Sleep(10);
			delete pMutiLocalThreshCheck[i];
			pMutiLocalThreshCheck[i] = nullptr;
		}
		//if (m_phoImage[i] != nullptr)
		//{
		//	delete m_phoImage[i];
		//	m_phoImage[i] = nullptr;
		//}
	}
}
