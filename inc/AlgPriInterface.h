//AlgPriInterface.h   模版信息结构
//////////////////////////////////////////////////////////////////////
/************************************************************************/									
/*																		
/* 文件名称： AlgPriInterface.h												
/* 简要说明： 算法主接口结构体

/* 作者：    
/* 版本：    V1.0
/************************************************************************/
#if !defined(_AlgPriInterface)
#define _AlgPriInterface

#pragma pack(1)

#define  DH_MAX_NAMESIZE		64
#define  DH_MAX_TEXTSIZE		255
#define  DH_MAX_PATH			512
#define  TYPENUM				6

#pragma once
#include <list>
#include <vector>
#include <algorithm>
using namespace std;

#ifndef MIN
#define MIN(X,Y) (((X)>(Y))?(Y):(X))
#endif

#ifndef MAX
#define MAX(X,Y) (((X)>(Y))?(X):(Y))
#endif

#define CAMERA_NUM 10
#define MAX_TYPE_NAME 100
#define MAX_NUM 128
#define DEFECT_IMAGE_SIZE   500*500
#define	WM_SHOWALGPARAM		(WM_USER+95)	//服务器参数调整模块更新显示算法参数调整信息


//参数结构
typedef struct _ParamData
{
	double  dStandValue;         //标准值
	double	dTolerance;			//容忍度
	int     nParamIndex;       //参数索引  

	_ParamData()
	{
		dStandValue = 0.0f;
		dTolerance = 0.0f;
		nParamIndex=0;
	}
	~_ParamData()
	{
		dStandValue = 0.0f;
		dTolerance = 0.0f;
		nParamIndex=0;
	}
	_ParamData(const _ParamData& sCoat)
	{
		*this = sCoat;
	}
	_ParamData& operator=(const _ParamData& sCoat)
	{
		dStandValue = sCoat.dStandValue;
		dTolerance = sCoat.dTolerance;
		nParamIndex  =sCoat.nParamIndex;
		return (*this);
	}
}s_ParamData;
//操作标志
enum eOperateFlag
{
	OF_DoNothing = 0,       //默认状态  不检测不学习
	OF_Check, 	    		//检测
	OF_Train,				//学习 该状态在表检测程序中 用来判断是否为白平衡准备状态 在该状态下 只测量产品尺寸 不检测缺陷
	OF_CheckAndTrain		//边检测边学习
};

//学习标志
enum eTrainFlag
{
	TF_DisTrain=0,		//丢弃学习
	TF_AddTrain			//添加学习
};

//学习结果
enum eTrainResultFlag
{
	TRF_AllSuss=0,		//全部成功
	TRF_PartSuss,	    //部分成功
	TRF_Fail            //失败
};
typedef struct _OVERLAPRANGE
{
	int nCameraID[2];		//重叠区域相机的ID
	double dOverLapRange;	//重叠区域(mm)
	int    nOverLapPixel;   //重叠区域(pixel)

	_OVERLAPRANGE()
	{
		memset(nCameraID,0,sizeof(int)*2);
		dOverLapRange=0;
		nOverLapPixel = 0;
	}
	~_OVERLAPRANGE()
	{
		memset(nCameraID,0,sizeof(int)*2);
		dOverLapRange=0;
		nOverLapPixel = 0;
	}

	_OVERLAPRANGE(const _OVERLAPRANGE& sOLR)
	{
		*this = sOLR;
	}
	_OVERLAPRANGE& operator=(const _OVERLAPRANGE& sOLRParam)
	{
		memcpy(nCameraID,sOLRParam.nCameraID,sizeof(int)*2);
		dOverLapRange=sOLRParam.dOverLapRange;
		nOverLapPixel = sOLRParam.nOverLapPixel;
		return (*this);
	}

}s_OverLapRange;

typedef struct _STATIONIMAGEINFO
{
	UINT     nImageInCamID;					//图像的相机ID
	UINT     nWidth;                       //图像宽
	UINT     nHeight;                      //图像高
	UINT     nChannels;                    //图像通道数
	double   dResolutionH;                 //水平分辨率
	double   dResolutionV;                 //垂直分辨率

	_STATIONIMAGEINFO()
	{
		nImageInCamID=0;
		nWidth    = 0;
		nHeight   = 0;
		nChannels = 0;
		dResolutionH=0;
		dResolutionV=0;
	}
	~_STATIONIMAGEINFO()
	{
		nImageInCamID=0;
		nWidth    = 0;
		nHeight   = 0;
		nChannels = 0;
		dResolutionH=0;
		dResolutionV=0;
	}

	_STATIONIMAGEINFO(const _STATIONIMAGEINFO& sIMParam)
	{
		*this = sIMParam;
	}
	_STATIONIMAGEINFO& operator=(const _STATIONIMAGEINFO& sIMParam)
	{
		nImageInCamID=sIMParam.nImageInCamID;
		nWidth    = sIMParam.nWidth;
		nHeight   = sIMParam.nHeight;
		nChannels = sIMParam.nChannels;
		dResolutionH=sIMParam.dResolutionH;
		dResolutionV=sIMParam.dResolutionV;
		return (*this);
	}

}s_StationImageInfo;

//初始化算法系统信息
typedef struct _ALG_INIT_PARAM
{
	char     cAlgPath[DH_MAX_PATH];        //算法系统配置路径及默认参数路径
	char     cAlglogPath[DH_MAX_PATH];     //算法日志路径
	char     cAlgModePath[DH_MAX_PATH];    //算法模板路径
	list<s_StationImageInfo>    lstImageInfo;    //图像信息
	list<s_OverLapRange> lstOverLapRange; //重叠区域链表

	BOOL bIsCheckJE;//是否检测极耳
	BOOL bIsCheckTB;//是否检测涂布
	BOOL bIsCheckZB;//是否检测正背
	int  nCheckMode;//1：只测量 2：只缺陷 3：测量+缺陷

	// 添加初始化和运算符重载
	_ALG_INIT_PARAM()
	{
		memset(&cAlgModePath, 0, DH_MAX_PATH*sizeof(char));
		memset(&cAlgPath, 0, DH_MAX_PATH*sizeof(char));
		memset(&cAlglogPath, 0, DH_MAX_PATH*sizeof(char));
		bIsCheckJE=FALSE;
		bIsCheckTB=FALSE;
		bIsCheckZB=FALSE;
		nCheckMode=1;
	}
	~_ALG_INIT_PARAM()
	{
		memset(&cAlgModePath, 0, DH_MAX_PATH*sizeof(char));
		memset(&cAlgPath, 0, DH_MAX_PATH*sizeof(char));
		memset(&cAlglogPath, 0, DH_MAX_PATH*sizeof(char));
		bIsCheckJE=FALSE;
		bIsCheckTB=FALSE;
		bIsCheckZB=FALSE;
		nCheckMode=1;
	}
	_ALG_INIT_PARAM(const _ALG_INIT_PARAM& sAIP)
	{
		*this = sAIP;
	}
	_ALG_INIT_PARAM& operator=(const _ALG_INIT_PARAM& sAIParam)
	{
		memcpy(&cAlgModePath, sAIParam.cAlgModePath, DH_MAX_PATH*sizeof(char));
		memcpy(&cAlgPath, sAIParam.cAlgPath, DH_MAX_PATH*sizeof(char));
		memcpy(&cAlglogPath, sAIParam.cAlglogPath, DH_MAX_PATH*sizeof(char));
		lstImageInfo=sAIParam.lstImageInfo;
		lstOverLapRange=sAIParam.lstOverLapRange;
		bIsCheckJE=sAIParam.bIsCheckJE;
		bIsCheckTB=sAIParam.bIsCheckTB;
		bIsCheckZB=sAIParam.bIsCheckZB;
		nCheckMode=sAIParam.nCheckMode;
		return (*this);
	}
	void lst_vec_clear()
	{			
		lstImageInfo.clear();
		lstOverLapRange.clear();
	}
}s_AlgInitParam;

