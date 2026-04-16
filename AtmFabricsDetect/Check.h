

#if !defined(AFX_CHECK_H__5E5A2CA4_AD34_48EC_A361_7AD2563B9366__INCLUDED_)
#define AFX_CHECK_H__5E5A2CA4_AD34_48EC_A361_7AD2563B9366__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
#include "FileOperate.h"
#include "AlgPriInterface.h"
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2\opencv.hpp>
#include <HDevThread.h>
#include <map>
#include "Log.h"
#include "MutiLocalThreshCheck.h"
#include "LanguageSet.h"


#define WIDTHBYTES(bits)    (((bits) + 31) / 32 * 4)
#define  DebugInfo		0
#define  GRAYVALUE      200		//间歇留白和接带的分界灰度

#ifdef _DEBUG
#define  ENABLEGPU		0
#else
#define  ENABLEGPU		0
#endif

#define  SIGMA1			15
#define  SIGMA2			3
#define  PARAMRATIO     1
#define  AlGDEBUG       0

#define MAXSIZE 10000
#define MAXCAMERACOUNT 8
#define MAXUSERSETNUM 8
#define MAXSPLITSIZE 100

using namespace cv;
using namespace HalconCpp;
//////////////////////////////////////////////////////////////////////////
enum LITHIUM_CHECK_TYPE
{
	LB_AT_ALL = 1,  //无模版检测 
	LB_AT_MODEL = 2,  //大小模版检测
	LB_AT_ERRSET = 3,  //缺陷设置
	LB_AT_DEFECT_AREA = 4, //缺陷松紧度
	LB_AT_DEFECT_STIFF_FILAMENT = 5, //僵丝检测参数
	LB_AT_DEFECT_LOWCONTRAST_LINE = 6, //浅划痕检测
	LB_AT_DEFECT_TFRATE = 7, //涂覆率检测
	LB_AT_DEFECT_CUTEDGE = 8, //刀口检测
	LB_AT_DEFECT_STRGCHROMA=9, //强色差检测
	LB_AT_IMAGEPRO=10, //图像处理参数
	LB_AT_CAMSET = 11, //相机参数
	LB_AT_CAMLIBRATE = 12 //标定参数
};
enum LITHIUM_ERROR_TYPE
{
	LB_ET_BLACK = 1,	//黑点
	LB_ET_WHITE = 2,	//白点
	LB_ET_BUMPDOT = 3,     //凹凸点
	LB_ET_HOLE = 4,		//针孔
	LB_ET_LINE = 5,		//丝物
	LB_ET_FOREIGN = 6,	//异物
	LB_ET_GLUEBLOCK = 7,//胶块
	LB_ET_DUST = 8, //灰尘
	LB_ET_WIDTH = 9,//宽度异常
	LB_ET_NORMAL = 10,//正常
	LB_ET_POTEHOLE = 11,//破洞
	LB_ET_CHROMATICSPOT = 12,//色差斑
	LB_ET_BLUEDOT = 13,//蓝点
	LB_ET_FOLD = 14,//褶皱
	LB_ET_STREAK = 15,//条痕
	LB_ET_LACERATIONS = 16,//划伤
	LB_ET_BLACKLINE = 17,//黑线
	LB_ET_REDLOGO=18,//增加红logo缺陷类型
	LB_ET_PHMT=19,//吸光材料判断
	LB_ET_JOINT=20,//接头  判断为接头的话 在接头3m范围内的缺陷不做报警和剔费处理 

	LB_ET_TRATE=99,//隔膜的涂敷率
};
typedef struct ErrSplitCalib
{
	int  nIndex;
	int  nMin;
	int  nMax;
	double dRes; //分段面积所对应分辨率
	double dPosRes; //分段位置所对应分辨率
	int  nMinPos; //分段的最小位置
	int  nMaxPos; //分段的最大位置
	ErrSplitCalib()
	{
		nIndex = 0;
		nMin = 0;
		nMax = 99999;
		dRes = 1;
		dPosRes = 1;
		nMinPos = 0;
		nMaxPos = 99999;
	}
	~ErrSplitCalib()
	{
		nIndex = 0;
		nMin = 0;
		nMax = 99999;
		dRes = 1;
		dPosRes = 1;
		nMinPos = 0;
		nMaxPos = 99999;
	}
	ErrSplitCalib(const ErrSplitCalib& sErrSplit)
	{
		*this = sErrSplit;
	}
	ErrSplitCalib& operator=(const ErrSplitCalib& sErrSplit)
	{
		nIndex = sErrSplit.nIndex;
		nMin = sErrSplit.nMin;
		nMax = sErrSplit.nMax;
		dRes = sErrSplit.dRes;
		dPosRes = sErrSplit.dPosRes;
		nMinPos = sErrSplit.nMinPos;
		nMaxPos = sErrSplit.nMaxPos;
		return (*this);
	}
}s_ErrSplitCalib;
//  [11/1/2023 zhaoliang]每种缺陷校正参数
typedef struct s_ErrSizeAdjByPixAreaParam
{
	BOOL bIsEnableAdj;
	int  nErrorType;//错误类型
	CString strErrorType; //错误名称
	int  nSplitNum;    //像素分段个数
	int  nPixelMin[MAXSPLITSIZE]; //像素低阈值
	int  nPixelMax[MAXSPLITSIZE]; //像素高阈值

	int  nGrayMeanMin[MAXSPLITSIZE]; //平均灰度低阈值
	int  nGrayMeanMax[MAXSPLITSIZE]; //平均灰度高阈值

	double dRaAdjCoff[MAXSPLITSIZE]; //长轴校正系数
	double dRbAdjCoff[MAXSPLITSIZE]; //短轴校正系数
	double dAreaAdjCoff[MAXSPLITSIZE]; //面积校正系数
	s_ErrSizeAdjByPixAreaParam()
	{
		bIsEnableAdj = FALSE;
		nSplitNum = 0;
		nErrorType = 0;
		memset(nPixelMin, 0, sizeof(int));
		memset(nPixelMax, 99999999, sizeof(int));
		memset(nGrayMeanMin, 0, sizeof(int));
		memset(nGrayMeanMax, 255, sizeof(int));
		memset(dRaAdjCoff, 0, sizeof(double));
		memset(dRbAdjCoff, 0, sizeof(double));
		memset(dAreaAdjCoff, 0, sizeof(double));
	}
	~s_ErrSizeAdjByPixAreaParam()
	{
		bIsEnableAdj = FALSE;
		nSplitNum = 0;
		nErrorType = 0;
		memset(nPixelMin, 0, sizeof(int));
		memset(nPixelMax, 99999999, sizeof(int));
		memset(nGrayMeanMin, 0, sizeof(int));
		memset(nGrayMeanMax, 255, sizeof(int));
		memset(dRaAdjCoff, 0, sizeof(double));
		memset(dRbAdjCoff, 0, sizeof(double));
		memset(dAreaAdjCoff, 0, sizeof(double));
	}
	s_ErrSizeAdjByPixAreaParam(const s_ErrSizeAdjByPixAreaParam& sErrSplit)
	{
		*this = sErrSplit;
	}
	s_ErrSizeAdjByPixAreaParam& operator=(const s_ErrSizeAdjByPixAreaParam& sErrSplit)
	{
		bIsEnableAdj = sErrSplit.bIsEnableAdj;
		nSplitNum = sErrSplit.nSplitNum;
		nErrorType = sErrSplit.nErrorType;
		strErrorType = sErrSplit.strErrorType;
		for (int i = 0; i < MAXSPLITSIZE; i++)
		{
			nPixelMin[i] = sErrSplit.nPixelMin[i];
			nPixelMax[i] = sErrSplit.nPixelMax[i];
			nGrayMeanMin[i] = sErrSplit.nGrayMeanMin[i];
			nGrayMeanMax[i] = sErrSplit.nGrayMeanMax[i];
			dRaAdjCoff[i] = sErrSplit.dRaAdjCoff[i];
			dRbAdjCoff[i] = sErrSplit.dRbAdjCoff[i];
			dAreaAdjCoff[i] = sErrSplit.dAreaAdjCoff[i];
		}
		return (*this);
	}
}s_ErrSizeAdjByPixAreaParam;

typedef struct s_StiffFilamentParam
{
	int  nMinMeanRange;
	int  nTresh;
	BOOL bCheckStiffFilament;
	BOOL bBackLight;
	int nThrehBackLight;
	int nMergeDis;
	void Reset()
	{
		nMinMeanRange = 3;
		nTresh = 10;
		bCheckStiffFilament = FALSE;
		bBackLight = FALSE;
		nThrehBackLight = 50;
		nMergeDis = 51;
	}
	s_StiffFilamentParam()
	{
		Reset();
	}
	~s_StiffFilamentParam()
	{
		Reset();
	}
	s_StiffFilamentParam(const s_StiffFilamentParam& sParam)
	{
		*this = sParam;
	}
	s_StiffFilamentParam& operator=(const s_StiffFilamentParam& sParam)
	{
		nMinMeanRange = sParam.nMinMeanRange;
		nTresh = sParam.nTresh;
		bCheckStiffFilament = sParam.bCheckStiffFilament;
		bBackLight = sParam.bBackLight;
		nThrehBackLight = sParam.nThrehBackLight;
		nMergeDis = sParam.nMergeDis;
		return (*this);
	}
}s_StiffFilamentParam;

