//AlgVirtualBaseClass.h   算法各层虚拟基类
/************************************************************************/								
/*																		
/* 文件名称： AlgVirtualBaseClass.h												
/* 摘要：算法各层虚拟基类
/*
/* 作者：    
/* 版本：    V1.0
/************************************************************************/
#if !defined(_AlgVirtualBaseClass)
#define _AlgVirtualBaseClass
#include "AlgPriInterface.h"
#include "HalconCpp.h"
using namespace HalconCpp;

//大算法中子算法信息结构体
typedef struct _INNER_ALG_TYPE
{
	UINT nInnerTypeID;					//算法类型ID(各算法层唯一标识)
	BOOL bSupportLearn;					//是否支持学习 TRUE：支持 FASLE：不支持 
	BOOL bPopUpDlg;						//学习是否弹出对话框 TRUE：弹出 FASLE：不弹出
	char cTypeName[DH_MAX_NAMESIZE];	//算法类型名称

	// 添加初始化和等号运算符重载
	_INNER_ALG_TYPE()
	{
		nInnerTypeID  = 0;
		bSupportLearn = FALSE;
		bPopUpDlg     = FALSE;
		
		memset(&cTypeName, 0, DH_MAX_NAMESIZE*sizeof(char));
	}
	_INNER_ALG_TYPE(const _INNER_ALG_TYPE& sIAT)
	{
		*this = sIAT;
	}
	_INNER_ALG_TYPE& operator=(const _INNER_ALG_TYPE& sIAType)
	{
		nInnerTypeID  = sIAType.nInnerTypeID;
		bSupportLearn = sIAType.bSupportLearn;
		bPopUpDlg     = sIAType.bPopUpDlg;

		memcpy(&cTypeName, sIAType.cTypeName, DH_MAX_NAMESIZE*sizeof(char));

		return (*this);
	}
}s_InnerAlgType;

//大算法信息结构体
typedef struct _ALG_TYPE
{
	UINT nTypeID;                                //大算法类型ID唯一标识
	char cTypeName[DH_MAX_NAMESIZE];             //大算法类型名称
	std::list< s_InnerAlgType > lstInnerAlgType; //子算法信息链表

	// 添加初始化和等号运算符重载
	_ALG_TYPE()
	{
		nTypeID = 0;
		lstInnerAlgType.clear();
		memset(&cTypeName, 0, DH_MAX_NAMESIZE*sizeof(char));
	}
	~_ALG_TYPE()
	{
		lstInnerAlgType.clear();
	}
	_ALG_TYPE(const _ALG_TYPE& sAT)
	{
		*this = sAT;
	}
	_ALG_TYPE& operator=(const _ALG_TYPE& sAType)
	{
		nTypeID         = sAType.nTypeID;
		lstInnerAlgType = sAType.lstInnerAlgType;

		memcpy(&cTypeName, sAType.cTypeName, DH_MAX_NAMESIZE*sizeof(char));
		
		return (*this);
	}
	void lst_vec_clear()
	{
		if (lstInnerAlgType.size() > 0)
		{
			lstInnerAlgType.clear();
		}
	}
}s_AlgType;

//定位组结果结构体
typedef  struct _LOC_GROUP_RESULT
{
	UINT   nLocGroupID;      //定位组号
	float  fLineShiftLoc;    //横向偏移位置
	float  fColShiftLoc;     //横向偏移位置
	float  fRoundAngle;      //旋转角度，弧度制
	HTuple htHomMat;         //仿射矩阵
	HTuple htHomMatInv;      //仿射逆矩阵
	int    nLocCount;        //该定位组包含的定位个数
	BOOL   bHaveError;       //True，表示定位组有错

	// 添加初始化和等号运算符重载 [5/17/2011 ChenLiang]
	_LOC_GROUP_RESULT()
	{
		nLocGroupID   = 0;
		fLineShiftLoc = 0.0;
		fColShiftLoc  = 0.0;
		fRoundAngle   = 0.0;
		nLocCount     = 0;
		bHaveError    = FALSE;
	
		htHomMat[0] = HTuple(1);
		htHomMat[1] = HTuple(0);
		htHomMat[2] = HTuple(0);
		htHomMat[3] = HTuple(0);
		htHomMat[4] = HTuple(1);
		htHomMat[5] = HTuple(0);
		HomMat2dInvert(htHomMat, &htHomMatInv);
	}
	_LOC_GROUP_RESULT(const _LOC_GROUP_RESULT& sLGR)
	{
		*this = sLGR;
	}
	_LOC_GROUP_RESULT& operator=(const _LOC_GROUP_RESULT& sLocGroReuslt)
	{
		nLocGroupID   = sLocGroReuslt.nLocGroupID;
		fLineShiftLoc = sLocGroReuslt.fLineShiftLoc;
		fColShiftLoc  = sLocGroReuslt.fColShiftLoc;
		fRoundAngle   = sLocGroReuslt.fRoundAngle;
		nLocCount     = sLocGroReuslt.nLocCount;
		bHaveError    = sLocGroReuslt.bHaveError;

		htHomMat      = sLocGroReuslt.htHomMat;
		htHomMatInv   = sLocGroReuslt.htHomMatInv;

		return (*this);
	}
}s_LocGroupResult;

