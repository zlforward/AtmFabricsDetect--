
#pragma once
#include "stdafx.h"
#include "languageSet.h"

CLanguageSet::CLanguageSet()
{
	m_nLanguage=0;
	m_nLanguageNum=2;
	m_vecLanguageStr.clear();
}

CLanguageSet::~CLanguageSet()
{
	m_nLanguage=0;
	m_nLanguageNum=2;
	m_vecLanguageStr.clear();
}


int CLanguageSet::GetStr(int nMode)
{
	try
	{
		m_vecLanguageStr.clear();
		CString strFilePath;
		CString  strDefineName="",strNumGetFromExcel="";
		CString  strLanguageFromExcel[MAXLANGUAGENUM];
		strFilePath=m_strLaguageFile;
		CFile file(strFilePath,CFile::modeCreate|CFile::modeReadWrite|CFile::modeNoTruncate|CFile::shareDenyNone|CFile::modeRead);
		int nLength=file.GetLength();
		int n=0;
		file.SeekToBegin();
		char* pbufRead=NULL;
		pbufRead=new char[nLength];
		file.Read(pbufRead, sizeof(char)*nLength);
		int n1=0;
		s_language languageTemp;
		int nLineNum=0;
		if(nMode==0)
		{
			nLineNum=2+m_nLanguageNum;
			for (int i = 0;i<nLength;)
			{
				if (pbufRead[i]==',')
				{
					n++;
					if ((n%nLineNum==0)&&(n!=0))
					{
						languageTemp.strDefName=strDefineName;
						languageTemp.nID=atoi(strNumGetFromExcel);
						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							languageTemp.strlanguage[ii]=strLanguageFromExcel[ii];
						}
						m_vecLanguageStr.push_back(languageTemp);

						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							languageTemp.strlanguage[ii]="";
						}
						strDefineName="";
						strNumGetFromExcel="";
						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							strLanguageFromExcel[ii]="";
						}
						n1++;
					}
					i++;
				}
				if (n%nLineNum==0)
				{
					if (pbufRead[i]=='\r')
					{}
					else if (pbufRead[i]=='\n'){}
					else if (pbufRead[i]==' '){}
					else
					{
						strDefineName+=pbufRead[i];
					}
					i++;
				}
				if (n%nLineNum==1)
				{
					strNumGetFromExcel+=pbufRead[i];
					i++;
				}
				for(int j=2;j<nLineNum;j++)
				{
					if(n%nLineNum==j)
					{
						strLanguageFromExcel[j-2]+=pbufRead[i];
						i++;
					}
				}
			}

			strNumGetFromExcel.ReleaseBuffer();
			file.Close();

			if(pbufRead)
			{
				delete []pbufRead;
				pbufRead=NULL;
			}
		}
		else if(nMode==1)
		{ 
			nLineNum=m_nLanguageNum;
			for (int i = 0;i<nLength;)
			{
				if (pbufRead[i]==',')
				{
					n++;
					if ((n%nLineNum==0)&&(n!=0))
					{
						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							languageTemp.strlanguage[ii]=strLanguageFromExcel[ii];
						}
						m_vecLanguageStr.push_back(languageTemp);
						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							languageTemp.strlanguage[ii]="";
						}
						for(int ii=0;ii<m_nLanguageNum;ii++)
						{
							strLanguageFromExcel[ii]="";
						}
						n1++;
					}
					i++;
				}
				if (n%nLineNum==0)
				{
					if (pbufRead[i]=='\r')
					{}
					else if (pbufRead[i]=='\n'){}
					else if (pbufRead[i]==' '){}
					else
					{
						strLanguageFromExcel[0]+=pbufRead[i];
					}
					i++;
				}
				for(int j=1;j<nLineNum;j++)
				{
					if(n%nLineNum==j)
					{
						strLanguageFromExcel[j]+=pbufRead[i];
						i++;
					}
				}
			}

			file.Close();

			if(pbufRead)
			{
				delete []pbufRead;
				pbufRead=NULL;
			}
		}
}	
catch(...)
	{
		return TRUE;
	}

	return FALSE;
}

int CLanguageSet::InitLanguage(CString strlanguage,int nMode)
{
	try
	{
		CString strPath;
		char str[MAX_PATH], drive[_MAX_DIR], dir[_MAX_DIR], fname[_MAX_FNAME], ext[_MAX_EXT];
		GetModuleFileName(NULL, str, sizeof(str));
		_splitpath_s(str, drive, dir, fname, ext);
		strcat_s(drive, dir);
		strPath.Format("%s", drive);

		CString strt,strLaguageFile;
		strt.Format("%sSysConfig\\SysConfig.ini", strPath);
		m_nLanguage = GetPrivateProfileInt("基本参数", "语言类型", 0, strt);
		m_nLanguageNum=GetPrivateProfileInt("基本参数", "语言数量", 2, strt);
		CString strNum;
		strNum.Format("%d",m_nLanguageNum);
		WritePrivateProfileString("基本参数", "语言数量",strNum,strt);
		m_strLaguageFile.Format("%s%s", strPath,strlanguage);
		GetStr(nMode);//获取Language.ini文件中的内容
		
	}
	catch(...)
	{
		return TRUE;
	}

	return FALSE;
}
//通过中文搜索对应语言的字符串
CString CLanguageSet::GetLanguage(CString str,BOOL IsChinese)
{
	try
	{
		for(int i=0;i<m_vecLanguageStr.size();i++)
		{
			for(int j=0;j<m_nLanguageNum;j++)
			{
				if(str==m_vecLanguageStr[i].strlanguage[j])
				{
					if(!IsChinese)
					{
						return m_vecLanguageStr[i].strlanguage[m_nLanguage];
					}
					else
					{
						return m_vecLanguageStr[i].strlanguage[0];
					}
				}
			}
		}
		return str;
	}
	catch(...)
	{
		return str;
	}
}

#ifdef CDialog
// 传入窗口句柄 设置界面的语言
int CLanguageSet::SetLanguage(CBCGPDialog* pDlg,int nID)
{
	try
	{
		if(pDlg)
		{
			SetWndControlText(pDlg,nID);
		}
	}
	catch(...)
	{
		return TRUE;
	}

	return FALSE;
}
// 传入窗口句柄 设置界面的语言
int CLanguageSet::SetWndControlText(CDialog* pDlg,int nID)
{
	try
	{
		CWnd* pWnd=NULL;

		int nIndex=-1;
		for(int i=0;i<m_vecLanguageStr.size();i++)
		{
			if(m_vecLanguageStr[i].nID==nID)
			{
				nIndex=i;
				break;
			}
		}
		if(nIndex>=0)
		{
			pDlg->SetWindowTextA(m_vecLanguageStr[nIndex].strlanguage[m_nLanguage]);
		}

		pWnd=pDlg->GetWindow(GW_CHILD);    //获取第一个子控件

		while(pWnd)
		{
			int nID=pWnd->GetDlgCtrlID();
			int nIndex=-1;
			for(int i=0;i<m_vecLanguageStr.size();i++)
			{
				if(m_vecLanguageStr[i].nID==nID)
				{
					nIndex=i;
					break;
				}
			}
			if(nIndex>0)
			{
				pWnd->SetWindowTextA(m_vecLanguageStr[nIndex].strlanguage[m_nLanguage]);
			}
			// if CWnd is a child window, the function searches for the next (or previous) child window.
			pWnd=pWnd->GetNextWindow();
		}

	}
	catch(...)
	{
		return TRUE;
	}

	return FALSE;
}
#endif