//  [4/15/2023 zhaoliang]增加浅划痕检测方法
typedef struct s_LowCotrastLineParam
{
	BOOL bCheckLowCotrastLine; //是否检测浅划痕
	int  nMeanMaskSize;  //均值滤波尺寸 
	int  nMedianMaskSize;  //中值滤波尺寸 
	double dEnFactor;    //对比度增强倍率
	int nEnMaskSize;     //对比度增强mask尺寸
	int  nTresh;
	int nHXMergeDis;
	double dQHXRbThresh;
	double dQHXStructFactorThresh;
	int   nThreadNum;   //要开启的线程数
	void Reset()
	{
		bCheckLowCotrastLine = FALSE;
		nMeanMaskSize = 21;
		nMedianMaskSize = 3;
		dEnFactor = 7;
		nEnMaskSize = 31;
		nTresh = 28;
		dQHXRbThresh = 6;
		dQHXStructFactorThresh = 2;
		nHXMergeDis = 51;
		nThreadNum = 4;
	}
	s_LowCotrastLineParam()
	{
		Reset();
	}
	~s_LowCotrastLineParam()
	{
		Reset();
	}
	s_LowCotrastLineParam(const s_LowCotrastLineParam& sParam)
	{
		*this = sParam;
	}
	s_LowCotrastLineParam& operator=(const s_LowCotrastLineParam& sParam)
	{
		bCheckLowCotrastLine = sParam.bCheckLowCotrastLine;
		nMeanMaskSize = sParam.nMeanMaskSize;
		nMedianMaskSize = sParam.nMedianMaskSize;
		dEnFactor = sParam.dEnFactor;
		nEnMaskSize = sParam.nEnMaskSize;
		nTresh = sParam.nTresh;
		nHXMergeDis = sParam.nHXMergeDis;
		dQHXRbThresh = sParam.dQHXRbThresh;
		dQHXStructFactorThresh = sParam.dQHXStructFactorThresh;
		nThreadNum = sParam.nThreadNum;
		return (*this);
	}
}s_LowCotrastLineParam;

//  [4/15/2023 zhaoliang]强色差检测参数
typedef struct s_StrgChromatismParam
{
	BOOL bCheckStrgChromatism; //是否检测强色差
	double dWeightDark;        //暗缺陷提取权重
	double dWeightLight;	   //亮缺陷提取权重
	double dAreaDark;          //暗缺陷筛选面积
	double dAreaLight;         //亮缺陷筛选面积
	//  [11/19/2023 zhaoliang]聚合算法参数
	int    nJHZoom;               //聚合缩放倍率
	double dJHEmpScale;         //聚合增强倍率
	double dJHWeightDark;       //聚合暗缺陷提取权重
	double dJHWeightLight;	   //聚合亮缺陷提取权重
	double dJHAreaDark;        //聚合暗缺陷筛选面积
	double dJHAreaLight;       //聚合亮缺陷筛选面积
	int    nJHMergeDis;        //聚合合并距离

	int   nMaxNumDark;         //暗缺陷最大错误数
	int   nMaxNumLight;        //亮缺陷最大错误数
	int   nThreadNum;          //要开启的线程数

	void Reset()
	{
		bCheckStrgChromatism = FALSE;

		dWeightDark = 0.25;
		dWeightLight = 0.25;
		dAreaDark = 100;
		dAreaLight = 100;
		

		nJHZoom = 30;
		dJHEmpScale = 13;
		dJHWeightDark = 0.35;
		dJHWeightLight = 0.35;
		dJHAreaDark = 500;
		dJHAreaLight = 500;
		nJHMergeDis = 11;

		nThreadNum = 1;
		nMaxNumDark = 10;
		nMaxNumLight = 10;
	}
	s_StrgChromatismParam()
	{
		Reset();
	}
	~s_StrgChromatismParam()
	{
		Reset();
	}
	s_StrgChromatismParam(const s_StrgChromatismParam& sParam)
	{
		*this = sParam;
	}
	s_StrgChromatismParam& operator=(const s_StrgChromatismParam& sParam)
	{
		bCheckStrgChromatism = sParam.bCheckStrgChromatism;
		dWeightDark = sParam.dWeightDark;
		dWeightLight = sParam.dWeightLight;
		dAreaDark = sParam.dAreaDark;
		dAreaLight = sParam.dAreaLight;
		
		nJHZoom = sParam.nJHZoom;
		dJHEmpScale = sParam.dJHEmpScale;
		dJHWeightDark = sParam.dJHWeightDark;
		dJHWeightLight = sParam.dJHWeightLight;
		dJHAreaDark = sParam.dJHAreaDark;
		dJHAreaLight = sParam.dJHAreaLight;
		nJHMergeDis = sParam.nJHMergeDis;

		nMaxNumDark = sParam.nMaxNumDark;
		nMaxNumLight = sParam.nMaxNumLight;
		nThreadNum = sParam.nThreadNum;
		return (*this);
	}
}s_StrgChromatismParam;

typedef struct s_ImageProc
{
	BOOL bCorNonUniform; //非均匀度校正
	BOOL bEnContrast;    //对比度增强
	double dEnFactor;    //对比度增强倍率
	int nEnMaskSize;     //对比度增强mask尺寸
	BOOL bStrongCorner;        //强角点提取
	BOOL bSendHDRImage;  //发送HDR图像给系统程序
	int  nHDRProType;  //增强图处理方式  1缺陷对比度增强 2：全图对比度增强
	double dErrEnFactor;//缺陷图增强倍率
	int nRGBtype;//缺陷图增强倍率

	BOOL bBackPro; //缺陷外背景处理 
	int nBackProtype;//缺陷外背景处理 0 局部图像填充 1:平均背景填充 2：固定灰度填充

	BOOL bIsSendImage2Sys; //是否发送拼接图像给系统程序

	void Reset()
	{
		bCorNonUniform = FALSE;
		bEnContrast = FALSE;
		dEnFactor = 5;
		nEnMaskSize = 11;
		bStrongCorner = FALSE;
		bSendHDRImage = FALSE;
		nHDRProType = 1;
		dErrEnFactor = 1.2;
		nRGBtype = 0;
		bBackPro = FALSE;
		nBackProtype = 1;
		bIsSendImage2Sys = TRUE;
	}
	s_ImageProc()
	{
		Reset();
	}
	~s_ImageProc()
	{
		Reset();
	}
	s_ImageProc(const s_ImageProc& sParam)
	{
		*this = sParam;
	}
	s_ImageProc& operator=(const s_ImageProc& sParam)
	{
		nRGBtype = sParam.nRGBtype;
		bCorNonUniform = sParam.bCorNonUniform;
		bEnContrast = sParam.bEnContrast;
		dEnFactor = sParam.dEnFactor;
		nEnMaskSize = sParam.nEnMaskSize;
		bStrongCorner = sParam.bStrongCorner;
		bSendHDRImage = sParam.bSendHDRImage;
		nHDRProType = sParam.nHDRProType;
		dErrEnFactor = sParam.dErrEnFactor;
		bBackPro = sParam.bBackPro;
		nBackProtype = sParam.nBackProtype;
		bIsSendImage2Sys = sParam.bIsSendImage2Sys;
		return (*this);
	}
}s_ImageProc;


typedef struct s_CoatingRateParam
{
	BOOL bCheckTRate; //检测涂敷
	int  nTFnum;    //喷涂头个数
	double dMinRate;    //最小覆盖率
	void Reset()
	{
		bCheckTRate = FALSE;
		nTFnum = 10;
		dMinRate = 0.1;
	}
	s_CoatingRateParam()
	{
		Reset();
	}
	~s_CoatingRateParam()
	{
		Reset();
	}
	s_CoatingRateParam(const s_CoatingRateParam& sParam)
	{
		*this = sParam;
	}
	s_CoatingRateParam& operator=(const s_CoatingRateParam& sParam)
	{
		bCheckTRate = sParam.bCheckTRate;
		nTFnum = sParam.nTFnum;
		dMinRate = sParam.dMinRate;

		return (*this);
	}
}s_CoatingRateParam;