//区域属性结构体
typedef struct _REGION_PROPERTY
{
	UINT    nROIIndex;                   //区域序号
	UINT    nAlgorithmType;              //大算法编号
	UINT    nInnerAlgType;               //小算法编号
	UINT    nLocGroupID;                 //定位组号	
	HObject hRegion;                     //具体区域信息	 
	int     nResvered[DH_MAX_NAMESIZE];  //保留
	std::vector<UINT> vsRegionNoCheck;           //被屏蔽区域
	//区域参数
	s_TypeCheckParam sTypeCheckParam[2];

	_REGION_PROPERTY()
	{
		nROIIndex      = 0;
		nAlgorithmType = 0;
		nInnerAlgType  = 0;
		nLocGroupID    = 0;
		GenEmptyObj(&hRegion);
		memset(nResvered,0,DH_MAX_NAMESIZE*sizeof(int));
		vsRegionNoCheck.clear();
	}
	_REGION_PROPERTY(const _REGION_PROPERTY& sReg)
	{
		*this = sReg;
	}
	_REGION_PROPERTY& operator=(const _REGION_PROPERTY& sReg)
	{
		nROIIndex      = sReg.nROIIndex;       //区域序号
		nAlgorithmType = sReg.nAlgorithmType;  //大算法编号
		nInnerAlgType  = sReg.nInnerAlgType;   //小算法编号
		nLocGroupID    = sReg.nLocGroupID;     //定位组号
		hRegion        = sReg.hRegion;         //具体区域信息
		for(int i=0;i<2;i++)
		{
			sTypeCheckParam[0]=sReg.sTypeCheckParam[0];  //区域参数
			sTypeCheckParam[1]=sReg.sTypeCheckParam[1];  //区域参数
		}
		
		memcpy(nResvered,sReg.nResvered,DH_MAX_NAMESIZE*sizeof(int));	
		for (int i=0;i<sReg.vsRegionNoCheck.size();i++)
		{
			vsRegionNoCheck.push_back(sReg.vsRegionNoCheck[i]);
		}
		return (*this);
	}

	bool operator==(const _REGION_PROPERTY& sReg)  
	{  
		if ( (nAlgorithmType == 100) &&
			(sReg.nAlgorithmType==100) &&
			(nROIIndex == sReg.nROIIndex) )
		{
			return true; 
		}
		else
		{
			return false;
		}
		 
	}  
}s_RegionProperty;

//中间结果结构体[包含所有定位信息]
typedef struct _MIDDLE_RESULT
{
    std::vector<s_LocGroupResult> vsLocGroupResult;  //所有的定位信息
    _MIDDLE_RESULT()
	{
		vsLocGroupResult.clear();
	}
    _MIDDLE_RESULT(const _MIDDLE_RESULT& sMr)
	{
        *this = sMr;
	}
	~_MIDDLE_RESULT()
	{
        vsLocGroupResult.clear();
	}
	_MIDDLE_RESULT& operator=(const _MIDDLE_RESULT& sMr)
	{
		vsLocGroupResult = sMr.vsLocGroupResult;
		return (*this);
	}
	void lst_vec_clear()
	{
		vsLocGroupResult.clear();
	}
}s_MiddleResult;

