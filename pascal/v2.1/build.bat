@echo off
if "%1"=="/?" goto usage
if "%1"=="-?" goto usage
if "%1"=="/C" goto build_c
if "%1"=="/c" goto build_c
if "%1"=="/ASM" goto build_asm
if "%1"=="/asm" goto build_asm

rem --- Default build: use prebuilt byte-exact v2.1 TPU/OBJ library artifacts ---
IF EXIST lib\upcx.tpu COPY lib\*.TPU . > NUL
IF EXIST lib\upcxasm.obj COPY lib\*.OBJ . > NUL
IF NOT EXIST ufont.tpu GOTO fail
IF NOT EXIST ufont.obj GOTO fail
IF NOT EXIST ufontasm.obj GOTO fail
IF NOT EXIST upcx.tpu GOTO fail
IF NOT EXIST upcxasm.obj GOTO fail
IF NOT EXIST umem.tpu GOTO fail
IF NOT EXIST umem.obj GOTO fail
IF NOT EXIST ulicense.tpu GOTO fail
IF NOT EXIST ulicense.obj GOTO fail
GOTO build_units

:build_c
rem --- /C build: C reconstructed library implementations -> OBJ/TPU ---
if exist ufont.obj del ufont.obj
if exist ufontasm.obj del ufontasm.obj
if exist ufont.tpu del ufont.tpu
if exist umem.obj del umem.obj
if exist umem.tpu del umem.tpu
if exist upcxasm.obj del upcxasm.obj
if exist upcx.tpu del upcx.tpu
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c ufont.c > TCC_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM ufontnil.asm,ufontasm.obj > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c umem.c > TCC_UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c upcxasm.c > TCC_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC umem.pas > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ufont.pas > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC upcx.pas > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
GOTO build_units

:build_asm
rem --- /ASM build: rebuild the v2.1 library OBJ/TPU from lib\*.ASM ---
if exist ufont.obj del ufont.obj
if exist ufontasm.obj del ufontasm.obj
if exist ufont.tpu del ufont.tpu
if exist umem.obj del umem.obj
if exist umem.tpu del umem.tpu
if exist upcxasm.obj del upcxasm.obj
if exist upcx.tpu del upcx.tpu
if exist ulicense.obj del ulicense.obj
if exist ulicense.tpu del ulicense.tpu
TASM lib\ufontnil.asm,ufont.obj > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml lib\ufontasm.asm,ufontasm.obj > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM lib\umem.asm,umem.obj > UMEM_TASM.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml lib\upcxasm.asm,upcxasm.obj > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TASM lib\ulicense.asm,ulicense.obj > TASM_ULICENSE.LOG
IF ERRORLEVEL 1 GOTO fail
copy lib\ufont.pas ufont.pas > NUL
copy lib\upcx.pas upcx.pas > NUL
copy lib\umem.pas umem.pas > NUL
TPC umem.pas > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ufont.pas > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC upcx.pas > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ulicense.pas > ULICENSE.LOG
IF ERRORLEVEL 1 GOTO fail

:build_units
rem The Graph unit links to GRAPH.TPU by unit name from the build directory;
rem no unit/library search path is specified.
IF NOT EXIST GRAPH.TPU GOTO fail
TPC uinit.pas > UINIT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC usound.pas > USOUND.LOG
IF ERRORLEVEL 1 GOTO fail

rem --- UUI/UIMAGE two-pass bootstrap (isolated interface stub) ---
if not exist OUT mkdir OUT
TPC /B /EOUT stub\uimage.pas > UIMAGE_STUB.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT uui.pas > UUI_BOOT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT uimage.pas > UIMAGE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC /B /EOUT /UOUT uui.pas > UUI.LOG
IF ERRORLEVEL 1 GOTO fail
copy OUT\UIMAGE.TPU UIMAGE.TPU > NUL
copy OUT\UUI.TPU UUI.TPU > NUL

TPC uarrival.pas > UARRIVAL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC uhunt.pas > UHUNT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC uriver.pas > URIVER.LOG
IF ERRORLEVEL 1 GOTO fail
TPC usetup.pas > USETUP.LOG
IF ERRORLEVEL 1 GOTO fail
TPC usave.pas > USAVE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ulearn.pas > ULEARN.LOG
IF ERRORLEVEL 1 GOTO fail
TPC umgmt.pas > UMGMT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC uoptions.pas > UOPTIONS.LOG
IF ERRORLEVEL 1 GOTO fail
TPC utravel.pas > UTRAVEL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC oregon.pas /GP > OREGON.LOG
IF ERRORLEVEL 1 GOTO fail

echo BUILD_OK
GOTO done
:usage
echo Usage: build.bat (v2.1 tree) [/C] [/ASM] [/?]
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