typedef struct s_CutEdgeParam
{
	BOOL bRemoveCutEdge; //是否屏蔽分切口
	int  nZoomHeight;    //压缩高度
	int  nMeanMaskWidth;  //均值宽度
	int  nMeanMaskHeight; //均值宽度
	int  nCheckType;        //检测模式 0：检测亮区域口 1：检测暗区域
	int  nLightThresh;    //动态的亮阈值
    int  nDarkThresh;     //动态的暗阈值
	int  nOpeningH;       //开运算横向尺寸
	int  nOpeningV;       //开运算纵向尺寸
	int  nCutEdgeW;      //切口屏蔽宽度
	int  nCutNum;         //分切区域个数
	double dHRes;         //横向分辨率
	double dCutWidth;     //切割宽度
	double dLSideWidth;  //左边自动添加的切口区域屏蔽宽度
	double dRSideWidth;  //右边自动添加的切口区域屏蔽宽度


	void Reset()
	{
		bRemoveCutEdge = FALSE;
		nZoomHeight = 20;
		nMeanMaskWidth = 50;
		nMeanMaskHeight = 1;
		nCheckType = 0;
		nDarkThresh = 8;
		nLightThresh = 8;
		nOpeningH = 2;
		nOpeningV = 20;
		nCutEdgeW = 5;
		nCutNum = 9;
		dHRes = 1;
		dCutWidth = 1;
		dLSideWidth = 1;
		dRSideWidth = 1;
	}
	s_CutEdgeParam()
	{
		Reset();
	}
	~s_CutEdgeParam()
	{
		Reset();
	}
	s_CutEdgeParam(const s_CutEdgeParam& sParam)
	{
		*this = sParam;
	}
	s_CutEdgeParam& operator=(const s_CutEdgeParam& sParam)
	{
		bRemoveCutEdge = sParam.bRemoveCutEdge;
		nZoomHeight = sParam.nZoomHeight;
		nMeanMaskWidth = sParam.nMeanMaskWidth;
		nMeanMaskHeight = sParam.nMeanMaskHeight;
		nCheckType = sParam.nCheckType;
		nDarkThresh = sParam.nDarkThresh;
		nLightThresh = sParam.nLightThresh;
		nOpeningH = sParam.nOpeningH;
		nOpeningV = sParam.nOpeningV;
		nCutEdgeW = sParam.nCutEdgeW;
		nCutNum = sParam.nCutNum;
		dHRes = sParam.dHRes;
		dCutWidth = sParam.dCutWidth;
		dLSideWidth = sParam.dLSideWidth;
		dRSideWidth = sParam.dRSideWidth;
		return (*this);
	}
}s_CutEdgeParam;

//  [3/28/2023 zhaoliang]相机参数设置结构体
typedef struct s_CameraParam
{
	int nStationID; //工位ID
	int nCamID;     //相机ID
	double dExp;    //曝光
	double dGain;   //增益
	int  nUserSetIndex;  //用户设置索引
	
	void Reset()
	{
		nStationID = 0;
		nCamID = 0;
		dExp = 50;
		dGain = 1;
		nUserSetIndex = 0;
	}
	s_CameraParam()
	{
		Reset();
	}
	~s_CameraParam()
	{
		Reset();
	}
	s_CameraParam(const s_CameraParam& sParam)
	{
		*this = sParam;
	}
	s_CameraParam& operator=(const s_CameraParam& sParam)
	{
		nStationID = sParam.nStationID;
		nCamID = sParam.nCamID;
		dExp = sParam.dExp;
		dGain = sParam.dGain;
		nUserSetIndex = sParam.nUserSetIndex;
		return (*this);
	}
}s_CameraParam;

//-20230318 zhaoliang 新增缺陷范围设置
typedef struct s_ErrRangSet
{
	int nErrType;
	double dMin;
	double dMax;
	double dSize; //按照尺寸判断

	void Reset()
	{
		nErrType = 0;
		dMin = 0;
		dMax = MAXSIZE;
		dSize = 0;
	}
	s_ErrRangSet()
	{
		Reset();
	}
	~s_ErrRangSet()
	{
		Reset();
	}
	s_ErrRangSet(const s_ErrRangSet& sParam)
	{
		*this = sParam;
	}
	s_ErrRangSet& operator=(const s_ErrRangSet& sParam)
	{
		nErrType = sParam.nErrType;
		dMin = sParam.dMin;
		dMax = sParam.dMax;
		dSize = sParam.dSize;
		return (*this);
	}
}s_ErrRangSet;

