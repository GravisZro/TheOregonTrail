@echo off
if "%1"=="/?" goto usage
if "%1"=="-?" goto usage
if "%1"=="/C" goto build_c
if "%1"=="/c" goto build_c
if "%1"=="/ASM" goto build_asm
if "%1"=="/asm" goto build_asm

rem --- Default build: use prebuilt byte-exact v2.1 TPU/OBJ library artifacts ---
IF EXIST lib\UPCX.TPU COPY lib\*.TPU . > NUL
IF EXIST lib\UPCXASM.OBJ COPY lib\*.OBJ . > NUL
IF NOT EXIST UFONT.TPU GOTO fail
IF NOT EXIST UFONT.OBJ GOTO fail
IF NOT EXIST UFONTASM.OBJ GOTO fail
IF NOT EXIST UPCX.TPU GOTO fail
IF NOT EXIST UPCXASM.OBJ GOTO fail
IF NOT EXIST UMEM.TPU GOTO fail
IF NOT EXIST UMEM.OBJ GOTO fail
IF NOT EXIST ULICENSE.TPU GOTO fail
IF NOT EXIST ULICENSE.OBJ GOTO fail
GOTO build_units

:build_c
rem --- /C build: C reconstructed library implementations -> OBJ/TPU ---
if exist UFONT.OBJ del UFONT.OBJ
if exist UFONTASM.OBJ del UFONTASM.OBJ
if exist UFONT.TPU del UFONT.TPU
if exist UMEM.OBJ del UMEM.OBJ
if exist UMEM.TPU del UMEM.TPU
if exist UPCXASM.OBJ del UPCXASM.OBJ
if exist UPCX.TPU del UPCX.TPU
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c UFONT.C > TCC_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UFONTNIL.ASM,UFONTASM.OBJ > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c UMEM.C > TCC_UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c UPCXASM.C > TCC_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
GOTO build_units

:build_asm
rem --- /ASM build: rebuild the v2.1 library OBJ/TPU from lib\*.ASM ---
if exist UFONT.OBJ del UFONT.OBJ
if exist UFONTASM.OBJ del UFONTASM.OBJ
if exist UFONT.TPU del UFONT.TPU
if exist UMEM.OBJ del UMEM.OBJ
if exist UMEM.TPU del UMEM.TPU
if exist UPCXASM.OBJ del UPCXASM.OBJ
if exist UPCX.TPU del UPCX.TPU
if exist ULICENSE.OBJ del ULICENSE.OBJ
if exist ULICENSE.TPU del ULICENSE.TPU
TASM lib\UFONTNIL.ASM,UFONT.OBJ > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml lib\UFONTASM.ASM,UFONTASM.OBJ > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM lib\UMEM.ASM,UMEM.OBJ > UMEM_TASM.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml lib\UPCXASM.ASM,UPCXASM.OBJ > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TASM lib\ULICENSE.ASM,ULICENSE.OBJ > TASM_ULICENSE.LOG
IF ERRORLEVEL 1 GOTO fail
copy lib\UFONT.PAS UFONT.PAS > NUL
copy lib\UPCX.PAS UPCX.PAS > NUL
copy lib\UMEM.PAS UMEM.PAS > NUL
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ULICENSE.PAS > ULICENSE.LOG
IF ERRORLEVEL 1 GOTO fail

:build_units
rem The Graph unit links to GRAPH.TPU by unit name from the build directory;
rem no unit/library search path is specified.
IF NOT EXIST GRAPH.TPU GOTO fail
TPC UGlobals.PAS > UGlobals.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USOUND.PAS > USOUND.LOG
IF ERRORLEVEL 1 GOTO fail

rem --- UUI/UIMAGE two-pass bootstrap (isolated interface stub) ---
if not exist OUT mkdir OUT
TPC /B /EOUT STUB\UIMAGE.PAS > UIMAGE_STUB.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT UUI.PAS > UUI_BOOT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT UIMAGE.PAS > UIMAGE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT UUI.PAS > UUI.LOG
IF ERRORLEVEL 1 GOTO fail
copy OUT\UIMAGE.TPU UIMAGE.TPU > NUL
copy OUT\UUI.TPU UUI.TPU > NUL

TPC UARRIVAL.PAS > UARRIVAL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UHUNT.PAS > UHUNT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC URIVER.PAS > URIVER.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USETUP.PAS > USETUP.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USAVE.PAS > USAVE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ULEARN.PAS > ULEARN.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMGMT.PAS > UMGMT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UOPTIONS.PAS > UOPTIONS.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UTRAVEL.PAS > UTRAVEL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC OREGON.PAS /GP > OREGON.LOG
IF ERRORLEVEL 1 GOTO fail

echo BUILD_OK
GOTO done
:usage
echo Usage: BUILD.BAT (v2.1 tree) [/C] [/ASM] [/?]
echo.
echo   (no switch)  Build using the prebuilt byte-exact v2.1 library TPU/OBJ files in lib\.
echo   /C           Legacy v2.0 C-library build (not used by the v2.1 reconstruction).
echo   /ASM         Rebuild the v2.1 library OBJ/TPU files from lib\*.ASM.
echo   /?           Show this help message.
echo.
echo Compiles the v2.1 game units in this directory; the UFONT/UPCX/UMEM
    echo libraries and GRAPH.TPU must be staged alongside.
GOTO done
:fail
echo BUILD_FAIL
:done
exit
