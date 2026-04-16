// PropDlg.cpp : implementation file
//
/************************************************************************
/* Copyright (c) 2008,     
/* All rights reserved.             
/*                  
/* 文件名称：  PropDlg.cpp
/* 摘要： 属性对话框。
/*
/* 当前版本： 1.0
/* 创建者：   
/* 完成日期： 2010年8月8日
/* 说明：     属性对话框中，修改参数、保存参数、参数分析和实现函数
/* 修改人：   
/* 版本：     V2.0
/* 修改时间： 2015-06-04 
/* 修改记录： 1. 格式化框架代码，增强可读性。
        2. 根据HALCON显示图像的方法，修改了OnRadioAuto()、OnRadioNorm()
           以及OnRadioSetrate()函数中的显示操作代码。
		3. 对话框初始化函数OnInitDialog()中已添加按区域信息裁切出待测
		   区域图像，并将其显示在图像控件中。
************************************************************************/
#include "stdafx.h"
#include "AlgStainDetect.h"
#include "PropDlg.h"
#include "DlgCheckArea.h"
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define REGTZCOUNT 2

/////////////////////////////////////////////////////////////////////////////
CPropDlg::CPropDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPropDlg::IDD, pParent)
	, m_nPreAlgType(0)
	, m_nRegShowType(0)
	, m_nBZDGC(0)
	, m_nWZDGC(0)
	, m_nSigZDAreaMin(0)
	, m_nAllZDAreaMin(0)
	, m_nRegLowValue(0)
	, m_nRegHighValue(0)
	, m_nSigAreaCheckV(0)
	, m_nAllAreaCheckV(0)
	, m_nSigAreaCheckWV(0)
	, m_nAllAreaCheckWV(0)
	, m_nMerDis(0)
	, m_nErosin(0)
	, m_nRegAreaBC(500)
	, m_nRegLenBC(200)
{
	
	m_fScaleX = 1.0;
	m_fScaleY = 1.0;
	m_nRangV  = 0;
	m_nRangH  = 0; 
	m_nCurPosx = 0; 
	m_nCurPosy = 0;      
	m_nWindowHeight = 0;  
	m_nWindowWidth  = 0;   
	m_lHWindowID = -1;    
	m_lImgWid    = 0;      
	m_lImgHei    = 0;       
	gen_empty_obj(&m_hImgSrc); 

	m_strCheckResult = _T("");
    
	m_pChecker     = NULL;
	m_pTempChecker = NULL;
	m_nPreAlgType=0;
	m_nZdtzSelected=-1;
	/*
	for(int i=0;i<20;i++)
	{
		m_nRegTZMaxV[i] = 999999;
		m_nRegTZMinV[i] = 0;
		m_nRegTZCheckV[i] = 0;

	}
	*/
	m_nRegShowType=0;

	m_nZdRegSelected=-1;
	m_nZdtzSelectedGroup=-1;
}

void CPropDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPropDlg)
	DDX_Control(pDX, IDC_SCROLLBAR_VER, m_scrollVer);
	DDX_Control(pDX, IDC_SCROLLBAR_HOR, m_scrollHor);
	DDX_Text(pDX, IDC_STATIC_CHECKRESULT, m_strCheckResult);
	DDX_Text(pDX, IDC_EDIT_SHOWRATE_X, m_fScaleX);
	DDX_Text(pDX, IDC_EDIT_SHOWRATE_Y, m_fScaleY);
	//}}AFX_DATA_MAP
	DDX_Control(pDX, IDC_COMBO_CHNNEL, m_ctrChannel);
	DDX_Control(pDX, IDC_COMBO3, m_ctrCombPara1);
	DDX_Control(pDX, IDC_COMBO4, m_ctrCombPara2);
	DDX_Control(pDX, IDC_COMBO5, m_ctrCombPara4);
	DDX_Radio(pDX, IDC_RADIO_NO, m_nPreAlgType);
	DDX_Radio(pDX, IDC_RADIO_MARGIN, m_nRegShowType);
	DDX_Control(pDX, IDC_SLIDER_B, m_ctrSliderB);
	DDX_Control(pDX, IDC_SLIDER_W, m_ctrSliderW);
	DDX_Control(pDX, IDC_CHECK_QYTZ, m_ctrRegTZ);
	DDX_Control(pDX, IDC_LIST_REGTZ, m_ctrListRegTZ);
	DDX_Control(pDX, IDC_CHECK_BZD, m_ctrCheckBZDGC);
	DDX_Control(pDX, IDC_CHECK_WZD, m_ctrWZDGC);
	DDX_Text(pDX, IDC_EDIT_BZD, m_nBZDGC);
	DDX_Text(pDX, IDC_EDIT_WZD, m_nWZDGC);
	DDX_Text(pDX, IDC_EDIT_SAREA, m_nSigZDAreaMin);
	DDX_Text(pDX, IDC_EDIT_ALLAREA, m_nAllZDAreaMin);
	DDX_Control(pDX, IDC_CHECK_ZDGL, m_ctrCheckNZD);
	DDX_Control(pDX, IDC_LIST_ZDTZ, m_ctrListZDTZ);
	DDX_Text(pDX, IDC_EDIT_LOWVALUE, m_nRegLowValue);
	DDX_Text(pDX, IDC_EDIT_HIGHVALUE, m_nRegHighValue);
	DDX_Control(pDX, IDC_COMBO_ZDTYPE, m_ctrCombZdtype);
	DDX_Text(pDX, IDC_EDIT_SIGAREAMIN, m_nSigAreaCheckV);
	DDX_Text(pDX, IDC_EDIT_ALLAREAMIN, m_nAllAreaCheckV);
	DDX_Text(pDX, IDC_EDIT_SIGAREAMINW, m_nSigAreaCheckWV);
	DDX_Text(pDX, IDC_EDIT_ALLAREAMINW, m_nAllAreaCheckWV);
	DDX_Control(pDX, IDC_CHECK_SHOWALL, m_ctrShowAll);
	DDX_Control(pDX, IDC_LIST_TQZDTZ, m_ctrListTQZDTZ);
	DDX_Text(pDX, IDC_EDIT_MERGDIS, m_nMerDis);
	DDX_Text(pDX, IDC_EDIT_EROSION, m_nErosin);
	DDX_Text(pDX, IDC_EDIT_REGTZAREABC, m_nRegAreaBC);
	DDX_Text(pDX, IDC_EDIT_REGTZLENBC, m_nRegLenBC);
}