typedef struct tagCfgData
{
	BOOL   bIsCheckWhite;	   //检测白点
	BOOL   bIsCheckBlack;	   //检测黑点
	BOOL   bIsCheckSilk;       //检测丝物
  
	BOOL   bIsComPressCheck;   //压缩检测
	double dComPressRatio;     //压缩比例    

	double dMinBlackArea;	   //黑点最小面积
	double dMinWhiteArea;	   //白点最小面积
	double dMergeDis;		   //缺陷合并距离
	double dErrAreaRes;       //缺陷面积分辨率
	double dErrWidRes;     //缺陷宽度分辨率
	double dErrHeiRes;     //缺陷高度分辨率
	//int    nEdgePixel;        //边缘屏蔽像素
	int   nMergeRegionDev;     //拼接区域方差值
	double dDynBlack;          //动态阈值黑点容忍度
	double dDynWhite;          //动态阈值白点容忍度
	double dToleranceBlack;	   //黑点偏差容忍度
	double dToleranceWhite;		//白点偏差容忍度
	int    nLineThreshLow;		//线缺陷低阈值
	int    nLineThreshHigh;		//线缺陷高阈值
	double dLineLength;			//线缺陷周长
	int nMaxErrNum;				//最大报错数
	int nSingleThreadNum; //单分条线程数
	int nCheckMode;				//检测模式 1频域检测 2时域检测
	int nClassfiyMethod;        //分类方法 1传统方法 2深度学习
	int nCalibMethod;           //1 面积分段标定 2位置分段标定
	BOOL bUseProductWidthStand; //是否使用产品宽度标准值  1  是，2否
	int nFrontType;           //前景提取方式  0：前景提取方式1   1：前景提取方式2
	int   nFrontProductDiffer;   //前景提取二灰度差值
	int   nFoilGrayMin;     //材料灰度范围低 
	int   nFoilGrayMax;     //材料灰度范围高

	BOOL bIsUnFold;              //是否屏蔽褶皱 0 不屏蔽 1屏蔽
	BOOL bMultiThread;      //是否多线程  0：缺陷检测不用多线程  1：缺陷检测不用多线程
	BOOL bSecondThreshold; //是否二次提取
	//缺陷设置
	double dMinErrBlackArea;	   //黑点缺陷最小面积
	double dMinErrLineArea;	       //丝物缺陷最小面积
	double dMinErrFoldArea;	       //褶皱缺陷最小面积
	double dMinErrWhiteArea;//白点
	double dMinErrHoleArea;  //针孔	
	double dMinErrForeignArea;//异物
	double dMinErrGlueBlockArea;//胶块
	double dMinErrDushArea;//灰尘
	double dMinErrPotHoleArea;//破洞
	double dMinErrChromaticsPotArea;//色差斑
	double dMinErrBlueDotArea;//蓝点
	double dMinErrBumpDotArea;//凹凸点
	double dMinErrStreakArea;//条痕
	double dMinErrLacerationsArea;//划伤
	double dMinBlackLineArea;//黑线


	//  [3/18/2023 zhaoliang]增加缺陷范围容器
	vector<s_ErrRangSet> m_vecErrRangeSet;

	vector<double> vecResolution;        //分辨率
	vector<s_ErrSplitCalib>    vecSplitPixel;     //各分段像素范围

	//  [8/5/2023 zhaoliang]针孔尺寸阈值  临时区分无分时打光时白点和针孔
	int nHolePixelThresh;

	tagCfgData()
	{
		bIsCheckWhite = TRUE;
		bIsCheckBlack = TRUE;
		bIsCheckSilk = TRUE;
		bIsComPressCheck = FALSE;
		
		dComPressRatio = 1;
		dMinBlackArea = 80;
		dMinWhiteArea = 80;
		dMergeDis = 0;
		dErrAreaRes = 0;
		dErrWidRes = 0;
		dErrHeiRes = 0;
		nMergeRegionDev = 0;
		//nEdgePixel = 0;//边缘屏蔽像素
		dToleranceBlack = 0;
		dToleranceWhite = 0;
		dDynBlack = 30;
		dDynWhite = 30;
		nLineThreshLow = 7;
		nLineThreshHigh = 15;
		dLineLength = 50;
		nMaxErrNum = 1;
		nSingleThreadNum = 1;
		nCheckMode = 0;
		nClassfiyMethod = 1;
		nCalibMethod = 1;
		bUseProductWidthStand = FALSE;
		nFrontType = 0;
		nFrontProductDiffer = 0;
		nFoilGrayMin = 0;
		nFoilGrayMax = 0;
		
		bIsUnFold = FALSE;
		bMultiThread = FALSE;
		bSecondThreshold = FALSE;
		dMinErrBlackArea = 0;
		dMinErrLineArea = 0;
		dMinErrFoldArea = 0;
		dMinErrWhiteArea = 0;//白点
		dMinErrHoleArea = 0;  //针孔	
		dMinErrForeignArea = 0;//异物
		dMinErrGlueBlockArea = 0;//胶块
		dMinErrDushArea = 0;//灰尘
		dMinErrPotHoleArea = 0;//破洞
		dMinErrChromaticsPotArea = 0;//色差斑
		dMinErrBlueDotArea = 0;//蓝点
		dMinErrBumpDotArea = 0;//凹凸点
		dMinErrStreakArea = 0;//条痕
		dMinErrLacerationsArea = 0;//划伤
		dMinBlackLineArea = 0;//黑线
		vecResolution.clear();
		vecSplitPixel.clear();
		m_vecErrRangeSet.clear();
		nHolePixelThresh = 2;
		
	}

	tagCfgData(const tagCfgData& pCfgData)
	{
		*this = pCfgData;
	}
	tagCfgData& operator=(const tagCfgData& pCfgData)
	{
		bIsCheckWhite = pCfgData.bIsCheckWhite;
		bIsCheckBlack = pCfgData.bIsCheckBlack;
		bIsCheckSilk = pCfgData.bIsCheckSilk;
		
		bIsComPressCheck = pCfgData.bIsComPressCheck;
		dComPressRatio = pCfgData.dComPressRatio;
		dMinBlackArea = pCfgData.dMinBlackArea;
		dMinWhiteArea = pCfgData.dMinWhiteArea;
		dMergeDis = pCfgData.dMergeDis;
		dErrAreaRes = pCfgData.dErrAreaRes;
		dErrWidRes = pCfgData.dErrWidRes;
		dErrHeiRes = pCfgData.dErrHeiRes;
		nMergeRegionDev = pCfgData.nMergeRegionDev;
		nMaxErrNum = pCfgData.nMaxErrNum;
		nSingleThreadNum = pCfgData.nSingleThreadNum;
		nLineThreshLow = pCfgData.nLineThreshLow;
		nLineThreshHigh = pCfgData.nLineThreshHigh;
		dLineLength = pCfgData.dLineLength;
		dToleranceBlack = pCfgData.dToleranceBlack;
		dToleranceWhite = pCfgData.dToleranceWhite;
		dDynBlack = pCfgData.dDynBlack;
		dDynWhite = pCfgData.dDynWhite;
		nCheckMode = pCfgData.nCheckMode;
		nClassfiyMethod = pCfgData.nClassfiyMethod;
		nCalibMethod = pCfgData.nCalibMethod;
		bUseProductWidthStand = pCfgData.bUseProductWidthStand;
		nFrontType = pCfgData.nFrontType;
		nFrontProductDiffer = pCfgData.nFrontProductDiffer;
		nFoilGrayMin = pCfgData.nFoilGrayMin;
		nFoilGrayMax = pCfgData.nFoilGrayMax;
		
		bIsUnFold = pCfgData.bIsUnFold;
		bMultiThread = pCfgData.bMultiThread;
		bSecondThreshold = pCfgData.bSecondThreshold;
		dMinErrBlackArea = pCfgData.dMinErrBlackArea;
		dMinErrLineArea = pCfgData.dMinErrLineArea;
		dMinErrFoldArea = pCfgData.dMinErrFoldArea;
		dMinErrWhiteArea = pCfgData.dMinErrWhiteArea;//白点
		dMinErrHoleArea = pCfgData.dMinErrHoleArea;  //针孔	
		dMinErrForeignArea = pCfgData.dMinErrForeignArea;//异物
		dMinErrGlueBlockArea = pCfgData.dMinErrGlueBlockArea;//胶块
		dMinErrDushArea = pCfgData.dMinErrDushArea;//灰尘
		dMinErrPotHoleArea = pCfgData.dMinErrPotHoleArea;//破洞
		dMinErrChromaticsPotArea = pCfgData.dMinErrChromaticsPotArea;//色差斑
		dMinErrBlueDotArea = pCfgData.dMinErrBlueDotArea;//蓝点
		dMinErrBumpDotArea = pCfgData.dMinErrBumpDotArea;//凹凸点
		dMinErrStreakArea = pCfgData.dMinErrStreakArea;//条痕
		dMinErrLacerationsArea = pCfgData.dMinErrLacerationsArea;//划伤
		dMinBlackLineArea = pCfgData.dMinBlackLineArea;//黑线
		vecResolution = pCfgData.vecResolution;
		vecSplitPixel = pCfgData.vecSplitPixel;
		m_vecErrRangeSet = pCfgData.m_vecErrRangeSet;
		nHolePixelThresh = pCfgData.nHolePixelThresh;
		
		return (*this);
	}
}CFGDATA;
typedef struct _ERRORTYPE
{
	int      nErrorType;
	CString  strErrorType;		//错误描述
	vector<pair<string, BOOL>>   vecLeiBie;         //错误分类标签
	//  [3/19/2023 zhaoliang]增加是否区分大小选项
	BOOL bIsJudgeDX;
	CString  strLargeErrName; //大缺陷显示名称 示意图使用
	CString  strSmallErrName; //小缺陷显示名称 示意图使用
	CString  strErrName; //不区分大小情况下 缺陷显示名称 示意图使用
	//  [8/8/2023 zhaoliang]增加错误语言配置
	CString  strLanguage[MAXLANGUAGENUM];
	int  nJudgeType;  //判断报出类型  1：面积 2尺寸

	_ERRORTYPE()
	{
		nErrorType = 0;
		bIsJudgeDX = 0;
		nJudgeType = 0;
		vecLeiBie.clear();
	}
	~_ERRORTYPE()
	{
		nErrorType = 0;
		bIsJudgeDX = 0;
		nJudgeType = 0;
		vecLeiBie.clear();
	}
	_ERRORTYPE(const _ERRORTYPE &ET)
	{
		*this = ET;
	}
	_ERRORTYPE&operator=(const _ERRORTYPE &ET)
	{
		nErrorType = ET.nErrorType;
		strErrorType = ET.strErrorType;
		bIsJudgeDX = ET.bIsJudgeDX;
		nJudgeType = ET.nJudgeType;
		strLargeErrName = ET.strLargeErrName;
		strSmallErrName = ET.strSmallErrName;
		strErrName = ET.strErrName;
		vecLeiBie = ET.vecLeiBie;
		for (int i=0;i<MAXLANGUAGENUM;i++)
		{
			strLanguage[i]=ET.strLanguage[i];
		}
		return(*this);
	}
}s_ErrorType;
typedef struct _sAlgRegion
{
	s_RegionProperty sRegionProperty;
	tagCfgData sTagCfgData;
	HObject hoFilter;
	_sAlgRegion()
	{
		GenEmptyObj(&hoFilter);
	}
	_sAlgRegion(const _sAlgRegion& pAlgReg)
	{
		*this = pAlgReg;
	}
	_sAlgRegion& operator=(const _sAlgRegion& pAlgReg)
	{

		sRegionProperty = pAlgReg.sRegionProperty;
		sTagCfgData = pAlgReg.sTagCfgData;
		hoFilter = pAlgReg.hoFilter;
		return (*this);
	}
}s_AlgRegion;
typedef struct _CamCheckReult
{
	int nCamID;
	double dRangeH;
	double dResolutionH;
	int    nImageWidth; //该相机的图像宽度
	s_CheckResult    sCheckResult;

	_CamCheckReult()
	{
		nCamID = 0;
		dRangeH = 0;
		dResolutionH = 0;
		nImageWidth = 0;
		sCheckResult.lst_vec_clear();
	}
	~_CamCheckReult()
	{
		nCamID = 0;
		dRangeH = 0;
		dResolutionH = 0;
		nImageWidth = 0;
		sCheckResult.lst_vec_clear();
	}
	_CamCheckReult(const _CamCheckReult& pCamRst)
	{
		*this = pCamRst;
	}
	_CamCheckReult& operator=(const _CamCheckReult& pCamRst)
	{
		nCamID = pCamRst.nCamID;
		dRangeH = pCamRst.dRangeH;
		dResolutionH = pCamRst.dResolutionH;
		nImageWidth = pCamRst.nImageWidth;
		sCheckResult = pCamRst.sCheckResult;
		return (*this);
	}

	void lst_vector_clear()
	{
		nCamID = 0;
		dRangeH = 0;
		dResolutionH = 0;
		nImageWidth = 0;
		sCheckResult.lst_vec_clear();
	}
}s_CamCheckResult;
typedef struct
{
	int nAlgID;
	int nErrID;
	char cErrName[100];

}s_ErrType;
typedef struct
{
	int nLeft;
	int nRight;
}s_ProductEdge;
typedef struct
{
	double dGrayMean;
	double dDev;
	HObject hoCheckImage;
}s_CheckImage;
typedef struct _ImagePixelRange
{
	int nMin;
	int nMax;
	int nSrcMin;
	int nSrcMax;
	int nImageRangePixel;
	int nImageWidth;

	_ImagePixelRange()
	{
		nMin = 0;
		nMax=0;
		nSrcMin = 0;
		nSrcMax = 0;
		nImageRangePixel = 0;
		nImageWidth = 0;
	}
	~_ImagePixelRange()
	{
		nMin = 0;
		nMax = 0;
		nSrcMin = 0;
		nSrcMax = 0;
		nImageRangePixel = 0;
		nImageWidth = 0;
	}
	_ImagePixelRange(const _ImagePixelRange& sImagePixelRange)
	{
		*this = sImagePixelRange;
	}
	_ImagePixelRange& operator=(const _ImagePixelRange& sImagePixelRange)
	{
		nMin = sImagePixelRange.nMin;
		nMax = sImagePixelRange.nMax;
		nSrcMin = sImagePixelRange.nSrcMin;
		nSrcMax = sImagePixelRange.nSrcMax;
		nImageRangePixel = sImagePixelRange.nImageRangePixel;
		nImageWidth = sImagePixelRange.nImageWidth;
		return (*this);
	}

}s_ImagePixelRange;

