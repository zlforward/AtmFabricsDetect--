/************************************************************************
/* Copyright (c) 2008,     
/* All rights reserved.             
/*                  
/* 文件名称：  PropDlg.h
/* 摘要： 属性对话框。
/*
/* 当前
/* 创建者：   
/* 版本：     1.0
/* 完成日期： 2010年8月8日
/* 说明：     属性对话框中，修改参数、保存参数、参数分析和实现函数
/* 修改人：   
/* 版本：     V2.0
/* 修改时间： 2015-06-04 
/* 修改记录： 1. 格式化框架代码，增强可读性
        2. 删除原先的图像显示方法，更换成HALCON方法进行图像显示
		3. 修改GetHWindowID()函数，添加传出图像控件宽高的结果
************************************************************************/

#if !defined(AFX_PROPDLG_H__8D2BD3EF_2765_4084_BF87_9E390245E887__INCLUDED_)
#define AFX_PROPDLG_H__8D2BD3EF_2765_4084_BF87_9E390245E887__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Check.h"
#include "afxwin.h"
#include "afxcmn.h"
#include "MyList.h"
/////////////////////////////////////////////////////////////////////////////
class CPropDlg : public CDialog
{
public:
	CPropDlg(CWnd* pParent = NULL);  

	enum { IDD = IDD_DIALOG_PROP };
	
	s_AlgImageInfo   m_sAlgImageInfo;       // 图像信息
	s_RegionProperty m_sDstRegionProperty;  // 区域信息
	s_AlgInitParam   m_sAlgInitParam;       // 全局路径
	
	list<s_RegionProperty> lstAlgRegion;
	CCheck           *m_pChecker;           // 外部指针	
	CInnerCheck      *m_pTempChecker;       // 内部指针，临时测试用
	s_Status m_sStatus; 

	int         m_nRangV;          // 滚动条垂直范围
	int         m_nRangH;          // 滚动条水平范围
	int         m_nCurPosx;        // 起始点
	int         m_nCurPosy;        // 终止点
	int         m_nWindowHeight;   // 窗口高度
	int         m_nWindowWidth;    // 窗口宽度
	float	    m_fScaleX;         // 显示比率x
	float	    m_fScaleY;         // 显示比率y
	Hlong       m_lHWindowID;      // HALCON窗口ID
	Hlong       m_lImgWid;         // 图像宽度
	Hlong       m_lImgHei;         // 图像高度
	Hobject     m_hImgSrc;         // 待处理的Halcon图像
	Hobject     m_hImgSrcR;         // 待处理的Halcon图像
	Hobject     m_hImgSrcG;         // 待处理的Halcon图像
	Hobject     m_hImgSrcB;         // 待处理的Halcon图像
	Hobject     m_hDstReg;         // 经过处理的Halcon图像
	Hobject     m_hImgCheck;//待检测图像
	Hobject     m_hImgCheckTemp;//待检测图像备份
    CString   	m_strCheckResult;  // 检测结果

	CScrollBar	m_scrollVer;       //垂直滚动条的控制变量
	CScrollBar	m_scrollHor;       //水平滚动条的控制变量

	list<Hobject> m_lstRstReg;
	/*
	int         m_nRegTZCount; //区域特征数量
	int         m_nRegTZType[20];//区域特征类型
	int         m_nRegTZMaxV[20];//区域特征上限值
	int         m_nRegTZCheckV[20];//区域特征检测值
	int         m_nRegTZMinV[20];//区域特征下限值

	int         m_nZdTzCount;//脏点特征数量
	int         m_nZdType[20];//脏点特征类型
	int         m_nZdTzMaxV[20];//脏点特征上限值
	int         m_nZdTzMinV[20];//脏点特征下限值
	int			m_nZdTzCheckV[20];//脏点特征检测值
	int         m_nZdTzCheckNum[20];//该特征脏点检测数量
	int         m_nZdTzNum[20];//该特征脏点设置数量
	*/

	int         m_nZdtzSelected;
	int         m_nZdtzSelectedGroup;
	int         m_nZdRegSelected;
	list<s_GlzdParam> m_lstZdglParmProDlg;
public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

protected:
	//{{AFX_MSG(CPropDlg)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg void OnDestroy();
	afx_msg void OnButtonTest();
	afx_msg void OnButtonSave();
	afx_msg void OnRadioAuto();
	afx_msg void OnRadioNorm();
	afx_msg void OnRadioSetrate();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void OnKillfocusEditShowrateX();
	afx_msg void OnKillfocusEditShowrateY();
	afx_msg void OnButtonReaddefault();
	afx_msg void OnButtonWritedefault();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
public:
	BOOL m_bPreFinish;//预处理生效
	//int m_nPreAlgType;//预处理方式
	// 获得控件大小
	void GetDlgItemRect(int nID,CWnd *wndParent,LPRECT Client);