BEGIN_MESSAGE_MAP(CPropDlg, CDialog)
	//{{AFX_MSG_MAP(CPropDlg)
	ON_WM_PAINT()
	ON_WM_DESTROY()
	ON_BN_CLICKED(IDC_BUTTON_TEST, OnButtonTest)
	ON_BN_CLICKED(IDC_BUTTON_SAVE, OnButtonSave)
	ON_BN_CLICKED(IDC_RADIO_AUTO, OnRadioAuto)
	ON_BN_CLICKED(IDC_RADIO_NORM, OnRadioNorm)
	ON_BN_CLICKED(IDC_RADIO_SETRATE, OnRadioSetrate)
	ON_WM_HSCROLL()
	ON_WM_VSCROLL()
	ON_EN_KILLFOCUS(IDC_EDIT_SHOWRATE_X, OnKillfocusEditShowrateX)
	ON_EN_KILLFOCUS(IDC_EDIT_SHOWRATE_Y, OnKillfocusEditShowrateY)
	ON_BN_CLICKED(IDC_BUTTON_READDEFAULT, OnButtonReaddefault)
	ON_BN_CLICKED(IDC_BUTTON_WRITEDEFAULT, OnButtonWritedefault)
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDC_RADIO_NO, &CPropDlg::OnBnClickedRadioNo)
	ON_BN_CLICKED(IDC_RADIO_MEAN, &CPropDlg::OnBnClickedRadioMean)
	ON_BN_CLICKED(IDC_RADIO_MEDIA, &CPropDlg::OnBnClickedRadioMedia)
	ON_BN_CLICKED(IDC_RADIO_GUASS, &CPropDlg::OnBnClickedRadioGuass)
	ON_BN_CLICKED(IDC_RADIO_BINOMIAL, &CPropDlg::OnBnClickedRadioBinomial)
	ON_BN_CLICKED(IDC_BTN_PREALG, &CPropDlg::OnBnClickedBtnPrealg)
	ON_CBN_SELCHANGE(IDC_COMBO_CHNNEL, &CPropDlg::OnCbnSelchangeComboChnnel)
	ON_BN_CLICKED(IDC_RADIO_MARGIN, &CPropDlg::OnBnClickedRadioMargin)
	ON_BN_CLICKED(IDC_RADIO_FILL, &CPropDlg::OnBnClickedRadioFill)
	ON_BN_CLICKED(IDC_BTN_LOWL, &CPropDlg::OnBnClickedBtnLowl)
	ON_BN_CLICKED(IDC_BTN_LOWR, &CPropDlg::OnBnClickedBtnLowr)
	ON_BN_CLICKED(IDC_BTN_HIGHL, &CPropDlg::OnBnClickedBtnHighl)
	ON_BN_CLICKED(IDC_BTN_HIGHR, &CPropDlg::OnBnClickedBtnHighr)
	ON_BN_CLICKED(IDC_CHECK_QYTZ, &CPropDlg::OnBnClickedCheckQytz)
	ON_CBN_SELCHANGE(IDC_COMBO3, &CPropDlg::OnCbnSelchangeCombo3)
	ON_CBN_SELCHANGE(IDC_COMBO4, &CPropDlg::OnCbnSelchangeCombo4)
	ON_CBN_SELCHANGE(IDC_COMBO5, &CPropDlg::OnCbnSelchangeCombo5)
	ON_BN_CLICKED(IDC_CHECK_BZD, &CPropDlg::OnBnClickedCheckBzd)
	ON_BN_CLICKED(IDC_CHECK_WZD, &CPropDlg::OnBnClickedCheckWzd)
	ON_BN_CLICKED(IDC_CHECK_ZDGL, &CPropDlg::OnBnClickedCheckZdgl)
	ON_BN_CLICKED(IDC_BTN_ZDTZADD, &CPropDlg::OnBnClickedBtnZdtzadd)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_ZDTZ, &CPropDlg::OnLvnItemchangedListZdtz)
	ON_BN_CLICKED(IDC_BTN_ZDTZDEL, &CPropDlg::OnBnClickedBtnZdtzdel)
	ON_NOTIFY(NM_DBLCLK, IDC_LIST_ZDTZ, &CPropDlg::OnNMDblclkListZdtz)
	ON_EN_CHANGE(IDC_EDIT_ALLAREA, &CPropDlg::OnEnChangeEditAllarea)
	ON_BN_CLICKED(IDC_CHECK_SHOWALL, &CPropDlg::OnBnClickedCheckShowall)
	ON_BN_CLICKED(IDC_BTN_GETZDTZ, &CPropDlg::OnBnClickedBtnGetzdtz)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TQZDTZ, &CPropDlg::OnLvnItemchangedListTqzdtz)
	ON_STN_CLICKED(IDC_STATIC_CHECKRESULT, &CPropDlg::OnStnClickedStaticCheckresult)
	ON_EN_CHANGE(IDC_EDIT4, &CPropDlg::OnEnChangeEdit4)
	ON_NOTIFY(NM_CLICK, IDC_LIST_ZDTZ, &CPropDlg::OnNMClickListZdtz)
	ON_NOTIFY(NM_CLICK, IDC_LIST_TQZDTZ, &CPropDlg::OnNMClickListTqzdtz)
	ON_BN_CLICKED(IDC_BTN_AUTOLOW, &CPropDlg::OnBnClickedBtnAutolow)
	ON_BN_CLICKED(IDC_BTN_AUTOHIGH, &CPropDlg::OnBnClickedBtnAutohigh)
	ON_BN_CLICKED(IDC_BTN_AUTOPARA, &CPropDlg::OnBnClickedBtnAutopara)
	ON_BN_CLICKED(IDC_BTN_HS, &CPropDlg::OnBnClickedBtnHs)
	ON_BN_CLICKED(IDC_BTN_HY, &CPropDlg::OnBnClickedBtnHy)
	ON_BN_CLICKED(IDC_BTN_BY, &CPropDlg::OnBnClickedBtnBy)
	ON_BN_CLICKED(IDC_BTN_BS, &CPropDlg::OnBnClickedBtnBs)
	ON_BN_CLICKED(IDC_BTN_REGAREAMIN, &CPropDlg::OnBnClickedBtnRegareamin)
	ON_BN_CLICKED(IDC_BTN_REGAREAMAX, &CPropDlg::OnBnClickedBtnRegareamax)
	ON_BN_CLICKED(IDC_BTN_REGLKMIN, &CPropDlg::OnBnClickedBtnReglkmin)
	ON_BN_CLICKED(IDC_BTN_REGLKMAX, &CPropDlg::OnBnClickedBtnReglkmax)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPropDlg message handlers

void CPropDlg::OnOK() 
{
	// TODO: Add extra validation here
	
	CDialog::OnOK();
}

// 画图
void CPropDlg::OnPaint() 
{
	CPaintDC dc(this); // device context for painting
	UpdateData(TRUE);

	clear_window(m_lHWindowID);

	if (m_nRegShowType ==0 )
	{
		set_draw(m_lHWindowID,"margin");
	}
	else
	{
		set_draw(m_lHWindowID,"fill");
	}

	disp_obj(m_hImgCheck,m_lHWindowID);

	set_color(m_lHWindowID, "red");

	int i=0;
	if (m_lstRstReg.size()>0)
	{
		list<Hobject>::iterator regIt;
		regIt = m_lstRstReg.begin();
		for (;regIt!=m_lstRstReg.end();regIt++,i++)
		{
			if (i == m_nZdRegSelected)
			{
				set_color(m_lHWindowID, "yellow");
				//m_nZdRegSelected = -1;
			}
			else
			{
				set_color(m_lHWindowID, "red");
			}
			disp_obj(*regIt,m_lHWindowID);
		}
	}
	else
	{
		disp_obj(m_hDstReg,m_lHWindowID);
	}

	if (m_nZdtzSelectedGroup>=0 && 
		m_pTempChecker->m_lstGlzdReg.size()>0)
	{
		list<s_GlzdReg>::iterator sRetIT;
		sRetIT = m_pTempChecker->m_lstGlzdReg.begin();
		for (;sRetIT!=m_pTempChecker->m_lstGlzdReg.end();sRetIT++)
		{
			if (sRetIT->nGoup == m_nZdtzSelectedGroup)
			{
				set_color(m_lHWindowID, "yellow");
				disp_obj(sRetIT->hReg,m_lHWindowID);
				set_color(m_lHWindowID, "red");
			}
		}
		//m_nZdtzSelectedGroup=-1;
	}
}

// 对话框初始化
BOOL CPropDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	m_ctrChannel.ResetContent();

	CheckRadioButton(IDC_RADIO_AUTO, //第一个参数为该组的第一个单选按钮的ID  		
		IDC_RADIO_SETRATE,           //第二个参数为该组的最后一个单选按钮的ID  		
		IDC_RADIO_AUTO); 

	//获取HALCON窗口ID
	GetHWindowID(IDC_PIC, m_nWindowWidth, m_nWindowHeight, m_lHWindowID);
	
	//获取HALCON图像
	Hobject HImg, hRegion;	

	m_pTempChecker = new CInnerCheck;
	m_pTempChecker->m_sNoCheckRegion = lstAlgRegion;
	m_pTempChecker->m_sAlgImageInfo = m_sAlgImageInfo;
	m_pTempChecker->Init(m_pChecker->m_strTaskName,m_pChecker->m_sAlgInitParam,m_sDstRegionProperty,TRUE);

	m_pTempChecker->GenCheckImage(m_hImgSrc);	
	m_hDstReg = m_pTempChecker->m_hDstReg;
	
	get_image_size(m_hImgSrc, &m_lImgWid, &m_lImgHei);
	
	//显示图像
	OnRadioAuto();

	m_ctrListTQZDTZ.ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_RST)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_CHECKRESULT)->ShowWindow(SW_SHOW);

	m_lstRstReg.clear();

	m_ctrShowAll.SetCheck(1);
	InitListCtr();//初始化列表控件
	InitDlgValue();//初始化界面参数	
	ShowListCtr();//列表控件显示

	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;

	m_nPreAlgType = m_pTempChecker->m_nAlgPreType;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);
	ContronManage();
	GetDlgItem(IDC_BTN_REGAREAMIN)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_REGAREAMAX)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_REGLKMIN)->EnableWindow(FALSE);
	GetDlgItem(IDC_BTN_REGLKMAX)->EnableWindow(FALSE);
	UpdateData(FALSE);
	
	return TRUE;  
}
bool CPropDlg::GetHWindowID(int nControlID, int& nDlgWidth, int& nDlgHeight, Hlong& lHWindowID)
{
	CRect rect;
	CWnd  *pWnd;
	Hlong lWndID;
	lWndID = (Hlong)GetDlgItem(nControlID)->m_hWnd;

	pWnd = GetDlgItem(nControlID);
	pWnd->GetClientRect(&rect);
	pWnd->MapWindowPoints(this, &rect);

	nDlgWidth  = rect.Width();
	nDlgHeight = rect.Height();
	
	set_window_attr("border_width",0);	
	set_check("~father");
	open_window(0, 0, nDlgWidth, nDlgHeight, lWndID, "visible", "", &lHWindowID);
	set_window_type("WIN32-Window");
	set_check("father");
	set_part(lHWindowID, 0, 0, nDlgHeight-1, nDlgWidth-1);
	set_part_style(lHWindowID, 0);
	set_draw(lHWindowID, "margin");  
	return true;
}
// 对话框退出释放空间
void CPropDlg::OnDestroy() 
{
	CDialog::OnDestroy();
	
	if (m_pTempChecker)
	{
		m_pTempChecker->Free();
		delete m_pTempChecker;
		m_pTempChecker = NULL;
	}
}

// 检测
void CPropDlg::OnButtonTest() 
{
	m_nZdtzSelectedGroup = -1;
	m_nZdRegSelected = -1;
	GetDlgPara();
	s_InnerCheckInputParam sAlgCheckInput;
	sAlgCheckInput.sAlgImageInfo   = m_sAlgImageInfo;
	sAlgCheckInput.sRegionProperty = m_sDstRegionProperty;
	s_InnerCheckOutputParam sAlgCheckOutput;
	m_pTempChecker->Check(sAlgCheckInput,&sAlgCheckOutput,FALSE);
	
	if (sAlgCheckOutput.sErrorInfo.bytErrorType!=0)
	{
		m_strCheckResult.Format("%s",sAlgCheckOutput.sErrorInfo.cErrorDescription);
	}
	else
	{
		m_strCheckResult.Format("正常");
	}

	m_lstRstReg.clear();
	m_lstRstReg = m_pTempChecker->m_lstResultReg;
	m_ctrListTQZDTZ.ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_RST)->ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_CHECKRESULT)->ShowWindow(SW_SHOW);

	ShowListCtr();
	m_nSigAreaCheckV = m_pTempChecker->m_nZdSigAreaMinCheckV;
	m_nAllAreaCheckV = m_pTempChecker->m_nZdAllAreaMinCheckV;

	m_nSigAreaCheckWV = m_pTempChecker->m_nZdSigAreaMinCheckWV;
	m_nAllAreaCheckWV = m_pTempChecker->m_nZdAllAreaMinCheckWV;
	UpdateData(FALSE);

	m_hImgCheck = m_pTempChecker->m_hImageCheck;
	PostMessage(WM_PAINT);

	GetDlgItem(IDC_BTN_GETZDTZ)->EnableWindow(TRUE);

	GetDlgItem(IDC_BTN_REGAREAMIN)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_REGAREAMAX)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_REGLKMIN)->EnableWindow(TRUE);
	GetDlgItem(IDC_BTN_REGLKMAX)->EnableWindow(TRUE);

}