//  [11/10/2022 zhaoliang]缺陷分段分辨率
typedef struct ErrResSplit
{
	int  nErrorType;
	CString  strErrorType;		//错误描述
	vector<s_ErrSplitCalib> vecErrSplitCalib;

	ErrResSplit()
	{
		nErrorType = 0;
		vecErrSplitCalib.clear();
	}
	~ErrResSplit()
	{
		nErrorType = 0;
		vecErrSplitCalib.clear();
	}
	ErrResSplit(const ErrResSplit& sErrResSplit)
	{
		*this = sErrResSplit;
	}
	ErrResSplit& operator=(const ErrResSplit& sErrResSplit)
	{
		nErrorType = sErrResSplit.nErrorType;
		strErrorType = sErrResSplit.strErrorType;
		vecErrSplitCalib = sErrResSplit.vecErrSplitCalib;
		return (*this);
	}
}s_ErrResSplit;

typedef struct StrLangeuage
{
	CString strChinese;
	CString strEnglish;
}s_StrLangeuage;



// 检测算法库实现类
class CCheck : public CAlgVirtualCheck
{
public:
	CCheck();
	virtual ~CCheck();
	CString  m_strCurNumber;         
	CString  m_strPreNumber;         
	CString  m_strProductPath;
	s_Status m_sStatus;             // 执行状态
	CString  m_strTaskPath;         // 任务全路径
	CString  m_strTaskName;         // 任务名
	CString  m_strDefaultParaIni;   // 全局默认参数路径
	CString  m_strAlgName;          // 算法名
	s_MiddleResult m_sMiddleResult; // 中间结果
	s_AlgInitParam m_sAlgInitParam; // 全局算法路径

	CFileOperate           m_FileOperate;    //文件操作
	CString                m_strLogPath;     //日志路径

	CFGDATA m_CfgData;
	//  [8/20/2023 zhaoliang]添加分时参数
	CFGDATA m_MultiCfgData[8];
	HObject m_ImageSrc;
	HObject m_GaussFilter1;
	HObject m_GaussFilter2;
	HTuple  m_DeviceHandle;
	HTuple  m_htZoomX;
	HTuple  m_htZoomY;
	HObject m_hSplitReg;

	HObject m_hWorkStationImage;
	HObject m_hCheckRegion;

	//  [11/10/2022 zhaoliang]增加各类别的缺陷分段分辨率
	double m_dCombinoField; //拼接后的视场范围
	vector<s_ErrResSplit> m_vecErrResSplit;
	//  [4/13/2023 zhaoliang]增加材料分段的分辨率 标定时不分缺陷类型
	vector<s_ErrSplitCalib> m_vecMeterResSplit;
	HObject m_HoMeterObjectSplit;

	s_ALGCheckParam* m_psCheckParams;
	int				m_nAlgType;
	int				m_nAppType;
	int				m_nProductType;  //1:无纺布   2：铜箔
	vector<double>  m_vecSplitPos;
	s_StandParam     m_sStandParam;
	PRODUCTTYPE m_enumProduct;
	HObject m_hValidRegion;

	double m_dCurImageCol; //当前检测图像的在大图的起始列坐标
	double m_dResolutionH;//横向分辨率
	double m_dResolutionV;//纵向分辨率
	double m_dResolution;//横纵向综合分辨率
	BOOL   m_bLeftRegionIsEmpty;
	BOOL   m_bRightRegionIsEmpty;

	list<s_RegionProperty> *m_lstRegion;
	list<s_AlgRegion> m_lstAlgRegion;
	BOOL m_bIsAutoExt;
	BOOL m_bIsMeargeCheck;
	HObject m_hoAutoExtReg;
	HObject m_hoErrUnion;
	s_AutoExtParam m_sAutoExtParam;

	CRect  m_rcCheckReg;
	int m_nFrameIndex;

	//  [5/20/2019 zhaoliang]
	int m_nZoomWidth;  //图像缩放宽度
	int m_nZoomHeight; //图像缩放高度

	//  [8/4/2023 zhaoliang]分类器训练裁切尺寸
	int m_nCropSizeByCls;

	//深度学习最大分类数
	int m_nMaxClassifyNum;
	BOOL m_bIsEnableGPU;
	//BOOL m_bIsUnFold;
	BOOL m_bInitCaffeDll;
	BOOL m_bInitHalDeep;
	//[7/2/2019 cby]
	HTuple m_htFileName;
	HTuple m_htDLClassifierHandle;
	HTuple m_htRuntime;
	HObject m_hoProcessedImg;
	HTuple m_htDLClassifierResultHandle;
	HTuple m_htPredictedClass;
	HTuple m_htMsrHandleMeasure;//生成测量句柄
	BOOL			 m_bMsrHandle;
	int    m_nComMsrHandle;
	int    m_nComMark;
	BYTE* m_pImageBuffer;
	BYTE* m_pImageBufferR;
	BYTE* m_pImageBufferG;
	BYTE* m_pImageBufferB;
	//s_Status sTatus;

	//  [1/22/2022 zhaoliang]错误类型配置路径
	CString m_strErrConfigPath;
	vector<s_ErrType> m_vecErrType;
	void ReadErrType();
	//  [11/10/2022 zhaoliang]增加读缺陷分段分辨率
	void ReadErrTypeSplitRes();
	CString GetErrDescrption(int nAlgID, int nErrID);
	BOOL CCheck::ErrCompareMinArea(int ErrType, double dErrAreaValue);
	//  [3/18/2023 zhaoliang]缺陷尺寸跟范围对应 确定改缺陷是大尺寸还是小尺寸
	BOOL CCheck::ErrCompareRange(int ErrType, double dErrAreaValue,BOOL &bIsBigError);

	//  [3/7/2023 zhaoliang]错误比较长轴
	BOOL CCheck::ErrCompareMinRa(int ErrType, double dErrRaValue);
	BOOL m_bStationHole;//是否针孔所在工位
	BOOL  m_bIsLabelFileExist;//缺陷类别文件是否存在
	vector<s_ErrorType> m_vecErrorType;
	//CString m_sClientName;//现场名称
	int   m_nClassfiyMethod;//缺陷分类方法
	//  [11/13/2022 zhaoliang] 增加公有的缺陷区域 用来处理形态学操作导致的边缘部分扩张导致的计算面积偏大
	HObject m_hoLightErr, m_hoDarkErr;
	//  [4/16/2023 zhaoliang]增加浅划痕缺陷
	HObject m_hoLowCotrastLine;
	//  [4/12/2023 zhaoliang]
	vector<s_CheckImage>  m_vecsOriImage; //不经过压缩的检测图像
	//  [3/18/2023 zhaoliang]增加最终需要报错的缺陷
	HObject m_hoFinalErr;
	//  [11/15/2022 zhaoliang]
	vector<HObject>   m_vecReducedImge;
	//  [3/13/2023 zhaoliang]增加是否增强显示的开关
	BOOL m_EnhancdeDispay;
	//  [7/2/2023 zhaoliang]增加操作状态
	eOperateFlag m_eOperateFlag;
	void CCheck::AutoExtractRegion_GetProductRegion(HObject &hoMaxArea, int nImageWid, int nImageHei);

