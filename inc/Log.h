#include <afxtempl.h>//为了使用CList
#include <afxmt.h>
#include <string>

using namespace std;
#define MaxLogLength 128

//#ifdef _EXPORTING
//#define CLASS_DECLSPEC1    _declspec(dllexport)  //
//#else
//#define CLASS_DECLSPEC1    _declspec(dllimport)	 //
//#endif

typedef struct s_Log
{
	char sLog[MaxLogLength];
	int nLength;
	CString strVehicle;
	CString strFilePath;
	CString strSession;
	BOOL bCheckDate;
	s_Log()
	{
		Reset();
	}
	void Reset()
	{
		memset(&sLog, 0, MaxLogLength * sizeof(char));
		nLength = 0;
		strVehicle = "";
		strFilePath = "";
		strSession = "";
		bCheckDate = FALSE;
	}
}s_Log;

class CLog
{
public:
	CLog(void);
	~CLog(void);
	BOOL CLog::WirteLog(const CString& strFilePath, const CString& strVehicle, const CString& strSession, const CString& str, const BOOL bCheckDate);
	CString m_strLastIniPath;
	int m_iWriteNumber;
	int m_iTxtID;
	CString m_strIniFileName_Src;
	CFile* m_pfileOperate;
	CString m_strIniFileName;
	CPtrList m_ListEmptyLogData;
	CCriticalSection m_gListEmptyLogData;
	CCriticalSection m_gcsListLogData;
	CPtrList m_ListLogData;
	CWinThread* m_pthreadWriteLog;
	void WriteLog_Part();
	BOOL m_bReturn;
	int m_nOperateTxtID;
	BOOL CreateMultiLevelPath(const CString& strPath, BOOL bEveryone = FALSE);
	BOOL CLog::IsPathExist(const CString& strPath);
	BOOL CLog::IsFileExist(const CString& strFileName);
	int nYear;
	int nMonth;
	int nDay;
	void Free();
	//void CLog::WriteLog_Part_2(s_Log sLog);
};