// 保存
void CPropDlg::OnButtonSave() 
{
	// TODO: Add your control notification handler code here
//	m_pChecker->m_sCheckPara = m_pTempChecker->m_sCheckPara;// 这里需要添加代码
	GetDlgPara();
	m_pTempChecker->WritePara(m_pTempChecker->m_strParaIni);
	OnOK();
}

// 合适缩放显示
void CPropDlg::OnRadioAuto() // 合适时，全屏缩放显示
{
	// TODO: Add your control notification handler code here
	m_nRangH   = 0;
	m_nRangV   = 0;
	m_nCurPosy = 0;
	m_nCurPosx = 0;
	m_fScaleX  = (float)((m_nWindowWidth)/m_lImgWid);
	m_fScaleY  = (float)((m_nWindowHeight)/m_lImgHei);
	UpdateData(FALSE);
	
	// 屏蔽滚动条
	GetDlgItem(IDC_SCROLLBAR_HOR)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_SCROLLBAR_VER)->ShowWindow(SW_HIDE);

	// 显示比率
	GetDlgItem(IDC_EDIT_SHOWRATE_X)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_SHOWRATE_Y)->EnableWindow(FALSE);
	
	set_part(m_lHWindowID, 0, 0, m_lImgHei-1, m_lImgWid-1);
	
	CRect rect;
	GetDlgItemRect(IDC_PIC,this,&rect);
	InvalidateRect(rect,TRUE);// 清屏	
}

// 原始显示
void CPropDlg::OnRadioNorm() 
{
	// TODO: Add your control notification handler code here
	m_nRangH   = 0;
	m_nRangV   = 0;
	m_nCurPosy = 0;
	m_nCurPosx = 0;
	m_fScaleX  = (float)1.0;
	m_fScaleY  = (float)1.0;
	UpdateData(FALSE);

	// 判断是否应该存在滚动条
	BOOL bHorFlag = FALSE;// 横滚动条是否存在
	BOOL bVerFlag = FALSE;// 竖滚动条是否存在
	if (m_nWindowHeight<m_lImgHei)
	{
		bVerFlag = TRUE;
		m_nRangV = (int)m_lImgHei-m_nWindowHeight;
		
		m_scrollVer.SetScrollRange (0,m_nRangV);
		m_scrollVer.SetScrollPos (0);
		m_nCurPosy = m_nRangV;
	}
	if (m_nWindowWidth<m_lImgWid)
	{
		bHorFlag = TRUE;
		m_nRangH = (int)m_lImgWid - m_nWindowWidth;
		m_scrollHor.SetScrollRange (0,m_nRangH);
		m_scrollHor.SetScrollPos (m_nCurPosx);
	}
	if (bHorFlag)
	{
		GetDlgItem(IDC_SCROLLBAR_HOR)->ShowWindow(SW_SHOW);
	}
	else
	{
		GetDlgItem(IDC_SCROLLBAR_HOR)->ShowWindow(SW_HIDE);
	}
	if (bVerFlag)
	{
		GetDlgItem(IDC_SCROLLBAR_VER)->ShowWindow(SW_SHOW);
	}
	else
	{
		GetDlgItem(IDC_SCROLLBAR_VER)->ShowWindow(SW_HIDE);
	}
	// 显示比率
	GetDlgItem(IDC_EDIT_SHOWRATE_X)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_SHOWRATE_Y)->EnableWindow(FALSE);
	set_window_extents(m_lHWindowID,0,0,m_nWindowWidth,m_nWindowHeight);
	set_part(m_lHWindowID,0,0,(m_nWindowHeight-1)/m_fScaleY,(m_nWindowWidth-1)/m_fScaleX);
	CRect rect;
	GetDlgItemRect(IDC_PIC,this,&rect);
	InvalidateRect(rect,TRUE);// 清屏
}

// 设定比率显示
void CPropDlg::OnRadioSetrate() 
{
	// TODO: Add your control notification handler code here
	m_nRangH   = 0;
	m_nRangV   = 0;
	m_nCurPosy = 0;
	m_nCurPosx = 0;
	UpdateData(TRUE);

	// 判断是否应该存在滚动条
	BOOL bHorFlag = FALSE;// 横滚动条是否存在
	BOOL bVerFlag = FALSE;// 竖滚动条是否存在
	if (m_nWindowHeight<int(m_lImgHei*m_fScaleY))
	{
		bVerFlag = TRUE;
		m_nRangV = int(m_lImgHei*m_fScaleY)-m_nWindowHeight;
		
		m_scrollVer.SetScrollRange (0,m_nRangV);
		m_scrollVer.SetScrollPos (0);
		m_nCurPosy = m_nRangV;
	}
	if (m_nWindowWidth<int(m_lImgWid*m_fScaleX))
	{
		bHorFlag = TRUE;
		m_nRangH = int(m_lImgWid*m_fScaleX) - m_nWindowWidth;
		m_scrollHor.SetScrollRange (0,m_nRangH);
		m_scrollHor.SetScrollPos (m_nCurPosx);
	}
	if (bHorFlag)
	{
		GetDlgItem(IDC_SCROLLBAR_HOR)->ShowWindow(SW_SHOW);
	}
	else
	{
		GetDlgItem(IDC_SCROLLBAR_HOR)->ShowWindow(SW_HIDE);
	}
	if (bVerFlag)
	{
		GetDlgItem(IDC_SCROLLBAR_VER)->ShowWindow(SW_SHOW);
	}
	else
	{
		GetDlgItem(IDC_SCROLLBAR_VER)->ShowWindow(SW_HIDE);
	}
	// 显示比率
	GetDlgItem(IDC_EDIT_SHOWRATE_X)->EnableWindow(TRUE);
	GetDlgItem(IDC_EDIT_SHOWRATE_Y)->EnableWindow(TRUE);
	set_window_extents(m_lHWindowID,0,0,m_nWindowWidth,m_nWindowHeight);
	set_part(m_lHWindowID,0,0,(m_nWindowHeight-1)/m_fScaleY,(m_nWindowWidth-1)/m_fScaleX);
	CRect rect;
	GetDlgItemRect(IDC_PIC,this,&rect);
	InvalidateRect(rect,TRUE);// 清屏	
}

// 水平滚动条响应
void CPropDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
	int nCurPos;
	int nID = pScrollBar->GetDlgCtrlID ();
	CString str;
	
	// 拖动图像水平滚动条
	if (nID==IDC_SCROLLBAR_HOR)
	{
		switch( nSBCode )
		{
		case SB_THUMBPOSITION:
			pScrollBar->SetScrollPos( nPos );
			break;
		case SB_LINERIGHT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos++;
			if( nCurPos > m_nRangH )
				nCurPos = m_nRangH;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_LINELEFT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos--;
			if( nCurPos < 0 )
				nCurPos = 0;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_PAGERIGHT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos += 10;
			if( nCurPos > m_nRangH )
				nCurPos = m_nRangH;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_PAGELEFT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos -= 10;
			if( nCurPos < 0 )
				nCurPos = 0;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_THUMBTRACK:
			pScrollBar->SetScrollPos( nPos );
			break;
		}
		nCurPos = pScrollBar->GetScrollPos(	);
		m_nCurPosx = nCurPos;
		set_part(m_lHWindowID, m_nCurPosy/m_fScaleY, m_nCurPosx/m_fScaleX, 
			(m_nWindowHeight - 1+ m_nCurPosy)/m_fScaleY, 
			(m_nWindowWidth -1 + m_nCurPosx)/m_fScaleX);
		// 清屏
		CRect rect;
		GetDlgItemRect(IDC_PIC,this,&rect);
		InvalidateRect(rect,TRUE);
	}

	if (pScrollBar!=NULL)
	{
		CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
		if(pSlider->GetDlgCtrlID() == IDC_SLIDER_B)
		{
			int n = pSlider->GetPos();
			m_nRegLowValue = n;
			m_pTempChecker->m_nRegLowThreshold = n;

			if (n>=m_pTempChecker->m_nRegHighThreshold)
			{
				m_pTempChecker->m_nRegHighThreshold = n;
				m_nRegHighValue = n;
				m_ctrSliderW.SetPos(n);
			}

			m_hImgCheck = m_hImgCheckTemp;
			m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

			m_lstRstReg.clear();
		}
		else if(pSlider->GetDlgCtrlID() == IDC_SLIDER_W)
		{
			int n = pSlider->GetPos();
			m_nRegHighValue = n;
			m_pTempChecker->m_nRegHighThreshold  = n;
			if (n<=m_pTempChecker->m_nRegLowThreshold)
			{
				m_pTempChecker->m_nRegLowThreshold = n;
				m_nRegLowValue = n;
				m_ctrSliderB.SetPos(n);
			}

			m_hImgCheck = m_hImgCheckTemp;
			m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);
			m_lstRstReg.clear();
		}
	}

	PostMessage(WM_PAINT);

	UpdateData(FALSE);
	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}