	//  [11/1/2023 zhaoliang]增加按照像素面积值来校正缺陷的尺寸
	vector<s_ErrSizeAdjByPixAreaParam> m_vecErrSizeAdjByPixels;
	void ReadErrSizeAdjByPixAreaParam();
	void AdjErrSizeByPixel(s_sErrorInfo &sErrorInfo);
	//  [11/5/2023 zhaoliang]增加勾股定理来计算缺陷的长轴和短轴 处理横纵向分辨率不一致导致的误差问题
	BOOL CalSizeByPythagorean(HObject hoErrReg, HTuple &hv_Ra, HTuple &hv_Rb, double dResH, double dResV);
	//  [11/5/2023 zhaoliang] 根据不同的面积尺寸(0-2 2-100 100以上) 采用分段处理的方式 来校正尺寸
	BOOL AdjErrSizebyPieceWise(HObject ho_Image, HObject hoErrReg, double dResH, double dResV,BOOL blight, s_sErrorInfo &sErrorInfo);
	
public:

	//初始化函数
	s_Status Init(const s_AlgInitParam& sAlgInitParam, s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType);

	//初始化算法参数
	BOOL InitAlgParam(s_ALGCheckParam* psCheckParams, int nAlgTypID, int nAppType);

	//获取检测参数
	s_Status GetAlgParam(s_ALGCheckParam  * psCheckParams, int nAppType);

	//获取标准参数
	s_Status GetStandParam(s_StandParam  *psStandParam, int nAppType);

	//设置检测参数
	s_Status SetAlgParam(const s_ALGCheckParam  sCheckParams, int nAppType);

	//设置标准参数
	s_Status SetStandParam(const s_StandParam sStandParam, int nAppType);

	//加载任务函数
	//  [3/28/2023 zhaoliang]修改接口 添加工位信息
	s_Status LoadTask(const char *strTaskName, const s_StandParam sStandParam,const int nWorkStationID,list<s_RegionProperty> &lstRegion, 
		const s_AutoExtParam sAutoExtParam, PRODUCTTYPE eumProductType);

	//释放函数
	s_Status Free();

	//设置需要的中间检测结果（如所有的定位结果）,每次检测函数之前调用
	s_Status SetMiddleResult(const s_MiddleResult& sMiddleResult);