//图像属性结构体[大图]
typedef struct _ALG_IMAGE_INFO
{
	UINT  nImageInCamID;	//哪个相机采的图
	UINT  nFlag;			//0:黑白灰度(四个数据指针都相同指向图像首地址);
	                        //1:彩色分通道(pImageData = NULL);其他:pImageData数据区无效
	BYTE  *pImageData;      //图像数据
	BYTE  *pImageR;			//R 通道数据
	BYTE  *pImageG;			//G 通道数据
	BYTE  *pImageB;			//B 通道数据
	SIZE  sizeImage;		//输入图像宽高
	UINT  nBits;			//图像位数[8/24/32]

	// 添加初始化和运算符重载
	_ALG_IMAGE_INFO()
	{
		nImageInCamID =0;
		nFlag        = 0;
		pImageData   = 0;
		pImageR      = 0;
		pImageG      = 0;
		pImageB      = 0;
		sizeImage.cx = 0;
		sizeImage.cy = 0;
		nBits        = 0;
	}
	~_ALG_IMAGE_INFO()
	{		
	}
	_ALG_IMAGE_INFO(const _ALG_IMAGE_INFO& sAII)
	{
		*this = sAII;
	}
	_ALG_IMAGE_INFO& operator=(const _ALG_IMAGE_INFO& sAIInfo)
	{
		nImageInCamID =sAIInfo.nImageInCamID;
		nFlag      = sAIInfo.nFlag;
		pImageData = sAIInfo.pImageData;
		pImageR    = sAIInfo.pImageR;
		pImageG    = sAIInfo.pImageG;
		pImageB    = sAIInfo.pImageB;
		sizeImage  = sAIInfo.sizeImage;
		nBits      = sAIInfo.nBits;
		return (*this);
	}	
}s_AlgImageInfo;

typedef struct _ImageDetail
{
	char*   cImagePath;       //图像路径
	int     nImageInCamID;    //图像所在相机的ID
	int     nImageType;       //1小缺陷图 2大图 

	_ImageDetail()
	{
		cImagePath = NULL;
		nImageInCamID=0;
		nImageType=0;
	}
	~_ImageDetail()
	{
		cImagePath = NULL;
		nImageInCamID=0;
		nImageType=0;
	}
	_ImageDetail(const _ImageDetail& sDetail)
	{
		*this = sDetail;
	}
	_ImageDetail& operator=(const _ImageDetail& sDetail)
	{
		cImagePath = sDetail.cImagePath;
		nImageInCamID=sDetail.nImageInCamID;
		nImageType = sDetail.nImageType;
		return (*this);
	}
}s_ImageDetail;

//检测输入参数结构体
typedef struct _ALG_CHECK_INPUT_PARAM
{
	std::list<s_AlgImageInfo>   lstsAlgImageInfo;//输入图像链表
	std::vector<char> vcExpCode;	             //预期号码
	eOperateFlag      OperateFlag;               //整张操作标志
	eTrainFlag        TrainFlag;                 //整张学习状况
	BOOL              bNewVolume;                //是否是新的一卷   //临时使用该变量做增强处理的判断
	
	_ALG_CHECK_INPUT_PARAM()
	{
		vcExpCode.clear();
		bNewVolume = FALSE;
	}
	~_ALG_CHECK_INPUT_PARAM()
	{
		vcExpCode.clear();
		bNewVolume = FALSE;
	}
	_ALG_CHECK_INPUT_PARAM(const _ALG_CHECK_INPUT_PARAM& sACIP)
	{
		*this = sACIP;
	}
	_ALG_CHECK_INPUT_PARAM& operator=(const _ALG_CHECK_INPUT_PARAM& sACIParam)
	{
		lstsAlgImageInfo = sACIParam.lstsAlgImageInfo;
		vcExpCode     = sACIParam.vcExpCode;
		OperateFlag   = sACIParam.OperateFlag;
		TrainFlag     = sACIParam.TrainFlag;
		bNewVolume = sACIParam.bNewVolume;
		return (*this);
	}
	void lst_vec_clear()
	{			
		vcExpCode.clear();
		lstsAlgImageInfo.clear();
	}
}s_AlgCheckInputParam;