typedef struct _HALCON_IMAGE_INFO
{
	int nImageInCameraID;
	int nImageChannels;
	HObject ho_Image;
	HObject ho_ImageR;
	HObject ho_ImageG;
	HObject ho_ImageB;

	_HALCON_IMAGE_INFO()
	{
		nImageInCameraID=0;
		nImageChannels=0;
		GenEmptyObj(&ho_Image);
		GenEmptyObj(&ho_ImageR);
		GenEmptyObj(&ho_ImageG);
		GenEmptyObj(&ho_ImageB);
	}
	~_HALCON_IMAGE_INFO()
	{
		nImageInCameraID=0;
		nImageChannels=0;
		GenEmptyObj(&ho_Image);
		GenEmptyObj(&ho_ImageR);
		GenEmptyObj(&ho_ImageG);
		GenEmptyObj(&ho_ImageB);
	}
	_HALCON_IMAGE_INFO(const _HALCON_IMAGE_INFO& sImInfo)
	{
		*this = sImInfo;
	}

	_HALCON_IMAGE_INFO& operator=(const _HALCON_IMAGE_INFO& sImInfo)
	{
		nImageInCameraID=sImInfo.nImageInCameraID;
		nImageChannels=sImInfo.nImageChannels;
		ho_Image = sImInfo.ho_Image;
		ho_ImageR = sImInfo.ho_ImageR;
		ho_ImageG = sImInfo.ho_ImageG;
		ho_ImageB = sImInfo.ho_ImageB;

		return *this;
	}
	bool operator < (_HALCON_IMAGE_INFO & sImInfo) 
	{
		return nImageInCameraID < sImInfo.nImageInCameraID;
	}

}s_HalconImageInfo;

typedef struct _AutoExtParam
{
	BOOL bIsAutoExt;
	BOOL  bIsMeargeCheck;
	int   nLErosion;//左侧收缩范围 cm单位
	int   nRErosion;//右侧收缩范围 cm单位
	double dSmoothCoef;//高斯平滑系数
	int    nProductWidth;//产品宽度
	int    nMethod;      //自动提取方式  
	double dRatio;       //图像压缩比率
	double dEdgeGradient;//边缘梯度
	int       nDarkThre;      //阈值提取暗阈值
	int       nLightThre;     //阈值提取亮阈值
	float    fOpenCoef;    //阈值提取平滑系数
	int       nGradientValue;  //测量钜提取梯度值
	int       nROIWidth;         //测量钜感兴趣区域宽度
	float    fMeasureSmooth;//测量钜平滑系数
	int      nReserved[1024]; //备用字段 扩展使用
	char     cReserved[1024]; //备用字段 扩展使用
	double   dReserved[1024]; //备用字段 扩展使用
	_AutoExtParam()
	{
		bIsAutoExt=FALSE;
		bIsMeargeCheck =TRUE;
		nLErosion = 1;
		nRErosion = 1;
		dSmoothCoef=3;
		nProductWidth=0;
		nMethod=0;
		dRatio=1;
		dEdgeGradient=0.5;
		nDarkThre=0;
		nLightThre=235;
		fOpenCoef=2;
		nGradientValue=20;
		nROIWidth=15;
		fMeasureSmooth=2.2;
		memset(nReserved, 0, sizeof(int)*1024);
		memset(cReserved, 0, sizeof(char)*1024);
		memset(dReserved, 0, sizeof(double)*1024);
	}

	~_AutoExtParam()
	{
		bIsAutoExt=FALSE;
		bIsMeargeCheck = TRUE;
		nLErosion = 1;
		nRErosion = 1;
		dSmoothCoef=3;
		nProductWidth=0;
		nMethod=0;
		dRatio=1;
		dEdgeGradient=0.5;
		nDarkThre=0;
		nLightThre=235;
		fOpenCoef=2;
		nGradientValue=20;
		nROIWidth=15;
		fMeasureSmooth=2.2;
		memset(nReserved, 0, sizeof(int) * 1024);
		memset(cReserved, 0, sizeof(char) * 1024);
		memset(dReserved, 0, sizeof(double) * 1024);
	}

	_AutoExtParam(const _AutoExtParam& sAuto)
	{
		*this = sAuto;
	}

	_AutoExtParam& operator=(const _AutoExtParam& sAuto)
	{
		bIsAutoExt=sAuto.bIsAutoExt;
		bIsMeargeCheck = sAuto.bIsMeargeCheck;
		nLErosion = sAuto.nLErosion;
		nRErosion = sAuto.nRErosion;
		dSmoothCoef=sAuto.dSmoothCoef;
		nProductWidth=sAuto.nProductWidth;
		nMethod=sAuto.nMethod;
		dRatio=sAuto.dRatio;
		dEdgeGradient=sAuto.dEdgeGradient;
		nDarkThre=sAuto.nDarkThre;
		nLightThre=sAuto.nLightThre;
		fOpenCoef=sAuto.fOpenCoef;
		nGradientValue=sAuto.nGradientValue;
		nROIWidth=sAuto.nROIWidth;
		fMeasureSmooth=sAuto.fMeasureSmooth;
		memcpy(nReserved, sAuto.nReserved, sizeof(int)*1024);
		memcpy(cReserved, sAuto.cReserved, sizeof(char) * 1024);
		memcpy(dReserved, sAuto.dReserved, sizeof(double) * 1024);
		return *this;
	}

}s_AutoExtParam;