	//检测函数
	s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, \
		s_AlgCheckOutputParam *sAlgCheckOutputResult);

	//定位算法调用重载检测函数
	s_Status Check(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, \
		s_MiddleResult *sMiddleResult, s_AlgCheckOutputParam *sAlgCheckOutputResult);

	//固定区域检测
	s_Status GrayCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult);
	s_Status DerivateCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult);
	s_Status FFTCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult);

	//自动提取区域检测
	static   BOOL  CCheck::CheckLightThresholdDefect(HObject ho_Image, HTuple hvMean, HTuple hvDev, double dToleranceWhite, HObject &hoLightErr);
	static   BOOL  CCheck::CheckLightLocalThresholdDefect(HObject ho_Image, double dDynWhite,BOOL bUseMaskSize,HObject &hoDynThreshReg);
	//  [3/17/2023 zhaoliang]增加图像处理参数
	static	BOOL  CCheck::CheckLightDefect(HObject ho_Image,HObject hoRegion, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, HObject hoBlockRegion,
		HTuple hvRow1, HTuple hvCol1, HTuple hvMean, HTuple hvDev,HTuple hvLeftMean, HTuple hvRightMean, double dToleranceWhite, 
		double dDynWhite, double dMergeDis, BOOL bUseMaskSize,BOOL bSecondThreshold, HTuple hvSplitNum, s_ImageProc sImageProc,
		HObject& hoLightErr);
	//  [3/17/2023 zhaoliang]增加halcon字典代替结构体做halcon多线程 检测亮缺陷函数重载
	static	BOOL  CCheck::CheckLightDefect(HObject ho_Image, HObject hoRegion, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, HObject hoBlockRegion,
		HTuple hvRow1, HTuple hvCol1, HTuple hvMean, HTuple hvDev, HTuple hvLeftMean, HTuple hvRightMean, double dToleranceWhite,
		double dDynWhite, double dMergeDis, BOOL bUseMaskSize, BOOL bSecondThreshold, HTuple hvSplitNum, HTuple hvImageProc,
		HObject& hoLightErr);

	BOOL    JudgeRegionInCam(HObject hoImage, HObject  hoReduceImage, HTuple  hvMergeRegionDev, HTuple hvTop, HTuple  hvLeft, HTuple hvBottom, HTuple hvRight,
		vector<s_ImagePixelRange> vecnImageWidthPixel, vector<HObject>& vecReducedImge);

	void   GenCheckImage(HObject hoImage, int nFoilGrayMin, int nFoilGrayMax, HObject hoReducedImage, int nSplitNum, vector<s_CheckImage>& vecsCheckImage);
	static   BOOL  CCheck::CheckDarkThresholdDefect(HObject ho_Image, HTuple hvMean, HTuple hvDev, double dToleranceDark, HObject &hoLightErr);
	static   BOOL  CCheck::CheckDarkLocalThresholdDefect(HObject ho_Image, double dDynDark, BOOL bUseMaskSize, HObject &hoDynThreshReg);

	//  [3/17/2023 zhaoliang]增加图像处理参数
	static	BOOL  CCheck::CheckDarkDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
		HObject hoBlockRegion, HTuple hvMean, HTuple hvDev,
		HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, BOOL bUseMaskSize, 
		BOOL  bSecondThreshold, HTuple hvSplitNum, CString sClientName, s_StiffFilamentParam sStiffFilamentParam, s_ImageProc sImageProc,HObject& hoDarkErr);

	//  [3/17/2023 zhaoliang]增加halcon字典代替结构体做halcon多线程 检测暗缺陷函数重载
	static	BOOL  CCheck::CheckDarkDefect(HObject ho_Image, HObject ho_MeanImage, HObject  hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage,
		HObject hoBlockRegion, HTuple hvMean, HTuple hvDev,
		HTuple hvLeftMean, HTuple hvRightMean, double dToleranceDark, double dDynDark, double dMergeDis, BOOL bUseMaskSize,
		BOOL  bSecondThreshold, HTuple hvSplitNum, HTuple hvClientName, HTuple hvStiffFilamentParam, HTuple hvImageProc, HObject& hoDarkErr);

	s_Status GrayCheck(HObject ho_Image, HObject hoLeftReducedImage, HObject hoRightReducedImage,HObject hoLeftEdgeReducedImage,HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	s_Status GrayCheck(HObject ho_Image, HObject hoImage,HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	s_Status DerivateCheck(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	s_Status FFTCheck(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);

	//读参数
	s_Status ReadPara(CString strFile);

	//写参数
	s_Status WritePara(CString strFile, const s_ALGCheckParam sAlgCheckParam, int nAppType);

	s_Status WritePara(CString strFile, const s_RegionProperty sRegionProperty, int nAppType);

	//更新检测参数函数
	s_Status UpdateParam(list<s_RegionProperty> &lstRegion);

	//保存检测模板函数
	s_Status SaveCheckModel();

	//  [5/20/2019 zhaoliang]转换halcon图像到MAT类型
	cv::Mat HImageToIplImage(HObject &Hobj);
	static cv::Mat HObject2Mat(HObject &Hobj);
	static HObject Mat2HObject(cv::Mat &Img);
	//  [5/20/2019 zhaoliang] 用深度学习对缺陷图像进行分类
	BOOL DLClassifyErrType(HObject &Hobj, string &strClass, float &dProb);

	//  [5/20/2019 zhaoliang 转换深度学习结果与实际结果对应
	BOOL ConvertDLToReal(string strClass, LITHIUM_ERROR_TYPE &enumErrType);

	//[7/2/2019 cby Halcon深度学习分类]
	void PreProcessData(HObject Hoimg, HObject *HoimgProcessed, HTuple htClassHandle);
	void Preprocess_dl_Classifier_images(HObject ho_Images, HObject *ho_ImagesPreprocessed,
		HTuple hv_GenParamName, HTuple hv_GenParamValue, HTuple hv_DLClassifierHandle);
	//在线检测具体实现
	void	CopyParam(const s_ALGCheckParam* psCheckParams);
	void    CopyRegParam(s_AlgRegion &sAlgRegion);
	BOOL	gen_polepiece_region(HObject ho_Image, HObject *ho_CheckRegion/*, HTuple hv_Sigma*/);
	BOOL	CheckTrailErr(HObject ho_Image, HObject ho_CheckRegion, HObject *ho_TrailErrReg, BOOL &bHasErr);
	BOOL	CheckSplitErr(HObject ho_Image, HObject ho_CheckRegion, HObject *ho_SplitErrReg, BOOL &bHasErr);
	BOOL	CheckGeneralErr(HObject ho_Image, HObject ho_RegionCheck, HObject *ho_ClassifyErrReg, HTuple *hv_ClassifyTuple, BOOL &bHasErr, int nCheckMode);
	BOOL	ClassifyErrType(HObject ho_Image, HObject ho_WhiteErrReg, HObject ho_BlackErrReg, HObject *ho_ClassifyErrReg, HTuple *hv_ClassifyTuple, int nCheckMode);
	BOOL	GetErrResult(int nRegID, int nErrType, HObject ho_ErrReg, s_CheckResult &sCheckResult, BOOL bIsZoomCheck = FALSE,BOOL bIsLowCotrastLine=FALSE);
	void	set_error_description(int nErrorType, char* cErrorDescription);
	//  [3/18/2023 zhaoliang]重载 通过设定尺寸区分同类型缺陷的大小尺寸
	void	set_error_description(int nErrorType, char* cErrorDescription,BOOL bIsBigErr);

	//  [3/19/2023 zhaoliang]设置缺陷对应的示意图显示名称
	void	Set_ErrName_DefectShow(int nErrorType, char* cErrorDescription, BOOL bIsBigErr);

	//合并图像生成工位的大图-Halcon方式
	s_Status	MergeWorkStationImageHal(list<s_HalconImageInfo> lstHalconImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage);
	//合并图像生成工位的大图-指针方式
	BOOL	MergeWorkStationImagePointer(list<s_AlgImageInfo >lstsAlgImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage);
	int  m_nOverlap;//拼图像素
	int  m_nImageWidthPixel;//图像宽度像素数目
	vector<s_ImagePixelRange>   m_vecnImageWidthPixel;//图像宽度像素数目容器
	HObject  m_hoLeftImage;
	HObject  m_hoRightImage;
	CWinThread *m_pthread;
	s_CamCheckResult  m_sCamCheckResult;
	vector<s_CamCheckResult> m_vecsCamCheckResult;
	list<s_HalconImageInfo>::iterator  m_itsHalconImage;
	list<s_AlgImageInfo>::const_iterator m_itAlgImageInfo;
	list<s_StationImageInfo>::iterator m_itsStatImage;
	list<s_OverLapRange>::iterator m_itOverLap;
	CRect m_cRectAutoExtRegionInfo;
	BOOL CCheck::MergeWorkStationImage(list<s_HalconImageInfo> lstHalconImageInfo, s_AlgInitParam sAlgInitParam, HObject* hoMergeImage);
	BOOL    MergeErrorResult(vector<s_CamCheckResult> vecsCamCheckResult, vector<CRect>vecAutoExtRegionInfo, s_CheckResult &sCheckResult);
	s_Status   AutoExtractRegion(const s_AutoExtParam sAutoExtParam, HObject hoImg, HObject &hoRegion,BOOL bAlg=TRUE);
	//数据转换为Halcon图像
	BOOL	 ByteToHal(s_AlgImageInfo sAlgImageInfo, HObject &hoImage);
	//测量钜区域提取
	void    MeasureExtractRegion(int nMeasureNum, HObject hoImage, HTuple hvRangeWid, HTuple hvAmplitudeThreshold, HTuple hvROIWid, HTuple hvMeasureSmooth, HObject *hoRegion);
	//缺陷分类函数
	//int    ErrorClass(HObject hoImage, HObject hoErrorRegion, HTuple htMean, int nCheckType, int nRealNum, s_CheckResult &sCheckResult);
	int CCheck::ErrorClass(HObject hoSrcImage, HObject hoImage, HObject hoErrorRegion, HTuple htMeanIni, int nCheckType, int nRealNum, s_CheckResult &sCheckResult);
	//自动提取丝物检测函数
	s_Status CheckSilk(HObject hoImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	//固定区域丝物检测
	s_Status SilkCheck(HObject hoImage, s_AlgRegion sAlgRegion, s_CheckResult &sCheckResult);
	//融合检测函数
	s_Status MeargeCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult);
	//单图检测函数
	s_Status SingleCheck(const s_AlgCheckInputParam& sAlgCheckInputParam, list<s_HalconImageInfo> lstHalconImage, s_AlgCheckOutputParam *sAlgCheckOutputResult);
	//获取缺陷类别函数
	void CCheck::ReadErrorType();
	void CCheck::GetErrType(string s_LeiBie, LITHIUM_ERROR_TYPE &ErrType);
	void CCheck::GetModelPathvecGlobalModelPath(CString &strModelPath, vector<CString> &vecStrGlobalModelPath);
	void CCheck::GetModelPathvecGlobalModelPathPart1(CString strModelPath, CString &strModelStandPath);
	static	BOOL  CCheck::SecondThresholdCheck(HObject  hoImage, HObject hoCheckRegion, BOOL bLight, HObject& hoErrRegion);
	//s_Status CCheck::SingleGrayCheck(HObject ho_Image, HObject hoReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	s_Status CCheck::SingleGrayCheck(HObject hoSrcImage, HObject hoImage, HObject hoReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	//单张图像检测流程
	s_Status   CCheck::SingleCheckTask(s_CamCheckResult  sCamCheckResult, list<s_HalconImageInfo>::iterator  itsHalconImage, list<s_AlgImageInfo>::const_iterator itAlgImageInfo,
		list<s_StationImageInfo>::iterator  itsStatImage, list<s_OverLapRange>::iterator  itOverLap,
		vector<s_CamCheckResult>& vecsCamCheckResult, vector<CRect>& vecAutoExtRegionInfo);
	s_Status   CCheck::SingleCheckTask();
	s_Status CCheck::GrayCheck(HObject ho_Image, HObject hoImage, vector<HObject> vecReducedImage, HObject hoLeftEdgeReducedImage, HObject hoRightEdgeReducedImage, CFGDATA Cfgdata, s_CheckResult &sCheckResult);
	vector<s_ProductEdge>   m_vecProductEdge;
	//获取材料边界在单个相机中的位置
	BOOL  CCheck::GetProductEdgePosInSingleCam(int nLeft, int nRight, vector<s_ProductEdge> &  vecsProductEdge);
	BOOL   m_bSmallWidthProduct;
	BOOL   m_bFirst;
	//  [11/8/2022 zhaoliang]增加缺陷总数
	HTuple m_hvErrNum;
	CString m_sClientName;		//现场名称 [2/21/2023 ZhangD]
	s_StiffFilamentParam m_sStiffFilamentParam;
	void CCheck::GetStiffFilamentParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
	void CCheck::ReadStiffFilamentParam(CString strFileName);
	//  [3/17/2023 zhaoliang]转换结构体为halcon字典类型
	static BOOL CCheck::ConvertStiffFilamentParam2Dict(s_StiffFilamentParam sStiffFilamentParam, HTuple &hv_Dict);
	static BOOL CCheck::ConvertDict2StiffFilamentParam(HTuple hv_Dict,s_StiffFilamentParam &sStiffFilamentParam);
	void CCheck::CopyStiffFilamentParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);

	//  [4/15/2023 zhaoliang]增加浅划痕检测方法
	s_LowCotrastLineParam m_sLowCotrastLineParam;
	void CCheck::GetLowCotrastLineParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
	void CCheck::ReadLowCotrastLineParam(CString strFileName);
	//  [4/15/2023 zhaoliang]转换结构体为halcon字典类型
	static BOOL CCheck::ConvertLowCotrastLineParam2Dict(s_LowCotrastLineParam sLowCotrastLineParam, HTuple &hv_Dict);
	static BOOL CCheck::ConvertDict2LowCotrastLineParam(HTuple hv_Dict, s_LowCotrastLineParam &sLowCotrastLineParam);
	void CCheck::CopyLowCotrastLineParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);
	//  [4/16/2023 zhaoliang]
	static BOOL CCheck::CheckLowCotrastLine(HObject hoImage, HObject &hoErrReg, s_LowCotrastLineParam sLowCotrastLineParam);
	//  [4/16/2023 zhaoliang]多线程使用
	static BOOL CCheck::CheckLowCotrastLine(HObject hoImage, HObject &hoErrReg, HTuple hvLowCotrastLineParam);


	//  [11/5/2023 zhaoliang]增加强色差检测 处理由于压缩导致的4个以下像素消失的缺陷问题
	s_StrgChromatismParam m_sStrgChromatismParam;
	void CCheck::GetStrgChromatismParamParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
	void CCheck::ReadStrgChromatismParam(CString strFileName);
	//  [11/5/2023 zhaoliang]转换结构体为halcon字典类型
	static BOOL CCheck::ConvertStrgChromatismaram2Dict(s_StrgChromatismParam sStrgChromatismParam, HTuple &hv_Dict);
	static BOOL CCheck::ConvertDict2StrgChromatism(HTuple hv_Dict, s_StrgChromatismParam &sStrgChromatismParam);
	void CCheck::CopyStrgChromatismParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);
	//  [11/5/2023 zhaoliang]
	static BOOL CheckStrgChromatism(HObject hoImage, HObject &hoErrDark, HObject &hoErrLight, s_StrgChromatismParam sStrgChromatismParam);
	//  [11/5/2023 zhaoliang]多线程使用
	static BOOL CCheck::CheckStrgChromatism(HObject hoImage, HObject &hoErrDark, HObject &hoErrLight, HTuple hvStrgChromatismParam);


	//  [3/17/2023 zhaoliang]增加图像处理参数
	s_ImageProc m_sImageProc;
	void CCheck::GetImageProParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
	void CCheck::ReadImageProParam(CString strFileName);
	//  [3/17/2023 zhaoliang]转换结构体为halcon字典类型
	static BOOL CCheck::ConvertImageProParam2Dict(s_ImageProc sImageProc,HTuple &hv_Dict);
	//  [3/17/2023 zhaoliang]转换halcon字典类型为结构体
	static BOOL CCheck::ConvertDict2ImageProParam(HTuple hv_Dict,s_ImageProc &sImageProc);
	void CCheck::CopyImageProParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);

	//  [1/20/2026 iforw]增加涂敷区域提取+涂覆率计算
    s_CoatingRateParam m_sCoatingRateParam;
    void CCheck::GetCoatingRateParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
    void CCheck::ReadCoatingRateParam(CString strFileName);
	 //  [1/20/2026 iforw]转换结构体为halcon字典类型
    static BOOL CCheck::ConvertCoatingRateParam2Dict(s_CoatingRateParam sCoatingRateParam, HTuple &hv_Dict);
    //  [1/20/2026 iforw]转换halcon字典类型为结构体
    static BOOL CCheck::ConvertDict2CoatingRateParam(HTuple hv_Dict, s_CoatingRateParam &sCoatingRateParam);
    void CCheck::CopyCoatingRateParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);

	//  [4/1/2026 iforw]分切口屏蔽
	s_CutEdgeParam m_sCutEdgeParam;
	void CCheck::GetCutEdgeParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
    void CCheck::ReadCutEdgeParam(CString strFileName);
    //  [4/1/2026 iforw]转换结构体为halcon字典类型
    static BOOL CCheck::ConvertCutEdgeParam2Dict(s_CutEdgeParam sCutEdgeParam, HTuple &hv_Dict);
    //  [4/1/2026 iforw]转换halcon字典类型为结构体
    static BOOL CCheck::ConvertDict2CutEdgeParam(HTuple hv_Dict, s_CutEdgeParam &sCutEdgeParam);
    void CCheck::CopyCutEdgeParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);



	//  [3/28/2023 zhaoliang]增加相机参数设置 配合相机参数跟着模板执行 适应不同材料的成像不一致问题
	int    m_nCurWorkStationID;
	CString m_strCamSetFile;
	s_CameraParam m_sCameraParam[MAXCAMERACOUNT];
	void CCheck::GetCameraParam(std::list<s_TypeCheckParam>& lstTypeCheckParam, CString strFileName);
	void CCheck::ReadCameraParam(CString strFileName);
	void CCheck::CopyCameraParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);

	//  [4/13/2023 zhaoliang]增加标定参数
	void CCheck::GetCalibrateParam(std::list<s_TypeCheckParam>& lstTypeCheckParam);
	void CCheck::CopyCalibrateParam(std::list<s_TypeCheckParam>::const_iterator lstTypeParam);

	BOOL  CCheck::CheckErr(HObject hoImage, HObject hoMeanHigh, BOOL bCheck, BOOL bLight, HObject &hoThreshReg, int nGrayMin, int nGrayMax, double dTolerance);
	BOOL CCheck::CheckLocalThreshold(HObject hoImage, BOOL bLight, double dTolerance, HObject &hoOutPut);

	//  [3/15/2023 zhaoliang]增加图片非均匀校正功能  nProcType 1: halcon处理 2指针处理
	static int ImageCorrForNonuniformity(HObject &hoImage,int nProcType=2);

	//  [3/15/2023 zhaoliang]生成中心缺陷背景屏蔽图像
	BOOL CCheck::GenMainErrImage(HObject hoImage, HObject hoErr, HObject &hoProcImage, int nProcType=1);

	//  [1/6/2024 zhaoliang]生成所有需要分类的图像
	BOOL GenAllClassifyImage(HObject hoAllErrRegion,HTuple hvSortIndex,HTuple hvNum);
	//  [1/6/2024 zhaoliang]获取所有分类图像的类表
	BOOL GetAllClassify(vector<LITHIUM_ERROR_TYPE> &vecErrorClass);
	HObject m_hoAllClassImage;
	HTuple m_htAllDLClassifierResultHandle;


	// 涂敷区域提取+涂覆率计算 核心函数（纯计算，无任何显示/暂停）
	// 入参1：Image          原始输入图像 (不可修改，const引用传递，避免拷贝)
	// 入参2：MaxWidthRegion 涂敷分析的ROI感兴趣区域 (const引用传递)
	// 入参3：SegNum         分段数量（原代码固定为10，这里传10即可）
	// 返回值：HTuple        按顺序存储每一个分区的涂覆率百分比数值数组
	HTuple GetCoatingRate(const HObject& Image, const HObject& MaxWidthRegion, const HTuple& SegNum, s_CheckResult& sCheckResult);
	 
	//  [4/1/2026 iforw] 获取分切刀口区域
	s_Status GetCutEdgeRegion(const HObject& ho_Image, const HObject& ho_CheckRegion, HObject& ho_CutEdge);

	void ErosionRegion(HObject hoReg, HObject &hoErsionReg);

	//  [8/8/2023 zhaoliang]是使用语言设置类来转换语言
	CLanguageSet m_cLanguage;
    //  [8/8/2023 zhaoliang]获取错误类型文件中的中文名称
	CString GetChineseErrDes(CString str);

	BOOL CCheck::CountTime(HTuple& hv_TimeStart, HTuple& hv_TimeCount, CString str, BOOL bCheckDate = FALSE); //ZhangD
	CString m_sDisPlayPath;
	CLog FlowLog;
	int m_nLeft, m_nRight;
	CMutiLocalThreshCheckAll m_MutiLocalThreshCheckAllLight;
	CMutiLocalThreshCheckAll m_MutiLocalThreshCheckAllDark;
	//  [6/27/2023 zhaoliang]压缩状态的拼接位置坐标
	vector<int> m_vcnMergeLinePos;
	//  [6/27/2023 zhaoliang]增加拼接线区域 屏蔽拼接线附近的缺陷
	void CCheck::MutiLocalCheckStart(HObject hoImage/*list<s_HalconImageInfo> lstHalconImage*/,s_AlgInitParam sAlgInitParam, int nZoomFactor);
	void CCheck::MutiLocalCheckEnd(HObject& hoLightOut, HObject& hoDarkOut);
	BOOL m_bFirstCheck;
	void CCheck::CheckImageOverLapRegionGay(HObject hoImageZoom, vector<int> vc_OverLap, s_AlgCheckOutputParam* sAlgCheckOutputResult);
	BYTE* m_pImageDataSys;      //图像数据
	int m_cx;
	int m_cy;
};

