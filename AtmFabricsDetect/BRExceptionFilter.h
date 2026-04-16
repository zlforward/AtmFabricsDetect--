/////////////////////////////////////////////////////////////
//
// File:	BRExceptionFilter.h
// Author:	Blood's Rust
// Date:	2012.03.20
// Version:	1.0.0.0
//
/////////////////////////////////////////////////////////////
#ifndef __BRExceptionFilter_H__

#define __BRExceptionFilter_H__





// Includes
#include "imagehlp.h"



typedef BOOL (__stdcall *FNDUMPWRITEDUMP) (HANDLE hProcess, DWORD ProcessId, HANDLE hFile, MINIDUMP_TYPE DumpType, const PMINIDUMP_EXCEPTION_INFORMATION pcExceptionParam, LPCVOID pcUserStreamParam, LPCVOID pcCallbackParam);
										  /*PMINIDUMP_EXCEPTION_INFORMATION ExceptionParam, 
										  PMINIDUMP_USER_STREAM_INFORMATION UserStreamParam, 
										  PMINIDUMP_CALLBACK_INFORMATION CallbackParam);*/


// Declarations
extern long __stdcall BRExceptionFilterWindows(_EXCEPTION_POINTERS* pExceptionInfo);



extern long BRExceptionFilter(_EXCEPTION_POINTERS* pExceptionInfo);



// Predefineds
//#pragma comment(linker, "/subsystem:windows /entry:BRWinMainCRTStartup")


// Declarations
extern "C" int BRWinMainCRTStartup(void);



#endif//__BRExceptionFilter_H__
/////////////////////////////////////////////////////////////