enum PRODUCTTYPE
{
	ContinueBattery = 1,   //连续涂布检测
	IntermitBattery = 2,   //间歇涂布检测
	SinglePiece = 3,       //单个即叠片机检测
	LeftHalfBattery=4,	  //左半极片检测
	RightHalfBattery=5,   //右半极片检测
};
/*********************************************************子算法传出参数*********************************************************/
typedef struct _ENUM_CONTROL
{
	int nindex;//枚举类型索引
	char cName[1024];//枚举类型名称
	_ENUM_CONTROL()
	{
		memset(&cName, 0, 1024*sizeof(char));
		nindex=0;
	}
	_ENUM_CONTROL(const _ENUM_CONTROL& sAII)
	{
		*this = sAII;
	}
	_ENUM_CONTROL& operator=(const _ENUM_CONTROL& sAIInfo)
	{
		memcpy(&cName, sAIInfo.cName, 1024*sizeof(char));
		nindex=sAIInfo.nindex;
		return *this;
	}

}s_EnumControl;
typedef struct _INNER_TYPE_PARAM
{
	char cParamName[DH_MAX_TEXTSIZE];//参数名称
	char cParamUnit[10];//参数单位名
	int nTypeFlag;//参数类型：0为BOOL型开关量，1为double型 2为枚举类型
	double dCurValue;//当前值
	double dMinValue;//范围最小值 
	double dMaxValue;//范围最大值
	BOOL bHaveTightNess; //是否有松紧控制
	s_EnumControl sEnum[MAX_TYPE_NAME];//下拉框记录数
	int nEnumIndex;
	double dMinStep;//最小调整幅度
	double dListValue[MAX_NUM];
	double dListError[MAX_NUM];
	int    nMeasureNum;//测量条数
	double dRecommandValue;//推荐值

	//关联控制 用于判断有高低范围时 低的不能高于高的
	char cRelationParamName[DH_MAX_TEXTSIZE]; //关联控件的ID
	BOOL bIsHighParam;   //是否是值大的参数

	_INNER_TYPE_PARAM()
	{
		memset(&cParamName, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cRelationParamName, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cParamUnit, 0, 10*sizeof(char));
		memset(dListValue,0,MAX_NUM*sizeof(double));
		memset(dListError,0,MAX_NUM*sizeof(double));
		nTypeFlag=1;//参数类型：0为BOOL型开关量，1为double型
		dCurValue=0.0;//当前值
		dMinValue=0.0;//范围最小值 
		dMaxValue=0.0;//范围最大值
		bHaveTightNess=FALSE;
		dMinStep=0.000001;//最小调整幅度
		nEnumIndex=0;
		nMeasureNum=0;
		dRecommandValue=0.0;//推荐值
		bIsHighParam=FALSE;
	}
	~_INNER_TYPE_PARAM()
	{
		memset(&cParamName, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cRelationParamName, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cParamUnit, 0, 10*sizeof(char));
		memset(dListValue,0,MAX_NUM*sizeof(double));
		memset(dListError,0,MAX_NUM*sizeof(double));
		nTypeFlag=1;//参数类型：0为BOOL型开关量，1为double型
		dCurValue=0.0;//当前值
		dMinValue=0.0;//范围最小值 
		dMaxValue=0.0;//范围最大值
		bHaveTightNess=FALSE;
		dMinStep=0.000001;//最小调整幅度
		nEnumIndex=0;
		nMeasureNum=0;
		dRecommandValue=0.0;//推荐值
		bIsHighParam=FALSE;
	}
	_INNER_TYPE_PARAM(const _INNER_TYPE_PARAM& sAII)
	{
		*this = sAII;
	}
	_INNER_TYPE_PARAM& operator=(const _INNER_TYPE_PARAM& sAIInfo)
	{
		memcpy(&cParamName, sAIInfo.cParamName, DH_MAX_TEXTSIZE*sizeof(char));
		memcpy(&cRelationParamName, sAIInfo.cRelationParamName, DH_MAX_TEXTSIZE*sizeof(char));
		memcpy(&cParamUnit, sAIInfo.cParamUnit, 10*sizeof(char));
		memcpy(&sEnum, sAIInfo.sEnum, MAX_TYPE_NAME*sizeof(s_EnumControl));
		memcpy(&dListValue,sAIInfo.dListValue,MAX_NUM*sizeof(double));
		memcpy(&dListError,sAIInfo.dListError,MAX_NUM*sizeof(double));
		nTypeFlag=sAIInfo.nTypeFlag;//参数类型：0为BOOL型开关量，1为double型
		nEnumIndex=sAIInfo.nEnumIndex;
		nMeasureNum=sAIInfo.nMeasureNum;
		bHaveTightNess=sAIInfo.bHaveTightNess;
		dCurValue=sAIInfo.dCurValue;//当前值
		dMinValue=sAIInfo.dMinValue;//范围最小值 
		dMaxValue=sAIInfo.dMaxValue;//范围最大值
		dMinStep=sAIInfo.dMinStep;//最小调整幅度	
		dRecommandValue=sAIInfo.dRecommandValue;//推荐值
		bIsHighParam=sAIInfo.bIsHighParam;
		return *this;
	}
	BOOL operator==(const _INNER_TYPE_PARAM& sAIInfo)
	{
		BOOL bFlag = FALSE;
		if (nTypeFlag==sAIInfo.nTypeFlag
			&&dCurValue==sAIInfo.dCurValue
			&&dMinValue==sAIInfo.dMinValue
			&&dMaxValue==sAIInfo.dMaxValue
			&&dMinStep==sAIInfo.dMinStep)
		{
			CString strSrc,strDst;
			strSrc.Format("%s",cParamName);
			strDst.Format("%s",sAIInfo.cParamName);
			if (strSrc==strDst)
			{
				strDst.Format("%s",sAIInfo.cParamUnit);
				strSrc.Format("%s",cParamUnit);
				if (strSrc==strDst)
				{
					bFlag = TRUE;
				}
			}
		}
		return bFlag;
	}
}s_InnerTypeParam;
//每种类型参数
typedef struct _TYPE_CHECK_PARAM
{
	UINT nInnerTypeID;//参数类型编号
	char cInnerTypeName[DH_MAX_TEXTSIZE];//参数类型名称
	std::list<s_InnerTypeParam> lstInnerTypeParam;	//该类型下，所有需要调整的参数链表
	_TYPE_CHECK_PARAM()
	{
		nInnerTypeID = 0;
		memset(&cInnerTypeName, 0, DH_MAX_TEXTSIZE*sizeof(char));
		lstInnerTypeParam.clear();
	}
	~_TYPE_CHECK_PARAM()
	{
		lstInnerTypeParam.clear();
	}
	_TYPE_CHECK_PARAM(const _TYPE_CHECK_PARAM& sAII)
	{
		*this = sAII;
	}
	_TYPE_CHECK_PARAM& operator=(const _TYPE_CHECK_PARAM& sAIInfo)
	{
		lstInnerTypeParam = sAIInfo.lstInnerTypeParam;
		nInnerTypeID = sAIInfo.nInnerTypeID;
		memcpy(&cInnerTypeName, sAIInfo.cInnerTypeName, DH_MAX_TEXTSIZE*sizeof(char));
		return *this;
	}
	BOOL operator==(const _TYPE_CHECK_PARAM& sAIInfo)
	{
		BOOL bFlag = TRUE;
		if (nInnerTypeID==sAIInfo.nInnerTypeID
			&&lstInnerTypeParam.size()==sAIInfo.lstInnerTypeParam.size()
			&&lstInnerTypeParam.size()>0)
		{
			std::list<s_InnerTypeParam>::iterator it, itEnd;
			std::list<s_InnerTypeParam>::const_iterator itAI;
			it = lstInnerTypeParam.begin();
			itEnd = lstInnerTypeParam.end();
			itAI = sAIInfo.lstInnerTypeParam.begin();
			for (; it != itEnd; ++it,++itAI)
			{
				if (*it==*itAI)
				{
					;
				}
				else
				{
					bFlag= FALSE;
				}
			}				

		}
		else
		{
			bFlag = FALSE;
		}
		return bFlag;
	}
	void lst_vec_clear()
	{
		if (lstInnerTypeParam.size()>0)
		{			
			lstInnerTypeParam.clear();			
		}
	}
}s_TypeCheckParam;

