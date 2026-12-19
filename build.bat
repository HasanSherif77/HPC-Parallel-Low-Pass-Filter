@echo off
rem Builds bin\sequential.exe, bin\openmp.exe and bin\mpi.exe
rem   build.bat       -> with Visual Studio's compiler (MSVC)
rem   build.bat gcc   -> with g++
cd /d "%~dp0"
if not exist bin mkdir bin
if not exist obj mkdir obj
if not exist Data\Output mkdir Data\Output
set "MPI_INC=C:\Program Files (x86)\Microsoft SDKs\MPI\Include"
set "MPI_LIB=C:\Program Files (x86)\Microsoft SDKs\MPI\Lib\x64"

if /i "%1"=="gcc" goto gcc

rem load the Visual Studio compiler environment
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
for /f "usebackq delims=" %%i in (`vswhere.exe -latest -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1

cl /nologo /O2 /EHsc /Icommon /Foobj\ Sequential\main.cpp /Fe:bin\sequential.exe || exit /b 1
cl /nologo /O2 /EHsc /Icommon /Foobj\ /openmp OpenMP\main.cpp /Fe:bin\openmp.exe || exit /b 1
cl /nologo /O2 /EHsc /Icommon /Foobj\ /I"%MPI_INC%" MPI\main.cpp /Fe:bin\mpi.exe /link /LIBPATH:"%MPI_LIB%" msmpi.lib || exit /b 1
echo Build OK
exit /b 0

:gcc
g++.exe -O2 -static -Icommon Sequential\main.cpp -o bin\sequential.exe || exit /b 1
g++.exe -O2 -static -Icommon -fopenmp OpenMP\main.cpp -o bin\openmp.exe || exit /b 1
g++.exe -O2 -static -Icommon -I"%MPI_INC%" MPI\main.cpp -o bin\mpi.exe -L"%MPI_LIB%" -lmsmpi || exit /b 1
echo Build OK
