@echo off
rem Build and run the TP 5.0 unit-init reconstruction with TPC.EXE 5.0.
rem Place TPC.EXE and TURBO.TPL in this directory (or on the DOS path).
if not exist TPC.EXE goto fail
if not exist TURBO.TPL goto fail
if exist TP5INIT.EXE del TP5INIT.EXE
TPC TP5INIT.PAS > TP5INIT.LOG
if errorlevel 1 goto fail
TP5INIT > TP5INIT.OUT
if errorlevel 1 goto fail
type TP5INIT.OUT
echo BUILD_OK
goto done
:fail
echo BUILD_FAIL
:done