typedef struct _ALG_CHECK_PARAM
{
	UINT nAlgorithmTypeID;							//大算法类型号
	std::list<s_TypeCheckParam> lstTypeCheckParam;	//该大算法类型下，所有参数链表

	_ALG_CHECK_PARAM()
	{
		nAlgorithmTypeID = 0;
		lstTypeCheckParam.clear();
	}
	~_ALG_CHECK_PARAM()
	{
		lstTypeCheckParam.clear();
	}
	_ALG_CHECK_PARAM(const _ALG_CHECK_PARAM& sAII)
	{
		*this = sAII;
	}
	_ALG_CHECK_PARAM& operator=(const _ALG_CHECK_PARAM& sAIInfo)
	{
		lstTypeCheckParam = sAIInfo.lstTypeCheckParam;
		nAlgorithmTypeID = sAIInfo.nAlgorithmTypeID;
		return *this;
	}
	BOOL operator==(const _ALG_CHECK_PARAM& sAIInfo)
	{
		BOOL bFlag=TRUE;
		if (nAlgorithmTypeID==sAIInfo.nAlgorithmTypeID
			&&lstTypeCheckParam.size()==sAIInfo.lstTypeCheckParam.size()
			&&lstTypeCheckParam.size()>0)
		{
			std::list<s_TypeCheckParam>::iterator it, itEnd;
			std::list<s_TypeCheckParam>::const_iterator itAI;
			it = lstTypeCheckParam.begin();
			itEnd = lstTypeCheckParam.end();
			itAI = sAIInfo.lstTypeCheckParam.begin();
			for (; it != itEnd; ++it,++itAI)
			{
				if (*it==*itAI)
				{
					;
				}
				else
				{
					bFlag= FALSE;
				}
			}				

		}
		else
		{
			bFlag = FALSE;
		}
		return bFlag;
	}
	void lst_vec_clear()
	{
		if (lstTypeCheckParam.size()>0)
		{
			std::list<s_TypeCheckParam>::iterator it, itEnd;
			it = lstTypeCheckParam.begin();
			itEnd = lstTypeCheckParam.end();
			for (; it != itEnd; ++it)
			{
				it->lst_vec_clear();
			}
			lstTypeCheckParam.clear();			
		}
	}
}s_ALGCheckParam;

typedef struct _CHECK_PARAMS
{
	std::list<s_ALGCheckParam> lstAlgCheckParam;	//所有算法参数链表
	_CHECK_PARAMS()
	{
		lstAlgCheckParam.clear();
	}
	~_CHECK_PARAMS()
	{
		lstAlgCheckParam.clear();
	}
	_CHECK_PARAMS(const _CHECK_PARAMS& sAII)
	{
		*this = sAII;
	}
	_CHECK_PARAMS& operator=(const _CHECK_PARAMS& sAIInfo)
	{
		lstAlgCheckParam = sAIInfo.lstAlgCheckParam;
		return *this;
	}
	void lst_vec_clear()
	{
		if (lstAlgCheckParam.size()>0)
		{
			std::list<s_ALGCheckParam>::iterator it, itEnd;
			it = lstAlgCheckParam.begin();
			itEnd = lstAlgCheckParam.end();
			for (; it != itEnd; ++it)
			{
				it->lst_vec_clear();
			}
			lstAlgCheckParam.clear();			
		}
	}
}s_CheckParams;
/*********************************************************算法标准参数输入结构体***************************************************/
//极耳输入结构体
typedef struct _EarCheckParam
{
	//产品相关
	PRODUCTTYPE         emProductType;								//叠片机、连续涂布或间歇涂布                   
	BOOL                bHasPottery;                                //是否有陶瓷即边胶
	int					nCheckType;                                 //1：只测量 2：只缺陷 3：测量+缺陷

	vector<s_ParamData>  vecParamData;								 //极耳参数		
	vector<s_ParamData>  vecEarDistP;                                //极耳之间的间距P和容忍度

	/********************************************参数解析***********************************************
	个数9 ;规则极耳
	nParamIndex=0：涂布宽度w
	nParamIndex=1：整个宽度含极耳W
	nParamIndex=2：极耳宽度T
	nParamIndex=3：极耳高度S
	nParamIndex=4：Mark孔之间的距离L
	nParamIndex=5：上Mark孔与第一个极耳之间的距离DT
	nParamIndex=6：下Mark孔与最后一个极耳之间的距离DB
	nParamIndex=7：Mark孔高度Y
	nParamIndex=8：Mark孔宽度X
	***************************************************************************************************/

	_EarCheckParam()
	{
		emProductType = ContinueBattery;
		bHasPottery = FALSE;
		nCheckType = 0;
		vecParamData.clear();

	}
	~_EarCheckParam()
	{
		emProductType = ContinueBattery;
		bHasPottery = FALSE;
		nCheckType = 0;
		vecParamData.clear();

	}
	_EarCheckParam(const _EarCheckParam& sCD)
	{
		*this = sCD;
	}
	_EarCheckParam& operator=(const _EarCheckParam& sCD)
	{
		emProductType = sCD.emProductType;
		bHasPottery = sCD.bHasPottery;
		nCheckType = sCD.nCheckType;
		vecParamData=sCD.vecParamData;
		return (*this);
	}
}s_EarCheckParam;

