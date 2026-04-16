#include "stdafx.h"
#include "AtmFabricsDetect.h"
#include "Check.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
//	Note!
//		If this DLL is dynamically linked against the MFC
//		DLLs, any functions exported from this DLL which
//		call into MFC must have the AFX_MANAGE_STATE macro
//		added at the very beginning of the function.
//
//		For example:
//		extern "C" BOOL PASCAL EXPORT ExportedFunction()
//		{
//			AFX_MANAGE_STATE(AfxGetStaticModuleState());
//			// normal function body here
//		}
//
//		It is very important that this macro appear in each
//		function, prior to any calls into MFC.  This means that
//		it must appear as the first statement within the 
//		function, even before any object variable declarations
//		as their constructors may generate calls into the MFC
//		DLL.
//
//		Please see MFC Technical Notes 33 and 58 for additional
//		details.
//
/////////////////////////////////////////////////////////////////////////////
// CAtmFabricsDetectApp
BEGIN_MESSAGE_MAP(CAtmFabricsDetectApp, CWinApp)
END_MESSAGE_MAP()
/////////////////////////////////////////////////////////////////////////////
// CAtmFabricsDetectApp construction
CAtmFabricsDetectApp::CAtmFabricsDetectApp()
{
	//  [11/25/2023 zhaoliang]dmp文件 程序奔溃会生成 用来调试
	BRWinMainCRTStartup();
}
CAtmFabricsDetectApp theApp;

/////////////////////////////////////////////////////////////////////////////
// 检测算法库接口类实现
/////////////////////////////////////////////////////////////////////////////

// 检测算法库接口类构造函数和析构函数
//******************************************************************************//
CDHAtmFabricsDetect::CDHAtmFabricsDetect()
{
	//  [11/25/2023 zhaoliang]dmp文件 程序奔溃会生成 用来调试
	BRWinMainCRTStartup();
	m_pAtmFabricsDetect = new CCheck;
}
CDHAtmFabricsDetect::~CDHAtmFabricsDetect()
{
	if(m_pAtmFabricsDetect!=NULL)
	{
		delete m_pAtmFabricsDetect;
		m_pAtmFabricsDetect = NULL;
	}
}

//******************************************************************************//
//函数:检测类初始化
//参数:
//	sAlgInitParam    输入，全局路径
//  nAlgTypID        输入，算法ID
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::Init(const s_AlgInitParam &sAlgInitParam,s_ALGCheckParam* psCheckParams,int nAlgTypID,int nAppType)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	m_sStatus = m_pAtmFabricsDetect->Init(sAlgInitParam,psCheckParams,nAlgTypID,nAppType);

	/*double* pD=NULL;
	*pD=12.34;*/

	return m_sStatus;
}

//获取检测参数
s_Status CDHAtmFabricsDetect::GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType)
{
	m_sStatus = m_pAtmFabricsDetect->GetAlgParam(psCheckParams,nAppType);	
	return m_sStatus;
}

//获取标准参数
s_Status CDHAtmFabricsDetect::GetStandParam(s_StandParam  *psStandParam,int nAppType)
{
	m_sStatus = m_pAtmFabricsDetect->GetStandParam(psStandParam,nAppType);	
	return m_sStatus;
}
//设置检测参数
s_Status CDHAtmFabricsDetect::SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType)
{
	m_sStatus = m_pAtmFabricsDetect->SetAlgParam(sCheckParams,nAppType);	
	return m_sStatus;
}

//设置标准参数
s_Status CDHAtmFabricsDetect::SetStandParam(const s_StandParam sStandParam,int nAppType)
{
	m_sStatus = m_pAtmFabricsDetect->SetStandParam(sStandParam,nAppType);	
	return m_sStatus;
}

// 释放空间 
//******************************************************************************//
//函数:释放空间
//参数: NULL
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::Free()
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pAtmFabricsDetect->Free();	
	
	return m_sStatus;
}

//加载任务
//******************************************************************************//
//函数:加载任务
//参数:
//	strTaskName      输入，任务名
//	lstRegion        输入，任务区域结构体链表
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::LoadTask(const char *strTaskName,const s_StandParam sStandParam, const int nWorkStationID, list<s_RegionProperty> &lstRegion, const s_AutoExtParam sAutoExtParam,PRODUCTTYPE eumProductType)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pAtmFabricsDetect->LoadTask(strTaskName,sStandParam, nWorkStationID,lstRegion, sAutoExtParam,eumProductType);
	
	return m_sStatus;
}

