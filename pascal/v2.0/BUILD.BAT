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
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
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
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail

:build_units
rem The Graph unit links to GRAPH.TPU by unit name from the build directory;
rem no unit/library search path is specified.
IF NOT EXIST GRAPH.TPU GOTO fail
TPC UTYPES.PAS > UTYPES.LOG
TPC UINIT.PAS > UINIT.LOG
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
