@echo off
if "%1"=="/?" goto usage
if "%1"=="-?" goto usage
if "%1"=="/C" goto build_c
if "%1"=="/c" goto build_c
if "%1"=="/ASM" goto build_asm
if "%1"=="/asm" goto build_asm

rem --- Default build: use prebuilt byte-exact TPU/OBJ library artifacts ---
IF NOT EXIST UFONT.TPU GOTO fail
IF NOT EXIST UFONT.OBJ GOTO fail
IF NOT EXIST UFONTASM.OBJ GOTO fail
IF NOT EXIST UPCX.TPU GOTO fail
IF NOT EXIST UPCXASM.OBJ GOTO fail
IF NOT EXIST UMEM.TPU GOTO fail
IF NOT EXIST UMEM.OBJ GOTO fail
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
TPC umem.pas > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC upcx.pas > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ufont.pas > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
GOTO build_units

:build_asm
rem --- /ASM build: byte-exact ASM reconstructions -> OBJ/TPU ---
if exist UFONT.OBJ del UFONT.OBJ
if exist UFONTASM.OBJ del UFONTASM.OBJ
if exist UFONT.TPU del UFONT.TPU
if exist UMEM.OBJ del UMEM.OBJ
if exist UMEM.TPU del UMEM.TPU
if exist UPCXASM.OBJ del UPCXASM.OBJ
if exist UPCX.TPU del UPCX.TPU
TASM UFONTNIL.ASM,UFONT.OBJ > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml UFONT.ASM,UFONTASM.OBJ > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UMEM.ASM > UMEM_TASM.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UPCXASM.ASM > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC umem.pas > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC upcx.pas > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ufont.pas > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail

:build_units
rem The Graph unit links to GRAPH.TPU by unit name from the build directory;
rem no unit/library search path is specified.
IF NOT EXIST GRAPH.TPU GOTO fail
TPC utypes.pas > UTYPES.LOG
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
echo Usage: BUILD.BAT [/C] [/ASM] [/?]
echo.
echo   (no switch)  Build using the prebuilt byte-exact UFONT/UPCX/UMEM TPU and OBJ files.
echo   /C           Rebuild the library OBJ/TPU files from the C reconstructed libraries.
echo   /ASM         Rebuild the library OBJ/TPU files from the byte-exact ASM libraries.
echo   /?           Show this help message.
echo.
echo The Graph unit links to GRAPH.TPU implicitly by unit name, with no library path specified.
GOTO done
:fail
echo BUILD_FAIL
:done
exit