//////////////////////////////////////////////////////////////////////////
// 算法属性设置实现类
class CSetPROP :public CAlgVirtualPROPDLG
{
public:
	CSetPROP();
	virtual ~CSetPROP();
	s_Status m_sStatus;              //执行状态
	CString  m_strTaskName;          //任务名
	CString  m_strAlgName;           //算法名
	CFileOperate    m_FileOperate;   //文件操作
	s_AlgInitParam  m_sAlgInitParam; //全局算法路径
	CCheck          *m_pChecker;     //检测类对象指针

public:
	//属性设置初始化函数
	s_Status Init(const char *strTaskName, const s_AlgInitParam& sAlgInitParam);

	//设置区域算法属性对话框函数;
	s_Status SetAlgParamDlg(const list<s_AlgImageInfo>& lstsAlgImageInfo, \
		const s_RegionProperty & sRegion, BOOL bAllowModify);

	//初始参数设置-新建模板或者需要恢复默认参数调用
	s_Status GetRecommendParam(const HObject hImgSrc, const HObject hValidRegion,
		s_ALGCheckParam &sCheckParams);
	//创建模板
	s_Status CreateModel(const HObject hImgSrc, const HObject hValidRegion,
		const s_ALGCheckParam sCheckParams,
		list<s_RegionProperty>&lstRegion);

	//复制区域函数
	s_Status AlgCopyRegion(const s_AlgImageInfo& sAlgImageInfo, \
		s_RegionProperty& sNewRegion, const s_RegionProperty& sSrcRegion);

	//修改区域函数
	s_Status AlgModifyRegion(const s_AlgImageInfo& sAlgImageInfo, \
		const s_RegionProperty& sSrcRegion, const s_RegionProperty& sNewRegion);

	//删除区域函数
	s_Status AlgDeleteRegion(const list<s_RegionProperty>& lstRegion);

	//得到内部算法类型函数
	s_Status GetAlgorithmInfo(list<s_InnerAlgType>& lstInnerAlgType);

};
#endif // !defined(AFX_CHECK_H__5E5A2CA4_AD34_48EC_A361_7AD2563B9366__INCLUDED_)