	// 获得HALCON的窗口ID和窗口的宽高
	bool GetHWindowID(int nControlID, int& nDlgWidth, int& nDlgHeight, Hlong& lHWindowID);

	void PreCtrControl(int nType,CInnerCheck *pCheck);
	void InitDlgValue();//初始化界面参数
	void InitListCtr();//初始化列表控件
	void ShowListCtr();//列表控件显示
	CString GetRegTzName(int nIndex);
	CString GetZdTzName(int nIndex);
	int GetZdTzType(CString strName);
	void ContronManage();
	void GetDlgPara();//获取界面参数至m_pTempChecker

	CComboBox m_ctrChannel;
	CButton m_ctrLearnGood;
	afx_msg void OnBnClickedCheckLearngood();
	afx_msg void OnBnClickedRadioNo();
	afx_msg void OnBnClickedRadioMean();
	afx_msg void OnBnClickedRadioMedia();
	afx_msg void OnBnClickedRadioGuass();
	afx_msg void OnBnClickedRadioBinomial();
	CComboBox m_ctrCombPara1;
	CComboBox m_ctrCombPara2;
	CComboBox m_ctrCombPara4;
	afx_msg void OnBnClickedBtnPrealg();
	afx_msg void OnCbnSelchangeComboChnnel();
	int m_nPreAlgType;
	int m_nRegShowType;
	CSliderCtrl m_ctrSliderB;
	CSliderCtrl m_ctrSliderW;
	CButton m_ctrRegTZ;
	CMyList m_ctrListRegTZ;
	CButton m_ctrCheckBZDGC;
	CButton m_ctrWZDGC;
	int m_nBZDGC;
	int m_nWZDGC;
	int m_nSigZDAreaMin;
	int m_nAllZDAreaMin;
	CButton m_ctrCheckNZD;
	CMyList m_ctrListZDTZ;
	int m_nRegLowValue;
	int m_nRegHighValue;
	afx_msg void OnBnClickedRadioMargin();
	afx_msg void OnBnClickedRadioFill();
	afx_msg void OnBnClickedBtnLowl();
	afx_msg void OnBnClickedBtnLowr();
	afx_msg void OnBnClickedBtnHighl();
	afx_msg void OnBnClickedBtnHighr();
	afx_msg void OnBnClickedCheckQytz();
	afx_msg void OnCbnSelchangeCombo3();
	afx_msg void OnCbnSelchangeCombo4();
	afx_msg void OnCbnSelchangeCombo5();
	afx_msg void OnBnClickedCheckBzd();
	afx_msg void OnBnClickedCheckWzd();
	afx_msg void OnBnClickedCheckZdgl();
	CComboBox m_ctrCombZdtype;
	afx_msg void OnBnClickedBtnZdtzadd();
	afx_msg void OnLvnItemchangedListZdtz(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnBnClickedBtnZdtzdel();
	afx_msg void OnNMDblclkListZdtz(NMHDR *pNMHDR, LRESULT *pResult);
	int m_nSigAreaCheckV;
	int m_nAllAreaCheckV;
	afx_msg void OnEnChangeEditAllarea();
	int m_nSigAreaCheckWV;
	int m_nAllAreaCheckWV;
	CButton m_ctrShowAll;
	afx_msg void OnBnClickedCheckShowall();
	CListCtrl m_ctrListTQZDTZ;
	afx_msg void OnBnClickedBtnGetzdtz();
	afx_msg void OnLvnItemchangedListTqzdtz(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnStnClickedStaticCheckresult();
	afx_msg void OnEnChangeEdit4();
	int m_nMerDis;
	afx_msg void OnNMClickListZdtz(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnNMClickListTqzdtz(NMHDR *pNMHDR, LRESULT *pResult);
	int m_nErosin;
	afx_msg void OnBnClickedBtnAutolow();
	afx_msg void OnBnClickedBtnAutohigh();
	afx_msg void OnBnClickedBtnAutopara();
	afx_msg void OnBnClickedBtnHs();
	afx_msg void OnBnClickedBtnHy();
	afx_msg void OnBnClickedBtnBy();
	afx_msg void OnBnClickedBtnBs();
	afx_msg void OnBnClickedBtnRegareamin();
	int m_nRegAreaBC;
	int m_nRegLenBC;
	afx_msg void OnBnClickedBtnRegareamax();
	afx_msg void OnBnClickedBtnReglkmin();
	afx_msg void OnBnClickedBtnReglkmax();
};
#endif // !defined(AFX_PROPDLG_H__8D2BD3EF_2765_4084_BF87_9E390245E887__INCLUDED_)