////设置需要的中间检测结果（如所有的定位结果）,每次检测函数之前调用
//******************************************************************************//
//函数:设置需要的中间检测结果
//参数:
//	sMiddleResult    输入，中间结果结构体
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::SetMiddleResult(const s_MiddleResult &sMiddleResult)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pAtmFabricsDetect->SetMiddleResult(sMiddleResult);	
		
	return m_sStatus;
}
// 检测函数主函数
//******************************************************************************//
//函数:检测主函数
//参数:
//	sAlgCheckInputParam      输入，检测输入结构体
//	sAlgCheckOutputResult    输出，返回检测结果输出结构体
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
									  s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	try
	{
		m_sStatus = m_pAtmFabricsDetect->Check(sAlgCheckInputParam,lstHalconImage,sAlgCheckOutputResult);
	}
	catch (...)
	{
		;// 写异常日志，这里需要添加代码		
	}

	return m_sStatus;
}
s_Status	CDHAtmFabricsDetect::MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	try
	{
		m_sStatus = m_pAtmFabricsDetect->MergeWorkStationImageHal(lstHalconImageInfo,sAlgInitParam,hoMergeImage);
	}
	catch (...)
	{
		;// 写异常日志，这里需要添加代码		
	}
	return m_sStatus;
}
//合并图像生成工位的大图-指针方式
BOOL	CDHAtmFabricsDetect::MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	try
	{
		 m_pAtmFabricsDetect->MergeWorkStationImagePointer(lstsAlgImageInfo,sAlgInitParam,hoMergeImage);
	}
	catch (...)
	{
		;// 写异常日志，这里需要添加代码		
	}
	return TRUE;
}
s_Status   CDHAtmFabricsDetect::AutoExtractRegion(const s_AutoExtParam sAutoExtParam,HObject hoImg,HObject &hoRegion,BOOL bAlg)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	try
	{
		m_sStatus = m_pAtmFabricsDetect->AutoExtractRegion(sAutoExtParam,hoImg,hoRegion,bAlg);
	}
	catch (...)
	{
		;// 写异常日志，这里需要添加代码		
	}
	return m_sStatus;
}

//定位算法调用重载检测函数
//******************************************************************************//
//函数:定位算法调用重载检测函数
//参数:
//	sAlgCheckInputParam    输入，检测输入结构体
//	sMiddleResult          输出，返回定位算法结果链表
//  sAlgCheckOutputResult  输出，返回检测结果输出结构体
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
									  s_MiddleResult *sMiddleResult,s_AlgCheckOutputParam *sAlgCheckOutputResult)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());

	try
	{
		m_sStatus = m_pAtmFabricsDetect->Check(sAlgCheckInputParam,lstHalconImage,sMiddleResult,sAlgCheckOutputResult);
	}
	catch (...)
	{
		;// 写异常日志，这里需要添加代码		
	}

	return m_sStatus;
}

//更新检测参数
//******************************************************************************//
//函数:更新检测参数
//参数:NULL
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::UpdateParam(list<s_RegionProperty> &lstRegion)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pAtmFabricsDetect->UpdateParam(lstRegion);	
	
	return m_sStatus;
}

//保存检测模板
//******************************************************************************//
//函数:保存检测模板
//参数:NULL
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetect::SaveCheckModel()
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pAtmFabricsDetect->SaveCheckModel();	
	
	return m_sStatus;
}

/////////////////////////////////////////////////////////////////////////////
// 算法属性设置接口类实现
CDHAtmFabricsDetectPROPDLG::CDHAtmFabricsDetectPROPDLG()
{
	m_pPROPDLG = new CSetPROP;
	memset(&m_sStatus,0,sizeof(s_Status));
}
CDHAtmFabricsDetectPROPDLG::~CDHAtmFabricsDetectPROPDLG()
{
	if(m_pPROPDLG!=NULL)
	{
		delete m_pPROPDLG;
		m_pPROPDLG = NULL;
	}
}

