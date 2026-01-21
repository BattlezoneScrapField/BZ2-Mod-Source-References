//  Copied from Chris Leinen's LukeMPI.h
//  and modified to provide only log file support

#define	LOGFILE 


//	include neccessary headers
#if defined LOGFILE || defined _DEBUG

	#undef RGB
	#include <windows.h>
	#include <time.h>

#endif


#define	REDOF(x)	((	(x) >> 16)	& 0xFF)
#define	GREENOF(x)	((	(x) >> 8)	& 0xFF)
#define	BLUEOF(x)	(	(x)			& 0xFF)



//
//	the following macros enable writing a log file (..\addon\MPInstant.log)
//	the log file is being opened before the mission is created and closed
//	after the mission was deleted (see DLLBase.cpp)
//
///////////////////////////////////////////////////////////////////////////////
//
//	TRACE AND LOGGING MACROS
//
///////////////////////////////////////////////////////////////////////////////
#if defined	LOGFILE && defined _DEBUG

	extern	FILE *	fOut;
	extern	bool	bWriteLog;

	#define	LOGPRINT(x)			{if(bWriteLog && fOut){fputs(x, fOut);fflush(fOut);}}
	#define	TIMEPRINT			{char szTime[32] = {"\0"}; DWORD dwTime = (DWORD)GetTime();sprintf(szTime, "%.2d:%.2d:%.2d", (dwTime / 3600), ((dwTime % 3600) / 60), (dwTime % 60));OutputDebugString(szTime); LOGPRINT(szTime);}
	#define	TRACE(x)			{OutputDebugString(x); LOGPRINT(x)}
	#define	TRACE1(x, y)		{char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y); OutputDebugString(szMsg); LOGPRINT(szMsg)}
	#define	TRACE2(x, y, z)		{char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y, y); OutputDebugString(szMsg); LOGPRINT(szMsg)}

#elif defined LOGFILE

	extern	FILE *	fOut;
	extern	bool	bWriteLog;

	#define	LOGPRINT(x)			{if(bWriteLog && fOut){fputs(x, fOut);fflush(fOut);}}
	#define	TIMEPRINT			{if(bWriteLog && fOut){char szTime[32] = {"\0"};DWORD dwTime = (DWORD)GetTime();sprintf(szTime, "%.2d:%.2d:%.2d", (dwTime / 3600), ((dwTime % 3600) / 60), (dwTime % 60));fputs(szTime, fOut);fflush(fOut);}}
	#define	TRACE(x)			{if(bWriteLog && fOut){fputs(x, fOut);fflush(fOut);}}
	#define	TRACE1(x, y)		{if(bWriteLog && fOut){char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y); fputs(szMsg, fOut);fflush(fOut);}}
	#define	TRACE2(x, y, z)		{if(bWriteLog && fOut){char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y, y); fputs(szMsg, fOut);fflush(fOut);}}

#elif defined _DEBUG

	#define	LOGPRINT(x)			{}
	#define	TIMEPRINT			{char szTime[32] = {"\0"}; DWORD dwTime = (DWORD)GetTime();sprintf(szTime, "%.2d:%.2d:%.2d", (dwTime / 3600), ((dwTime % 3600) / 60), (dwTime % 60));OutputDebugString(szTime);}
	#define	TRACE(x)			{OutputDebugString(x);}
	#define	TRACE1(x, y)		{char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y); OutputDebugString(szMsg);}
	#define	TRACE2(x, y, z)		{char szMsg[1024] = {"\0"}; sprintf(szMsg, x, y, y); OutputDebugString(szMsg);}

#else	//	NDEBUG

	#define	LOGPRINT(x)			{}
	#define	TIMEPRINT			{}
	#define	TRACE(x)			{}
	#define	TRACE1(x)			{}
	#define	TRACE2(x)			{}

#endif	//	_DEBUG