typedef struct _CoatCheckParam
{
	//产品相关
	PRODUCTTYPE         emProductType;								//连续涂布 间歇涂布、叠片机、左半极片、右半极片                  
	BOOL                bHasPottery;                                //是否有陶瓷即边胶
	int					nCheckType;                                 //1：只测量 2：只缺陷 3：测量+缺陷
	
	//测量相关
	vector<s_ParamData> vecParamData;								//涂布的所有测量参数

	/********************************************参数解析***********************************************
	x: 分切条数

	1:连续涂布无陶瓷
		个数：2*x+2
		nParamIndex=0：整个涂布的宽度W
		nParamIndex=1-(x+1)：基材nParamIndex的宽度w_(nParamIndex)
		nParamIndex=(x+2)-(2*x+2)：涂布nParamIndex-(x+2)的宽度W_(nParamIndex-(x+2))

	2：连续涂布有陶瓷
		个数：4*x+2
		nParamIndex=0：整个涂布宽度W
		nParamIndex=1-(x+1)：基材nParamIndex宽度w_nParamIndex
		nParamIndex=(x+2)-(2*x+2)： 涂布nParamIndex-(x+1)的宽度W_(nParamIndex-(x+1))
		nParamIndex=(2x+3)-(3*x+2)：左陶瓷nParamIndex-(2*x+2)的宽度D_(nParamIndex-(2*x+2))
		nParamIndex=(3x+3)-(4*x+2)： 右陶瓷nParamIndex-(3*x+2)的宽度d_(nParamIndex-(3*x+2))

	3：间歇涂布无陶瓷
		个数：2*x+4
		nParamIndex=0：间歇高度H1
		nParamIndex=1：涂布高度H2
		nParamIndex=2-(x+2)：基材nParamIndex-1的宽度w_(nParamIndex-1)
		nParamIndex=(x+3)-(2*x+2)：涂布nParamIndex-(x+2)的宽度W_(nParamIndex-(x+2))
		nParamIndex=2*x+3：整个涂布宽度W

	4：间歇涂布有陶瓷
		个数：4*x+4
		nParamIndex=0：间歇高度H1
		nParamIndex=1：涂布高度H2
		nParamIndex=2-(x+2)：基材nParamIndex-1的宽度w_(nParamIndex-1)
		nParamIndex=(x+3)-(2*x+2)：涂布nParamIndex-(x+2)的宽度W_
		nParamIndex=2*x+3：整个涂布宽度W
		nParamIndex=(2*x+4)-(3*x+3)：左陶瓷nParamIndex-(2*x+3)的宽度D_(nParamIndex-(2*x+3))
		nParamIndex=(3*x+4)-(4*x+3)：右陶瓷nParamIndex-(3*x+3)的宽度d_(nParamIndex-(3*x+3))

	5：左半极片无陶瓷
		个数：2*x+1
		nParamIndex=0：整个涂布宽度W
		nParamIndex=1-x：基材nParamIndex的宽度w_nParamIndex
		nParamIndex=(x+1)-2*x：涂布nParamIndex-x的宽度W_(nParamIndex-x)

	6：左半极片有陶瓷
		个数：4*x
		nParamIndex=0：整个涂布宽度W
		nParamIndex=1-x：基材nParamIndex的宽度w_nParamIndex
		nParamIndex=(x+1)-2*x：涂布nParamIndex-x的宽度W_(nParamIndex-x)
		nParamIndex=(2*x+1)-(3*x-1)：左陶瓷nParamIndex-(2*x+3)的宽度D_(nParamIndex-(2*x))
		nParamIndex=(3*x)-(4*x-1)：右陶瓷nParamIndex-(3*x-1)的宽度d_(nParamIndex-(3*x-1))

	7：右半极片无陶瓷
		个数：2*x+1
		nParamIndex=0：整个涂布宽度W
		nParamIndex=1-x：基材nParamIndex的宽度w_nParamIndex
		nParamIndex=(x+1)-2*x：涂布nParamIndex-x的宽度W_(nParamIndex-x)

	8：右半极片有陶瓷
		个数：4*x
		nParamIndex=0：整个涂布宽度W
		nParamIndex=1-x：基材nParamIndex的宽度w_nParamIndex
		nParamIndex=(x+1)-2*x：涂布nParamIndex-x的宽度W_(nParamIndex-x)
		nParamIndex=(2*x+1)-(3*x)：左陶瓷nParamIndex-(2*x+3)的宽度D_(nParamIndex-(2*x))
		nParamIndex=(3*x+1)-(4*x-1)：右陶瓷nParamIndex-(3*x-1)的宽度d_(nParamIndex-3*x))
	***************************************************************************************************/

	_CoatCheckParam()
	{
		emProductType=ContinueBattery;
		bHasPottery=FALSE;
		nCheckType=0;
		vecParamData.clear();
	}
	~_CoatCheckParam()
	{
		emProductType=ContinueBattery;
		bHasPottery=FALSE;
		nCheckType=0;

		vecParamData.clear();
	}
	_CoatCheckParam(const _CoatCheckParam& sCoat)
	{
		*this = sCoat;
	}
	_CoatCheckParam& operator=(const _CoatCheckParam& sCoat)
	{
		emProductType=sCoat.emProductType;
		bHasPottery=sCoat.bHasPottery;
		nCheckType =sCoat.nCheckType;
		vecParamData=sCoat.vecParamData;
		return (*this);
	}
}s_CoatCheckParam;
typedef struct _ZBParam
{
	//个数1；正背对齐 nParamIndex=0: D
	vector<s_ParamData> vecParamData;
	_ZBParam()
	{
		vecParamData.clear();
	}
	~_ZBParam()
	{
		vecParamData.clear();
	}
	_ZBParam(const _ZBParam& sZB)
	{
		*this =sZB;
	}
	_ZBParam& operator=(const _ZBParam& sZB)
	{
		vecParamData=sZB.vecParamData;
		return *this;
	}
}s_ZBParam;

typedef struct _D1Param
{
	//个数1；极耳切多情况  nParamIndex=0 切多D值容忍度
	vector<s_ParamData> vecParamData;
	_D1Param()
	{
		vecParamData.clear();
	}
	~_D1Param()
	{
		vecParamData.clear();
	}
	_D1Param(const _D1Param& sZB)
	{
		*this =sZB;
	}
	_D1Param& operator=(const _D1Param& sZB)
	{
		vecParamData=sZB.vecParamData;
		return *this;
	}
}s_D1Param;

typedef struct _D2Param
{
	//解析参数
	//个数1；极耳切少情况   nParamIndex=0 切少D值容忍度

	vector<s_ParamData> vecParamData;
	_D2Param()
	{
		vecParamData.clear();
	}
	~_D2Param()
	{
		vecParamData.clear();
	}
	_D2Param(const _D2Param& sZB)
	{
		*this =sZB;
	}
	_D2Param& operator=(const _D2Param& sZB)
	{
		vecParamData=sZB.vecParamData;
		return *this;
	}
}s_D2Param;

typedef struct _DTCParam
{
	//解析参数
	//个数1；陶瓷极耳   nParamIndex=0 陶瓷D值容忍度
	vector<s_ParamData> vecParamData;

	_DTCParam()
	{
		vecParamData.clear();
	}
	~_DTCParam()
	{
		vecParamData.clear();
	}
	_DTCParam(const _DTCParam& sZB)
	{
		*this =sZB;
	}
	_DTCParam& operator=(const _DTCParam& sZB)
	{
		vecParamData=sZB.vecParamData;
		return *this;
	}
}s_DTCParam;

