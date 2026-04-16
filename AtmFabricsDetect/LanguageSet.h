#include "stdafx.h"
#include <vector>
#include "WinUser.h"
using namespace std;


#define MAXLANGUAGENUM 10
typedef struct _language
{
	CString strDefName;    //控件宏名称
	int nID;    //控件ID
	//语言: 0中文 1英文 2马来西亚语
	CString strlanguage[MAXLANGUAGENUM];
	_language()
	{
		nID=0;
	}
	~_language()
	{
		nID=0;
	}

	_language(const _language& sCII)
	{
		*this = sCII;
	}
	_language& operator=(const _language& sCIInfo)
	{
		nID=sCIInfo.nID;
		strDefName =sCIInfo.strDefName;
		for(int i=0;i<MAXLANGUAGENUM;i++)
		{
			strlanguage[i] =sCIInfo.strlanguage[i];
		}
		return *this;
	}
}s_language;

//语言设置
class  CLanguageSet
{
public:
	CLanguageSet();   // standard constructor
	virtual ~CLanguageSet();
	public:
		int m_nLanguage;//语言类型 0:英文 1:中文
		int m_nLanguageNum;//语言数量
		CString m_strLaguageFile;//语言文件
		vector<s_language> m_vecLanguageStr; //所有语言的字符串
    public:
		int InitLanguage(CString strlanguage="SysConfig\\language.ini",int nMode=0); // nMode: 0:对话框语言初始化 1 算法dll语言初始化
		int GetStr(int nMode=0);
		CString GetLanguage(CString str,BOOL IsChinese=FALSE);
		#ifdef CDialog
		int SetLanguage(CBCGPDialog* pDlg,int nID);
		int SetWndControlText(CDialog* pDlg,int nID);
        #endif
};