// 垂直滚动条响应
void CPropDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
	int nCurPos;
	int nID = pScrollBar->GetDlgCtrlID ();
	CString str;
	if (nID==IDC_SCROLLBAR_VER)
	{
		switch( nSBCode )
		{
		case SB_THUMBPOSITION:
			pScrollBar->SetScrollPos( nPos );
			break;
		case SB_LINERIGHT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos++;
			if( nCurPos > m_nRangV )
				nCurPos = m_nRangV;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_LINELEFT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos--;
			if( nCurPos < 0 )
				nCurPos = 0;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_PAGERIGHT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos += 10;
			if( nCurPos > m_nRangV )
				nCurPos = m_nRangV;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_PAGELEFT:
			nCurPos = pScrollBar->GetScrollPos();
			nCurPos -= 10;
			if( nCurPos < 0 )
				nCurPos = 0;
			pScrollBar->SetScrollPos( nCurPos );
			break;
		case SB_THUMBTRACK:
			pScrollBar->SetScrollPos( nPos );
			break;
		}
		nCurPos = pScrollBar->GetScrollPos();
		m_nCurPosy = nCurPos;
		set_part(m_lHWindowID, m_nCurPosy/m_fScaleY, m_nCurPosx/m_fScaleX, 
			(m_nWindowHeight - 1 + m_nCurPosy)/m_fScaleY, 
			(m_nWindowWidth -1 + m_nCurPosx)/m_fScaleX);
		// 清屏
		CRect rect;
		GetDlgItemRect(IDC_PIC,this,&rect);
		InvalidateRect(rect,TRUE);
	}
	CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
}

// 得到控件大小
//******************************************************************************//
//函数:得到控件大小
//参数:
//	nID         输入，控件ID
//	wndParent   输入，窗口
//	Client      输出，控件区域区域
//返回:
//	
//******************************************************************************//
void  CPropDlg::GetDlgItemRect(int nID,CWnd *wndParent,LPRECT Client)
{
	CRect WinRect,ClientRect;
	wndParent->GetClientRect(&WinRect);
	wndParent->ClientToScreen(&WinRect);
	wndParent->GetDlgItem(nID)->GetWindowRect(&ClientRect);
	Client->left   = ClientRect.left   - WinRect.left;
	Client->top    = ClientRect.top    - WinRect.top;
	Client->right  = ClientRect.right  - WinRect.left;
	Client->bottom = ClientRect.bottom - WinRect.top;
}

void CPropDlg::OnKillfocusEditShowrateX() 
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);
	OnRadioSetrate();
}

void CPropDlg::OnKillfocusEditShowrateY() 
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);
	OnRadioSetrate();
}

void CPropDlg::OnButtonReaddefault() 
{
	// TODO: Add your control notification handler code here
	m_pTempChecker->ReadPara(m_pTempChecker->m_strDefaultParaIni);
	m_ctrChannel.SetCurSel(m_pTempChecker->m_nChannel);
	m_nPreAlgType = m_pTempChecker->m_nAlgPreType;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);

	
	InitDlgValue();//初始化界面参数	
	ShowListCtr();//列表控件显示

	ContronManage();
	UpdateData(FALSE);
}

void CPropDlg::OnButtonWritedefault() 
{
	// TODO: Add your control notification handler code here
	GetDlgPara();
	m_pTempChecker->WritePara(m_pTempChecker->m_strDefaultParaIni);
}
// 对话框回车键不退出
BOOL CPropDlg::PreTranslateMessage(MSG* pMsg) 
{
	// TODO: Add your specialized code here and/or call the base class
	if (pMsg->message == WM_KEYDOWN)
	{
		switch (pMsg->wParam)
		{
		case VK_ESCAPE:
			return TRUE;
			break;
		case VK_RETURN:
			return TRUE;
		default:
			break;
		}
	}	
	return CDialog::PreTranslateMessage(pMsg);
}


void CPropDlg::OnBnClickedCheckLearngood()
{
	
}