//测量的标准参数
typedef struct _STAND_PARAM
{
	int nSplitNum;
	s_EarCheckParam  sEarCheckParam;						//极耳模版的标准参数
	s_CoatCheckParam sCoatCheckParam;						//涂布模版的标准参数
	s_ZBParam        sZBParam;								//正背模版参数
	s_DTCParam       sDTCParam;								//陶瓷D值参数
	s_D1Param		 sD1Param;								//极耳D1值参数
	s_D2Param		 sD2Param;								//极耳D2值参数

	_STAND_PARAM()
	{
		nSplitNum=0;
	}
	~_STAND_PARAM()
	{
		nSplitNum=0;
	}
	_STAND_PARAM(const _STAND_PARAM& sSTD)
	{
		*this=sSTD;
	}
	_STAND_PARAM& operator=(const _STAND_PARAM& sSTD)
	{
		nSplitNum=sSTD.nSplitNum;
		sEarCheckParam=sSTD.sEarCheckParam;
		sCoatCheckParam=sSTD.sCoatCheckParam;
		sZBParam=sSTD.sZBParam;
		sDTCParam=sSTD.sDTCParam;
		sD1Param=sSTD.sD1Param;
		sD2Param=sSTD.sD2Param;
		return *this;
	}
}s_StandParam;
/**********************************************************工位模版信息结构体******************************************************/
typedef struct _WORKSTATION_TEMPLETE
{
	int nWorkStationID;										//工位编号
	vector<int> vecCamID;									//工位相机列表
	s_CheckParams    sCheckParams;							//工位算法的检测参数
	s_StandParam     sStandParam;							//工位的标准参数
	double           dWidth;								//材料的宽度
	_WORKSTATION_TEMPLETE()
	{
		nWorkStationID=0;
		vecCamID.clear();
	}
	~_WORKSTATION_TEMPLETE()
	{
		nWorkStationID=0;
		vecCamID.clear();
	}
	_WORKSTATION_TEMPLETE(const _WORKSTATION_TEMPLETE& sWST)
	{
		*this=sWST;
	}
	_WORKSTATION_TEMPLETE& operator=(const _WORKSTATION_TEMPLETE& sWST)
	{
		nWorkStationID=sWST.nWorkStationID;
		vecCamID=sWST.vecCamID;
		sCheckParams=sWST.sCheckParams;
		sStandParam=sWST.sStandParam;
		dWidth=sWST.dWidth;
		return *this;
	}
}s_WorkStation_Templete;
/*********************************************************算法检测结果返回*****************************************************/
typedef struct _ERRROI
{
	double dRow;
	double dColStart;
	double dColEnd;
	_ERRROI()
	{
		dRow = 0.0f;
		dColStart = 0.0f;
		dColEnd = 0.0f;
	}
	~_ERRROI()
	{
		dRow = 0.0f;
		dColStart = 0.0f;
		dColEnd = 0.0f;
	}
	_ERRROI(const _ERRROI& sER)
	{
		*this = sER;
	}
	_ERRROI& operator=(const _ERRROI& sER)
	{
		dRow = sER.dRow;
		dColStart = sER.dColStart;
		dColEnd = sER.dColEnd;
		return (*this);
	}
}s_ErrRoi;