//属性设置初始化
//******************************************************************************//
//函数:属性设置初始化
//参数:
//	strTaskName      输入，任务名
//	sAlgInitParam    输入，全局路径
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG::Init(const char *strTaskName,const s_AlgInitParam& sAlgInitParam)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	
	m_pPROPDLG->pChecker = pChecker;
	m_sStatus = m_pPROPDLG->Init(strTaskName,sAlgInitParam);
	
	return m_sStatus;
}
//初始参数设置-新建模板或者需要恢复默认参数调用
s_Status CDHAtmFabricsDetectPROPDLG::GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
												   s_ALGCheckParam &sCheckParams)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	m_sStatus = m_pPROPDLG->GetRecommendParam(hImgSrc,hValidRegion,sCheckParams);
	return m_sStatus;
}
//创建模板
s_Status CDHAtmFabricsDetectPROPDLG::CreateModel(const HObject hImgSrc, const HObject hValidRegion, 
											 const s_ALGCheckParam sCheckParams,
											 list<s_RegionProperty>&lstRegion)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	m_sStatus = m_pPROPDLG->CreateModel(hImgSrc,hValidRegion,sCheckParams,lstRegion);
	return m_sStatus;
}
//属性设置主函数
//******************************************************************************//
//函数:属性设置主函数
//参数:
//	sAlgImageInfo     输入，图像结构体   
//	sRegionProperty   输入，区域属性
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG:: SetAlgParamDlg(const list<s_AlgImageInfo>& lstsAlgImageInfo, \
													   const s_RegionProperty & sRegion, BOOL bAllowModify)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	m_pPROPDLG->lstAlgRegion = lstAlgRegion;
	m_sStatus = m_pPROPDLG->SetAlgParamDlg(lstsAlgImageInfo,sRegion,bAllowModify);
	
	return m_sStatus;
}

//复制区域
//******************************************************************************//
//函数:复制区域
//参数:
//	sAlgImageInfo        输入，图像结构体   
//	sDstRegionProperty   输出，目的区域属性
//  sSrcRegionProperty   输入，源区域属性
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG::AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo,
											   s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pPROPDLG->AlgCopyRegion(sAlgImageInfo,sNewRegion,sSrcRegion);	
	
	return m_sStatus;
}

//修改区域大小
//******************************************************************************//
//函数:修改区域大小
//功能：修改区域大小后，调用函数（可重新设置或生成模板等）
//参数:
//	sAlgImageInfo     输入，图像结构体   
//	hNewRegion        输入，区域属性
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG::AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo, 
												 const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	
	m_sStatus = m_pPROPDLG->AlgModifyRegion(sAlgImageInfo,sSrcRegion,sNewRegion);
	
	return m_sStatus;
}

//删除区域
//******************************************************************************//
//函数:删除区域
//参数:
//	lstRegion     输入，区域属性链表   
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG::AlgDeleteRegion(const list<s_RegionProperty>& lstRegion)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());
	
	m_sStatus = m_pPROPDLG->AlgDeleteRegion(lstRegion);
	
	return m_sStatus;
}

//得到算法内部类型
//******************************************************************************//
//函数:得到算法内部类型
//参数:
//	lstInnerAlgType     输出，算法内部支持算法类型信息链表
//返回:
//	算法执行状态结构体
//******************************************************************************//
s_Status CDHAtmFabricsDetectPROPDLG::GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType)
{
	AFX_MANAGE_STATE(AfxGetStaticModuleState());	
	
	m_sStatus = m_pPROPDLG->GetAlgorithmInfo(lstInnerAlgType);
	
	return m_sStatus;
}

//动态调用检测类
extern "C" __declspec(dllexport) CDHAtmFabricsDetect* CreateDHAlgCheck()
{
	CDHAtmFabricsDetect *A;
	A  = new CDHAtmFabricsDetect;
	return A;
}

//动态调用属性类
extern "C" __declspec(dllexport) CDHAtmFabricsDetectPROPDLG* CreateDHAlgCheckPROPDLG()
{
	CDHAtmFabricsDetectPROPDLG *A;
	A  = new CDHAtmFabricsDetectPROPDLG;
	return A;
}

//释放检测类和属性类
extern "C" __declspec(dllexport) BOOL FreeAlgCheckDll(CDHAtmFabricsDetect *pCheck,
													  CDHAtmFabricsDetectPROPDLG *pPropDlg)
{
	try
	{
		if (pCheck)
		{
			delete pCheck;
			pCheck = NULL;
		}
		if (pPropDlg)
		{
			delete pPropDlg;
			pPropDlg = NULL;
		}		
	}
	catch (...)
	{
		return TRUE;
	}
	return FALSE;
}