void CPropDlg::OnBnClickedRadioNo()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_nPreAlgType = 0;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedRadioMean()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_nPreAlgType = 1;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);

	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedRadioMedia()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_nPreAlgType = 2;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);

	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedRadioGuass()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_nPreAlgType = 3;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);

	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedRadioBinomial()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_nPreAlgType = 4;
	PreCtrControl(m_nPreAlgType,m_pTempChecker);

	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnPrealg()
{
	UpdateData(TRUE);
	m_bPreFinish = FALSE;
	
	if (m_nPreAlgType == 1)//均值滤波
	{
		CString strTemp;
		m_ctrCombPara1.GetWindowText(strTemp);
		int nPara1 = atoi(strTemp);
		m_ctrCombPara2.GetWindowText(strTemp);
		int nPara2 = atoi(strTemp);

		if (nPara1<1 || nPara1>501)
		{
			AfxMessageBox("参数(掩膜宽)超出范围(1-501)");
			return;
		}

		if (nPara2<1 || nPara2>501)
		{
			AfxMessageBox("参数(掩膜高)超出范围(1-501)");
			return;
		}

		if (nPara1%2 == 0)
		{
			AfxMessageBox("参数(掩膜宽)必须为奇数");
			return;
		}

		if (nPara2%2 == 0)
		{
			AfxMessageBox("参数(掩膜高)必须为奇数");
			return;
		}

		//mean_image(m_hImgSrc,&m_hImgPre,nPara1,nPara2);
		m_pTempChecker->m_nYmWAve = nPara1;
		m_pTempChecker->m_nYmHAve = nPara2;
		
		m_bPreFinish = TRUE;
	}
	else if (m_nPreAlgType ==2)//中值滤波
	{
		CString strTemp;
		m_ctrCombPara1.GetWindowText(strTemp);
		CString strType = strTemp;
		if (strType!="circle" && strType!="square")
		{
			AfxMessageBox("参数(掩膜类型)无效");
			return;
		}
		m_ctrCombPara2.GetWindowText(strTemp);
		int nPara2 = atoi(strTemp);
		if (nPara2<0 ||nPara2>4095)
		{
			AfxMessageBox("参数(掩膜大小)无效[1-4095]");
			return;
		}

		m_ctrCombPara4.GetWindowText(strTemp);
		CString strMargin = strTemp;
		if (strMargin != "mirrored" &&
			strMargin != "cyclic" &&
			strMargin != "continued")
		{
			AfxMessageBox("参数(边界处理)无效");
			return;
		}

		//median_image(m_hImgSrc,&m_hImgPre,strType.GetBuffer(strType.GetLength()),
		//	nPara2,strMargin.GetBuffer(strMargin.GetLength()));

		m_pTempChecker->m_strYmTypeMid = strType;
		m_pTempChecker->m_nYmSizeMid = nPara2;
		m_pTempChecker->m_strMarginMid = strMargin;

		m_bPreFinish = TRUE;

	}
	else if (m_nPreAlgType == 3)//高斯滤波
	{
		CString strTemp;

		m_ctrCombPara1.GetWindowText(strTemp);
		int nPara1 = atoi(strTemp);
		if (nPara1<3 ||nPara1>11)
		{
			AfxMessageBox("参数(掩膜大小)无效[3-11]");
			return;
		}

		if (nPara1%2==0)
		{
			AfxMessageBox("参数(掩膜大小)必须是奇数");
			return;
		}
		//gauss_image(m_hImgSrc,&m_hImgPre,nPara1);

		m_pTempChecker->m_nYmSizeGuass = nPara1;
		m_bPreFinish = TRUE;

	}
	else if (m_nPreAlgType == 4)//二项式平滑滤波
	{
		CString strTemp;
		m_ctrCombPara1.GetWindowText(strTemp);
		int nPara1 = atoi(strTemp);
		m_ctrCombPara2.GetWindowText(strTemp);
		int nPara2 = atoi(strTemp);

		if (nPara1<1 || nPara1>37)
		{
			AfxMessageBox("参数(掩膜宽)超出范围(1-37)");
			return;
		}

		if (nPara2<1 || nPara2>37)
		{
			AfxMessageBox("参数(掩膜高)超出范围(1-37)");
			return;
		}

		if (nPara1%2 == 0)
		{
			AfxMessageBox("参数(掩膜宽)必须为奇数");
			return;
		}

		if (nPara2%2 == 0)
		{
			AfxMessageBox("参数(掩膜高)必须为奇数");
			return;
		}

		//binomial_filter(m_hImgSrc,&m_hImgPre,nPara1,nPara2);

		m_pTempChecker->m_nYmWSmooth = nPara1;
		m_pTempChecker->m_nYmHSmooth = nPara2;
		m_bPreFinish = TRUE;
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgSrc;
	m_pTempChecker->m_nAlgPreType = m_nPreAlgType;
	m_pTempChecker->ImgBeforCheck(m_hImgCheck);
	m_hImgCheckTemp = m_hImgCheck;

	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnCbnSelchangeComboChnnel()
{
	// TODO: Add your control notification handler code here
	int nSel = m_ctrChannel.GetCurSel();
	if(m_sAlgImageInfo.nBits == 24)
	{
		if (nSel==0)//R
		{
			m_hImgSrc = m_hImgSrcR;			
		}
		if (nSel==1)//G
		{
			m_hImgSrc = m_hImgSrcR;
		}
		if (nSel==2)//B
		{
			m_hImgSrc = m_hImgSrcR;
		}
		if (nSel==3)
		{
			m_hImgSrc = m_hImgSrcR;
		}
	}

	m_hImgCheck = m_hImgSrc;
	m_hImgCheckTemp = m_hImgCheck;
	m_pTempChecker->m_nChannel = nSel;

	OnRadioAuto();
}

CString CPropDlg::GetRegTzName(int nIndex)
{
	CString str;
	switch (nIndex)
	{
	case 0:
		str.Format("区域面积");
		break;
	case 1:
		str.Format("轮廓长度");
		break;
	case 2:
		str.Format("内外接矩形距离");
		break;
	case 3:
		str.Format("内外接圆距离");
		break;
	default:
		str.Format("");
	}
	return str;
}

void CPropDlg::GetDlgPara()
{
	UpdateData(TRUE);
	int i=0;
	int nCount =0;
	CString str;

	//区域特征
	for (i=0;i<REGTZCOUNT;i++)
	{
		if (m_ctrListRegTZ.GetCheck(i))
		{			
			m_pTempChecker->m_nRegTZType[i] = i;

			str = m_ctrListRegTZ.GetItemText(i,2);
			m_pTempChecker->m_nRegTZMin[i] = atoi(str);
			str = m_ctrListRegTZ.GetItemText(i,4);
			m_pTempChecker->m_nRegTZMax[i] = atoi(str);

			
		}
		else
		{
			m_pTempChecker->m_nRegTZType[i] = -1;
		}
	}
	m_pTempChecker->m_nChannel = m_ctrChannel.GetCurSel();
	m_pTempChecker->m_nRegTZCount = REGTZCOUNT;

	//脏点检测参数
	m_pTempChecker->m_nZdBlackGC = m_nBZDGC;
	m_pTempChecker->m_nZdWriteGC = m_nWZDGC;
	m_pTempChecker->m_nZdSigAreaMin = m_nSigZDAreaMin;
	m_pTempChecker->m_nZdAllAreaMin = m_nAllZDAreaMin;
	m_pTempChecker->m_nMegDis = m_nMerDis;
	m_pTempChecker->m_nErosin = m_nErosin;

	//过滤脏点参数
	s_GlzdSigParam glzdSigParam;
	s_GlzdParam glzdParam;
	int nGoupe=-1;
	m_pTempChecker->m_lstZdglParm.clear();
	BOOL bGet = FALSE;
	for (int i=0;i<40;i++)
	{
		for (int j=0;j<m_ctrListZDTZ.GetItemCount();j++)
		{
			str= m_ctrListZDTZ.GetItemText(j,0);
			nGoupe = atoi(str);
			if (nGoupe == i)
			{
				str = m_ctrListZDTZ.GetItemText(j,1);
				glzdSigParam.nType = GetZdTzType(str);//类型

				str = m_ctrListZDTZ.GetItemText(j,2);
				glzdSigParam.nMin = atoi(str);//下限值

				str = m_ctrListZDTZ.GetItemText(j,3);
				glzdSigParam.nMax = atoi(str);//上限值				
				
				str = m_ctrListZDTZ.GetItemText(j,4);
				glzdSigParam.nCount = atoi(str);//数量

				glzdParam.nGroup = i;
				glzdParam.vsGlzdSigParam.push_back(glzdSigParam);	
				bGet = TRUE;				
			}

		}

		if (bGet)
		{
			m_pTempChecker->m_lstZdglParm.push_back(glzdParam);
			glzdParam.vsGlzdSigParam.clear();
			bGet = FALSE;
		}
		
	}

	/*
	//过滤脏点参数
	nCount=0;
	for (i=0;i<m_ctrListZDTZ.GetItemCount();i++)
	{
		str = m_ctrListZDTZ.GetItemText(i,1);
		m_pTempChecker->m_nZDTZType[nCount] = GetZdTzType(str);
		str = m_ctrListZDTZ.GetItemText(i,2);
		m_pTempChecker->m_nZDTZMax[nCount] = atoi(str);
		str = m_ctrListZDTZ.GetItemText(i,4);
		m_pTempChecker->m_nZDTZMin[nCount] = atoi(str);
		str = m_ctrListZDTZ.GetItemText(i,5);
		m_pTempChecker->m_nZDCount[nCount] = atoi(str);
		nCount++;
	}
	m_pTempChecker->m_nZDTZCount = nCount;
*/
	
	m_pTempChecker->m_nShowALL = m_ctrShowAll.GetCheck();
	return;
}

void CPropDlg::ContronManage()
{
	if (m_ctrRegTZ.GetCheck())
	{
		GetDlgItem(IDC_LIST_REGTZ)->EnableWindow(TRUE);		
	}
	else
	{
		GetDlgItem(IDC_LIST_REGTZ)->EnableWindow(FALSE);	
	}

	if (m_ctrCheckNZD.GetCheck())
	{
		GetDlgItem(IDC_BTN_ZDTZADD)->EnableWindow(TRUE); 
		GetDlgItem(IDC_BTN_ZDTZDEL)->EnableWindow(TRUE);
		GetDlgItem(IDC_COMBO_ZDTYPE)->EnableWindow(TRUE);
		GetDlgItem(IDC_LIST_ZDTZ)->EnableWindow(TRUE);
	} 
	else
	{
		GetDlgItem(IDC_BTN_ZDTZADD)->EnableWindow(FALSE); 
		GetDlgItem(IDC_BTN_ZDTZDEL)->EnableWindow(FALSE);
		GetDlgItem(IDC_COMBO_ZDTYPE)->EnableWindow(FALSE);
		GetDlgItem(IDC_LIST_ZDTZ)->EnableWindow(FALSE);
	}

	if (m_ctrCheckBZDGC.GetCheck())
	{
		GetDlgItem(IDC_EDIT_BZD)->EnableWindow(TRUE);
	} 
	else
	{
		GetDlgItem(IDC_EDIT_BZD)->EnableWindow(FALSE);
	}

	if (m_ctrWZDGC.GetCheck())
	{
		GetDlgItem(IDC_EDIT_WZD)->EnableWindow(TRUE);
	} 
	else
	{
		GetDlgItem(IDC_EDIT_WZD)->EnableWindow(FALSE);
	}
}

CString CPropDlg::GetZdTzName(int nIndex)
{
	CString str;
	switch (nIndex)
	{
	case 0:
		str.Format("面积");
		break;
	case 1:
		str.Format("长度");
		break;
	case 2:
		str.Format("宽");
		break;
	case 3:
		str.Format("高");
		break;
	default:
		str.Format("");
	}
	return str;
}

int CPropDlg::GetZdTzType(CString strName)
{
	if (strName == "面积")
	{
		return 0;
	}
	else if (strName == "长度")
	{
		return 1;
	}
	else if (strName == "宽")
	{
		return 2;
	}
	else if (strName == "高")
	{
		return 3;
	}
	return 0;
}

void CPropDlg::ShowListCtr()
{
	CString strItemTxt;

	m_ctrListRegTZ.DeleteAllItems();
	m_ctrListZDTZ.DeleteAllItems();

	//区域特征显示
	for (int i=0;i<REGTZCOUNT;i++)
	{
		int j = 0;

		//序号
		strItemTxt.Format("%d", i+1);
		m_ctrListRegTZ.InsertItem(i, strItemTxt);

		//区域特征名称
		strItemTxt.Format("%s", GetRegTzName(i));
		m_ctrListRegTZ.SetItemText(i, ++j, strItemTxt);

		//下限值
		strItemTxt.Format("%d", m_pTempChecker->m_nRegTZMin[i]);
		m_ctrListRegTZ.SetItemText(i, ++j, strItemTxt);

		//检测值
		strItemTxt.Format("%d", m_pTempChecker->m_nRegTZCheckV[i]);
		m_ctrListRegTZ.SetItemText(i, ++j, strItemTxt);

		//上限值
		strItemTxt.Format("%d", m_pTempChecker->m_nRegTZMax[i]);
		m_ctrListRegTZ.SetItemText(i, ++j, strItemTxt);

		if (m_pTempChecker->m_nRegTZType[i]>=0)
		{
			m_ctrListRegTZ.SetCheck(i);//区域特征顺序固定
		}
	}

	//脏点特征显示
	int i=0;
	list<s_GlzdParam>::iterator sGpit = m_pTempChecker->m_lstZdglParm.begin();
	for (;sGpit!=m_pTempChecker->m_lstZdglParm.end();sGpit++)
	{
		list<s_GlzdSigParam>::iterator sSGpit = sGpit->vsGlzdSigParam.begin();
		for (;sSGpit!=sGpit->vsGlzdSigParam.end();sSGpit++)
		{
			int j=0;
			//组号
			strItemTxt.Format("%d", sGpit->nGroup);
			m_ctrListZDTZ.InsertItem(i, strItemTxt);

			//脏点特征名称
			strItemTxt.Format("%s", GetZdTzName(sSGpit->nType));
			m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

			//下限值
			strItemTxt.Format("%d", sSGpit->nMin);
			m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

			//上限值
			strItemTxt.Format("%d", sSGpit->nMax);
			m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);
			

			//数量
			strItemTxt.Format("%d", sSGpit->nCount);
			m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

			i++;
		}
	}

	/*
	//脏点特征显示
	for (int i=0;i<m_pTempChecker->m_nZDTZCount;i++)
	{
		int j = 0;

		//序号
		strItemTxt.Format("%d", i+1);
		m_ctrListZDTZ.InsertItem(i, strItemTxt);

		//脏点特征名称
		strItemTxt.Format("%s", GetZdTzName(m_pTempChecker->m_nZDTZType[i]));
		m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

		//上限值
		strItemTxt.Format("%d", m_pTempChecker->m_nZDTZMax[i]);
		m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

		//下限值
		strItemTxt.Format("%d", m_pTempChecker->m_nZDTZMin[i]);
		m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);

		//数量
		strItemTxt.Format("%d", m_pTempChecker->m_nZDCount[i]);
		m_ctrListZDTZ.SetItemText(i, ++j, strItemTxt);
	}
	*/

	return;
}

void CPropDlg::InitListCtr()
{
	//区域特征列表
	LONG lStyle;
	lStyle = GetWindowLong(m_ctrListRegTZ.m_hWnd, GWL_STYLE);//获取当前窗口style
	lStyle &= ~LVS_TYPEMASK; //清除显示方式位
	lStyle |= LVS_REPORT; //设置style
	SetWindowLong(m_ctrListRegTZ.m_hWnd, GWL_STYLE, lStyle);//设置style

	DWORD dwStyle = m_ctrListRegTZ.GetExtendedStyle();
	dwStyle |= LVS_EX_FULLROWSELECT;//选中某行使整行高亮（只适用与report风格的listctrl）
	dwStyle |= LVS_EX_GRIDLINES;//网格线（只适用与report风格的listctrl）
	dwStyle |= LVS_EX_CHECKBOXES;//item前生成checkbox控件

	m_ctrListRegTZ.SetExtendedStyle(dwStyle); //设置扩展风格
	LV_COLUMN lvc; 
	lvc.mask = LVCF_TEXT | LVCF_SUBITEM | LVCF_WIDTH ;
	m_ctrListRegTZ.DeleteAllItems();
	int i = 0;
	lvc.iSubItem = i;
	lvc.pszText = _T("序号");
	lvc.cx = 45;
	m_ctrListRegTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i;
	lvc.pszText = _T("区域特征");
	lvc.cx = 75;
	m_ctrListRegTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("下限值");
	lvc.cx = 85;
	m_ctrListRegTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("检测值");
	lvc.cx = 85;
	m_ctrListRegTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("上限值");
	lvc.cx = 85;
	m_ctrListRegTZ.InsertColumn(++i,&lvc);

	//脏点特征列表

	lStyle = GetWindowLong(m_ctrListRegTZ.m_hWnd, GWL_STYLE);//获取当前窗口style
	lStyle &= ~LVS_TYPEMASK; //清除显示方式位
	lStyle |= LVS_REPORT; //设置style
	SetWindowLong(m_ctrListZDTZ.m_hWnd, GWL_STYLE, lStyle);//设置style

	dwStyle = m_ctrListZDTZ.GetExtendedStyle();
	dwStyle |= LVS_EX_FULLROWSELECT;//选中某行使整行高亮（只适用与report风格的listctrl）
	dwStyle |= LVS_EX_GRIDLINES;//网格线（只适用与report风格的listctrl）
	//dwStyle |= LVS_EX_CHECKBOXES;//item前生成checkbox控件
	m_ctrListZDTZ.SetExtendedStyle(dwStyle); //设置扩展风格

	lvc.mask = LVCF_TEXT | LVCF_SUBITEM | LVCF_WIDTH ;
	m_ctrListZDTZ.DeleteAllItems();
	i = 0;
	lvc.iSubItem = i;
	lvc.pszText = _T("组号");
	lvc.cx = 45;
	m_ctrListZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i;
	lvc.pszText = _T("脏点特征");
	lvc.cx = 90;
	m_ctrListZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("下限值");
	lvc.cx = 70;
	m_ctrListZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("上限值");
	lvc.cx = 70;
	m_ctrListZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("数量");
	lvc.cx = 40;
	m_ctrListZDTZ.InsertColumn(++i,&lvc);

	//提取脏点特征列表

	lStyle = GetWindowLong(m_ctrListTQZDTZ.m_hWnd, GWL_STYLE);//获取当前窗口style
	lStyle &= ~LVS_TYPEMASK; //清除显示方式位
	lStyle |= LVS_REPORT; //设置style
	SetWindowLong(m_ctrListTQZDTZ.m_hWnd, GWL_STYLE, lStyle);//设置style

	dwStyle = m_ctrListTQZDTZ.GetExtendedStyle();
	dwStyle |= LVS_EX_FULLROWSELECT;//选中某行使整行高亮（只适用与report风格的listctrl）
	dwStyle |= LVS_EX_GRIDLINES;//网格线（只适用与report风格的listctrl）
	//dwStyle |= LVS_EX_CHECKBOXES;//item前生成checkbox控件
	m_ctrListTQZDTZ.SetExtendedStyle(dwStyle); //设置扩展风格

	lvc.mask = LVCF_TEXT | LVCF_SUBITEM | LVCF_WIDTH ;
	m_ctrListTQZDTZ.DeleteAllItems();
	i = 0;
	lvc.iSubItem = i;
	lvc.pszText = _T("序号");
	lvc.cx = 45;
	m_ctrListTQZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i;
	lvc.pszText = _T("面积");
	lvc.cx = 90;
	m_ctrListTQZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("长度");
	lvc.cx = 90;
	m_ctrListTQZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("宽");
	lvc.cx = 90;
	m_ctrListTQZDTZ.InsertColumn(++i,&lvc);

	lvc.iSubItem = i++;
	lvc.pszText = _T("高");
	lvc.cx = 90;
	m_ctrListTQZDTZ.InsertColumn(++i,&lvc);

	return;
}

void CPropDlg::InitDlgValue()
{
	m_ctrChannel.ResetContent();
	if (m_pTempChecker->m_sAlgImageInfo.nBits == 8)
	{
		m_ctrChannel.InsertString(0,"灰度图");
	}
	else if(m_pTempChecker->m_sAlgImageInfo.nBits == 24)
	{
		m_ctrChannel.InsertString(0,"R");
		m_ctrChannel.InsertString(1,"G");
		m_ctrChannel.InsertString(2,"B");
	}

	m_ctrCombZdtype.ResetContent();
	m_ctrCombZdtype.AddString("面积");
	m_ctrCombZdtype.AddString("长度");
	m_ctrCombZdtype.AddString("宽");
	m_ctrCombZdtype.AddString("高");

	m_ctrCombZdtype.SetCurSel(0);

	m_ctrChannel.SetCurSel(m_pTempChecker->m_nChannel);


	//区域提取大小阈值
	m_nRegLowValue = m_pTempChecker->m_nRegLowThreshold;
	m_nRegHighValue = m_pTempChecker->m_nRegHighThreshold;

	m_ctrSliderB.SetRange(0,255);
	m_ctrSliderW.SetRange(0,255);

	if (m_nRegHighValue<m_nRegLowValue)
	{
		m_nRegHighValue = m_nRegLowValue+1;
	}
	m_ctrSliderB.SetPos(m_nRegLowValue);
	m_ctrSliderW.SetPos(m_nRegHighValue);	

	int i=0;
	//区域特征参数
	m_ctrRegTZ.SetCheck(m_pTempChecker->m_bCheckRegTZ);


	//脏点特征参数
	m_ctrCheckBZDGC.SetCheck(m_pTempChecker->m_bCheckBZD);
	m_ctrWZDGC.SetCheck(m_pTempChecker->m_bCheckWZD);
	m_nBZDGC = m_pTempChecker->m_nZdBlackGC;
	m_nWZDGC = m_pTempChecker->m_nZdWriteGC;
	m_nSigZDAreaMin = m_pTempChecker->m_nZdSigAreaMin;
	m_nAllZDAreaMin = m_pTempChecker->m_nZdAllAreaMin;
	m_nMerDis = m_pTempChecker->m_nMegDis;
	m_nErosin = m_pTempChecker->m_nErosin;

	m_ctrCheckNZD.SetCheck(m_pTempChecker->m_bZDNoErr);
	
	UpdateData(FALSE);
	return;
}

void CPropDlg::PreCtrControl(int nType,CInnerCheck *pCheck)
{
	CString str;

	if(nType==0)
	{
		GetDlgItem(IDC_STATIC_1)->ShowWindow(FALSE);
		GetDlgItem(IDC_STATIC_2)->ShowWindow(FALSE);
		GetDlgItem(IDC_STATIC_3)->ShowWindow(FALSE);

		GetDlgItem(IDC_COMBO3)->ShowWindow(FALSE);
		GetDlgItem(IDC_COMBO4)->ShowWindow(FALSE);
		GetDlgItem(IDC_COMBO5)->ShowWindow(FALSE);

		GetDlgItem(IDC_BTN_PREALG)->ShowWindow(TRUE);

	}

	if(nType==1)//均值
	{
		GetDlgItem(IDC_STATIC_1)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_1)->SetWindowText("掩膜宽");
		GetDlgItem(IDC_STATIC_2)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_2)->SetWindowText("掩膜高");
		GetDlgItem(IDC_STATIC_3)->ShowWindow(FALSE);

		GetDlgItem(IDC_COMBO3)->ShowWindow(TRUE);
		m_ctrCombPara1.ResetContent();
		m_ctrCombPara1.AddString("3");
		m_ctrCombPara1.AddString("5");
		m_ctrCombPara1.AddString("7");
		m_ctrCombPara1.AddString("9");
		m_ctrCombPara1.AddString("11");
		m_ctrCombPara1.AddString("15");
		
		str.Format("%d",pCheck->m_nYmWAve);
		m_ctrCombPara1.SetWindowText(str);

		GetDlgItem(IDC_COMBO4)->ShowWindow(TRUE);
		m_ctrCombPara2.ResetContent();
		m_ctrCombPara2.AddString("3");
		m_ctrCombPara2.AddString("5");
		m_ctrCombPara2.AddString("7");
		m_ctrCombPara2.AddString("9");
		m_ctrCombPara2.AddString("11");
		m_ctrCombPara2.AddString("15");

		str.Format("%d",pCheck->m_nYmHAve);
		m_ctrCombPara2.SetWindowText(str);


		GetDlgItem(IDC_COMBO5)->ShowWindow(FALSE);

		GetDlgItem(IDC_BTN_PREALG)->ShowWindow(TRUE);
	}

	if (nType==2)//中值滤波
	{
		GetDlgItem(IDC_STATIC_1)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_1)->SetWindowText("掩膜类型");
		GetDlgItem(IDC_STATIC_2)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_2)->SetWindowText("掩膜大小");
		GetDlgItem(IDC_STATIC_3)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_3)->SetWindowText("边界处理");

		GetDlgItem(IDC_COMBO3)->ShowWindow(TRUE);
		m_ctrCombPara1.ResetContent();
		m_ctrCombPara1.AddString("circle");
		m_ctrCombPara1.AddString("square");
		m_ctrCombPara1.SetWindowText(pCheck->m_strYmTypeMid);

		GetDlgItem(IDC_COMBO4)->ShowWindow(TRUE);
		m_ctrCombPara2.ResetContent();
		m_ctrCombPara2.AddString("1");
		m_ctrCombPara2.AddString("2");
		m_ctrCombPara2.AddString("3");
		m_ctrCombPara2.AddString("4");
		m_ctrCombPara2.AddString("5");
		m_ctrCombPara2.AddString("6");
		m_ctrCombPara2.AddString("9");
		m_ctrCombPara2.AddString("11");
		m_ctrCombPara2.AddString("15");
		str.Format("%d",pCheck->m_nYmSizeMid);
		m_ctrCombPara2.SetWindowText(str);

		GetDlgItem(IDC_COMBO5)->ShowWindow(TRUE);
		m_ctrCombPara4.ResetContent();
		m_ctrCombPara4.AddString("mirrored");
		m_ctrCombPara4.AddString("cyclic");
		m_ctrCombPara4.AddString("continued");
		m_ctrCombPara4.SetWindowText(pCheck->m_strMarginMid);

		GetDlgItem(IDC_BTN_PREALG)->ShowWindow(TRUE);
	}

	if(nType == 3)//高斯滤波
	{
		GetDlgItem(IDC_STATIC_1)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_1)->SetWindowText("掩膜大小");
		GetDlgItem(IDC_STATIC_2)->ShowWindow(FALSE);
		GetDlgItem(IDC_STATIC_3)->ShowWindow(FALSE);

		GetDlgItem(IDC_COMBO3)->ShowWindow(TRUE);
		m_ctrCombPara1.ResetContent();
		m_ctrCombPara1.AddString("3");
		m_ctrCombPara1.AddString("5");
		m_ctrCombPara1.AddString("7");
		m_ctrCombPara1.AddString("9");
		m_ctrCombPara1.AddString("11");
		str.Format("%d",pCheck->m_nYmSizeGuass);
		m_ctrCombPara1.SetWindowText(str);

		GetDlgItem(IDC_COMBO4)->ShowWindow(FALSE);
		m_ctrCombPara2.ResetContent();

		GetDlgItem(IDC_COMBO5)->ShowWindow(FALSE);
		m_ctrCombPara4.ResetContent();

		GetDlgItem(IDC_BTN_PREALG)->ShowWindow(TRUE);
	}

	if(nType == 4)//平滑滤波
	{
		GetDlgItem(IDC_STATIC_1)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_1)->SetWindowText("掩膜宽");
		GetDlgItem(IDC_STATIC_2)->ShowWindow(TRUE);
		GetDlgItem(IDC_STATIC_2)->SetWindowText("掩膜高");
		GetDlgItem(IDC_STATIC_3)->ShowWindow(FALSE);

		GetDlgItem(IDC_COMBO3)->ShowWindow(TRUE);
		m_ctrCombPara1.ResetContent();
		m_ctrCombPara1.AddString("3");
		m_ctrCombPara1.AddString("5");
		m_ctrCombPara1.AddString("7");
		m_ctrCombPara1.AddString("9");
		m_ctrCombPara1.AddString("11");
		m_ctrCombPara1.AddString("15");
		str.Format("%d",pCheck->m_nYmWSmooth);
		m_ctrCombPara1.SetWindowText(str);

		GetDlgItem(IDC_COMBO4)->ShowWindow(TRUE);
		m_ctrCombPara2.ResetContent();
		m_ctrCombPara2.AddString("3");
		m_ctrCombPara2.AddString("5");
		m_ctrCombPara2.AddString("7");
		m_ctrCombPara2.AddString("9");
		m_ctrCombPara2.AddString("11");
		m_ctrCombPara2.AddString("15");
		str.Format("%d",pCheck->m_nYmHSmooth);
		m_ctrCombPara2.SetWindowText(str);

		GetDlgItem(IDC_COMBO5)->ShowWindow(FALSE);

		GetDlgItem(IDC_BTN_PREALG)->ShowWindow(TRUE);
	}
}