typedef struct _ResultData
{
	double  dValue;         //mm为单位
	double	dValuePixel;    //像素为单位
	int     nMapIndex;      //参数索引 

	_ResultData()
	{
		dValue = 0.0f;
		dValuePixel=0;
		nMapIndex=0;
	}
	~_ResultData()
	{
		dValue = 0.0f;
		dValuePixel=0;
		nMapIndex=0;
	}
	_ResultData(const _ResultData& sRst)
	{
		*this = sRst;
	}
	_ResultData& operator=(const _ResultData& sRst)
	{
		dValue = sRst.dValue;
		dValuePixel=sRst.dValuePixel;
		nMapIndex = sRst.nMapIndex;
		return (*this);
	}
}s_ResultData;
//单个极耳的测量结果
typedef struct _EAR_MEASUREINFO
{	
	int  		 nID;      				//极耳的ID（当前成品）
	s_ResultData sResultWidth;			//极耳宽度
	s_ResultData sResultHeight;			//极耳高度
	s_ResultData sResultD1;				//边缘铜箔或陶瓷的D值
	s_ResultData sResultD2;				//边缘涂布的D值
               
	CRect        rcRect;                //极耳的位置
	std::vector<s_ErrRoi> vecErrRoi;    //游程编码的区域

	_EAR_MEASUREINFO()
	{
		Reset();
	}
	~_EAR_MEASUREINFO()
	{
		Reset();		
	}
	_EAR_MEASUREINFO(const _EAR_MEASUREINFO& sMI)
	{
		*this = sMI;
	}
	_EAR_MEASUREINFO& operator=(const _EAR_MEASUREINFO& SMI)
	{
		nID = SMI.nID;
		sResultWidth = SMI.sResultWidth;
		sResultHeight = SMI.sResultHeight;
		sResultD1 = SMI.sResultD1;
		sResultD2 = SMI.sResultD2;
		rcRect = SMI.rcRect;
		vecErrRoi=SMI.vecErrRoi;
		return(*this);
	}
	void Reset()
	{
		nID = -1;
		SetRect(&rcRect, 0, 0, 0, 0);
		vecErrRoi.clear();
	}
}s_sEarMeasureInfo;
//单个帽孔的测量结果
typedef struct _MASKHOLE_MEASUREINFO
{	
	int  		  nID;      			 //帽孔的ID（当前成品，左上、右上、左下、右下）
	s_ResultData  sResultWidth;			 //帽孔宽度
	s_ResultData  sResultHeight;		 //帽孔高度		 
	CRect         rcRect;                //帽孔的位置
	std::vector<s_ErrRoi> vecErrRoi;    //游程编码的区域

	_MASKHOLE_MEASUREINFO()
	{
		nID = 0;
		SetRect(&rcRect, 0, 0, 0, 0);
		vecErrRoi.clear();
	}
	~_MASKHOLE_MEASUREINFO()
	{
		nID = 0;
		SetRect(&rcRect, 0, 0, 0, 0);
		vecErrRoi.clear();
	}
	_MASKHOLE_MEASUREINFO(const _MASKHOLE_MEASUREINFO& sMI)
	{
		*this = sMI;
	}
	_MASKHOLE_MEASUREINFO& operator=(const _MASKHOLE_MEASUREINFO& sMI)
	{
		nID = sMI.nID;
		sResultWidth = sMI.sResultWidth;
		sResultHeight = sMI.sResultHeight;
		rcRect = sMI.rcRect;
		vecErrRoi=sMI.vecErrRoi;
		return(*this);
	}
}s_sMasKMeasureInfo;
typedef struct _UnitValue
{
	int     nID;
	double dValue;

	_UnitValue()
	{
		nID=0;
	}

	~_UnitValue()
	{
		nID=0;
		dValue=0;
	}

	_UnitValue(const _UnitValue& suv)
	{
		*this = suv;
	}

	_UnitValue operator=(const _UnitValue& suv)
	{
		nID=suv.nID;
		dValue=suv.dValue;
		return(*this);
	}

}s_UnitValue;
//涂布的单元测量结果
typedef struct _SINGLEMEASURE
{
	double       dValue; 			    //极片的宽度值,mm为单位
	double		 dValuePixel;			//像素为单位
	int          nStartLine;            //极片的起始行
	int          nEndLine;              //极片的终止行
	_SINGLEMEASURE()
	{
		dValue = 0.0f;
		dValuePixel=0.0f;
		nStartLine = 0;
		nEndLine = 0;
	}
	~_SINGLEMEASURE()
	{
		dValue = 0.0f;
		dValuePixel=0.0f;
		nStartLine = 0;
		nEndLine = 0;
	}
	_SINGLEMEASURE(const _SINGLEMEASURE& sMI)
	{
		*this = sMI;
	}
	_SINGLEMEASURE& operator=(const _SINGLEMEASURE& sMI)
	{
		dValue = sMI.dValue;
		dValuePixel=sMI.dValuePixel;
		nStartLine = sMI.nStartLine;
		nEndLine = sMI.nEndLine;
		return(*this);
	}
}s_SingleMeasure;
//单个分切涂布的测量结果
typedef struct _SPLITELECTRODE
{	
	int		nMeasureType;							//宽度测量类型：1极片 2基材 3陶瓷
	double  dStartEdge;                             //毫米单位 分切涂布的左边缘/上边缘-正背对齐用
	double  dEndEdge;                               //毫米单位 分切涂布的右边缘/下边缘

	double  dStartEdgePixel;                        //像素单位 分切涂布的左边缘/上边缘-正背对齐用
	double  dEndEdgePixel;                          //像素单位 分切涂布的右边缘/下边缘
	std::vector<s_ErrRoi> vecErrRoi;				//游程编码的区域
	vector<s_SingleMeasure> vecSMeaureRst;		    //涂布宽度测量结果
	vector<int>vecCameraID;							//单个涂布所在的相机ID
	int		nMapIndex;								//该结果对应的示意图的参数索引
	_SPLITELECTRODE()
	{
		nMeasureType=0;
		dStartEdge = 0;
		dEndEdge = 0;
		dStartEdgePixel =0;
		dEndEdgePixel = 0;
		nMapIndex=0;
		vecErrRoi.clear();
		vecSMeaureRst.clear();
		vecCameraID.clear();
	}
	~_SPLITELECTRODE()
	{
		nMeasureType=0;
		dStartEdge = 0;
		dEndEdge = 0;
		dStartEdgePixel =0;
		dEndEdgePixel = 0;
		nMapIndex=0;
		vecErrRoi.clear();
		vecSMeaureRst.clear();
		vecCameraID.clear();
	}
	_SPLITELECTRODE(const _SPLITELECTRODE& sMI)
	{
		*this = sMI;
	}
	_SPLITELECTRODE& operator=(const _SPLITELECTRODE& sMI)
	{
		nMeasureType=sMI.nMeasureType;
		dStartEdge = sMI.dStartEdge;
		dEndEdge = sMI.dEndEdge;
		dStartEdgePixel =sMI.dStartEdgePixel;
		dEndEdgePixel = sMI.dEndEdgePixel;
		vecErrRoi= sMI.vecErrRoi; 
		nMapIndex=sMI.nMapIndex;
		vecSMeaureRst = sMI.vecSMeaureRst;
		vecCameraID = sMI.vecCameraID;
		return(*this);
	}
}s_sSplitElectrode;
typedef struct _MEASUREINFO
{
	vector<s_sEarMeasureInfo>vecLEarMeasureInfo;  		//左极耳的测量结果
	vector<s_sEarMeasureInfo>vecREarMeasureInfo;  		//右极耳的测量结果 
	vector<s_sMasKMeasureInfo>vecMaskMeasureInfo; 		//帽孔的测量结果
	vector<double>vecEarDiff;                      		//左右极耳的宽度差
	vector<s_UnitValue>vecLEarPValue;                   //左极耳的P值
	vector<s_UnitValue>vecREarPValue;                   //右极耳的P值
	vector<s_ResultData>vecMaskToEar;                    //帽孔到极耳的距离
	vector<s_sSplitElectrode>vecElectrodeMeasureInfo;  	//涂布的测量结果

	vector<s_ResultData> vecZBMeasureInfo;				//正背边缘测量结果

	s_ResultData sResultIntermitCoatHeight;				//间歇涂布的高度
	s_ResultData sResultIntermitBaseHeight;				//间歇涂布间歇的高度
	s_ResultData sResultdProductLength;					//产品总长度
	
	_MEASUREINFO()
	{
		Reset();
	}
	~_MEASUREINFO()
	{
		Reset();
	}
	_MEASUREINFO(const _MEASUREINFO& sMI)
	{
		*this = sMI;
	}
	_MEASUREINFO& operator=(const _MEASUREINFO& sMI)
	{
		vecLEarMeasureInfo =  sMI.vecLEarMeasureInfo;
		vecREarMeasureInfo = sMI.vecREarMeasureInfo;
		vecEarDiff = sMI.vecEarDiff;
		vecMaskMeasureInfo = sMI.vecMaskMeasureInfo;
		vecLEarPValue = sMI.vecLEarPValue;
		vecREarPValue = sMI.vecREarPValue;
		vecMaskToEar = sMI.vecMaskToEar;
		vecZBMeasureInfo=sMI.vecZBMeasureInfo;
		vecElectrodeMeasureInfo = sMI.vecElectrodeMeasureInfo;
		sResultIntermitCoatHeight = sMI.sResultIntermitCoatHeight;
		sResultIntermitBaseHeight = sMI.sResultIntermitBaseHeight;
		sResultdProductLength = sMI.sResultdProductLength;
		return(*this);
	}
	void Reset()
	{
		vecLEarMeasureInfo.clear();
		vecREarMeasureInfo.clear();
		vecEarDiff.clear();
		vecMaskMeasureInfo.clear();
		vecLEarPValue.clear();
		vecREarPValue.clear();
		vecMaskToEar.clear();
		vecZBMeasureInfo.clear();
		vecElectrodeMeasureInfo.clear();
	}
}s_MeasureInfo;
//错误信息
typedef struct _ERRORINFO
{
	UINT   nROIIndex;								//ROI序号
	UINT   nAlgType;                                //算法类型编号
	UINT   nInnerTypeID;							//每个大算法下的小算法编号

	BYTE   bytErrorType;							//错误类型编号
	BYTE   bytErrorGrade;							//错误级别
	char   cErrorDescription[DH_MAX_TEXTSIZE];		//错误描述

	double   dArea;									//面积值   
	double   dRa;									//缺陷的长轴长
	double   dRb;									//缺陷的短轴长
	RECT  RectErrorModel;							//错误区域（在模版图像中位置）
	RECT  RectErrorReg;								//错误区域（在实时采集图像中位置）
	std::vector<s_ErrRoi> vecErrRoi;				//游程编码的区域
	std::vector<char> vcCheckResultCode;			//识别号码
	int nErrIDInSplit;								//缺陷在分切区域的编号
	char   cResvered[256];							//保留
	UINT   nResvered[10];							//保留

	// 添加初始化和运算符重载
	_ERRORINFO()
	{
		nAlgType      = 0;
		nInnerTypeID  = 0;
		nROIIndex     = 0;
		bytErrorType  = 0;
		bytErrorGrade = 0;						
		dArea		  = 0;
		dRa			  = 0;
		dRb			  = 0;
		
		nErrIDInSplit = 0;
		SetRect(&RectErrorModel, 0, 0, 0, 0);
		SetRect(&RectErrorReg, 0, 0, 0, 0);
		vecErrRoi.clear();
		memset(&cErrorDescription, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cResvered, 0, 256*sizeof(char));
		memset(&nResvered, 0, 10*sizeof(UINT));

		if (vcCheckResultCode.size()>0)
		{
			vcCheckResultCode.clear();
		}
	}
	~_ERRORINFO()
	{
		nAlgType      = 0;
		nInnerTypeID  = 0;
		nROIIndex     = 0;
		bytErrorType  = 0;
		bytErrorGrade = 0;					
		dArea		  = 0;
		dRa			  = 0;
		dRb			  = 0;
		nErrIDInSplit = 0;
		SetRect(&RectErrorModel, 0, 0, 0, 0);
		SetRect(&RectErrorReg, 0, 0, 0, 0);
		vecErrRoi.clear();
		memset(&cErrorDescription, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&cResvered, 0,256*sizeof(char));
		memset(&nResvered, 0, 10*sizeof(UINT));


		if (vcCheckResultCode.size()>0)
		{
			vcCheckResultCode.clear();
		}
	}
	_ERRORINFO(const _ERRORINFO& sEI)
	{
		*this = sEI;
	}
	_ERRORINFO& operator=(const _ERRORINFO& sEInfo)
	{
		nAlgType          = sEInfo.nAlgType;
		nInnerTypeID      = sEInfo.nInnerTypeID;
		nROIIndex         = sEInfo.nROIIndex;
		bytErrorType      = sEInfo.bytErrorType;
		bytErrorGrade     = sEInfo.bytErrorGrade;
		dArea             = sEInfo.dArea;
		
		dRa				  = sEInfo.dRa;
		dRb				  = sEInfo.dRb;
		RectErrorModel    = sEInfo.RectErrorModel;
		RectErrorReg      = sEInfo.RectErrorReg;
		vecErrRoi		  = sEInfo.vecErrRoi;
		vcCheckResultCode = sEInfo.vcCheckResultCode;
		nErrIDInSplit	  = sEInfo.nErrIDInSplit;

		memcpy(&cErrorDescription, sEInfo.cErrorDescription, DH_MAX_NAMESIZE*sizeof(char));
		memcpy(&cResvered, sEInfo.cResvered, 256*sizeof(char));
		memcpy(&nResvered, sEInfo.nResvered, 10*sizeof(UINT));
		return (*this);
	}
	bool operator<(const _ERRORINFO& sEInfo)const
	{   
		return (nROIIndex < sEInfo.nROIIndex); 
	}
	bool operator>(const _ERRORINFO& sEInfo)const
	{   
		return (bytErrorType > sEInfo.bytErrorType); 
	}
	void lst_vec_clear()
	{
		if (vcCheckResultCode.size() > 0)
		{
			vcCheckResultCode.clear();
		}
	}

} s_sErrorInfo;
typedef struct _CHECK_RESULT
{	
	UINT          nErrorCount;	       		 //结果向量有效个数（最大个数从配置文件获取）
	s_MeasureInfo sMeasureInfo;              //测量结果信息链表
	std::list<s_sErrorInfo> lstErrorInfo;	 //错误结果信息链表
	vector<double>	vecSplitPos;             //分切位置
	double dWidth;                           //材料宽度
	_CHECK_RESULT()
	{
		nErrorCount = 0;
		sMeasureInfo.Reset();
		lstErrorInfo.clear();
		dWidth=0;
	}
	~_CHECK_RESULT()
	{
		nErrorCount = 0;
		sMeasureInfo.Reset();
		lstErrorInfo.clear();
		vecSplitPos.clear();
		dWidth=0;
	}
	_CHECK_RESULT(const _CHECK_RESULT& sSCCR)
	{
		*this = sSCCR;
	}
	_CHECK_RESULT& operator=(const _CHECK_RESULT&sSCCResult)
	{
		nErrorCount = sSCCResult.nErrorCount;
		sMeasureInfo = sSCCResult.sMeasureInfo;
		lstErrorInfo = sSCCResult.lstErrorInfo;
		vecSplitPos = sSCCResult.vecSplitPos;
		dWidth      = sSCCResult.dWidth;
		return (*this);
	}
	void lst_vec_clear()
	{	
		nErrorCount = 0;
		if (lstErrorInfo.size() > 0)
		{
			std::list<s_sErrorInfo>::iterator itsEI, itsEIEnd;
			itsEI    = lstErrorInfo.begin();
			itsEIEnd = lstErrorInfo.end();
			for (; itsEI != itsEIEnd; ++itsEI)
			{
				itsEI->lst_vec_clear();		
			}
			lstErrorInfo.clear();
		}
		sMeasureInfo.Reset();
		vecSplitPos.clear();
	}
	_CHECK_RESULT& sort_by_roiID()
	{
		stable_sort(lstErrorInfo.begin(), lstErrorInfo.end(),less<s_sErrorInfo>());
		return (*this);
	}
}s_CheckResult;
//算法输出结构体
typedef  struct _ALG_CHECK_OUTPUT_PARAM
{
	s_CheckResult    sCheckResult;				//检测结果信息链表
	s_AlgImageInfo   sAlgImageInfo;				//拼好的工位大图数据
	eTrainResultFlag TrainResultFlag;           //学习是否成功标志

	// 添加初始化和运算符重载
	_ALG_CHECK_OUTPUT_PARAM()
	{
		
	}
	~_ALG_CHECK_OUTPUT_PARAM()
	{
		
	}
	_ALG_CHECK_OUTPUT_PARAM(const _ALG_CHECK_OUTPUT_PARAM& sACOP)
	{
		*this = sACOP;
	}
	_ALG_CHECK_OUTPUT_PARAM& operator=(const _ALG_CHECK_OUTPUT_PARAM& sACOParam)
	{
		sCheckResult    = sACOParam.sCheckResult;
		TrainResultFlag = sACOParam.TrainResultFlag;
		sAlgImageInfo = sACOParam.sAlgImageInfo;
		return (*this);
	}
	void lst_vec_clear()
	{
		sCheckResult.lst_vec_clear();
	}

}s_AlgCheckOutputParam;