//检测类虚拟基类[抽象类]
class CAlgVirtualCheck  
{
public:
	//构造函数
	CAlgVirtualCheck()
	{
	}	
	//析构函数
	virtual ~CAlgVirtualCheck()
	{
	}
	//初始化纯虚函数
	virtual s_Status Init(const s_AlgInitParam& sAlgInitParam,s_ALGCheckParam* psCheckParams,int nAlgTypID,int nAppType)=0;

	//获取检测参数
	virtual s_Status GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType)=0;

	//获取标准参数
	virtual s_Status GetStandParam(s_StandParam  *psStandParam,int nAppType)=0;

	//设置检测参数
	virtual s_Status SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType)=0;
	
	//设置标准参数
	virtual s_Status SetStandParam(const s_StandParam sStandParam,int nAppType)=0;

	//加载任务纯虚函数
	virtual s_Status LoadTask(const char *strTaskName,const s_StandParam sStandParam, const int nWorkStationID,
		list<s_RegionProperty> &lstRegion,const s_AutoExtParam sAutoExtParam,PRODUCTTYPE eumProductType)=0;
	 
	//释放纯虚函数
	virtual s_Status Free()=0;

	//设置需要的中间检测结果（如所有的定位结果）,每次检测函数之前调用
 	virtual s_Status SetMiddleResult(const s_MiddleResult& sMiddleResult)=0;

	//检测纯虚函数
	virtual s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
		s_AlgCheckOutputParam *sAlgCheckOutputResult)=0;

	//定位算法调用重载检测纯虚函数
	virtual s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam,list<s_HalconImageInfo> lstHalconImage,\
		s_MiddleResult *sMiddleResult,s_AlgCheckOutputParam *sAlgCheckOutputResult)=0;
	
	//更新纯虚函数
	virtual s_Status UpdateParam(list<s_RegionProperty> &lstRegion)=0;

	//保存检测模板纯虚函数
	virtual s_Status SaveCheckModel()=0;	

	//合并图像生成工位的大图-Halcon方式
	virtual s_Status	MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)=0;
	//合并图像生成工位的大图-指针方式
	virtual BOOL MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo,s_AlgInitParam sAlgInitParam,HObject* hoMergeImage)=0;
	//自动提取
	virtual s_Status   AutoExtractRegion(const s_AutoExtParam sAutoExtParam,HObject hoImg,HObject &hoRegion,BOOL bAlg)=0;
};

//////////////////////////////////////////////////////////////////////////
// 属性类虚拟基类
class CAlgVirtualPROPDLG 
{
public:
	CAlgVirtualPROPDLG()
	{
	}
	virtual ~CAlgVirtualPROPDLG()
	{
	}

	//初始化纯虚函数
	virtual s_Status Init(const char *strTaskName, const s_AlgInitParam& sAlgInitParam)=0;
	
	//设置区域算法属性对话框纯虚函数;
	virtual s_Status SetAlgParamDlg(const list<s_AlgImageInfo>& lstsAlgImageInfo, \
		const s_RegionProperty& sRegion, BOOL bAllowModify)=0;
	//初始参数设置-新建模板或者需要恢复默认参数调用
	virtual s_Status GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
		s_ALGCheckParam &sCheckParams)=0;
	//创建模板
	virtual s_Status CreateModel(const HObject hImgSrc, const HObject hValidRegion, 
		const s_ALGCheckParam sCheckParams,
		list<s_RegionProperty>&lstRegion)=0;
	
	//复制区域纯虚函数
	virtual s_Status AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo,\
		s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion)=0;

	//修改区域纯虚函数
	virtual s_Status AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo, \
		const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion)=0;

	//删除区域纯虚函数
	virtual s_Status AlgDeleteRegion(const list<s_RegionProperty>& lstRegion)=0;

	//得到算法类型纯虚函数
	virtual s_Status GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType)=0;

	//声明检测类虚基类的对象
	CAlgVirtualCheck * pChecker; 
	list<s_RegionProperty> lstAlgRegion;

};

#endif//_AlgVirtualBaseClass