void CPropDlg::OnBnClickedRadioMargin()
{
	// TODO: Add your control notification handler code here
	m_nRegShowType=0;
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedRadioFill()
{
	// TODO: Add your control notification handler code here
	m_nRegShowType=1;
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnLowl()
{
	// TODO: Add your control notification handler code here
	int n = m_ctrSliderB.GetPos();
	m_ctrSliderB.SetPos(n-1);

	n = m_ctrSliderB.GetPos();
	m_nRegLowValue = n;
	m_pTempChecker->m_nRegLowThreshold = n;

	if (n>=m_pTempChecker->m_nRegHighThreshold)
	{
		m_pTempChecker->m_nRegHighThreshold = n;
		m_nRegHighValue = n;
		m_ctrSliderW.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

	UpdateData(FALSE);
	PostMessage(WM_PAINT);
	
}

void CPropDlg::OnBnClickedBtnLowr()
{
	int n = m_ctrSliderB.GetPos();
	m_ctrSliderB.SetPos(n+1);

	n = m_ctrSliderB.GetPos();
	m_nRegLowValue = n;
	m_pTempChecker->m_nRegLowThreshold = n;

	if (n>=m_pTempChecker->m_nRegHighThreshold)
	{
		m_pTempChecker->m_nRegHighThreshold = n;
		m_nRegHighValue = n;
		m_ctrSliderW.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

	UpdateData(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnHighl()
{

	int n = m_ctrSliderW.GetPos();
	m_ctrSliderW.SetPos(n-1);
	n = m_ctrSliderW.GetPos();
	m_nRegHighValue = n;
	m_pTempChecker->m_nRegHighThreshold  = n;
	if (n<=m_pTempChecker->m_nRegLowThreshold)
	{
		m_pTempChecker->m_nRegLowThreshold = n;
		m_nRegLowValue = n;
		m_ctrSliderB.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);
	UpdateData(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnHighr()
{
	int n = m_ctrSliderW.GetPos();
	m_ctrSliderW.SetPos(n+1);
	n = m_ctrSliderW.GetPos();
	m_nRegHighValue = n;
	m_pTempChecker->m_nRegHighThreshold  = n;
	if (n<=m_pTempChecker->m_nRegLowThreshold)
	{
		m_pTempChecker->m_nRegLowThreshold = n;
		m_nRegLowValue = n;
		m_ctrSliderB.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

	UpdateData(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedCheckQytz()
{	
	m_pTempChecker->m_bCheckRegTZ = m_ctrRegTZ.GetCheck();
	ContronManage();
}

void CPropDlg::OnCbnSelchangeCombo3()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
}

void CPropDlg::OnCbnSelchangeCombo4()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
}

void CPropDlg::OnCbnSelchangeCombo5()
{
	GetDlgItem(IDC_BTN_PREALG)->EnableWindow(TRUE);
}



void CPropDlg::OnBnClickedCheckBzd()
{
	m_pTempChecker->m_bCheckBZD = m_ctrCheckBZDGC.GetCheck();
	ContronManage();
}

void CPropDlg::OnBnClickedCheckWzd()
{
	m_pTempChecker->m_bCheckWZD = m_ctrWZDGC.GetCheck();
	ContronManage();
}

void CPropDlg::OnBnClickedCheckZdgl()
{
	// TODO: Add your control notification handler code here
	m_pTempChecker->m_bZDNoErr = m_ctrCheckNZD.GetCheck();
	ContronManage();
}

void CPropDlg::OnBnClickedBtnZdtzadd()
{
	UpdateData(TRUE);
	int i = m_ctrListZDTZ.GetItemCount();

	CString str;
	str.Format("%d",1);
	m_ctrListZDTZ.InsertItem(i,str);
	str.Format("%s",GetZdTzName(m_ctrCombZdtype.GetCurSel()));
	m_ctrListZDTZ.SetItemText(i,1,str);
	str.Format("%d",999999);
	m_ctrListZDTZ.SetItemText(i,2,str);
	str.Format("%d",0);
	m_ctrListZDTZ.SetItemText(i,3,str);
	str.Format("%d",0);
	m_ctrListZDTZ.SetItemText(i,4,str);
	str.Format("%d",0);
	m_ctrListZDTZ.SetItemText(i,5,str);
	str.Format("%d",0);
	m_ctrListZDTZ.SetItemText(i,6,str);

}

void CPropDlg::OnLvnItemchangedListZdtz(NMHDR *pNMHDR, LRESULT *pResult)
{
	m_nZdRegSelected = -1;
	NM_LISTVIEW* pNMListView=(NM_LISTVIEW*)pNMHDR;
	if(pNMListView->iItem != -1)
	{
		m_nZdtzSelected = pNMListView->iItem;
		CString str = m_ctrListZDTZ.GetItemText(m_nZdtzSelected,0);
		m_nZdtzSelectedGroup = atoi(str);

		/*
		for (int i=0;i<m_ctrListZDTZ.GetItemCount();i++)
		{
			CString str = m_ctrListZDTZ.GetItemText(i,0);
			int n = atoi(str);
			if (n == m_nZdtzSelectedGroup)
			{
				m_ctrListZDTZ.SetItemState(i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
			}
		}
		*/
	}
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnZdtzdel()
{
	CString str;
	if (m_nZdtzSelected>=0)
	{
		m_ctrListZDTZ.DeleteItem(m_nZdtzSelected);
	}
}

void CPropDlg::OnNMDblclkListZdtz(NMHDR *pNMHDR, LRESULT *pResult)
{
	NM_LISTVIEW* pNMListView=(NM_LISTVIEW*)pNMHDR;
	CRect rc;
	if(pNMListView->iItem!=-1)
	{

	}
	*pResult = 0;
}
void CPropDlg::OnEnChangeEditAllarea()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CPropDlg::OnBnClickedCheckShowall()
{
	// TODO: Add your control notification handler code here
	if (m_ctrShowAll.GetCheck())
	{
		m_pTempChecker->m_nShowALL = TRUE;
	}
	else
	{
		m_pTempChecker->m_nShowALL = FALSE;
	}
	
}

void CPropDlg::OnBnClickedBtnGetzdtz()
{
	m_ctrListTQZDTZ.ShowWindow(SW_SHOW);
	GetDlgItem(IDC_STATIC_RST)->ShowWindow(SW_HIDE);
	GetDlgItem(IDC_STATIC_CHECKRESULT)->ShowWindow(SW_HIDE);

	m_ctrListTQZDTZ.DeleteAllItems();
	int i=0;
	CString strItemTxt;
	if (m_pTempChecker->m_lstResultReg.size()>0)
	{
		list<Hobject>::iterator regIt;

		for (regIt = m_pTempChecker->m_lstResultReg.begin();regIt!=m_pTempChecker->m_lstResultReg.end();regIt++,i++)
		{
			Hlong nArea;
			double nRow,nCol,nLen,nH,nW,pi;
			area_center(*regIt,&nArea,&nRow,&nCol);
			contlength(*regIt,&nLen);
			smallest_rectangle2(*regIt,&nRow,&nCol,&pi,&nW,&nH);
			nW*=2;
			nH*=2;
			

			int j = 0;

			//序号
			strItemTxt.Format("%d", i+1);
			m_ctrListTQZDTZ.InsertItem(i, strItemTxt);

			//面积
			strItemTxt.Format("%d", nArea);
			m_ctrListTQZDTZ.SetItemText(i, ++j, strItemTxt);

			//长度
			strItemTxt.Format("%f", nLen);
			m_ctrListTQZDTZ.SetItemText(i, ++j, strItemTxt);

			//宽
			strItemTxt.Format("%f", nW);
			m_ctrListTQZDTZ.SetItemText(i, ++j, strItemTxt);

			//高
			strItemTxt.Format("%f", nH);
			m_ctrListTQZDTZ.SetItemText(i, ++j, strItemTxt);
		}
	}

	GetDlgItem(IDC_BTN_GETZDTZ)->EnableWindow(FALSE);
}
void CPropDlg::OnLvnItemchangedListTqzdtz(NMHDR *pNMHDR, LRESULT *pResult)
{
	m_nZdtzSelectedGroup = -1;
	NM_LISTVIEW* pNMListView=(NM_LISTVIEW*)pNMHDR;
	if(pNMListView->iItem != -1)
	{
		m_nZdRegSelected = pNMListView->iItem;
		PostMessage(WM_PAINT);
	}
}
void CPropDlg::OnStnClickedStaticCheckresult()
{
	// TODO: Add your control notification handler code here
}

void CPropDlg::OnEnChangeEdit4()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialog::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CPropDlg::OnNMClickListZdtz(NMHDR *pNMHDR, LRESULT *pResult)
{
	m_nZdRegSelected = -1;
	NM_LISTVIEW* pNMListView=(NM_LISTVIEW*)pNMHDR;
	if(pNMListView->iItem != -1)
	{
		m_nZdtzSelected = pNMListView->iItem;
		CString str = m_ctrListZDTZ.GetItemText(m_nZdtzSelected,0);
		m_nZdtzSelectedGroup = atoi(str);

		/*
		for (int i=0;i<m_ctrListZDTZ.GetItemCount();i++)
		{
			CString str = m_ctrListZDTZ.GetItemText(i,0);
			int n = atoi(str);
			if (n == m_nZdtzSelectedGroup)
			{
				m_ctrListZDTZ.SetItemState(i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
			}
		}
		*/
	}
	PostMessage(WM_PAINT);
}

void CPropDlg::OnNMClickListTqzdtz(NMHDR *pNMHDR, LRESULT *pResult)
{
	m_nZdtzSelectedGroup = -1;
	NM_LISTVIEW* pNMListView=(NM_LISTVIEW*)pNMHDR;
	if(pNMListView->iItem != -1)
	{
		m_nZdRegSelected = pNMListView->iItem;
		PostMessage(WM_PAINT);
	}
}

void CPropDlg::OnBnClickedBtnAutolow()
{
	// TODO: Add your control notification handler code here

	HTuple h1,h2;
	HTuple hLow,hHigh;
	m_hImgCheck = m_hImgCheckTemp;
	gray_histo(m_hImgCheck,m_hImgCheck,&h1,&h2);
	histo_to_thresh(h1,20,&hLow,&hHigh);

	double nMax;
	tuple_max(hLow,&nMax);

	if ((int)nMax<=0)
	{
		double dMax,dMin,dRange;
		min_max_gray(m_hImgCheck,m_hImgCheck,0,&nMax,&dMax,&dRange);
	}

	int n = nMax;
	m_ctrSliderB.SetPos(n);
	m_nRegLowValue = n;
	m_pTempChecker->m_nRegLowThreshold = n;

	if (n>=m_pTempChecker->m_nRegHighThreshold)
	{
		m_pTempChecker->m_nRegHighThreshold = n;
		m_nRegHighValue = n;
		m_ctrSliderW.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

	UpdateData(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnAutohigh()
{
	// TODO: Add your control notification handler code here

	double dMax,dMin,dRange;
	min_max_gray(m_hImgCheck,m_hImgCheck,0,&dMin,&dMax,&dRange);
	int n = dMax;
	m_ctrSliderW.SetPos(n);
	m_nRegHighValue = n;
	m_pTempChecker->m_nRegHighThreshold  = n;
	if (n<=m_pTempChecker->m_nRegLowThreshold)
	{
		m_pTempChecker->m_nRegLowThreshold = n;
		m_nRegLowValue = n;
		m_ctrSliderB.SetPos(n);
	}

	m_lstRstReg.clear();
	m_hImgCheck = m_hImgCheckTemp;
	m_pTempChecker->GetDstRegAndImgByTheshold(m_hImgCheck,m_hDstReg);

	UpdateData(FALSE);
	PostMessage(WM_PAINT);
}

void CPropDlg::OnBnClickedBtnAutopara()
{
	// TODO: Add your control notification handler code here
	m_ctrCheckBZDGC.SetCheck(1);
	m_ctrWZDGC.SetCheck(1);
	m_nBZDGC = m_pTempChecker->m_nRegLowThreshold;
	m_nWZDGC = m_pTempChecker->m_nRegHighThreshold;
	m_nErosin = 0;
	m_nMerDis = 0;
	m_nAllZDAreaMin = 200;
	m_nSigZDAreaMin = 10;

	UpdateData(FALSE);
}

void CPropDlg::OnBnClickedBtnHs()
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);
	m_nBZDGC-=3;
	UpdateData(FALSE);
}

void CPropDlg::OnBnClickedBtnHy()
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);
	m_nBZDGC+=3;
	UpdateData(FALSE);
}

void CPropDlg::OnBnClickedBtnBy()
{
	// TODO: Add your control notification handler code here

	UpdateData(TRUE);
	m_nWZDGC-=3;
	UpdateData(FALSE);
}

void CPropDlg::OnBnClickedBtnBs()
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);
	m_nWZDGC+=3;
	UpdateData(FALSE);
}

void CPropDlg::OnBnClickedBtnRegareamin()
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);

	m_pTempChecker->m_nRegTZMin[0]= m_pTempChecker->m_nRegTZCheckV[0] - m_nRegAreaBC;
	ShowListCtr();
}

void CPropDlg::OnBnClickedBtnRegareamax()
{
	// TODO: Add your control notification handler code here

	UpdateData(TRUE);

	m_pTempChecker->m_nRegTZMax[0]= m_pTempChecker->m_nRegTZCheckV[0] + m_nRegAreaBC;
	ShowListCtr();
}

void CPropDlg::OnBnClickedBtnReglkmin()
{
	// TODO: Add your control notification handler code here
	UpdateData(TRUE);

	m_pTempChecker->m_nRegTZMin[1] = m_pTempChecker->m_nRegTZCheckV[1] - m_nRegLenBC;
	ShowListCtr();
}

void CPropDlg::OnBnClickedBtnReglkmax()
{
	// TODO: Add your control notification handler code here

	UpdateData(TRUE);

	m_pTempChecker->m_nRegTZMax[1] = m_pTempChecker->m_nRegTZCheckV[1] + m_nRegLenBC;
	ShowListCtr();
}