//函数返回类型  0为正常，1－－N为自己定义的类型
typedef struct _STATUS
{
	UINT nErrorType;		              //返回函数状态 0:正常 1:异常
	char chErrorInfo[DH_MAX_TEXTSIZE];	  //状态描述
	char chErrorContext[DH_MAX_TEXTSIZE]; //详细信息

	//////////////////////////////////////////////////////////////////////////
	_STATUS()
	{
		nErrorType = 0;

		memset(&chErrorInfo, 0, DH_MAX_TEXTSIZE*sizeof(char));
		memset(&chErrorContext, 0, DH_MAX_TEXTSIZE*sizeof(char));
	}
	_STATUS(const _STATUS& sS)
	{
		*this = sS;
	}
	_STATUS& operator=(const _STATUS& sStatus)
	{
		nErrorType = sStatus.nErrorType;

		memcpy(&chErrorInfo, sStatus.chErrorInfo, DH_MAX_TEXTSIZE*sizeof(char));
		memcpy(&chErrorContext, sStatus.chErrorContext, DH_MAX_TEXTSIZE*sizeof(char));

		return (*this);
	}
}s_Status;


#pragma pack()//文件结束将强制单字节对齐修改为自动对齐方式 [3/6/2012 ]

#endif//_AlgPriInterface.h