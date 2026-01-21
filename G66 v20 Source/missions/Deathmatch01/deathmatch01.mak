# Microsoft Developer Studio Generated NMAKE File, Based on deathmatch01.dsp
!IF "$(CFG)" == ""
CFG=deathmatch01 - Win32 Debug
!MESSAGE No configuration specified. Defaulting to deathmatch01 - Win32 Debug.
!ENDIF 

!IF "$(CFG)" != "deathmatch01 - Win32 Release" && "$(CFG)" != "deathmatch01 - Win32 Debug"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "deathmatch01.mak" CFG="deathmatch01 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "deathmatch01 - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "deathmatch01 - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 

!IF  "$(CFG)" == "deathmatch01 - Win32 Release"

OUTDIR=.\Release
INTDIR=.\Release

ALL : "..\..\Debug\missions\Deathmatch01.dll"


CLEAN :
	-@erase "$(INTDIR)\deathmatch01.obj"
	-@erase "$(INTDIR)\DllBase.obj"
	-@erase "$(INTDIR)\PUPMgr.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(OUTDIR)\Deathmatch01.exp"
	-@erase "$(OUTDIR)\Deathmatch01.lib"
	-@erase "..\..\Debug\missions\Deathmatch01.dll"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /Gr /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "DEATHMATCH01_EXPORTS" /Fp"$(INTDIR)\deathmatch01.pch" /YX /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /c 

.c{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.c{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

MTL=midl.exe
MTL_PROJ=/nologo /D "NDEBUG" /mktyplib203 /win32 
RSC=rc.exe
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\deathmatch01.bsc" 
BSC32_SBRS= \
	
LINK32=link.exe
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ..\..\debug\bzone.lib /nologo /dll /incremental:no /pdb:"$(OUTDIR)\Deathmatch01.pdb" /machine:I386 /out:"..\..\Debug\missions\Deathmatch01.dll" /implib:"$(OUTDIR)\Deathmatch01.lib" 
LINK32_OBJS= \
	"$(INTDIR)\deathmatch01.obj" \
	"$(INTDIR)\DllBase.obj" \
	"$(INTDIR)\PUPMgr.obj"

"..\..\Debug\missions\Deathmatch01.dll" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ELSEIF  "$(CFG)" == "deathmatch01 - Win32 Debug"

OUTDIR=.\Debug
INTDIR=.\Debug

ALL : "..\..\Debug\missions\Deathmatch01.dll"


CLEAN :
	-@erase "$(INTDIR)\deathmatch01.obj"
	-@erase "$(INTDIR)\DllBase.obj"
	-@erase "$(INTDIR)\PUPMgr.obj"
	-@erase "$(INTDIR)\vc60.idb"
	-@erase "$(INTDIR)\vc60.pdb"
	-@erase "$(OUTDIR)\Deathmatch01.exp"
	-@erase "$(OUTDIR)\Deathmatch01.lib"
	-@erase "$(OUTDIR)\Deathmatch01.pdb"
	-@erase "..\..\Debug\missions\Deathmatch01.dll"
	-@erase "..\..\Debug\missions\Deathmatch01.ilk"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

CPP=cl.exe
CPP_PROJ=/nologo /Gr /MTd /W3 /Gm /GX /ZI /Od /I "..\..\source\fun3d\\" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "DEATHMATCH01_EXPORTS" /Fp"$(INTDIR)\deathmatch01.pch" /YX /Fo"$(INTDIR)\\" /Fd"$(INTDIR)\\" /FD /GZ /c 

.c{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.obj::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.c{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cpp{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

.cxx{$(INTDIR)}.sbr::
   $(CPP) @<<
   $(CPP_PROJ) $< 
<<

MTL=midl.exe
MTL_PROJ=/nologo /D "_DEBUG" /mktyplib203 /win32 
RSC=rc.exe
BSC32=bscmake.exe
BSC32_FLAGS=/nologo /o"$(OUTDIR)\deathmatch01.bsc" 
BSC32_SBRS= \
	
LINK32=link.exe
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib ..\..\debug\battlezone.lib /nologo /dll /incremental:yes /pdb:"$(OUTDIR)\Deathmatch01.pdb" /debug /machine:I386 /out:"..\..\Debug\missions\Deathmatch01.dll" /implib:"$(OUTDIR)\Deathmatch01.lib" /pdbtype:sept 
LINK32_OBJS= \
	"$(INTDIR)\deathmatch01.obj" \
	"$(INTDIR)\DllBase.obj" \
	"$(INTDIR)\PUPMgr.obj"

"..\..\Debug\missions\Deathmatch01.dll" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ENDIF 


!IF "$(NO_EXTERNAL_DEPS)" != "1"
!IF EXISTS("deathmatch01.dep")
!INCLUDE "deathmatch01.dep"
!ELSE 
!MESSAGE Warning: cannot find "deathmatch01.dep"
!ENDIF 
!ENDIF 


!IF "$(CFG)" == "deathmatch01 - Win32 Release" || "$(CFG)" == "deathmatch01 - Win32 Debug"
SOURCE=.\deathmatch01.cpp

"$(INTDIR)\deathmatch01.obj" : $(SOURCE) "$(INTDIR)"


SOURCE=..\Shared\DllBase.cpp

"$(INTDIR)\DllBase.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)


SOURCE=..\Shared\PUPMgr.cpp

"$(INTDIR)\PUPMgr.obj" : $(SOURCE) "$(INTDIR)"
	$(CPP) $(CPP_PROJ) $(SOURCE)



!ENDIF 

