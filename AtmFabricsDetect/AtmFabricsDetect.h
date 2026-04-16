/************************************************************************
/*                  
/* 文件名称：  AtmFabricsDetect.h
/* 简要说明：  检测算法库接口类和算法属性设置接口类。
/*
/* 创建者：  
/* 版本：    V1.0
************************************************************************/
#if !defined(AFX_ALGNAMECHECK_H__7DB5D3A0_1CF2_466A_86A3_524CF5BE22F3__INCLUDED_)
#define AFX_ALGNAMECHECK_H__7DB5D3A0_1CF2_466A_86A3_524CF5BE22F3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"
#include "AlgVirtualBaseClass.h"
#include "BRExceptionFilter.h"
/////////////////////////////////////////////////////////////////////////////
// CAtmFabricsDetectApp
#define DLL_EXT _declspec(dllexport) 

class CAtmFabricsDetectApp : public CWinApp
{
public:
	CAtmFabricsDetectApp();
// Overrides
//public:
	//virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};

//////////////////////////////////////////////////////////////////////////
// 检测算法库接口类
class DLL_EXT CDHAtmFabricsDetect : public CAlgVirtualCheck
{
public:
	
	//构造函数和析构函数
	CDHAtmFabricsDetect();
	virtual ~CDHAtmFabricsDetect();

	//初始化函数
	s_Status Init(const s_AlgInitParam& sAlgInitParam,s_ALGCheckParam* psCheckParams,int nAlgTypID,int nAppType);

	//获取检测参数
	s_Status GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType);

	//获取标准参数
	s_Status GetStandParam(s_StandParam  *psStandParam,int nAppType);

	//设置检测参数
	s_Status SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType);

	//设置标准参数
	s_Status SetStandParam(const s_StandParam sStandParam,int nAppType);

	//加载任务调用
	//  [3/28/2023 zhaoliang]添加工位信息
	s_Status LoadTask(const char *strTaskName, const s_StandParam sStandParam, const int nWorkStationID,
		list<s_RegionProperty> &lstRegion,const s_AutoExtParam sAutoExtParam, PRODUCTTYPE eumProductType);

	//释放函数
	s_Status Free();

	//设置需要的中间检测结果（如所有的定位结果）,每次检测函数之前调用
	s_Status SetMiddleResult(const s_MiddleResult& sMiddleResult);

	//检测函数
	s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
		s_AlgCheckOutputParam *sAlgCheckOutputResult);

	//定位算法调用重载检测函数
	s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
		s_MiddleResult *sMiddleResult,s_AlgCheckOutputParam *sAlgCheckOutputResult);

	//更新检测函数
	s_Status UpdateParam(list<s_RegionProperty> &lstRegion);

	//保存检测模板函数
	s_Status SaveCheckModel();

	//合并图像生成工位的大图-Halcon方式
	s_Status	MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage);
	//合并图像生成工位的大图-指针方式
	BOOL	MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage);
	s_Status   AutoExtractRegion(const s_AutoExtParam sAutoExtParam,HObject hoImg,HObject &hoRegion,BOOL bAlg);
public:
	CAlgVirtualCheck *m_pAtmFabricsDetect;
	s_Status m_sStatus;

};

//////////////////////////////////////////////////////////////////////////
// 算法属性设置接口类
class DLL_EXT CDHAtmFabricsDetectPROPDLG : public CAlgVirtualPROPDLG
{
public:
	
	// 检测类指针，用于更新对话框上设置的数据
	CDHAtmFabricsDetect *m_pChecker;

	//构造函数和析构函数
	CDHAtmFabricsDetectPROPDLG();
	virtual ~CDHAtmFabricsDetectPROPDLG();

	//属性设置初始化
	s_Status Init(const char *strTaskName, const s_AlgInitParam &sAlgInitParam);

	//设置区域算法属性对话框;
	s_Status SetAlgParamDlg(const list<s_AlgImageInfo>& lstsAlgImageInfo, \
		const s_RegionProperty & sRegion, BOOL bAllowModify);

	//初始参数设置-新建模板或者需要恢复默认参数调用
	s_Status GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
		s_ALGCheckParam &sCheckParams);
	//创建模板
	s_Status CreateModel(const HObject hImgSrc, const HObject hValidRegion, 
		const s_ALGCheckParam sCheckParams,
		list<s_RegionProperty>&lstRegion);

	//复制区域
	s_Status AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo,\
		s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion);

	//修改区域
	s_Status AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo,\
		const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion);

	//删除区域
	s_Status AlgDeleteRegion(const list<s_RegionProperty>& lstRegion);

	//得到算法类型
	s_Status GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType);

protected:
	CAlgVirtualPROPDLG *m_pPROPDLG;
	s_Status m_sStatus;

};

//////////////////////////////////////////////////////////////////////////
extern "C" __declspec(dllexport) CDHAtmFabricsDetect* CreateDHAlgCheck();
extern "C" __declspec(dllexport) CDHAtmFabricsDetectPROPDLG* CreateDHAlgCheckPROPDLG();
extern "C" __declspec(dllexport) BOOL FreeAlgCheckDll(CDHAtmFabricsDetect *pCheck,
													  CDHAtmFabricsDetectPROPDLG *pPropDlg);
/////////////////////////////////////////////////////////////////////////////
#endif // !defined(AFX_ALGNAMECHECK_H__7DB5D3A0_1CF2_466A_86A3_524CF5BE22F3__INCLUDED_)
